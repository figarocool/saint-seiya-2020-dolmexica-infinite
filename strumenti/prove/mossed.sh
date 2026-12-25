#!/bin/bash
# mossed.sh schermo id def durata inizio : mosse nel MUGEN vero con le scritte di debug del secondo giocatore
export DISPLAY=:$1; G=/dev/shm/cavalieri-orig; export WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/mosse
wine cdz.exe -nosound -p1 "Prova\\$2\\$3" -p2 'Bronze Saints\Shiryu\Shiryu.def' -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep ${ASPETTA:-8}
xdotool keydown ctrl; for i in 1 2; do xdotool keydown d; sleep .1; xdotool keyup d; sleep .3; done; xdotool keyup ctrl; sleep $5
ffmpeg -loglevel error -y -f x11grab -framerate ${FPS:-15} -video_size 960x540 -i :$1+32,127 -t $4 -c:v libx264 -preset ultrafast -crf 12 /dev/shm/cdz-prove/mossf/$2-d.mp4
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done
