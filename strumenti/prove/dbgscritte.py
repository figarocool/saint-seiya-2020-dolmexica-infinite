# dbgscritte.py id lettera da passo uscita.png [n] : per ogni quadro la scritta di debug in basso (ingrandita) e la scena piccola accanto
import sys,subprocess,numpy as np
from PIL import Image
i,l,da,passo,u=sys.argv[1:6]; n=int(sys.argv[6]) if len(sys.argv)>6 else 24; da,passo=int(da),int(passo)
b=subprocess.run(['ffmpeg','-loglevel','error','-i',f'/dev/shm/cdz-prove/mossf/{i}-{l}.mp4','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
a=np.frombuffer(b,np.uint8).reshape(-1,540,960,3); r=(n+1)//2; F=Image.new('RGB',(1900,r*90))
for k in range(n):
    q=a[min(len(a)-1,da+k*passo)]; x,y=k%2*950,k//2*90
    F.paste(Image.fromarray(q[494:538,0:390].copy()).resize((780,88),0),(x,y)); F.paste(Image.fromarray(q).resize((156,88)),(x+785,y))
F.save(u)
