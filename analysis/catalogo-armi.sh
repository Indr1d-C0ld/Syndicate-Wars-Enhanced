#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -Wall -O2 -Iwork/sys/usr/include opengl/catalogo.c -l:libpng16.so.16 -o work/catalogo
# Read the exact ramps and DAC conversion from the runtime.
{
 echo '#include <stdio.h>'
 echo "#include <string.h>"
 echo 'typedef unsigned char Uint8; typedef unsigned GLuint; typedef float GLfloat;'
 echo '#define SDL_min(a,b) ((a)<(b)?(a):(b))'
 sed '/^\/\/ Four nearby/,$d' opengl/vga.inc
 echo 'int main(void){vga_colors();puts("P6 16 16 255");fwrite(vga_palette,sizeof vga_palette,1,stdout);}'
} | gcc -x c - -o work/palette-armi
work/palette-armi >work/armi.ppm
names=(UZI MINIGUN RAP "LONG RANGE" FLAMER LASER BEAM ELLASER Q-DEVASTATOR)
filters='scale=960:1152:flags=neighbor'
for i in "${!names[@]}";do
 filters+=",drawtext=fontfile=/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf:text='${names[i]}':fontsize=16:fontcolor=0x98ffff:x=$((i%3*320+160))-tw/2:y=$((i/3*384+350))"
done
work/catalogo | ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 480x576 -r 9 -i - -i work/armi.ppm -filter_complex "[0]$filters[a];[a][1]paletteuse=dither=bayer:bayer_scale=3" -loop 0 grafica/catalogo-armi.gif
