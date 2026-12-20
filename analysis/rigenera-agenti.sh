#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -O3 -Wall -Iwork/sys/usr/include opengl/sagome.c -l:libpng16.so.16 -lm -o work/vest
mkdir -p work/vest-new
(
 cd work/vest-new
 printf '%s\n' --vga --tiro --moto --caduta --arti --attesa | xargs -P 4 -n1 ../vest
 seq 0 42 | xargs -P 20 -n1 ../vest --andatura
)
cp work/vest-new/* ../mods/metro/impermeabile-vga/
