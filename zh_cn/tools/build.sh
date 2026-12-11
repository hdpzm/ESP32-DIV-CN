#!/bin/bash
# Build the zh-CN firmware for ESP32-DIV V2 and collect release files into zh_cn/release/.
#   ./zh_cn/tools/build.sh            -> normal build
#   ./zh_cn/tools/build.sh --regen    -> regenerate dictionary/font data first (needs python3 + font sources)
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
[ "$1" = "--regen" ] && { python3 "$ROOT/zh_cn/tools/build_tsv.py" && python3 "$ROOT/zh_cn/tools/gen_i18n.py"; }
BUILD="${BUILD_DIR:-$ROOT/zh_cn/build}"; OUT="$ROOT/zh_cn/release"; mkdir -p "$OUT"
FQBN="esp32:esp32:esp32s3:PartitionScheme=min_spiffs,FlashSize=4M,PSRAM=enabled,FlashMode=qio,CPUFreq=240"
arduino-cli compile --fqbn "$FQBN" --build-path "$BUILD" "$ROOT/ESP32-DIV" "${@:2}"
VER=$(grep -oE 'ESP32DIV_VERSION +"[^"]+"' "$ROOT/ESP32-DIV/"*.h | head -1 | grep -oE '"[^"]+"' | tr -d '"')
cp "$BUILD/ESP32-DIV.ino.bin" "$OUT/ESP32-DIV-v2-zh-CN-$VER.bin"
ESPTOOL=$(find "$HOME/.arduino15/packages/esp32/tools/esptool_py" -name esptool.py 2>/dev/null | head -1)
BOOTAPP0=$(find "$HOME/.arduino15/packages/esp32/hardware/esp32/2.0.10/tools/partitions" -name boot_app0.bin | head -1)
[ -n "$ESPTOOL" ] && python3 "$ESPTOOL" --chip esp32s3 merge_bin -o "$OUT/ESP32-DIV-v2-zh-CN-$VER-merged.bin" \
  --flash_mode dio --flash_freq 80m --flash_size 4MB \
  0x0 "$BUILD/ESP32-DIV.ino.bootloader.bin" 0x8000 "$BUILD/ESP32-DIV.ino.partitions.bin" 0xe000 "$BOOTAPP0" 0x10000 "$BUILD/ESP32-DIV.ino.bin"
(cd "$OUT" && sha256sum *.bin > SHA256SUMS.txt)
ls -l "$OUT"
