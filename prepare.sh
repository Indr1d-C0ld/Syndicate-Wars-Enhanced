#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/analysis"
rev=bb499d836c8b0ed463a8df9eb1e047033b2c9f43
mkdir -p work
if [[ -e work/fx || -e work/build ]]; then
    echo "Existing source or build tree. Use ./analysis/compila-gl.sh to rebuild or start in a clean checkout." >&2
    exit 1
fi
if [[ ! -e work/env ]]; then
    cat >work/env <<'ENV'
W=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
U=/usr
export CFLAGS="-m32 -fno-PIC -fno-PIE -g -O0"
export CXXFLAGS="$CFLAGS"
export CPPFLAGS=""
export LDFLAGS="-m32 -no-pie -L/usr/lib/i386-linux-gnu"
export PKG_CONFIG_LIBDIR=/usr/lib/i386-linux-gnu/pkgconfig:/usr/share/pkgconfig
ENV
fi
(
    cd work
    source ./env
    git init -q fx
    git -C fx remote add origin https://github.com/swfans/syndwarsfx.git
    git -C fx fetch --depth=1 origin "$rev"
    git -C fx checkout --detach "$rev"
    git -C fx apply ../../grafica-hd.patch
    (cd fx && autoreconf -if)
    mkdir build
    cd build
    CFLAGS="$CFLAGS -O0" CXXFLAGS="$CXXFLAGS -O0" ../fx/configure --disable-lb-wscreen-control --with-data-path=.
    sed -i '/^CFLAGS =/s/$/ -include string.h/' src/Makefile
)
./compila-gl.sh
./genera-materiali.sh
