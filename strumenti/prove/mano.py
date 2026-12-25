# mano.py colonna modo seme : copione con scelta dal menu e poi tasti a raffica come una persona
import random,sys
c,modo,q=int(sys.argv[1]),sys.argv[2],int(sys.argv[3]); r=random.Random(q*100+c); o=[]
if modo=='vs': o.append((200,'giu',4))
o.append((230,'a',4)); t=330
for i in range(c): o.append((t,'destra',4)); t+=14
for k in range(6): o.append((t+20+k*50,'a',4))
t+=420
while t<3400:
    d=r.choice(['destra','sinistra']); m=r.randrange(5)
    if m==0: s=[('giu',8),(d,8)]
    elif m==1: s=[(d,6),('giu',8),(d,6)]
    elif m==2: s=[('giu',6),(d,6),('giu',6),(d,6)]
    elif m==3: s=[('su',5)]
    else: s=[(d,25)]
    for n,l in s: o.append((t,n,l+3)); t+=l-1
    for b in r.sample(['a','b','x','y','l','r'],r.choice([1,1,2])): o.append((t,b,4))
    if r.random()<.02: o.append((t+8,'start',4)); o.append((t+30,'start',4))
    t+=r.randrange(8,30)
for x in sorted(o): print(*x)
for f in (900,2000,3300): print(f,'foto',f'{sys.argv[4]}-{f}.ppm')
print(3402,'fine')
