#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gruppi
mkdir -p "$dir"
if [[ ${1:-} != --esporta ]]; then
    unset SWFX_TRAFFIC_MAP SWFX_ROOM_ZOOM SWFX_SPRITE_SPIN SWFX_PANEL_CLIP SWFX_MEMORY_TEST
    export SWFX_CIVIL_TEST=1 SWFX_COMPANY_TEST=1 SWFX_DRY_TEST=1
    export SWFX_FRONTAGE=7 SWFX_VGA_TEST=1 SWFX_SCAR_MATERIAL=1
    for mode in 960x540 1920x1080 1280x720; do
        if [[ $mode == 1280x720 ]]; then export SWFX_PANEL_CLIP=1; fi
        ./verifica-gl.sh "$mode" impronte >"$dir/$mode.log" 2>&1
    done
fi
# Changes in projection must not affect membership, identity or motion.
for mode in 960x540 1920x1080 1280x720; do
    grep -E '^GL (company |society |runner |moved )' "$dir/$mode.log" >"$dir/$mode.txt"
    cmp "$dir/960x540.txt" "$dir/$mode.txt"
done
log="$dir/1280x720.txt"
grep -Eq '^GL company tick=48 .* size=2 a=215 b=220 ' "$log"
grep -Eq '^GL company tick=136 .* size=3 a=215 b=111 ' "$log"
grep -q '^GL runner tick=152 id=220 cause=2 ' "$log"
grep -q '^GL society tick=156 .* alerts=2 ' "$log"
for id in 111 215; do grep -q "^GL runner tick=156 id=$id cause=3 " "$log"; done
grep -Eq '^GL society tick=236 .* returns=[1-9]' "$log"
# Follow the original pair. Verify actual closing distance and that the
# other member is still apart, independent of the aggregate event count.
awk -F '[ =]' '
/^GL company tick=/ && $10==215 {
    if ($4==48 && $12==220) party=$6
    if ($4==136 && $12==111 && $6==party) third=1
    if ($6!=party) next
    if ($4==236 && $12==111 && $22>1280 && $24>0) missing=1
    if ($12!=220 || $4<220 || $4>236) next
    if ($4==220 && $22>384 && $24==220 && $26==1) separated=1
    if (last && $22>=last) exit 1
    last=$22
    if ($4==236 && $22<=240 && !$24 && !$26) joined=1
    steps++
}
END { if(!party || !third || !separated || !missing || !joined || steps!=5)exit 1 }
' "$log"

frames=work/gl/1280x720
ffmpeg -loglevel error -y -i "$frames/scar-108.bmp" -i "$frames/scar-190.bmp" -i "$frames/scar-206.bmp" \
    -filter_complex '[0]crop=376:308:444:52[a];[1]crop=376:308:444:52[b];[2]crop=376:308:444:52[c];[a][b][c]xstack=inputs=3:layout=0_0|380_0|760_0:fill=0x101220' \
    -frames:v 1 grafica/gruppi-civili.png
ffmpeg -loglevel error -y -framerate 10 -start_number 96 -i "$frames/scar-%03d.bmp" \
    -frames:v 115 -vf 'crop=672:420:304:52' -an -c:v libx264 -crf 12 -pix_fmt yuv420p \
    -movflags +faststart grafica/gruppi-civili.mp4
{
    echo './analysis/cattura-gruppi.sh'
    echo 'Mission 3, identical pedestrian events and positions at 960x540, 1280x720 and 1920x1080.'
    echo 'Cause 1 = fire, 2 = simulated near miss, 3 = witness. Gap in map units.'
    grep -E '^GL (runner |moved |company shot |(society|company) tick=(48|64|136|152|156|176|204|220|224|228|232|236|240) )' "$log"
    for mode in 960x540 1280x720 1920x1080; do
        grep -E '^GL (compare|VGA) frame=240 ' "$dir/$mode.log"
    done
} >opengl/prove/gruppi-civili.txt
