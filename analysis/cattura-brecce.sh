#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:sinistra 2:destra 3:estensione; do
    tag=breccia-${pair#*:}
    rm -f "$dir"/breach-???.bmp
    SWFX_SCAR_MATERIAL=1 SWFX_LATO=${pair%:*} SWFX_PANEL_CLIP=1 \
        ./verifica-gl.sh 1280x720 breccia >"work/$tag.log"
    cp "work/$tag.log" "opengl/prove/$tag-1280x720.log"
    for i in {0..90}; do test -s "$dir/breach-$(printf '%03d' "$i").bmp"; done
    for i in 028 038 047 058 065 090; do
        ffmpeg -y -loglevel error -i "$dir/breach-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 12 -i "$dir/breach-%03d.bmp" -frames:v 91 \
        -vf 'crop=352:198:34:80,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
ffmpeg -y -loglevel error -i grafica/breccia-sinistra.mp4 -i grafica/breccia-destra.mp4 \
    -filter_complex 'hstack=inputs=2' -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/brecce.mp4
python3 verifica-brecce.py
