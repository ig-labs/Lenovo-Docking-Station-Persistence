#include <stdint.h>
#include "cyus/recovery.h"
#define RECOVERY_MAILBOX (*(volatile uint32_t *)0x200000f0u)
#define SCB_AIRCR        (*(volatile uint32_t *)0xe000ed0cu)
void cyus_enter_usb_recovery(void)
{
    __asm volatile("cpsid i" ::: "memory");
    RECOVERY_MAILBOX = 0x4d464752u;
    __asm volatile("dsb" ::: "memory");
    SCB_AIRCR = 0x05fa0004u;
    __asm volatile("dsb\nisb" ::: "memory");
    for (;;) __asm volatile("wfi");
}
