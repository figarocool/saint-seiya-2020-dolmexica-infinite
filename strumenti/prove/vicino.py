# vicino.py ID... : per ogni fotogramma dell'originale (10 al secondo) il piu' simile dei nostri entro 1 secondo dal corrispondente.
# Non si lascia ingannare dagli sfondi che lampeggiano, come invece cfr.py. Stampa media, e i tratti di almeno mezzo secondo oltre 20.
import sys; a=sys.argv[:]; sys.argv=['x','niente','000']
src=open('/tmp/claude-1000/s/084981175825/scratchpad/cfr.py').read().split("if sys.argv[1]=='punti'")[0]; exec(src)
for i in a[1:]:
    try:
        o=leggi(D+i[:3]+'-o.mp4',48,27,10); n=leggi(D+i+'-n.mp4',48,27,10); o=coda(o[inizio(o):]); n=coda(n[inizio(n):])
        C,p=allinea(o,n); v=[]; j=0
        for k in range(len(o)):
            j=p.get(k,j); v.append(C[k,max(0,j-10):j+11].min())
        v=np.array(v); tr=[]; s=None
        for k,x in enumerate(list(v>20)+[False]):
            if x and s is None: s=k
            if not x and s is not None:
                if k-s>=5: tr.append(f'{s/10:.0f}-{k/10:.0f}s({v[s:k].mean():.0f})')
                s=None
        print(i,'vicino %.1f'%v.mean(),' '.join(tr[:9]),flush=True)
    except Exception as e: print(i,'ERRORE',e,flush=True)
