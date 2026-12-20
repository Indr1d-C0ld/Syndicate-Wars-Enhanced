#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/shot-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 spari >work/shot.log
cp work/shot.log opengl/prove/spari-1280x720.log
for i in {15..89}; do test -s "$dir/shot-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 12 -start_number 15 -i "$dir/shot-%03d.bmp" -frames:v 75 \
    -vf "crop=736:414:12:60,scale=1280:720:flags=lanczos" \
    -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/spari.mp4
for i in 018 033 036 048 063 078; do
    ffmpeg -y -loglevel error -i "$dir/shot-$i.bmp" -pix_fmt rgb24 "grafica/spari-$i.png"
done
python3 verifica-spari.py
