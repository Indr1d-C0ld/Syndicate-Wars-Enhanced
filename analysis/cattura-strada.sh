#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ ${1:-} != --esporta ]];then
    export SWFX_PANEL_CLIP=1 SWFX_VGA_TEST=1 SWFX_SCAR_MATERIAL=1
    unset SWFX_TRAFFIC_MAP SWFX_ROOM_ZOOM SWFX_DRY_TEST
    for run in hot rain dry; do
        dir=work/fallout-$run
        mkdir -p "$dir"
        case $run in
            hot) export SWFX_FRONTAGE=6 SWFX_ROOM_ZOOM=2 ;;
            rain) unset SWFX_ROOM_ZOOM; export SWFX_FRONTAGE=7 ;;
            dry) export SWFX_DRY_TEST=1 ;;
        esac
        ./verifica-gl.sh 1280x720 impronte >"$dir.log" 2>&1
        cp work/gl/1280x720/scar-???.bmp "$dir/"
    done
    SWFX_FRONTAGE=6 SWFX_SPRITE_SPIN=1 SWFX_ROOM_ZOOM=2 ./verifica-gl.sh 960x540 impronte >work/fallout-spin.log 2>&1
fi
python3 verifica-strada.py work/fallout-{hot,rain,dry,spin}.log
cp work/fallout-{hot,rain,dry,spin}.log opengl/prove/
ffmpeg -y -loglevel error -framerate 12 -i work/fallout-hot/scar-%03d.bmp -frames:v 211 \
    -vf 'crop=800:600:368:80' -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/strada.mp4
ffmpeg -y -loglevel error -framerate 10 -start_number 16 -i work/fallout-rain/scar-%03d.bmp \
    -framerate 10 -start_number 16 -i work/fallout-dry/scar-%03d.bmp \
    -filter_complex '[0]crop=832:576:224:72[a];[1]crop=832:576:224:72[b];[a][b]hstack' \
    -frames:v 160 -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/traffico.mp4
ffmpeg -y -loglevel error -i work/fallout-rain/scar-098.bmp -i work/fallout-dry/scar-098.bmp \
    -filter_complex '[0]crop=832:576:224:72[a];[1]crop=832:576:224:72[b];[a][b]hstack' -frames:v 1 grafica/traffico.png
ffmpeg -y -loglevel error -i work/fallout-hot/scar-084.bmp -vf 'crop=800:600:368:80' -frames:v 1 grafica/strada.png
