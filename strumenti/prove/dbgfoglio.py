# dbgfoglio.py id lettera da passo uscita.png [n] : quadri interi (480x270) del filmato di debug, 4 per riga
import sys,subprocess,numpy as np
from PIL import Image,ImageDraw
i,l,da,passo,u=sys.argv[1:6]; n=int(sys.argv[6]) if len(sys.argv)>6 else 16; da,passo=int(da),int(passo)
b=subprocess.run(['ffmpeg','-loglevel','error','-i',f'/dev/shm/cdz-prove/mossf/{i}-{l}.mp4','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
a=np.frombuffer(b,np.uint8).reshape(-1,540,960,3); print('quadri',len(a))
F=Image.new('RGB',(4*480,(n+3)//4*270)); D=ImageDraw.Draw(F)
for k in range(n):
    q=min(len(a)-1,da+k*passo); F.paste(Image.fromarray(a[q]).resize((480,270)),(k%4*480,k//4*270)); D.text((k%4*480+230,k//4*270+2),str(q),fill=(255,0,0))
F.save(u)
