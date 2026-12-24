# confronta-telecamera.py filmato registro : distanza fra telecamera originale (sonda) e nostra, tappa per tappa
import sys
from importlib.machinery import SourceFileLoader as S
import os
L=S('leggi',os.path.dirname(os.path.abspath(__file__))+'/leggi-sonda.py').load_module()
nostro={}
for r in open(sys.argv[2]):
    s,t,x,y,z=r.split()[:5]
    if s=='7000': nostro.setdefault(int(t),(float(x),float(y),float(z)*100))
orig={v['k']*80+v['t']:(v['x'],v['y'],v['zoom']*100) for v in L.leggi(sys.argv[1])}
def dist(sp): 
    d=[max(abs(a-b) for a,b in zip(orig[t],nostro[t+sp])) for t in orig if t>40 and t+sp in nostro and t<1600]
    return sum(d)/max(1,len(d)) if d else 999
sp=min(range(-3,4),key=dist)
nome=os.path.basename(sys.argv[1])[:-4]; righe=[]; tot=0;n=0
for k in range(20):
    d=[[a-b for a,b in zip(nostro[t+sp],orig[t])] for t in range(k*80,k*80+80) if t in orig and t+sp in nostro]
    if not d: continue
    m=[max((abs(e[i]) for e in d)) for i in range(3)]; f=d[min(len(d)-1,int(len(d)*.9))]
    tot+=len(d)
    if max(m)>float(os.environ.get('SOGLIA','2.5')): righe.append(f'   {k}: massimo x{m[0]:.0f} y{m[1]:.0f} z{m[2]:.0f}  a fine tappa x{f[0]:+.1f} y{f[1]:+.1f} z{f[2]:+.1f}')
print(f'{nome}: media {dist(sp):.2f} (sfasamento {sp}, {tot} fotogrammi)'); print('\n'.join(righe))
