# scia.py nome... : colori delle copie della sonda "scia", MUGEN vero (o) e nostro (n), da destra (la piu' nuova) a sinistra
import sys; from PIL import Image; import numpy as np
def tratti(f):
    a=np.array(Image.open(f).convert('RGB').resize((960,540),0)).astype(int); r=a[415]; v=[]; i=0
    while i<960:
        j=i
        while j+1<960 and abs(r[j+1]-r[i]).max()<=3: j+=1
        if j-i>=4: v.append((i//3-160,(j-i+1)//3,tuple(int(x) for x in r[(i+j)//2])))
        i=j+1
    return v
for k in sys.argv[1:]:
    for f in ('o.png','n/n.ppm'):
        try: print(k,f[0],' '.join(f'{x}:{"/".join(map(str,c))}' for x,l,c in tratti(f'/dev/shm/cdz-prove/{k}/{f}')[::-1]))
        except Exception as e: print(k,f,'ERR',e)
