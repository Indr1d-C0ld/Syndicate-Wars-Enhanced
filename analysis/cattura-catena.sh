#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/chain-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 catena >work/catena-prova.log
cp work/catena-prova.log opengl/prove/catena-1280x720.log
for i in {0..90}; do test -s "$dir/chain-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/chain-%03d.bmp" -frames:v 91 \
  -vf 'crop=512:288:20:52,scale=1024:576:flags=lanczos' -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/catena.mp4
for i in 010 030 090; do
  ffmpeg -y -loglevel error -i "$dir/chain-$i.bmp" -pix_fmt rgb24 "grafica/catena-$i.png"
done
