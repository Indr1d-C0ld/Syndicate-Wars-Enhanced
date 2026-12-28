#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-960x540}
if [[ $mode == all ]]; then
    for resolution in 960x540 1280x720 1920x1080; do
        echo "GL weather mode=$resolution"
        ./verifica-meteo.sh "$resolution"
    done
    exit 0
fi
case "$mode" in 960x540|1280x720|1920x1080) ;; *) exit 2 ;; esac
log="work/meteo-$mode.log"
SWFX_WEATHER_TEST=1 SWFX_VGA_TEST=1 SWFX_DOSSIER_TEST=1 ./verifica-gl.sh "$mode" impronte >"$log"
grep -E '^GL dossier checks=[0-9]+ failures=0$' "$log"
grep -E '^GL career wounds' "$log"
for frame in 120 180; do
    grep -E "^GL optics frame=$frame layer=9 count=1 changed=[1-9][0-9]* outside=0$" "$log"
    grep -E "^GL VGA frame=$frame .*outside=0 HUD mismatches=0" "$log"
done
grep -E '^GL optics frame=120 layer=10 count=[1-9][0-9]* changed=[1-9][0-9]* outside=0$' "$log"
grep -Em1 '^GL rain landings=[1-9][0-9]* frame=1(1[6-9]|20)$' "$log"
grep -Em1 '^GL snow tracks=[1-9][0-9]* settled=[1-9][0-9]* frame=1(7[6-9]|80)$' "$log"
for scene in pioggia neve; do
    ffmpeg -y -loglevel error -i "work/gl/$mode/meteo-$scene.bmp" -vf vflip -frames:v 1 "work/$scene-$mode.png"
done
