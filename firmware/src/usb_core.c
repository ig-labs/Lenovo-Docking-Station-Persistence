#include "cyus/usb.h"

#define USB_DIR_IN 0x80u
#define USB_TYPE_MASK 0x60u
#define USB_STANDARD 0x00u
#define USB_VENDOR 0x40u
#define GET_STATUS 0u
#define SET_ADDRESS 5u
#define GET_DESCRIPTOR 6u
#define GET_CONFIGURATION 8u
#define SET_CONFIGURATION 9u

static const uint8_t zero_status[2] = {0, 0};
static const uint8_t signature[4] = {'D','E','A','D'};
#ifndef CYUS_PAYLOAD
static const uint8_t firmware_info[8] = {'B','E','E','F'};
#endif

static struct cyus_ep0_reply stall(void)
{
    return (struct cyus_ep0_reply){CYUS_EP0_STALL, 0, 0, false};
}
static struct cyus_ep0_reply status(bool recovery)
{
    return (struct cyus_ep0_reply){CYUS_EP0_STATUS, 0, 0, recovery};
}
static struct cyus_ep0_reply data(const uint8_t *p, uint16_t available, uint16_t requested)
{
    if (available > requested) available = requested;
    return (struct cyus_ep0_reply){CYUS_EP0_DATA, p, available, false};
}

void cyus_usb_reset(struct cyus_usb *usb)
{
    usb->address = 0;
    usb->configuration = 0;
}

struct cyus_ep0_reply cyus_usb_setup(struct cyus_usb *usb,
                                     const struct cyus_setup *s)
{
    if ((s->type & USB_TYPE_MASK) == USB_STANDARD) {
        if (s->request == GET_DESCRIPTOR && (s->type & USB_DIR_IN)) {
            uint8_t kind = (uint8_t)(s->value >> 8);
            uint8_t index = (uint8_t)s->value;
            uint16_t length = 0;
            const uint8_t *descriptor = 0;
            if (kind == 1 && index == 0) {
                descriptor = cyus_device_descriptor; length = cyus_device_descriptor_size;
            } else if (kind == 2 && index == 0) {
                descriptor = cyus_configuration_descriptor;
                length = cyus_configuration_descriptor_size;
            } else if (kind == 3) {
                descriptor = cyus_string_descriptor(index, &length);
            } else if (kind == 0x21 && index == 0) {
                descriptor = cyus_hid_descriptor; length = cyus_hid_descriptor_size;
            } else if (kind == 0x22 && index == 0) {
                descriptor = cyus_hid_report_descriptor;
                length = cyus_hid_report_descriptor_size;
            }
            return descriptor ? data(descriptor, length, s->length) : stall();
        }
        if (s->request == SET_ADDRESS && !(s->type & USB_DIR_IN) && s->value <= 127) {
            usb->address = (uint8_t)s->value;
            return status(false);
        }
        if (s->request == SET_CONFIGURATION && !(s->type & USB_DIR_IN) && s->value <= 1) {
            usb->configuration = (uint8_t)s->value;
            return status(false);
        }
        if (s->request == GET_CONFIGURATION && (s->type & USB_DIR_IN))
            return data(&usb->configuration, 1, s->length);
        if (s->request == GET_STATUS && (s->type & USB_DIR_IN))
            return data(zero_status, 2, s->length);
        return stall();
    }
    if ((s->type & 0x7fu) == 0x21u && s->index == 0) {
        if (s->request == 0x0au) return status(false);
        if (s->request == 0x0bu && s->value <= 1) return status(false);
    }
    if ((s->type & USB_TYPE_MASK) == USB_VENDOR) {
        if (s->request == 0xbd && (s->type & USB_DIR_IN))
            return data(signature, sizeof signature, s->length);
#ifndef CYUS_PAYLOAD
        if (s->request == 0xb4 && (s->type & USB_DIR_IN))
            return data(firmware_info, sizeof firmware_info, s->length);
#endif
        if (s->request == 0xbe && !(s->type & USB_DIR_IN) &&
            s->value == 0xa6bc && s->index == 0xb9b2 && s->length == 0)
            return status(true);
    }
    return stall();
}
