#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=work/gl/1280x720
if [[ ${1:-} != --esporta ]];then
    export SWFX_VGA_TEST=1
    for test in cold:1:1 glass:2:1 hot:2:2;do
        IFS=: read -r label heat material <<<"$test"
        out=work/frontage-$label
        mkdir -p "$out"
        SWFX_FRONTAGE=$heat SWFX_SCAR_MATERIAL=$material SWFX_PANEL_CLIP=1 \
            ./verifica-gl.sh 1280x720 impronte >"$out.log" 2>&1
        cp "$dir"/scar-???.bmp "$out/"
    done
    export SWFX_WING_TEST=2 SWFX_ROOM_HIT=1 SWFX_RUBBLE_TEST=1
    SWFX_RECEIVER_VIEW=0 SWFX_SPRITE_SPIN=1 ./verifica-gl.sh 960x540 demolizione >work/frontage-spin.log 2>&1
    SWFX_RECEIVER_VIEW=4 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 demolizione >work/frontage-street4.log 2>&1
fi
python3 verifica-facciate-vicine.py work/frontage-{cold,glass,hot,street4,spin}.log
cp work/frontage-{cold,glass,hot,street4,spin}.log opengl/prove/
for entry in cold:052 glass:052 glass:206 hot:046;do
    IFS=: read -r label n <<<"$entry"
    ffmpeg -y -loglevel error -i "work/frontage-$label/scar-$n.bmp" -pix_fmt rgb24 "grafica/vga-parete-$label-$n.png"
done
for i in 214 238;do
    ffmpeg -y -loglevel error -i "$dir/ruin-$i.bmp" -pix_fmt rgb24 "grafica/vga-vicina-$i.png"
done
ffmpeg -y -loglevel error -framerate 15 -i work/frontage-cold/scar-%03d.bmp \
    -framerate 15 -i work/frontage-glass/scar-%03d.bmp -frames:v 211 \
    -filter_complex '[0]crop=320:200:32:72[a];[1]crop=320:200:32:72[b];[a][b]hstack,scale=1920:600:flags=neighbor' \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/vetrate.mp4
ffmpeg -y -loglevel error -framerate 15 -i work/frontage-hot/scar-%03d.bmp -frames:v 211 \
    -vf 'crop=384:216:12:60,scale=1152:648:flags=neighbor' -c:v libx264 -crf 10 -pix_fmt yuv420p \
    -movflags +faststart grafica/intonaco.mp4
ffmpeg -y -loglevel error -framerate 12 -start_number 157 -i "$dir/ruin-%03d.bmp" -frames:v 194 \
    -c:v libx264 -crf 10 -pix_fmt yuv420p -movflags +faststart grafica/edificio-vicino.mp4
ffmpeg -y -loglevel error -i work/frontage-glass/scar-%03d.bmp \
    -vf 'select=eq(n\,19)+eq(n\,38)+eq(n\,52)+eq(n\,206),crop=290:180:44:84,scale=580:360:flags=neighbor,tile=2x2:padding=4' \
    -frames:v 1 grafica/vetrate.png
ffmpeg -y -loglevel error -i work/frontage-cold/scar-052.bmp -i work/frontage-glass/scar-052.bmp \
    -filter_complex '[0]crop=320:200:32:72[a];[1]crop=320:200:32:72[b];[a][b]hstack,scale=1920:600:flags=neighbor' \
    -frames:v 1 grafica/vetrate-confronto.png
ffmpeg -y -loglevel error -i work/frontage-hot/scar-046.bmp \
    -vf 'crop=384:216:12:60,scale=1152:648:flags=neighbor' -frames:v 1 grafica/intonaco-anteprima.png
