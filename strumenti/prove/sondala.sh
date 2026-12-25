#!/bin/bash
# sondala.sh attesa durata : sonda "lampo" filmata nel MUGEN vero (81) e fotografata nel nostro
T=/dev/shm/cdz-prove/sondala; rm -rf $T; mkdir -p $T/n $T/o; cd ~/Scrivania/sorgenti/cavalieri-vita; python3 strumenti/crea-sonda.py $T >/dev/null
for d in /dev/shm/cavalieri-orig/corto/chars /dev/shm/cdz-prove/mosse; do mkdir -p $d/lampo; cp $T/lampo/* $d/lampo/; done
( export DISPLAY=:81 WINEPREFIX=/dev/shm/cavalieri-orig/wine-81 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; pgrep -f "Xvfb :81" >/dev/null || { setsid Xvfb :81 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
cd /dev/shm/cavalieri-orig/corto; wine cdz.exe -nosound -p1 'lampo\lampo.def' -p2 'lampo\lampo.def' -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep ${1:-8}
ffmpeg -loglevel error -y -f x11grab -framerate 60 -video_size 960x540 -i :81+32,127 -t ${2:-25} -c:v libx264rgb -preset ultrafast -qp 0 $T/o.mkv
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:81" /proc/$p/environ 2>/dev/null && kill $p; done ) &
cd $T/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; python3 -c "
for i in range(300,1300): print(i,'foto f%04d.ppm'%i)
print('1310 fine')" > c.txt
CDZ_FERMI=1 CDZ_LOTTA="lampo/lampo.def|lampo/lampo.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 100 ~/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > log.txt 2>&1; echo esito $?; wait
python3 - <<'P'
import subprocess,glob,numpy as np
from PIL import Image
T='/dev/shm/cdz-prove/sondala/'
def serie(fr):
    fr=list(fr); pos=None; out={}; ered={}
    # il quadrato: colore (200,100,50) nel primo fotogramma utile
    for a in fr:
        m=(abs(a.astype(int)-[200,100,50]).sum(2)<14)
        if m[:, :480].sum()>200:
            y,x=np.where(m[:, :480]); pos=(int(np.median(y)),int(np.median(x))); break
    prima=set()
    for i,a in enumerate(fr):
        for k in range(9):
            q=a[118:126,(40+20*k)*3:(40+20*k)*3+6].astype(int).reshape(-1,3).mean(0)
            if q[0]>200 and q[1]<60 and q[2]>200 and k not in prima:
                prima.add(k); out[k]=[tuple(int(v) for v in fr[j][pos]) for j in range(max(0,i-1),min(len(fr),i+66))]; ered[k]=[tuple(int(v) for v in fr[j][182,(40+20*k)*3+3]) for j in range(max(0,i-1),min(len(fr),i+8))]
    return pos,out,ered
def orig():
    p=subprocess.Popen(['ffmpeg','-loglevel','error','-i',T+'o.mkv','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
    while True:
        b=p.stdout.read(960*540*3)
        if len(b)<960*540*3: return
        yield np.frombuffer(b,np.uint8).reshape(540,960,3)[::1].copy()
o=serie(orig()); n=serie(np.array(Image.open(f).convert('RGB')) for f in sorted(glob.glob(T+'n/f*.ppm')))
print(o[0],n[0])
f=lambda l:' '.join('%d/%d/%d'%c for c in l)
for k in range(9):
    for c,s in (('o',o),('n',n)):
        l=s[1].get(k,[]); b=l[0] if l else None; d=[j for j,v in enumerate(l) if max(abs(x-y) for x,y in zip(v,b))>2]
        print(k,c,f(l[:13]),'| ultimo diverso',d[-1:],'| eredita',f(s[2].get(k,[])[:7]))
P
