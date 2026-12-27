#!/usr/bin/env python3
"""Build the PSP XMB artwork (ICON0.PNG 144x80, PIC1.PNG 480x272) and
copy the README screenshots for DERBY PSP.

The pixel font used for the icon title is parsed straight out of
source/font.h, so the icon lettering matches the in-game font exactly.

Usage:
    make_icons.py <shots_dir> <repo_root>

  <shots_dir> : directory with 01_title.png, top_title.ppm, ... (from psp_preview)
  <repo_root> : where ICON0.PNG / PIC1.PNG and docs/screenshots/ go
"""
import os
import re
import shutil
import sys

from PIL import Image

ICON_W, ICON_H = 144, 80
GOLD = (255, 206, 64)
SHADOW = (10, 8, 4)


def load_font(path):
    text = open(path, encoding="utf-8").read()
    glyphs = {}
    for m in re.finditer(r"\{((?:0x[0-9A-Fa-f]{2},\s*){4}0x[0-9A-Fa-f]{2})\},\s*/\*\s*(\d+)", text):
        cols = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{2})", m.group(1))]
        glyphs[int(m.group(2))] = cols
    return glyphs


def draw_text(im, x, y, s, glyphs, col, scale):
    px = im.load()
    for ch in s:
        g = glyphs.get(ord(ch))
        if g:
            for cx, bits in enumerate(g):
                for cy in range(7):
                    if bits & (1 << cy):
                        for sy in range(scale):
                            for sx in range(scale):
                                tx, ty = x + cx * scale + sx, y + cy * scale + sy
                                if 0 <= tx < im.width and 0 <= ty < im.height:
                                    px[tx, ty] = col
        x += 6 * scale


def text_width(s, scale):
    return len(s) * 6 * scale - scale


def build_icon(shots_dir, repo_root):
    src = Image.open(os.path.join(shots_dir, "top_title.ppm")).convert("RGB")
    assert src.size == (256, 192), src.size
    # crop the racetrack band that contains the grandstand, fence and all 5 horses
    band = src.crop((0, 48, 256, 190)).resize((ICON_W, ICON_H), Image.LANCZOS)
    icon = band.convert("RGBA")

    # dark translucent caption bar at the bottom
    overlay = Image.new("RGBA", (ICON_W, ICON_H), (0, 0, 0, 0))
    opx = overlay.load()
    for y in range(58, ICON_H):
        for x in range(ICON_W):
            opx[x, y] = (6, 10, 28, 208)
    icon = Image.alpha_composite(icon, overlay).convert("RGB")

    glyphs = load_font(os.path.join(repo_root, "source", "font.h"))
    title = "DERBY PSP"
    scale = 2
    tx = (ICON_W - text_width(title, scale)) // 2
    ty = 62
    draw_text(icon, tx + 1, ty + 1, title, glyphs, SHADOW, scale)
    draw_text(icon, tx, ty, title, glyphs, GOLD, scale)

    # 1px gold frame
    px = icon.load()
    for x in range(ICON_W):
        px[x, 0] = GOLD
        px[x, ICON_H - 1] = GOLD
    for y in range(ICON_H):
        px[0, y] = GOLD
        px[ICON_W - 1, y] = GOLD

    out = os.path.join(repo_root, "ICON0.PNG")
    icon.save(out, optimize=True)
    print("icon", out, icon.size)


def build_pic1(shots_dir, repo_root):
    src = Image.open(os.path.join(shots_dir, "01_title.png")).convert("RGB")
    assert src.size == (480, 272), src.size
    out = os.path.join(repo_root, "PIC1.PNG")
    src.save(out, optimize=True)
    print("pic1", out, src.size)


def copy_readme_shots(shots_dir, repo_root):
    dst_dir = os.path.join(repo_root, "docs", "screenshots")
    os.makedirs(dst_dir, exist_ok=True)
    mapping = [
        ("01_title.png", "01_title.png"),
        ("03_bet_sel.png", "02_betting.png"),
        ("06b_cheer_ready.png", "03_race_cheer.png"),
        ("08_result.png", "04_result.png"),
        ("04_countdown.png", "05_countdown.png"),
        ("10_muted_bet.png", "06_muted.png"),
    ]
    for src_name, dst_name in mapping:
        src = os.path.join(shots_dir, src_name)
        if os.path.exists(src):
            shutil.copyfile(src, os.path.join(dst_dir, dst_name))
            print("shot docs/screenshots/" + dst_name)


def main():
    args = sys.argv[1:]
    shots_dir = args[0] if args else "build/shots"
    repo_root = args[1] if len(args) > 1 else "."
    build_icon(shots_dir, repo_root)
    build_pic1(shots_dir, repo_root)
    copy_readme_shots(shots_dir, repo_root)


if __name__ == "__main__":
    main()
