#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
python3 verifica-attesa.py
for profile in attesa reazioni; do
    if [[ ${1:-} != --esporta ]];then
        SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 "$profile" >"work/$profile.log"
    fi
    python3 verifica-reazioni.py "$profile" "work/$profile.log"
    cp "work/$profile.log" "opengl/prove/$profile-1280x720.log"
    if [[ $profile == attesa ]];then
        indices="052 071"
        crop=480:270:290:312
        first=21
    else
        indices="036 039 055 059 072 094"
        crop=416:234:350:304
        first=24
    fi
    for i in $indices;do
        ffmpeg -y -loglevel error -i "$dir/$profile-$i.bmp" -pix_fmt rgb24 "grafica/vga-$profile-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 12 -start_number "$first" -i "$dir/$profile-%03d.bmp" -frames:v "$((96-first))" \
        -vf "crop=$crop,scale=iw*3:ih*3:flags=neighbor" -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart "grafica/$profile.mp4"
done
ffmpeg -y -loglevel error -i grafica/vga-attesa-071.png -vf 'crop=204:184:346:408,scale=816:736:flags=neighbor' grafica/attesa-anteprima.png
ffmpeg -y -loglevel error -i grafica/vga-reazioni-039.png -i grafica/vga-reazioni-072.png \
    -filter_complex '[0]crop=342:186:386:346[a];[1]crop=342:186:386:346[b];[a][b]hstack,scale=1368:372:flags=neighbor' \
    -frames:v 1 grafica/reazioni-anteprima.png
