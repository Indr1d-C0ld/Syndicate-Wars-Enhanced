#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
SWFX_NAV_TEST=1 SWFX_RIPARO=3 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 riparo >work/nav-film.log
log=work/gl/vga-riparo-1280x720.log
grep -E '^GL (route |approach |formation |VGA )' "$log" >opengl/prove/aggiramento.txt
awk '/^GL formation /{split($6,a,"="); if(a[2]<15)slot[$4]=1} END{exit(length(slot)!=4)}' "$log"
ffmpeg -y -loglevel error -framerate 16 -start_number 0 -i "$dir/riparo-%03d.bmp" -frames:v 96 \
    -vf "crop=896:504:112:126,scale=1792:1008:flags=neighbor" \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/aggiramento.mp4
