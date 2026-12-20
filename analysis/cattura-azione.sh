#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for profile in azione ambiente; do
    tag=action
    if [[ $profile == ambiente ]]; then tag=city; fi
    SWFX_GL_CAPTURE=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 "$profile" >"work/$profile-prova.log"
    cp "work/$profile-prova.log" "opengl/prove/$profile-1280x720.log"
    for i in {0..90}; do test -s "$dir/$tag-$(printf '%03d' "$i").bmp"; done
    ffmpeg -y -loglevel error -framerate 15 -i "$dir/$tag-%03d.bmp" -frames:v 91 \
        -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart "grafica/$profile.mp4"
    if [[ $profile == azione ]]; then stills="002 010 018 026 042 055"; else stills="002 040"; fi
    for i in $stills; do
        ffmpeg -y -loglevel error -i "$dir/$tag-$i.bmp" -pix_fmt rgb24 "grafica/$profile-$i.png"
    done
done
