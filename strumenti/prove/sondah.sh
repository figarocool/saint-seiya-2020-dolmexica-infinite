#!/bin/bash
# sondah.sh [secondi] : sonda "specchio" nel MUGEN vero (schermo 81) e nel nostro
T=/dev/shm/cdz-prove/sondah; rm -rf $T; mkdir -p $T; cd ~/Scrivania/sorgenti/cavalieri-vita; python3 strumenti/crea-sonda.py $T >/dev/null
for d in /dev/shm/cavalieri-orig/corto/chars /dev/shm/cdz-prove/mosse; do mkdir -p $d/specchio; cp $T/specchio/* $d/specchio/; done
( export DISPLAY=:81 WINEPREFIX=/dev/shm/cavalieri-orig/wine-81 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; pgrep -f "Xvfb :81" >/dev/null || { setsid Xvfb :81 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd /dev/shm/cavalieri-orig/corto; wine cdz.exe -nosound -p1 'specchio\specchio.def' -p2 'specchio\specchio.def' -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep ${1:-24}
ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :81+32,127 -frames:v 1 $T/o.png
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:81" /proc/$p/environ 2>/dev/null && kill $p; done ) &
mkdir -p $T/n; cd $T/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; printf '1600 foto n.ppm\n1610 fine\n' > c.txt
CDZ_FERMI=1 CDZ_LOTTA="specchio/specchio.def|specchio/specchio.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 ~/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > log.txt 2>&1; echo esito $?; wait
python3 - <<'P'
from PIL import Image;import numpy as np
for f in ['o.png','n/n.ppm']:
    a=np.array(Image.open('/dev/shm/cdz-prove/sondah/'+f).convert('RGB')).astype(int); v=[]
    for n in range(10):
        r=a[int(120+42*n)] if 120+42*n<540 else a[0]; m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]; v.append(round(m.mean()/3-20,1) if len(m) else None)
    print(f,v)
P
