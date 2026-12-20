#!/bin/bash
set -eu
cd "$(dirname "$0")/work"
source ./env
make -C build/src -f Makefile -f ../../../opengl/extra.mk test-motion
