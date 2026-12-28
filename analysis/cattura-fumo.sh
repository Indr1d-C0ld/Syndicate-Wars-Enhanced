#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]]; then
    SWFX_SMOKE_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh 1280x720 ambiente >work/fumo.log
fi
log=work/gl/vga-ambiente-1280x720.log
grep -Eq '^GL smoke tick=124 fires=0 active=0 residual=[1-9]' "$log"
grep -q '^GL smoke tick=151 fires=0 active=0 residual=0 ' "$log"
# The captured buffers are bottom-up. Keep the same native pixels and
# camera crop in all three views, without painting over the street.
ffmpeg -y -loglevel error -i "$dir/fumo-090.bmp" -i "$dir/fumo-124.bmp" -i "$dir/fumo-151.bmp" \
    -filter_complex '[0:v]vflip,crop=544:306:368:189[a];[1:v]vflip,crop=544:306:368:189[b];[2:v]vflip,crop=544:306:368:189[c];[a][b][c]xstack=inputs=3:layout=0_0|548_0|1096_0:fill=0x10142b,format=rgb24' \
    -frames:v 1 grafica/vga-fumo-stradale.png
