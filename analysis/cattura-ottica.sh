#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/optics-???.bmp
SWFX_GL_CAPTURE=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 ottica >work/ottica-prova.log
cp work/ottica-prova.log opengl/prove/ottica-1280x720.log
for i in {0..90}; do test -s "$dir/optics-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/optics-%03d.bmp" -frames:v 91 \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/ottica.mp4
ffmpeg -y -loglevel error -i "$dir/optics-012.bmp" -pix_fmt rgb24 grafica/ottica-scoppio.png
for i in 60 120 240; do
    ffmpeg -y -loglevel error -i "$dir/ottica-$i.bmp" -pix_fmt rgb24 "grafica/ottica-$i.png"
done
