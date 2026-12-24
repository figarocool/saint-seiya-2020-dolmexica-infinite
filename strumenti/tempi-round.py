# tempi-round.py filmato : in quali istanti (tempo della sonda) cambiano cronometro e scritte grandi
import sys,os,subprocess
import numpy as np
from importlib.machinery import SourceFileLoader as S
L=S('leggi',os.path.dirname(os.path.abspath(__file__))+'/leggi-sonda.py').load_module()
p=subprocess.Popen(['ffmpeg','-loglevel','error','-t','22','-i',sys.argv[1],'-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
pr=None; n=0; gr=None
while True:
    b=p.stdout.read(960*540*3)
    if len(b)<960*540*3: break
    a=np.frombuffer(b,np.uint8).reshape(540,960,3).astype(int); v=L.valori(a); n+=1
    if not v: continue
    t=v['k']*80+v['t']; r=a[52:92,445:515]
    # cifre: arancio/giallo scuro ben distinto dal cielo; scritte: arancio acceso nel mezzo
    c=(r[:,:,0]>170)&(r[:,:,2]<90); g=((a[120:380,40:800,0]>200)&(a[120:380,40:800,2]<60)&(a[120:380,40:800,1]<230)).sum()
    if pr is not None and (c^pr).sum()>60: print('cronometro cambia a',t)
    pr=c
    s=0 if g<2000 else 1
    if s!=gr: print('scritta' if s else 'niente scritta',t,'quadro',n); gr=s
