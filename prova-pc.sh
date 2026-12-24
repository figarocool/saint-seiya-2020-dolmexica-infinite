#!/bin/bash
# Prova muta della versione PC: prova-pc.sh cartella "p1|p2|livello" fotogramma...   (senza lotta: "")
R=/dev/shm/cavalieri-orig/prova; D=$1; L=$2; shift 2; mkdir -p "$D"; D=$(realpath "$D")
C="$D/copione.txt"; : > "$C"; [ -n "$COPIONE" ] && echo "$COPIONE" >> "$C"
for f in "$@"; do echo "$f foto $D/$f.ppm" >> "$C"; u=$f; done; echo "$((u+2)) fine" >> "$C"
cd $R || exit 1
[ -n "$L" ] && export CDZ_LOTTA="$L"
SDL_AUDIODRIVER=dummy DISPLAY=:77 CDZ_VELOCE=1 CDZ_COPIONE="$C" timeout ${TEMPO:-55} /home/stefano/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > "$D/log.txt" 2>&1; echo "esito $?"
cd "$D"; for p in *.ppm; do [ -f "$p" ] && ffmpeg -loglevel error -y -i "$p" "${p%.ppm}.png" && rm "$p"; done
