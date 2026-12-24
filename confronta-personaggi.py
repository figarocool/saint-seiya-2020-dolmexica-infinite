# Fogli a coppie originale/nostro per ogni personaggio: confronta-personaggi.py primo ultimo uscita.png
import sys,os
from PIL import Image,ImageDraw
R='/dev/shm/cavalieri-orig/'; a,b=int(sys.argv[1]),int(sys.argv[2]); L=[]
for i in range(a,b+1):
    o=f'{R}pers-orig/{i:03d}/orig_10.png'; n=f'{R}pers/{i:03d}/150.png'
    c=Image.new('RGB',(632,178),(90,0,0))
    if os.path.exists(o): c.paste(Image.open(o).convert('RGB').crop((32,127,992,667)).resize((316,178)),(0,0))
    if os.path.exists(n): c.paste(Image.open(n).convert('RGB').resize((316,178)),(316,0))
    ImageDraw.Draw(c).text((3,3),str(i),fill=(255,255,0),stroke_width=2,stroke_fill=(0,0,0)); L.append(c)
F=Image.new('RGB',(632*3,178*((len(L)+2)//3)))
for k,c in enumerate(L): F.paste(c,(k%3*632,k//3*178))
F.save(sys.argv[3])
