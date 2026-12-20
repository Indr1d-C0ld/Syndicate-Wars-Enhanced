#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:sinistra 2:destra; do
    tag=incendio-${pair#*:}
    rm -f "$dir"/breach-???.bmp
    SWFX_SCAR_MATERIAL=1 SWFX_LATO=${pair%:*} SWFX_PANEL_CLIP=1 SWFX_BREACH_FIRE=1 \
        ./verifica-gl.sh 1280x720 breccia >"work/$tag.log"
    log=work/$tag.log
    if [[ $pair == 1:* ]]; then source=01; mid=1b; weak=10; all=3b; end=30; pieces=10; jets=0
    else source=20; mid=36; weak=02; all=3f; end=0b; pieces=12; jets=3; fi
    grep -q "GL heat frame=250 burnt=$source weak=00 ejected=00" "$log"
    grep -Eq "GL heat frame=300 .*weak=$weak ejected=$source .*blasts=1" "$log"
    grep -q "GL scars frame=300 sites=1 hits=5 chips=13" "$log"
    grep -Eq "GL heat frame=3[34]0 burnt=$mid .*jets=[1-9].*smoke=[1-9]" "$log"
    grep -q "GL heat frame=480 burnt=$all weak=$end ejected=$source jets=$jets" "$log"
    grep -q "GL partial frame=480 planned=$all open=$all panels=$pieces falling=0 settled=$pieces native=0" "$log"
    grep -Eq "GL FX frame=480 .*HUD mismatches=0" "$log"
    cp "$log" "opengl/prove/$tag-1280x720.log"
    for i in {85..210}; do test -s "$dir/breach-$(printf '%03d' "$i").bmp"; done
    for i in 090 100 116 133 150 210; do
        ffmpeg -y -loglevel error -i "$dir/breach-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 12 -start_number 85 -i "$dir/breach-%03d.bmp" -frames:v 126 \
        -vf 'crop=352:198:34:80,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
ffmpeg -y -loglevel error -i grafica/incendio-sinistra.mp4 -i grafica/incendio-destra.mp4 \
    -filter_complex 'hstack=inputs=2' -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/incendi.mp4
ffmpeg -y -loglevel error -i grafica/incendi.mp4 \
    -vf 'select=eq(n\,31)+eq(n\,65),scale=960:-2,tile=1x2' -frames:v 1 grafica/incendi-anteprima.png
python3 verifica-incendi.py
