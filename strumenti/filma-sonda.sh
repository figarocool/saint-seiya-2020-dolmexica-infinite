#!/bin/bash
# filma-sonda.sh livello schermo : filma l'originale con la sonda
R=/dev/shm/cavalieri-orig; S=$2; export DISPLAY=:$S WINEPREFIX=$R/wine-$S WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; mkdir -p $R/sonda
pgrep -f "Xvfb :$S" >/dev/null || { setsid Xvfb :$S -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd $R/gioco; timeout ${3:-34} wine cdz.exe -nosound -p1 "${CHI:-sonda}\\${CHI:-sonda}.def" -p1.ai 1 -p2 "${CHI:-sonda}\\${CHI:-sonda}.def" -p2.ai 1 -s "$1.def" -rounds 1 >/dev/null 2>&1 &
ffmpeg -loglevel error -y -f x11grab -framerate 30 -video_size 960x540 -i :$S+32,127 -t $((${3:-34}-1)) -c:v libx264rgb -qp 0 -preset ultrafast "$R/sonda/${NOME:-$1}.mkv"; wait
