#!/bin/bash
# usage: run_qemu.sh <image> [seconds]   (QEMU=path/to/qemu-system-xtensa)
QEMU=${QEMU:-qemu-system-xtensa}; SECS=${2:-20}
timeout "$SECS" "$QEMU" -machine esp32s3 -nographic -drive file="$1",if=mtd,format=raw -snapshot -monitor none -nic none -m 8M -serial stdio
