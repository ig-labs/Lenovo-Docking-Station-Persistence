# Lenovo ThinkPad Hybrid USB-C with USB-A Dock Vulnerabilities

The dock's Cypress/Infineon CY7C65210 controller can be taken over completely by software on an attached host, using nothing but standard USB control transfers. The dock can then be used to attack computers that get attached to the dock later on.

## Attack scenarios

**Persistence:** A malicious or compromised host infects a dock. Every laptop connected afterwards can be attacked by the code running on the docking station.

**Supply-chain:** A dock in storage at a warehouse or in transit from a vendor can be plugged into an attacker's laptop. Implanting a malicious payload only takes a few seconds. There is no need to open the case or solder anything.

## Attacker requirements

The attacker needs to be able to send USB control transfers to the dock: This can be done as `root` on Linux, or with administrator rights and the installed `CyUSB3.sys` driver on Windows.

## Proof of Concept

The supplied proof of concept only attacks the CY7C65210 chip on the dock.
There are other chips on the dock that likely have similar vulnerabilities in the firmware update process.

### Requirements

APT packages: `python3`, `gcc-arm-none-eabi` and `make`
Python packages: `libusb1`

### Build

```console
$ ./build.sh
...
payload bytes: 1960 (window 0x20000760..0x20000f9f = 2112)
...
```

### Run

Ensure the docking station is connected, then run:

```console
$ sudo ./poc.py # add --validate-hid to not send the keypresses to the currently focused input area
```

The script runs three stages, each mapped to a vulnerability. Every stage inspects
the live USB topology before acting and skips itself when its result is already
present, so the script is safe to re-run and can be resumed after an interruption:

```console
$ sudo ./poc.py
enumerated now: ...

PASS    stage1_read_protected_flash: read 8704 bytes from 0x00000000 via 0xBB on 04b4:5218 -> ./cyus-bootloader.bin
        sha256 e01dd99813b13e77367f89f67fea1a068161e36114d33e3037bfe6412f5cbeb7
        initial stack pointer 0x20001000  reset vector 0x1000009b
        protected CYBL boot record at 0x0c60.
PASS    stage2_enter_manufacturing: manufacturing loader present as 04b4:00fa; 0xBC and 0xBF now reachable
PASS    stage3_write_and_execute: 0xBC wrote 1960 volatile bytes to 0x20000760..0x20000f07
PASS    stage3_execute: 0xBF transferred control to 0x20000761
PASS    stage3_payload_enumeration: volatile dead:beef enumerated

done    power-cycle the dock to discard all volatile state
```

After `stage3_payload_enumeration`, the CY7C65210 chip on the dock becomes a USB keyboard
and types into whatever has focus on the host.

### If something goes wrong

Because the exploit does not modify the flash storage, recovery is simple:

1. Unplug the dock's power and its host cable, wait ten seconds, reconnect.
2. Confirm the dock returns to `17EF:A354`/`17EF:A35F` (or `04B4:5218`) with `lsusb`.
3. If it comes back as `04B4:00FA`, the manufacturing loader is running and the
   stock updater can restore the Lenovo image.

However, as the write flash operations are also not protected, it would be easy to make this
attack persistent across power loss.

## Individual vulnerabilities

- Unauthenticated transition into the manufacturing firmware
- Unauthenticated arbitrary memory write and arbitrary execute
- Flash read protection can be bypassed
- Firmware image is not signed or encrypted
