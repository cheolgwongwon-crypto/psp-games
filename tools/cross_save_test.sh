#!/usr/bin/env bash
# tools/cross_save_test.sh - byte-for-byte DSi <-> PSP/PPSSPP cross-save proof
#
#   PSP (v3) -> DS loader  == identical dump + identical re-saved bytes
#   DS  (v3) -> PSP loader == identical dump + identical re-saved bytes
#   DS v1.1.0 (126B v1) / v1.3.0 (192B v2) authentic saves -> PSP auto-migrate -> v3
#   REAL source/main_psp.c save_read_file()/save_write_file() load DS v3 and
#   legacy v1/v2 through the host PSP runtime stub, and write back TRVP v3.
#
# Usage: tools/cross_save_test.sh
#   env: ZIG=/path/to/zig  DS_REPO=/path/to/trevor-pet-ds (default ../trevor-pet-ds)
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
DS="$(cd "${DS_REPO:-$REPO/../trevor-pet-ds}" && pwd)"
ZIG="${ZIG:-zig}"
OUT="$REPO/build/cross"
mkdir -p "$OUT"

echo "== building DS v1.4.0 and PSP v1.4.0 save tools =="
"$ZIG" cc -O2 -std=c99 -Wall -Wextra -Werror -I "$DS/source" \
    "$REPO/tools/cross_save_tool.c" "$DS/source/game.c" "$DS/source/gfx.c" -o "$OUT/ds_save_tool"
"$ZIG" cc -O2 -std=c99 -Wall -Wextra -Werror -DTREVOR_PSP_PORT -I "$REPO/source" \
    "$REPO/tools/cross_save_tool.c" "$REPO/source/game.c" "$REPO/source/gfx.c" -o "$OUT/psp_save_tool"

echo "== 1) PSP v3 save -> DS v1.4.0 loader =="
"$OUT/psp_save_tool" gen "$OUT/psp_v3.sav"
"$OUT/ds_save_tool" dump "$OUT/psp_v3.sav" > "$OUT/ds_reads_psp.txt"
"$OUT/ds_save_tool" resave "$OUT/psp_v3.sav" "$OUT/ds_resaved.sav"
cmp "$OUT/psp_v3.sav" "$OUT/ds_resaved.sav"
echo "  DS re-save of the PSP file is byte-identical (336 bytes)"

echo "== 2) DS v3 save -> PSP v1.4.0 loader =="
"$OUT/ds_save_tool" gen "$OUT/ds_v3.sav"
"$OUT/psp_save_tool" dump "$OUT/ds_v3.sav" > "$OUT/psp_reads_ds.txt"
"$OUT/psp_save_tool" resave "$OUT/ds_v3.sav" "$OUT/psp_resaved.sav"
cmp "$OUT/ds_v3.sav" "$OUT/psp_resaved.sav"
cmp "$OUT/psp_v3.sav" "$OUT/ds_v3.sav"
cmp "$OUT/ds_reads_psp.txt" "$OUT/psp_reads_ds.txt"
echo "  DS and PSP generated v3 files are byte-identical; both dumps are identical:"
cat "$OUT/psp_reads_ds.txt"
sha256sum "$OUT/psp_v3.sav" "$OUT/ds_v3.sav"

echo "== 3) authentic legacy DS saves (v1.1.0 126B v1, v1.3.0 192B v2) -> PSP migration =="
if [ -d "$DS/.git" ]; then
    for ver in v110 v130; do
        mkdir -p "$OUT/legacy_$ver/source"
    done
    for f in game.h game.c gfx.h gfx.c font.h sprites.h; do
        git -C "$DS" show "037b842:source/$f" > "$OUT/legacy_v110/source/$f"
    done
    for f in game.h game.c gfx.h gfx.c font.h sprites.h font_kr.h; do
        git -C "$DS" show "dcc0c55:source/$f" > "$OUT/legacy_v130/source/$f"
    done
    "$ZIG" cc -O2 -std=c99 -w -I "$OUT/legacy_v110/source" "$REPO/tools/legacy_gen.c" \
        "$OUT/legacy_v110/source/game.c" "$OUT/legacy_v110/source/gfx.c" -o "$OUT/legacy_v110_gen"
    "$ZIG" cc -O2 -std=c99 -w -DLEGACY_V130 -I "$OUT/legacy_v130/source" "$REPO/tools/legacy_gen.c" \
        "$OUT/legacy_v130/source/game.c" "$OUT/legacy_v130/source/gfx.c" -o "$OUT/legacy_v130_gen"
    "$OUT/legacy_v110_gen" "$OUT/legacy_v1_126.sav"
    "$OUT/legacy_v130_gen" "$OUT/legacy_v2_192.sav"
    echo "  sizes: $(wc -c < "$OUT/legacy_v1_126.sav") (v1), $(wc -c < "$OUT/legacy_v2_192.sav") (v2)"
    for mode in v1 v2; do
        if [ "$mode" = v1 ]; then src="$OUT/legacy_v1_126.sav"; else src="$OUT/legacy_v2_192.sav"; fi
        "$OUT/psp_save_tool" dump "$src" > "$OUT/psp_reads_$mode.txt"
        "$OUT/psp_save_tool" resave "$src" "$OUT/psp_migrated_${mode}_336.sav"
        "$OUT/ds_save_tool" dump "$OUT/psp_migrated_${mode}_336.sav" > "$OUT/ds_reads_migrated_$mode.txt"
        grep -v '^input_bytes=' "$OUT/psp_reads_$mode.txt" > "$OUT/psp_reads_${mode}_cmp.txt"
        grep -v '^input_bytes=' "$OUT/ds_reads_migrated_$mode.txt" > "$OUT/ds_reads_migrated_${mode}_cmp.txt"
        cmp "$OUT/psp_reads_${mode}_cmp.txt" "$OUT/ds_reads_migrated_${mode}_cmp.txt"
        echo "  $mode migrated to $(wc -c < "$OUT/psp_migrated_${mode}_336.sav") bytes; PSP and DS view it identically"
        grep -E "input_bytes|stage=|owner_name=|app_count=|secret_form=|weather=" "$OUT/psp_reads_$mode.txt" | sed 's/^/    /'
    done
else
    echo "  (skipped: $DS is not a git checkout; pass DS_REPO=...)"
fi

echo "== 4) REAL source/main_psp.c save_read_file()/save_write_file() on DS saves =="
"$ZIG" cc -O2 -std=gnu17 -I "$REPO/tools/psp_stub" -Dmain=psp_runtime_main \
    -c "$REPO/tools/psp_stub/psp_runtime.c" -o "$OUT/psp_runtime.o"
"$ZIG" cc -O2 -std=c99 -Wall -Wextra -Werror -DTREVOR_PSP_PORT -DPSP_HOST_TEST \
    -I "$REPO/tools/psp_stub" "$REPO/tools/save_io_test.c" "$OUT/psp_runtime.o" \
    "$REPO/source/game.c" "$REPO/source/gfx.c" -o "$OUT/save_io_test" -lpthread

run_io() {
    local mode="$1" src="$2"
    local dir="$OUT/io_$mode"
    rm -rf "$dir"; mkdir -p "$dir"
    cp "$src" "$dir/trevor_pet.sav"
    echo "-- main_psp.c loader mode=$mode (input $(wc -c < "$src") bytes) --"
    (cd "$dir" && "$OUT/save_io_test" "$mode") | tee "$OUT/io_$mode.log"
}

run_io v3 "$OUT/ds_v3.sav"
if [ -f "$OUT/legacy_v1_126.sav" ]; then
    run_io v1 "$OUT/legacy_v1_126.sav"
    run_io v2 "$OUT/legacy_v2_192.sav"
fi

echo "== comparing bytes written back by main_psp.c =="
"$OUT/ds_save_tool" advance "$OUT/ds_v3.sav" "$OUT/ds_after_continue.sav"
cmp "$OUT/io_v3/trevor_pet.sav" "$OUT/ds_after_continue.sav"
echo "  v3: main_psp.c wrote back the EXACT same 336 bytes as the DS core after CONTINUE + 1 room frame"
for mode in v1 v2; do
    if [ -f "$OUT/io_$mode/trevor_pet.sav" ]; then
        "$OUT/ds_save_tool" dump "$OUT/io_$mode/trevor_pet.sav" > "$OUT/ds_reads_io_$mode.txt"
        "$OUT/psp_save_tool" dump "$OUT/io_$mode/trevor_pet.sav" > "$OUT/psp_reads_io_$mode.txt"
        cmp "$OUT/ds_reads_io_$mode.txt" "$OUT/psp_reads_io_$mode.txt"
        echo "  $mode: main_psp.c wrote $(wc -c < "$OUT/io_$mode/trevor_pet.sav") bytes v3; DS and PSP import it identically"
        grep -E "stage=|owner_name=|app_count=" "$OUT/ds_reads_io_$mode.txt" | sed 's/^/    /'
    fi
done

echo "CROSS-SAVE TEST: ALL CHECKS PASSED"
