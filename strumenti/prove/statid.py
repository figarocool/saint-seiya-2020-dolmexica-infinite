# statid.py ID uscita [da] [ogni] : dal filmato di debug (mossed.sh, 60 al secondo) il contatore dei fotogrammi e lo stato di P2, un ritaglio ogni tanti fotogrammi
import sys,subprocess,numpy as np
from PIL import Image
i,u=sys.argv[1:3]; da=int(sys.argv[3]) if len(sys.argv)>3 else 0; ogni=int(sys.argv[4]) if len(sys.argv)>4 else 6
b=subprocess.run(['ffmpeg','-v','error','-i',f'/dev/shm/cdz-prove/mossf/{i}-d.mp4','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
a=np.frombuffer(b,np.uint8).reshape(-1,540,960,3); sel=list(range(da,len(a),ogni))[:180]
W=Image.new('RGB',(6*320,(len(sel)+5)//6*46))
for j,k in enumerate(sel):
    x,y=j%6*320,j//6*46
    for q,(r0,r1,lim) in enumerate(((494,504,200),(516,526,225))):
        m=((a[k][r0:r1,5:100].astype(int).min(axis=2)>lim)*255).astype(np.uint8); W.paste(Image.fromarray(m).resize((310,20),1),(x,y+22*q))
W.save(u)
