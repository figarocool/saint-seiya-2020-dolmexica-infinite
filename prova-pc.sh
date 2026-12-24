#!/bin/bash
# Prova muta della versione PC: prova-pc.sh cartella "p1|p2|livello" fotogramma...   (senza lotta: "")
R=/dev/shm/cavalieri-orig/prova; D=$1; L=$2; shift 2; mkdir -p "$D"; D=$(realpath "$D")
# la cartella temporanea non deve avere spazi: il copione si legge a parole
rm -f "$D"/[0-9]*.png # via le foto della prova precedente
T=$(mktemp -d /dev/shm/cdz.XXXXXX); C="$T/copione.txt"; : > "$C"; [ -n "$COPIONE" ] && echo "$COPIONE" >> "$C"
for f in "$@"; do echo "$f foto $T/$f.ppm" >> "$C"; u=$f; done; echo "$((u+2)) fine" >> "$C"
cd $R || exit 1
[ -n "$L" ] && export CDZ_LOTTA="$L"
SDL_AUDIODRIVER=dummy DISPLAY=:77 LP_NUM_THREADS=${FILI:-2} CDZ_VELOCE=${VELOCE-1} CDZ_COPIONE="$C" timeout ${TEMPO:-55} ${ESEGUIBILE:-/home/stefano/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc} > "$D/log.txt" 2>&1; echo "esito $?"
for p in $T/*.ppm; do [ -f "$p" ] && ffmpeg -loglevel error -y -i "$p" "$D/$(basename "${p%.ppm}").png"; done; rm -r "$T"
