# leggi-costanti.py cartella_chars originale.mkv nostro.mkv : tabella dei valori predefiniti letti dalla sonda "costanti"
import sys,os,re
import numpy as np
from importlib.machinery import SourceFileLoader as S
d=os.path.dirname(os.path.abspath(__file__)); L=S('arb',d+'/leggi-arbitro.py').load_module()
testo=open(d+'/crea-sonda.py').read(); i=testo.index("COSTANTI='''"); j=testo.index('\nif __name__',i); spazio={}; exec(testo[i:j],spazio); E=spazio['ESPRESSIONI']
def leggi(film):
    ris={}
    for a in L.quadri(film):
        v=[]
        for n in range(4):
            r=a[120+24*n].astype(int); m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]
            v.append(round(m.mean()/3+0.2)-20 if len(m) and m.max()-m.min()<16 else None)
        if None in v or v[0]%3 or v[0]//3>=len(E): continue
        ris.setdefault(v[0]//3,[]).append(v[3]//10*250+v[1]+v[2]/100-128)
    return {k:float(np.median(x)) for k,x in ris.items()}
a=leggi(sys.argv[2]); b=leggi(sys.argv[3])
for k,e in enumerate(E):
    x,y=a.get(k),b.get(k); print(f"{'  ' if x is not None and y is not None and abs(x-y)<0.03 else '* '}{e:58} originale {x} nostro {y}")
