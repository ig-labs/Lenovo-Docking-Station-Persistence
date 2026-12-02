#include <stdint.h>

extern uint32_t __data_load__, __data_start__, __data_end__;
extern uint32_t __bss_start__, __bss_end__, __stack_top__;
int main(void);

__attribute__((naked, section(".text.Reset_Handler"), used))
void Reset_Handler(void)
{
    __asm volatile("ldr r0, =__stack_top__\nmsr msp, r0\nb InitializeRuntime");
}

__attribute__((noreturn, used, externally_visible))
void InitializeRuntime(void)
{
    uint32_t *src = &__data_load__;
    for (uint32_t *dst = &__data_start__; dst < &__data_end__;)
        *dst++ = *src++;
    for (uint32_t *dst = &__bss_start__; dst < &__bss_end__;)
        *dst++ = 0;
    (void)main();
    for (;;)
        __asm volatile("wfi");
}
