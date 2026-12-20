#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 residui >work/residui.log
cp work/residui.log opengl/prove/residui-1280x720.log
for i in 025 043 057 069 088 094; do
    ffmpeg -y -loglevel error -i "$dir/residui-$i.bmp" -pix_fmt rgb24 "grafica/vga-residui-$i.png"
done
ffmpeg -y -loglevel error -i grafica/vga-residui-057.png -i grafica/vga-residui-094.png \
    -filter_complex '[0]crop=204:168:430:368[a];[1]crop=204:168:430:368[b];[a][b]hstack,scale=1224:504:flags=neighbor' \
    -frames:v 1 grafica/residui-anteprima.png
ffmpeg -y -loglevel error -framerate 10 -start_number 24 -i "$dir/residui-%03d.bmp" -frames:v 72 \
    -vf 'crop=384:216:380:324,scale=1536:864:flags=neighbor' -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/residui.mp4
