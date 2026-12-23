/* Reset code and vector table for a Cortex-M3. Runs before main(). */
#include <stdint.h>

extern uint32_t _data_load, _data_start, _data_end, _bss_start, _bss_end, _stack_top;

int main(void);
void SysTick_Handler(void);
void Reset_Handler(void);

static void Default_Handler(void)
{
    for (;;) {
    }
}

void Reset_Handler(void)
{
    const uint32_t *src = &_data_load;

    for (uint32_t *dst = &_data_start; dst != &_data_end;) {
        *dst++ = *src++;    /* copy initialised variables from flash to RAM */
    }
    for (uint32_t *dst = &_bss_start; dst != &_bss_end;) {
        *dst++ = 0u;        /* clear zero-initialised variables */
    }
    (void)main();
    Default_Handler();
}

typedef union {
    uint32_t *stack;
    void (*handler)(void);
} vector_t;

__attribute__((section(".vectors"), used))
static const vector_t vectors[16] = {
    { .stack = &_stack_top },
    { .handler = Reset_Handler },
    { .handler = Default_Handler },   /* NMI */
    { .handler = Default_Handler },   /* HardFault */
    { .handler = Default_Handler },   /* MemManage */
    { .handler = Default_Handler },   /* BusFault */
    { .handler = Default_Handler },   /* UsageFault */
    { 0 }, { 0 }, { 0 }, { 0 },
    { .handler = Default_Handler },   /* SVCall */
    { .handler = Default_Handler },   /* DebugMon */
    { 0 },
    { .handler = Default_Handler },   /* PendSV */
    { .handler = SysTick_Handler }
};
