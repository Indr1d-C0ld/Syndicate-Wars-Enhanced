#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
cd "$(dirname "$0")"
source work/env
# Exercise the same civilian classifier, flight timer and facing used by
# the native game. Animation frames have no backing sprite bank here.
src=work/fx/src/people.c
testdir=$(mktemp -d "$PWD/work/civili-XXXXXX")
trap 'rm -f "$testdir/native-flight.inc" "$testdir/check"; rmdir "$testdir"' EXIT
sed -n '/^const struct Direction angle_direction\[\] = {/,/^};/p' work/fx/src/bigmap.c >"$testdir/native-flight.inc"
grep -q angle_direction "$testdir/native-flight.inc"
for signature in 'TbBool person_type_is_basic_civilian' 'TbBool person_is_basic_civilian' \
                 'void change_person_angle_full' 'void make_peep_flee'; do
    test "$(grep -c "^$signature(" "$src")" = 1
    sed -n "/^$signature(/,/^}/p" "$src" >>"$testdir/native-flight.inc"
done
gcc $CFLAGS -O2 -fwhole-program $CPPFLAGS -I"$testdir" -I"$U/include/SDL2" -include work/build/src/config.h \
    -Iwork/build/include/{bullfrog,bfsound,swrender} -Iwork/fx/bflibrary/include -Iwork/fx/src \
    -ffunction-sections -fdata-sections -Wl,--gc-sections opengl/test-civilians.c \
    $LDFLAGS work/build/lib/libbullfrog.a -lm -o "$testdir/check"
"$testdir/check"
echo "Verifica civili superata"
