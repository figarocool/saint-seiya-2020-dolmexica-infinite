#!/bin/bash
# finorig.sh schermo nome testo secondi : arcade di un incontro nel MUGEN vero, filmata
S=/tmp/claude-1000/s/084981175825/scratchpad; G=/dev/shm/cavalieri-orig; export DISPLAY=:$1 WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
pgrep -f "Xvfb :$1" >/dev/null || { setsid Xvfb :$1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
read g d <<< "$3"; cd $G/corto; wine cdz.exe -nosound >/dev/null 2>&1 & sleep 14
salta=$5; k(){ xdotool keydown $1; sleep 0.08; xdotool keyup $1; sleep 0.15; }
k p; sleep 5; for((i=0;i<g;i++)); do k s; done; t=d; [ $d -lt 0 ] && t=a && d=$((-d)); for((i=0;i<d;i++)); do k $t; done; ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$1+32,127 -frames:v 1 $S/fin/$2-sel.png; sleep .5; k p
ffmpeg -loglevel error -y -f x11grab -framerate 2 -video_size 960x540 -i :$1+32,127 -t $4 -c:v libx264 -preset ultrafast -crf 23 $S/fin/$2-orig.mp4 & F=$!
[ -n "$salta" ] && { sleep 4; k p; }; for((i=0;i<$4/4-2;i++)); do sleep 3.8; k F1; done; wait $F
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done
