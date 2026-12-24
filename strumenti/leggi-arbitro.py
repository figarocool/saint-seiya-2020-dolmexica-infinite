# leggi-arbitro.py filmato|cartella-di-foto : i cambiamenti di stato del round, col tempo del gioco
import sys,os,subprocess
import numpy as np
N='t T round s S a A vita sN sNN vitaN ctrl win matchover ts tsN'.split()
def valori(a):
    v=[]
    for n in range(len(N)):
        r=a[120+24*n].astype(int); m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]
        if not len(m): return None
        v.append(round(m.mean()/3+0.2)-20)
    v=dict(zip(N,v))
    return dict(tempo=v['t']+v['T']//5*240,round=v['round']/20,stato=v['s']+v['S']//5*200,anim=v['a']+v['A']//5*200,vita=v['vita']*5,statoN=v['sN']+v['sNN']//5*200,vitaN=v['vitaN']*5,ctrl=v['ctrl']/20,win=v['win']/20,fine=v['matchover']/20,_ts=v['ts'],_tsN=v['tsN'])
def quadri(f):
    p=subprocess.Popen(['ffmpeg','-loglevel','error','-i',f,'-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
    while True:
        b=p.stdout.read(960*540*3)
        if len(b)<960*540*3: break
        yield np.frombuffer(b,np.uint8).reshape(540,960,3)
if __name__=='__main__':
    if len(sys.argv)>3: # leggi-arbitro.py filmato da a : tutti i valori, quadro per quadro
        for n,a in enumerate(quadri(sys.argv[1])):
            if int(sys.argv[2])<=n<=int(sys.argv[3]): print(n,int(a.mean()),{k:int(q) for k,q in (valori(a) or {}).items()})
        sys.exit()
    pr={}; luce=None; ult=0
    for n,a in enumerate(quadri(sys.argv[1])):
        v=valori(a); g=((a[120:380,40:800,0]>200)&(a[120:380,40:800,2]<60)&(a[120:380,40:800,1]<230)).sum()>2500
        l=int(a[60:500].mean())//40
        x=dict(v or {},scritta=int(g)); t=x.pop('tempo',None); ult=t or ult
        d={k:q for k,q in x.items() if pr.get(k)!=q and k[0]!='_'}
        if l!=luce: d['luce']=l; luce=l
        if d: print(f"quadro {n} tempo {t if t is not None else '('+str(ult)+')'}:",' '.join(f'{k}={q:g}' for k,q in d.items()))
        pr.update(x)
