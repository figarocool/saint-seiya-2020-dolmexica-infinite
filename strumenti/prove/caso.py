# caso.py id... : quanto differiscono due partite del MUGEN vero (o,p) e quanto la nostra (n) da ciascuna. Se o-p e' alto come o-n, la differenza e' il caso
import sys; ID=sys.argv[1:]; sys.argv=['x','punti']
exec(open('/tmp/claude-1000/s/084981175825/scratchpad/cfr.py').read())
for i in ID:
    v={}
    for s in 'opn':
        a=leggi(D+f'{i}-{s}.mp4',48,27,4); v[s]=coda(a[inizio(a):])
    def d(x,y):
        C,p=allinea(v[x],v[y]); return round(float(np.mean([C[a,b] for a,b in p.items()])),1)
    print(i,'originale-originale',d('o','p'),'| nostro-originale',d('o','n'),d('p','n'),flush=True)
