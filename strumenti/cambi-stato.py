# cambi-stato.py filmato [da a] : solo i cambi di stato di P2 (statoN), vita e roundstate letti dalle sonde "arbitro" e "morteX"
import sys,subprocess,re,os,ast
d=os.path.dirname(os.path.abspath(__file__)); u=None
for r in subprocess.run([sys.executable,d+'/leggi-arbitro.py']+sys.argv[1:],capture_output=True,text=True).stdout.splitlines():
    m=re.search(r'\{.*\}',r)
    if not m or "'statoN'" not in r or "'vitaN'" not in r: continue
    v=ast.literal_eval(m.group()); k=(v['statoN'],v['vitaN'],v.get('round'))
    if k!=u: print('  tempo',v.get('tempo'),'statoP2',k[0],'vita',k[1],'round',k[2],'statoP1',v.get('stato')); u=k
