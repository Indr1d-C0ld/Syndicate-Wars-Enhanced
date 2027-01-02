#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
dir=work/civili
frames=work/gl/1280x720
mkdir -p "$dir"
if [[ ${1:-} != --esporta ]]; then
    unset SWFX_DRY_TEST SWFX_TRAFFIC_MAP SWFX_ROOM_ZOOM SWFX_SPRITE_SPIN SWFX_PANEL_CLIP SWFX_MEMORY_TEST SWFX_COMPANY_TEST
    export SWFX_CIVIL_TEST=1 SWFX_FRONTAGE=7 SWFX_VGA_TEST=1 SWFX_SCAR_MATERIAL=1
    ./verifica-gl.sh 960x540 impronte >"$dir/rain.log" 2>&1
    export SWFX_DRY_TEST=1 SWFX_PANEL_CLIP=1
    ./verifica-gl.sh 1280x720 impronte >"$dir/dry.log" 2>&1
    cp "$frames/scar-122.bmp" "$dir/control.bmp"
    SWFX_MEMORY_TEST=1 ./verifica-gl.sh 1280x720 impronte >"$dir/recall.log" 2>&1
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

# Both runs start at the same spot. After native recovery, the same
# pedestrian can remember the near miss without a second flight.
grep -Eq '^GL profiles cautious=[1-9][0-9]* impulsive=[1-9][0-9]* hesitant=[1-9][0-9]* helpful=[1-9]' "$dir/dry.log"
grep -Eq '^GL runner tick=68 id=111 .* profile=hesitant memory=160$' "$dir/dry.log"
grep -q '^GL moved tick=73 id=111 ' "$dir/dry.log"
grep -q '^GL response tick=80 pauses=3 ' "$dir/dry.log"
grep -q '^GL memory shot tick=127 ' "$dir/recall.log"
diff -u <(grep '^GL runner ' "$dir/dry.log") <(grep '^GL runner ' "$dir/recall.log")
for run in dry recall; do
    grep -Eq '^GL walking tick=135 id=286 .* running=0 .* detours=0$' "$dir/$run.log"
done
diff -u <(grep '^GL walking tick=135 ' "$dir/dry.log" | cut -d' ' -f1-8) \
        <(grep '^GL walking tick=135 ' "$dir/recall.log" | cut -d' ' -f1-8)
grep -Eq '^GL walking tick=136 id=286 .* running=0 angle=2 .* detours=0$' "$dir/dry.log"
grep -Eq '^GL walking tick=136 id=286 .* running=0 angle=1 recall=127 previous=[1-9][0-9]* detours=1$' "$dir/recall.log"
awk -F '[ =]' '/^GL walking tick=152 id=286 / {
    if (++n==1) {x=$8; z=$10}
    else if ($8>=x || $10<=z || $12!=0) exit 1
} END {if(n!=2) exit 1}' "$dir/dry.log" "$dir/recall.log"

./verifica-civili.sh >"$dir/check.log"
{
    echo './analysis/verifica-civili.sh'
    grep '^PASS ' "$dir/check.log"
    echo './analysis/cattura-civili.sh'
    echo 'cause 0 = impact, 1 = fire, 2 = shot, 3 = witness. Movement threshold = 64 map units.'
    for run in rain dry recall; do
        echo "Mission 3, $run"
        grep -E '^GL (profiles |response tick=(80|240) |walking |memory |evacuation (fire|tick=(64|68|70|80|240) )|runner |moved |compare frame=240 |VGA frame=240 |fallout frame=480 )' "$dir/$run.log"
    done
} >opengl/prove/evacuazione-civili.txt

# Three crops from the same camera, in chronological order.
ffmpeg -loglevel error -y -i "$frames/scar-033.bmp" -i "$frames/scar-039.bmp" -i "$frames/scar-048.bmp" \
    -filter_complex '[0]crop=352:488:266:66[a];[1]crop=352:488:266:66[b];[2]crop=352:488:266:66[c];[a][b][c]xstack=inputs=3:layout=0_0|356_0|712_0:fill=0x101220' -frames:v 1 grafica/evacuazione-civili.png
ffmpeg -loglevel error -y -i "$dir/control.bmp" -i "$frames/scar-122.bmp" \
    -filter_complex '[0]crop=560:288:416:68[a];[1]crop=560:288:416:68[b];[a][b]xstack=inputs=2:layout=0_0|564_0:fill=0x101220' -frames:v 1 grafica/memoria-civili.png
