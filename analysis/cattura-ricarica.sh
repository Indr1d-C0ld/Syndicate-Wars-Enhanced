#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
ff=(ffmpeg -loglevel error -y)
if [[ ${1:-} != --esporta ]];then
    SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 ricarica >work/ricarica.log 2>&1
fi
python3 verifica-mira.py ricarica work/ricarica.log "$dir"
cp work/ricarica.log opengl/prove/ricarica-1280x720.log
for i in 027 031 036 051 055 060 075 079 084;do
    "${ff[@]}" -i "$dir/ricarica-$i.bmp" -pix_fmt rgb24 "grafica/vga-ricarica-$i.png"
done
"${ff[@]}" -framerate 10 -start_number 19 -i "$dir/ricarica-%03d.bmp" -frames:v 72 -vf 'crop=480:270:300:328,scale=1440:810:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart grafica/ricarica.mp4
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream-load
"${ff[@]}" -start_number 19 -i "$dir/ricarica-%03d.bmp" -frames:v 72 -vf 'format=rgb24,crop=288:196:314:386,scale=576:392:flags=neighbor' -pix_fmt rgb24 -f rawvideo - |
work/vga-stream-load | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/ricarica.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/ricarica.gif')
assert gif.n_frames==72
for frame in range(72):
    gif.seek(frame)
    with Image.open(f'work/gl/1280x720/ricarica-{19+frame:03}.bmp') as src:
        patch=src.convert('RGB').crop((314,386,602,582)).resize(gif.size,0)
        assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,frame
print('PASS 72 exact VGA frames')
PY
