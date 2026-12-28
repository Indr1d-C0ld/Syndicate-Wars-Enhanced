#!/bin/bash
# Esporta esclusivamente fotogrammi della sessione di verifica nascosta.
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if (( $# > 1 )) || [[ $# == 1 && $1 != --esporta ]]; then
    echo 'Uso: ./analysis/cattura-cedimenti.sh [--esporta]' >&2
    exit 2
fi
mkdir -p grafica
stage=$(mktemp -d grafica/.cedimenti-XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
if [[ ${1:-} != --esporta ]]; then
    touch "$stage/start"
    SWFX_GL_CAPTURE=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 cedimenti
fi
for image in "$dir"/cedimento-{60,120,180,240}.bmp "$dir"/panel-{000..090}.bmp; do
    if [[ ! -s $image || ( -e $stage/start && ! $image -nt $stage/start ) ]]; then
        echo "Fotogramma mancante o precedente alla prova in $image. Ripeti senza --esporta." >&2
        exit 1
    fi
done
for frame in 60 120 180 240; do
    ffmpeg -loglevel error -i "$dir/cedimento-$frame.bmp" -frames:v 1 -pix_fmt rgb24 "$stage/cedimento-$frame.png"
done
ffmpeg -loglevel error -framerate 15 -i "$dir/panel-%03d.bmp" -frames:v 91 \
    -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart "$stage/cedimenti.mp4"
frames=$(ffprobe -v error -select_streams v:0 -count_frames -show_entries stream=nb_read_frames \
    -of csv=p=0 "$stage/cedimenti.mp4")
[[ $frames == 91 ]] || { echo "Filmato incompleto ($frames/91)." >&2; exit 1; }
python3 - "$stage" <<'PY'
from base64 import b64encode
from pathlib import Path
import struct
import sys

stage = Path(sys.argv[1])
html = Path("cedimenti.html").read_text(encoding="utf-8")
for path in (*stage.glob("*.png"), stage / "cedimenti.mp4"):
    data = path.read_bytes()
    if path.suffix == ".png" and data[16:24] != struct.pack(">II", 1280, 720):
        raise SystemExit(f"Dimensioni inattese in {path.name}. Attesi 1280×720 pixel.")
    token = f"@@{path.name}@@"
    if html.count(token) != 1:
        raise SystemExit(f"Riferimento non valido per {path.name}.")
    html = html.replace(token, b64encode(data).decode("ascii"))
(stage / "cedimenti.html").write_text(html, encoding="utf-8")
PY
mv -f "$stage"/cedimento-*.png "$stage"/cedimenti.{mp4,html} grafica/
echo 'Confronto offline pronto in analysis/grafica/cedimenti.html'
