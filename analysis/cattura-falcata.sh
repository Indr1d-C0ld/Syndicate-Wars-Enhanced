#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]]; then
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 falcata >work/falcata.log 2>&1
fi
python3 verifica-falcata-gl.py work/falcata.log "$dir"
cp work/falcata.log opengl/prove/falcata-1280x720.log
for i in 041 044 049 051 055 079 082 084; do
    ffmpeg -y -loglevel error -i "$dir/falcata-$i.bmp" -pix_fmt rgb24 "grafica/vga-falcata-$i.png"
done
ffmpeg -y -loglevel error -framerate 12 -start_number 17 -i "$dir/falcata-%03d.bmp" -frames:v 79 -vf 'crop=480:270:290:336,scale=1440:810:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/falcata.mp4
ffmpeg -y -loglevel error -framerate 12 -start_number 49 -i "$dir/falcata-%03d.bmp" -filter_complex '[0:v]trim=end_frame=12,crop=222:178:334:420,scale=666:534:flags=neighbor,split[a][b];[a]palettegen=reserve_transparent=0[p];[b][p]paletteuse=dither=none' -loop 0 grafica/falcata.gif
