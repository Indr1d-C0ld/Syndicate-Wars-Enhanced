#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
for n in 1 2 3 4 55 166;do
    style=$n;power=100;target=1
    if ((n>4));then style=1;power=$n;fi
    if ((n==4));then target=4;fi
    root=work/front-$n
    if [[ ${1:-} != --esporta ]];then
        mkdir -p "$root"
        SWFX_PROFILO=$style SWFX_BERSAGLIO=$target SWFX_PRESSURE_POWER=$power SWFX_PANEL_CLIP=1 \
            ./verifica-gl.sh 1280x720 pressione >"$root.log" 2>&1
        cp "$root.log" "opengl/prove/pressione-$n-1280x720.log"
        cp "$dir"/flash-???.bmp "$root/"
    fi
    for i in {20..78};do test -s "$root/flash-0$i.bmp";done
done
for pair in 1:028 1:031 1:042 1:064 2:035 3:035 4:022 4:030 4:064 55:028 166:028 55:060 166:060;do
    n=${pair%:*};i=${pair#*:}
    ffmpeg -y -loglevel error -i "work/front-$n/flash-$i.bmp" -pix_fmt rgb24 "grafica/vga-pressione-$n-$i.png"
done
args=()
for n in 1 2 3 4;do args+=(-framerate 10 -start_number 20 -i "work/front-$n/flash-%03d.bmp");done
ffmpeg -y -loglevel error "${args[@]}" -frames:v 59 -filter_complex '[0]crop=448:252:20:40[a];[1]crop=448:252:20:40[b];[2]crop=448:252:20:40[c];[3]crop=448:252:20:40[d];[a][b][c][d]xstack=inputs=4:layout=0_0|w0_0|0_h0|w0_h0,scale=1792:1008:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/pressione.mp4
ffmpeg -y -loglevel error -framerate 10 -start_number 20 -i work/front-55/flash-%03d.bmp -framerate 10 -start_number 20 -i work/front-166/flash-%03d.bmp -frames:v 59 -filter_complex '[0]crop=424:286:22:30[a];[1]crop=424:286:22:30[b];[a][b]hstack,scale=1696:572:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/potenza.mp4
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream
for n in 1 4;do
    ffmpeg -loglevel error -start_number 21 -i "work/front-$n/flash-%03d.bmp" -frames:v 48 -vf 'crop=288:196:82:88,scale=576:392:flags=neighbor' -pix_fmt rgb24 -f rawvideo -
done | work/vga-stream | ffmpeg -y -loglevel error -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/pressione.gif
python3 verifica-clip-pressione.py
