# cambi.py filmato x y largo alto da a : ai quali tempi di gioco cambia un riquadro dello schermo (960x540), e di quanto
import sys,os
import numpy as np
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/../leggi-arbitro.py').load_module()
x,y,w,h,da,a=map(int,sys.argv[2:8]); pr=None; o=[]
for n,q in enumerate(L.quadri(sys.argv[1])):
    v=L.valori(q); t=v['tempo'] if v else None
    if t is None or not da<=t<=a: continue
    r=q[y:y+h,x:x+w].astype(int)
    if pr is not None and abs(r-pr).mean()>3: o.append(f'{t}:{abs(r-pr).mean():.0f}')
    pr=r
print(' '.join(o))
