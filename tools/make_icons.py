#!/usr/bin/env python3
"""Build the PSP XMB artwork for TREVOR PET PSP:
  ICON0.PNG (144x80)  - Santa-hat Trevor in the mint attic + "TREVOR PET" badge
  PIC1.PNG  (480x272) - the 480x272 title frame (exact PSP compositor output)
and copy the README screenshots into docs/screenshots/.

The pixel font used for the icon title is parsed straight out of
source/font.h, so the icon lettering matches the in-game font exactly.

Usage:
    make_icons.py <shots_dir> <repo_root>

  <shots_dir> : directory with title.png and top_santa.ppm (from psp_preview)
  <repo_root> : where ICON0.PNG / PIC1.PNG and docs/screenshots/ go
"""
import os
import re
import shutil
import sys

from PIL import Image

ICON_W, ICON_H = 144, 80
GOLD = (255, 206, 64)
GOLD_DK = (176, 128, 28)
MINT = (96, 236, 170)
SHADOW = (8, 20, 18)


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
    src = Image.open(os.path.join(shots_dir, "top_santa.ppm")).convert("RGB")
    assert src.size == (256, 192), src.size
    # crop the band of the mint attic around Santa-hat Trevor (shelf, 420 note,
    # window, keyboard, beanbag) -> 176x98 (aspect 1.796 ~ 144x80 = 1.8)
    band = src.crop((56, 58, 232, 156)).resize((ICON_W, ICON_H), Image.LANCZOS)
    icon = band.convert("RGBA")

    # dark translucent mint-teal caption bar at the bottom
    overlay = Image.new("RGBA", (ICON_W, ICON_H), (0, 0, 0, 0))
    opx = overlay.load()
    for y in range(57, ICON_H):
        for x in range(ICON_W):
            opx[x, y] = (6, 30, 28, 212)
    icon = Image.alpha_composite(icon, overlay).convert("RGB")

    glyphs = load_font(os.path.join(repo_root, "source", "font.h"))
    title = "TREVOR PET"
    scale = 2
    tx = (ICON_W - text_width(title, scale)) // 2
    ty = 61
    draw_text(icon, tx + 1, ty + 1, title, glyphs, SHADOW, scale)
    draw_text(icon, tx, ty, title, glyphs, GOLD, scale)

    # tiny mint heart accents on both sides of the badge
    px = icon.load()
    heart = [0x66, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C]
    for hx in (tx - 10, tx + text_width(title, scale) + 3):
        for ry in range(6):
            for cx in range(7):
                if heart[ry] & (1 << (6 - cx)):
                    px[hx + cx, ty + 4 + ry] = (255, 150, 190)

    # 1px gold frame with a darker inner line
    for x in range(ICON_W):
        px[x, 0] = GOLD
        px[x, ICON_H - 1] = GOLD
    for y in range(ICON_H):
        px[0, y] = GOLD
        px[ICON_W - 1, y] = GOLD
    for x in range(1, ICON_W - 1):
        px[x, 1] = GOLD_DK
        px[x, ICON_H - 2] = GOLD_DK
    for y in range(1, ICON_H - 1):
        px[1, y] = GOLD_DK
        px[ICON_W - 2, y] = GOLD_DK

    out = os.path.join(repo_root, "ICON0.PNG")
    icon.save(out, optimize=True)
    print("icon", out, icon.size)


def build_pic1(shots_dir, repo_root):
    src = Image.open(os.path.join(shots_dir, "title.png")).convert("RGB")
    assert src.size == (480, 272), src.size
    out = os.path.join(repo_root, "PIC1.PNG")
    src.save(out, optimize=True)
    print("pic1", out, src.size)


def copy_readme_shots(shots_dir, repo_root):
    dst_dir = os.path.join(repo_root, "docs", "screenshots")
    os.makedirs(dst_dir, exist_ok=True)
    for old in os.listdir(dst_dir):
        if old.endswith(".png"):
            os.remove(os.path.join(dst_dir, old))
    mapping = [
        ("title.png", "01_title.png"),
        ("egg_room.png", "02_egg_room.png"),
        ("baby_room.png", "03_baby_room.png"),
        ("play_picker_cards.png", "04_play_picker_cards.png"),
        ("catch_minigame.png", "05_catch_minigame.png"),
        ("kid_evolved.png", "06_kid_evolved.png"),
        ("memory_game.png", "07_memory_game.png"),
        ("rhythm_game.png", "08_rhythm_game.png"),
        ("rps_game.png", "09_rps_game.png"),
        ("shop_furn.png", "10_shop_furn.png"),
        ("room_furnished_rain.png", "11_room_furnished_rain.png"),
        ("room_weather_rainbow.png", "12_room_weather_rainbow.png"),
        ("santa_hat.png", "13_santa_hat.png"),
        ("shop_acc_page2.png", "14_shop_acc_page2.png"),
        ("costume_wizard.png", "15_costume_wizard.png"),
        ("secret_space.png", "16_secret_space.png"),
        ("stats_panel.png", "17_stats_panel.png"),
        ("stats_ach.png", "18_stats_ach.png"),
        ("stats_codex.png", "19_stats_codex.png"),
        ("apps_empty.png", "20_apps_empty.png"),
        ("apps_gallery.png", "21_apps_gallery.png"),
        ("apps_claimed.png", "22_apps_claimed.png"),
        ("apps_upgraded.png", "23_apps_upgraded.png"),
        ("apps_full_page2.png", "24_apps_full_page2.png"),
        ("income_badge.png", "25_income_badge.png"),
        ("act_coding.png", "26_act_coding.png"),
        ("product_showcase.png", "27_product_showcase.png"),
        ("name_menu_typed.png", "28_name_menu_typed.png"),
        ("product_release.png", "29_product_release.png"),
        ("act_shorts.png", "30_act_shorts.png"),
        ("shorts_review.png", "31_shorts_review.png"),
        ("stats_codex_shorts.png", "32_stats_codex_shorts.png"),
        ("owner_prompt.png", "33_owner_prompt.png"),
        ("owner_typed.png", "34_owner_typed.png"),
        ("owner_confirmed.png", "35_owner_confirmed.png"),
        ("apps_migrated_owner.png", "36_apps_migrated_owner.png"),
        ("sleep_night.png", "37_sleep_night.png"),
        ("gift_event.png", "38_gift_event.png"),
        ("stats_saved.png", "39_stats_saved.png"),
        ("muted_room.png", "40_muted_room.png"),
    ]
    for src_name, dst_name in mapping:
        src = os.path.join(shots_dir, src_name)
        if os.path.exists(src):
            shutil.copyfile(src, os.path.join(dst_dir, dst_name))
            print("shot docs/screenshots/" + dst_name)


def main():
    args = sys.argv[1:]
    shots_dir = args[0] if args else "shots"
    repo_root = args[1] if len(args) > 1 else "."
    build_icon(shots_dir, repo_root)
    build_pic1(shots_dir, repo_root)
    copy_readme_shots(shots_dir, repo_root)


if __name__ == "__main__":
    main()
