#!/usr/bin/env python3
# scarto.py ID... : di quanti punti (su 320) e' spostato lo sfondo del nostro filmato rispetto all'originale, a ogni mezzo secondo.
# Serve a trovare l'istante in cui la telecamera (e quindi le posizioni) si separano. Il segno + vuol dire: il nostro sfondo e' piu' a destra.
import sys,subprocess,numpy as np
def leggi(f):
    b=subprocess.run(['ffmpeg','-v','error','-i',f,'-vf','fps=2,scale=320:180,format=gray','-f','rawvideo','-'],capture_output=True).stdout
    return np.frombuffer(b,np.uint8)[:len(b)//57600*57600].reshape(-1,180,320).astype(float)
for i in sys.argv[1:]:
    o,n=(leggi(f'/dev/shm/cdz-prove/mossf/{i}-{v}.mp4') for v in 'on'); r=[]
    for t in range(min(len(o),len(n))):
        a=o[t,35:105]; migliore=None
        for d in range(-90,91):
            x=a[:,max(0,-d):320-max(0,d)]; m=None
            y=n[t,35:105][:,max(0,d):320-max(0,-d)]
            e=np.median(np.abs(x-y))+np.mean(np.minimum(np.abs(x-y),40))
            if migliore is None or e<migliore[0]: migliore=(e,d)
        r.append(f'{t/2:g}:{migliore[1]:+d}'+('?' if migliore[0]>25 else ''))
    print(i,' '.join(r))
