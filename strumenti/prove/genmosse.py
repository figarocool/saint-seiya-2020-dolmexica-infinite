# genmosse.py : copie di prova dei personaggi con le mosse speciali che partono da sole
import os,re,sys,subprocess,random,json
C='/home/stefano/Scrivania/Saint-Seiya-Mugen/assets/chars'; M='/dev/shm/cdz-prove/mosse'
P=M+'/Prova'; subprocess.run(['rm','-rf',M]); os.makedirs(P)
for d in os.listdir(C): os.symlink(C+'/'+d,M+'/'+d)
righe=sorted(open('/dev/shm/cavalieri-orig/personaggi-esito.txt').read().splitlines()); out={}
for r in righe:
    if r.count('|')<3: continue
    n,_,_,p=r.split('|')[:4]; src=os.path.dirname(C+'/'+p); de=C+'/'+p
    t=open(de,'rb').read().decode('latin1'); m=re.search(r'(?im)^\s*cmd\s*=\s*([^;\r\n]+)',t)
    if not m: print(n,'senza cmd'); continue
    nome=m[1].strip().replace('\\','/'); q=[x for x in os.listdir(src) if x.lower()==nome.lower()]
    if not q: print(n,'cmd non trovato',nome); continue
    c=open(src+'/'+q[0],'rb').read().decode('latin1'); i=re.search(r'(?im)^\s*\[\s*statedef\s+-1\s*\]',c)
    if not i: print(n,'senza -1'); continue
    j=re.compile(r'(?im)^\s*\[\s*state\s+-1').search(c,i.end())
    if not j: print(n,'senza state -1'); continue
    blocchi=re.split(r'(?im)^\s*\[\s*state(?:def)?\s+',c[j.start():]); v=[]
    for b in blocchi:
        if not re.search(r'(?im)^\s*type\s*=\s*changestate',b): continue
        a=re.search(r'(?im)^\s*value\s*=\s*(\d+)',b); w=re.search(r'(?im)^\s*trigger\w*\s*=\s*power\s*>=?\s*(\d+)',b)
        aria=re.search(r'(?im)^\s*trigger\w*\s*=\s*statetype\s*=\s*a\b',b)
        if a and w and not aria: v.append((int(w[1]),int(a[1])))
    u=[]
    for w,a in sorted(v,reverse=True):
        if a not in u: u.append(a)
    if len(u)<4:
        for b in blocchi:
            a=re.search(r'(?im)^\s*value\s*=\s*(\d{4})\b',b)
            if a and int(a[1]) not in u and int(a[1])<5000 and re.search(r'(?im)^\s*type\s*=\s*changestate',b) and not re.search(r'(?im)statetype\s*=\s*a\b',b): u.append(int(a[1]))
    u=u[:3]
    if not u: print(n,'nessuna mossa'); continue
    e=str(u[-1])
    for k in range(len(u)-2,-1,-1): e=f'ifelse(fvar(39)={k+1},{u[k]},{e})'
    trig=f'triggerall = teamside = 1 && roundstate = 2 && stateno = 0 && time % 50 = 45\r\ntrigger1 = fvar(39) < {len(u)}\r\n'
    ins='\r\n[State -1, prova]\r\ntype = PowerSet\r\nvalue = 3000\r\n'+trig+'\r\n[State -1, prova]\r\ntype = VarAdd\r\nfvar(39) = 1\r\n'+trig
    ins+='\r\n[State -1, prova]\r\ntype = ChangeState\r\nvalue = '+e+'\r\ntriggerall = teamside = 1 && roundstate = 2 && stateno = 0 && time % 50 = 45\r\ntrigger1 = fvar(39) > 0 && fvar(38) < fvar(39)\r\n'
    # fvar(38) ricorda le mosse gia' partite
    ins=ins.replace("\r\n[State -1, prova]\r\ntype = ChangeState","\r\n[State -1, prova]\r\ntype = VarAdd\r\nfvar(38) = 0\r\ntrigger1 = 0\r\n\r\n[State -1, prova]\r\ntype = ChangeState").replace('trigger1 = fvar(39) > 0 && fvar(38) < fvar(39)',f'trigger1 = fvar(39) > 0 && fvar(39) <= {len(u)}')
    ins=ins.replace('\r\nfvar(39) = 1\r\n'+trig,'\r\nfvar(39) = 1\r\n'+trig.replace(f'< {len(u)}',f'<= {len(u)}'))
    d=P+'/'+n; subprocess.run(['cp','-rs',src,d]); os.remove(d+'/'+q[0]); open(d+'/'+q[0],'wb').write((c[:j.start()]+ins+'\r\n'+c[j.start():]).encode('latin1'))
    out[n]=dict(defi=os.path.basename(p),mosse=u,nome=p)
json.dump(out,open(M+'/lista.json','w'),indent=0); print(len(out),'pronti')
