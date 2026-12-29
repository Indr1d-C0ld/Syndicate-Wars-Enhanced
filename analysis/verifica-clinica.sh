#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-1280x720}
if [[ $mode == all ]]; then
    for resolution in 960x540 1280x720 1920x1080; do
        echo "GL clinic mode=$resolution"
        ./verifica-clinica.sh "$resolution"
    done
    python3 verifica-scala-clinica.py
    exit 0
fi
case "$mode" in 960x540|1280x720|1920x1080) ;; *) exit 2 ;; esac
dir=work/gl/$mode
log=work/clinica-$mode.log
SWFX_EYE_TEST=1 SWFX_DOSSIER_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh "$mode" impronte >"$log"
grep -E '^GL wall samples=17 projections=[1-9][0-9]* gpu_mismatches=0 drift=0$' "$log"
grep -E '^GL dossier checks=[0-9]+ failures=0$' "$log"
grep '^GL dossier agent picker,' "$log"
grep '^GL bionics ' "$log"
grep '^GL cyber clinic' "$log"
grep '^GL cyber field monitor,' "$log"
grep '^GL cyber remote control, pin,' "$log"
grep -q '^GL cyber remote frame=85 standby=1 queued=0 mask=0 energy=119$' "$log"
grep -q '^GL cyber remote frame=91 standby=1 queued=1 mask=0 energy=119$' "$log"
grep -q '^GL cyber remote frame=101 standby=1 queued=0 mask=12 energy=100$' "$log"
grep '^GL cyber quick visor,' "$log"
grep '^GL workshop budget,' "$log"
test -s "$dir/esiti-percorso.bmp"
test -s "$dir/esiti-tempo.bmp"
test -s "$dir/esiti-varchi.bmp"
test -s "$dir/esiti-stima.bmp"
test -s "$dir/esiti-fondo.bmp"
test -s "$dir/esiti-flusso.bmp"
grep '^GL workshop gauge, six weapons,' "$log"
grep '^GL workshop quick service, six weapons,' "$log"
grep -q '^GL workshop shortcut frame=68 phase=2 queued=0 total=20$' "$log"
grep -q '^GL workshop shortcut frame=74 phase=2 queued=1 total=32$' "$log"
grep -q '^GL workshop shortcut frame=88 phase=1 queued=0 total=18$' "$log"
grep '^GL care plan quotes=600 ' "$log"
grep '^GL care plan goals=6000 ' "$log"
grep '^GL care plan caps=2640 ' "$log"
grep '^GL care plan forecasts=2400 ' "$log"
grep '^GL care plan history=16 ' "$log"
grep '^GL care plan triage=3072 ' "$log"
grep '^GL care plan squad=6144 ' "$log"
grep '^GL care plan team goals=300 ' "$log"
grep '^GL care plan options=1200 ' "$log"
grep '^GL care plan team limits=1950 ' "$log"
grep '^GL care plan penalties=1200 ' "$log"
grep '^GL care plan zero=300 ' "$log"
grep '^GL care plan wait=144 ' "$log"
test -s "$dir/triage-attesa.bmp"
test -s "$dir/triage-zero.bmp"
test -s "$dir/triage-soglia.bmp"
test -s "$dir/triage-riserva.bmp"
test -s "$dir/triage-confronto.bmp"
test -s "$dir/triage-priorita.bmp"
test -s "$dir/triage-vittoria.bmp"
test -s "$dir/triage.bmp"
test -s "$dir/cure-cronologia.bmp"
test -s "$dir/cure-previsione.bmp"
test -s "$dir/cure-attesa.bmp"
test -s "$dir/cure-passo.bmp"
test -s "$dir/cure-danno.bmp"
test -s "$dir/cure-eccesso.bmp"
test -s "$dir/cure-limite.bmp"
grep '^GL cyber priority pairs=1840 ' "$log"
grep '^GL cyber three visor modes' "$log"
grep '^GL dossier modal=1$' "$log"
grep -E '^GL thermal frame=60 native=[1-9][0-9]* mercenary=[0-9]+ police=[0-9]+ missed=0 outside=0 hud=0 normal=0$' "$log"
grep -E '^GL scope frame=180 scene=[1-9][0-9]* reticle=[1-9][0-9]* hud=[1-9][0-9]* blocked=[1-9][0-9]* mismatches=0$' "$log"
for frame in 60 120 180; do
    grep -E "^GL VGA frame=$frame .*outside=0 HUD mismatches=0" "$log"
done
python3 verifica-clinica.py "$mode"
for scene in ir night scope clinica-037 clinica-053 clinica-077; do
    ffmpeg -y -loglevel error -i "$dir/$scene.bmp" -vf vflip -frames:v 1 "work/$scene-$mode.png"
done
