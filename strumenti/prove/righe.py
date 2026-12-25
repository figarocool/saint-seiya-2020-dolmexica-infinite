# righe.py ID lettera da n uscita : solo la riga dello stato di P2 (debug), un fotogramma per riga, 4 colonne, contrasto alto
import sys,subprocess,numpy as np
from PIL import Image,ImageDraw
i,l,da,n,u=sys.argv[1:6]; da,n=int(da),int(n)
b=subprocess.run(['ffmpeg','-loglevel','error','-i',f'/dev/shm/cdz-prove/mossf/{i}-{l}.mp4','-vf',f'select=between(n\\,{da}\\,{da+n-1})','-vsync','0','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
a=np.frombuffer(b,np.uint8).reshape(-1,540,960,3); r=(len(a)+3)//4; F=Image.new('RGB',(1800,r*26)); d=ImageDraw.Draw(F)
for k in range(len(a)):
    q=a[k][516:526,5:200].astype(int); m=(q.min(axis=2)>225)*255; x,y=k//r*450,k%r*26
    d.text((x,y+6),str(da+k),fill=(255,255,0)); F.paste(Image.fromarray(m.astype(np.uint8)).resize((400,22),1),(x+40,y))
F.save(u)
