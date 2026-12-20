#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_VGA_TEST=1 SWFX_RUBBLE_TEST=1
    ./verifica-gl.sh 960x540 demolizione >work/onda-full.log 2>&1
    SWFX_PANEL_CLIP=1 SWFX_PROFILO=1 SWFX_PRESSURE_POWER=166 ./verifica-gl.sh 1280x720 pressione >work/onda-burst.log 2>&1
    export SWFX_WING_TEST=2 SWFX_ROOM_HIT=1
    ./verifica-gl.sh 960x540 demolizione >work/onda-lato2.log 2>&1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/onda-lato2-spin.log 2>&1
    export SWFX_WING_TEST=1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/onda-spin.log 2>&1
    SWFX_TOPPLE_VIEW=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/onda.log 2>&1
fi
python3 verifica-onda.py work/onda-burst.log work/onda-full.log work/onda.log work/onda-spin.log work/onda-lato2{,-spin}.log
python3 verifica-facciata.py work/onda-full.log
for prova in ala vani propagazione solai inclinazione;do
    python3 "verifica-$prova.py" work/onda.log work/onda-spin.log
done
cp work/onda{,-spin,-full,-burst,-lato2,-lato2-spin}.log opengl/prove/
for i in 030 036;do
    ffmpeg -y -loglevel error -i "$dir/flash-$i.bmp" -pix_fmt rgb24 "grafica/vga-onda-$i.png"
done
for i in 212 230;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-onda-$i.png"
done
ffmpeg -y -loglevel error -framerate 10 -start_number 20 -i "$dir/flash-%03d.bmp" -frames:v 74 \
    -vf 'crop=512:288:12:46,scale=1536:864:flags=neighbor' \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/onda.mp4
ffmpeg -y -loglevel error -framerate 10 -start_number 156 -i "$dir/ruin-%03d.bmp" -frames:v 186 \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/onda-torre.mp4
ffmpeg -y -loglevel error -i "$dir/flash-%03d.bmp" \
    -vf 'select=eq(n\,30)+eq(n\,33)+eq(n\,36)+eq(n\,45),crop=480:270:18:54,tile=2x2:padding=3' \
    -frames:v 1 grafica/onda.png
