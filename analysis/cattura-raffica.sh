#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
ff=(ffmpeg -loglevel error -y)
if [[ ${1:-} != --esporta ]];then
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 raffica >work/raffica.log 2>&1
fi
python3 verifica-raffica.py work/raffica.log "$dir"
cp work/raffica.log opengl/prove/raffica-1280x720.log
for i in 024 057 058 089;do
    "${ff[@]}" -i "$dir/raffica-$i.bmp" -pix_fmt rgb24 "grafica/vga-raffica-$i.png"
done
"${ff[@]}" -framerate 10 -start_number 19 -i "$dir/raffica-%03d.bmp" -frames:v 72 -vf 'crop=480:270:300:328,scale=1440:810:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart grafica/raffica.mp4
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream-heat
"${ff[@]}" -start_number 19 -i "$dir/raffica-%03d.bmp" -frames:v 72 -vf 'format=rgb24,crop=288:196:314:386,scale=576:392:flags=neighbor' -pix_fmt rgb24 -f rawvideo - |
work/vga-stream-heat | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/raffica.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/raffica.gif')
assert gif.n_frames==72
for frame in range(72):
    gif.seek(frame)
    with Image.open(f'work/gl/1280x720/raffica-{19+frame:03}.bmp') as src:
        patch=src.convert('RGB').crop((314,386,602,582)).resize(gif.size,0)
        assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,frame
print('PASS 72 exact VGA frames')
PY
