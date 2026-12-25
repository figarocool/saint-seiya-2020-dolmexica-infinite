#!/bin/bash
# scegli.sh schermo nome destra giu tasto : sceglie un personaggio dal menu vero e fotografa il volto nella lotta
G=/dev/shm/cavalieri-orig; T=/dev/shm/cdz-prove/volti; export DISPLAY=:$1 WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/gioco
pgrep -f "Xvfb :$1" >/dev/null || { setsid Xvfb :$1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
k(){ xdotool keydown $1; sleep 0.08; xdotool keyup $1; sleep 0.25; }; f(){ ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$S+32,127 -frames:v 1 $T/$1.png; }; S=$1
wine cdz.exe -nosound >/dev/null 2>&1 & sleep 15; k p; sleep 8; for i in $(seq $4); do k s; done; for i in $(seq $3); do k d; done; sleep .5; f $2-a; k $5; for j in $(seq 7); do sleep 2.5; k minus; done; sleep 6; f $2-b
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$S" /proc/$p/environ 2>/dev/null && kill $p; done
