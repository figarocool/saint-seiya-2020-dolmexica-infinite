# affianca-livelli.py uscita livello... : originale (dal filmato) e nostro, stessa tappa e stesso istante
import sys,os,subprocess
import numpy as np
from PIL import Image,ImageDraw
from concurrent.futures import ProcessPoolExecutor as P
from importlib.machinery import SourceFileLoader as S
R='/dev/shm/cavalieri-orig/sonda/'
L=S('leggi',os.path.dirname(os.path.abspath(__file__))+'/leggi-sonda.py').load_module()
def coppie(n):
    d=R+'p-'+n+'/'; nostre={}
    for f in sorted(os.listdir(d)):
        if f.endswith('.png'):
            a=np.array(Image.open(d+f).convert('RGB').resize((960,544)))[2:542]
            v=L.valori(a) or L.valori(np.array(Image.open(d+f).convert('RGB'))[:540])
            if v: nostre[(v['k'],v['t'])]=a
            else: print(n,f,'marcatori non letti')
    tro={}
    p=subprocess.Popen(['ffmpeg','-loglevel','error','-i',R+n+'.mkv','-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
    while True:
        b=p.stdout.read(960*540*3)
        if len(b)<960*540*3: break
        a=np.frombuffer(b,np.uint8).reshape(540,960,3); v=L.valori(a)
        if not v: continue
        for q in nostre:
            if v['k']==q[0] and abs(v['t']-q[1])<=1 and q not in tro: tro[q]=a
    return n,[(q,tro.get(q),nostre[q]) for q in sorted(nostre)]
if __name__=='__main__':
    with P(8) as e: C=list(e.map(coppie,sys.argv[2:]))
    C=[(n,c) for n,l in C for c in l]; w,h=480,270; col=2
    o=Image.new('RGB',(w*2*col,h*((len(C)+col-1)//col)))
    for i,(n,(q,a,b)) in enumerate(C):
        x,y=i%col*w*2,i//col*h
        for j,m in enumerate((a,b)):
            if m is not None: o.paste(Image.fromarray(m).resize((w,h)),(x+j*w,y))
        ImageDraw.Draw(o).text((x+4,y+2),f'{n} {q}',fill=(255,255,0))
    o.save(sys.argv[1]); print(len(C))
