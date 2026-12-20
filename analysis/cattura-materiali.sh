#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]];then
    export SWFX_VGA_TEST=1 SWFX_PANEL_CLIP=1 SWFX_SCAR_MATERIAL=1 SWFX_ROOM_ZOOM=2
    for run in caldo:4 freddo:3; do
        dir=work/materiali-${run%:*}
        mkdir -p "$dir"
        SWFX_FRONTAGE=${run#*:} ./verifica-gl.sh 1280x720 impronte >"$dir.log" 2>&1
        cp work/gl/1280x720/scar-???.bmp "$dir/"
    done
fi
python3 verifica-materiali.py work/materiali-{freddo,caldo}.log
cp work/materiali-{freddo,caldo}.log opengl/prove/
ffmpeg -y -loglevel error -framerate 12 -i work/materiali-freddo/scar-%03d.bmp \
    -framerate 12 -i work/materiali-caldo/scar-%03d.bmp \
    -filter_complex '[0]crop=784:640:380:64[a];[1]crop=784:640:380:64[b];[a][b]hstack' \
    -frames:v 211 -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/materiali.mp4
ffmpeg -y -loglevel error -framerate 8 -i work/materiali-caldo/scar-%03d.bmp \
    -frames:v 211 -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/materiali-lento.mp4
ffmpeg -y -loglevel error -i work/materiali-caldo/scar-%03d.bmp \
    -vf 'select=eq(n\,22)+eq(n\,51)+eq(n\,83)+eq(n\,206),crop=736:540:410:136,tile=2x2:padding=4' \
    -frames:v 1 grafica/materiali.png
ffmpeg -y -loglevel error -i work/materiali-freddo/scar-051.bmp -i work/materiali-caldo/scar-051.bmp \
    -filter_complex '[0]crop=784:640:380:64[a];[1]crop=784:640:380:64[b];[a][b]hstack' \
    -frames:v 1 grafica/materiali-confronto.png
