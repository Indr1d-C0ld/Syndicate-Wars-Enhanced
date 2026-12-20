#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:vetro 2:cemento 3:metallo; do
    tag=impronte-${pair#*:}
    rm -f "$dir"/scar-???.bmp
    SWFX_SCAR_MATERIAL=${pair%:*} SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 impronte >"work/$tag.log"
    cp "work/$tag.log" "opengl/prove/$tag-1280x720.log"
    for i in {0..90}; do test -s "$dir/scar-$(printf '%03d' "$i").bmp"; done
    for i in 025 045 052 065 090; do
        ffmpeg -y -loglevel error -i "$dir/scar-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 12 -i "$dir/scar-%03d.bmp" -frames:v 91 \
        -vf 'crop=352:198:34:80,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
python3 verifica-impronte.py
