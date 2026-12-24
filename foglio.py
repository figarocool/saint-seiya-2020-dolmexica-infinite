# Unisce le foto esistenti di una cartella in un foglio: foglio.py uscita.png colonne foto...
import sys,os
from PIL import Image,ImageDraw
f=[p for p in sys.argv[3:] if os.path.exists(p)]; n=int(sys.argv[2]); w=1900//n; h=w*9//16
F=Image.new('RGB',(w*n,h*((len(f)+n-1)//n or 1)),(90,0,0))
for i,p in enumerate(f):
    m=Image.open(p).convert('RGB').resize((w,h)); ImageDraw.Draw(m).text((4,4),os.path.basename(p)[:-4],fill=(255,255,0),stroke_width=2,stroke_fill=(0,0,0)); F.paste(m,(i%n*w,i//n*h))
F.save(sys.argv[1]); print(len(f),'foto')
