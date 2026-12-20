#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]]; then
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 manovra >work/handle.log 2>&1
fi
python3 verifica-manovra.py work/handle.log
cp work/handle.log opengl/prove/manovra-1280x720.log
for i in 019 026 027 036 053 070 076; do
    ffmpeg -y -loglevel error -i "$dir/manovra-$i.bmp" -pix_fmt rgb24 "grafica/vga-manovra-$i.png"
done
ffmpeg -y -loglevel error -framerate 10 -start_number 19 -i "$dir/manovra-%03d.bmp" -frames:v 68 -vf 'crop=480:270:292:336,scale=1440:810:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/manovra.mp4
# Track the second agent while the native camera settles.
track=$(awk '/^GL stride frame=.*slot=2 / && n<46 {sub("y=","",$9);if(n==0)printf "%d",$9-99;else if(prev!=$9)printf "+%d*gte(n\\,%d)",$9-prev,n;prev=$9;n++}' work/handle.log)
ffmpeg -y -loglevel error -framerate 10 -start_number 19 -i "$dir/manovra-%03d.bmp" -filter_complex "[0:v]trim=end_frame=46,crop=236:186:328:$track,scale=708:558:flags=neighbor,split[a][b];[a]palettegen=reserve_transparent=0[p];[b][p]paletteuse=dither=none" -loop 0 grafica/manovra.gif
python3 verifica-manovra.py work/handle.log "$dir"
