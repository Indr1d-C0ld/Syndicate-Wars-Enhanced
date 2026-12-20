#!/bin/bash
# Esporta esclusivamente fotogrammi della sessione di verifica nascosta.
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]]; then
    SWFX_GL_CAPTURE=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 cedimenti
fi
for frame in 60 120 180 240; do
    ffmpeg -y -loglevel error -i "$dir/cedimento-$frame.bmp" -pix_fmt rgb24 "grafica/cedimento-$frame.png"
done
for i in {0..90}; do test -s "$dir/panel-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/panel-%03d.bmp" -frames:v 91 \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/cedimenti.mp4
python3 genera-confronto.py
