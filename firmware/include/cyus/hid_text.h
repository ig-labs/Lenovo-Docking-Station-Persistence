#ifndef CYUS_HID_TEXT_H
#define CYUS_HID_TEXT_H

/* Text repeatedly typed by the volatile HID keyboard. To keep the image in
 * the SRAM window size, use lowercase a-z, spaces, and \n for Enter only. */
#define CYUS_HID_TEXT "hello from dock\npleased to meet you\n"

#define CYUS_HID_START_TICKS 200000u
#define CYUS_HID_KEY_TICKS 10000u

#if CYUS_HID_START_TICKS < CYUS_HID_KEY_TICKS
#error "CYUS_HID_START_TICKS must be at least CYUS_HID_KEY_TICKS"
#endif

#endif
