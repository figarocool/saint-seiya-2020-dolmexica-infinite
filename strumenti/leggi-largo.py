# leggi-largo.py filmato : posizioni e distanze della sonda "largo", ogni 20 fotogrammi di gioco
import sys,os
import numpy as np
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/leggi-arbitro.py').load_module()
N='t T x schermo dietroC davantiC p2corpo dietro p2asse xN'.split(); ult=-99
for a in L.quadri(sys.argv[1]):
    v=[]
    for n in range(len(N)):
        r=a[120+24*n].astype(int); m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]
        if len(m): v.append(round(m.mean()/3+0.2))
        else: v.append(None)
    if v[0] is None or v[1] is None: continue
    t=v[0]-20+(v[1]-20)//5*240
    if (len(sys.argv)>2 and int(sys.argv[2])<=t<=int(sys.argv[3])) or (len(sys.argv)<3 and t//20!=ult and t>=180): print(t,{k:(q-150 if q is not None else '-') for k,q in zip(N[2:],v[2:])}); ult=t//20
