#!/bin/bash
set -eu
cd "$(dirname "$0")"
export SWFX_VGA_TEST=1 SWFX_VGA_CAPTURE=1
file=work/gl/1280x720/vga-sprite.bmp
unset SWFX_VGA_SHOWCASE SWFX_VGA_BASELINE
# The idle handler can present a duplicate frame on fast machines.
# Align every comparison with turn 60, without retrying assertion failures.
capture_at_turn(){
    local profile=$1 log=$2 attempt
    for attempt in 1 2 3; do
        rm -f "$file"
        ./verifica-gl.sh 1280x720 "$profile" >"$log"
        if grep -q 'GL lighting frame=120 .* turn=15360$' "$log"; then return 0; fi
    done
    echo "Fotogramma 120 fuori sincronia in $log" >&2
    return 1
}
for profile in innesti folla; do
    for option in prima dopo; do
        if [[ $option == prima ]]; then export SWFX_VGA_BASELINE=1; else unset SWFX_VGA_BASELINE; fi
        tag=vga-$profile-$option
        capture_at_turn "$profile" "work/$tag.log"
        ffmpeg -loglevel error -y -i "$file" -pix_fmt rgb24 "grafica/$tag.png"
        if [[ $option == dopo ]]; then cp "work/$tag.log" "opengl/prove/vga-$profile-1280x720.log"; fi
    done
done
SWFX_VGA_SHOWCASE=1 capture_at_turn innesti work/vga-squadra.log
ffmpeg -loglevel error -y -i "$file" -pix_fmt rgb24 grafica/vga-squadra.png
ffmpeg -loglevel error -y -i grafica/vga-innesti-prima.png -i grafica/vga-squadra.png \
    -filter_complex '[0]crop=240:160:460:350[a];[1]crop=240:160:460:350[b];[a][b]hstack,scale=1440:480:flags=neighbor' \
    -frames:v 1 grafica/vga-squadra-confronto.png
gcc -O3 -Wall -Iwork/sys/usr/include opengl/citizen-gallery.c -l:libpng16.so.16 -lm -o work/citizen-gallery
work/citizen-gallery work/civil-vga.png --vga
# Two rows of nine people, each at rest and in mid-stride.
ffmpeg -loglevel error -y -i work/civil-vga.png -filter_complex \
    'color=c=0x141b29:s=1152x512[bg];[0]split=4[a][b][c][d];[a]crop=1152:128:0:4352[a1];[b]crop=1152:128:0:2816[b1];[c]crop=1152:128:1152:4352[c1];[d]crop=1152:128:1152:2816[d1];[a1][b1][c1][d1]vstack=inputs=4[s];[bg][s]overlay=format=rgb' \
    -frames:v 1 grafica/vga-passanti.png
