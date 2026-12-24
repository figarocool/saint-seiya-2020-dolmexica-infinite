#!/bin/bash
# Avvia un combattimento nel MUGEN originale (Wine, schermo virtuale, senza audio) e lo fotografa.
# Uso: strumenti-originale.sh cartella-foto livello personaggio1 personaggio2 [secondi...]
G=/dev/shm/cavalieri-orig
SCHERMO=${SCHERMO:-77}
export DISPLAY=:$SCHERMO WINEPREFIX=$G/wine-$SCHERMO WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
pgrep -f "Xvfb :$SCHERMO" >/dev/null || { setsid Xvfb :$SCHERMO -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
D=$1; S=$2; P1=$3; P2=$4; shift 4; mkdir -p "$D"; cd $G/gioco || exit 1
wine cdz.exe -nosound -p1 "$P1" -p1.ai 1 -p2 "$P2" -p2.ai 1 -s "$S" -rounds 1 >/dev/null 2>&1 &
inizio=$SECONDS
for t in "$@"; do
  # se il gioco si ferma con la finestra di errore, inutile aspettare
  if [ -n "$(xdotool search --onlyvisible --name "^(Error|M.U.G.E.N Error)" 2>/dev/null)" ]; then echo "errore nell originale"; break; fi
  while [ $((SECONDS-inizio)) -lt $t ]; do sleep 0.1; done
  ffmpeg -loglevel error -y -f x11grab -video_size 1024x768 -i :$SCHERMO -frames:v 1 "$D/orig_$t.png"
done
for p in $(pgrep -f 'cdz.exe'); do grep -qzx "DISPLAY=:$SCHERMO" /proc/$p/environ 2>/dev/null && kill $p; done
