# massa.py personaggio(0-206) seme : dal menu va sulla casella giusta, poi arcade con tasti a raffica
import random,sys
n,q,pre=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]; r=random.Random(q*1000+n); o=[]
o.append((230,'a',4)); t=330
print
for x in range(n//21): o.append((t,'giu',4)); t+=10
for x in range(n%21): o.append((t,'destra',4)); t+=10
r.random(); b=r.choice(['a','start'])
for k in range(5): o.append((t+20+k*60,b,4))
foto=t+15; t+=420; fine=t+3600
while t<fine:
    d=r.choice(['destra','sinistra']); s=r.choice([[('giu',8),(d,8)],[(d,6),('giu',8),(d,6)],[('giu',6),(d,6),('giu',6),(d,6)],[('su',5)],[(d,25)],[('giu',20)]])
    for k,l in s: o.append((t,k,l+3)); t+=l-1
    for k in r.sample(['a','b','x','y','l','r'],r.choice([1,1,2,3])): o.append((t,k,4))
    t+=r.randrange(6,24)
for x in sorted(o): print(*x)
print(foto,'foto',pre+'.ppm'); print(fine,'fine')
