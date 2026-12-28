#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
cd "$(dirname "$0")"
source work/env
tmp=$(mktemp -d "$PWD/work/test-icona-XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
gcc $CPPFLAGS $CFLAGS -I"$U/include/SDL2" -UNDEBUG -Wall -Wextra \
    opengl/test-window-icon.c $LDFLAGS -lSDL2 -lpng16 -o "$tmp/test"
cd "$tmp"
SDL_VIDEODRIVER=dummy ./test
