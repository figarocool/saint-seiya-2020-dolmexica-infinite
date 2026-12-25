#!/bin/bash
# mosseo2.sh schermo id def : come mosseo.sh ma in id-q.mp4, per confrontare il MUGEN vero con se stesso (quanto conta il caso)
export DISPLAY=:$1; G=/dev/shm/cavalieri-orig; export WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/mosse; mkdir -p /dev/shm/cdz-prove/mossf
pgrep -f "Xvfb :$1" >/dev/null || { setsid Xvfb :$1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
wine cdz.exe -nosound -p1 "Prova\\$2\\$3" -p2 'Bronze Saints\Shiryu\Shiryu.def' -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep 3
ffmpeg -loglevel error -y -f x11grab -framerate 10 -video_size 960x540 -i :$1+32,127 -t ${4:-55} -vf scale=320:180 -c:v libx264 -preset ultrafast -crf 18 /dev/shm/cdz-prove/mossf/$2-q.mp4
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done
