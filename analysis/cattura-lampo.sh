#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/flash-???.bmp
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 lampo >work/lampo.log
cp work/lampo.log opengl/prove/lampo-1280x720.log
for i in {20..59}; do test -s "$dir/flash-$(printf '%03d' "$i").bmp"; done
for i in 025 026 028 030 034 041 059; do
    ffmpeg -y -loglevel error -i "$dir/flash-$i.bmp" -pix_fmt rgb24 "grafica/lampo-$i.png"
done
ffmpeg -y -loglevel error -framerate 8 -start_number 20 -i "$dir/flash-%03d.bmp" -frames:v 40 \
    -vf 'crop=608:342:16:54,scale=1216:684:flags=lanczos' \
    -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/lampo.mp4
ffmpeg -y -loglevel error -i grafica/lampo.mp4 \
    -vf 'select=eq(n\,6)+eq(n\,10)+eq(n\,14)+eq(n\,21),scale=540:-2,tile=2x2' \
    -frames:v 1 grafica/lampo-anteprima.png
