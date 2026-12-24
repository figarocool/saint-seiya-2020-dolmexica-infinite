# leggi-barre.py filmato inizio fine : bordo della vita, bordo del rosso ed energia di P2 quadro per quadro (sonda "barre")
import sys,os
import numpy as np
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/leggi-arbitro.py').load_module()
pr=None; out=[]
for n,a in enumerate(L.quadri(sys.argv[1])):
    v=L.valori(a)
    if not v or not int(sys.argv[2])<=v['tempo']<=int(sys.argv[3]): continue
    r=a[61:64,525:840].astype(int).mean(0); R,G,B=r.T
    ros=np.where((R>110)&(G<95)&(R>B+50))[0]; ch=np.where((R>150)&(G>150)|(G>200))[0]
    e=a[514:517,590:900].astype(int).mean(0); en=np.where((e[:,1]>90)&(e.max(1)-e.min(1)>90))[0]
    x=(int(ros[0]) if len(ros) else -1,int(ros[-1]) if len(ros) else -1,int(ch[-1]) if len(ch) else -1,int(en[-1]) if len(en) else -1)
    if x!=pr: out.append(f"{v['tempo']}:{x[0]},{x[1]}|{x[2]}|{x[3]}")
    pr=x
print('  '.join(out))
