/*
 * A SysTick interrupt plays the part of a CAN receive interrupt: every 10 ms it
 * puts one simulated engine frame in the ring buffer. The main loop decodes the
 * frames and prints them on the UART. Two faults are injected on purpose.
 */
#include "engine_msg.h"
#include "ring_buffer.h"
#include "uart.h"

#define SYST_CSR (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u)

#define CPU_HZ        12000000u
#define FRAMES_TOTAL  40u
#define CORRUPT_FRAME 10u   /* one bit flipped after the CRC was added */
#define LOST_FRAME    20u   /* never reaches the buffer */

static ring_buffer_t rx_buffer;
static volatile uint32_t ticks;

void SysTick_Handler(void);

void SysTick_Handler(void)
{
    uint32_t n = ticks;
    engine_status_t status;
    can_frame_t frame;

    if (n >= FRAMES_TOTAL) {
        return;
    }
    status.rpm = (uint16_t)(800u + (n * 50u));
    status.coolant_c = (int16_t)(-10 + (int32_t)n);
    status.speed_dkmh = (uint16_t)(n * 15u);
    status.counter = (uint8_t)(n & 0x0Fu);

    if (engine_msg_encode(&status, &frame) && (n != LOST_FRAME)) {
        if (n == CORRUPT_FRAME) {
            frame.data[0] ^= 0x04u;
        }
        (void)rb_push(&rx_buffer, &frame);
    }
    ticks = n + 1u;
}

static void print_field(const char *name, int32_t value)
{
    uart_puts(name);
    uart_put_int(value);
}

static void stop(void)
{
#ifdef QEMU_EXIT
    /* Semihosting call that asks QEMU to exit. Not for real hardware. */
    register uint32_t r0 __asm__("r0") = 0x18u;
    register uint32_t r1 __asm__("r1") = 0x20026u;
    __asm__ volatile("bkpt 0xAB" : : "r"(r0), "r"(r1) : "memory");
#endif
    for (;;) {
    }
}

int main(void)
{
    uint32_t valid = 0u;
    uint32_t crc_errors = 0u;
    uint32_t missed = 0u;
    uint8_t last_counter = 0x0Fu;   /* so that the first counter, 0, is in order */

    uart_init();
    rb_init(&rx_buffer);
    SYST_RVR = (CPU_HZ / 100u) - 1u;    /* 10 ms */
    SYST_CVR = 0u;
    SYST_CSR = 0x7u;                    /* CPU clock, interrupt on, start */

    for (;;) {
        can_frame_t frame;
        engine_status_t status;
        /* Read before the pop, so a last frame arriving in between is not lost. */
        bool finished = (ticks >= FRAMES_TOTAL);

        if (!rb_pop(&rx_buffer, &frame)) {
            if (finished) {
                break;
            }
            continue;
        }
        if (engine_msg_decode(&frame, &status) != MSG_OK) {
            crc_errors++;
            uart_puts("frame rejected\n");
            continue;
        }
        missed += engine_msg_missed(last_counter, status.counter);
        last_counter = status.counter;
        valid++;

        print_field("rpm=", status.rpm);
        print_field(" coolant=", status.coolant_c);
        print_field(" speed_x10=", status.speed_dkmh);
        print_field(" counter=", status.counter);
        uart_puts("\n");
    }

    print_field("SUMMARY valid=", (int32_t)valid);
    print_field(" crc_errors=", (int32_t)crc_errors);
    print_field(" missed=", (int32_t)missed);
    print_field(" dropped=", (int32_t)rx_buffer.dropped);
    uart_puts("\n");
    stop();
}
