#!/bin/bash
# usage: run_qemu_gdb.sh <image> <elf> <seconds> <gdb-script>   (QEMU=..., GDB=xtensa-esp32s3-elf-gdb)
QEMU=${QEMU:-qemu-system-xtensa}; GDB=${GDB:-xtensa-esp32s3-elf-gdb}
LOG=${LOG:-serial.log}; rm -f "$LOG"
"$QEMU" -machine esp32s3 -nographic -drive file="$1",if=mtd,format=raw -snapshot -monitor none -nic none -m 8M -serial file:"$LOG" -gdb tcp::1234 -S >/dev/null 2>&1 &
QP=$!; sleep 1
timeout "$3" "$GDB" -batch -nx "$2" -ex "set pagination off" -ex "target remote :1234" -x "$4"
kill $QP 2>/dev/null; wait $QP 2>/dev/null
echo "---- serial output ($LOG) ----"; grep -v '^$' "$LOG" | head -60
