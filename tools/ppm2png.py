#!/usr/bin/env python3
"""Convert TREVOR PET PSP PPM previews (480x272, exact PSP 8888 pixels) to
crisp 1:1 PNGs.

Usage:
    ppm2png.py                 # every shots/*.ppm -> shots/*.png
    ppm2png.py shots           # same, explicit folder
    ppm2png.py in.ppm out.png  # single file
"""
import glob
import os
import sys

from PIL import Image

SCREEN_W, SCREEN_H = 480, 272


def convert(src, dst):
    im = Image.open(src).convert("RGB")
    assert im.size == (SCREEN_W, SCREEN_H), (src, im.size)
    im.save(dst, optimize=True)
    print("png", dst)


def main():
    args = sys.argv[1:]
    if len(args) == 2:
        convert(args[0], args[1])
        return
    folder = args[0] if args else "shots"
    for src in sorted(glob.glob(os.path.join(folder, "*.ppm"))):
        im = Image.open(src)
        if im.size != (SCREEN_W, SCREEN_H):
            print("skip (raw panel, not 480x272):", src, im.size)
            continue
        convert(src, os.path.splitext(src)[0] + ".png")


if __name__ == "__main__":
    main()
