#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]]; then
    unset SWFX_NO_SPILL
    export SWFX_PANEL_CLIP=1
    ./verifica-gl.sh 1280x720 ballistica >work/ball.log 2>&1
    SWFX_NO_SPILL=1 ./verifica-gl.sh 1280x720 ballistica >work/ball-off.log 2>&1
    SWFX_VGA_TEST=1 ./verifica-gl.sh 1280x720 spari >work/ball-surface.log 2>&1
fi
python3 verifica-balistica.py work/ball-off.log --off
cp work/ball.log opengl/prove/ballistica-1280x720.log
cp work/ball-surface.log opengl/prove/ballistica-materiali.log
for f in buio-035 ballistica-035 ballistica-029 ballistica-043 ballistica-066 ballistica-088 shot-020 shot-035 shot-050 shot-065 shot-080;do
    ffmpeg -y -loglevel error -i "$dir/$f.bmp" -pix_fmt rgb24 "grafica/vga-$f.png"
done
ffmpeg -y -loglevel error -framerate 12 -start_number 27 -i "$dir/ballistica-%03d.bmp" -filter_complex '[0:v]trim=end_frame=48,crop=242:186:326:420,scale=726:558:flags=neighbor,split[a][b];[a]palettegen=reserve_transparent=0[p];[b][p]paletteuse=dither=none' -loop 0 grafica/ballistica.gif
python3 verifica-balistica.py work/ball.log --pixels
ffmpeg -y -loglevel error -framerate 12 -start_number 26 -i "$dir/ballistica-%03d.bmp" -framerate 12 -start_number 15 -i "$dir/shot-%03d.bmp" -filter_complex '[0:v]trim=end_frame=70,crop=480:270:292:336,setpts=PTS-STARTPTS[a];[1:v]trim=end_frame=75,crop=480:270:134:58,setpts=PTS-STARTPTS[b];[a][b]concat=n=2:v=1:a=0,scale=1440:810:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/ballistica.mp4
