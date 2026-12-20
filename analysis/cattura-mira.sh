#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
ff=(ffmpeg -loglevel error -y)
for p in mira traverso; do
    if [[ ${1:-} != --esporta ]];then
        SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 "$p" >"work/$p.log" 2>&1
    fi
    python3 verifica-mira.py "$p" "work/$p.log" "$dir"
    cp "work/$p.log" "opengl/prove/$p-1280x720.log"
    "${ff[@]}" -framerate 10 -start_number 19 -i "$dir/$p-%03d.bmp" -frames:v 72 -vf 'crop=480:270:300:328,scale=1440:810:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart "grafica/$p.mp4"
done
for name in mira-067 mira-074 mira-075 mira-077 traverso-043 traverso-047 traverso-067 traverso-071;do
    "${ff[@]}" -i "$dir/$name.bmp" -pix_fmt rgb24 "grafica/vga-$name.png"
done
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream
{
    for p in mira traverso;do
        "${ff[@]}" -start_number 43 -i "$dir/$p-%03d.bmp" -frames:v 48 -vf 'format=rgb24,crop=288:196:314:399,scale=576:392:flags=neighbor' -pix_fmt rgb24 -f rawvideo -
    done
} | work/vga-stream | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/mira.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/mira.gif')
assert gif.n_frames==96
for frame in range(96):
    gif.seek(frame)
    name='mira' if frame<48 else 'traverso'
    with Image.open(f'work/gl/1280x720/{name}-{43+frame%48:03}.bmp') as src:
        patch=src.convert('RGB').crop((314,399,602,595)).resize(gif.size,0)
        assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,frame
print('PASS 96 exact VGA frames')
PY
