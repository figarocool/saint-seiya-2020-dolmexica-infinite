# sff1.py file gruppo [cartella] : elenca (ed estrae) le immagini di un gruppo da un file SFF versione 1
import struct,io,sys
from PIL import Image
d=open(sys.argv[1],'rb').read(); g0=int(sys.argv[2]); n,o=struct.unpack('<II',d[20:28]); i=0
while o and o<len(d) and i<n:
    nx,ln,ax,ay,g,k,l,sh=struct.unpack('<IIhhHHHB',d[o:o+19])
    if g==g0 or g0<0:
        t='collegata a %d'%l
        if ln:
            im=Image.open(io.BytesIO(d[o+32:o+32+ln])); t=f'{im.size} {im.mode}'
            pal=d[o+32+ln-768:o+32+ln] if not sh else None
            c=sorted(im.getcolors(256),reverse=True)[:5] if im.mode=='P' else ''
            t+=' '+str([(a,b,tuple(pal[3*b:3*b+3]) if pal else 'pal. precedente') for a,b in c])
            if len(sys.argv)>3: im.save(f'{sys.argv[3]}/{g}-{k}.png')
        print(i,(g,k),'asse',ax,ay,t)
    o=nx; i+=1
