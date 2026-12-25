#!/bin/bash
# palorig.sh schermo tasto : arcade con Seiya confermato con quel tasto, foto della lotta
export DISPLAY=:$1; G=/dev/shm/cavalieri-orig; export WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/corto; mkdir -p $G/pal
pgrep -f "Xvfb :$1" >/dev/null || { setsid Xvfb :$1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
k(){ xdotool keydown $1; sleep 0.08; xdotool keyup $1; sleep 0.15; }
wine cdz.exe -nosound >/dev/null 2>&1 & sleep 11; k p; sleep 4; k $2; sleep 2; k p; for i in $(seq 7); do sleep 3; ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$1+32,127 -frames:v 1 $G/pal/$2-$i.png; done
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done
