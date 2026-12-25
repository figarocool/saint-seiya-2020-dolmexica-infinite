#!/bin/bash
# sondae.sh nome secondi "fotogrammi nostri" fps : sonda generica, filma l'originale e fotografa il nostro
N=$1; T=/dev/shm/cdz-prove/sonda-$N; rm -rf $T; mkdir -p $T/c $T/n; cd ~/Scrivania/sorgenti/cavalieri-vita; python3 strumenti/crea-sonda.py $T/c >/dev/null
for d in /dev/shm/cavalieri-orig/corto/chars /dev/shm/cdz-prove/mosse; do mkdir -p $d/$N; cp $T/c/$N/* $d/$N/; done
if [ -z "$SOLO" ]; then ( export DISPLAY=:81 WINEPREFIX=/dev/shm/cavalieri-orig/wine-81 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; pgrep -f "Xvfb :81" >/dev/null || { setsid Xvfb :81 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd /dev/shm/cavalieri-orig/corto; wine cdz.exe -nosound -p1 "$N\\$N.def" -p2 "$N\\$N.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep 3
ffmpeg -loglevel error -y -f x11grab -framerate ${4:-2} -video_size 960x540 -i :81+32,127 -t $2 -c:v libx264 -preset ultrafast -crf 10 /dev/shm/cdz-prove/sonda-$N.mp4
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:81" /proc/$p/environ 2>/dev/null && kill $p; done ) & fi
cd $T/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; for f in $3; do printf '%d foto f%05d.ppm\n' $f $f; u=$f; done > c.txt; echo "$((u+5)) fine" >> c.txt
CDZ_FERMI=1 CDZ_LOTTA="$N/$N.def|$N/$N.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 ~/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > log.txt 2>&1; echo esito $?; wait
