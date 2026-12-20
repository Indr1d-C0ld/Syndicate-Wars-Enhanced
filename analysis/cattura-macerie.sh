#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_RUBBLE_TEST=1 SWFX_VGA_TEST=1
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/city-trial2.log 2>&1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/city-spin.log 2>&1
fi
python3 verifica-impatto-urbano.py work/city-trial2.log work/city-spin.log
python3 verifica-facciata.py work/city-trial2.log work/city-spin.log
cp work/city-trial2.log opengl/prove/macerie-1280x720.log
cp work/city-spin.log opengl/prove/macerie-rotazione-960x540.log
for i in 018 088 125 205;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-macerie-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 211 \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/macerie.mp4
ffmpeg -y -loglevel error -i "$dir/ruin-%03d.bmp" \
    -vf 'select=eq(n\,18)+eq(n\,88)+eq(n\,125)+eq(n\,205),scale=512:288:flags=area,tile=2x2' \
    -frames:v 1 grafica/macerie.png
