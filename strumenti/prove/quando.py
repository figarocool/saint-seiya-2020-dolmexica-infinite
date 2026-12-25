# quando.py filmato uscita.png tempo... : i quadri del filmato di una sonda ai tempi di gioco chiesti, affiancati (3 per riga)
import sys,os
import numpy as np
from PIL import Image
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/../leggi-arbitro.py').load_module()
voluti=[int(x) for x in sys.argv[3:]]; presi={}
for a in L.quadri(sys.argv[1]):
    v=L.valori(a)
    if v and v['tempo'] in voluti: presi.setdefault(v['tempo'],a.copy())
    if len(presi)==len(voluti): break
F=Image.new('RGB',(3*640,(len(voluti)+2)//3*360))
for k,t in enumerate(voluti):
    if t in presi: F.paste(Image.fromarray(presi[t]).resize((640,360)),(k%3*640,k//3*360))
F.save(sys.argv[2]); print(sorted(presi))
