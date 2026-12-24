# crea-immagini-vita.py : disegna icona e sfondi del pacchetto Vita (disegni originali, nessuna immagine del gioco)
import os,math,random
from PIL import Image,ImageDraw,ImageFont,ImageFilter
D=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F=D+'/vita/dati/font/riserva.ttf'; random.seed(7)
def cielo(w,h):
    s=2; W,H=w*s,h*s; im=Image.new('RGB',(W,H)); p=im.load()
    for y in range(H):
        for x in range(0,W):
            k=y/H; p[x,y]=(int(10+45*k),int(12+18*k),int(48+70*k))
    d=ImageDraw.Draw(im)
    for _ in range(w*h//500):
        x,y=random.randrange(W),random.randrange(H); r=random.choice((1,1,1,2)); c=random.randrange(130,255); d.ellipse((x-r,y-r,x+r,y+r),fill=(c,c,255))
    # costellazione di Pegaso, a grandi linee: quadrato, collo e zampe
    st=[(.50,.30),(.70,.26),(.74,.52),(.53,.56),(.38,.62),(.26,.54),(.16,.60),(.42,.20),(.30,.14),(.36,.36),(.22,.32)]
    q=min(W,H); ox,oy=(W-q)/2,(H-q)/2-q*.06; P=[(ox+a*q,oy+b*q) for a,b in st]
    luce=Image.new('RGB',(W,H)); l=ImageDraw.Draw(luce)
    for a,b in [(0,1),(1,2),(2,3),(3,0),(3,4),(4,5),(5,6),(0,7),(7,8),(0,9),(9,10)]: l.line((*P[a],*P[b]),fill=(90,150,255),width=max(2,q//110))
    for x,y in P: r=q//45; l.ellipse((x-r,y-r,x+r,y+r),fill=(255,240,190))
    from PIL import ImageChops
    im=ImageChops.add(im,luce.filter(ImageFilter.GaussianBlur(q//40))); im=ImageChops.lighter(im,luce)
    return im.resize((w,h),Image.LANCZOS)
def testo(im,righe,y,misura,colore=(255,215,90)):
    d=ImageDraw.Draw(im)
    for r in righe:
        f=ImageFont.truetype(F,misura); b=d.textbbox((0,0),r,font=f); d.text(((im.width-b[2])/2,y),r,font=f,fill=colore,stroke_width=max(1,misura//12),stroke_fill=(40,10,10)); y+=int(misura*1.15)
def salva(im,nome): im.quantize(128,dither=Image.Dither.FLOYDSTEINBERG).save(D+'/vita/sce_sys/'+nome,optimize=True)
i=cielo(128,128); testo(i,['MUGEN'],98,22); salva(i,'icon0.png')
i=cielo(960,544); testo(i,['Saint Seiya Mugen'],430,60); salva(i,'pic0.png')
i=cielo(840,500); testo(i,['Saint Seiya Mugen'],400,48); salva(i,'livearea/contents/bg.png')
i=cielo(280,158); testo(i,['Gioca'],110,32); salva(i,'livearea/contents/startup.png')
