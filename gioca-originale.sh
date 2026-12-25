#!/bin/bash
# Pilota il gioco originale con la tastiera: gioca-originale.sh cartella "passo passo ..."
# Passi: un numero = secondi da aspettare, foto:nome = fotografia, altro = tasto (nome xdotool).
G=/dev/shm/cavalieri-orig; S=${SCHERMO:-84}; export DISPLAY=:$S WINEPREFIX=$G/wine-$S WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
pgrep -f "Xvfb :$S" >/dev/null || { setsid Xvfb :$S -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
mkdir -p "$1"; D=$(realpath "$1"); cd $G/gioco || exit 1
wine cdz.exe -nosound ${OPZIONI} >/dev/null 2>&1 &
for p in $2; do case $p in
  foto:*) ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$S+32,127 -frames:v 1 "$D/${p#foto:}.png";;
  tasto:*) xdotool keydown ${p#tasto:}; sleep 0.08; xdotool keyup ${p#tasto:}; sleep 0.15;;
  [0-9]*) sleep $p;;
  *) xdotool keydown $p; sleep 0.08; xdotool keyup $p; sleep 0.15;;
esac; done
for p in $(pgrep -f 'cdz.exe'); do grep -qzx "DISPLAY=:$S" /proc/$p/environ 2>/dev/null && kill $p; done
