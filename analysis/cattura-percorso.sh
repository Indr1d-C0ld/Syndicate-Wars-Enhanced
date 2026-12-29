#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} == --bordi || ${1:-} == --radar ]]; then
    name=mete-${1#--}
    log=work/$name.log
    edges=1
    crops='[a]crop=180:108:iw*3/5-90:0[top];[b]crop=180:108:iw*3/5-90:ih-108[bottom]'
    if [[ $1 == --radar ]]; then
        edges=radar
        crops='[a]crop=180:108:0:ih/3-54[top];[b]crop=180:108:iw/5-60:ih-154[bottom]'
    fi
    if [[ ${2:-} != --esporta ]]; then
        SWFX_NAV_TEST=1 SWFX_RIPARO=3 SWFX_GUIDE_TEST=cluster SWFX_GUIDE_EDGES="$edges" SWFX_PANEL_CLIP=1 \
            ./verifica-gl.sh 1280x720 riparo >"$log"
    fi
    grep -Eq '^GL guide layout mask=f radius=(10|15) overlaps=2 remaining=0$' "$log"
    grep -q '^GL guide frame=60 .* HUD mismatches=0$' "$log"
    python3 verifica-meta.py work/gl/1280x720 "$1" "$log"
    ffmpeg -y -loglevel error -i work/gl/1280x720/riparo-009.bmp \
        -filter_complex "[0]split=2[a][b];$crops;[top][bottom]hstack,scale=iw*2:ih*2:flags=neighbor" \
        -frames:v 1 "grafica/$name.png"
    exit 0
fi
if [[ ${1:-} == --passo ]]; then
    for mode in squad rubble; do
        log="work/passo-$mode.log"
        if [[ ${2:-} != --esporta ]]; then
            SWFX_NAV_TEST=1 SWFX_RIPARO=3 SWFX_GUIDE_TEST="$mode" SWFX_PANEL_CLIP=1 \
                ./verifica-gl.sh 1280x720 riparo >"$log"
            cp work/gl/1280x720/riparo-078.bmp "work/passo-$mode.bmp"
        fi
        grep -Eq '^GL route actor=49 moves=[1-9][0-9]* unsafe=0 pending=0$' "$log"
    done
    grep -q '^GL street stride actor=49 slowed=0 mismatches=0$' work/passo-squad.log
    grep -Eq '^GL street stride actor=49 slowed=[1-9][0-9]* mismatches=0$' work/passo-rubble.log
    moves(){ sed -n 's/^GL route actor=49 moves=\([0-9]*\) .*/\1/p' "work/passo-$1.log"; }
    test "$(moves squad)" -lt "$(moves rubble)"
    ffmpeg -y -loglevel error -i work/passo-squad.bmp -i work/passo-rubble.bmp \
        -filter_complex "[0:v]crop=320:180:334:144,pad=324:180:0:0:0x151828[left];[1:v]crop=320:180:334:144[right];[left][right]hstack" \
        -frames:v 1 grafica/passo-macerie.png
    exit 0
fi
guide=1
log=work/percorso.log
file=grafica/percorso-tattico.png
frame=043
crop=640:360:216:166
if [[ ${1:-} == --stima || ${1:-} == --stima-macerie || ${1:-} == --stima-squadra || ${1:-} == --stima-densa ]]; then
    guide=preview
    crop=512:350:268:96
    frame=012
    log=work/percorso-stima.log
    file=grafica/percorso-stima.png
    if [[ $1 == --stima-densa ]]; then
        guide=squad-dense-preview
        log=work/percorso-stima-densa.log
        file=grafica/percorso-stima-densa.png
        crop=640:360:216:134
    elif [[ $1 == --stima-squadra ]]; then
        guide=squad-preview
        log=work/percorso-stima-squadra.log
        file=grafica/percorso-stima-squadra.png
        crop=640:360:216:134
    elif [[ $1 == --stima-macerie ]]; then
        guide=preview-rubble
        log=work/percorso-stima-macerie.log
        file=grafica/percorso-stima-macerie.png
    fi
    shift
elif [[ ${1:-} == --squadra || ${1:-} == --macerie || ${1:-} == --mete ]]; then
    guide=squad
    log=work/percorsi-squadra.log
    file=grafica/percorsi-squadra.png
    frame=012
    crop=640:360:216:134
    if [[ $1 == --mete ]]; then
        guide=cluster
        crop=640:360:216:110
        log=work/mete-vicine.log
        file=grafica/mete-vicine.png
    elif [[ $1 == --macerie ]]; then
        guide=rubble
        crop=238:130:386:158,scale=iw*2:ih*2:flags=neighbor
        log=work/percorso-macerie.log
        file=grafica/percorso-macerie.png
    fi
    shift
fi
if [[ ${1:-} != --esporta ]]; then
    SWFX_NAV_TEST=1 SWFX_RIPARO=3 SWFX_GUIDE_TEST="$guide" SWFX_PANEL_CLIP=1 \
        ./verifica-gl.sh 1280x720 riparo >"$log"
fi
grep -q '^GL guide frame=120 .* HUD mismatches=0$' "$log"
if [[ $guide == preview || $guide == preview-rubble || $guide == squad-preview || $guide == squad-dense-preview ]]; then
    grep -Eq '^GL sketch frame=60 dots=[1-9][0-9]* pixels=[1-9][0-9]* outside=0$' "$log"
    if [[ $guide != preview ]]; then
        grep -Eq '^GL sketch-road frame=60 rings=[1-9][0-9]* discs=[1-9][0-9]* amber=[1-9][0-9]*$' "$log"
        grep -q '^GL sketch-road frame=120 rings=0 discs=0 amber=0$' "$log"
    fi
fi
if [[ $guide == squad || $guide == rubble || $guide == cluster || $guide == squad-preview || $guide == squad-dense-preview ]]; then
    grep -q '^GL squad guide ' "$log"
    if [[ $guide == squad-preview || $guide == squad-dense-preview ]]; then
        if [[ $guide == squad-dense-preview ]]; then
            grep -q '^GL guide uploads frame=60 first=18 second=64 active=64 dots=18$' "$log"
        fi
        python3 verifica-meta.py work/gl/1280x720
        grep -Eq '^GL guide badges frame=60 total=4 inverted=1 ivory=[1-9][0-9]* dark=[1-9][0-9]*$' "$log"
        grep -Eq '^GL guide badges frame=180 .* inverted=0 ivory=0 dark=0$' "$log"
    elif [[ $guide == cluster ]]; then
        grep -Eq '^GL guide layout mask=f radius=(10|15) overlaps=[1-6] remaining=0$' "$log"
    elif [[ $guide == rubble ]]; then
        grep -Eq '^GL rubble approach frame=60 arrows=[1-9][0-9]*$' "$log"
        grep -Eq '^GL rubble guide frame=60 warnings=[1-9][0-9]*$' "$log"
    fi
else
    ! grep -q '^GL squad guide ' "$log" || exit 1
fi
ffmpeg -y -loglevel error -i "work/gl/1280x720/riparo-$frame.bmp" \
    -vf "crop=$crop" -frames:v 1 "$file"
