#!/usr/bin/env python3
"""Convert DERBY PSP preview PPMs (480x272, PSP RGBA8888 byte order) to PNG.

Usage: ppm2png.py <dir> [out_dir]
"""
import glob
import os
import sys

from PIL import Image


def convert(src, dst):
    im = Image.open(src).convert("RGB")
    base = os.path.basename(src)
    if not base.startswith("top_"):
        assert im.size == (480, 272), (src, im.size)
    im.save(dst, optimize=True)


def main():
    args = sys.argv[1:]
    src_dir = args[0] if args else "shots"
    out_dir = args[1] if len(args) > 1 else src_dir
    os.makedirs(out_dir, exist_ok=True)
    for src in sorted(glob.glob(os.path.join(src_dir, "*.ppm"))):
        name = os.path.splitext(os.path.basename(src))[0] + ".png"
        dst = os.path.join(out_dir, name)
        convert(src, dst)
        print("png", dst)


if __name__ == "__main__":
    main()
