#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_RUBBLE_TEST=1 SWFX_VGA_TEST=1 SWFX_WING_TEST=1
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/wing.log 2>&1
    SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/wing-spin.log 2>&1
fi
python3 verifica-ala.py work/wing.log work/wing-spin.log
cp work/wing.log opengl/prove/ala-1280x720.log
cp work/wing-spin.log opengl/prove/ala-rotazione-960x540.log
for i in 010 065 144 343;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-ala-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 351 \
    -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/ala.mp4
ffmpeg -y -loglevel error -i "$dir/ruin-%03d.bmp" \
    -vf 'select=eq(n\,10)+eq(n\,65)+eq(n\,144)+eq(n\,343),scale=512:288:flags=area,tile=2x2' \
    -frames:v 1 grafica/ala.png
