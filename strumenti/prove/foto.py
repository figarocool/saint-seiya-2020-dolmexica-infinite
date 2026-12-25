# foto.py primo passo [larghezza colonne] : montaggio dei fotogrammi in dd
from PIL import Image
import glob,sys
a,p=int(sys.argv[1]),int(sys.argv[2])
f=sorted(glob.glob('/dev/shm/cdz-prove/dd/a*.png'))
o=Image.new('RGB',(1920,1080))
for k in range(36):
    i=min(len(f)-1,a+k*p); o.paste(Image.open(f[i]).resize((320,180)),(k%6*320,k//6*180))
o.save('/dev/shm/cdz-prove/d.png')
