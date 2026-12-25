#!/bin/bash
# modo.sh nome voceMenu due(0/1) seme fine passoFoto : apre quella voce del menu, sceglie, gioca a tasti a raffica e fotografa
S=/tmp/claude-1000/s/084981175825/scratchpad; W=/dev/shm/cdz-prove/modi/$1; rm -rf $W; mkdir -p $W; cd $W; for d in assets font fonts; do ln -sfn ~/Scrivania/Saint-Seiya-Mugen/$d $d; done
python3 - $2 $3 $4 $5 $6 > c.txt <<'P'
import sys,random
v,due,seme,fine,passo=map(int,sys.argv[1:]); r=random.Random(seme); o=[]
for k in range(v): o.append((200+10*k,'giu',4))
t=260+10*v; o.append((t,'a',4)); t+=90
for k in range(14):
    if k%3==2:
        o.append((t,r.choice(['destra','giu']),4)); 
        if due: o.append((t+3,'2'+r.choice(['destra','giu']),4))
        t+=15
    o.append((t,'a',4)); 
    if due: o.append((t+8,'2a',4))
    t+=40
while t<fine:
    for p in (['','2'] if due else ['']): o.append((t,p+r.choice(['a','b','x','y','sinistra','destra','destra','giu','su','start'] if r.random()<.1 else ['a','b','x','y','sinistra','destra']),r.choice([4,9,14])))
    t+=17
f=[(k,'foto',f'b{k:06d}.ppm') for k in range(400,fine,passo)]
for x in sorted(o+f,key=lambda x:x[0]): print(*x)
print(fine+20,'fine')
P
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_VINCI=${VINCI:-100} CDZ_SEME=$4 CDZ_COPIONE=c.txt nice timeout ${T:-100} $S/bin/finale8 > log.txt 2>&1; e=$?
python3 - $1 <<'P'
import glob,sys;from PIL import Image
f=sorted(glob.glob('b*.ppm'))[-48:]; F=Image.new('RGB',(8*240,6*135))
for i,x in enumerate(f): F.paste(Image.open(x).resize((240,135)),((i%8)*240,(i//8)*135))
F.save(f'/dev/shm/cdz-prove/modi/{sys.argv[1]}.png')
P
echo "$1 esito $e, foto $(ls b*.ppm | wc -l)"; rm -f b*.ppm
