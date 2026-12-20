#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:sinistra 2:destra; do
    tag=flessione-${pair#*:}
    rm -f "$dir"/breach-???.bmp
    SWFX_SCAR_MATERIAL=3 SWFX_LATO=${pair%:*} SWFX_PANEL_CLIP=1 \
        ./verifica-gl.sh 1280x720 breccia >"work/$tag.log"
    log=work/$tag.log
    grep -Eq 'GL hinge frame=130 held=2 tilt=0\.[1-9]' "$log"
    grep -q 'GL hinge frame=170 held=4' "$log"
    grep -q 'GL hinge frame=180 held=2' "$log"
    grep -q 'GL hinge frame=190 held=0' "$log"
    grep -Eq 'GL partial frame=240 .*panels=6 falling=0 settled=6 native=0' "$log"
    cp "$log" "opengl/prove/$tag-1280x720.log"
    for i in {28..90}; do test -s "$dir/breach-$(printf '%03d' "$i").bmp"; done
    for i in 035 038 055 063 090; do
        ffmpeg -y -loglevel error -i "$dir/breach-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 8 -start_number 28 -i "$dir/breach-%03d.bmp" -frames:v 63 \
        -vf 'crop=320:180:48:88,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
ffmpeg -y -loglevel error -i grafica/flessione-sinistra.mp4 -i grafica/flessione-destra.mp4 \
    -filter_complex 'hstack=inputs=2' -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/flessione.mp4
ffmpeg -y -loglevel error -i grafica/flessione.mp4 \
    -vf 'select=eq(n\,27)+eq(n\,35)+eq(n\,62),scale=960:-2,tile=1x3' -frames:v 1 grafica/flessione-anteprima.png
