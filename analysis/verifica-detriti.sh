#!/bin/bash
set -eu
cd "$(dirname "$0")"
source work/env
gcc $CFLAGS $CPPFLAGS -Iwork/build/bflibrary/include -Iwork/fx/src -Iwork/fx/bflibrary/include opengl/test-debris.c \
    $LDFLAGS -lm -o work/test-debris
work/test-debris
echo "Verifica detriti superata"
