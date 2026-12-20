#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]];then
    mkdir -p work/{cascade,brace-1,brace-2}
    SWFX_PANEL_CLIP=1 SWFX_PROFILO=2 ./verifica-gl.sh 1280x720 pressione >work/cas-1280.log 2>&1
    cp work/gl/1280x720/flash-*.bmp work/cascade/
    for i in 1 2;do
        SWFX_RIPARO=$i SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 riparo >work/brace-$i.log 2>&1
        cp work/gl/1280x720/riparo-*.bmp work/brace-$i/
    done
fi
python3 verifica-pressione.py work/cas-1280.log 2 1 100
cp work/cas-1280.log opengl/prove/cascata-1280x720.log
for i in 1 2;do
    python3 verifica-riparo.py work/brace-$i.log "$i"
    cp work/brace-$i.log opengl/prove/riparo-$i-1280x720.log
done
ff=(ffmpeg -loglevel error -y)
for pair in cascade/flash:047 cascade/flash:062 cascade/flash:055 cascade/flash:090 brace-1/riparo:026 brace-1/riparo:030 brace-2/riparo:026 brace-2/riparo:033;do
    src=${pair%:*};n=${pair#*:}
    "${ff[@]}" -i "work/$src-$n.bmp" -pix_fmt rgb24 "grafica/vga-${src%/*}-$n.png"
done
gcc -O2 -Wall opengl/vga-stream.c -o work/vga-stream
"${ff[@]}" -start_number 21 -i work/cascade/flash-%03d.bmp -frames:v 112 -vf 'crop=288:196:82:70,scale=576:392:flags=neighbor' -pix_fmt rgb24 -f rawvideo - |
    work/vga-stream | "${ff[@]}" -f rawvideo -pixel_format pal8 -video_size 576x392 -framerate 10 -i - -loop 0 grafica/cascata.gif
python3 - <<'PY'
from PIL import Image,ImageChops
gif=Image.open('grafica/cascata.gif')
assert gif.n_frames==112
for i in range(112):
    gif.seek(i)
    with Image.open(f'work/cascade/flash-{21+i:03}.bmp') as frame:
        src=frame.convert('RGB').crop((82,70,370,266)).resize(gif.size,0)
        assert ImageChops.difference(gif.convert('RGB'),src).getbbox() is None,i
print('PASS 112 exact VGA frames')
PY
"${ff[@]}" -framerate 6 -start_number 22 -i work/brace-1/riparo-%03d.bmp -framerate 6 -start_number 22 -i work/brace-2/riparo-%03d.bmp -frames:v 25 -filter_complex '[0]crop=288:196:438:310[a];[1]crop=144:98:570:284,scale=288:196:flags=neighbor[b];[a][b]hstack,scale=1728:588:flags=neighbor' -c:v libx264 -crf 9 -pix_fmt yuv420p -movflags +faststart grafica/riparo.mp4
