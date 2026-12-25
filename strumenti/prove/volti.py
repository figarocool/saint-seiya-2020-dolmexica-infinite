# volti.py : confronta il volto di P1 (e P2) nella barra, originale e nostro, per tutti i personaggi
import sys; sys.argv=['x','punti']
exec(open('cfr.py').read())
from concurrent.futures import ThreadPoolExecutor
ids=[r.split('\t')[0] for r in open('/dev/shm/cdz-prove/elenco.tsv')]
def f(i):
    o=[]
    for s in 'on':
        G=leggi(D+f'{i}-{s}.mp4',320,180,5)[:75]; ia=inizio(G); g=G[ia+4:ia+30]
        o.append(np.median(g[:,8:32,14:46],axis=0) if len(g) else np.zeros((24,32,3)))
    return i,o
R=list(ThreadPoolExecutor(6).map(f,ids))
d=sorted(((float(np.abs(o[0]-o[1]).mean()),i) for i,o in R),reverse=True); print([(i,round(v,1)) for v,i in d if v>8]); print(len(d),'mediana',round(d[len(d)//2][0],1))
M=dict(R); F=Image.new('RGB',(1920,900))
for q,(v,i) in enumerate(d[:45]):
    for r in (0,1): F.paste(Image.fromarray(M[i][r].astype(np.uint8)).resize((128,90),0),((q%15)*128,(q//15)*300+r*95))
F.save('/dev/shm/cdz-prove/d.png')
