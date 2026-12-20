#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p work ../mods/{neon,metro/impermeabile,metro/impermeabile-vga}
for tool in metro neon sagome; do
    gcc -O3 -Iwork/sys/usr/include "opengl/$tool.c" -l:libpng16.so.16 -lm -o "work/$tool"
done
bin=$PWD/work
(cd ../mods/neon && "$bin/neon")
(cd ../mods/metro && "$bin/metro")
(cd ../mods/metro/impermeabile && "$bin/sagome")
cd ../mods/metro/impermeabile-vga
printf '%s\n' --vga --tiro --moto --caduta --arti --attesa | xargs -P "${JOBS:-4}" -n1 "$bin/sagome"
seq 0 42 | xargs -P "${JOBS:-4}" -n1 "$bin/sagome" --andatura
