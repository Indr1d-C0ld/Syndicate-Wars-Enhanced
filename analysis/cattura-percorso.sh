#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]]; then
    SWFX_NAV_TEST=1 SWFX_RIPARO=3 SWFX_GUIDE_TEST=1 SWFX_PANEL_CLIP=1 \
        ./verifica-gl.sh 1280x720 riparo >work/percorso.log
fi
grep -q '^GL guide frame=120 .* HUD mismatches=0$' work/percorso.log
ffmpeg -y -loglevel error -i work/gl/1280x720/riparo-043.bmp \
    -vf crop=640:360:216:166 -frames:v 1 grafica/percorso-tattico.png
