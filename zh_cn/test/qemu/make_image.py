#!/usr/bin/env python3
"""Pad a flash image with 0xFF to 16 MB (QEMU then models an IS25LP128, whose quad-enable bit it emulates).
The original bytes are not modified."""
import sys
src, dst = sys.argv[1], sys.argv[2]
d = open(src, 'rb').read()
assert len(d) <= 16 * 1024 * 1024
open(dst, 'wb').write(d + b'\xff' * (16 * 1024 * 1024 - len(d)))
print(f"{dst}: {len(d)} bytes of image + padding = 16 MiB")
