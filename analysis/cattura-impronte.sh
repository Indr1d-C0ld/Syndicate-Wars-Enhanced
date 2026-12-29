#!/bin/bash
set -eu
cd "$(dirname "$0")"
if [[ ${1:-} == --confronto ]]; then
    # Keep the clips on the same game frames. The first three hits land
    # in this crop, followed by a pause while the fourth hits off camera.
    for material in vetro cemento metallo; do
        test -s "grafica/impronte-$material.mp4" || {
            echo "Manca la ripresa del materiale $material. Esegui prima ./analysis/cattura-impronte.sh" >&2
            exit 1
        }
    done
    pane="crop=472:510:28:30,pad=480:570:4:56:color=0x100f20"
    title="drawtext=font='DejaVu Sans Mono':fontsize=23:x=24:y=19"
    ffmpeg -y -loglevel error -i grafica/impronte-vetro.mp4 -i grafica/impronte-cemento.mp4 \
        -i grafica/impronte-metallo.mp4 -filter_complex "\
        [0:v]$pane,$title:fontcolor=0x89ecf7:text='01   VETRO / GLASS'[v];\
        [1:v]$pane,$title:fontcolor=0xffcf8a:text='02   CEMENTO / CONCRETE'[c];\
        [2:v]$pane,$title:fontcolor=0xcab5ff:text='03   METALLO / METAL'[m];\
        [v][c][m]hstack=inputs=3:shortest=1[out]" -map '[out]' -an \
        -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart grafica/impronte-confronto.mp4
    # Frame 110 in the game is frame 25 of the half-rate comparison.
    ffmpeg -y -loglevel error -i grafica/impronte-confronto.mp4 -vf 'select=eq(n\,25)' \
        -frames:v 1 grafica/impronte-ombre.png
    exit 0
fi
dir=work/gl/1280x720
for pair in 1:vetro 2:cemento 3:metallo; do
    tag=impronte-${pair#*:}
    rm -f "$dir"/scar-???.bmp
    SWFX_SCAR_MATERIAL=${pair%:*} SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 impronte >"work/$tag.log"
    cp "work/$tag.log" "opengl/prove/$tag-1280x720.log"
    # Check only the first three bursts, before the second impact site.
    awk -v material="${pair#*:}" '
        /^GL facets / {
            frame=substr($3,7)+0
            if (frame<80 || frame>180) next
            faces=substr($4,8)+0
            flashes=substr($5,8)+0
            if (flashes>faces) exit 1
            active+=faces
            lit+=flashes
            count++
        }
        END {
            printf "GL facets material=%s samples=%d reflective=%d bright=%d\n",material,count,active,lit
            if (count!=11 || (material=="cemento" ? active!=0 || lit!=0 : lit==0 || lit>=active)) exit 1
        }' "work/$tag.log"
    for i in {0..90}; do test -s "$dir/scar-$(printf '%03d' "$i").bmp"; done
    # Follow the same wall point even during the initial camera glide.
    for frame in 80 110 150 190; do
        read -r x y < <(awk -v tick="frame=$frame" '
            /^GL scar anchor / && $4==tick {split(substr($5,5),p,",");print p[1],p[2]}
        ' "work/$tag.log")
        src=$(printf '%s/scar-%03d.bmp' "$dir" "$(((frame-60)/2))")
        ffmpeg -y -loglevel error -i "$src" -vf "crop=96:80:$((x-48)):$((y-40))" \
            -frames:v 1 "work/$tag-$frame.png"
    done
    ffmpeg -y -loglevel error -i "work/$tag-80.png" -i "work/$tag-110.png" \
        -i "work/$tag-150.png" -i "work/$tag-190.png" \
        -filter_complex 'xstack=inputs=4:layout=0_0|98_0|196_0|294_0:fill=0x070714' \
        -frames:v 1 "work/$tag-riga.png"
    for i in 025 045 052 065 090; do
        ffmpeg -y -loglevel error -i "$dir/scar-$i.bmp" -pix_fmt rgb24 "grafica/$tag-$i.png"
    done
    ffmpeg -y -loglevel error -framerate 12 -i "$dir/scar-%03d.bmp" -frames:v 91 \
        -vf 'crop=352:198:34:80,scale=960:540:flags=lanczos' \
        -c:v libx264 -crf 14 -pix_fmt yuv420p -movflags +faststart "grafica/$tag.mp4"
done
python3 verifica-impronte.py
ffmpeg -y -loglevel error -i work/impronte-vetro-riga.png -i work/impronte-cemento-riga.png \
    -i work/impronte-metallo-riga.png \
    -filter_complex 'xstack=inputs=3:layout=0_0|0_82|0_164:fill=0x070714,scale=1170:732:flags=neighbor,format=rgb24' \
    -frames:v 1 grafica/impronte-confronto.png
