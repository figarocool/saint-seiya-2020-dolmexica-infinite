import sys
v=[tuple(map(float,l.split())) for l in open(sys.argv[1]) if len(l.split())==2]
for n,a,b in (('caricamento+intro',0,900),('lotta',900,len(v))):
    w=v[a:b]; i=sorted(x[1] for x in w); l=sorted(x[0] for x in w); t=sum(i)
    print(sys.argv[1],n,'fps %.1f'%(1000*len(w)/t),'intervallo medio %.2f'%(t/len(w)),'fotogrammi oltre 20ms',sum(x>20 for x in i),'oltre 33',sum(x>33 for x in i),'lavoro medio %.1f 99%% %.1f max %.1f'%(sum(l)/len(l),l[int(len(l)*.99)],l[-1]))
print(' lavori lenti in lotta (fotogramma, ms):',[(k,round(x[0])) for k,x in enumerate(v) if k>900 and x[0]>14][:30])
