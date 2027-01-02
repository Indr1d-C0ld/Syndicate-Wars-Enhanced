#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
dir=work/civili
mkdir -p "$dir"
if [[ ${1:-} != --esporta ]]; then
    unset SWFX_DRY_TEST SWFX_TRAFFIC_MAP SWFX_ROOM_ZOOM SWFX_SPRITE_SPIN SWFX_PANEL_CLIP
    export SWFX_CIVIL_TEST=1 SWFX_FRONTAGE=7 SWFX_VGA_TEST=1 SWFX_SCAR_MATERIAL=1
    ./verifica-gl.sh 960x540 impronte >"$dir/rain.log" 2>&1
    SWFX_DRY_TEST=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 impronte >"$dir/dry.log" 2>&1
fi

# An alarm flag alone is insufficient. Verify the three distinct runners
# move away from the ignition point and the original rain test still works.
grep -Eq '^GL evacuation tick=240 impact=[1-9].* fire=0 .* running=0 .* moved=[1-9]' "$dir/rain.log"
grep -q '^GL evacuation fire tick=64 cell=1340 lit=1$' "$dir/dry.log"
grep -q '^GL evacuation tick=67 impact=0 fire=2 shot=0 witness=0 ' "$dir/dry.log"
grep -q '^GL evacuation tick=68 impact=0 fire=2 shot=0 witness=1 ' "$dir/dry.log"
grep -Eq '^GL evacuation tick=240 .* running=0 finished=[1-9].* moved=[1-9]' "$dir/dry.log"
awk -F '[ =]' '
/^GL runner / && ($4==64 || $4==68) {
    if ($6 in started || $8!=($4==64 ? 1 : 3)) exit 1
    started[$6]=$4
    distance[$6]=($10-15488)^2+($12-2688)^2
    if ((distance[$6]<416^2)!=($4==64)) exit 1
}
/^GL moved / && ($6 in started) {
    if ($4<=started[$6] || ($8-15488)^2+($10-2688)^2<=distance[$6]) exit 1
    escaped[$6]=1
}
END { if (length(started)!=3 || length(escaped)!=3) exit 1 }
' "$dir/dry.log"

./verifica-civili.sh >"$dir/check.log"
{
    echo './analysis/verifica-civili.sh'
    grep '^PASS ' "$dir/check.log"
    echo './analysis/cattura-civili.sh'
    echo 'cause 0 = impact, 1 = fire, 2 = shot, 3 = witness. Movement threshold = 64 map units.'
    for run in rain dry; do
        echo "Mission 3, $run"
        grep -E '^GL (evacuation (fire|tick=(6[4-8]|70|80|120|160|240) )|runner |moved |compare frame=240 |VGA frame=240 |fallout frame=480 )' "$dir/$run.log"
    done
} >opengl/prove/evacuazione-civili.txt

# Three crops from the same camera, in chronological order.
frames=work/gl/1280x720
ffmpeg -loglevel error -y -i "$frames/scar-033.bmp" -i "$frames/scar-039.bmp" -i "$frames/scar-048.bmp" \
    -filter_complex '[0]crop=352:488:266:66[a];[1]crop=352:488:266:66[b];[2]crop=352:488:266:66[c];[a][b][c]xstack=inputs=3:layout=0_0|356_0|712_0:fill=0x101220' -frames:v 1 grafica/evacuazione-civili.png
