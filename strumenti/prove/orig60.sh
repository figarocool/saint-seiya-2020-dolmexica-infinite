#!/bin/bash
# orig60.sh schermo personaggio secondi : filma una sonda nel MUGEN vero a 60 quadri al secondo, sullo stesso livello di filma60.sh
R=/dev/shm/cavalieri-orig; s=$1; n=$2; export DISPLAY=:$s WINEPREFIX=$R/wine-$s WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
pgrep -f "Xvfb :$s" >/dev/null || { setsid Xvfb :$s -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
mkdir -p $R/corto/chars/$n; cp $R/gioco/chars/$n/* $R/corto/chars/$n/
cd $R/corto; wine cdz.exe -nosound -p1 "$n\\$n.def" -p2 "$n\\$n.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 &
ffmpeg -loglevel error -y -f x11grab -framerate 60 -video_size 960x540 -i :$s+32,127 -t $3 -c:v libx264rgb -qp 0 -preset ultrafast $R/sonda/$n-o60.mkv
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$s" /proc/$p/environ 2>/dev/null && kill $p; done
