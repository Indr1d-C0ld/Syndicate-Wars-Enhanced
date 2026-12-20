#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_RUBBLE_TEST=1 SWFX_VGA_TEST=1
    ./verifica-gl.sh 960x540 demolizione >work/tip-full.log 2>&1
    export SWFX_WING_TEST=1 SWFX_ROOM_HIT=1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/tip-spin.log 2>&1
    ./verifica-gl.sh 1280x720 demolizione >work/tip.log 2>&1
    SWFX_PANEL_CLIP=1 SWFX_TOPPLE_VIEW=1 ./verifica-gl.sh 1280x720 demolizione >work/wide.log 2>&1
fi
python3 verifica-facciata.py work/tip-full.log
python3 verifica-impatto-urbano.py work/tip-full.log
python3 verifica-inclinazione.py work/tip-full.log
for prova in ala vani propagazione solai inclinazione;do
    python3 "verifica-$prova.py" work/tip.log work/tip-spin.log work/wide.log
done
for run in tip-full tip tip-spin wide;do
    cp "work/$run.log" "opengl/prove/inclinazione-$run.log"
done
for i in 168 196 215 228 244 267 300;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-torre-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 351 \
    -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/torre.mp4
ffmpeg -y -loglevel error -framerate 8 -start_number 158 -i "$dir/ruin-%03d.bmp" -frames:v 156 \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/torre-rallentata.mp4
ffmpeg -y -loglevel error -i "$dir/ruin-%03d.bmp" \
    -vf 'select=eq(n\,168)+eq(n\,215)+eq(n\,244)+eq(n\,300),crop=768:632:252:44,scale=480:395:flags=area,tile=2x2:padding=3' \
    -frames:v 1 grafica/torre.png
