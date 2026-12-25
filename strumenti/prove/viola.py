import sys;from PIL import Image;import numpy as np
for k in sys.argv[1:]:
    for f in ['o.png','n/n.ppm']:
        a=np.array(Image.open(f'/dev/shm/cdz-prove/{k}/'+f).convert('RGB')).astype(int); m=(a[:,:,0]>200)&(a[:,:,1]<60)&(a[:,:,2]>200); x=np.where(m.any(0))[0]; print(k,f[0],int(m.sum()),(int(x.min())//3,int(x.max())//3) if len(x) else '')
