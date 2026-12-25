#!/usr/bin/env python3
# pari-montaggio.py ID inizio passo uscita.png [n] [semi] : righe alternate originale (sopra) e nostro (sotto), agli stessi istanti
import subprocess,sys
from PIL import Image
i,da,passo,out=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]; n=int(sys.argv[5]) if len(sys.argv)>5 else 18; D='/dev/shm/cdz-prove/mossf/'
F={}
for k in 'on':
    r=subprocess.run(['ffmpeg','-v','error','-ss',str(da),'-i',f'{D}{i}-{k}.mp4','-vf',f'fps={1/passo:.5f},scale=320:180','-frames:v',str(n),'-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE).stdout
    F[k]=[Image.frombytes('RGB',(320,180),r[j:j+172800]) for j in range(0,len(r)-172799,172800)]
R=(n+5)//6; W=Image.new('RGB',(1920,R*366))
for k,dy in (('o',0),('n',180)):
    for j,f in enumerate(F[k][:n]): W.paste(f,(j%6*320,j//6*366+dy))
W.save(out)
