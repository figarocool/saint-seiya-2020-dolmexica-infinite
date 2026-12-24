#!/usr/bin/env python3
# Confronta i nostri livelli con quelli del MUGEN originale e misura lo spostamento
# in unita' dello schermo (320 di larghezza). dy positivo = il nostro e' piu' in basso.
import os, re, numpy as np
from PIL import Image
from multiprocessing import Pool
R='/dev/shm/cavalieri-orig/'
def grad(p, orig):
    im=Image.open(p).convert('L')
    if orig: im=im.crop((117,154,907,614))
    im=im.resize((960,round(im.height*960/im.width)),Image.BILINEAR)
    a=np.asarray(im,float); m=a.mean()
    if m<3: return None
    # via le barre sopra e sotto, uguali dappertutto
    a=a[125:470]
    g=np.minimum(np.abs(np.diff(a,axis=0))[:,:-1]+np.abs(np.diff(a,axis=1))[:-1],50)
    g=g-g.mean(); return g/np.sqrt((g*g).sum())
def uno(s):
    zo=re.findall(rb'(?im)^\s*zoffset\s*=\s*(-?[\d.]+)',open(R+f'gioco/stages/{s}.def','rb').read())
    q=R+f'livelli-pc/{s}/200.png'; n=grad(q,0) if os.path.exists(q) else None; ris=[]
    for t in ('7','13'):
        p=R+f'livelli/{s}/orig_{t}.png'
        o=grad(p,1) if os.path.exists(p) else None
        if o is None or n is None: ris.append('   nera/manca'); continue
        c=np.fft.irfft2(np.fft.rfft2(n,(1024,2048))*np.conj(np.fft.rfft2(o,(1024,2048))),(1024,2048))
        i=np.unravel_index(c.argmax(),c.shape); dy=i[0]-1024 if i[0]>512 else i[0]; dx=i[1]-2048 if i[1]>1024 else i[1]
        ris.append(f'dx {dx/3:6.1f} dy {dy/3:6.1f} forza {c.max():.2f}')
    return f'{s:26s} zoffset {zo[0].decode() if zo else "?":>6} | '+' | '.join(ris)
if __name__=='__main__':
    L=sorted(f[:-4] for f in os.listdir(R+'gioco/stages') if f.endswith('.def'))
    with Pool(8) as p: print('\n'.join(p.map(uno,L)))
