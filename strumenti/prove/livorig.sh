#!/bin/bash
# livorig.sh schermo resto : nel MUGEN vero, un livello ogni tre, lottatori fermi
export DISPLAY=:$1; G=/dev/shm/cavalieri-orig; export WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; mkdir -p $G/livfermi; cd $G/corto; i=0
pgrep -f "Xvfb :$1" >/dev/null || { setsid Xvfb :$1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
for f in stages/*.def; do n=$(basename "$f" .def); i=$((i+1)); [ $((i%3)) = $2 ] || continue
wine cdz.exe -nosound -p1 'Bronze Saints\Seiya de Pegaso\Seiya de Pegaso.def' -p2 'Bronze Saints\Shiryu\Shiryu.def' -s "$n.def" -rounds 1 >/dev/null 2>&1 &
sleep 20; for k in 1 2 3; do ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$1+32,127 -frames:v 1 "$G/livfermi/$n-$k.png"; sleep .6; done
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done; sleep 1; done; touch $G/livfermi/fatto$2
