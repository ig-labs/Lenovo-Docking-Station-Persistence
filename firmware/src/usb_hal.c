#include <stdint.h>
#include "cyus/recovery.h"
#include "cyus/usb.h"
#include "cyus/hid_text.h"

#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define USB_EP0_BUFFER       0x400d0000u
#define USB_DEVICE_ADDRESS   0x400d0020u
#define USB_DEVICE_CTRL      0x400d0024u
#define USB_EP0_CTRL         0x400d00a0u
#define USB_EP0_COUNT        0x400d00a4u
#define USB_PHY_CTRL         0x400d2000u
#define USB_INTR_MASK        0x400d2018u
#define USB_INTR_REQUEST     0x400d201cu
#define USB_EP0_ARB_CFG      0x400d0230u
#define USB_EP1_SIE          0x400d0030u
#define USB_EP1_ARB          0x400d0200u
#define USB_EP1_BUFFER       0x400d0220u
#define CLOCK_CTRL           0x400b0014u
#define CLOCK_USB_SELECT     0x400bff28u
#define FACTORY_USB_TRIM     0x0ffff1fcu

#define EP0_SETUP_PENDING    0x00000080u
#define EP0_IN_COMPLETE      0x00000040u
#define EP0_OUT_COMPLETE     0x00000020u
#define USB_INTR_BUS_RESET   0x00000002u
#define USB_INTR_EP0         0x00000004u
#define EP0_MAX_PACKET       8u
#define POLL_LIMIT           100000u

static const uint8_t *tx_data;
static uint16_t tx_remaining;
static uint8_t tx_toggle;
static uint8_t applied_address;
static uint8_t recovery_after_status;
static uint8_t data_in_active;
static uint8_t hid_toggle;
static uint8_t hid_armed;
static uint8_t hid_pressed;
static uint8_t hid_position;
static int32_t hid_ticks;
static const char hid_text[] = CYUS_HID_TEXT;

static void hid_ep1_init(void)
{
    REG32(USB_EP1_SIE) = 0u;
    REG32(USB_EP1_SIE + 4u) = 0u;
    REG32(USB_EP1_ARB) = 0x0cu;
    REG32(USB_EP1_ARB + 4u) = 0x40u;
    REG32(USB_EP1_ARB + 8u) = 0x2cu;
    REG32(USB_EP0_ARB_CFG + 0x0cu) &= ~1u;
    REG32(USB_EP1_SIE + 8u) = 0x2cu;
    hid_toggle = 0; hid_armed = 0; hid_pressed = 0;
    hid_position = 0;
    hid_ticks = -(int32_t)(CYUS_HID_START_TICKS - CYUS_HID_KEY_TICKS);
}

static void hid_ep1_send(uint8_t key)
{
    for (unsigned i = 0; i < 8; ++i)
        REG32(USB_EP1_BUFFER) = i == 2 ? key : 0u;
    REG32(USB_EP1_SIE + 4u) = 8u;
    REG32(USB_EP1_SIE) = hid_toggle ? 0x80u : 0u;
    hid_toggle ^= 1u;
    REG32(USB_EP1_SIE + 8u) = 0x2du;
    hid_armed = 1;
}

static void hid_ep1_poll(const struct cyus_usb *usb)
{
    if (!usb->configuration) return;
    if (hid_armed) {
        uint32_t control = REG32(USB_EP1_SIE + 8u);
        if (!(control & 0x80u) && (control & 0x0fu) == 0x0cu)
            hid_armed = 0;
    }
    if (hid_armed) return;
    if (++hid_ticks < (int32_t)CYUS_HID_KEY_TICKS) return;
    hid_ticks = 0;
    if (hid_pressed) {
        hid_pressed = 0;
        hid_ep1_send(0u);
        return;
    }

    char value = hid_text[hid_position++];
    if (!value) {
        hid_position = 0;
        return;
    }

    uint8_t key = (uint8_t)(value - 'a' + 4);
    if (value == ' ') key = 0x2cu;
    if (value == '\n') key = 0x28u;
    hid_pressed = 1;
    hid_ep1_send(key);
}

static void delay(volatile uint32_t count)
{
    while (count--) __asm volatile("nop");
}

static void ep0_command(uint32_t command)
{
    REG32(USB_EP0_CTRL) = command;
}

static void ep0_send_next(void)
{
    uint16_t count = tx_remaining > EP0_MAX_PACKET ? EP0_MAX_PACKET : tx_remaining;
    uint16_t i;
    for (i = 0; i < count; ++i)
        REG32(USB_EP0_BUFFER + (uint32_t)i * 4u) = tx_data[i];
    tx_data += count;
    tx_remaining = (uint16_t)(tx_remaining - count);
    REG32(USB_EP0_COUNT) = count | (tx_toggle ? 0x80u : 0u);
    tx_toggle ^= 1u;
    ep0_command(0x0fu);
}

static bool ep0_ack_event(uint32_t command, uint32_t mask)
{
    uint32_t timeout = POLL_LIMIT;
    do {
        ep0_command(command);
    } while ((REG32(USB_EP0_CTRL) & mask) && --timeout);
    return timeout != 0;
}

static void usb_handle_bus_reset(struct cyus_usb *usb)
{
    REG32(USB_INTR_REQUEST) = USB_INTR_BUS_RESET;
    REG32(USB_DEVICE_ADDRESS) = 0x80u;
    REG32(USB_EP0_CTRL) = 1u;
    tx_data = 0;
    tx_remaining = 0;
    tx_toggle = 1;
    applied_address = 0;
    recovery_after_status = 0;
    data_in_active = 0;
    hid_ep1_init();
    if (usb != 0) {
        usb->address = 0;
        usb->configuration = 0;
    }
}

static bool usb_initialize(void)
{
    REG32(CLOCK_CTRL) |= 0x00040000u;
    delay(100u);
    REG32(0x400d0274u) = 1u;
    delay(1u);
    REG32(CLOCK_USB_SELECT) = REG32(FACTORY_USB_TRIM);
    REG32(USB_DEVICE_CTRL) = 3u;
    REG32(0x400d0048u) = 0u;
    REG32(0x400d0330u) = 10u;
    REG32(USB_PHY_CTRL) = 0xb800000fu;
    delay(2u);
    REG32(USB_PHY_CTRL) = 0xb800000bu;
    delay(2u);
    REG32(USB_PHY_CTRL) = 0xb8000003u;
    REG32(USB_EP0_ARB_CFG) = 0x66u;
    for (unsigned ep = 0; ep < 8; ++ep) {
        uintptr_t sie = 0x400d0200u + ep * 0x40u;
        uintptr_t arb = 0x400d0030u + ep * 0x40u;
        REG32(sie) = 0x0cu; REG32(sie + 4u) = 0u; REG32(sie + 8u) = 0xffffffffu;
        REG32(arb + 8u) = 0u;
    }
    REG32(0x400d00a4u) = 0u;
    REG32(0x400d00a0u) = 1u;
    REG32(0x400d0048u) = 4u;
    hid_ep1_init();
    REG32(USB_INTR_MASK) = 6u;
    REG32(USB_INTR_REQUEST) = 0xffffffffu;
    REG32(USB_INTR_REQUEST) = 1u;
    REG32(USB_INTR_MASK) |= 1u;
    tx_data = 0; tx_remaining = 0; tx_toggle = 1;
    applied_address = 0; recovery_after_status = 0;
    return true;
}

bool cyus_usb_hal_init(void) { return usb_initialize(); }

bool cyus_usb_hal_poll(struct cyus_usb *usb)
{
#ifdef CYUS_PAYLOAD
    uint8_t *raw = (uint8_t *)0x20000730u;
    struct cyus_setup *setup = (struct cyus_setup *)0x20000738u;
    struct cyus_ep0_reply *reply = (struct cyus_ep0_reply *)0x20000744u;
#endif
    if (REG32(USB_INTR_REQUEST) & USB_INTR_BUS_RESET) {
        usb_handle_bus_reset(usb);
        return true;
    }
    uint32_t cause = REG32(USB_EP0_CTRL);
    if (cause & (EP0_SETUP_PENDING | EP0_IN_COMPLETE | EP0_OUT_COMPLETE))
        REG32(USB_INTR_REQUEST) = USB_INTR_EP0;
    if (cause & EP0_SETUP_PENDING) {
#ifndef CYUS_PAYLOAD
        uint8_t raw[8];
#endif
        if (!ep0_ack_event(0x81u, EP0_SETUP_PENDING)) return false;
        for (unsigned i = 0; i < 8; ++i) raw[i] = (uint8_t)REG32(USB_EP0_BUFFER + i * 4u);
#ifdef CYUS_PAYLOAD
        *setup = (struct cyus_setup){
#else
        const struct cyus_setup setup = {
#endif
            raw[0], raw[1], (uint16_t)(raw[2] | raw[3] << 8),
            (uint16_t)(raw[4] | raw[5] << 8), (uint16_t)(raw[6] | raw[7] << 8)
        };
        uint8_t old_address = usb->address;
#ifdef CYUS_PAYLOAD
        *reply = cyus_usb_setup(usb, setup);
#else
        struct cyus_ep0_reply reply = cyus_usb_setup(usb, &setup);
#endif
        tx_remaining = 0;
        tx_toggle = 1;
        data_in_active = 0;
#ifdef CYUS_PAYLOAD
        if (reply->action == CYUS_EP0_DATA) {
            data_in_active = 1;
            tx_data = reply->data; tx_remaining = reply->length; ep0_send_next();
        } else if (reply->action == CYUS_EP0_STATUS) {
            ep0_command(6u);
            recovery_after_status = reply->enter_recovery_after_status;
#else
        if (reply.action == CYUS_EP0_DATA) {
            data_in_active = 1;
            tx_data = reply.data; tx_remaining = reply.length; ep0_send_next();
        } else if (reply.action == CYUS_EP0_STATUS) {
            ep0_command(6u);
            recovery_after_status = reply.enter_recovery_after_status;
#endif
            if (usb->address != old_address) applied_address = usb->address;
        } else {
            ep0_command(3u);
        }
        return true;
    }
    if (cause & EP0_IN_COMPLETE) {
        if (!ep0_ack_event(0x41u, EP0_IN_COMPLETE)) return false;
        if (tx_remaining) {
            ep0_send_next();
        } else if (data_in_active) {
            data_in_active = 0;
            ep0_command(2u);
        } else {
            if (applied_address) {
                REG32(USB_DEVICE_ADDRESS) = 0x80u | applied_address;
                applied_address = 0;
            }
            if (recovery_after_status)
                cyus_enter_usb_recovery();
        }
    }
    if (cause & EP0_OUT_COMPLETE) {
        if (!ep0_ack_event(0x21u, EP0_OUT_COMPLETE)) return false;
    }
    hid_ep1_poll(usb);
    return true;
}
