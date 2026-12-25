# mosse.py testo : giu e destra per arrivare al personaggio (stesse mosse nell'originale e nel nostro)
import re,sys
t=open('/dev/shm/cavalieri-orig/gioco/data/select.def',encoding='latin1').read().replace('\r','')
righe=[];dentro=False
for l in t.split('\n'):
    l=l.split(';')[0].strip()
    if l.startswith('['): dentro=l.lower()=='[characters]'; continue
    if dentro and l: righe.append(l.split(',')[0].strip())
def pieno(i): return i<len(righe) and righe[i] not in('empty','')
def mosse(testo):
    i=next(k for k,x in enumerate(righe) if testo.lower() in x.replace('\\','/').lower())
    r,c=divmod(i,21); col=5; d=0
    while col!=c:
        col=(col+1)%21
        if pieno(r*21+col) : d+=1
    return r,d
if __name__=='__main__':
    print(*mosse(sys.argv[1]))
