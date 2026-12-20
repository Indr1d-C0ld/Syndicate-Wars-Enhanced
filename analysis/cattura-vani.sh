#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_RUBBLE_TEST=1 SWFX_VGA_TEST=1 SWFX_WING_TEST=1 SWFX_ROOM_HIT=1
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/deck.log 2>&1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/deck-spin.log 2>&1
fi
python3 verifica-ala.py work/deck.log work/deck-spin.log
python3 verifica-vani.py work/deck.log work/deck-spin.log
python3 verifica-propagazione.py work/deck.log work/deck-spin.log
python3 verifica-solai.py work/deck.log work/deck-spin.log
cp work/deck.log opengl/prove/vani-1280x720.log
cp work/deck-spin.log opengl/prove/vani-rotazione-960x540.log
for i in 102 110 122 134 105 108 120 124 144 153;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-vani-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 351 \
    -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/vani.mp4
ffmpeg -y -loglevel error -framerate 12 -start_number 80 -i "$dir/ruin-%03d.bmp" -frames:v 103 \
    -vf 'crop=640:360:278:108,scale=1280:720:flags=neighbor' \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/vani-dettaglio.mp4
ffmpeg -y -loglevel error -i grafica/vga-vani-120.png \
    -vf 'crop=800:480:214:64' -frames:v 1 grafica/vani.png
ffmpeg -y -loglevel error -i "$dir/ruin-%03d.bmp" \
    -vf 'select=eq(n\,108)+eq(n\,124)+eq(n\,144)+eq(n\,153),crop=768:576:220:60,scale=512:384:flags=area,tile=2x2:padding=2' \
    -frames:v 1 grafica/impianti.png
ffmpeg -y -loglevel error -framerate 8 -start_number 94 -i "$dir/ruin-%03d.bmp" -frames:v 74 \
    -vf 'crop=640:360:286:74,scale=1280:720:flags=neighbor' \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/solai.mp4
ffmpeg -y -loglevel error -i "$dir/ruin-%03d.bmp" \
    -vf 'select=eq(n\,102)+eq(n\,110)+eq(n\,122)+eq(n\,134),crop=560:390:330:60,tile=2x2:padding=3' \
    -frames:v 1 grafica/solai.png
