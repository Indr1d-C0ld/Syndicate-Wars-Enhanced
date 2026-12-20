#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/corsa-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 corsa >work/corsa.log
cp work/corsa.log opengl/prove/corsa-1280x720.log
python3 verifica-corsa.py
for i in 062 063 064 065 066 068 071; do
    ffmpeg -y -loglevel error -i "$dir/corsa-$i.bmp" -pix_fmt rgb24 "grafica/vga-corsa-$i.png"
done
ffmpeg -y -loglevel error -i grafica/vga-corsa-063.png -i grafica/vga-corsa-068.png \
    -filter_complex '[0]crop=184:172:430:336[a];[1]crop=184:172:430:336[b];[a][b]hstack,scale=1104:516:flags=neighbor' \
    -frames:v 1 grafica/corsa-anteprima.png
ffmpeg -y -loglevel error -framerate 10 -start_number 24 -i "$dir/corsa-%03d.bmp" -frames:v 72 \
    -vf 'crop=480:270:352:266,scale=1440:810:flags=neighbor' -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/corsa.mp4
