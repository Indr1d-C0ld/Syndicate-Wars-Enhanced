#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    ./cattura-falcata.sh
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 riparo >work/coat-brace.log 2>&1
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 scivolata >work/skid-1280x720.log 2>&1
fi
python3 verifica-scivolata.py work/skid-1280x720.log
python3 verifica-riparo.py work/coat-brace.log 1
cp work/skid-1280x720.log opengl/prove/scivolata-1280x720.log
cp work/coat-brace.log opengl/prove/riparo-1-1280x720.log
ff=(ffmpeg -loglevel error -y)
for n in 038 046 050 061 083;do
    "${ff[@]}" -i "$dir/scivolata-$n.bmp" -pix_fmt rgb24 "grafica/vga-scivolata-$n.png"
done
for n in 026 030 032;do
    "${ff[@]}" -i "$dir/riparo-$n.bmp" -pix_fmt rgb24 "grafica/vga-brace-1-$n.png"
done
"${ff[@]}" -framerate 10 -start_number 30 -i "$dir/scivolata-%03d.bmp" -frames:v 64 -vf 'crop=416:234:368:292,scale=1664:936:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart grafica/scivolata.mp4
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream
{
    for clip in falcata:44:30:324:397 riparo:23:18:438:310 scivolata:30:60:427:313;do
        IFS=: read -r name first count x y <<<"$clip"
        "${ff[@]}" -start_number "$first" -i "$dir/$name-%03d.bmp" -frames:v "$count" -vf "format=rgb24,crop=288:196:$x:$y,scale=576:392:flags=neighbor" -pix_fmt rgb24 -f rawvideo -
    done
} | work/vga-stream | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/lembi.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/lembi.gif')
assert gif.n_frames==108
frame=0
for name,first,count,x,y in [('falcata',44,30,324,397),('riparo',23,18,438,310),('scivolata',30,60,427,313)]:
    for n in range(first,first+count):
        gif.seek(frame)
        with Image.open(f'work/gl/1280x720/{name}-{n:03}.bmp') as src:
            patch=src.convert('RGB').crop((x,y,x+288,y+196)).resize(gif.size,0)
            assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,frame
        frame+=1
print('PASS 108 exact VGA frames')
PY
