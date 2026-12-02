#ifndef CYUS_USB_H
#define CYUS_USB_H
#include <stdbool.h>
#include <stdint.h>
struct cyus_setup { uint8_t type, request; uint16_t value, index, length; };
enum cyus_ep0_action { CYUS_EP0_STALL, CYUS_EP0_STATUS, CYUS_EP0_DATA };
struct cyus_ep0_reply {
    enum cyus_ep0_action action;
    const uint8_t *data;
    uint16_t length;
    bool enter_recovery_after_status;
};
struct cyus_usb { uint8_t address, configuration; };
void cyus_usb_reset(struct cyus_usb *usb);
struct cyus_ep0_reply cyus_usb_setup(struct cyus_usb *usb,
                                     const struct cyus_setup *setup);
bool cyus_usb_hal_init(void);
bool cyus_usb_hal_poll(struct cyus_usb *usb);
extern const uint8_t cyus_device_descriptor[], cyus_configuration_descriptor[];
extern const uint16_t cyus_device_descriptor_size, cyus_configuration_descriptor_size;
extern const uint8_t cyus_hid_descriptor[], cyus_hid_report_descriptor[];
extern const uint16_t cyus_hid_descriptor_size, cyus_hid_report_descriptor_size;
const uint8_t *cyus_string_descriptor(uint8_t index, uint16_t *length);
#endif
