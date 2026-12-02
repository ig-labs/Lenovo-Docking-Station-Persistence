#include "cyus/recovery.h"
#include "cyus/usb.h"
#include "cyus/config.h"

int main(void)
{
#ifdef CYUS_PAYLOAD
    struct cyus_usb *usb = (struct cyus_usb *)0x20000724u;
#else
    struct cyus_usb usb;
    struct cyus_config config;
#endif
#ifndef CYUS_PAYLOAD
    if (!cyus_config_parse((const uint8_t *)CYUS_CONFIG_ADDRESS,
                           &config))
        cyus_enter_usb_recovery();
#endif
#ifdef CYUS_PAYLOAD
    cyus_usb_reset(usb);
#else
    cyus_usb_reset(&usb);
#endif
    if (!cyus_usb_hal_init())
        cyus_enter_usb_recovery();
    for (;;) {
        if (!cyus_usb_hal_poll(
#ifdef CYUS_PAYLOAD
                usb))
#else
                &usb))
#endif
            cyus_enter_usb_recovery();
    }
}
