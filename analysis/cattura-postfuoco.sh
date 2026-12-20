#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]];then
    ./cattura-ricarica.sh
    ./cattura-raffica.sh
    ./cattura-balistica.sh
fi
python3 verifica-postfuoco.py ricarica work/ricarica.log
python3 verifica-postfuoco.py raffica work/raffica.log
dir=work/gl/1280x720
ff=(ffmpeg -y -loglevel error)
for name in ricarica-040 ricarica-043 ricarica-049 raffica-060 raffica-081 shot-032 shot-037;do
    "${ff[@]}" -i "$dir/$name.bmp" -pix_fmt rgb24 "grafica/vga-$name.png"
done
gcc -Wall -O2 '-DPIXELS=(768*520)' opengl/vga-stream.c -o work/post-stream
{
    while read -r name start count x y;do
        "${ff[@]}" -start_number "$start" -i "$dir/$name-%03d.bmp" -frames:v "$count" \
            -vf "format=rgb24,crop=384:260:$x:$y,scale=768:520:flags=neighbor" -pix_fmt rgb24 -f rawvideo -
    done <<'CUTS'
raffica 49 24 276 350
ricarica 31 20 470 350
shot 29 16 84 54
CUTS
} | work/post-stream | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 768x520 -framerate 7 -i - -loop 0 grafica/postfuoco.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/postfuoco.gif')
assert gif.n_frames==60
i=0
for name,start,count,x,y in [('raffica',49,24,276,350),('ricarica',31,20,470,350),('shot',29,16,84,54)]:
    for n in range(start,start+count):
        gif.seek(i)
        with Image.open(f'work/gl/1280x720/{name}-{n:03}.bmp') as src:
            patch=src.convert('RGB').crop((x,y,x+384,y+260)).resize(gif.size,0)
            assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,i
        i+=1
print('PASS 60 exact VGA frames')
PY
