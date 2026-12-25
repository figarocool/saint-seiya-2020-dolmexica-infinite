#!/usr/bin/env python3
# schizzo.py K... : posto (x-160, y) e grandezza della macchia viola nelle foto della sonda "schizzo", originale e nostra
import sys,numpy as np
from PIL import Image
for k in sys.argv[1:]:
    r=[]
    for f in ('o.png','n/n.ppm'):
        a=np.array(Image.open(f'/dev/shm/cdz-prove/schizzo{k}/{f}').convert('RGB')).astype(int); y,x=np.where((a[:,:,0]>200)&(a[:,:,1]<60)&(a[:,:,2]>200))
        r.append((float(round(x.min()/3-160,1)),float(round(y.min()/3,1)),int(x.max()-x.min()+1),int(y.max()-y.min()+1)) if len(x) else None)
    bene=r[0]==r[1] or (None not in r and max(abs(a-b) for a,b in zip(*r))<=1.1)
    print(k,'uguale' if bene else 'DIVERSA','originale',r[0],'nostro',r[1])
