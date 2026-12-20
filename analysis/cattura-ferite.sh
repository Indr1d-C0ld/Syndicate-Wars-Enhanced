#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/ferite-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 ferite >work/ferite.log
cp work/ferite.log opengl/prove/ferite-1280x720.log
python3 verifica-ferite.py
for i in 024 034 050 054 074 090; do
    ffmpeg -y -loglevel error -i "$dir/ferite-$i.bmp" -pix_fmt rgb24 "grafica/vga-ferite-$i.png"
done
ffmpeg -y -loglevel error -i grafica/vga-ferite-024.png -i grafica/vga-ferite-054.png \
    -filter_complex '[0]crop=174:150:440:366[a];[1]crop=174:150:440:366[b];[a][b]hstack,scale=1044:450:flags=neighbor' \
    -frames:v 1 grafica/ferite-anteprima.png
ffmpeg -y -loglevel error -framerate 10 -start_number 24 -i "$dir/ferite-%03d.bmp" -frames:v 72 \
    -vf 'crop=480:270:352:266,scale=1440:810:flags=neighbor' -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/ferite.mp4
