#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/rooms-???.bmp
SWFX_BURN_CLIP=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 interni >work/interni-prova.log
cp work/interni-prova.log opengl/prove/interni-1280x720.log
for i in {0..210}; do test -s "$dir/rooms-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/rooms-%03d.bmp" -frames:v 211 \
  -vf 'crop=512:288:20:30,scale=1024:576:flags=lanczos' -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/interni.mp4
ffmpeg -y -loglevel error -framerate 15 -i "$dir/rooms-%03d.bmp" -frames:v 211 \
  -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/piazza.mp4
for i in 009 016 030 031 050 058 080 090 115 190 210; do
  ffmpeg -y -loglevel error -i "$dir/rooms-$i.bmp" -pix_fmt rgb24 "grafica/interni-$i.png"
done
python3 verifica-interni.py
