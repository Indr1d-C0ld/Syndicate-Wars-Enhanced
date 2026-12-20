#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
SWFX_PANEL_CLIP=1 SWFX_BENCH_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh 1280x720 spari >work/bench-vga.log
grep -E '^GL VGA |^GL shot frame=(96|126|156|186|216) ' work/bench-vga.log >opengl/prove/officina.txt
ffmpeg -y -loglevel error -framerate 12 -start_number 15 -i "$dir/shot-%03d.bmp" -frames:v 75 \
    -vf "crop=736:414:12:60,scale=1472:828:flags=neighbor" \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/officina-impatti.mp4
