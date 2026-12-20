#!/bin/bash
set -eu
cd "$(dirname "$0")/work"
source ./env
mkdir -p gl
make -C build -j8
make -C build/src -f Makefile -f ../../../opengl/extra.mk gl-build
mv gl/syndwarsfx.tmp gl/syndwarsfx
