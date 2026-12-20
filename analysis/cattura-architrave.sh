#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    SWFX_PANEL_CLIP=1 SWFX_PROFILO=2 SWFX_BERSAGLIO=1 SWFX_PRESSURE_POWER=100 ./verifica-gl.sh 1280x720 pressione >work/lintel2.log 2>&1
fi
python3 verifica-pressione.py work/lintel2.log 2 1 100
python3 verifica-architrave.py work/lintel2.log
cp work/lintel2.log opengl/prove/architrave-1280x720.log
ff=(ffmpeg -loglevel error -y)
for n in 034 047 055 060 062 090 098 107 118 132 155;do
    "${ff[@]}" -i "$dir/flash-$n.bmp" -pix_fmt rgb24 "grafica/vga-cascade-$n.png"
done
gcc -Wall -O2 '-DPIXELS=(768*520)' opengl/vga-stream.c -o work/lintel-stream
"${ff[@]}" -start_number 21 -i "$dir/flash-%03d.bmp" -frames:v 136 -vf 'format=rgb24,crop=384:260:46:50,scale=768:520:flags=neighbor' -pix_fmt rgb24 -f rawvideo - |
work/lintel-stream | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 768x520 -framerate 12 -i - -loop 0 grafica/architrave.gif
"${ff[@]}" -framerate 12 -start_number 21 -i "$dir/flash-%03d.bmp" -frames:v 164 -vf 'crop=512:288:12:34,scale=1536:864:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart grafica/architrave.mp4
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/architrave.gif')
assert gif.n_frames==136
for i in range(136):
    gif.seek(i)
    with Image.open(f'work/gl/1280x720/flash-{21+i:03}.bmp') as src:
        patch=src.convert('RGB').crop((46,50,430,310)).resize(gif.size,0)
        assert ImageChops.difference(gif.convert('RGB'),patch).getbbox() is None,i
print('PASS 136 exact VGA frames')
PY
