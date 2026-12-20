#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/ruin-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/demolizione.log
cp work/demolizione.log opengl/prove/demolizione-1280x720.log
for i in {0..210}; do test -s "$dir/ruin-$(printf '%03d' "$i").bmp"; done
for i in 015 024 055 080 100 130 170 210; do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/crollo-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 211 \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/crollo.mp4
ffmpeg -y -loglevel error -i grafica/crollo.mp4 \
    -vf 'select=eq(n\,24)+eq(n\,80)+eq(n\,130)+eq(n\,210),scale=600:-2,tile=2x2' \
    -frames:v 1 grafica/crollo-anteprima.png
