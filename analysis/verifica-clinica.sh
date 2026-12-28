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
grep -E '^GL dossier checks=[0-9]+ failures=0$' "$log"
grep '^GL dossier agent picker,' "$log"
grep '^GL bionics ' "$log"
grep '^GL cyber clinic' "$log"
grep '^GL cyber field monitor,' "$log"
grep '^GL cyber quick visor,' "$log"
grep '^GL workshop budget,' "$log"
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
