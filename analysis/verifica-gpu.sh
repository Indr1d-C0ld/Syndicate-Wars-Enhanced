#!/bin/bash
set -eu
cd "$(dirname "$0")/work"
source ./env
export SDL_VIDEODRIVER=x11
gcc $CPPFLAGS $CFLAGS $LDFLAGS -I"$U/include/SDL2" ../sdl-probe.c -lSDL2 -o probe
echo 'SDL2 i386, impostazione corrente'
./probe
echo 'Presentazione software'
SDL_FRAMEBUFFER_ACCELERATION=0 ./probe
echo 'Richiesta OpenGL'
SDL_FRAMEBUFFER_ACCELERATION=opengl ./probe
