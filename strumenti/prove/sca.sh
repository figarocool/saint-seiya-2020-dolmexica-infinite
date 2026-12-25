#!/bin/bash
# volo.sh schermo caso... : sonda "volo" nel MUGEN vero e nel nostro, dichiarata per il MUGEN vecchio
s=$1; shift; G=/dev/shm/cavalieri-orig; P=~/Scrivania/sorgenti/cavalieri-vita
for k in "$@"; do n=$k; T=/dev/shm/cdz-prove/$n; rm -rf $T; mkdir -p $T/n; (cd $P; python3 strumenti/crea-sonda.py $T >/dev/null); find $T -mindepth 1 -maxdepth 1 -type d ! -name $n ! -name n -exec rm -r {} +; :; sed -i -E 's/^mugenversion.*/mugenversion=04,14,2002/I' $T/$n/*.def
for d in $G/corto/chars /dev/shm/cdz-prove/mosse; do mkdir -p $d/$n; cp $T/$n/* $d/$n/; done
q=$n; [ -f $T/$n/$n-2.def ] && q=$n-2 # sonde con due personaggi diversi
export DISPLAY=:$s WINEPREFIX=$G/wine-$s WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; pgrep -f "Xvfb :$s" >/dev/null || { setsid Xvfb :$s -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd $G/corto; wine cdz.exe -nosound -p1 "$n\\$n.def" -p2 "$n\\$q.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & if [ -n "$TASTO" ]; then sleep 8; xdotool keydown $TASTO; sleep 8; else sleep ${ATTESA:-16}; fi
ffmpeg -loglevel error -y -f x11grab -framerate 10 -video_size 960x540 -i :$s+32,127 -t 0.1 -frames:v 1 $T/o.png
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$s" /proc/$p/environ 2>/dev/null && kill $p; done; sleep .5
cd $T/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; printf '760 foto n.ppm\n770 fine\n' > c.txt; [ -n "$NOSTRO" ] && sed -i "1i 5 $NOSTRO 755" c.txt
CDZ_FERMI=1 CDZ_LOTTA="$n/$n.def|$n/$q.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 40 $P/cavalieri-pc > log.txt 2>&1
python3 - $k <<'Q'
import sys;from PIL import Image;import numpy as np
for f in ['o.png','n/n.ppm']:
    a=np.array(Image.open(f'/dev/shm/cdz-prove/{sys.argv[1]}/'+f).convert('RGB')).astype(int); v=[]
    for n in range(10):
        r=a[int(120+42*n)]; m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]; v.append(float(round(m.mean()/3-160,1)) if len(m) else None)
    print(sys.argv[1],f[0],v)
Q
done
