# traccia.py filmato registro tappa asse : originale/nostro fotogramma per fotogramma
import sys,os
from importlib.machinery import SourceFileLoader as S
L=S('leggi',os.path.dirname(os.path.abspath(__file__))+'/leggi-sonda.py').load_module()
n={}
for r in open(sys.argv[2]):
    s,t,x,y,z=r.split()
    if s=='7000': n.setdefault(int(t),dict(x=float(x),y=float(y),zoom=float(z)))
o={v['k']*80+v['t']:v for v in L.leggi(sys.argv[1])}
for k in map(int,sys.argv[3].split(',')):
    a=sys.argv[4]; c=100 if a=='zoom' else 1
    print(k,a,' '.join(f"{t-k*80}:{o[t][a]*c:.1f}/{n[t][a]*c:.1f}" for t in sorted(o) if k*80<=t<k*80+50 and t in n))
