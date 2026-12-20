#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
for pair in 1:convenzionale 2:incendiaria 3:plasma 4:elettromagnetica; do
    tag=vga-${pair#*:}
    rm -f "$dir"/flash-???.bmp
    SWFX_VGA_TEST=1 SWFX_PANEL_CLIP=1 SWFX_PROFILO=${pair%:*} ./verifica-gl.sh 1280x720 lampo >"work/$tag.log"
    cp "work/$tag.log" "opengl/prove/$tag-1280x720.log"
    for i in 030 034; do
        ffmpeg -y -loglevel error -i "$dir/flash-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 8 -start_number 20 -i "$dir/flash-%03d.bmp" -frames:v 40 \
        -vf 'crop=640:360:12:20' -c:v libx264 -crf 12 -pix_fmt yuv420p "work/$tag.mp4"
done
ffmpeg -y -loglevel error -i work/vga-convenzionale.mp4 -i work/vga-incendiaria.mp4 \
    -i work/vga-plasma.mp4 -i work/vga-elettromagnetica.mp4 \
    -filter_complex 'xstack=inputs=4:layout=0_0|w0_0|0_h0|w0_h0' \
    -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart grafica/vga.mp4
ffmpeg -y -loglevel error -i grafica/scoppio-convenzionale-030.png -i grafica/vga-convenzionale-030.png \
    -filter_complex '[0]crop=456:270:20:80[a];[1]crop=456:270:20:80[b];[a][b]hstack' \
    -frames:v 1 grafica/vga-anteprima.png
