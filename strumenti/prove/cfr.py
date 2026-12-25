# cfr.py punti ID...  -> somiglianza (allineamento nel tempo);  cfr.py foglio ID -> foglio affiancato in /dev/shm/cdz-prove/d.png
import sys,subprocess,numpy as np,os
from PIL import Image
D='/dev/shm/cdz-prove/mossf/'
def leggi(f,w,h,fps):
    b=subprocess.run(['ffmpeg','-loglevel','error','-i',f,'-vf',f'fps={fps},scale={w}:{h}','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
    return np.frombuffer(b,np.uint8).reshape(-1,h,w,3)
def allinea(a,b):
    A=a.reshape(len(a),-1).astype(np.float32); B=b.reshape(len(b),-1).astype(np.float32)
    C=np.stack([np.abs(B-x).mean(1) for x in A]); n,m=C.shape
    T=np.full((n+1,m+1),1e9); T[0,:]=0
    for i in range(1,n+1):
        for j in range(1,m+1): T[i,j]=C[i-1,j-1]+min(T[i-1,j-1],T[i-1,j]+2,T[i,j-1]+2)
    j=int(T[n,1:].argmin())+1; i=n; p={}
    while i>0 and j>0:
        p.setdefault(i-1,j-1); k=min((T[i-1,j-1],0),(T[i-1,j]+2,1),(T[i,j-1]+2,2))[1]
        if k==0:i-=1;j-=1
        elif k==1:i-=1
        else:j-=1
    return C,p
def coda(a):
    s=a.reshape(len(a),-1).mean(1); n=len(a)
    while n>8 and s[n-1]<12: n-=1
    return a[:n]
def inizio(a):  # salta caricamento nero
    s=a.reshape(len(a),-1).mean(1); k=np.where(s>25)[0]; return int(k[0]) if len(k) else 0
if sys.argv[1]=='punti':
    for i in sys.argv[2:]:
        try:
            a=leggi(D+i+'-o.mp4',48,27,4); b=leggi(D+i+'-n.mp4',48,27,4); a=coda(a[inizio(a):]); b=coda(b[inizio(b):])
            C,p=allinea(a,b); v=np.array([C[x,y] for x,y in sorted(p.items())]); r=np.convolve(v,np.ones(8)/8,'valid')
            print(i,'media %.1f'%v.mean(),'peggior tratto %.1f a %.1fs'%(r.max(),r.argmax()/4),'lung %d/%d'%(len(a)//4,len(b)//4),flush=True)
        except Exception as e: print(i,'ERRORE',e,flush=True)
else:
    i=sys.argv[2]; a=leggi(D+i+'-o.mp4',48,27,4); b=leggi(D+i+'-n.mp4',48,27,4); a=coda(a); b=coda(b); ia,ib=inizio(a),inizio(b)
    C,p=allinea(a[ia:],b[ib:]); G=leggi(D+i+'-o.mp4',192,108,4); H=leggi(D+i+'-n.mp4',192,108,4)
    passo=float(sys.argv[3]) if len(sys.argv)>3 else 1; da=float(sys.argv[4]) if len(sys.argv)>4 else 0
    ks=[k for k in range(int(da*4),len(a)-ia,int(passo*4)) if k in p][:50]
    F=Image.new('RGB',(1920,5*220))
    for n,k in enumerate(ks):
        x,y=n%10*192,n//10*220; F.paste(Image.fromarray(G[min(k+ia,len(G)-1)]),(x,y)); F.paste(Image.fromarray(H[min(p[k]+ib,len(H)-1)]),(x,y+108))
    F.save('/dev/shm/cdz-prove/d.png')
