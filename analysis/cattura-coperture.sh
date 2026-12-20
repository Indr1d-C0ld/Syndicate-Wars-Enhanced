#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
SWFX_PANEL_CLIP=1 SWFX_COVER_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh 1280x720 spari >work/cover-vga.log
grep -E '^GL cover |^GL VGA |^GL shot frame=(96|126|156|186|216) ' work/cover-vga.log >opengl/prove/coperture.txt
ffmpeg -y -loglevel error -framerate 12 -start_number 15 -i "$dir/shot-%03d.bmp" -frames:v 75 \
    -vf "crop=800:450:24:48,scale=1600:900:flags=neighbor" \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/coperture.mp4
