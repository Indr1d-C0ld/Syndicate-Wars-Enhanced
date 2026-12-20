#!/bin/bash
set -eu
cd "$(dirname "$0")"
dir=work/gl/1280x720
rm -f "$dir"/slabs-???.bmp
SWFX_SLAB_CAMERA=1 SWFX_BURN_CLIP=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 interni >work/slab-video.log
cp work/slab-video.log opengl/prove/solai-1280x720.log
for i in {0..210}; do test -s "$dir/slabs-$(printf '%03d' "$i").bmp"; done
ffmpeg -y -loglevel error -framerate 15 -i "$dir/slabs-%03d.bmp" -frames:v 211 \
    -vf "crop=540:304:x='20+300*clip((n-95)/35,0,1)^2*(3-2*clip((n-95)/35,0,1))':y='26+164*clip((n-95)/35,0,1)^2*(3-2*clip((n-95)/35,0,1))',scale=1080:608:flags=lanczos" \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/solai.mp4
for i in 038 053 055 060 065 075 090 095 110 130 150 168 175 210; do
    ffmpeg -y -loglevel error -i "$dir/slabs-$i.bmp" -pix_fmt rgb24 "grafica/solai-$i.png"
done
