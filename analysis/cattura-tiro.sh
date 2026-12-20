#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/tiro-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 tiro >work/tiro-test2.log
cp work/tiro-test2.log opengl/prove/tiro-1280x720.log
python3 verifica-tiro.py
for i in 038 039 062 063 064 065; do
    ffmpeg -y -loglevel error -i "$dir/tiro-$i.bmp" -pix_fmt rgb24 "grafica/vga-tiro-$i.png"
done
ffmpeg -y -loglevel error -i grafica/vga-tiro-063.png -vf 'crop=384:216:416:300,scale=1152:648:flags=neighbor' -frames:v 1 grafica/tiro-anteprima.png
ffmpeg -y -loglevel error -framerate 10 -start_number 24 -i "$dir/tiro-%03d.bmp" -frames:v 72 \
    -vf 'crop=480:270:352:266,scale=1440:810:flags=neighbor' -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/tiro.mp4
