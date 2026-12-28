#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
cd "$(dirname "$0")"
source work/env
gcc $CFLAGS -O0 $CPPFLAGS -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -ffunction-sections -fdata-sections -Wl,--gc-sections opengl/test-lighting.c \
    work/fx/swrendersoft/src/engintrns.c $LDFLAGS -lm -o work/test-lighting
work/test-lighting
gcc $CFLAGS -O2 $CPPFLAGS -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -fwhole-program -ffunction-sections -fdata-sections -Wl,--gc-sections opengl/test-optics.c \
    $LDFLAGS -lSDL2 -l:libGL.so.1 -lm -o work/test-optics
SDL_VIDEODRIVER=x11 work/test-optics
