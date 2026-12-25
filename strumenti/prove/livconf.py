import glob,os,sys
import numpy as np
from PIL import Image,ImageDraw
A='/dev/shm/cavalieri-orig/livfermi/'; B='/dev/shm/cdz-prove/liv/'
n=sorted({os.path.basename(p)[:-6] for p in glob.glob(A+'*-3.png')}); a,b=int(sys.argv[1]),int(sys.argv[2]); n=n[a:b]
o=Image.new('RGB',(1920,290*((len(n)+1)//2)))
for i,s in enumerate(n):
    if not os.path.exists(B+s+'/c.ppm'): print('manca',s); continue
    m=(1e9,)
    for k in '123':
        x=Image.open(f'{A}{s}-{k}.png').convert('RGB').resize((480,270),1)
        for j in 'abc':
            y=Image.open(f'{B}{s}/{j}.ppm').convert('RGB').resize((480,270),1)
            d=np.abs(np.asarray(x).astype(int)-np.asarray(y)).mean()
            if d<m[0]: m=(d,x,y)
    X,Y=i%2*960,i//2*290; o.paste(m[1],(X,Y+20)); o.paste(m[2],(X+480,Y+20)); ImageDraw.Draw(o).text((X+5,Y+4),f'{s}  diff {m[0]:.1f}',fill='white'); print(s,round(m[0],1))
o.save('/dev/shm/cdz-prove/lc.png')
