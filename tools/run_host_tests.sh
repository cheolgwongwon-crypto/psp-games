#!/bin/sh
# Builds and runs every DERBY PSP host-side check with a normal C compiler:
#
#   1. psp_preview  : renders the scripted scenes through the exact
#                     psp_compositor.h -> build/shots/*.ppm
#   2. audio_test   : verifies the software PSG synth -> build/audio/*.wav
#   3. psp_host_test: runs the REAL source/main_psp.c on the fake-PSP
#                     runtime in tools/psp_stub (scripted pad presses,
#                     exit callback, audio thread) -> build/host/*.ppm
#   4. make_icons.py: ICON0.PNG / PIC1.PNG + docs/screenshots
#
# Usage:  tools/run_host_tests.sh            (uses $CC, default "cc")
#         ZIG=/path/to/zig tools/run_host_tests.sh
#         CC=gcc tools/run_host_tests.sh
# Needs python3 with Pillow for the PNG/WAV conversion and icon builder.
set -eu

cd "$(dirname "$0")/.."
if [ -n "${ZIG:-}" ]; then
    CCB="$ZIG cc"
else
    CCB="${CC:-cc}"
fi
B=build
mkdir -p "$B/shots" "$B/audio" "$B/host"

echo "== 1/4 psp_preview (compositor screenshots) =="
$CCB -O2 -std=gnu17 -Wall -Wextra -o "$B/psp_preview" tools/psp_preview.c source/game.c source/gfx.c
"$B/psp_preview" "$B/shots"
python3 tools/ppm2png.py "$B/shots" "$B/shots" > /dev/null

echo "== 2/4 audio_test (software PSG synth) =="
$CCB -O2 -std=gnu17 -Wall -Wextra -o "$B/audio_test" tools/audio_test.c source/game.c source/gfx.c -lm
"$B/audio_test" "$B/audio"

echo "== 3/4 psp_host_test (real main_psp.c on fake PSP runtime) =="
$CCB -O2 -std=gnu17 -Wall -Wextra -DPSP_HOST_TEST -Dmain=psp_main -I tools/psp_stub \
     -c source/main_psp.c -o "$B/main_psp_host.o"
$CCB -O2 -std=gnu17 -Wall -Wextra -I tools/psp_stub \
     -c tools/psp_stub/psp_runtime.c -o "$B/psp_runtime.o"
$CCB -O2 -std=gnu17 -o "$B/psp_host_test" "$B/psp_runtime.o" "$B/main_psp_host.o" \
     source/game.c source/gfx.c
"$B/psp_host_test" "$B/host"
python3 tools/ppm2png.py "$B/host" "$B/host" > /dev/null

echo "== 4/4 icons + README screenshots =="
python3 tools/make_icons.py "$B/shots" .

echo "ALL HOST CHECKS PASSED"
