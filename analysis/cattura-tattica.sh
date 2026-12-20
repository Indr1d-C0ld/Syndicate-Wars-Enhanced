#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
SWFX_TACTICAL_TEST=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 riparo >work/tactical-film.log
log=work/gl/vga-riparo-1280x720.log
grep -E '^GL (London |tactical |brace |VGA )' "$log" >opengl/prove/tattica.txt
grep -q "^GL London walls=12 pass=9 flank=12 other=3" "$log"
awk '/^GL tactical /{split($4,a,"="); if(a[2]>=120)n++} END{exit(n!=2)}' "$log"
ffmpeg -y -loglevel error -framerate 12 -start_number 17 -i "$dir/riparo-%03d.bmp" -frames:v 58 \
    -vf "crop=672:378:220:164,scale=1344:756:flags=neighbor" \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/tattica.mp4
