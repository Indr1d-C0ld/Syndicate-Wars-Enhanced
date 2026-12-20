#!/bin/bash
set -eu
cd "$(dirname "$0")"
source work/env
# Run the native damage calculation on an isolated map.
sed -n "/^int vehicle_hit_by_bullet(/,/^}/p" work/fx/src/vehicle.c >work/vehicle-contact.inc
gcc $CFLAGS $CPPFLAGS -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Iwork opengl/test-city.c \
    $LDFLAGS -lm -o work/test-city
work/test-city
echo "Verifica macerie superata"
