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
grep -E '^GL bionics|^GL care plan |^GL workshop|^GL cyber|^GL career|^GL dossier|^GL VGA |^GL compare frame=240' "$log" >opengl/prove/dossier.txt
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
ffmpeg -y -loglevel error -i "$dir/dossier-083.bmp" -vf 'vflip,crop=500:296:780:46' -frames:v 1 grafica/dossier-monitor.png
grep -q '^GL cyber remote frame=101 standby=1 queued=0 mask=12 energy=100$' "$log"
ffmpeg -y -loglevel error -i "$dir/dossier-083.bmp" -i "$dir/dossier-085.bmp" -i "$dir/dossier-091.bmp" -i "$dir/dossier-101.bmp" \
    -filter_complex '[0:v]vflip,crop=468:56:798:200[a];[1:v]vflip,crop=468:56:798:200[b];[2:v]vflip,crop=468:56:798:200[c];[3:v]vflip,crop=468:56:798:200[d];[a][b][c][d]xstack=inputs=4:layout=0_0|0_60|0_120|0_180:fill=0x070714,format=rgb24' \
    -frames:v 1 grafica/dossier-impulso.png
ffmpeg -y -loglevel error -i "$dir/esiti-percorso.bmp" -vf 'vflip,crop=468:140:798:336' \
    -frames:v 1 grafica/dossier-esiti-percorso.png
ffmpeg -y -loglevel error -i "$dir/esiti-tempo.bmp" -vf 'vflip,crop=468:140:798:336' \
    -frames:v 1 grafica/dossier-esiti-tempo.png
ffmpeg -y -loglevel error -i "$dir/esiti-varchi.bmp" -vf 'vflip,crop=468:68:798:336' \
    -frames:v 1 grafica/dossier-esiti-varchi.png
ffmpeg -y -loglevel error -i "$dir/esiti-stima.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-stima.png
ffmpeg -y -loglevel error -i "$dir/esiti-scelta.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-scelta.png
ffmpeg -y -loglevel error -i "$dir/esiti-vantaggio.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-vantaggio.png
ffmpeg -y -loglevel error -i "$dir/esiti-coda.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-coda.png
ffmpeg -y -loglevel error -i "$dir/esiti-separa.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-separa.png
ffmpeg -y -loglevel error -i "$dir/esiti-annulla.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-annulla.png
for scene in richieste fuoco; do
    ffmpeg -y -loglevel error -i "$dir/esiti-$scene.bmp" -vf 'vflip,crop=468:140:798:336' \
        -frames:v 1 "grafica/dossier-esiti-$scene.png"
done
for scene in macerie filtro pulito; do
    ffmpeg -y -loglevel error -i "$dir/esiti-$scene.bmp" -vf 'vflip,crop=468:104:798:336' \
        -frames:v 1 "grafica/dossier-esiti-$scene.png"
done
ffmpeg -y -loglevel error -i "$dir/esiti-mirato.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-mirato.png
ffmpeg -y -loglevel error -i "$dir/esiti-fondo.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-fondo.png
ffmpeg -y -loglevel error -i "$dir/esiti-flusso.bmp" -vf 'vflip,crop=468:104:798:336' \
    -frames:v 1 grafica/dossier-esiti-flusso.png
grep -q '^GL workshop shortcut frame=74 phase=2 queued=1 total=32$' "$log"
ffmpeg -y -loglevel error -i "$dir/dossier-068.bmp" -i "$dir/dossier-074.bmp" -i "$dir/dossier-088.bmp" \
    -filter_complex '[0:v]vflip,crop=468:32:798:164[a];[1:v]vflip,crop=468:32:798:164[b];[2:v]vflip,crop=468:32:798:164[c];[a][b][c]xstack=inputs=3:layout=0_0|0_36|0_72:fill=0x070714,format=rgb24' \
    -frames:v 1 grafica/dossier-manutenzione.png
grep -q '^GL workshop gauge, six weapons,' "$log"
ffmpeg -y -loglevel error -i "$dir/dossier-066.bmp" -i "$dir/dossier-074.bmp" -i "$dir/dossier-088.bmp" \
    -filter_complex '[0:v]vflip,crop=468:72:798:224[a];[1:v]vflip,crop=468:72:798:260[b];[2:v]vflip,crop=468:72:798:260[c];[a][b][c]xstack=inputs=3:layout=0_0|0_76|0_152:fill=0x070714,format=rgb24' \
    -frames:v 1 grafica/dossier-arma.png
grep -q '^GL dossier agent picker,' "$log"
ffmpeg -y -loglevel error -i "$dir/confronto-cure.bmp" -vf 'crop=216:22:8:45,scale=864:88:flags=neighbor' -frames:v 1 grafica/dossier-agenti.png
ffmpeg -y -loglevel error -i "$dir/confronto-cure.bmp" -frames:v 1 grafica/dossier-confronto-cure.png
grep -q '^GL care plan quotes=600 ' "$log"
grep -q '^GL care plan goals=6000 ' "$log"
grep -q '^GL care plan caps=2640 ' "$log"
grep -q '^GL care plan forecasts=2400 ' "$log"
grep -q '^GL care plan history=16 ' "$log"
grep -q '^GL care plan triage=3072 ' "$log"
grep -q '^GL care plan squad=6144 ' "$log"
grep -q '^GL care plan team goals=300 ' "$log"
grep -q '^GL care plan options=1200 ' "$log"
grep -q '^GL care plan team limits=1950 ' "$log"
grep -q '^GL care plan penalties=1200 ' "$log"
grep -q '^GL care plan zero=300 ' "$log"
grep -q '^GL care plan wait=144 ' "$log"
grep -q '^GL care plan balances=900 ' "$log"
grep -q '^GL care plan groups=288 ' "$log"
grep -q '^GL care plan combined=864 ' "$log"
grep -q '^GL care plan fit=5625 ' "$log"
ffmpeg -y -loglevel error -i "$dir/triage-massimo.bmp" -frames:v 1 grafica/dossier-triage-massimo.png
grep -q '^GL care plan scenarios=45 ' "$log"
ffmpeg -y -loglevel error -i "$dir/triage-vittoria-max.bmp" -frames:v 1 grafica/dossier-triage-vittoria-max.png
ffmpeg -y -loglevel error -i "$dir/triage-supporto-max.bmp" -frames:v 1 grafica/dossier-triage-supporto-max.png
grep -q '^GL care plan single=11250 ' "$log"
ffmpeg -y -loglevel error -i "$dir/triage-passo-max.bmp" -frames:v 1 grafica/dossier-triage-passo-max.png
ffmpeg -y -loglevel error -i "$dir/triage-danno-max.bmp" -frames:v 1 grafica/dossier-triage-danno-max.png
ffmpeg -y -loglevel error -i "$dir/triage-gruppo.bmp" -frames:v 1 grafica/dossier-triage-gruppo.png
grep -q '^GL care plan trim=2160 ' "$log"
ffmpeg -y -loglevel error -i "$dir/triage-ridotto.bmp" -frames:v 1 grafica/dossier-triage-ridotto.png
grep -q '^GL care plan group history=16 edits=41 ' "$log"
ffmpeg -y -loglevel error -i "$dir/triage-annulla.bmp" -frames:v 1 grafica/dossier-triage-annulla.png
ffmpeg -y -loglevel error -i "$dir/triage-attesa.bmp" -frames:v 1 grafica/dossier-triage-attesa.png
ffmpeg -y -loglevel error -i "$dir/triage-saldo.bmp" -frames:v 1 grafica/dossier-triage-saldo.png
ffmpeg -y -loglevel error -i "$dir/triage-zero.bmp" -frames:v 1 grafica/dossier-triage-zero.png
ffmpeg -y -loglevel error -i "$dir/triage-soglia.bmp" -frames:v 1 grafica/dossier-triage-soglia.png
ffmpeg -y -loglevel error -i "$dir/triage-riserva.bmp" -frames:v 1 grafica/dossier-triage-riserva.png
ffmpeg -y -loglevel error -i "$dir/triage-confronto.bmp" -frames:v 1 grafica/dossier-triage-confronto.png
ffmpeg -y -loglevel error -i "$dir/triage-priorita.bmp" -frames:v 1 grafica/dossier-triage-priorita.png
ffmpeg -y -loglevel error -i "$dir/triage-vittoria.bmp" -frames:v 1 grafica/dossier-triage-vittoria.png
ffmpeg -y -loglevel error -i "$dir/triage.bmp" -frames:v 1 grafica/dossier-triage.png
ffmpeg -y -loglevel error -i "$dir/cure-cronologia.bmp" -frames:v 1 grafica/dossier-cronologia-cure.png
ffmpeg -y -loglevel error -i "$dir/cure-previsione.bmp" -vf 'crop=394:284:230:44,scale=788:568:flags=neighbor' \
    -frames:v 1 grafica/dossier-previsione-cure.png
ffmpeg -y -loglevel error -i "$dir/piano-cure.bmp" -frames:v 1 grafica/dossier-piano-cure.png
ffmpeg -y -loglevel error -i "$dir/cure-passo.bmp" -i "$dir/cure-danno.bmp" \
    -filter_complex '[0:v]crop=394:114:230:214[a];[1:v]crop=394:114:230:214[b];[a][b]vstack,scale=788:456:flags=neighbor' \
    -frames:v 1 grafica/dossier-obiettivi-cure.png
ffmpeg -y -loglevel error -i "$dir/cure-eccesso.bmp" -i "$dir/cure-limite.bmp" \
    -filter_complex '[0:v]crop=394:114:230:214[a];[1:v]crop=394:114:230:214[b];[a][b]vstack,scale=788:456:flags=neighbor' \
    -frames:v 1 grafica/dossier-limite-cure.png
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
