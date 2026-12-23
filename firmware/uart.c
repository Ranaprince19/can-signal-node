/* Polled UART0 driver for the LM3S6965, using registers directly. */
#include "uart.h"

#define REG(address) (*(volatile uint32_t *)(address))

#define SYSCTL_RCGC1 REG(0x400FE104u)   /* peripheral clocks: UART */
#define SYSCTL_RCGC2 REG(0x400FE108u)   /* peripheral clocks: GPIO */
#define GPIOA_AFSEL  REG(0x40004420u)
#define GPIOA_DEN    REG(0x4000451Cu)
#define UART0_DR     REG(0x4000C000u)
#define UART0_FR     REG(0x4000C018u)
#define UART0_IBRD   REG(0x4000C024u)
#define UART0_FBRD   REG(0x4000C028u)
#define UART0_LCRH   REG(0x4000C02Cu)
#define UART0_CTL    REG(0x4000C030u)

#define FR_TXFF (1u << 5)   /* transmit FIFO full */

void uart_init(void)
{
    SYSCTL_RCGC1 |= 1u;
    SYSCTL_RCGC2 |= 1u;
    (void)SYSCTL_RCGC2;             /* read back: wait for the clocks to start */

    GPIOA_AFSEL |= 0x3u;            /* PA0 = RX, PA1 = TX */
    GPIOA_DEN |= 0x3u;

    UART0_CTL = 0u;
    UART0_IBRD = 6u;                /* 12 MHz / (16 * 115200) = 6.51 */
    UART0_FBRD = 33u;               /* 0.51 * 64 = 33 */
    UART0_LCRH = (3u << 5) | (1u << 4);         /* 8 data bits, FIFO on */
    UART0_CTL = (1u << 9) | (1u << 8) | 1u;     /* RX, TX and UART on */
}

static void uart_putc(char c)
{
    while ((UART0_FR & FR_TXFF) != 0u) {
    }
    UART0_DR = (uint32_t)(uint8_t)c;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        uart_putc(*text++);
    }
}

void uart_put_int(int32_t value)
{
    char digits[10];
    uint32_t n = (uint32_t)value;
    uint8_t count = 0u;

    if (value < 0) {
        uart_putc('-');
        n = 0u - n;
    }
    do {
        digits[count++] = (char)('0' + (n % 10u));
        n /= 10u;
    } while (n != 0u);
    while (count > 0u) {
        uart_putc(digits[--count]);
    }
}
