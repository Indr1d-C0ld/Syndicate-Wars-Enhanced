#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
log=work/dossier-gl.log
if [[ ${1:-} != --esporta ]]; then
    ./compila-gl.sh
    SWFX_DOSSIER_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh 1280x720 impronte >"$log"
fi
grep '^GL dossier' "$log"
grep -Eq '^GL dossier active=1 .*roster=4 .*awards=[1-9]' "$log"
grep -Eq '^GL dossier checks=[0-9]+ failures=0$' "$log"
grep -q '^GL dossier modal=1$' "$log"
grep -q '^GL dossier entries=88 count=30 role=1$' "$log"
grep -q '^GL VGA frame=240 .*outside=0 HUD mismatches=0' "$log"
grep -E '^GL bionics|^GL workshop|^GL cyber|^GL career|^GL dossier|^GL VGA |^GL compare frame=240' "$log" >opengl/prove/dossier.txt
python3 verifica-clinica.py | tee -a opengl/prove/dossier.txt
for pair in 114:traguardi 125:riservato 142:squadra 083:notifica 175:carriera 205:danni; do
    ffmpeg -y -loglevel error -i "$dir/dossier-${pair%:*}.bmp" -vf vflip -frames:v 1 "grafica/dossier-${pair#*:}.png"
done
ffmpeg -y -loglevel error -framerate 125/8 -start_number 60 -i "$dir/dossier-%03d.bmp" -frames:v 50 -vf vflip -c:v libx264 -pix_fmt yuv420p -crf 10 -movflags +faststart grafica/dossier-notifica.mp4
grep -q '^GL career validated' "$log"
grep -Eq '^GL career uniforms=[1-9]' "$log"
ffmpeg -y -loglevel error -framerate 125/6 -start_number 150 -i "$dir/dossier-%03d.bmp" -frames:v 80 -vf vflip -c:v libx264 -pix_fmt yuv420p -crf 9 -movflags +faststart grafica/dossier-carriera.mp4
ffmpeg -y -loglevel error -start_number 143 -i "$dir/dossier-%03d.bmp" -vf 'vflip,crop=416:480:24:128,tile=4x1' -frames:v 1 grafica/dossier-ritratti.png
grep -q '^GL cyber clinic' "$log"
grep -q '^GL cyber field monitor,' "$log"
ffmpeg -y -loglevel error -i "$dir/dossier-083.bmp" -vf 'vflip,crop=500:220:780:46' -frames:v 1 grafica/dossier-monitor.png
grep -q '^GL dossier agent picker,' "$log"
ffmpeg -y -loglevel error -i "$dir/confronto-cure.bmp" -vf 'crop=216:22:8:45,scale=864:88:flags=neighbor' -frames:v 1 grafica/dossier-agenti.png
ffmpeg -y -loglevel error -i "$dir/confronto-cure.bmp" -frames:v 1 grafica/dossier-confronto-cure.png
ffmpeg -y -loglevel error -i "$dir/fisioterapia.bmp" -frames:v 1 grafica/dossier-fisioterapia.png
ffmpeg -y -loglevel error -i "$dir/clinica-riserva.bmp" -frames:v 1 grafica/dossier-riserva.png
ffmpeg -y -loglevel error -i "$dir/clinica-priorita.bmp" -frames:v 1 grafica/dossier-priorita.png
ffmpeg -y -loglevel error -i "$dir/avviso-carriera.bmp" -frames:v 1 grafica/dossier-avviso-carriera.png
ffmpeg -y -loglevel error -framerate 125/6 -start_number 0 -i "$dir/clinica-%03d.bmp" -vf "select='eq(n,8)+eq(n,16)+eq(n,26)',vflip,crop=808:56:444:90,tile=1x3" -frames:v 1 grafica/dossier-visore.png
ffmpeg -y -loglevel error -i "$dir/clinica-016.bmp" -vf vflip -frames:v 1 grafica/dossier-sospensione.png
ffmpeg -y -loglevel error -i "$dir/clinica-037.bmp" -vf vflip -frames:v 1 grafica/dossier-innesti.png
ffmpeg -y -loglevel error -framerate 125/6 -start_number 0 -i "$dir/clinica-%03d.bmp" -frames:v 80 -vf vflip -c:v libx264 -pix_fmt yuv420p -crf 9 -movflags +faststart grafica/dossier-innesti.mp4
grep -q '^GL workshop six weapons' "$log"
ffmpeg -y -loglevel error -i "$dir/officina-revisione.bmp" -frames:v 1 grafica/dossier-revisione.png
ffmpeg -y -loglevel error -i "$dir/officina-parziale.bmp" -frames:v 1 grafica/dossier-parziale.png
ffmpeg -y -loglevel error -i "$dir/officina-budget.bmp" -frames:v 1 grafica/dossier-budget.png
ffmpeg -y -loglevel error -i "$dir/officina-consultazione.bmp" -frames:v 1 grafica/dossier-consultazione.png
ffmpeg -y -loglevel error -i "$dir/officina-carica.bmp" -frames:v 1 grafica/dossier-carica.png
ffmpeg -y -loglevel error -i "$dir/officina-075.bmp" -vf vflip -frames:v 1 grafica/dossier-ripresa.png
ffmpeg -y -loglevel error -i "$dir/officina-002.bmp" -vf vflip -frames:v 1 grafica/dossier-officina.png
ffmpeg -y -loglevel error -framerate 125/6 -start_number 0 -i "$dir/officina-%03d.bmp" -frames:v 80 -vf vflip -c:v libx264 -pix_fmt yuv420p -crf 9 -movflags +faststart grafica/dossier-officina.mp4
ffmpeg -y -loglevel error -i "$dir/clinica-053.bmp" -vf vflip -frames:v 1 grafica/dossier-laboratorio.png
ffmpeg -y -loglevel error -i "$dir/clinica-077.bmp" -vf vflip -frames:v 1 grafica/dossier-zoom.png
