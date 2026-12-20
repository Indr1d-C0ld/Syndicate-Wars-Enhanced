#!/bin/bash
set -eu
cd "$(dirname "$0")"
gcc -O3 -Wall -Iwork/sys/usr/include opengl/sagome.c -l:libpng16.so.16 -lm -o work/sagome-vga
exe=$PWD/work/sagome-vga
mkdir -p ../mods/metro/impermeabile-vga
cd ../mods/metro/impermeabile-vga
"$exe" --vga
"$exe" --tiro
"$exe" --moto
"$exe" --caduta
"$exe" --arti
"$exe" --attesa
for part in {0..42};do "$exe" --andatura "$part";done
