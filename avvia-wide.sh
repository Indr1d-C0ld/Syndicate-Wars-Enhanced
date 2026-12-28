#!/bin/bash
# Modalità tattica panoramica. Nessuna modifica all'installazione di riferimento.
set -eu
cd "$(dirname "$0")"
root=$PWD/analysis/work
mode=1280x720
check_only=0
export SWFX_HD=1 SWFX_TEXT=normal SWFX_RADAR=normal
unset SWFX_HUD SWFX_LIGHTS SWFX_DETAIL
usage() {
    echo 'Uso: ./avvia-wide.sh [960x540|1280x720|1920x1080] [--verifica] [--compatto] [--testo-grande] [--luci] [--dettaglio] [--radar=piccolo|normale|grande] [opzioni FX]'
    echo '--verifica controlla i file locali senza avviare il gioco o scrivere configurazioni.'
}
while [ "$#" -gt 0 ]; do
    case "$1" in
        960x540|1280x720|1920x1080) mode=$1 ;;
        --verifica) check_only=1 ;;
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
if ((check_only)); then
    exec python3 -B analysis/verifica-installazione.py "$backend" "$mode"
fi
if [[ ! -f $root/$backend/syndwarsfx || ! -x $root/$backend/syndwarsfx ]]; then
    echo "Eseguibile mancante o non avviabile in analysis/work/$backend. Controlla la compilazione." >&2
    exit 1
fi
if [[ ! -f $root/port/config.ini || ! -r $root/port/config.ini ]]; then
    echo 'Manca un config.ini leggibile in analysis/work/port. Controlla il percorso dei dati.' >&2
    exit 1
fi
if [[ $dir -ef $root/port ]]; then
    echo "La cartella di avvio $dir coincide con i dati originali. Separa i due percorsi." >&2
    exit 1
fi
if [[ -L $dir/config.ini || ( -e $dir/config.ini && ! -f $dir/config.ini ) ]]; then
    echo "Impossibile rigenerare $dir/config.ini senza sostituire un collegamento o un file speciale." >&2
    exit 1
fi
mkdir -p "$dir" "$root/profiles-$backend"
cd "$dir"
for item in conf data intro language levels maps music qdata sound syndwarsfx_icon.png; do
    if [[ ! -e $item && ! -L $item && -e ../../port/$item ]]; then
        ln -sT "../../port/$item" "$item" || [[ -e $item || -L $item ]]
    fi
done
tmp=$(mktemp ./config.ini.XXXXXXXX)
trap 'rm -f -- "$tmp"' EXIT
{
    LC_ALL=C sed -E '/^[[:blank:]]*Res(GameHi|GameLo|Menu)[[:blank:]]*=/Id' "$root/port/config.ini"
    printf '\nResGameHi=%sx8\nResGameLo=640x480x8\nResMenu=640x480x8\n' "$mode"
} > "$tmp"
mv -fT -- "$tmp" config.ini
trap - EXIT
export LD_LIBRARY_PATH="$root/sys/usr/lib/i386-linux-gnu"
export XDG_CONFIG_HOME="$root/profiles-$backend"
exec ../syndwarsfx -W -H -q "$@"
