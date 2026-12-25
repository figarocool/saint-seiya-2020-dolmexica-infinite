# fascia.py uscita.png x y largo alto  filmatoA quadroA filmatoB quadroB  passo... : la stessa fascia di schermo dei due filmati (A sopra, B sotto) a tanti quadri dal colpo
import sys,os
from PIL import Image,ImageDraw
from importlib.machinery import SourceFileLoader as S
L=S('arb',os.path.dirname(os.path.abspath(__file__))+'/../leggi-arbitro.py').load_module()
u=sys.argv[1]; x,y,w,h=map(int,sys.argv[2:6]); C=[(sys.argv[6],int(sys.argv[7])),(sys.argv[8],int(sys.argv[9]))]; P=[int(p) for p in sys.argv[10:]]
F=Image.new('RGB',(2*w+50,(h+3)*len(P))); D=ImageDraw.Draw(F)
for c,(f,z) in enumerate(C):
    for n,q in enumerate(L.quadri(f)):
        if n-z in P: k=P.index(n-z); F.paste(Image.fromarray(q[y:y+h,x:x+w].copy()),(40+c*(w+5),k*(h+3))); D.text((2,k*(h+3)+2),str(n-z))
        if n-z>max(P): break
F.save(u)
