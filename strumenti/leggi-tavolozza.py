# leggi-tavolozza.py foto... : colore di ogni trasparenza (sorgente 200,100,50 su 60,90,120)
import sys
from PIL import Image
TR=['','A','A1','A2','A3','A5','A9','S','S1','S2','AS128D128','AS256D128','AS128D256','AS64D200','AS0D256','ADD','ADD1','SUB']
F=[Image.open(f).convert('RGB') for f in sys.argv[1:]]
for n,t in enumerate(TR):
    x,y=20+30*(n%9),60+40*(n//9)
    print(f'{t or "-":10}',*[f.getpixel(((x+7)*3,(y+7)*3)) for f in F],' fondo',*[f.getpixel(((x-2)*3,(y-2)*3)) for f in F])
