#!/usr/bin/env python3
"""check_kr_font.py - static check that every non-ASCII character inside the
game's C string literals is supported by the composable Johab engine.

Supported: modern Hangul syllables U+AC00..U+D7A3 (all 11,172 compose
dynamically in source/font_kr.h), standalone jamo U+314C (ㅌ) and the middle
dot U+00B7 (·).  ASCII 0x20..0x7E uses the classic 5x7 font.  Any other
non-ASCII code point (a stray full-width comma, arrow, emoji, ...) would
render as a '?' fallback, so it fails the check.

Exit 0 = all Korean UI characters are covered (zero missing tofu boxes).
"""
import re
import sys

SRC = ["source/game.c", "source/gfx.c", "source/main.c"]
EXTRA_OK = {0x314C, 0x00B7}
str_re = re.compile(r'"(?:\\.|[^"\\])*"')

bad = []
total_cp = 0
hangul_cp = set()
for path in SRC:
    try:
        text = open(path, encoding="utf-8").read()
    except FileNotFoundError:
        continue
    # strip comments so Korean comments do not count as UI text
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    for m in str_re.finditer(text):
        lit = m.group(0)[1:-1]
        for ch in lit:
            cp = ord(ch)
            if cp < 0x20 or cp > 0x7E and cp < 0x80:
                continue
            if cp < 0x80:
                continue
            total_cp += 1
            if 0xAC00 <= cp <= 0xD7A3:
                hangul_cp.add(cp)
            elif cp in EXTRA_OK:
                pass
            else:
                bad.append((path, ch, hex(cp)))

print("check_kr_font: %d non-ASCII code points in UI strings, %d distinct Hangul syllables"
      % (total_cp, len(hangul_cp)))
if bad:
    for path, ch, hx in bad:
        print("UNSUPPORTED code point %s (%s) in %s" % (hx, ch, path))
    sys.exit(1)
if total_cp == 0:
    print("no Korean strings found (unexpected)")
    sys.exit(1)
print("check_kr_font ok: all Korean UI characters are covered by the Johab engine (zero tofu)")
