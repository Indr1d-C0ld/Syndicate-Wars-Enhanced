#!/bin/bash
set -eu
cd "$(dirname "$0")"
source work/env
# Link only the event selection code, without a window or an active mission.
gcc $CFLAGS $CPPFLAGS -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -ffunction-sections -fdata-sections -Wl,--gc-sections opengl/test-girders.c \
    $LDFLAGS -lm -o work/test-girders
work/test-girders
echo "Verifica travi superata"
