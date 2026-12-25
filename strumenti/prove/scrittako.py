# scrittako.py filmato quadro-del-colpo : quanto e' visibile il contorno bianco di "K.O." quadro per quadro, contando dal colpo; e tempo di gioco
import sys,os
import numpy as np
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/../leggi-arbitro.py').load_module()
z=int(sys.argv[2]); G=[]; T=[]
for n,q in enumerate(L.quadri(sys.argv[1])):
    if n<z-3: continue
    if n>z+240: break
    G.append(q[100:530,150:860].min(2)); v=L.valori(q); T.append(v['tempo'] if v else None)
m=(np.array(G[60:100])>240).mean(0)>0.95 # bianco fisso mentre la scritta e' ferma
pr=None
print('pixel del contorno',int(m.sum()))
for k,g in enumerate(G):
    b=int(g[m].mean()); 
    if pr is None or abs(b-pr)>4 : print(f'{k-3}:{b}(t{T[k]})',end=' '); pr=b
print()
