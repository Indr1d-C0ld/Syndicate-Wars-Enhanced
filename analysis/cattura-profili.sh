#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:convenzionale 2:incendiaria 3:plasma 4:elettromagnetica; do
    tag=scoppio-${pair#*:}
    rm -f "$dir"/flash-???.bmp
    SWFX_PANEL_CLIP=1 SWFX_PROFILO=${pair%:*} ./verifica-gl.sh 1280x720 lampo >"work/$tag.log"
    cp "work/$tag.log" "opengl/prove/$tag-1280x720.log"
    for i in {20..59}; do test -s "$dir/flash-$(printf '%03d' "$i").bmp"; done
    for i in 025 030 034 041 059; do
        ffmpeg -y -loglevel error -i "$dir/flash-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 8 -start_number 20 -i "$dir/flash-%03d.bmp" -frames:v 40 \
        -vf 'crop=640:360:12:20,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
ffmpeg -y -loglevel error -i grafica/scoppio-convenzionale.mp4 -i grafica/scoppio-incendiaria.mp4 \
    -i grafica/scoppio-plasma.mp4 -i grafica/scoppio-elettromagnetica.mp4 \
    -filter_complex 'xstack=inputs=4:layout=0_0|w0_0|0_h0|w0_h0' \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/profili.mp4
ffmpeg -y -loglevel error -i grafica/profili.mp4 -vf 'select=eq(n\,10),scale=1088:-2' \
    -frames:v 1 grafica/profili-anteprima.png
python3 verifica-profili.py
ffmpeg -y -loglevel error -i grafica/scoppio-convenzionale-059.png -i grafica/scoppio-incendiaria-059.png \
    -i grafica/scoppio-plasma-059.png -i grafica/scoppio-elettromagnetica-059.png \
    -filter_complex '[0]crop=456:220:32:122[a];[1]crop=456:220:32:122[b];[2]crop=456:220:32:122[c];[3]crop=456:220:32:122[d];[a][b][c][d]xstack=inputs=4:layout=0_0|w0_0|0_h0|w0_h0' \
    -frames:v 1 grafica/profili-residui.png
