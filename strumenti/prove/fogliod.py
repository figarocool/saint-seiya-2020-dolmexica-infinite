# fogliod.py video.mp4 : legge le scritte di debug fotogramma per fotogramma e le mette su un foglio, solo quando cambiano
import subprocess,sys,numpy as np
from PIL import Image,ImageDraw
v,salto=sys.argv[1],int(sys.argv[2]) if len(sys.argv)>2 else 0; passo=int(sys.argv[3]) if len(sys.argv)>3 else 1
w,h=345,27
d=subprocess.run(['ffmpeg','-loglevel','error','-i',v,'-vf',f'crop={w}:{h}:0:508','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
f=np.frombuffer(d,np.uint8).reshape(-1,h,w,3); out=[];pr=None
for i,a in enumerate(f):
    b=(a.min(2)>235)[13:,:]
    if pr is not None and (b!=pr).sum()<4: continue
    pr=b; out.append((i,a))
out=out[salto::passo]; print(len(f),len(out))
o=Image.new('RGB',(1920,1075))
for k,(i,a) in enumerate(out[:100]):
    im=Image.fromarray(a).resize((480,42)); ImageDraw.Draw(im).text((440,2),str(i),(255,0,0)); o.paste(im,(k//25*480,k%25*43))
o.save('/dev/shm/cdz-prove/d.png')
