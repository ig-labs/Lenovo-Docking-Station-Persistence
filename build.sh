#!/usr/bin/env bash
# Builds poc/firmware/build/payload.bin.
set -euo pipefail
cd "$(dirname "$0")/firmware"

for tool in arm-none-eabi-gcc arm-none-eabi-objcopy arm-none-eabi-size; do
    command -v "$tool" >/dev/null || {
        echo "missing $tool -- install the gcc-arm-none-eabi toolchain" >&2
        exit 1
    }
done

make clean
make check

echo
echo "payload: $(cd .. && pwd)/firmware/build/payload.bin"
sha256sum build/payload.bin
