#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/arti-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 arti >work/arti.log
cp work/arti.log opengl/prove/arti-1280x720.log
python3 verifica-arti.py
for i in 025 030 043 048 061 066 079 083; do
    ffmpeg -y -loglevel error -i "$dir/arti-$i.bmp" -pix_fmt rgb24 "grafica/vga-arti-$i.png"
done
ffmpeg -y -loglevel error -i grafica/vga-arti-048.png -i grafica/vga-arti-066.png -i grafica/vga-arti-083.png \
    -filter_complex '[0]crop=168:158:440:358[a];[1]crop=168:158:440:358[b];[2]crop=168:158:440:358[c];[a][b][c]hstack=inputs=3,scale=1260:395:flags=neighbor' \
    -frames:v 1 grafica/arti-anteprima.png
ffmpeg -y -loglevel error -framerate 10 -start_number 24 -i "$dir/arti-%03d.bmp" -frames:v 72 \
    -vf 'crop=352:198:414:310,scale=1408:792:flags=neighbor' -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/arti.mp4
