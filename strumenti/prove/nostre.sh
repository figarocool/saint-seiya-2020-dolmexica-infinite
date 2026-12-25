#!/bin/bash
# nostre.sh sonda... : rigioca solo il nostro sulle sonde gia' registrate (o.png) e dice se coincidono (scarto <=1.1)
for n in "$@"; do cd /dev/shm/cdz-prove/$n/n 2>/dev/null || { echo "$n manca"; continue; }
q=$n; [ -f ../$n/$n-2.def ] && q=$n-2; rm -f n.ppm; CDZ_FERMI=1 CDZ_LOTTA="$n/$n.def|$n/$q.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 40 /tmp/claude-1000/s/084981175825/scratchpad/bin/finale8 > log.txt 2>&1; [ -f n.ppm ] || { echo "$n SENZAFOTO $(ls /dev/shm/cdz-prove/mosse/$n 2>/dev/null | wc -l) $(grep -a -i "assert\|error\|unable\|not found" log.txt | tail -1 | cut -c1-120)"; continue; }
python3 - $n <<'Q'
import sys;from PIL import Image;import numpy as np
R=[]
for f in ['../o.png','n.ppm']:
    a=np.array(Image.open(f).convert('RGB')).astype(int); v=[]
    for n in range(10):
        r=a[int(120+42*n)]; m=np.where((r[:,0]>200)&(r[:,1]<60)&(r[:,2]>200))[0]; v.append(float(round(m.mean()/3-160,1)) if len(m) else None)
    R.append(v)
ok=all((x is None)==(y is None) and (x is None or abs(x-y)<=1.1) for x,y in zip(*R)); print(sys.argv[1],'uguale' if ok else 'DIVERSA '+str(R))
Q
done
