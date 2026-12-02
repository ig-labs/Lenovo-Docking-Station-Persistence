TOOLCHAIN ?= arm-none-eabi
CC        := $(TOOLCHAIN)-gcc
OBJCOPY   := $(TOOLCHAIN)-objcopy
SIZE      := $(TOOLCHAIN)-size
BUILD     := build
RAM       := $(BUILD)/payload

CFLAGS := -mcpu=cortex-m0 -mthumb -Os -ffreestanding -fno-builtin \
	-ffunction-sections -fdata-sections -Wall -Wextra -Werror -Iinclude
RAM_CFLAGS  := $(CFLAGS) -flto -DCYUS_PAYLOAD=1
RAM_LDFLAGS := -T linker-ram.ld -nostdlib -Wl,--gc-sections \
	-Wl,--build-id=none -Wl,-Map,$(RAM).map

SOURCES := startup.c main.c src/recovery.c src/usb_core.c \
	src/usb_descriptors.c src/config.c src/usb_hal.c src/runtime.c
HEADERS := include/cyus/hid_text.h

.PHONY: all payload check clean
all: payload
payload: $(RAM).bin

$(BUILD):
	mkdir -p $@

$(RAM).elf: $(SOURCES) $(HEADERS) linker-ram.ld | $(BUILD)
	$(CC) $(RAM_CFLAGS) $(RAM_LDFLAGS) $(SOURCES) -o $@
	$(SIZE) $@

$(RAM).bin: $(RAM).elf
	$(OBJCOPY) -O binary --gap-fill 0x00 $< $@

check: payload
	@$(TOOLCHAIN)-readelf -h $(RAM).elf | grep -i 'entry point'
	@echo "payload bytes: $$(wc -c < $(RAM).bin) (window 0x20000760..0x20000f9f = 2112)"

clean:
	rm -rf -- $(BUILD)
