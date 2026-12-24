# Cerca la legge di movimento verticale della telecamera originale (livelli con verticalfollow) nei filmati della sonda.
import sys,os,re,pickle
import numpy as np
from concurrent.futures import ProcessPoolExecutor as P
from importlib.machinery import SourceFileLoader as S
R='/dev/shm/cavalieri-orig/'
L=S('leggi',os.path.dirname(os.path.abspath(__file__))+'/leggi-sonda.py').load_module()
def param(n):
    p={}
    for r in open(R+'gioco/stages/'+n+'.def',encoding='latin1'):
        m=re.match(r'\s*(verticalfollow|floortension|tensionhigh|boundhigh|boundlow|zoffset|localcoord)\s*=\s*([-.\d]+)',r,re.I)
        if m: p.setdefault(m[1].lower(),float(m[2]))
    return p
def carica(n):
    return n,param(n),[(v['k'],v['t'],v['y'],v['zoom']) for v in L.leggi(R+'sonda/'+n+'.mkv')]
if __name__=='__main__':
    with P(8) as e: D=list(e.map(carica,sys.argv[1:]))
    pickle.dump(D,open(R+'sonda/vert.pkl','wb'))
    for n,p,d in D: print(n,p,len(d))
