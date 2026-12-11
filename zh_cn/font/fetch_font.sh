#!/bin/sh
# Download the OFL-1.1 Fusion Pixel Font BDFs used as glyph source (not stored in git: ~9 MB).
set -e
TAG=2026.11.10
D="$(dirname "$0")/src"; mkdir -p "$D"; cd "$D"
for px in 10 12; do
  Z=fusion-pixel-font-${px}px-monospaced-bdf-v${TAG}.zip
  [ -f "$Z" ] || curl -fsSL -o "$Z" "https://github.com/TakWolf/fusion-pixel-font/releases/download/${TAG}/${Z}"
  unzip -oq "$Z" "fusion-pixel-${px}px-monospaced-zh_hans.bdf" "OFL.txt"
done
echo "fonts ready in $D"
