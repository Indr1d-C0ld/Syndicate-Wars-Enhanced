#!/bin/bash
# Modalità tattica panoramica. Nessuna modifica all'installazione di riferimento.
set -eu
cd "$(dirname "$0")/analysis/work"
root=$PWD
mode=1280x720
export SWFX_HD=1 SWFX_TEXT=normal SWFX_RADAR=normal
unset SWFX_HUD SWFX_LIGHTS SWFX_DETAIL
usage() {
    echo 'Uso: ./avvia-wide.sh [960x540|1280x720|1920x1080] [--compatto] [--testo-grande] [--luci] [--dettaglio] [--radar=piccolo|normale|grande] [opzioni FX]'
}
while [ "$#" -gt 0 ]; do
    case "$1" in
        960x540|1280x720|1920x1080) mode=$1 ;;
        --dettaglio) export SWFX_DETAIL=1 ;;
        --luci) export SWFX_LIGHTS=1 ;;
        --compatto) export SWFX_HUD=compact ;;
        --testo-grande) export SWFX_TEXT=large ;;
        --radar=piccolo) export SWFX_RADAR=small ;;
        --radar=normale) export SWFX_RADAR=normal ;;
        --radar=grande) export SWFX_RADAR=large ;;
        --help) usage; exit 0 ;;
        --) shift; break ;;
        -[a-zA-Z]*) break ;;
        *) usage >&2; exit 2 ;;
    esac
    shift
done
if [ "$#" -eq 0 ]; then set -- -g; fi
backend=wide
case "${SWFX_RENDERER:-}" in gl|terrain) backend=gl ;; esac
dir="$root/$backend/$mode"
mkdir -p "$dir" "$root/profiles-$backend"
cd "$dir"
for item in conf data intro language levels maps music qdata sound syndwarsfx_icon.png; do
    if [ ! -L "$item" ]; then ln -s "../../port/$item" "$item"; fi
done
{
    grep -viE '^Res(GameHi|GameLo|Menu)[[:space:]]*=' ../../port/config.ini
    printf '\nResGameHi=%sx8\nResGameLo=640x480x8\nResMenu=640x480x8\n' "$mode"
} > config.ini.tmp
mv config.ini.tmp config.ini
export LD_LIBRARY_PATH="$root/sys/usr/lib/i386-linux-gnu"
export XDG_CONFIG_HOME="$root/profiles-$backend"
exec ../syndwarsfx -W -H -q "$@"
