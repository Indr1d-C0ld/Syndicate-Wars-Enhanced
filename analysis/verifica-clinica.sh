#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-1280x720}
case "$mode" in 960x540|1280x720|1920x1080) ;; *) exit 2 ;; esac
dir=work/gl/$mode
log=work/clinica-$mode.log
SWFX_EYE_TEST=1 SWFX_DOSSIER_TEST=1 SWFX_VGA_TEST=1 ./verifica-gl.sh "$mode" impronte >"$log"
grep -E '^GL dossier checks=[0-9]+ failures=0$' "$log"
grep '^GL bionics ' "$log"
grep '^GL cyber clinic' "$log"
grep '^GL dossier modal=1$' "$log"
for frame in 60 120 180; do
    grep -E "^GL VGA frame=$frame .*outside=0 HUD mismatches=0" "$log"
done
if [[ $mode == 1280x720 ]]; then
    python3 verifica-clinica.py
fi
for scene in ir night scope clinica-037 clinica-053 clinica-077; do
    ffmpeg -y -loglevel error -i "$dir/$scene.bmp" -vf vflip -frames:v 1 "work/$scene-$mode.png"
done
