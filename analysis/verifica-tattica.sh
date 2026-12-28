#!/bin/bash
set -eu
cd "$(dirname "$0")"
source work/env
sed -n '/^short do_move_colide(/,/^}/p' work/build/src/melchior-people.c >work/tactical-collision.inc
grep -q tactical_pass work/tactical-collision.inc
sed -n '/^ThingIdx check_for_other_people_on_tile(/,/^}/p' work/build/src/melchior-people.c >work/tactical-contact.inc
grep -q 'ThingIdx found = 0;' work/tactical-contact.inc
gcc $CFLAGS -Iwork -O2 $CPPFLAGS -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -ffunction-sections -fdata-sections -Wl,--gc-sections opengl/test-tactical.c \
    $LDFLAGS -lm -o work/test-tactical
work/test-tactical
echo "Verifica tattica superata"
