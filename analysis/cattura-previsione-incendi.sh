#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
if [[ $# -gt 1 || ( $# -eq 1 && $1 != --esporta ) ]]; then
    echo "Uso: $0 [--esporta]" >&2
    exit 2
fi
mode=1280x720
dir=work/gl/$mode
if [[ $# == 0 ]]; then
    SWFX_VGA_TEST=1 SWFX_SMOKE_TEST=1 SWFX_WATCH_TEST=1 ./verifica-gl.sh "$mode" ambiente
fi
log=work/gl/vga-ambiente-$mode.log
grep -q '^GL watch tick=14 mode=1 flame=1 risk=2 charged=2 ' "$log"
grep -q '^GL watch tick=136 .* pixels=0 HUD mismatches=0$' "$log"
test "$(grep -c '^GL watch .* HUD mismatches=0$' "$log")" = 8
# Same street and camera at each step. Preserve the game's native pixels.
inputs=()
for tick in 014 060 090 100 116 124; do inputs+=(-i "$dir/fuoco-$tick.bmp"); done
ffmpeg -y -loglevel error "${inputs[@]}" -filter_complex \
    '[0:v]vflip,crop=432:226:422:230[a];[1:v]vflip,crop=432:226:422:230[b];[2:v]vflip,crop=432:226:422:230[c];
     [3:v]vflip,crop=432:226:422:230[d];[4:v]vflip,crop=432:226:422:230[e];[5:v]vflip,crop=432:226:422:230[f];
     [a][b][c][d][e][f]xstack=inputs=6:layout=0_0|436_0|872_0|0_230|436_230|872_230:fill=0x10142b,format=rgb24' \
    -frames:v 1 grafica/vga-previsione-incendi.png
