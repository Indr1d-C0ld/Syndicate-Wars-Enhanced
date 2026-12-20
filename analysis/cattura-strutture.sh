#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_VGA_TEST=1 SWFX_PANEL_CLIP=1
    SWFX_LATO=1 SWFX_BREACH_FIRE=1 ./verifica-gl.sh 1280x720 breccia >work/frame-left.log 2>&1
    ./verifica-gl.sh 1280x720 demolizione >work/frame-ruin.log 2>&1
fi
python3 verifica-strutture.py work/frame-{left,ruin}.log
cp work/frame-left.log opengl/prove/strutture-1280x720.log
cp work/frame-ruin.log opengl/prove/polveri-1280x720.log
for f in breach-028 breach-047 breach-090 breach-116 breach-132 breach-162 breach-210 ruin-080 ruin-130 ruin-210;do
    ffmpeg -y -loglevel error -i "$dir/$f.bmp" -pix_fmt rgb24 "grafica/vga-$f.png"
done
ffmpeg -y -loglevel error -framerate 15 -start_number 18 -i "$dir/breach-%03d.bmp" -frames:v 193 -vf 'crop=416:234:12:46,scale=1248:702:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/strutture.mp4
ffmpeg -y -loglevel error -framerate 15 -i "$dir/ruin-%03d.bmp" -frames:v 211 -c:v libx264 -crf 12 -pix_fmt yuv420p -movflags +faststart grafica/polveri.mp4
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream
ffmpeg -loglevel error -framerate 15 -start_number 25 -i "$dir/breach-%03d.bmp" -vf 'trim=end_frame=186,select=not(mod(n\,2)),crop=288:196:68:52,scale=576:392:flags=neighbor' -fps_mode passthrough -pix_fmt rgb24 -f rawvideo - | \
    work/vga-stream | ffmpeg -y -loglevel error -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 15/2 -i - -loop 0 grafica/strutture.gif
python3 verifica-strutture.py --gif
