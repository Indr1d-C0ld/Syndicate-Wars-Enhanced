#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]];then
    export SWFX_VGA_TEST=1 SWFX_PANEL_CLIP=1 SWFX_SCAR_MATERIAL=1 SWFX_ROOM_ZOOM=3
    for run in caldo:2 freddo:1; do
        dir=work/solaio-${run%:*}
        mkdir -p "$dir"
        SWFX_FRONTAGE=${run#*:} ./verifica-gl.sh 1280x720 impronte >"$dir.log" 2>&1
        cp work/gl/1280x720/scar-???.bmp "$dir/"
    done
fi
python3 verifica-interni.py work/solaio-{freddo,caldo}.log
cp work/solaio-{freddo,caldo}.log opengl/prove/
# The GL face can be submitted yet hidden by the software coverage mask.
# Check the actual final pictures in the exposed rooms after the smoke clears.
python3 - <<'PY'
from PIL import Image, ImageChops
def view(run,frame):
    return Image.open(f"work/solaio-{run}/scar-{frame:03}.bmp").convert("RGB").crop((560,245,880,430))
for run in ("freddo","caldo"):
    diff=ImageChops.difference(view(run,0),view(run,206)).convert("L")
    changed=sum(diff.histogram()[14:])
    print(run,changed,"pixels changed in final room view")
    assert changed>3000
PY
ffmpeg -y -loglevel error -framerate 12 -i work/solaio-freddo/scar-%03d.bmp \
    -framerate 12 -i work/solaio-caldo/scar-%03d.bmp \
    -filter_complex '[0]crop=768:576:408:48[a];[1]crop=768:576:408:48[b];[a][b]hstack' \
    -frames:v 211 -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/interni-progressivi.mp4
ffmpeg -y -loglevel error -i work/solaio-freddo/scar-206.bmp -i work/solaio-caldo/scar-206.bmp \
    -filter_complex '[0]crop=768:576:408:48[a];[1]crop=768:576:408:48[b];[a][b]hstack' \
    -frames:v 1 grafica/interni-progressivi.png
