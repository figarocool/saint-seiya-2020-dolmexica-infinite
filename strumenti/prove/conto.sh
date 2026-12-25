#!/bin/bash
# conto.sh schermo caso... : filma la sonda "conto" (contatore dei colpi) nel MUGEN vero e nel nostro e dice, a partire dal primo segno,
# per quanti fotogrammi si vedono la scritta e ogni posizione del segno viola
s=$1; shift; G=/dev/shm/cavalieri-orig; P=~/Scrivania/sorgenti/cavalieri-vita
for n in "$@"; do T=/dev/shm/cdz-prove/$n; rm -rf $T; mkdir -p $T/n; (cd $P; python3 strumenti/crea-sonda.py $T >/dev/null); find $T -mindepth 1 -maxdepth 1 -type d ! -name $n ! -name n -exec rm -r {} +; sed -i -E 's/^mugenversion.*/mugenversion=04,14,2002/I' $T/$n/*.def
for d in $G/corto/chars /dev/shm/cdz-prove/mosse; do mkdir -p $d/$n; cp $T/$n/* $d/$n/; done
export DISPLAY=:$s WINEPREFIX=$G/wine-$s WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; pgrep -f "Xvfb :$s" >/dev/null || { setsid Xvfb :$s -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd $G/corto; wine cdz.exe -nosound -p1 "$n\\$n.def" -p2 "$n\\$n.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep 4
ffmpeg -loglevel error -y -f x11grab -framerate 30 -video_size 960x540 -i :$s+32,127 -t 18 -vf scale=320:180:flags=neighbor -c:v libx264rgb -preset ultrafast -crf 10 $T/o.mp4
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$s" /proc/$p/environ 2>/dev/null && kill $p; done
cd $T/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; { for i in $(seq 200 2 1160); do echo "$i foto tubo.ppm"; done; echo 1165 fine; } > c.txt; rm -f tubo.ppm; mkfifo tubo.ppm
ffmpeg -loglevel error -y -f image2pipe -c:v ppm -framerate 30 -i tubo.ppm -vf scale=320:180:flags=neighbor -c:v libx264rgb -preset ultrafast -crf 10 $T/n.mp4 & F=$!; exec 7>tubo.ppm
CDZ_FERMI=1 CDZ_LOTTA="$n/$n.def|$n/$n.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 ${PROG:-$P/cavalieri-pc} > log.txt 2>&1; exec 7>&-; wait $F
python3 - $n <<'Q'
import sys,subprocess,numpy as np
for v in 'on':
    b=subprocess.run(['ffmpeg','-v','error','-i',f'/dev/shm/cdz-prove/{sys.argv[1]}/{v}.mp4','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
    a=np.frombuffer(b,np.uint8)[:len(b)//172800*172800].reshape(-1,180,320,3).astype(int); r=[]
    for q in a:
        z=q[38:43]; m=np.where((z[:,:,0]>190)&(z[:,:,1]<70)&(z[:,:,2]>190))[1]; segno=int(round(m.mean()-160,-1)) if len(m) else None
        z=q[58:88,0:75]; scritta=((z[:,:,0]>200)&(z[:,:,1]<120)&(z[:,:,2]<60)).sum()>12
        r.append((segno,bool(scritta)))
    i=next((i for i,x in enumerate(r) if x[0] is not None),None)
    if i is None: print(sys.argv[1],v,'nessun segno',sum(x[1] for x in r)); continue
    u=[];
    for x in r[i:]:
        if u and u[-1][0]==x: u[-1][1]+=2
        else: u.append([x,2])
    print(sys.argv[1],v,' '.join(f"{x[0]}{'+HITS' if x[1] else ''}:{n}" for x,n in u if n>2))
Q
done
