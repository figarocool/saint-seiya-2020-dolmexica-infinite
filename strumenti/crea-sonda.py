# Crea il personaggio "sonda": va in posizioni note e disegna in magenta telecamera e zoom, per misurare l'originale.
import struct,os,sys
D=sys.argv[1]+'/sonda'; os.makedirs(D,exist_ok=True)
def pcx(w,h,c):
    r=bytes([0xC0|1,c])*w
    if w%2: r+=bytes([0xC1,0])
    bpl=w+(w%2)
    t=struct.pack('<BBBBHHHHHH',10,5,1,8,0,0,w-1,h-1,w,h)+bytes(48)+struct.pack('<BBHH',0,1,bpl,1)+bytes(58)
    pal=bytearray(768); pal[3:6]=bytes([255,0,255]); pal[6:9]=bytes([0,255,0]); pal[9:12]=bytes([200,100,50]); pal[12:15]=bytes([60,90,120]); pal[15:18]=bytes([255,0,0])
    return t+r*h+b'\x0c'+bytes(pal)
S=[(0,0,20,60,2,10,60),(1,0,4,4,1,2,2),(2,0,14,14,3,0,0),(2,1,22,22,4,4,4),(2,2,4,4,5,1,2),(9000,0,25,25,2,0,0),(9000,1,120,140,2,0,0)]
b=bytearray(b'ElecbyteSpr\0'+bytes([0,1,0,1])+struct.pack('<III',4,len(S),512)+struct.pack('<IB',32,0)); b+=bytes(512-len(b))
for g,i,w,h,c,x,y in S:
    p=pcx(w,h,c); b+=struct.pack('<IIhhHHHB',len(b)+32+len(p),len(p),x,y,g,i,0,0)+bytes(13)+p
open(D+'/sonda.sff','wb').write(b)
open(D+'/sonda.snd','wb').write(b'ElecbyteSnd\0'+bytes([0,1,0,1])+struct.pack('<II',0,24)+bytes(500))
az=''.join(f'[Begin Action {a}]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,-1\n\n' for a in [0,5,10,11,12,20,21,40,41,42,43,44,45,46,47,50,51,120,121,122,130,131,132,140,141,142,150,151,152,5000,5001,5002,5010,5011,5012,5020,5021,5022,5030,5035,5040,5050,5070,5080,5090,5100,5101,5110,5120,5150,5160,5170,5200,5210,5300])
open(D+'/sonda.air','w').write(az+'[Begin Action 7001]\n1,0,0,0,-1\n')
# common1.cns pretende questi comandi
C=''.join(f'[Command]\nname="{n}"\ncommand={k}\ntime=1\n\n' for n,k in [('a','a'),('recovery','x+y'),('holdfwd','/$F'),('holdback','/$B'),('holdup','/$U'),('holddown','/$D'),('down_a','/$D,a'),('down_b','/$D,b'),('FF','F,F'),('BB','B,B')])
open(D+'/sonda.cmd','w').write(C+'[Statedef -1]\n[State -1, niente]\ntype=Null\ntrigger1=0\n')
open(D+'/sonda.def','w').write('''[Info]
name="sonda"
displayname="sonda"
versiondate=01,01,2026
mugenversion=1.1
author="prova"
pal.defaults=1
localcoord=320,240
[Files]
cmd=sonda.cmd
cns=sonda.cns
st=sonda.cns
stcommon=common1.cns
sprite=sonda.sff
anim=sonda.air
sound=sonda.snd
''')
# tappe: x1,y1,x2,y2 ; 80 fotogrammi l'una
T=[(-70,0,70,0),(-100,0,100,0),(-130,0,130,0),(-160,0,160,0),(-200,0,200,0),(-240,0,240,0),(-70,0,70,0),
(-70,-40,70,0),(-70,-80,70,0),(-70,-120,70,0),(-70,-160,70,0),(-70,-240,70,0),(-70,-160,70,-160),(-200,-160,200,0),(-70,0,70,0),(100,0,240,0),(-240,0,-100,0),
# in movimento: corsa insieme, salto, allontanamento
('-220+2*var(2)',0,'220-2*var(2)',0),
('-200+5*var(2)',0,'-60+5*var(2)',0),(-70,'ifelse(var(2)<=38,0-(8.4*var(2)-0.22*var(2)*var(2)),0)',70,0),('-40-3*var(2)',0,'40+3*var(2)',0)]
def punto(n,riga,val): return f'''
[State 7000, punto{n}]
type=Explod
trigger1=teamside=1
anim=7001
id={7100+n}
space=screen
postype=left
pos=floor({val}),{riga}
bindtime=1
removetime=1
sprpriority=5
ontop=1
ownpal=1
pausemovetime=-1
'''
c='''[Data]
life=1000
attack=100
defence=100
fall.defence_up=50
liedown.time=60
airjuggle=15
sparkno=2
guard.sparkno=40
KO.echo=0
volume=0
IntPersistIndex=60
FloatPersistIndex=40
[Size]
xscale=1
yscale=1
ground.back=15
ground.front=16
air.back=12
air.front=12
height=60
attack.dist=160
proj.attack.dist=90
proj.doscale=0
head.pos=-5,-90
mid.pos=-5,-60
shadowoffset=0
draw.offset=0,0
[Velocity]
walk.fwd=2.4
walk.back=-2.2
run.fwd=4.6,0
run.back=-4.5,-3.8
jump.neu=0,-8.4
jump.back=-2.55
jump.fwd=2.5
[Movement]
airjump.num=0
airjump.height=35
yaccel=.44
stand.friction=.85
crouch.friction=.82
[Quotes]
victory1="."
[Statedef 0]
type=S
physics=N
anim=0
velset=0,0
ctrl=0
[State 0, via]
type=ChangeState
trigger1=1
value=7000
[Statedef 7000]
type=A
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, tappa]
type=VarSet
trigger1=1
v=1
value=time/80
[State 7000, dentro]
type=VarSet
trigger1=1
v=2
value=time%80
[State 7000, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=1,1
[State 7000, spinta]
type=PlayerPush
trigger1=1
value=0
'''+''.join(f'[State 7000, vai{n}]\ntype=PosSet\ntrigger1=teamside=1 && '+q+f'\nx={t[0]}-camerapos x\ny={t[1]}\n[State 7000, vaib{n}]\ntype=PosSet\ntrigger1=teamside=2 && '+q+f'\nx={t[2]}-camerapos x\ny={t[3]}\n' for n,t in enumerate(T) for q in [f'var(1)={n}' if n<len(T)-1 else f'var(1)>={n}'])+''.join(punto(n+1,40+8*n,v) for n,v in enumerate(['160+camerapos x/2','160+camerapos y/2','camerazoom*250','20+time%240','20+5*(time/80)',
 'gamewidth/4','160+leftedge/3','160+rightedge/3','screenpos x/2','100+screenpos y/2','frontedgedist/3','160+topedge/3','screenwidth/4','gameheight/4','backedgebodydist/3']))+punto(20,0,'0').replace('space=screen\npostype=left','postype=left').replace('pos=(0),0','pos=30,100').replace('ontop=1','ontop=1\nscale=2,2')+punto(21,0,'0').replace('space=screen\npostype=left','postype=front').replace('pos=(0),0','pos=-30,100').replace('ontop=1','ontop=1\nscale=2,2')
# posizioni al terzo di punto: il gioco disegna a 960
c=c.replace('floor(','(',c.count('floor(')-0) if False else c.replace('pos=floor(','pos=(')
open(D+'/sonda.cns','w').write(c)

# Seconda sonda, "tavolozza": ferma, mostra ogni trasparenza su un quadrato di colore noto
# (leggi con strumenti/leggi-tavolozza.py)
TR=['','A','A1','A2','A3','A5','A9','S','S1','S2','AS128D128','AS256D128','AS128D256','AS64D200','AS0D256','ADD','ADD1','SUB']
D2=sys.argv[1]+'/tavolozza'; os.makedirs(D2,exist_ok=True)
for f in ('sff','snd','cmd'): open(D2+'/tavolozza.'+f,'wb').write(open(D+'/sonda.'+f,'rb').read())
open(D2+'/tavolozza.def','w').write(open(D+'/sonda.def').read().replace('sonda','tavolozza'))
open(D2+'/tavolozza.air','w').write(az+'[Begin Action 7100]\n2,1,0,0,-1\n'+''.join(f'\n[Begin Action {7200+n}]\n2,0,0,0,-1,,{t}\n' for n,t in enumerate(TR)))
testa=open(D+'/sonda.cns').read(); testa=testa[:testa.index('[State 7000, tappa]')]
corpo=''
for n in range(len(TR)):
    x,y=20+30*(n%9),60+40*(n//9)
    for a,p in ((7100,3),(7200+n,5)):
        corpo+=f"""
[State 7000, t{n}]
type=Explod
trigger1=teamside=1 && time=0
anim={a}
id={a*100+n}
space=screen
postype=left
pos={x},{y}
bindtime=-1
removetime=-1
sprpriority={p}
ontop=1
ownpal=1
pausemovetime=-1
"""
open(D2+'/tavolozza.cns','w').write(testa+corpo)
# Terza sonda, "arbitro": combatte con gli stati normali, a un certo punto P1 abbatte P2 con un colpo solo.
# In ogni istante scrive tempo del gioco, roundstate, stato, animazione e vita (leggi con strumenti/leggi-arbitro.py)
D3=sys.argv[1]+'/arbitro'; os.makedirs(D3,exist_ok=True)
for f in ('sff','snd','cmd'): open(D3+'/arbitro.'+f,'wb').write(open(D+'/sonda.'+f,'rb').read())
open(D3+'/arbitro.def','w').write(open(D+'/sonda.def').read().replace('sonda','arbitro'))
def passi(a,n,d,e=''): return f'[Begin Action {a}]\nClsn2Default: 1\n Clsn2[0] = -10,-60,10,0\n{e}'+f'0,0,0,0,{d}\n'*n+'\n'
altre=''.join(passi(a,2,10) for a in [0,5,10,11,12,20,21,40,41,42,43,44,45,46,47,50,51,120,121,122,130,131,132,140,141,142,150,151,152,170,175,5000,5001,5002,5010,5011,5012,5020,5021,5022,5030,5035,5040,5050,5070,5080,5090,5100,5101,5110,5120,5150,5160,5170,5200,5210,5300])
open(D3+'/arbitro.air','w').write(altre+passi(180,3,30)+passi(181,3,30)+passi(190,1,40)+'[Begin Action 200]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\nClsn1: 1\n Clsn1[0] = 0,-60,220,0\n0,0,0,0,10\n0,0,0,0,20\n\n[Begin Action 7001]\n1,0,0,0,-1\n')
testa=open(D+'/sonda.cns').read(); testa=testa[:testa.index('[Statedef 0]')]
V=['20+gametime%240','20+5*(gametime/240)','20+20*roundstate','20+stateno%200','20+5*(stateno/200)','20+anim%200','20+5*(anim/200)','20+life/5','20+enemynear,stateno%200','20+5*(enemynear,stateno/200)','20+enemynear,life/5','20+20*ctrl','20+20*win','20+20*matchover','20+time%240','20+enemynear,time%240']
prova='type=Null\ntrigger1=0\n'
intro="""[Statedef 5900]
type=S
[State 5900, i]
type=ChangeState
trigger1=1
value=190
[Statedef 190]
type=S
ctrl=0
anim=0
velset=0,0
[State 190, i]
type=ChangeState
trigger1=1
value=191
[Statedef 191]
type=S
ctrl=0
anim=190
[State 191, i]
type=AssertSpecial
trigger1=1
flag=intro
[State 191, f]
type=ChangeState
trigger1=animtime=0
value=0
[Statedef 180]
type=S
ctrl=0
anim=180
velset=0,0
[State 180, n]
type=Null
trigger1=0
"""
open(D3+'/arbitro.cns','w').write(testa+intro+"""
[Statedef 200]
type=S
movetype=A
physics=S
anim=200
ctrl=0
velset=0,0
[State 200, conta]
type=VarAdd
trigger1=time=0
v=0
value=1
[State 200, colpo]
type=HitDef
trigger1=time=2
attr=S,NA
damage=ifelse(var(0)=1,300,2000),0
hitflag=MAF
guardflag=
pausetime=8,8
sparkno=-1
animtype=Heavy
ground.type=High
ground.slidetime=12
ground.hittime=16
ground.velocity=-4,-5
air.velocity=-4,-5
fall=1
[State 200, f]
type=ChangeState
trigger1=animtime=0
value=0
ctrl=1
"""+'[Statedef -2]\n'+''.join(punto(n+1,40+8*n,v).replace('State 7000','State -2').replace('type=Explod','type=Explod\nignorehitpause=1') for n,v in enumerate(V)))
open(D3+'/arbitro.cmd','w').write(C+'[Statedef -1]\n[State -1, colpo]\ntype=ChangeState\ntrigger1=teamside=1 && roundstate=2 && ctrl && gametime>=ifelse(var(0)=0,420,1000)\ntrigger1=enemynear,life>0\nvalue=200\n')
# Quarta sonda, "barre": lottatori fermi; energia a 1500 (tempo 200), vita di P2 -500 senza colpo (300), colpo da 300 (500), vita +400 (800)
D4=sys.argv[1]+'/barre'; os.makedirs(D4,exist_ok=True)
for f in ('sff','snd','air','cns'): open(D4+'/barre.'+f,'wb').write(open(D3+'/arbitro.'+f,'rb').read())
open(D4+'/barre.def','w').write(open(D+'/sonda.def').read().replace('sonda','barre'))
c=open(D4+'/barre.cns').read().replace('[Statedef -2]\n',"""[Statedef -2]
[State -2, fermo]
type=CtrlSet
trigger1=1
value=0
[State -2, energia]
type=PowerSet
trigger1=gametime=200
value=1500
[State -2, vita]
type=LifeAdd
trigger1=teamside=2 && gametime=300
value=-500
[State -2, cura]
type=LifeAdd
trigger1=teamside=2 && gametime=800
value=400
""")
open(D4+'/barre.cns','w').write(c)
open(D4+'/barre.cmd','w').write(C+'[Statedef -1]\n[State -1, colpo]\ntype=ChangeState\ntrigger1=teamside=1 && gametime=500\nvalue=200\n')
# Quinta sonda, "largo": larghezze insolite (davanti 40, dietro 70); spinge contro il bordo sinistro, poi contro l'avversario, poi al bordo con Width edge
D5=sys.argv[1]+'/largo'; os.makedirs(D5,exist_ok=True)
for f in ('sff','snd','air'): open(D5+'/largo.'+f,'wb').write(open(D3+'/arbitro.'+f,'rb').read())
open(D5+'/largo.def','w').write(open(D+'/sonda.def').read().replace('sonda','largo'))
import re
c=open(D3+'/arbitro.cns').read(); c=re.sub(r'ground\.back *= *\d+','ground.back=70',c); c=re.sub(r'ground\.front *= *\d+','ground.front=40',c)
W=['20+gametime%240','20+5*(gametime/240)','150+pos x','150+screenpos x/2','150+backedgebodydist','150+frontedgebodydist','150+p2bodydist x','150+backedgedist','150+p2dist x','150+enemynear,pos x']
c=c[:c.index('[Statedef -2]')]+"""[Statedef -2]
[State -2, fermo]
type=CtrlSet
trigger1=1
value=0
[State -2, nonCammina]
type=AssertSpecial
trigger1=1
flag=nowalk
[State -2, indietro]
type=PosAdd
trigger1=teamside=1 && gametime=[200,300]
x=-6
[State -2, avanti]
type=PosAdd
trigger1=teamside=1 && gametime=[320,420]
x=4
[State -2, indietro2]
type=PosAdd
trigger1=teamside=1 && gametime=[440,600]
x=-6
[State -2, bordo]
type=Width
trigger1=teamside=1 && gametime=[520,600]
edge=30,50
"""+''.join(punto(n+1,40+8*n,v).replace('State 7000','State -2') for n,v in enumerate(W))
open(D5+'/largo.cns','w').write(c); open(D5+'/largo.cmd','w').write(C+'[Statedef -1]\n[State -1, niente]\ntype=Null\ntrigger1=0\n')
# Seste sonde, "morteX": P2 a gametime 400 entra in uno stato suo e dopo 20 fotogrammi si toglie tutta la vita senza essere colpito.
# A in piedi, B in aria, C in piedi ma sotto colpo (movetype H), D a terra, E mentre attacca. Si leggono con leggi-arbitro.py
for nome,tipo,movimento in (('morteA','S','I'),('morteB','A','I'),('morteC','S','H'),('morteD','L','I'),('morteE','S','A')):
    D6=sys.argv[1]+'/'+nome; os.makedirs(D6,exist_ok=True)
    for f in ('sff','snd','air'): open(D6+f'/{nome}.'+f,'wb').write(open(D3+'/arbitro.'+f,'rb').read())
    open(D6+f'/{nome}.def','w').write(open(D+'/sonda.def').read().replace('sonda',nome))
    c=open(D3+'/arbitro.cns').read()
    stato=f"""[Statedef 6000]
type={tipo}
movetype={movimento}
physics=N
anim=0
ctrl=0
velset=0,0
[State 6000, su]
type=PosSet
trigger1=time=0 && {int(tipo=='A')}
y=-60
[State 6000, muore]
type=LifeSet
trigger1=time=20
value=0
[State 6000, f]
type=ChangeState
trigger1=time=300
value=0
"""
    c=c.replace('[Statedef -2]\n',stato+"""[Statedef -2]
[State -2, fermo]
type=CtrlSet
trigger1=1
value=0
[State -2, via]
type=ChangeState
trigger1=teamside=2 && gametime=400
value=6000
""")
    open(D6+f'/{nome}.cns','w').write(c); open(D6+f'/{nome}.cmd','w').write(C+'[Statedef -1]\n[State -1, niente]\ntype=Null\ntrigger1=0\n')
# Settime sonde, "colpoX": colpo mortale SENZA caduta (fall=0) contro chi e' in piedi (F), accovacciato (G), in aria (H)
for nome,tipo in (('colpoF','S'),('colpoG','C'),('colpoH','A'),('colpoK','C')): # K come G ma non mortale
    D7=sys.argv[1]+'/'+nome; os.makedirs(D7,exist_ok=True)
    for f in ('sff','snd','air'): open(D7+f'/{nome}.'+f,'wb').write(open(D3+'/arbitro.'+f,'rb').read())
    open(D7+f'/{nome}.def','w').write(open(D+'/sonda.def').read().replace('sonda',nome))
    c=open(sys.argv[1]+'/morteA/morteA.cns').read()
    i=c.index('[Statedef 6000]'); j=c.index('[Statedef -2]')
    c=c[:i]+f"""[Statedef 6000]
type={tipo}
movetype=I
physics=N
anim=0
ctrl=0
velset=0,0
[State 6000, su]
type=PosSet
trigger1=time=0 && {int(tipo=='A')}
y=-40
[State 6000, f]
type=ChangeState
trigger1=time=300
value=0
"""+c[j:]
    c=c.replace('fall=1\n','fall=0\n').replace('ifelse(var(0)=1,300,2000)','100' if nome=='colpoK' else '2000').replace('ground.velocity=-4,-5','ground.velocity=-4,0')
    open(D7+f'/{nome}.cns','w').write(c); open(D7+f'/{nome}.cmd','w').write(C+'[Statedef -1]\n[State -1, colpo]\ntype=ChangeState\ntrigger1=teamside=1 && gametime=420\nvalue=200\n')
# Ottava sonda, "costanti": personaggio che scrive solo le costanti indispensabili; stampa una dopo l'altra (12 fotogrammi ciascuna)
# i valori predefiniti che usa il motore. Si leggono con leggi-costanti.py
COSTANTI='''data.life data.power data.attack data.defence data.fall.defence_mul data.liedown.time data.airjuggle data.sparkno data.guard.sparkno
size.xscale size.yscale size.ground.back size.ground.front size.air.back size.air.front size.height size.attack.dist size.proj.attack.dist
size.proj.doscale size.head.pos.x size.head.pos.y size.mid.pos.x size.mid.pos.y size.shadowoffset
velocity.air.gethit.groundrecover.x velocity.air.gethit.groundrecover.y velocity.air.gethit.airrecover.mul.x velocity.air.gethit.airrecover.mul.y
velocity.air.gethit.airrecover.add.x velocity.air.gethit.airrecover.add.y velocity.air.gethit.airrecover.back velocity.air.gethit.airrecover.fwd
velocity.air.gethit.airrecover.up velocity.air.gethit.airrecover.down
movement.airjump.num movement.airjump.height movement.yaccel movement.stand.friction movement.crouch.friction
movement.stand.friction.threshold movement.crouch.friction.threshold movement.air.gethit.groundlevel
movement.air.gethit.groundrecover.ground.threshold movement.air.gethit.groundrecover.groundlevel movement.air.gethit.airrecover.threshold
movement.air.gethit.airrecover.yaccel movement.air.gethit.trip.groundlevel movement.down.bounce.offset.x movement.down.bounce.offset.y
movement.down.bounce.yaccel movement.down.bounce.groundlevel movement.down.friction.threshold'''.split()
ESPRESSIONI=[f'const({k})' for k in COSTANTI]+[f'GetHitVar({k})' for k in 'xvel yvel yaccel fall fall.xvel fall.yvel fall.recover fall.recovertime fall.damage hittime slidetime ctrltime airtype groundtype'.split()]
if __name__=='__main__':
    D8=sys.argv[1]+'/costanti'; os.makedirs(D8,exist_ok=True)
    for f in ('sff','snd','air'): open(D8+'/costanti.'+f,'wb').write(open(D3+'/arbitro.'+f,'rb').read())
    open(D8+'/costanti.def','w').write(open(D+'/sonda.def').read().replace('sonda','costanti'))
    testa=open(D3+'/arbitro.cns').read().split('[Statedef 5900]')[0] # le intestazioni vuote l'originale non le accetta
    c=testa+intro+'[Statedef -2]\n[State -2, fermo]\ntype=CtrlSet\ntrigger1=1\nvalue=0\n'
    quando=lambda k,p:p.replace('trigger1=teamside=1\n',f'trigger1=teamside=1 && gametime=[{150+12*k},{161+12*k}]\n').replace('State 7000','State -2')
    for k,e in enumerate(ESPRESSIONI):
        u=f'(({e})+128.0001)'
        c+=quando(k,punto(1,40,str(20+k*3)))+quando(k,punto(2,48,f'20+floor({u})%250'))+quando(k,punto(3,56,f'20+100*({u}-floor({u}))'))+quando(k,punto(4,64,f'20+10*floor({u}/250)'))
    open(D8+'/costanti.cns','w').write(c); open(D8+'/costanti.cmd','w').write(C+'[Statedef -1]\n[State -1, niente]\ntype=Null\ntrigger1=0\n')
# None sonde: gia' morto sotto colpo (come morteC), dopo 60 fotogrammi passa in uno stato suo 6001 con movetype I (M), con ctrl (N), poi allo stato 0
if __name__=='__main__':
    for nome,ctrl in (('morteM',0),('morteN',1)):
        D9=sys.argv[1]+'/'+nome; os.makedirs(D9,exist_ok=True)
        for f in ('sff','snd','air','def','cmd','cns'):
            d=open(sys.argv[1]+'/morteC/morteC.'+f,'rb').read().replace(b'morteC',nome.encode())
            if f=='cns':
                d=d.replace(b'trigger1=time=300\nvalue=0',b'trigger1=time=120\nvalue=6001').replace(b'[Statedef -2]',f"""[Statedef 6001]
type=S
movetype=I
physics=N
anim=0
ctrl={ctrl}
[State 6001, f]
type=ChangeState
trigger1=time=60
value=0
[Statedef -2]""".encode(),1)
                if ctrl: d=d.replace(b'type=CtrlSet\ntrigger1=1\n',b'type=CtrlSet\ntrigger1=stateno!=6001\n')
            open(D9+f'/{nome}.'+f,'wb').write(d)
# Decima sonda, "morteP": vincitore libero (con ctrl), sconfitto che resta per sempre in uno stato suo in piedi e fermo (6001)
if __name__=='__main__':
    os.makedirs(sys.argv[1]+'/morteP',exist_ok=True)
    for f in ('sff','snd','air','def','cmd','cns'):
        d=open(sys.argv[1]+'/morteM/morteM.'+f,'rb').read().replace(b'morteM',b'morteP')
        if f=='cns': d=d.replace(b'type=CtrlSet\ntrigger1=1\n',b'type=CtrlSet\ntrigger1=teamside=2\n').replace(b'trigger1=time=60\nvalue=0',b'trigger1=0\nvalue=0')
        open(sys.argv[1]+'/morteP/morteP.'+f,'wb').write(d)
# Nona sonda, "pause": P1 mette in pausa il gioco in otto modi (200 fotogrammi ciascuno) e scrive per quanti fotogrammi
# P2 e' rimasto fermo. Una riga per prova: 20 + fotogrammi. Serve a capire che cosa succede quando le pause si accavallano.
PAUSE=[[(0,'SuperPause',60)],[(0,'SuperPause',60),(20,'SuperPause',60)],[(0,'SuperPause',60),(20,'SuperPause',10)],[(0,'Pause',60),(20,'Pause',60)],
 [(0,'SuperPause',60),(20,'Pause',60)],[(0,'Pause',60),(20,'SuperPause',60)],[(0,'SuperPause',60),(20,'SuperPause',0)],[(0,'Pause',60),(20,'Pause',10)]]
if __name__=='__main__':
    import shutil
    D9=sys.argv[1]+'/pause'; os.makedirs(D9,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D9+f'/pause.{e}')
    open(D9+'/pause.def','w').write(open(D+'/sonda.def').read().replace('sonda','pause'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, prova]
type=VarSet
trigger1=1
v=1
value=time/200
[State 7000, dentro]
type=VarSet
trigger1=1
v=2
value=time%200
'''
    for k,p in enumerate(PAUSE):
        for t,tipo,dur in p: c+=f'[State 7000, pausa]\ntype={tipo}\ntrigger1=teamside=1 && var(1)={k} && var(2)={t}+5\ntime={dur}\nmovetime={dur}\n'+('darken=0\nanim=-1\nsound=-1,0\n' if tipo=='SuperPause' else '')
        c+=f'[State 7000, conto]\ntype=VarSet\ntrigger1=teamside=1 && var(1)={k} && var(2)=195\nv={10+k}\nvalue=var(5)-(enemynear,var(5))-var(6)\n'
    c+='[State 7000, totale]\ntype=VarSet\ntrigger1=teamside=1 && var(2)=196\nv=6\nvalue=var(5)-(enemynear,var(5))\n'
    c+='[Statedef -2]\n[State -2, passo]\ntype=VarAdd\ntrigger1=roundstate=2\nv=5\nvalue=1\n'+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && stateno=7000 && var(1)>{n}') for n in range(8))
    # prove 8 e 9: P1 colpisce DURANTE la pausa; si scrive la vita persa da P2 (diviso 10) prima che la pausa finisca
    for k,tipo in [(8,'Pause'),(9,'SuperPause')]:
        i=c.index('[State 7000, totale]')
        c=c[:i]+f'''[State 7000, vita]
type=LifeSet
trigger1=teamside=2 && time=1
value=1000
[State 7000, vicino]
type=PosSet
trigger1=teamside=1 && var(1)={k} && var(2)=1
x=(enemynear,pos x)-60
[State 7000, pausa]
type={tipo}
trigger1=teamside=1 && var(1)={k} && var(2)=5
time=60
movetime=60
'''+('darken=0\nanim=-1\nsound=-1,0\n' if k==9 else '')+f'''[State 7000, pugno]
type=ChangeAnim
trigger1=teamside=1 && var(1)={k} && var(2)=15
value=7100
[State 7000, attacco]
type=StateTypeSet
trigger1=teamside=1 && var(1)={k} && var(2)=[15,99]
movetype=A
[State 7000, pugno]
type=HitDef
trigger1=teamside=1 && var(1)={k} && var(2)=15
attr=S,NA
damage={100 if k==8 else 150}
hitflag=MAF
guardflag=
pausetime=0,5
sparkno=-1
ground.velocity=0
[State 7000, basta]
type=ChangeAnim
trigger1=teamside=1 && var(1)={k} && var(2)=100
value=0
[State 7000, danno]
type=VarSet
trigger1=teamside=1 && var(1)={k} && var(2)=50
v={10+k}
value=(1000-(enemynear,life))/10
'''+c[i:]
    c+=''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && stateno=7000 && var(1)>{n}') for n in (8,9))
    open(D9+'/pause.air','a').write('\n[Begin Action 7100]\nClsn1: 1\n Clsn1[0] = 0,-60,120,0\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,-1\n')
    open(D9+'/pause.cns','w').write(c)
# Decima sonda, "effetti": con lo zoom allargato P1 mostra effetti agganciati a left, right, front e back (quattro colori),
# in fasi di 180 fotogrammi: 0 senza "space", 1 space=stage, 2 space=screen, 3 p1/p2 senza space, 4 come la 0 ma con P1 girato.
if __name__=='__main__':
    D10=sys.argv[1]+'/effetti'; os.makedirs(D10,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D10+f'/effetti.{e}')
    open(D10+'/effetti.air','w').write(open(D+'/sonda.air').read()+''.join(f'\n[Begin Action {7001+n}]\n{g},{i},0,0,-1\n' for n,(g,i) in enumerate([(1,0),(0,0),(2,0),(2,1)]) if n))
    open(D10+'/effetti.def','w').write(open(D+'/sonda.def').read().replace('sonda','effetti'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, fase]
type=VarSet
trigger1=1
v=1
value=time/180
[State 7000, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=1,1
[State 7000, posto]
type=PosSet
trigger1=1
x=ifelse(teamside=1,-240,240)-camerapos x
[State 7000, gira]
type=Turn
trigger1=teamside=1 && time=180*4
'''
    for f,(posti,spazio) in enumerate([(['left','right','front','back'],''),(['left','right','front','back'],'stage'),(['left','right','front','back'],'screen'),(['p1','p2'],''),(['left','right','front','back'],'')]):
        for n,p in enumerate(posti):
            x={'left':60,'right':-60,'front':-30,'back':30,'p1':20,'p2':20}[p]; y={'left':60,'right':60,'front':110,'back':110,'p1':-60,'p2':-60}[p]
            c+=f'[State 7000, effetto]\ntype=Explod\ntrigger1=teamside=1 && time={180*f}+2\nanim={7001+n}\nid={7300+n}\npostype={p}\npos={x},{y}\nremovetime=170\nbindtime=-1\nsprpriority=5\nownpal=1\n'+(f'space={spazio}\n' if spazio else '')+('scale=4,4\n' if n==0 else '')
    # fase 5: chi copre chi a pari sprpriority. Tre coppie (verde grande sotto o sopra arancio piccolo), a sinistra, al centro e a destra:
    # verde creato prima nello stesso fotogramma; arancio creato prima nello stesso fotogramma; verde creato 20 fotogrammi prima.
    # A destra in basso: arancio creato 20 fotogrammi prima.
    for x,y,coppia in [(60,100,((7002,2),(7003,2))),(130,100,((7003,2),(7002,2))),(200,100,((7002,2),(7003,22))),(270,100,((7003,2),(7002,22)))]:
        for a,q in coppia: c+=f'[State 7000, coppia]\ntype=Explod\ntrigger1=teamside=1 && time={180*5}+{q}\nanim={a}\nid={7400+x}\npostype=left\npos={x+(3 if a==7003 else 10)},{y+(40 if a==7003 else 60)}\nremovetime=170\nbindtime=-1\nsprpriority=5\nownpal=1\n'
    open(D10+'/effetti.cns','w').write(c)
# Undicesima sonda, "attrito": P1 parte con una velocita' nota in dieci modi e si segna la strada fatta in 50 fotogrammi
# (o la velocita' rimasta dopo uno o due). Una riga per prova: 20 + valore per scala.
ATTRITO=[('S',25,50,'pos x',1),('S',25,1,'vel x',10),('S',25,2,'vel x',10),('C',25,50,'pos x',1),('S',3,50,'pos x',15),
 ('C',3,50,'pos x',10),('L',10,50,'pos x',.5),('S',-25,50,'pos x',1),('S',1.5,50,'pos x',20),('C',25,1,'vel x',10)]
if __name__=='__main__':
    D11=sys.argv[1]+'/attrito'; os.makedirs(D11,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D11+f'/attrito.{e}')
    open(D11+'/attrito.def','w').write(open(D+'/sonda.def').read().replace('sonda','attrito'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=1
x=ifelse(teamside=1,0,100)
y=0
'''
    for k,(fisica,v,t,cosa,scala) in enumerate(ATTRITO): c+=f'[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=10 && var(1)={k}\nvalue={7010+k}\n'
    for k,(fisica,v,t,cosa,scala) in enumerate(ATTRITO):
        c+=f'''[Statedef {7010+k}]
type={fisica}
movetype=I
physics={'N' if fisica=='L' else fisica}
anim=0
ctrl=0
velset={v},0
[State {7010+k}, misura]
type=VarSet
trigger1=time={t}
v={10+k}
value=floor(abs({cosa})*{scala}+0.5)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=55
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=55
value=7000
'''
    c+='''[Statedef -2]
[State -2, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=0,0
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D11+'/attrito.cns','w').write(c)
# Dodicesima sonda, "animtype": P1 colpisce P2 in dieci modi e P2 segna GetHitVar(animtype) due e otto fotogrammi dopo il colpo.
# Una riga per prova: 20 + 4*(6*primo + secondo). animtype=Medium(1), air.animtype=Hard(2), fall.animtype=DiagUp(5) se non detto altro.
ANIMTYPE=[ # in aria?, animtype, velocita' y da terra, fall, air.fall, pausa di P2, secondo colpo?
 (0,'Medium',0,0,0,0,0),(0,'Medium',-5,0,0,0,0),(0,'Medium',0,1,1,0,0),(0,'Medium',-5,1,1,0,0),(0,'Back',0,0,0,0,0),
 (0,'Back',-5,0,0,0,0),(1,'Medium',0,0,0,0,0),(1,'Medium',0,1,1,0,0),(1,'Medium',0,1,1,0,1),(0,'Medium',-5,1,1,30,0)]
if __name__=='__main__':
    D12=sys.argv[1]+'/animtype'; os.makedirs(D12,exist_ok=True)
    for e in ['sff','snd','cmd','air']: shutil.copy(D9+f'/pause.{e}',D12+f'/animtype.{e}')
    open(D12+'/animtype.def','w').write(open(D+'/sonda.def').read().replace('sonda','animtype'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]
    for n,(tipo,y) in enumerate([('S',0),('A',-30)]): c+=f'''[Statedef {7000+n}]
type={tipo}
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State {7000+n}, posto]
type=PosSet
trigger1=1
x=ifelse(teamside=1,-20,20)
y={y}
'''
    for k,(aria,at,vy,fall,airfall,pausa,due) in enumerate(ANIMTYPE):
        for t in (15,20) if due else (15,): c=c.replace('[Statedef 7001]',f'''[State 7000, pugno]
type=HitDef
trigger1=teamside=1 && var(1)={k} && var(2)={t}
attr=S,NA
animtype={at}
air.animtype=Hard
fall.animtype=DiagUp
damage=1
hitflag=MAF
guardflag=
pausetime=0,{pausa}
sparkno=-1
ground.velocity=0,{vy}
air.velocity=0,-3
fall={fall}
air.fall={airfall}
air.juggle=0
[Statedef 7001]''',1)
    c=c.replace('[Statedef 7001]','''[State 7000, attacco]
type=StateTypeSet
trigger1=teamside=1
movetype=A
[State 7000, pugno]
type=ChangeAnim
trigger1=teamside=1 && var(2)=15
value=7100
[State 7000, basta]
type=ChangeAnim
trigger1=teamside=1 && var(2)=30
value=0
[Statedef 7001]''',1)
    inaria=' || '.join(f'var(1)={k}' for k,a in enumerate(ANIMTYPE) if a[0])
    c+=f'''[Statedef -2]
[State -2, passo]
type=VarAdd
trigger1=roundstate=2
v=5
value=1
[State -2, prova]
type=VarSet
trigger1=1
v=1
value=var(5)/120
[State -2, dentro]
type=VarSet
trigger1=1
v=2
value=var(5)%120
[State -2, vita]
type=LifeSet
trigger1=1
value=1000
[State -2, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=0,0
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, aria]
type=ChangeState
trigger1=teamside=2 && var(2)=1 && ({inaria})
value=7001
[State -2, terra]
type=ChangeState
trigger1=teamside=2 && var(2)=1
value=7000
'''
    for k in range(10): c+=f'''[State -2, primo]
type=VarSet
trigger1=teamside=2 && var(1)={k} && var(2)=17
v={10+k}
value=6*gethitvar(animtype)
[State -2, secondo]
type=VarAdd
trigger1=teamside=2 && var(1)={k} && var(2)=23
v={10+k}
value=gethitvar(animtype)
'''
    c+=''.join(punto(n+1,40+14*n,f'20+4*(enemynear,var({10+n}))').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D12+'/animtype.cns','w').write(c)
# Tredicesima sonda, "vuoto": che cosa succede entrando in uno stato che non esiste (7777) da uno stato di attacco in movimento.
# Righe: 1 stateno (120 = 7777), 2 time dopo 40 fotogrammi (20+t), 3 prevstateno (120 = 7000), 4 movetype (20 I, 60 A, 100 H),
# 5 velocita' x (20+20*v), 6 statetype (20 S, 60 A), 7 ctrl (20 no, 60 si'), 8 anim (20 = 0, 60 = 5), 9 strada fatta, 10 fisica: velocita' y (20+10*|vy|)
if __name__=='__main__':
    D13=sys.argv[1]+'/vuoto'; os.makedirs(D13,exist_ok=True)
    for e in ['sff','snd','cmd','air']: shutil.copy(D+f'/sonda.{e}',D13+f'/vuoto.{e}')
    open(D13+'/vuoto.def','w').write(open(D+'/sonda.def').read().replace('sonda','vuoto'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=A
movetype=A
physics=N
anim=5
velset=2,-1
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time=0
x=ifelse(teamside=1,-60,60)
y=-10
[State 7000, vuoto]
type=ChangeState
trigger1=teamside=1 && roundstate=2 && time>=20
value=7777
ctrl=1
[Statedef -2]
[State -2, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=0,0
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, via]
type=VarSet
trigger1=roundstate=2 && var(5)=0 && stateno!=7000
v=5
value=gametime
[State -2, posto]
type=VarSet
trigger1=roundstate=2 && var(5)=gametime
v=6
value=floor(pos x)
'''
    valori=['ifelse(stateno=7777,120,20)','20+time','ifelse(prevstateno=7000,120,20)','ifelse(movetype=I,20,ifelse(movetype=A,60,100))','20+20*vel x',
     'ifelse(statetype=S,20,60)','ifelse(ctrl,60,20)','ifelse(anim=0,20,60)','20+pos x-var(6)','20+10*abs(vel y)']
    for k,v in enumerate(valori): c+=f'[State -2, segna]\ntype=VarSet\ntrigger1=var(5)>0 && gametime=var(5)+40\nv={10+k}\nvalue=floor({v})\n'
    c+=''.join(punto(n+1,40+14*n,f'var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && var(10)') for n in range(10))
    open(D13+'/vuoto.cns','w').write(c)
# Quattordicesima sonda, "insieme": cinque attacchi da 1, 2, 4, 8, 16 di danno arrivano insieme (o uno per fotogramma); la vita persa
# dice quali hanno colpito. Una riga per prova: 20 + 4*danno. (cosa, fotogrammi fra un attacco e l'altro, pausa di P2)
INSIEME=[('Projectile',0,0),('Projectile',0,12),('Projectile',1,12),('Projectile',1,0),('Helper',0,0),('Helper',0,12),('Helper',1,12),('Misto',0,0),('Misto2',0,0)]
if __name__=='__main__':
    D14=sys.argv[1]+'/insieme'; os.makedirs(D14,exist_ok=True)
    for e in ['sff','snd','cmd','air']: shutil.copy(D9+f'/pause.{e}',D14+f'/insieme.{e}')
    open(D14+'/insieme.def','w').write(open(D+'/sonda.def').read().replace('sonda','insieme'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]
    colpo=lambda danno,pausa:f'''attr=S,NP
damage={danno}
hitflag=MAF
guardflag=
pausetime=0,{pausa}
sparkno=-1
hitsound=-1
ground.velocity=0
air.velocity=0
air.juggle=0
'''
    c+='''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=1
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, attacco]
type=StateTypeSet
trigger1=teamside=1
movetype=A
'''
    for k,(cosa,ogni,pausa) in enumerate(INSIEME):
        for n in range(5):
            q=15+ogni*n; quando=f'trigger1=teamside=1 && var(1)={k} && var(2)='; tipo=cosa
            if cosa=='Misto': tipo='HitDef' if n==0 else 'Projectile'
            if cosa=='Misto2': tipo='HitDef' if n==0 else 'Helper'
            if tipo=='Projectile': c+=f'[State 7000, colpo]\ntype=Projectile\n{quando}{q}\nprojanim=7100\nprojremovetime=10\nprojhits=1\nvelocity=0\noffset=0,0\n'+colpo(2**n,pausa)
            elif tipo=='Helper': c+=f'[State 7000, colpo]\ntype=Helper\n{quando}{q}\nstateno={7200+8*(pausa>0)+n}\nid={50+n}\npostype=p1\npos=0,0\n'
            else: c+=f'[State 7000, pugno]\ntype=ChangeAnim\n{quando}{q}\nvalue=7100\n[State 7000, basta]\ntype=ChangeAnim\n{quando}30\nvalue=0\n[State 7000, colpo]\ntype=HitDef\n{quando}{q}\n'+colpo(2**n,pausa).replace('S,NP','S,NA')
    for p,pausa in enumerate((0,12)):
        for n in range(5): c+=f'[Statedef {7200+8*p+n}]\ntype=S\nmovetype=A\nphysics=N\nanim=7100\n[State {7200+8*p+n}, colpo]\ntype=HitDef\ntrigger1=time=0\n'+colpo(2**n,pausa).replace('S,NP','S,NA')+f'[State {7200+8*p+n}, via]\ntype=DestroySelf\ntrigger1=time=12\n'
    c+='''[Statedef -2]
[State -2, inizio]
type=VarSet
trigger1=roundstate=2 && var(6)=0
v=6
value=gametime
[State -2, passo]
type=VarSet
trigger1=roundstate=2
v=5
value=gametime-var(6)
[State -2, prova]
type=VarSet
trigger1=1
v=1
value=var(5)/120
[State -2, dentro]
type=VarSet
trigger1=1
v=2
value=var(5)%120
[State -2, vita]
type=LifeSet
trigger1=teamside=1 || var(2)=2
value=1000
[State -2, limiti]
type=ScreenBound
trigger1=1
value=0
movecamera=0,0
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, terra]
type=ChangeState
trigger1=teamside=2 && var(2)=1
value=7000
'''
    for k in range(len(INSIEME)): c+=f'[State -2, danno]\ntype=VarSet\ntrigger1=teamside=2 && var(1)={k} && var(2)=60\nv={10+k}\nvalue=1000-life\n'
    c+=''.join(punto(n+1,40+14*n,f'20+4*(enemynear,var({10+n}))').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && !ishelper && var(1)>{n}') for n in range(len(INSIEME)))
    open(D14+'/insieme.cns','w').write(c)
# Quindicesima sonda, "limiti": quali proiettili fuori dai limiti vengono tolti subito. (x, y, vel x, vel y, bordo schermo, bordo livello)
# Una riga per prova: 20 = tolto, 70 = ancora vivo dopo 5 fotogrammi.
LIMITI=[(0,-500,0,1,40,40),(0,-500,0,0,40,40),(0,-500,0,-1,40,40),(0,60,0,0,40,40),(0,60,0,1,40,40),(0,60,0,-1,40,40),
 (400,0,0,0,40,40),(400,0,1,0,40,40),(400,0,-1,0,40,40),(3000,0,0,0,9000,40),(3000,0,1,0,9000,40),(3000,0,-1,0,9000,40)]
if __name__=='__main__':
    D15=sys.argv[1]+'/limiti'; os.makedirs(D15,exist_ok=True)
    for e in ['sff','snd','cmd','air']: shutil.copy(D+f'/sonda.{e}',D15+f'/limiti.{e}')
    open(D15+'/limiti.def','w').write(open(D+'/sonda.def').read().replace('sonda','limiti'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=A
physics=N
anim=0
velset=0,0
ctrl=0
'''
    for k,(x,y,vx,vy,bs,bl) in enumerate(LIMITI): c+=f'''[State 7000, colpo]
type=Projectile
trigger1=teamside=1 && time={100+k*10}
projid={100+k}
projanim=0
projremovetime=200
projedgebound={bs}
projstagebound={bl}
velocity={vx},{vy}
offset={x},{y}
attr=S,NP
hitflag=
damage=0
[State 7000, vivo]
type=VarSet
trigger1=teamside=1 && time={105+k*10}
v={10+k}
value=50*numprojid({100+k})
'''
    c+='[Statedef -2]\n'+''.join(punto(n+1,8+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && stateno=7000 && time>{105+10*n}') for n in range(12))
    open(D15+'/limiti.cns','w').write(c)
# Sedicesima sonda, "corpo": quanto e' larga la figura (frontedgedist - frontedgebodydist e dietro) in piedi, accucciati, in aria, a terra,
# sotto colpo e in attacco, con misure tutte diverse. Una riga per prova: 20 + larghezza.
CORPO=[('S','I','front'),('S','I','back'),('A','I','front'),('A','I','back'),('C','I','front'),('L','I','front'),('A','H','front'),('A','H','back'),('A','A','front'),('S','A','front')]
if __name__=='__main__':
    D16=sys.argv[1]+'/corpo'; os.makedirs(D16,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D16+f'/corpo.{e}')
    open(D16+'/corpo.def','w').write(open(D+'/sonda.def').read().replace('sonda','corpo'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]
    c=re.sub(r'(?im)^ *(ground|air)\.(front|back) *=.*\n','',c)
    c=re.sub(r'(?im)^\[size\].*\n','[Size]\nground.front=40\nground.back=70\nair.front=20\nair.back=55\n',c)
    c+='''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=10 && var(1)<10
value=7010+var(1)
'''
    for k,(tipo,mossa,lato) in enumerate(CORPO):
        c+=f'''[Statedef {7010+k}]
type={tipo}
movetype={mossa}
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, misura]
type=VarSet
trigger1=time=5
v={10+k}
value=floor({lato}edgedist-{lato}edgebodydist+0.5)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=10
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=10
value=7000
'''
    c+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D16+'/corpo.cns','w').write(c)
# Diciassettesima sonda, "ferma": in quali pause la telecamera continua a muoversi. P1 spinge il bordo per 10 fotogrammi e mette in pausa
# per 60; P2 (fermo per tutta la pausa) si segna quanta strada mancava ancora alla telecamera quando e' ripartito: 20 = era arrivata.
FERMA=[('Pause',0,1),('Pause',50,1),('Pause',10,1),('Pause',0,0),('Pause',10,0),('SuperPause',0,1),('SuperPause',50,1),('SuperPause',10,1),('SuperPause',0,0),('Null',0,1)]
if __name__=='__main__':
    D17=sys.argv[1]+'/ferma'; os.makedirs(D17,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D17+f'/ferma.{e}')
    open(D17+'/ferma.def','w').write(open(D+'/sonda.def').read().replace('sonda','ferma'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<40
x=ifelse(teamside=1,ifelse(var(1)%2,150,-150),ifelse((enemynear,var(1))%2,60,-60))
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k,(tipo,mossa,sfondo) in enumerate(FERMA):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=I
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, spinge]
type=PosAdd
trigger1=time<10
x=(ifelse(facing=1,{-20 if k%2==0 else 20},{20 if k%2==0 else -20}))
[State {7010+k}, pausa]
type={tipo}
trigger1=time=10
time=60
movetime={mossa}
pausebg={sfondo}
'''+('anim=-1\ndarken=0\n' if tipo=='SuperPause' else '')+f'''[State {7010+k}, avanti]
type=VarSet
trigger1=time=90
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=90
value=7000
'''
    c+='''[Statedef -2]
[State -2, conta]
type=VarAdd
trigger1=teamside=2 && enemynear,stateno>=7010
v=20
value=1
[State -2, azzera]
type=VarSet
trigger1=teamside=2 && enemynear,stateno<7010
v=20
value=0
'''
    for k in range(10): c+=f"""[State -2, prima]
type=VarSet
trigger1=teamside=2 && var(20)=13 && enemynear,stateno={7010+k}
v=21
value=floor(camerapos x*2)
[State -2, segna]
type=VarSet
trigger1=teamside=2 && var(20)=70 && enemynear,stateno={7010+k}
v={10+k}
value=20+abs(var(21)-floor(camerapos x*2))
"""
    c+=''.join(punto(n+1,40+14*n,f'var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=2 && var({10+n})>0') for n in range(10))
    open(D17+'/ferma.cns','w').write(c)
# Diciottesima sonda, "legata": come la prima, ma coi lottatori fermati dal bordo dello schermo (nella prima ScreenBound li lascia liberi)
# e tappe fatte di corse (velocita' diverse) invece che di salti.
if __name__=='__main__':
    D18=sys.argv[1]+'/legata'; os.makedirs(D18,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D18+f'/legata.{e}')
    open(D18+'/legata.def','w').write(open(D+'/sonda.def').read().replace('sonda','legata'))
    c=open(D+'/sonda.cns').read().replace('type=ScreenBound\ntrigger1=1\nvalue=0','type=ScreenBound\ntrigger1=1\nvalue=1')
    c=re.sub(r'\[State 7000, vaib?\d+\]\ntype=PosSet\n.*\n.*\n.*\n','',c)
    # (velocita' di P1, velocita' di P2) verso destra, 60 fotogrammi di corsa e 20 fermi
    CORSE=[(-3,0),(-5,-3),(8,8),(0,2),(-12,-12),(5,17),(-2,3),(3,-2),(-10,0),(10,0),(-17,17),(17,-17)]
    for n,(a,b) in enumerate(CORSE):
        q=f'var(1)={n}' if n<len(CORSE)-1 else f'var(1)>={n}'
        for lato,v in ((1,a),(2,b)): c+=f'\n[State 7000, corsa]\ntype=PosAdd\ntrigger1=teamside={lato} && {q} && var(2)<60\nx={v}*facing\n'
    c=c.replace('type=ChangeState\ntrigger1=1\nvalue=7000','type=ChangeState\ntrigger1=roundstate=2\nvalue=7000') # si parte tutti e due dallo stesso punto
    open(D18+'/legata.cns','w').write(c)
    # variante "legatc": le stesse corse fatte con la velocita' invece che con PosAdd
    D19=sys.argv[1]+'/legatc'; os.makedirs(D19,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D19+f'/legatc.{e}')
    open(D19+'/legatc.def','w').write(open(D+'/sonda.def').read().replace('sonda','legatc'))
    c=re.sub(r'type=PosAdd\n(trigger1=teamside=\d && .*?) && var\(2\)<60\nx=(.*)\*facing',r'type=VelSet\n\1\nx=ifelse(var(2)<60,\2*facing,0)',c)
    open(D19+'/legatc.cns','w').write(c)
# Diciannovesima sonda, "ripeti": P1 ripete una pausa breve ogni pochi fotogrammi (come Spartan). Dopo 60 fotogrammi suoi si legge
# quanti ne ha vissuti P2 (ripeti) e quanti ne segna gametime (ripetg): 20 + valore.
RIPETI=[('Pause',2,2,3),('Pause',2,2,4),('Pause',5,5,6),('Pause',1,1,2),('Pause',10,10,60),('SuperPause',2,2,3),('Pause',2,0,3),('Pause',5,2,6),('SuperPause',5,5,6),('Null',0,0,1)]
if __name__=='__main__':
  for nome,misura in (('ripeti','(enemynear,var(20))'),('ripetg','gametime-var(3)')):
    D20=sys.argv[1]+'/'+nome; os.makedirs(D20,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D20+f'/{nome}.{e}')
    open(D20+f'/{nome}.def','w').write(open(D+'/sonda.def').read().replace('sonda',nome))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=30 && var(1)<10
value=7010+var(1)
'''
    for k,(tipo,durata,mossa,ogni) in enumerate(RIPETI):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=I
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, inizio]
type=VarSet
trigger1=time=0
v=3
value=gametime
[State {7010+k}, misura]
type=VarSet
trigger1=time=60
v={10+k}
value={misura}
[State {7010+k}, avanti]
type=VarSet
trigger1=time=60
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=60
value=7000
[State {7010+k}, pausa]
type={tipo}
trigger1=time%{ogni}=0
time={durata}
movetime={mossa}
'''+('anim=-1\ndarken=0\n' if tipo=='SuperPause' else '')
    c+='''[Statedef -2]
[State -2, conta]
type=VarAdd
trigger1=teamside=2 && enemynear,stateno>=7010
v=20
value=1
[State -2, azzera]
type=VarSet
trigger1=teamside=2 && enemynear,stateno<7010
v=20
value=0
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D20+f'/{nome}.cns','w').write(c)
# Ventesima sonda, "legame": TargetBind e BindToRoot mentre chi e' legato sta fermo per una pausa e P1 si muove.
# Righe: 0 = distanza dopo 20 passi in pausa (30 = lo segue); 1 = legame da 10 scaduto durante la pausa? (50 = si'); 2 = come 0 ma aiutante;
# 3 = legame da 1 rinnovato fino all'ultimo, poi P1 si allontana in pausa.
if __name__=='__main__':
    D21=sys.argv[1]+'/legame'; os.makedirs(D21,exist_ok=True)
    for e in ['sff','snd','air','cmd']: shutil.copy(D+f'/sonda.{e}',D21+f'/legame.{e}')
    a=open(D21+'/legame.air').read(); open(D21+'/legame.air','w').write(a+'\n[Begin Action 7002]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\nClsn1: 1\n Clsn1[0] = -60,-60,60,0\n0,0,0,0,-1\n')
    open(D21+'/legame.def','w').write(open(D+'/sonda.def').read().replace('sonda','legame'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<20
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<4
value=7010+var(1)
[Statedef 7100]
type=S
movetype=H
physics=N
anim=0
velset=0,0
[State 7100, fuori]
type=SelfState
trigger1=enemynear,stateno=7000
value=7000
[Statedef 7200]
type=S
movetype=I
physics=N
anim=0
velset=0,0
[State 7200, lega]
type=BindToRoot
trigger1=time=1
time=100
pos=30,0
[State 7200, via]
type=DestroySelf
trigger1=root,stateno=7000
'''
    prove=[('time=5',60,'time>=6 && time<26',26,-2),('time=5',10,'time>=40 && time<60',60,-1),(None,0,'time>=6 && time<26',26,-2),('time<=6',1,'time>=7 && time<27',27,-2)]
    for k,(quando,durata,corre,misura,passo) in enumerate(prove):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=7002
ctrl=0
velset=0,0
'''+(f'''[State {7010+k}, colpo]
type=HitDef
trigger1=time=0
attr=S,NA
hitflag=MAF
damage=1,0
pausetime=0,0
p2stateno=7100
[State {7010+k}, lega]
type=TargetBind
trigger1={quando} && numtarget
time={durata}
pos=30,0
''' if quando else f'''[State {7010+k}, aiuto]
type=Helper
trigger1=time=0
stateno=7200
id=1
pos=30,0
''')+f'''[State {7010+k}, pausa]
type=Pause
trigger1=time=6
time=30
movetime=30
[State {7010+k}, corre]
type=PosAdd
trigger1={corre}
x={passo}
[State {7010+k}, misura]
type=VarSet
trigger1=time={misura}
v={10+k}
value=floor({'p2dist x' if quando else 'helper(1),pos x-pos x'}+0.5)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=80
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=80
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=!ishelper && teamside=1 && var(1)>{n}') for n in range(4))
    open(D21+'/legame.cns','w').write(c)
# Ventunesima sonda, "mosso": quanto vale movehit nei fotogrammi dopo il colpo, e se un nuovo HitDef che manca il bersaglio lo azzera.
# (pausetime, fotogramma dell'eventuale secondo HitDef a vuoto, fotogramma della lettura). Righe: 20 + 5 * movehit.
MOSSO=[(0,0,1),(0,0,2),(0,0,6),(5,0,3),(5,0,12),(0,3,4),(0,3,8),(1,0,8),(0,-1,8),(0,-2,8)]
if __name__=='__main__':
    D22=sys.argv[1]+'/mosso'; os.makedirs(D22,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D22+f'/mosso.{e}')
    shutil.copy(sys.argv[1]+'/legame/legame.air',D22+'/mosso.air')
    open(D22+'/mosso.def','w').write(open(D+'/sonda.def').read().replace('sonda','mosso'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<20
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
[Statedef 7100]
type=S
movetype=H
physics=N
anim=0
velset=0,0
[State 7100, fuori]
type=SelfState
trigger1=enemynear,stateno=7000
value=7000
'''
    for k,(pausa,vuoto,leggi) in enumerate(MOSSO):
        # vuoto > 0: secondo HitDef a vuoto; -1: il colpo si ripete ogni 3 fotogrammi fino al 6; -2: HitDef sempre acceso
        quando={-1:'time%3=0 && time<=6',-2:'time<=6'}.get(vuoto,'time=0')
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=7002
ctrl=0
velset=0,0
[State {7010+k}, colpo]
type=HitDef
trigger1={quando}
attr=S,NA
hitflag=MAF
damage=1,0
pausetime={pausa},{pausa}
p2stateno=7100
'''+(f'''[State {7010+k}, a vuoto]
type=HitDef
trigger1=time={vuoto}
attr=S,NA
hitflag=A
damage=1,0
pausetime=0,0
''' if vuoto>0 else '')+f'''[State {7010+k}, misura]
type=VarSet
trigger1=time={leggi}
v={10+k}
value=movehit
[State {7010+k}, avanti]
type=VarSet
trigger1=time=40
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=40
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
'''+''.join(punto(n+1,40+14*n,f'20+5*var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D22+'/mosso.cns','w').write(c)
# Ventiduesima sonda, "scossa": quota di P2 dopo un colpo che lo alza, con pausetime 0,N, e dopo colpi ripetuti ogni 3 fotogrammi (Jabu).
# (scossa, fotogramma della lettura, colpi ripetuti). Righe: 20 + 2 * altezza.
SCOSSA=[(0,6,0),(1,6,0),(2,6,0),(5,10,0),(0,14,1),(1,14,1),(2,14,1),(1,4,1),(1,5,1),(1,6,1)]
if __name__=='__main__':
    D23=sys.argv[1]+'/scossa'; os.makedirs(D23,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D23+f'/scossa.{e}')
    shutil.copy(sys.argv[1]+'/legame/legame.air',D23+'/scossa.air')
    open(D23+'/scossa.def','w').write(open(D+'/sonda.def').read().replace('sonda','scossa'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k,(pausa,leggi,ripeti) in enumerate(SCOSSA):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=7002
ctrl=0
velset=0,0
[State {7010+k}, colpo]
type=HitDef
trigger1={'time%3=0 && time<=12' if ripeti else 'time=0'}
attr=S,HA
hitflag=MAF
animtype=Hard
damage=1,0
pausetime=0,{pausa}
ground.type=High
ground.hittime=20
ground.velocity=0,-5
air.velocity=0,-3
fall=1
[State {7010+k}, misura]
type=VarSet
trigger1=time={leggi}
v={10+k}
value=floor(-2*p2dist y+0.5)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=100
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=160
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, su]
type=SelfState
trigger1=teamside=2 && stateno!=7000 && enemynear,stateno=7000 && enemynear,time=5
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D23+'/scossa.cns','w').write(c)
# Ventitreesima sonda, "lampo": colore di un quadrato (200,100,50) fotogramma per fotogramma sotto PalFX. Va filmata.
# Un quadratino magenta segna il primo fotogramma di ogni prova; ogni prova dura 80 fotogrammi.
LAMPO=['time=60\nsinadd=50,50,50,20','time=60\nsinadd=50,50,50,-20','time=60\ncolor=0','time=60\ncolor=128','time=60\nadd=50,50,50\nmul=128,128,128','time=60\ninvertall=1\nadd=30,30,30\nmul=128,256,256',
 'time=60\ninvertall=1\ncolor=0','time=60\nsinadd=50,50,50,0','time=60\nsinadd=50,50,50,10\ncolor=1\nmul=195,225,256\nadd=82,31,184']
if __name__=='__main__':
    D24=sys.argv[1]+'/lampo'; os.makedirs(D24,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D24+f'/lampo.{e}')
    # il lottatore stesso e' il quadrato
    a=open(D+'/sonda.air').read().replace('\n0,0,0,0,-1\n','\n2,0,0,0,-1\n')
    open(D24+'/lampo.air','w').write(a+'\n[Begin Action 7003]\n2,2,0,0,-1\n')
    open(D24+'/lampo.def','w').write(open(D+'/sonda.def').read().replace('sonda','lampo'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<20
x=ifelse(teamside=1,-40,40)
y=-40
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60
value=7010
'''
    for k,p in enumerate(LAMPO):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=I
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, lampo]
type=PalFX
trigger1=time=0
{p}
[State {7010+k}, segno]
type=Explod
trigger1=time=0
anim=7001
space=screen
postype=left
pos={40+20*k},40
bindtime=1
removetime=40
sprpriority=5
ontop=1
ownpal=1
[State {7010+k}, segno che eredita]
type=Explod
trigger1=time=0
anim=7003
space=screen
postype=left
pos={40+20*k},60
bindtime=1
removetime=40
sprpriority=5
ontop=1
[State {7010+k}, fine]
type=ChangeState
trigger1=time=79
value={7010+k+1 if k+1<len(LAMPO) else 7000}
'''
    open(D24+'/lampo.cns','w').write(c)
# Ventiquattresima sonda, "spinge": con quali riquadri due lottatori sovrapposti (distanza 10) si spingono, e se lo fanno nella pausa del colpo.
# (animazione di P1: 7010 nessun riquadro, 7011 solo Clsn1, 7012 solo Clsn2; colpisce; PlayerPush=0 fino al fotogramma; lettura).
# Righe: 20 + 3 * distanza.
SPINGE=[(7012,0,0,1),(7012,0,0,8),(7010,0,0,8),(7011,0,0,8),(7011,1,0,4),(7011,1,0,14),(7011,1,30,4),(7011,1,30,14),(7012,0,30,8),(7010,0,4,8)]
if __name__=='__main__':
    D25=sys.argv[1]+'/spinge'; os.makedirs(D25,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D25+f'/spinge.{e}')
    open(D25+'/spinge.air','w').write(open(D+'/sonda.air').read()+'\n[Begin Action 7010]\n0,0,0,0,-1\n\n[Begin Action 7011]\nClsn1: 1\n Clsn1[0] = -10,-60,30,0\n0,0,0,0,-1\n\n[Begin Action 7012]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,-1\n')
    open(D25+'/spinge.def','w').write(open(D+'/sonda.def').read().replace('sonda','spinge'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<60
x=ifelse(teamside=1,-5,5)
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k,(anim,colpo,senza,leggi) in enumerate(SPINGE):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim={anim}
ctrl=0
velset=0,0
'''+(f'''[State {7010+k}, colpo]
type=HitDef
trigger1=time=0
attr=S,HA
hitflag=MAF
damage=1,0
pausetime=10,10
ground.type=High
ground.hittime=20
ground.velocity=0,0
''' if colpo else '')+f'''[State {7010+k}, niente spinta]
type=PlayerPush
trigger1=time<{senza}
value=0
[State {7010+k}, misura]
type=VarSet
trigger1=1
trigger1=var(2)>={leggi} && var(3)=0
ignorehitpause=1
v={10+k}
value=floor(3*p2dist x+0.5)
[State {7010+k}, misurato]
type=VarSet
trigger1=var(2)>={leggi}
ignorehitpause=1
v=3
value=1
[State {7010+k}, conta]
type=VarAdd
trigger1=1
ignorehitpause=1
v=2
value=1
[State {7010+k}, avanti]
type=VarSet
trigger1=time=60
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=60
value=7000
'''
    c+='''[Statedef -2]
[State -2, azzera2]
type=VarSet
trigger1=stateno=7000
v=2
value=0
[State -2, azzera3]
type=VarSet
trigger1=stateno=7000
v=3
value=0
[State -2, spinta]
type=PlayerPush
trigger1=stateno=7000 && teamside=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && enemynear,stateno=7000 && enemynear,time=5
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    # attack.width scritto apposta diverso: si vede se conta durante gli attacchi (tutte le prove hanno movetype A)
    import re
    c=re.sub(r'(?im)^attack\.width.*\n','',c); c=re.sub(r'(?im)^\[size\]\n','[Size]\nattack.width=4,4\n',c)
    open(D25+'/spinge.cns','w').write(c)
# Venticinquesima sonda, "specchio": le opzioni H e V di un'animazione rovesciano anche i riquadri Clsn?
# (riquadro Clsn1 di P1, opzione, Clsn2 di P2 col suo riquadro spostato in dentro o in fuori, opzione di P2). Riga 80 se colpisce, 20 se no.
SPECCHIO=[('0,-60,60,0','','-10,-60,10,0',''),('0,-60,60,0','H','-10,-60,10,0',''),('-60,-60,0,0','','-10,-60,10,0',''),('-60,-60,0,0','H','-10,-60,10,0',''),
 ('0,-60,60,-10','V','-10,-60,10,-10',''),('0,10,60,60','V','-10,-60,10,-10',''),('0,-60,25,0','','0,-60,30,0',''),('0,-60,25,0','','0,-60,30,0','H'),('0,-60,25,0','','-30,-60,0,0','H'),('-60,-60,0,0','HV','-10,20,10,60','')]
if __name__=='__main__':
    D26=sys.argv[1]+'/specchio'; os.makedirs(D26,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D26+f'/specchio.{e}')
    a=open(D+'/sonda.air').read()
    for k,(r1,o1,r2,o2) in enumerate(SPECCHIO):
        a+=f'\n[Begin Action {7100+k}]\nClsn1: 1\n Clsn1[0] = {r1}\n0,0,0,0,-1,{o1}\n\n[Begin Action {7200+k}]\nClsn2: 1\n Clsn2[0] = {r2}\n0,0,0,0,-1,{o2}\n'
    open(D26+'/specchio.air','w').write(a)
    open(D26+'/specchio.def','w').write(open(D+'/sonda.def').read().replace('sonda','specchio'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, bersaglio]
type=ChangeAnim
triggerall=teamside=2 && anim=0
trigger1=(enemynear,stateno)>=7010
value=7200+(enemynear,var(1))
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k in range(10):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, posa]
type=ChangeAnim
trigger1=time=5
value={7100+k}
[State {7010+k}, colpo]
type=HitDef
trigger1=time=5
attr=S,HA
hitflag=MAFD
damage=1,0
pausetime=0,0
ground.hittime=5
[State {7010+k}, misura]
type=VarSet
trigger1=time=15
v={10+k}
value=60*(movehit>0)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=30
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=30
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && enemynear,stateno=7000 && enemynear,time=5
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D26+'/specchio.cns','w').write(c)
# Ventiseiesima sonda, "verso": chi e' colpito si gira da solo? e da che parte viene spinto?
# (P2 gia' di spalle, p2facing, in aria). Riga = 20 + 40 se dopo il colpo P2 guarda a destra + 20 se spinto a destra, 10 se fermo.
VERSO=[(0,0,0),(1,0,0),(0,1,0),(1,1,0),(0,-1,0),(1,-1,0),(0,0,1),(1,0,1),(0,-1,1),(1,1,1)]
if __name__=='__main__':
    D27=sys.argv[1]+'/verso'; os.makedirs(D27,exist_ok=True)
    for e in ['sff','snd','cmd','air']: shutil.copy(D+f'/sonda.{e}',D27+f'/verso.{e}')
    open(D27+'/verso.def','w').write(open(D+'/sonda.def').read().replace('sonda','verso'))
    spalle=' || '.join(f'(enemynear,stateno)={7010+k}' for k,v in enumerate(VERSO) if v[0])
    aria=' || '.join(f'(enemynear,stateno)={7010+k}' for k,v in enumerate(VERSO) if v[2])
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+f'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, dritto]
type=Turn
triggerall=teamside=2 && facing=1
trigger1=(enemynear,stateno)=7000 && (enemynear,time)=30
[State 7000, spalle]
type=Turn
triggerall=teamside=2 && facing=-1 && (enemynear,time)=3
trigger1={spalle}
[State 7000, aria]
type=StateTypeSet
triggerall=teamside=2
trigger1={aria}
statetype=A
[State 7000, su]
type=PosSet
triggerall=teamside=2
trigger1={aria}
y=-60
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k,(s,v,a) in enumerate(VERSO):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=0
ctrl=0
velset=0,0
[State {7010+k}, posa]
type=ChangeAnim
trigger1=time=5
value=7100
[State {7010+k}, prima]
type=VarSet
trigger1=time=5
fv=5
value=enemynear,pos x
[State {7010+k}, colpo]
type=HitDef
trigger1=time=5
attr=S,HA
hitflag=MAFD
damage=1,0
pausetime=0,0
ground.hittime=12
ground.slidetime=12
ground.velocity=-4
air.velocity=-4,-2
p2facing={v}
[State {7010+k}, misura]
type=VarSet
trigger1=time=13
v={10+k}
value=ifelse((enemynear,facing)=1,40,0)+ifelse((enemynear,pos x)-fvar(5)>3,20,ifelse((enemynear,pos x)-fvar(5)<-3,0,10))+0*(movehit)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=30
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=30
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && (enemynear,stateno)=7000 && (enemynear,time)=20
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    # il riquadro d'attacco sta gia' nella sonda "specchio": qui se ne aggiunge uno largo
    open(D27+'/verso.air','a').write('\n[Begin Action 7100]\nClsn1: 1\n Clsn1[0] = -80,-120,80,20\n0,0,0,0,-1\n')
    open(D27+'/verso.cns','w').write(c)
# Ventisettesima sonda, "attesa": quanti fotogrammi sta fermo chi colpisce? (pausetime di P1, secondo colpo di fila, colpo da un proiettile no).
# Riga = 20 + 5 * (gametime fra time=5 e time=6), oppure fra time=12 e time=13 per il secondo colpo.
ATTESA=[(0,0),(1,0),(2,0),(3,0),(5,0),(10,0),(1,1),(3,1),(5,1),(10,1)]
if __name__=='__main__':
    D28=sys.argv[1]+'/attesa'; os.makedirs(D28,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D28+f'/attesa.{e}')
    shutil.copy(D27+'/verso.air',D28+'/attesa.air')
    open(D28+'/attesa.def','w').write(open(D+'/sonda.def').read().replace('sonda','attesa'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    for k,(pt,due) in enumerate(ATTESA):
        t=12 if due else 5
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=7100
ctrl=0
velset=0,0
[State {7010+k}, colpo]
type=HitDef
trigger1=time=5
{'trigger2=time=12' if due else ''}
attr=S,HA
hitflag=MAFD
damage=1,0
pausetime={pt},5
ground.hittime=12
[State {7010+k}, prima]
type=VarSet
trigger1=time={t}
v=2
value=gametime
[State {7010+k}, dopo]
type=VarSet
trigger1=time={t+1}
v={10+k}
value=5*(gametime-var(2))
[State {7010+k}, avanti]
type=VarSet
trigger1=time=40
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=40
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && (enemynear,stateno)=7000 && (enemynear,time)=20
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D28+'/attesa.cns','w').write(c)
# Ventottesima sonda, "corta": che cosa accorcia di un fotogramma il fermo di chi colpisce? Una condizione per riga, pausetime 3,5.
CORTA=['base','cade','ignora','fisica','aiuta','p1stato','elemento','colori','colpofile','cadeterra']
if __name__=='__main__':
    D29=sys.argv[1]+'/corta'; os.makedirs(D29,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D29+f'/corta.{e}')
    open(D29+'/corta.air','w').write(open(D27+'/verso.air').read()+'\n[Begin Action 7101]\nClsn1: 1\n Clsn1[0] = -80,-120,80,20\n0,0,0,0,12\nClsn1: 1\n Clsn1[0] = -80,-120,80,20\n0,0,0,0,-1\n')
    open(D29+'/corta.def','w').write(open(D+'/sonda.def').read().replace('sonda','corta'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+f'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, aria]
type=StateTypeSet
triggerall=teamside=2
trigger1=(enemynear,stateno)={7010+CORTA.index('cade')}
statetype=A
[State 7000, su]
type=PosSet
triggerall=teamside=2
trigger1=(enemynear,stateno)={7010+CORTA.index('cade')}
y=-90
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
[Statedef 7050]
type=S
movetype=I
physics=N
anim=0
[State 7050, via]
type=DestroySelf
trigger1=time=40
'''
    for k,q in enumerate(CORTA):
        base=7010+k; st=base
        c+=f'''[Statedef {base}]
type=S
movetype=A
physics={'S' if q=='fisica' else 'N'}
anim={7101 if q=='elemento' else 7100}
ctrl=0
velset=0,0
'''
        if q=='p1stato':
            st=7040
            c+=f'''[State {base}, entra]
type=HitDef
trigger1=time=1
attr=S,HA
hitflag=MAFD
damage=0
pausetime=0,0
p1stateno=7040
ground.hittime=12
[Statedef 7040]
type=S
movetype=A
physics=N
anim=7100
ctrl=0
velset=0,0
'''
        if q in ('cade','cadeterra'): c+=f'''[State {st}, prepara]
type=HitDef
trigger1=time=3
attr=S,HA
hitflag=MAFD
damage=0
pausetime=0,0
fall=1
air.fall=1
ground.velocity=0,0
air.velocity=0,0
'''
        if q=='ignora': c+=f'''[State {st}, ignora]
type=VarSet
trigger1=time=30
ignorehitpause=1
v=30
value=1
'''
        if q=='aiuta': c+=f'''[State {st}, aiuta]
type=Helper
trigger1=time=0
id=7050
stateno=7050
pos=0,0
'''
        if q=='colori': c+=f'''[State {st}, lampo]
type=PalFX
trigger1=time=0
time=30
add=40,40,40
[State {st}, sfondo]
type=EnvColor
trigger1=time=12
value=255,255,255
time=3
under=1
'''
        c+=f'''[State {st}, colpo]
type=HitDef
trigger1={'animelem=2' if q=='elemento' else 'time=12'}
attr=S,HA
hitflag=MAFD
damage={'8,2' if q=='colpofile' else '1,0'}
pausetime=3,5
'''+('''guardflag=MA
animtype=light
ground.type=High
sparkxy=-10,-58
ground.slidetime=9
ground.hittime=9
ground.velocity=0
''' if q=='colpofile' else 'ground.hittime=12\n')+f'''[State {st}, prima]
type=VarSet
trigger1=time=12
v=2
value=gametime
[State {st}, dopo]
type=VarSet
trigger1=time=13
v={10+k}
value=5*(gametime-var(2))
[State {st}, avanti]
type=VarSet
trigger1=time=40
v=1
value={k+1}
[State {st}, fine]
type=ChangeState
trigger1=time=40
value=7000
'''
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && (enemynear,stateno)=7000 && (enemynear,time)=20
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && ishelper=0 && var(1)>{n}') for n in range(10))
    open(D29+'/corta.cns','w').write(c)
# Le sonde "attesav" e "versov" sono le stesse di "attesa" e "verso", ma con un personaggio dichiarato per il MUGEN vecchio
# (mugenversion 2002): MUGEN 1.1 tiene alcune regole diverse per loro.
if __name__=='__main__':
    import re
    for n in ['attesa','scossa','verso']:
        da=sys.argv[1]+'/'+n; a=da+'v'
        if not os.path.isdir(da): continue
        os.makedirs(a,exist_ok=True)
        for e in ['sff','snd','cmd','air','cns']: shutil.copy(da+f'/{n}.{e}',a+f'/{n}v.{e}')
        d=re.sub(r'(?im)^mugenversion.*$','mugenversion=04,14,2002',open(da+f'/{n}.def').read()).replace(n,n+'v')
        assert '2002' in d
        open(a+f'/{n}v.def','w').write(d)
# Ventinovesima sonda, "scorre": che cosa continua a scorrere per il colpito durante la scossa (pausetime 0,20)? Lettura 11 fotogrammi dopo il
# colpo (50 per le ultime tre). Righe: tempo di stato, strada con velset 2, strada con PosAdd, tempo d'animazione, velocita' con l'attrito (physics S),
# velocita' con VelAdd, gravita', istante di hitshakeover, istante di hitover, strada totale dopo 25 fotogrammi.
SCORRE=[('','4*(enemynear,time)',11),('velset=2,0','2*abs((enemynear,pos x)-20)',11),('posadd','4*abs((enemynear,pos x)-20)',11),('','4*(enemynear,animelemtime(1))',11),
 ('physics=S','10*abs(enemynear,vel x)',11),('veladd','8*abs(enemynear,vel x)',11),('physics=A','8*(enemynear,vel y)',11),('scossa','2*(enemynear,var(21))',50),('finita','1.5*(enemynear,var(22))',50),('velset=2,0','2*abs((enemynear,pos x)-20)',25)]
if __name__=='__main__':
    D30=sys.argv[1]+'/scorre'; os.makedirs(D30,exist_ok=True)
    for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D30+f'/scorre.{e}')
    shutil.copy(D27+'/verso.air',D30+'/scorre.air')
    open(D30+'/scorre.def','w').write(open(D+'/sonda.def').read().replace('sonda','scorre'))
    c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+'''[Statedef 7000]
type=S
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<30
x=ifelse(teamside=1,-20,20)
y=0
[State 7000, zero]
type=VarRangeSet
trigger1=time=0
first=20
last=25
value=0
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=60 && var(1)<10
value=7010+var(1)
'''
    # la gravita' si prova in aria, altrimenti il pavimento la nasconde
    c=c.replace('[State 7000, zero]',f'''[State 7000, su]
type=PosSet
trigger1=teamside=2 && (enemynear,stateno)={7010+6}
y=-100
[State 7000, zero]''')
    for k,(cosa,misura,quando) in enumerate(SCORRE):
        c+=f'''[Statedef {7010+k}]
type=S
movetype=A
physics=N
anim=7100
ctrl=0
velset=0,0
[State {7010+k}, colpo]
type=HitDef
trigger1=time=5
attr=S,HA
hitflag=MAFD
damage=1,0
pausetime=0,20
ground.hittime=12
ground.velocity=-1
p2stateno={7030+k}
[State {7010+k}, misura]
type=VarSet
trigger1=time={5+quando}
v={10+k}
value=floor({misura}+0.5)
[State {7010+k}, avanti]
type=VarSet
trigger1=time=60
v=1
value={k+1}
[State {7010+k}, fine]
type=ChangeState
trigger1=time=60
value=7000
[Statedef {7030+k}]
type=S
movetype=H
physics={cosa[-1] if cosa.startswith('physics') else 'N'}
anim=0
ctrl=0
velset={'2,0' if cosa=='velset=2,0' else '5,0' if cosa=='physics=S' else '0,0'}
[State {7030+k}, conta]
type=VarAdd
trigger1=1
v=20
value=1
[State {7030+k}, scossa]
type=VarSet
trigger1=hitshakeover && var(21)=0
v=21
value=time
[State {7030+k}, finita]
type=VarSet
trigger1=hitover && var(22)=0
v=22
value=time
'''+(f'''[State {7030+k}, piu]
type={cosa}
trigger1=1
x={'-1' if cosa=='posadd' else '.5'}
''' if cosa in ('posadd','veladd') else '')
    c+='''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, torna]
type=SelfState
trigger1=teamside=2 && (enemynear,stateno)=7000 && (enemynear,time)=5
value=7000
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && var(1)>{n}') for n in range(10))
    open(D30+'/scorre.cns','w').write(c)
# Trentesima sonda, "volo0".."volo9": con che velocita' vola chi muore per un colpo (una lotta per caso: velocita' x, velocita' y, in aria).
# Righe: 0 = 20 + 10*|vel x| in volo, 1 = 20 + 10*|vel y| massima verso l'alto, 2 = 60 se un HitDef dato 25 fotogrammi dopo il K.O. colpisce,
# 3 = 60 se colpisce un Projectile lanciato dopo il K.O., 4 = 60 se il Projectile era gia' in campo prima del K.O.
VOLO=[(-1,0,0),(-3,0,0),(-6,0,0),(0,0,0),(-1,-3,0),(-1,0,1),(-4,-8,0),(-2,-5,1),(-10,0,0),(2,0,0)]
# Dal 10 in poi: stessa cosa con pausa 0,15 (quarto numero) e velocita' x moltiplicata per 25 invece che per 10.
VOLO=[v+(0,) for v in VOLO]+[(-1,0,0,15),(-3,0,0,15),(-1,-3,0,15),(-2,-8,0,15),(-1,0,1,15),(0,0,0,15),(-3,-5,0,15),(1,0,0,15),(-6,0,0,15),(-3,-2,1,15)]
# Dal 20: anche quando si misura la x (fotogrammi dopo il colpo) e se il colpo fa cadere.
VOLO=[v+(15,1) for v in VOLO]+[(-6,0,0,0,3,1),(-6,0,0,0,8,1),(-6,0,0,0,30,1),(-6,-1,0,0,3,1),(-6,-2,0,0,3,1),(-6,-3,0,0,3,1),(-6,-1,1,0,3,1),(-6,-2,1,0,3,1),(-6,0,0,0,3,0),(-6,-5,0,0,3,1)]
if __name__=='__main__':
    for k,(vx,vy,aria,pausa,quando,cade) in enumerate(VOLO):
        nome=f'volo{k}'; D31=sys.argv[1]+'/'+nome; os.makedirs(D31,exist_ok=True)
        for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D31+f'/{nome}.{e}')
        a=open(D27+'/verso.air').read(); open(D31+f'/{nome}.air','w').write(a+'\n[Begin Action 7102]\nClsn1: 1\n Clsn1[0] = -200,-200,200,60\n0,0,0,0,-1\n')
        open(D31+f'/{nome}.def','w').write(open(D+'/sonda.def').read().replace('sonda',nome))
        c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]+f'''[Statedef 7000]
type={'A' if aria else 'S'}
movetype=I
physics=N
anim=0
velset=0,0
ctrl=0
[State 7000, posto]
type=PosSet
trigger1=time<200
x=ifelse(teamside=1,-20,20)
y={-60 if aria else 0}
[State 7000, via]
type=ChangeState
trigger1=teamside=1 && time=200
value=7010
[Statedef 7010]
type=S
movetype=A
physics=N
anim=7102
ctrl=0
velset=0,0
[State 7010, prima]
type=Projectile
trigger1=time=1 && {k}=9
projid=5
projanim=7102
projhits=99
projmisstime=60
projremovetime=300
damage=0
hitflag=MAFD
attr=S,SP
pausetime=0,0
air.velocity=0,-2
ground.velocity=0,-2
[State 7010, uccide]
type=HitDef
trigger1=time=5
attr=S,HA
hitflag=MAFD
damage=2000
pausetime=0,{pausa}
ground.hittime=12
ground.velocity={vx},{vy}
air.velocity={vx},{vy}
fall={cade}
[State 7010, dopo]
type=HitDef
trigger1={k}=0 && time=45
attr=S,HA
hitflag=MAFD
damage=1
pausetime=0,0
air.velocity=0,-2
[State 7010, segna]
type=VarSet
trigger1=time=48 && {k}=0
v=12
value=60*(movehit>0)
[State 7010, lancia]
type=Projectile
trigger1={k}=1 && time=45
projid=6
projanim=7102
projhits=1
projremovetime=20
damage=1
hitflag=MAFD
attr=S,SP
pausetime=0,0
air.velocity=0,-2
[State 7010, segna]
type=VarSet
trigger1=time=48 && {k}=1
v=13
value=60*(projhittime(6)>=0)
[State 7010, segna]
type=VarSet
trigger1=time=100 && {k}=9
v=14
value=60*(projhittime(5)>=0 && projhittime(5)<60)
[State 7010, orizzontale]
type=VarSet
trigger1=time={5+quando+pausa}
v=10
value=floor({25 if pausa else 10}*abs(enemynear,vel x)+.5)
[State 7010, verticale]
type=VarSet
trigger1=time>=6 && time<={40+pausa} && floor(-10*(enemynear,vel y)+.5)>var(11)
v=11
value=floor(-10*(enemynear,vel y)+.5)
[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
'''+''.join(punto(n+1,40+14*n,f'20+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>101') for n in range(5))
        open(D31+f'/{nome}.cns','w').write(c)

# Trentunesima sonda, "serie0".."serie4": come volo0 con velocita' -6,0, ma le cinque righe sono la stessa misura presa 1, 2, 4, 7 e 11 fotogrammi dopo il colpo:
# 0 = 20+10*vel x, 1 = 20-10*vel y, 2 = stato-4990, 3 = 20+tempo*4, 4 = 20+spostamento x/2 rispetto al colpo
SERIE=['20+floor(10*abs(enemynear,vel x)+.5)','20+floor(-10*(enemynear,vel y)+.5)','(enemynear,stateno)-4990','20+4*(enemynear,time)','20+floor((abs(p2dist x)-40)/2)']
if __name__=='__main__':
    for k,m in enumerate(SERIE):
        nome=f'serie{k}'; D32=sys.argv[1]+'/'+nome; os.makedirs(D32,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo20/volo20.{e}','rb').read()
            if e=='def': b=b.replace(b'volo20',nome.encode())
            if e=='cns':
                b=b.decode(); i=b.index('[State 7010, orizzontale]'); j=b.index('[Statedef -2]')
                b=(b[:i]+''.join(f'[State 7010, m]\ntype=VarSet\ntrigger1=time={5+q}\nv={10+n}\nvalue={m}-20\n' for n,q in enumerate((1,2,4,7,11)))+b[j:]).encode()
            open(D32+f'/{nome}.{e}','wb').write(b)
# Trentaduesima sonda, "scavalca0/1": larghezze da terra 40 davanti e 70 dietro, in aria 15 e 25. I due vengono messi vicini senza spinta,
# poi la spinta torna. Cinque casi per sonda: (x di P1, x di P2, verso di P1, verso di P2, tipo di P2).
# Righe pari: 20+distanza con segno (+110); righe dispari: 160 + spostamento di P1.
SCAVALCA=[[(0,-10,1,-1,'S'),(0,-10,1,1,'S'),(0,-10,-1,1,'S'),(0,10,-1,1,'S'),(0,10,1,1,'S')],[(200,130,1,-1,'S'),(200,130,-1,1,'S'),(0,-10,1,-1,'L'),(0,-10,1,-1,'A'),(200,200,1,-1,'S')]]
if __name__=='__main__':
    for k,casi in enumerate(SCAVALCA):
        nome=f'scavalca{k}'; D33=sys.argv[1]+'/'+nome; os.makedirs(D33,exist_ok=True)
        for e in ['sff','snd','cmd']: shutil.copy(D+f'/sonda.{e}',D33+f'/{nome}.{e}')
        shutil.copy(sys.argv[1]+'/spinge/spinge.air',D33+f'/{nome}.air')
        open(D33+f'/{nome}.def','w').write(open(D+'/sonda.def').read().replace('sonda',nome))
        c=open(D+'/sonda.cns').read(); c=c[:c.index('[Statedef 7000]')]
        for a,b in (('ground.back',70),('ground.front',40),('air.back',25),('air.front',15)): c=re.sub(re.escape(a)+r' *= *\d+',f'{a}={b}',c)
        c+='''[Statedef 7000]
type=S
movetype=I
physics=N
anim=7012
velset=0,0
ctrl=0
'''
        for n,(x1,x2,f1,f2,t2) in enumerate(casi):
            q=f'(time=[{60+50*n},{60+50*n+49}])'; r=f'(time=[{60+50*n},{60+50*n+34}])'
            c+=f'''[State 7000, tipo]
type=StateTypeSet
trigger1={q} && (teamside=2)
statetype={t2}
[State 7000, verso]
type=Turn
trigger1={r} && (facing!=ifelse(teamside=1,{f1},{f2}))
[State 7000, posto]
type=PosSet
trigger1={r}
x=ifelse(teamside=1,{x1},{x2})
y=0
[State 7000, niente]
type=PlayerPush
trigger1={r}
value=0
[State 7000, m]
type=VarSet
trigger1=time={60+50*n+30}
v=40
value=0
[State 7000, prima]
type=VarSet
trigger1=time={60+50*n+34}
v=30
value=floor(pos x+.5)
[State 7000, distanza]
type=VarSet
trigger1=time={60+50*n+45}
v={10+2*n}
value=floor((enemynear,pos x)-pos x+.5)
[State 7000, spostamento]
type=VarSet
trigger1=time={60+50*n+45}
v={11+2*n}
value=floor(pos x+.5)-var(30)
'''.replace('[State 7000, m]\ntype=VarSet\ntrigger1=time=%d\nv=40\nvalue=0\n'%(60+50*n+30),'')
        c+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && time>310') for n in range(10))
        open(D33+f'/{nome}.cns','w').write(c)
# Trentatreesima sonda, "corpi0/1": p2bodydist x con larghezze diverse davanti (40) e dietro (70), secondo i versi. Righe: 160 + valore/2.
CORPI=[(0,-100,1,-1,'S'),(0,-100,1,1,'S'),(0,-100,-1,1,'S'),(0,-100,-1,-1,'S'),(0,100,-1,1,'S'),(0,100,1,1,'S'),(0,100,-1,-1,'S'),(0,100,1,-1,'S'),(0,-100,-1,-1,'L'),(0,-100,-1,-1,'A')]
if __name__=='__main__':
    for k in (0,1):
        nome=f'corpi{k}'; D34=sys.argv[1]+'/'+nome; os.makedirs(D34,exist_ok=True)
        for e in ['sff','snd','cmd','air','def']:
            b=open(sys.argv[1]+f'/scavalca0/scavalca0.{e}','rb').read(); open(D34+f'/{nome}.{e}','wb').write(b.replace(b'scavalca0',nome.encode()) if e=='def' else b)
        c=open(sys.argv[1]+'/scavalca0/scavalca0.cns').read(); c=c[:c.index('[State 7000, tipo]')]
        for n,(x1,x2,f1,f2,t2) in enumerate(CORPI[5*k:5*k+5]):
            q=f'(time=[{60+50*n},{60+50*n+49}])'
            c+=f'''[State 7000, tipo]
type=StateTypeSet
trigger1={q} && (teamside=2)
statetype={t2}
[State 7000, verso]
type=Turn
trigger1={q} && (facing!=ifelse(teamside=1,{f1},{f2}))
[State 7000, posto]
type=PosSet
trigger1={q}
x=ifelse(teamside=1,{x1},{x2})
y=0
[State 7000, niente]
type=PlayerPush
trigger1={q}
value=0
[State 7000, corpo]
type=VarSet
trigger1=time={60+50*n+30}
v={10+2*n}
value=floor(p2bodydist x/2+.5)
[State 7000, assi]
type=VarSet
trigger1=time={60+50*n+30}
v={11+2*n}
value=floor(p2dist x/2+.5)
'''
        c+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && time>310') for n in range(10))
        open(D34+f'/{nome}.cns','w').write(c)
# Trentaquattresima sonda, "passa0/1": quando due lottatori sovrapposti (distanza 10) NON si spingono, secondo lo stato di P2 (tipo, movetype, altezza).
# (Uno Statedef senza nemmeno un [State] non viene caricato.) "passa1": P2 mandato nello stato 7100 di P1 da un colpo (tipo, movetype, altezza); un colpo per sonda, nella terza riga il controllo senza colpo.
PASSA=[('A','I',-20),('S','H',0),('A','H',-20),('L','H',0),('A','I',-50)]
if __name__=='__main__':
    base=open(sys.argv[1]+'/scavalca0/scavalca0.cns').read(); base=base[:base.index('[State 7000, tipo]')]
    for k in (0,1):
        nome=f'passa{k}'; D35=sys.argv[1]+'/'+nome; os.makedirs(D35,exist_ok=True)
        for e in ['sff','snd','cmd','air','def']:
            b=open(sys.argv[1]+f'/scavalca0/scavalca0.{e}','rb').read(); open(D35+f'/{nome}.{e}','wb').write(b.replace(b'scavalca0',nome.encode()) if e=='def' else b)
        c=base
        for n,(tipo,mossa,y) in enumerate(PASSA):
            q=f'(time=[{60+50*n},{60+50*n+49}])'; r=f'(time=[{60+50*n},{60+50*n+34}])'
            if k: # tutti i casi passano per un colpo con p2stateno
                c+=f'''[State 7000, colpo]
type=HitDef
trigger1=(teamside=1) && time={60+50*n+2}
attr=S,HA
hitflag=MAFD
damage=0
pausetime=0,0
p2stateno={7100+n}
[State 7000, tieni]
type=TargetBind
trigger1=(teamside=1) && (time=[{60+50*n+4},{60+50*n+34}])
time=1
pos=-10,{y}
[State 7000, libera]
type=TargetState
trigger1=(teamside=1) && time={60+50*n+48}
value=7110
'''
            c+=f'''[State 7000, tipo]
type=StateTypeSet
trigger1={q} && (teamside=2)
statetype={tipo}
movetype={mossa}
[State 7000, verso]
type=Turn
trigger1={r} && (facing!=ifelse(teamside=1,1,-1))
[State 7000, posto]
type=PosSet
trigger1={r}
x=ifelse(teamside=1,0,-10)
y=ifelse(teamside=1,0,{y})
[State 7000, niente]
type=PlayerPush
trigger1={r}
value=0
[State 7000, prima]
type=VarSet
trigger1=time={60+50*n+34}
v=30
value=floor(pos x+.5)
[State 7000, distanza]
type=VarSet
trigger1=time={60+50*n+45}
v={10+2*n}
value=floor((enemynear,pos x)-pos x+.5)
[State 7000, spostamento]
type=VarSet
trigger1=time={60+50*n+45}
v={11+2*n}
value=floor(pos x+.5)-var(30)
'''
        c+=''.join(f'''[Statedef {7100+n}]
type={t}
movetype={m}
physics=N
anim=7012
velset=0,0
ctrl=0
[State {7100+n}, niente]
type=Null
trigger1=1
''' for n,(t,m,y) in enumerate(PASSA))+'''[Statedef 7110]
type=S
movetype=I
physics=N
[State 7110, casa]
type=SelfState
trigger1=1
value=7120
[Statedef 7120]
type=S
movetype=I
physics=N
anim=7012
velset=0,0
[State 7120, niente]
type=Null
trigger1=1
'''
        if k: c=c.replace('anim=7012\nvelset=0,0\nctrl=0\n','anim=ifelse(teamside=1,7102,7012)\nvelset=0,0\nctrl=0\n',1)
        c+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && time>310') for n in range(10))
        open(D35+f'/{nome}.cns','w').write(c)
        a=open(D35+f'/{nome}.air').read()+'\n[Begin Action 7102]\nClsn1: 1\n Clsn1[0] = -200,-200,200,60\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,-1\n'
        open(D35+f'/{nome}.air','w').write(a)
# Trentacinquesima sonda, "bersaglio": quando chi colpisce perde il suo bersaglio (numtarget).
# Casi: (movetype di P1, ctrl di P1, movetype di P2, ctrl di P2). Righe: 160 + 40*numtarget dopo 20 fotogrammi; 7a riga in poi come da elenco.
BERSAGLIO=[('A',0,'H',0),('I',0,'H',0),('I',1,'H',0),('A',1,'H',0),('I',0,'I',0),('I',0,'A',0),('I',0,'H',1),('H',0,'H',0),('I',1,'I',1),('A',0,'I',0)]
if __name__=='__main__':
    nome='bersaglio'; D36=sys.argv[1]+'/'+nome; os.makedirs(D36,exist_ok=True)
    for e in ['sff','snd','cmd','air','def']:
        b=open(sys.argv[1]+f'/passa0/passa0.{e}','rb').read(); open(D36+f'/{nome}.{e}','wb').write(b.replace(b'passa0',nome.encode()) if e=='def' else b)
    c=open(sys.argv[1]+'/scavalca0/scavalca0.cns').read(); c=c[:c.index('[State 7000, tipo]')].replace('anim=7012','anim=ifelse(teamside=1,7102,7012)')
    for n,(m1,c1,m2,c2) in enumerate(BERSAGLIO):
        T=200+40*n
        c+=f'''[State 7000, colpo]
type=HitDef
trigger1=(teamside=1) && time={T}
attr=S,HA
hitflag=MAFD
damage=0
pausetime=0,0
p2stateno={7100+n}
[State 7000, tipo]
type=StateTypeSet
trigger1=(teamside=1) && (time=[{T+3},{T+30}])
movetype={m1}
[State 7000, ctrl]
type=CtrlSet
trigger1=(teamside=1) && (time=[{T+3},{T+30}])
value={c1}
[State 7000, fine]
type=CtrlSet
trigger1=(teamside=1) && time={T+31}
value=0
[State 7000, conta]
type=VarSet
trigger1=(teamside=1) && time={T+20}
v={10+n}
value=40*numtarget
'''
        c=c+''
    c+='''[State 7000, niente]
type=PlayerPush
trigger1=1
value=0
[State 7000, posto]
type=PosSet
trigger1=1
x=ifelse(teamside=1,0,30)
y=0
'''
    for n,(m1,c1,m2,c2) in enumerate(BERSAGLIO):
        c+=f'''[Statedef {7100+n}]
type=S
movetype={m2}
physics=N
anim=7012
velset=0,0
ctrl={c2}
[State {7100+n}, casa]
type=SelfState
trigger1=time=30
value=7120
'''
    c+='''[Statedef 7120]
type=S
movetype=I
physics=N
anim=7012
velset=0,0
ctrl=0
[State 7120, niente]
type=Null
trigger1=1
[Statedef -2]
'''+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && time>595') for n in range(10))
    open(D36+f'/{nome}.cns','w').write(c)
# Trentaseiesima sonda, "intocca": la spinta con NotHitBy/HitBy attivo e con distanze maggiori. Come "passa0" (P2 a distanza -10 da terra),
# casi: (controller, valore, chi lo usa, distanza)
INTOCCA=[('NotHitBy','SCA',2,-10),('NotHitBy','SCA,AA,AP,AT',2,-10),('NotHitBy','SCA',1,-10),('HitBy','SCA,NA',2,-10),('Null','',2,-19)]
if __name__=='__main__':
    nome='intocca'; D37=sys.argv[1]+'/'+nome; os.makedirs(D37,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/scavalca0/scavalca0.{e}','rb').read()
        if e=='def': b=b.replace(b'scavalca0',nome.encode())
        if e=='cns':
            b=b.decode(); i=b.index('[State 7000, tipo]'); j=b.index('[Statedef -2]'); m=''
            for n,(tipo,valore,chi,dist) in enumerate(INTOCCA):
                r=f'(time=[{60+50*n},{60+50*n+34}])'
                m+=f'''[State 7000, {tipo}]
type={tipo}
trigger1=(teamside={chi}) && (time=[{60+50*n},{60+50*n+49}])
'''+(f'value={valore}\ntime=1\n' if valore else '')+f'''[State 7000, verso]
type=Turn
trigger1={r} && (facing!=ifelse(teamside=1,1,-1))
[State 7000, posto]
type=PosSet
trigger1={r}
x=ifelse(teamside=1,0,{dist})
y=0
[State 7000, niente]
type=PlayerPush
trigger1={r}
value=0
[State 7000, prima]
type=VarSet
trigger1=time={60+50*n+34}
v=30
value=floor(pos x+.5)
[State 7000, distanza]
type=VarSet
trigger1=time={60+50*n+45}
v={10+2*n}
value=floor((enemynear,pos x)-pos x+.5)
[State 7000, spostamento]
type=VarSet
trigger1=time={60+50*n+45}
v={11+2*n}
value=floor(pos x+.5)-var(30)
'''
            b=(b[:i]+m+b[j:]).encode()
        open(D37+f'/{nome}.{e}','wb').write(b)
# Trentasettesima sonda, "alto0/1/2": size.height (60; in alto2 e' 20) decide se chi e' in alto viene spinto. Riquadri altissimi, distanza -10.
# Casi: (y di P1, y di P2)
ALTO=[[(0,-55),(0,-59),(0,-61),(-59,0),(-61,0)],[(-100,-155),(-100,-165),(-165,-100),(0,-60),(-60,0)],[(0,-15),(0,-25),(-15,0),(-25,0),(0,0)]]
if __name__=='__main__':
    for k,casi in enumerate(ALTO):
        nome=f'alto{k}'; D38=sys.argv[1]+'/'+nome; os.makedirs(D38,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/scavalca0/scavalca0.{e}','rb').read()
            if e=='def': b=b.replace(b'scavalca0',nome.encode())
            if e=='air': b=b.replace(b'-10,-60,10,0',b'-10,-300,10,300')
            if e=='cns':
                b=b.decode(); i=b.index('[State 7000, tipo]'); j=b.index('[Statedef -2]'); m=''
                for n,(y1,y2) in enumerate(casi):
                    r=f'(time=[{60+50*n},{60+50*n+34}])'
                    m+=f'''[State 7000, verso]
type=Turn
trigger1={r} && (facing!=ifelse(teamside=1,1,-1))
[State 7000, posto]
type=PosSet
trigger1={r}
x=ifelse(teamside=1,0,-10)
y=ifelse(teamside=1,{y1},{y2})
[State 7000, niente]
type=PlayerPush
trigger1={r}
value=0
[State 7000, prima]
type=VarSet
trigger1=time={60+50*n+34}
v=30
value=floor(pos x+.5)
[State 7000, distanza]
type=VarSet
trigger1=time={60+50*n+45}
v={10+2*n}
value=floor((enemynear,pos x)-pos x+.5)
[State 7000, spostamento]
type=VarSet
trigger1=time={60+50*n+45}
v={11+2*n}
value=floor(pos x+.5)-var(30)
'''
                b=b[:i]+m+b[j:]
                if k==2: b=re.sub(r'(?m)^height *= *\d+','height=20',b)
                b=b.encode()
            open(D38+f'/{nome}.{e}','wb').write(b)
# Trentottesima sonda, "vinto0": quanti fotogrammi dopo il colpo mortale diventano veri i segnali di vittoria. Righe: 20 + fotogrammi/2 (20 = mai).
# (roundswon non esiste come segnale.)
VINTO=['win','winko','roundstate=3','roundstate=4','(enemynear,lose)','(enemynear,loseko)','(enemynear,alive)=0','winperfect','matchover','roundno>1']
if __name__=='__main__':
    nome='vinto0'; D39=sys.argv[1]+'/'+nome; os.makedirs(D39,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); i=b.index('[State 7010, dopo]')
            b=b[:i]+'''[Statedef -2]
[State -2, spinta]
type=PlayerPush
trigger1=1
value=0
[State -2, conta]
type=VarAdd
trigger1=stateno=7010 && time>=5
v=5
value=1
'''+''.join(f'''[State -2, segnale]
type=VarSet
trigger1=var(5)>0 && var({10+n})=0 && {v}
v={10+n}
value=var(5)
''' for n,v in enumerate(VINTO))+''.join(punto(n+1,40+14*n,f'20+var({10+n})/2').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && var(5)>0') for n in range(10))
            b=b.encode()
        open(D39+f'/{nome}.{e}','wb').write(b)
# Trentanovesima sonda, "attributo": quando HitDefAttr e' vero. Righe 160 = no, 200 = si':
# 0 prima di ogni HitDef; 1 subito dopo il colpo a segno; 2 25 fotogrammi dopo; 3 HitDef che non tocca nessuno; 4 dopo movetype=I; 5 tornato a movetype=A;
# 6 stato nuovo (movetype A) senza HitDef; 7 stato nuovo con hitdefpersist=1 dopo un colpo a segno; 8 stato nuovo con hitdefpersist=1 dopo uno a vuoto; 9 il colpo a vuoto 25 fotogrammi dopo
if __name__=='__main__':
    nome='attributo'; D40=sys.argv[1]+'/'+nome; os.makedirs(D40,exist_ok=True)
    def leggi40(s,t,n): return f'[State {s}, leggi]\ntype=VarSet\ntrigger1=time={t} && var({10+n})=0\ntrigger1=HitDefAttr = SCA, HA, HP\nv={10+n}\nvalue=40\n'
    def colpo40(s,t,flag): return f'[State {s}, colpo]\ntype=HitDef\ntrigger1=time={t}\nattr=S,HA\nhitflag={flag}\ndamage=1\npausetime=0,0\nground.hittime=12\nground.velocity=0,0\n'
    def tipo40(s,t,m): return f'[State {s}, tipo]\ntype=StateTypeSet\ntrigger1=time={t}\nmovetype={m}\n'
    def vai40(s,t,v): return f'[State {s}, via]\ntype=ChangeState\ntrigger1=time={t}\nvalue={v}\n'
    def capo40(s,x=''): return f'[Statedef {s}]\ntype=S\nmovetype=A\nphysics=N\nanim=7102\nctrl=0\nvelset=0,0\n{x}'
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[Statedef 7010]')]
            b+=capo40(7010)+leggi40(7010,3,0)+colpo40(7010,5,'MAFD')+leggi40(7010,7,1)+leggi40(7010,30,2)+tipo40(7010,31,'I')+leggi40(7010,33,4)+tipo40(7010,34,'A')+leggi40(7010,36,5)+vai40(7010,40,7011)
            b+=capo40(7011)+leggi40(7011,3,6)+colpo40(7011,5,'MAFD')+vai40(7011,12,7012)
            b+=capo40(7012,'hitdefpersist=1\n')+leggi40(7012,3,7)+vai40(7012,30,7013)
            b+=capo40(7013)+colpo40(7013,5,'A')+leggi40(7013,7,3)+leggi40(7013,30,9)+vai40(7013,32,7014)
            b+=capo40(7014,'hitdefpersist=1\n')+leggi40(7014,3,8)
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7014') for n in range(10))
            b=b.encode()
        open(D40+f'/{nome}.{e}','wb').write(b)
# Quarantesima sonda, "consumo0/1": un HitDef che tocca il bersaglio ma non lo puo' colpire resta attivo? 0: colpo solo per chi e' in aria, P2 va in aria dopo 20 fotogrammi;
# 1: P2 protetto da NotHitBy per 20 fotogrammi. Righe: 0 = 160 + fotogramma in cui il colpo va a segno (0 mai).
if __name__=='__main__':
    for k in (0,1):
        nome=f'consumo{k}'; D41=sys.argv[1]+'/'+nome; os.makedirs(D41,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[Statedef 7010]')]
                b+='[State 7000, dopo]\n'+('type=StateTypeSet\ntrigger1=teamside=2 && time>=225\nstatetype=A\n' if k==0 else 'type=NotHitBy\ntrigger1=teamside=2 && time<225\nvalue=SCA\ntime=1\n')
                b+=capo40(7010)+colpo40(7010,5,'A' if k==0 else 'MAFD')+'[State 7010, segna]\ntype=VarSet\ntrigger1=movehit && var(10)=0\nv=10\nvalue=time\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'+punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>60')
                b=b.encode()
            open(D41+f'/{nome}.{e}','wb').write(b)
# Quarantunesima sonda, "protetto0-5": per quanti fotogrammi protegge. P2 lancia una volta sola, al fotogramma 200, NotHitBy (0-3) o HitOverride (4-5)
# con time = 5, 1, -1, 12, 5, 1; il colpo di P1 parte al 205 (fotogramma 5 dello stato 7010). Riga 0 = 160 + fotogramma del colpo a segno.
if __name__=='__main__':
    for k,(tipo,tempo) in enumerate((('NotHitBy',5),('NotHitBy',1),('NotHitBy',-1),('NotHitBy',12),('HitOverride',5),('HitOverride',1))):
        nome=f'protetto{k}'; D42=sys.argv[1]+'/'+nome; os.makedirs(D42,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[Statedef 7010]')]
                q='value=SCA' if tipo=='NotHitBy' else 'attr=SCA,AA,AP,AT\nstateno=7020\nslot=0'
                b+=f'[State 7000, protetto]\ntype={tipo}\ntrigger1=teamside=2 && time=200\n{q}\ntime={tempo}\n'
                b+='[Statedef 7020]\ntype=S\nmovetype=I\nphysics=N\nanim=0\nctrl=0\n[State 7020, fermo]\ntype=Null\ntrigger1=1\n'
                b+=capo40(7010)+f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time>=1 && var(10)=0\nattr=S,HA\ndamage=1\npausetime=0,0\nground.hittime=12\nground.velocity=0,0\n'
                b+='[State 7010, segna]\ntype=VarSet\ntrigger1=movehit && var(10)=0\nv=10\nvalue=time\n[State 7010, segna2]\ntype=VarSet\ntrigger1=time=55\nv=11\nvalue=(enemynear,stateno=7020)*30\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>60') for n in range(2))
                b=b.encode()
            open(D42+f'/{nome}.{e}','wb').write(b)
# Quarantaduesima sonda, "scintilla0-3": l'animazione della superpausa. 0: animazione senza fine con pausa di 20 (resta dopo la pausa?);
# 1: animazione di 60 fotogrammi con pausa lunghissima (si ripete?); 2: due superpause di fila con animazioni senza fine (la seconda toglie la prima?);
# 3: la lancia P2, voltato a sinistra, con un'animazione spostata di 40 (si specchia?).
# Nella foto finale si contano i punti viola.
if __name__=='__main__':
    for k in range(4):
        nome=f'scintilla{k}'; D43=sys.argv[1]+'/'+nome; os.makedirs(D43,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air':
                g=b.decode().replace('\r',''); i=g.index('[Begin Action 7001]'); r=[x for x in g[i:].split('\n')[1:] if x and x[0].isdigit()][0].split(',')
                b=(g+f'\n[Begin Action 7201]\n{",".join(r[:4])},60\n[Begin Action 7202]\n{r[0]},{r[1]},40,0,-1\n').encode()
            if e=='cns':
                b=b.decode(); b=b[:b.index('[Statedef 7010]')]
                def sp(t,anim,durata,x): return f'[State 7000, super]\ntype=SuperPause\ntrigger1=teamside=1 && time={t}\nanim=S{anim}\npos={x},-90\ntime={durata}\ndarken=0\nsound=-1\n'
                b+=sp(100,7001,20,0) if k==0 else sp(100,7201,9000,0) if k==1 else sp(100,7001,20,0)+sp(140,7001,20,40) if k==2 else sp(100,7202,20,0).replace('teamside=1','teamside=2')
                b+='[Statedef 7010]\ntype=S\nmovetype=I\nphysics=N\nanim=0\nctrl=0\n[State 7010, fermo]\ntype=Null\ntrigger1=1\n'
                b=b.encode()
            open(D43+f'/{nome}.{e}','wb').write(b)
# Quarantatreesima sonda, "zero": quante volte lo stato -2 vede time=0 di uno stato nuovo (righe 160 + 20 per volta).
# 0: cambio fatto dallo stato stesso; 1: cambio fatto da -2 (controllo messo dopo); 2: come 1 ma controllo messo prima; 3: cambio fatto da -3 ; 4: chi e' colpito (stato 5000, letto da P2 e passato con enemynear);
# 5: lo stato -3 col cambio fatto dallo stato stesso; 6: tempo visto da -2 la prima volta nello stato 7011; 7: tempo visto nello stato 7013 la prima volta, cambio da -3; 8: lo stato stesso vede time=0 (volte)
if __name__=='__main__':
    nome='zero'; D44=sys.argv[1]+'/'+nome; os.makedirs(D44,exist_ok=True)
    def conta44(s,v,cond): return f'[State {s}, conta]\ntype=VarAdd\ntrigger1={cond}\nv={v}\nvalue=20\n'
    def vai44(s,cond,v): return f'[State {s}, via]\ntype=ChangeState\ntrigger1={cond}\nvalue={v}\n'
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[Statedef 7010]')]
            b+=capo40(7010)+'[State 7010, colpo]\ntype=HitDef\ntrigger1=time=3\nattr=S,HA\ndamage=1\npausetime=0,0\nground.hittime=12\nground.velocity=0,0\n'+vai44(7010,'time=30',7011)
            b+=capo40(7011)+conta44(7011,18,'time=0')
            b+=capo40(7012)+'[State 7012, fermo]\ntype=Null\ntrigger1=1\n'+capo40(7013)+'[State 7013, primo]\ntype=VarSet\ntrigger1=var(17)=0\nv=17\nvalue=20+20*time\n'
            b+='[Statedef -3]\n'+conta44(-3,15,'stateno=7011 && time=0')+vai44(-3,'stateno=7012 && time=10',7013)
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
            b+=conta44(-2,10,'stateno=7011 && time=0')+'[State -2, primo]\ntype=VarSet\ntrigger1=stateno=7011 && var(16)=0\nv=16\nvalue=20+20*time\n'
            b+=conta44(-2,12,'stateno=7012 && time=0')+vai44(-2,'stateno=7011 && time=10',7012)+conta44(-2,11,'stateno=7012 && time=0')+conta44(-2,13,'stateno=7013 && time=0')+conta44(-2,14,'stateno=5000 && time=0')
            b+=''.join(punto(n+1,40+14*n,f'160+{"enemynear," if n==4 else ""}var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7013 && time>20') for n in range(9))
            b=b.encode()
        open(D44+f'/{nome}.{e}','wb').write(b)
# Quarantaquattresima sonda, "gira0-3": quale animazione parte quando ci si gira da soli, negli stati 0, 11, 20 e 52 (P1 si mette dietro a P2).
# Righe: 0 = 160 + animazione 1 fotogramma dopo; 1 = dopo 3; 2 = fotogramma in cui il verso cambia (160 + tempo, 0 mai); 3 = tempo dell'animazione al fotogramma 3 (AnimElemTime(1));
# 4 = animazione dopo 30; 5 = tempo in cui l'animazione e' cambiata la prima volta
if __name__=='__main__':
    for k,stato in enumerate((0,11,20,52)):
        nome=f'gira{k}'; D45=sys.argv[1]+'/'+nome; os.makedirs(D45,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air':
                g=b.decode().replace('\r',''); g=g.replace('[Begin Action 5]','[Begin Action 1005]').replace('[Begin Action 6]','[Begin Action 1006]')
                b=(g+''.join(f'\n[Begin Action {n}]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,4\n0,0,0,0,4\n' for n in (5,6))).encode()
            if e=='cns':
                b=b.decode(); b=b[:b.index('[Statedef 7010]')]
                b+=capo40(7010).replace('movetype=A','movetype=I')+'[State 7010, dietro]\ntype=PosAdd\ntrigger1=time=1\nx=p2dist x+60\n[State 7010, via]\ntype=ChangeState\ntrigger1=time=5\nvalue=%d\nctrl=1\n'%stato
                tipo='C' if stato==11 else 'S'
                if stato: b=re.sub(r'(?is)\[Statedef %d\].*?(?=\[Statedef|\Z)'%stato,'',b)
                capo45='[Statedef 0]\ntype=S\nphysics=N\nanim=7102\nvelset=0,0\n[State 0, avvio]\ntype=ChangeState\ntrigger1=prevstateno!=7010\nvalue=7000\n'
                b=re.sub(r'(?is)\[Statedef 0\].*?(?=\[Statedef)',capo45 if stato==0 else capo45.replace('prevstateno!=7010','1'),b,count=1)
                if stato: b+=f'[Statedef {stato}]\ntype={tipo}\nphysics=N\nanim=7102\nvelset=0,0\n[State {stato}, fermo]\ntype=Null\ntrigger1=1\n'
                q=f'stateno={stato} && prevstateno=7010'
                def v45(v,cond,val): return f'[State -2, v{v}]\ntype=VarSet\ntrigger1={q} && {cond}\nv={v}\nvalue={val}\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=v45(10,'time=1','anim')+v45(11,'time=3','anim')+v45(12,'facing=-1 && var(12)=0','time')+v45(13,'time=3','AnimElemTime(1)')+v45(14,'time=30','anim')+v45(15,'anim!=7102 && var(15)=0','time')
                b+=''.join(punto(n+1,40+14*n,f'160+ifelse(var({10+n})=7102,100,var({10+n}))').replace('State 7000','State -2').replace('trigger1=teamside=1',f'trigger1=teamside=1 && {q} && time>40') for n in range(6))
                b=b.encode()
            open(D45+f'/{nome}.{e}','wb').write(b)
# Quarantacinquesima sonda, "congela": quanti fotogrammi veri vive un effetto con removetime=40 se chi lo ha lanciato resta fermo 60 fotogrammi per un colpo.
# Righe (160 + fotogrammi): 0 ignorehitpause=0, 1 ignorehitpause=1, 2 senza scriverlo, 3 come la 1 ma con removetime=-2 (animazione di 40), 4 come la 0 con animazione di 40, 5 lanciato da un aiutante fermo no (il padre e' fermo)
if __name__=='__main__':
    nome='congela'; D46=sys.argv[1]+'/'+nome; os.makedirs(D46,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='air': b=(b.decode().replace('\r','')+'\n[Begin Action 7203]\n0,0,0,0,40\n').encode()
        if e=='cns':
            b=b.decode(); b=b[:b.index('[Statedef 7010]')]
            def ex46(n,extra,anim=7001,rt=40): return f'[State 7010, effetto{n}]\ntype=Explod\ntrigger1=time=2\nanim={anim}\nid={7300+n}\npos=0,-150\nremovetime={rt}\nownpal=1\n{extra}'
            b+=capo40(7010)+'[State 7010, ora]\ntype=VarSet\ntrigger1=time=2\nv=20\nvalue=gametime\n'
            b+=ex46(0,'ignorehitpause=0\n')+ex46(1,'ignorehitpause=1\n')+ex46(2,'')+ex46(3,'ignorehitpause=1\n',7203,-2)+ex46(4,'ignorehitpause=0\n',7203,-2)
            b+='[State 7010, aiuto]\ntype=Helper\ntrigger1=time=1\nstateno=7015\nid=7015\nname="a"\npos=0,0\n'
            b+='[State 7010, colpo]\ntype=HitDef\ntrigger1=time=4\nattr=S,HA\ndamage=1\npausetime=60,60\nground.hittime=12\nground.velocity=0,0\n'
            b+='[Statedef 7015]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n[State 7015, effetto]\ntype=Explod\ntrigger1=time=1\nanim=7001\nid=7305\npos=0,-150\nremovetime=40\nownpal=1\n'
            b+='[State 7015, conta]\ntype=ParentVarSet\ntrigger1=time>3 && numexplod(7305)=0 && parent,var(15)=0\nv=15\nvalue=time-1\n'
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
            b+=''.join(f'[State -2, conta]\ntype=VarSet\ntriggerall=stateno=7010 && time>=3 && !ishelper\ntrigger1=numexplod({7300+n})=0 && var({10+n})=0\nv={10+n}\nvalue=gametime-var(20)\nignorehitpause=1\n' for n in range(5))
            b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>150 && !ishelper') for n in range(6))
            b=b.encode()
        open(D46+f'/{nome}.{e}','wb').write(b)
# Quarantaseiesima sonda, "rimbalzo0-3": quanto durano le fasi di una caduta. Righe (160 + fotogrammi, ultimo time visto + 1): 0 stato 5030, 1 5050, 2 5100, 3 5101, 4 5110, 5 5120, 6 5020.
# 0: velocita' -3,-8; 1: 0,-4; 2: come la 0 ma con fall.yvelocity=-7; 3: colpito gia' in aria (-3,-6)
if __name__=='__main__':
    for k in range(4):
        nome=f'rimbalzo{k}'; D47=sys.argv[1]+'/'+nome; os.makedirs(D47,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[Statedef 7010]')]
                vel=['-3,-8','0,-4','-3,-8','-3,-6'][k]
                if k==3: b+='[State 7000, aria]\ntype=StateTypeSet\ntrigger1=teamside=2 && time=190\nstatetype=A\n[State 7000, su]\ntype=PosSet\ntrigger1=teamside=2 && time>=190\ny=-20\n'
                b+=capo40(7010)+f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time=2\nattr=S,HA\ndamage=1\npausetime=0,8\nfall=1\nfall.recover=0\nground.type=low\nground.hittime=20\nground.slidetime=10\nground.velocity={vel}\nair.velocity={vel}\n'+('fall.yvelocity=-7\n' if k==2 else '')
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                for n,s in enumerate((5030,5050,5100,5101,5110,5120,5020)): b+=f'[State -2, conta]\ntype=VarSet\ntrigger1=teamside=1 && stateno=7010 && (enemynear,stateno={s})\nv={10+n}\nvalue=(enemynear,time)+1\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>250') for n in range(7))
                b=b.encode()
            open(D47+f'/{nome}.{e}','wb').write(b)
# Quarantasettesima sonda, "letture": cosa legge un lottatore del tempo dell'altro nello stesso fotogramma (160 + 10 per ogni fotogramma di differenza, letto meno proprio).
# 0 P1 legge P2 da -2; 1 P2 legge P1 da -2; 2 P1 legge P2 dallo stato; 3 P2 legge P1 dallo stato; 4/5 come 0/1 con AnimElemTime(1); 6 il padre legge il tempo dell'aiutante; 7 l'aiutante legge quello del padre;
# 8/9 come 6/7 con AnimElemTime(1)
if __name__=='__main__':
    nome='letture'; D48=sys.argv[1]+'/'+nome; os.makedirs(D48,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[State 7000, via]')]
            def leggi48(s,v,lato,cond,val): return f'[State {s}, legge]\ntype=VarSet\ntrigger1=teamside={lato} && ({cond})\nv={v}\nvalue=10*({val})\n'
            c='stateno=7000 && time=150 && !ishelper'
            b+=leggi48(7000,12,1,c,'(enemynear,time)-time')+leggi48(7000,13,2,c,'(enemynear,time)-time')
            b+='[State 7000, aiuto]\ntype=Helper\ntrigger1=teamside=1 && time=100\nstateno=7015\nid=7015\nname="a"\npos=0,0\n'
            b+='[Statedef 7015]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n[State 7015, ora]\ntype=VarSet\ntrigger1=time=0\nv=1\nvalue=parent,AnimElemTime(1)\n'
            b+='[State 7015, scrive]\ntype=ParentVarSet\ntrigger1=time=30\nv=17\nvalue=10*((parent,time)-time-100)\n[State 7015, scrive]\ntype=ParentVarSet\ntrigger1=time=30\nv=19\nvalue=10*((parent,AnimElemTime(1))-AnimElemTime(1)-var(1))\n'
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
            b+=leggi48(-2,10,1,c,'(enemynear,time)-time')+leggi48(-2,11,2,c,'(enemynear,time)-time')+leggi48(-2,14,1,c,'(enemynear,AnimElemTime(1))-AnimElemTime(1)')+leggi48(-2,15,2,c,'(enemynear,AnimElemTime(1))-AnimElemTime(1)')
            b+=leggi48(-2,16,1,c,'(helper(7015),time)-50')+leggi48(-2,18,1,c,'(helper(7015),AnimElemTime(1))-50')
            b+=''.join(punto(n+1,40+14*n,f'160+{"enemynear," if n in (1,3,5) else ""}var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && !ishelper && stateno=7000 && time>200') for n in range(10))
            b=b.encode()
        open(D48+f'/{nome}.{e}','wb').write(b)
# Quarantottesima sonda, "letture2": 0 P2 legge il tempo di P1 nello stesso fotogramma in cui P1 ha cambiato stato (160+20+10*tempo); 1 il fotogramma dopo; 2 P1 legge P2 appena cambiato (il fotogramma dopo il cambio);
# 3 l'aiutante esiste ancora? (160+20*numhelper); 4 tempo dell'aiutante letto dal padre 50 fotogrammi dopo la nascita (160 + tempo); 5 AnimElemTime(1) dell'aiutante letto dal padre;
# 6 tempo di P1 letto da P2 mentre P1 e' fermo per un colpo, letto 10 fotogrammi dopo il colpo (160+tempo); 7 lo stesso letto da P1 stesso; 8 P1 (pausa 30) legge il proprio tempo appena riparte; 9 P2 lo legge nello stesso fotogramma
if __name__=='__main__':
    nome='letture2'; D49=sys.argv[1]+'/'+nome; os.makedirs(D49,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[State 7000, via]')]
            def set49(s,v,cond,val,extra=''): return f'[State {s}, legge]\ntype=VarSet\ntrigger1={cond} && var({v})=0\nv={v}\nvalue={val}\n{extra}'
            b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=2 && time=300\nvalue=7016\n'
            b+='[State 7000, aiuto]\ntype=Helper\ntrigger1=teamside=1 && time=100\nstateno=7015\nid=7015\nname="a"\npos=0,0\n'
            b+=set49(7000,14,'teamside=1 && time=150','helper(7015),time')+set49(7000,15,'teamside=1 && time=150','helper(7015),AnimElemTime(1)')+set49(7000,13,'teamside=1 && time=150','20*numhelper(7015)')
            b+='[Statedef 7015]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n[State 7015, fermo]\ntype=Null\ntrigger1=1\n'
            b+=capo40(7010)+colpo40(7010,20,'MAFD').replace('pausetime=0,0','pausetime=30,0')+'[Statedef 7016]\ntype=S\nmovetype=I\nphysics=N\nanim=0\nctrl=0\n[State 7016, fermo]\ntype=Null\ntrigger1=1\n'
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
            b+='[State -2, conta]\ntype=VarAdd\ntrigger1=teamside=2 && (enemynear,stateno=7010)\nv=1\nvalue=1\nignorehitpause=1\n'
            b+=set49(-2,10,'teamside=2 && var(1)=1','20+10*(enemynear,time)')+set49(-2,11,'teamside=2 && var(1)=2','20+10*(enemynear,time)')
            b+=set49(-2,12,'teamside=1 && (enemynear,stateno=7016)','20+10*(enemynear,time)','ignorehitpause=1\n')
            b+=set49(-2,16,'teamside=2 && (enemynear,hitpausetime=20)','enemynear,time','ignorehitpause=1\n')+set49(-2,17,'teamside=1 && hitpausetime=20','time','ignorehitpause=1\n')
            b+=set49(-2,18,'teamside=1 && stateno=7010 && movehit && time>21','time')+set49(-2,19,'teamside=2 && (enemynear,var(18)>0)','enemynear,time')
            b+=''.join(punto(n+1,40+14*n,f'160+{"enemynear," if n in (0,1,6,9) else ""}var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && !ishelper && stateno=7010 && time>150') for n in range(10))
            b=b.encode()
        open(D49+f'/{nome}.{e}','wb').write(b)
# Quarantanovesima sonda, "inizio": cosa succede ai lottatori a inizio incontro. 0 quante volte si entra nello stato 0 (160+20*volte); 1 tempo dello stato 7000 quando roundstate diventa 2 (diviso 2);
# 2 ctrl in quel momento (160+20*ctrl); 3 tempo del primo 7000 quando roundstate diventa 1 (diviso 2); 4 ultimo tempo visto nel primo 7000 (diviso 2); 5 roundstate quando si rientra in 0 (160+20*rs); 6 gametime al rientro / 4;
# 7 ctrl 5 fotogrammi dopo l'inizio (160+20*ctrl); 8 gametime a roundstate 2 / 4; 9 gametime a roundstate 1 / 4
if __name__=='__main__':
    nome='inizio'; D50=sys.argv[1]+'/'+nome; os.makedirs(D50,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[State 7000, via]')]
            b=b.replace('[State 0, via]','[State 0, conta]\ntype=VarAdd\ntrigger1=1\nv=10\nvalue=20\n[State 0, rs]\ntype=VarSet\ntrigger1=var(10)=40\nv=15\nvalue=20*roundstate\n[State 0, gt]\ntype=VarSet\ntrigger1=var(10)=40\nv=16\nvalue=gametime/4\n[State 0, via]',1)
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
            def set50(v,cond,val): return f'[State -2, segna]\ntype=VarSet\ntrigger1={cond} && var({v})=0\nv={v}\nvalue={val}\n'
            b+=set50(11,'roundstate=2','time/2')+set50(12,'roundstate=2','20*ctrl')+set50(13,'roundstate=1','time/2')
            b+='[State -2, ultimo]\ntype=VarSet\ntrigger1=stateno=7000 && var(10)=20 && roundstate<=2\nv=14\nvalue=ifelse(time<300,time/2,var(14))\n'
            b+='[State -2, dopo]\ntype=VarAdd\ntrigger1=roundstate=2\nv=30\nvalue=1\n'+set50(17,'var(30)=6','20*ctrl')+set50(18,'roundstate=2','gametime/4')+set50(19,'roundstate=1','gametime/4')
            b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && roundstate=2 && stateno=7000') for n in range(10))
            b=b.encode()
        open(D50+f'/{nome}.{e}','wb').write(b)
# Cinquantesima sonda, "inizio2": 0 fotogrammi di roundstate 2 gia' passati quando si rientra nello stato 0 (160+2*n); 1 tempo del primo 7000 a roundstate 2, meno 100; 2 ultimo tempo del primo 7000 meno 100;
# 3 roundstate del rientro; 4-8 (stato=7000)*20+ctrl*40 al 1o, 2o, 3o, 6o, 9o fotogramma di roundstate 2; 9 tempo del 7000 quando comincia roundstate 1
if __name__=='__main__':
    nome='inizio2'; D51=sys.argv[1]+'/'+nome; os.makedirs(D51,exist_ok=True)
    for e in ['sff','snd','cmd','air','def','cns']:
        b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
        if e=='def': b=b.replace(b'volo0',nome.encode())
        if e=='cns':
            b=b.decode(); b=b[:b.index('[State 7000, via]')]
            b=b.replace('[State 0, via]','[State 0, conta]\ntype=VarAdd\ntrigger1=1\nv=20\nvalue=1\n[State 0, rs]\ntype=VarSet\ntrigger1=var(20)=2\nv=13\nvalue=20*roundstate\n[State 0, gt]\ntype=VarSet\ntrigger1=var(20)=2\nv=10\nvalue=2*var(30)\n[State 0, via]',1)
            b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n[State -2, dopo]\ntype=VarAdd\ntrigger1=roundstate=2\nv=30\nvalue=1\n'
            val='(var(20)=1)*20+ctrl*40'
            b+=''.join(f'[State -2, segna]\ntype=VarSet\ntrigger1=var(30)={q}\nv={14+n}\nvalue={val}\n' for n,q in enumerate((1,2,3,6,9)))
            b+=f'[State -2, segna]\ntype=VarSet\ntrigger1=roundstate=1 && var(19)=0\nv=19\nvalue=time\n[State -2, segna]\ntype=VarSet\ntrigger1=var(30)=1\nv=11\nvalue=time-100\n[State -2, segna]\ntype=VarSet\ntrigger1=var(20)=1\nv=12\nvalue=time-100\n'
            b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && roundstate=2 && stateno=7000 && var(30)>50') for n in range(10))
            b=b.encode()
        open(D51+f'/{nome}.{e}','wb').write(b)
# Cinquantunesima sonda, "scuro0..3": superpausa lunghissima, per vedere cosa si scurisce e quanto (si guardano le foto). 0 darken=1; 1 darken=0 (colori di partenza);
# 2 darken=1 con un aiutante e un explod per parte, e un proiettile di P2; 3 come 2 ma darken=0
if __name__=='__main__':
    for k in range(4):
        nome=f'scuro{k}'; D52=sys.argv[1]+'/'+nome; os.makedirs(D52,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                if k>=2:
                    b+='[State 7000, aiuto]\ntype=Helper\ntrigger1=time=100\nstateno=7015\nid=7015\nname="a"\npos=-60,0\n'
                    b+='[State 7000, effetto]\ntype=Explod\ntrigger1=time=100\nanim=7102\nid=5\npos=-120,0\nbindtime=1\nremovetime=-1\nsupermovetime=9999\npausemovetime=9999\nownpal=1\n'
                    b+='[State 7000, effetto2]\ntype=Explod\ntrigger1=time=100\nanim=7102\nid=7\npos=-90,-70\nbindtime=1\nremovetime=-1\nsupermovetime=9999\npausemovetime=9999\nownpal=0\n'
                    b+='[State 7000, colpo]\ntype=Projectile\ntrigger1=time=149\nprojanim=7102\noffset=-30,-70\nvelocity=0,0\nprojremovetime=-1\ndamage=0\nattr=S,SP\nhitflag=\n'
                    b+='[State 7000, sopra]\ntype=Explod\ntrigger1=teamside=1 && time=100\nanim=7102\nid=6\npostype=left\npos=160,60\nbindtime=-1\nremovetime=-1\nsupermovetime=9999\npausemovetime=9999\nontop=1\n'
                b+=f'[State 7000, buio]\ntype=SuperPause\ntrigger1=teamside=1 && time=150\ntime=9000\nanim=-1\nsound=-1\ndarken={int(k%2==0)}\n'
                b+='[Statedef 7015]\ntype=A\nmovetype=I\nphysics=N\nanim=7102\n[State 7015, fermo]\ntype=Null\ntrigger1=1\n'
                b=b.encode()
            open(D52+f'/{nome}.{e}','wb').write(b)
# Cinquantaduesima sonda, "invalida0..4": animazione che non esiste. 0 nessuna (di paragone); 1 chi e' colpito fa ChangeAnim a una che non c'e'; 2 la fa chi attacca;
# 3 chi e' colpito entra in uno stato con anim che non c'e'; 4 come 1 ma poi torna a una valida. Righe: 160+40*movehit dopo 30 fotogrammi; 160+anim di P2 (se e' 9876: 200)
if __name__=='__main__':
    for k in range(5):
        nome=f'invalida{k}'; D53=sys.argv[1]+'/'+nome; os.makedirs(D53,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                if k in (1,4): b+='[State 7000, sparisce]\ntype=ChangeAnim\ntrigger1=teamside=2 && time=180\nvalue=9876\n'
                if k==4: b+='[State 7000, torna]\ntype=ChangeAnim\ntrigger1=teamside=2 && time=190\nvalue=7012\n'
                if k==3: b+='[State 7000, entra]\ntype=ChangeState\ntrigger1=teamside=2 && time=180\nvalue=7017\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+('[State 7010, sparisce]\ntype=ChangeAnim\ntrigger1=time=2\nvalue=9876\n' if k==2 else '')+colpo40(7010,5,'MAFD')
                b+='[State 7010, segna]\ntype=VarSet\ntrigger1=time=30\nv=10\nvalue=40*(movehit>0)\n'
                b+='[Statedef 7017]\ntype=S\nmovetype=I\nphysics=N\nanim=9876\n[State 7017, fermo]\ntype=Null\ntrigger1=1\n[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>31')
                b=b.encode()
            open(D53+f'/{nome}.{e}','wb').write(b)
# Cinquantatreesima sonda, "altrui0..3": P1 mette P2 in uno stato suo (p2stateno) e 20 fotogrammi dopo lo ricolpisce. Nello stato altrui P2: 0 niente; 1 ChangeAnim2 a un'animazione che P1 non ha;
# 2 ChangeAnim a una che non c'e'; 3 come 1 ma una volta sola. Righe: 160+2*(tempo di P1 al secondo colpo, 0 = mai); P2 torna nei suoi stati dopo 50
if __name__=='__main__':
    for k in range(4):
        nome=f'altrui{k}'; D54=sys.argv[1]+'/'+nome; os.makedirs(D54,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+colpo40(7010,5,'MAFD')+'p2stateno=7018\n'+colpo40(7010,25,'MAFD')
                b+='[State 7010, segna]\ntype=VarSet\ntrigger1=time>25 && movehit && var(10)=0\nv=10\nvalue=2*time\n'
                b+='[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nvelset=0,0\nctrl=0\n'
                if k in (1,3): b+=f'[State 7018, anima]\ntype=ChangeAnim2\ntrigger1={"time=0" if k==3 else 1}\nvalue=9876\n'
                if k==2: b+='[State 7018, anima]\ntype=ChangeAnim\ntrigger1=1\nvalue=9876\n'
                b+='[State 7018, torna]\ntype=SelfState\ntrigger1=time=50\nvalue=7000\n[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>100')
                b=b.encode()
            open(D54+f'/{nome}.{e}','wb').write(b)
# Cinquantaquattresima sonda, "presa0..3": come "altrui", ma il primo colpo e' un proiettile con p1stateno e p2stateno (Aiacos, stato 10000), e il secondo un HitDef nello stato di arrivo.
# 0 secondo colpo dopo 20 fotogrammi; 1 dopo 120; 2 come 0 senza hitflag scritto e juggle=2; 3 come 0 ma P1 e' accovacciato (type=C); 4 primo colpo HitDef con p1stateno e p2stateno; 5 proiettile col solo p2stateno (P1 va da solo in 7019);
# 6 proiettile col solo p1stateno; 7 come 0 ma P2 nello stato altrui passa a movetype=I dopo 60; 8 come 0 ma dopo 60 P2 torna nei suoi stati restando H;
# 9 come 0 ma il secondo attacco e' un proiettile; 10 come 0 ma dopo 60 P1 torna libero e il secondo HitDef parte da uno stato nuovo. P2 torna nei suoi stati dopo 180. Righe: 160+tempo del colpo-riferimento; 160+stato di P2/50 dieci fotogrammi dopo il secondo colpo (preso = 140, colpito = 100);
# 160+20*(vita persa da P2 allo stesso momento). 11 come 9 ma il secondo proiettile ha a sua volta p2stateno=7018; 12 come 5 ma P1 passa da uno stato con movetype=I prima di 7019;
# 13 come 12 ma con movetype=A; 14 come 5 ma il secondo colpo dopo 100; 15 come 5 con una SuperPause all'inizio di 7019; 16 come 12 e il colpo parte dopo 100;
# 17 come 5 senza projid; 18 come 5 con HitDef ripetuto ogni fotogramma; 19 come 5 ma P2 e' gia' sotto colpo (HitDef a 1) quando il proiettile lo prende; 20 come 5 con attr S,SP; 21 come 5 con pausetime 8,8;
# ipotesi "colpi numerati": 22 come 5 ma P1 esegue prima un HitDef che non puo' colpire (atteso: colpisce); 23 un proiettile a vuoto prima di quello che prende (atteso: colpisce);
# 24 come 23 con anche un HitDef a vuoto (atteso: bloccato); 25 come 5 ma il proiettile non ha p2stateno e tiene P2 sotto colpo per 150 (atteso: bloccato); 26 come 25 con un HitDef a vuoto prima (atteso: colpisce)
# Esito: ogni proiettile vale "colpo numero 0", come il primissimo HitDef di chi lo ha lanciato. 27 il primo HitDef e' di un aiutante, il proiettile di P1; 28 P2 preso dal primo HitDef di un aiutante, poi primo HitDef di P1;
# 29 proiettile e primo HitDef tutti e due dell'aiutante
if __name__=='__main__':
    for k in range(30):
        nome=f'presa{k}'; D55=sys.argv[1]+'/'+nome; os.makedirs(D55,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]; t={1:120,14:100,16:100}.get(k,20)
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=5\nprojid=5\nprojanim=7102\nprojhits=1\nprojremovetime=20\ndamage=0\nhitflag=MAFD\nattr=S,NA\npausetime=10,15\np1stateno=7019\np2stateno=7018\n'
                if k==4: b=b.replace('type=Projectile\n','type=HitDef\n')
                if k in (5,)+tuple(range(12,30)): b=b.replace('p1stateno=7019\n','')+'[State 7010, segue]\ntype=ChangeState\ntrigger1=time=30\nvalue=7019\n'
                if k==6: b=b.replace('p2stateno=7018\n','')
                c=capo40(7019,'juggle=2\n' if k==2 else '')+colpo40(7019,t,'MAFD'); c=c.replace('type=S','type=C',1) if k==3 else c
                b+=c.replace('hitflag=MAFD\n','') if k==2 else c
                if k in (9,11): b=b.replace('[State 7019, colpo]\ntype=HitDef\n','[State 7019, colpo]\ntype=Projectile\nprojid=6\nprojanim=7102\nprojhits=1\nprojremovetime=300\n')
                if k==10: b=b.replace('trigger1=time=20\n','trigger1=time=80\n').replace('p1stateno=7019\n','')+'[State 7010, segue]\ntype=ChangeState\ntrigger1=time=30\nvalue=7019\n'
                b+=f'[State 7019, segna]\ntype=VarSet\ntrigger1=time>{t} && {"projhit6 = 1" if k in (9,11) else "movehit"} && var(10)=0\nv=10\nvalue=time-{t}\n'
                if k==11: b=b.replace('projremovetime=300\n','projremovetime=300\np2stateno=7018\n')
                b+=f'[State 7019, stato]\ntype=VarSet\ntrigger1=time={(80 if k==10 else t)+10}\nv=11\nvalue=(enemynear,stateno)/50\n[State 7019, vita]\ntype=VarSet\ntrigger1=time={(80 if k==10 else t)+10}\nv=12\nvalue=20*((enemynear,lifemax)-(enemynear,life))\n'
                if k in (12,13,16): b=b.replace('[State 7010, segue]\ntype=ChangeState\ntrigger1=time=30\nvalue=7019','[State 7010, segue]\ntype=ChangeState\ntrigger1=time=30\nvalue=7025')+f'[Statedef 7025]\ntype=S\nmovetype={"A" if k==13 else "I"}\nphysics=N\nanim=7012\nctrl=0\n[State 7025, poi]\ntype=ChangeState\ntrigger1=time=10\nvalue=7019\n'
                if k==17: b=b.replace('projid=5\n','')
                if k==18: b=b.replace(f'[State 7019, colpo]\ntype=HitDef\ntrigger1=time={t}\n',f'[State 7019, colpo]\ntype=HitDef\ntrigger1=time>={t}\n')
                if k==19: b=b.replace('[State 7010, lancia]',colpo40(7010,1,'MAFD')+'[State 7010, lancia]')
                if k==20: b=b.replace('attr=S,HA','attr=S,SP')
                if k==21: b=b.replace('pausetime=0,0','pausetime=8,8')
                vuoto='attr=S,NA\nhitflag=D\ndamage=0\n'
                if k in (22,24,26): b=b.replace('[State 7010, lancia]','[State 7010, vuoto]\ntype=HitDef\ntrigger1=time=1\n'+vuoto+'[State 7010, lancia]')
                if k in (23,24): b=b.replace('[State 7010, lancia]','[State 7010, vuoto]\ntype=Projectile\ntrigger1=time=1\nprojid=9\nprojanim=7102\nprojhits=1\nprojremovetime=2\n'+vuoto+'[State 7010, lancia]')
                if k in (25,26): b=b.replace('p2stateno=7018\n','ground.type=high\nground.hittime=150\nground.slidetime=0\nground.velocity=0,0\n')
                if k in (27,28,29):
                    x=b.index('[State 7010, lancia]'); y=b.index('[State 7010, segue]'); proiettile=b[x:y]; x2=b.index('[State 7019, colpo]'); y2=b.index('[State 7019, segna]') if '[State 7019, segna]' in b else len(b); colpo=b[x2:y2]
                    nasce='[State 7010, aiuto]\ntype=Helper\ntrigger1=time=1\nstateno=7026\nid=7026\nname="a"\npos=0,0\n'; b=b.replace('[State 7010, segue]',nasce+'[State 7010, segue]')
                    suo=colpo.replace('State 7019','State 7026').replace(f'trigger1=time={t}\n',f'trigger1=time={t+30}\n')
                    if k==27: b=b.replace(colpo,''); corpo=suo
                    if k==28: b=b.replace(proiettile,''); corpo=proiettile.replace('State 7010','State 7026').replace('type=Projectile','type=HitDef')
                    if k==29: b=b.replace(proiettile,'').replace(colpo,''); corpo=proiettile.replace('State 7010','State 7026')+suo
                    aiuto='[Statedef 7026]\ntype=S\nmovetype=A\nphysics=N\nanim=7102\nctrl=0\n'+corpo
                else: aiuto=''
                if k==15: b+='[State 7019, pausa]\ntype=SuperPause\ntrigger1=time=1\ntime=30\nmovetime=30\nanim=-1\nsound=-1\ndarken=0\n'
                b+=aiuto+'[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nvelset=0,0\nctrl=0\n'+('[State 7018, tipo]\ntype=StateTypeSet\ntrigger1=time=60\nmovetype=I\n' if k==7 else '')+'[State 7018, torna]\ntype=SelfState\ntrigger1=time=180\nvalue=7000\n'+('[State 7018, torna2]\ntype=SelfState\ntrigger1=time=60\nvalue=7016\n[Statedef 7016]\ntype=S\nmovetype=H\nphysics=N\nanim=7012\nvelset=0,0\n[State 7016, torna]\ntype=ChangeState\ntrigger1=time=100\nvalue=7000\n' if k==8 else '')+'[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7019 && time>150') for n in range(3))
                b=b.encode()
            open(D55+f'/{nome}.{e}','wb').write(b)
# Cinquantacinquesima sonda, "doppio0..2": due o piu' aiutanti con lo stesso numero, quale prende helper(id)? A nasce a 100, B a 110, C a 140; si legge a 150 il loro tempo (A 50, B 40, C 10).
# 0 A muore a 130 (C ne prende il posto?); 1 nessuno muore; 2 come 0 ma B e' figlio di un altro aiutante. Righe: 160+tempo di helper(7015); 160+20*numhelper(7015); 160+tempo letto da B con helper(7015)
if __name__=='__main__':
    for k in range(3):
        nome=f'doppio{k}'; D56=sys.argv[1]+'/'+nome; os.makedirs(D56,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && roundstate=2 && time=200\nvalue=7010\n'
                def nasce(t,s,i): return f'[State 7000, nasce]\ntype=Helper\ntrigger1=teamside=1 && roundstate=2 && !ishelper && time={t}\nstateno={s}\nid={i}\nname="a"\npos=0,0\n'
                b+=nasce(100,7020,7015)+(nasce(105,7021,8000) if k==2 else nasce(110,7015,7015))+nasce(140,7015,7015)
                b+=set49(7000,10,'teamside=1 && roundstate=2 && time=150','helper(7015),time')+set49(7000,11,'teamside=1 && roundstate=2 && time=150','20*numhelper(7015)')
                b+='[Statedef 7015]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n[State 7015, legge]\ntype=ParentVarSet\ntrigger1=time=40 && parent,time=150 && !(parent,ishelper)\nv=12\nvalue=helper(7015),time\n'
                b+='[Statedef 7020]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n'+('[State 7020, muore]\ntype=DestroySelf\ntrigger1=time=30\n' if k!=1 else '[State 7020, fermo]\ntype=Null\ntrigger1=1\n')
                b+='[Statedef 7021]\ntype=A\nmovetype=I\nphysics=N\nanim=0\n[State 7021, figlio]\ntype=Helper\ntrigger1=time=5\nstateno=7015\nid=7015\nname="b"\npos=0,0\n'
                b+=capo40(7010)+'[State 7010, fermo]\ntype=Null\ntrigger1=1\n[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && !ishelper && stateno=7010 && time>50') for n in range(3))
                b=b.encode()
            open(D56+f'/{nome}.{e}','wb').write(b)
# Cinquantaseiesima sonda, "finito0..2": un proiettile che ha finito il suo tempo colpisce ancora mentre mostra projremanim? P2 non e' colpibile per i primi 20 fotogrammi del proiettile.
# 0 projremovetime 200 (di paragone: colpisce appena puo'); 1 projremovetime 10 e projremanim lunga con riquadro di colpo; 2 come 1 ma projhits=5; 3 come 1 senza scrivere projremanim; 4 come 1 ma P2 e' sdraiato (type=L, hitflag con D);
# 5 come 3 senza scrivere nemmeno projhitanim. Righe: 160+vita persa*20; 160+stato di P2/50
if __name__=='__main__':
    for k in range(6):
        nome=f'finito{k}'; D57=sys.argv[1]+'/'+nome; os.makedirs(D57,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air':
                b=b.decode('latin-1'); m=re.search(r'\[Begin Action 7102\][^\[]*(?:\[\d+\][^\[]*)*',b,re.I).group(0).rstrip().split('\n')
                # la stessa animazione, ma lunga 60 fotogrammi invece che infinita
                r=m[-1].split(','); r[4]='60'; b=(b.rstrip()+'\n'+'\n'.join(m[:-1]+[','.join(r)]).replace('7102','7103')+'\n').encode('latin-1')
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n[State 7000, intocca]\ntype=NotHitBy\ntrigger1=teamside=2 && (enemynear,stateno=7010) && (enemynear,time<25)\nvalue=SCA\ntime=1\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=5\nprojid=5\nprojanim=7103\nprojremanim=7103\nprojhitanim=7103\nprojhits={5 if k==2 else 1}\nprojremovetime={10 if k else 200}\ndamage=1\nhitflag=MAFD\nattr=S,NA\npausetime=0,0\nground.velocity=0,0\n'
                if k in (3,5): b=b.replace('projremanim=7103\n','')
                if k==5: b=b.replace('projhitanim=7103\n','')
                if k==4: b=b.replace('hitflag=MAFD\nattr=S,NA','hitflag=MADP\nattr=S,SP'); b=b.replace('[State 7000, intocca]','[State 7000, sdraia]\ntype=ChangeState\ntrigger1=teamside=2 && (enemynear,stateno=7010) && (enemynear,time=15)\nvalue=7024\n[State 7000, intocca]').replace('(enemynear,time<25)\nvalue=SCA\ntime=1','(enemynear,time<25)\nvalue=SCA\ntime=10')
                b+='[State 7010, vita]\ntype=VarSet\ntrigger1=time=45\nv=10\nvalue=20*((enemynear,lifemax)-(enemynear,life))\n[State 7010, stato]\ntype=VarSet\ntrigger1=time=32\nv=11\nvalue=(enemynear,stateno)/50\n'+'[Statedef 7024]\ntype=L\nmovetype=H\nphysics=N\nanim=0\nctrl=0\n[State 7024, fermo]\ntype=Null\ntrigger1=1\n'+'[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>50') for n in range(2))
                b=b.encode()
            open(D57+f'/{nome}.{e}','wb').write(b)
# Cinquantasettesima sonda, "caduto0..5": un proiettile (hitflag MADP) colpisce chi e' a terra? P1 abbatte P2 con un HitDef che fa cadere, poi lancia il proiettile. 0 P2 vivo, lancio quando e' in 5110;
# 1 P2 morto, in 5110/5150; 2 P2 vivo, proiettile gia' presente quando tocca terra (lanciato in 5050 ma colpibile solo da 5100); 3 come 2 ma morto; 4 morto e ancora in aria (5050); 5 come 1 ma un HitDef al posto del proiettile;
# 6 come 2 con hitflag MAFP; 7 come 2 con MAFDP; 8 come 0 con MAFDP; 9 come 0 con MAFP; 10 come 2 con F e senza A (MDFP)
# Righe: 160+20*(colpi del secondo attacco a segno); 160+stato di P2/50 al momento del colpo
if __name__=='__main__':
    segni58={6:"MAFP",7:"MAFDP",8:"MAFDP",9:"MAFP",10:"MDFP"}
    for k in range(11):
        nome=f'caduto{k}'; D58=sys.argv[1]+'/'+nome; os.makedirs(D58,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]; morto=k in (1,3,4,5)
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, abbatte]\ntype=HitDef\ntrigger1=time=5\nattr=S,NA\nhitflag=MAFD\ndamage={2000 if morto else 1}\npausetime=0,0\nground.velocity=0,-6\nair.velocity=0,-6\nground.type=high\nair.type=high\nfall=1\nfall.recover=0\nair.fall=1\nyaccel=.4\n'
                quando={0:'(enemynear,stateno=5110)',1:'(enemynear,stateno=[5110,5150])',2:'(enemynear,stateno=5100)',3:'(enemynear,stateno=5100)',4:'(enemynear,stateno=5050) && (enemynear,vel y>0)',5:'(enemynear,stateno=[5110,5150])'}.get(k,'(enemynear,stateno=5110)' if k in (8,9) else '(enemynear,stateno=5100)')
                b+=f'[State 7010, conta]\ntype=VarAdd\ntrigger1=time>10 && var(20)=0 && {quando}\nv=20\nvalue=1\n'
                b+=(f'[State 7010, lancia]\ntype=Projectile\ntrigger1=var(20)=1 && var(21)=0\nprojid=5\nprojanim=7102\nprojhits=1\nprojremovetime=60\n' if k!=5 else '[State 7010, colpo2]\ntype=HitDef\ntrigger1=var(20)=1 && var(21)=0\n')+f'attr=S,SP\nhitflag={segni58.get(k,"MADP")}\ndamage=1\npausetime=0,0\nair.juggle=1\nground.velocity=-1,0\n'
                b+='[State 7010, lanciato]\ntype=VarSet\ntrigger1=var(20)=1\nv=21\nvalue=1\n'
                segno='projhit5 = 1' if k!=5 else 'movehit = 1 && var(21) && (enemynear,stateno=[5080,5081])'
                b+=f'[State 7010, segna]\ntype=VarSet\ntrigger1=var(21) && {segno} && var(10)=0\nv=10\nvalue=20\n[State 7010, stato]\ntype=VarSet\ntrigger1=var(21) && {segno} && var(11)=0\nv=11\nvalue=(enemynear,stateno)/50\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n[State -2, dura]\ntype=AssertSpecial\ntrigger1=1\nflag=roundnotover\nignorehitpause=1\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>150') for n in range(2))
                b=b.encode()
            open(D58+f'/{nome}.{e}','wb').write(b)
# Cinquantottesima sonda, "scatto0..13": P1 nello stesso fotogramma da' il colpo (riquadro stretto, da 6 a 37 davanti) e scatta. Il colpo si controlla prima o dopo il movimento?
# (distanza di P2, velocita', spinta attiva, il colpo parte n fotogrammi dopo lo scatto). Righe: 160+10*tempo del contatto (0 = mai); 160+x di P1 al contatto; 160+x di P1 alla fine; 160+x di P2 alla fine
SCATTO=[(20,40,0,0),(60,40,0,0),(20,40,1,0),(25,40,1,0),(60,40,1,0),(60,40,0,1),(20,-40,0,0),(35,12,1,0),(21,40,1,0),(19,40,1,0),(59,40,1,1),(60,40,1,2),(61,40,1,0),(58,40,1,0)]
if __name__=='__main__':
    for k,(dist,vel,spinta,ritardo) in enumerate(SCATTO):
        nome=f'scatto{k}'; D59=sys.argv[1]+'/'+nome; os.makedirs(D59,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n[Begin Action 7190]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\nClsn1: 1\n Clsn1[0] = 6,-60,37,0\n0,0,0,0,-1\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-20,{dist-20})\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, figura]\ntype=ChangeAnim\ntrigger1=time=0\nvalue=7190\n[State 7010, scatta]\ntype=VelSet\ntrigger1=time=5\nx={vel}\n[State 7010, frena]\ntype=VelSet\ntrigger1=time=6\nx=0\n'
                b+=f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time={5+ritardo}\nattr=S,NA\nhitflag=MAFD\ndamage=1\npausetime=0,0\nground.velocity=0,0\n'
                b+='[State 7010, dove]\ntype=VarSet\ntrigger1=movehit && var(10)=0\nv=11\nvalue=floor(pos x+.5)\n[State 7010, quando]\ntype=VarSet\ntrigger1=movehit && var(10)=0\nv=10\nvalue=time*10\n'
                b+='[State 7010, fine1]\ntype=VarSet\ntrigger1=time=30\nv=12\nvalue=floor(pos x+.5)\n[State 7010, fine2]\ntype=VarSet\ntrigger1=time=30\nv=13\nvalue=floor((enemynear,pos x)+.5)\n'
                b+='[Statedef -2]\n'+('' if spinta else '[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n')+'[State -2, niente]\ntype=Null\ntrigger1=1\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>31') for n in range(4))
                b=b.encode()
            open(D59+f'/{nome}.{e}','wb').write(b)
# Cinquantanovesima sonda, "giocol0..6": l'"air.juggle" di un HitDef conta? Dieci colpi uno ogni 6 fotogrammi su P2 che cade (15 punti in tutto).
# (juggle dello stato, air.juggle del colpo, chi colpisce: 0 P1, 1 un suo aiutante). Righe: 160+5*(colpi a segno)
GIOCOL=[(0,5,0),(4,5,0),(None,5,0),(4,0,0),(0,5,1),(0,20,0),(4,5,1)]
if __name__=='__main__':
    for k,(stato,colpo,aiutante) in enumerate(GIOCOL):
        nome=f'giocol{k}'; D60=sys.argv[1]+'/'+nome; os.makedirs(D60,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                j='' if stato is None else f'juggle={stato}\n'
                colpi='\n'.join(f'trigger{n+1}=time={10+6*n}' for n in range(10))
                hit='type=HitDef\n'+colpi+f'\nattr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,0\nground.velocity=0,-3\nair.velocity=0,-3\nair.juggle={colpo}\nfall=1\nfall.recover=0\nyaccel=.2\n'
                testa=capo40(7010)
                if aiutante:
                    b+=testa+'[State 7010, aiuto]\ntype=Helper\ntrigger1=time=1\nid=77\nstateno=7011\npos=0,0\npostype=p1\n'
                    altro=capo40(7011).replace('[Statedef 7011]\n','[Statedef 7011]\n'+j)
                    coda=altro+'[State 7011, colpo]\n'+hit
                else: b+=testa.replace('[Statedef 7010]\n','[Statedef 7010]\n'+j)+'[State 7010, colpo]\n'+hit; coda=''
                b+='[State 7010, conta]\ntype=VarSet\ntrigger1=time=80\nv=10\nvalue=5*((enemynear,lifemax)-(enemynear,life))\n'+coda
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>81')
                b=b.encode()
            open(D60+f'/{nome}.{e}','wb').write(b)
# Sessantesima sonda, "aiutov0..19": verso e posto di un aiutante creato con "postype" p1/p2, secondo chi guarda dove.
# (postype, facing o niente, voltati di spalle: 1 P2, 2 P1, 3 tutti e due; chi crea: 0 P1, 1 un aiutante di P1). Righe: 160+50*verso (1 destra); 160+x dell'aiutante (pos=20); 160+x di P2 dopo un colpo con ground.velocity=4
AIUTOV=[('p1',None,0,0),('p2',None,0,0),('p2',1,0,0),('p2',-1,0,0),('p2',None,1,0),('p2',1,1,0),('p2',None,0,1),('p1',None,1,1),
    ('front',None,2,0),('back',None,2,0),('left',None,2,0),('right',None,2,0),('left',-1,0,0),('p2',None,2,0),('p2',None,3,0),
    ('front',None,2,0,-20),('front',None,0,0,-20),('back',None,0,0),('right',None,2,0,-20),('right',None,0,0,-20)]
if __name__=='__main__':
    for k,(posto,verso,spalle,daaiuto,*altro) in enumerate(AIUTOV):
        dove=altro[0] if altro else 20; nome=f'aiutov{k}'; D61=sys.argv[1]+'/'+nome; os.makedirs(D61,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                if spalle&1: b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=2 && facing=-1\n'
                if spalle&2: b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=1 && facing=1\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                crea=f'type=Helper\nid=78\nstateno=7012\npos={dove},0\npostype={posto}\n'+('' if verso is None else f'facing={verso}\n')
                b+=capo40(7010)
                b+=('[State 7010, aiuto]\ntrigger1=time=1\ntype=Helper\nid=77\nstateno=7011\npos=0,0\npostype=p1\n' if daaiuto else '[State 7010, aiuto]\ntrigger1=time=3\n'+crea)
                b+='[State 7010, verso]\ntype=VarSet\ntrigger1=time=8\nv=10\nvalue=50*(helper(78),facing)\n[State 7010, posto]\ntype=VarSet\ntrigger1=time=8\nv=11\nvalue=floor((helper(78),pos x)+.5)\n'
                b+='[State 7010, spinto]\ntype=VarSet\ntrigger1=time=40\nv=12\nvalue=floor((enemynear,pos x)+.5)\n'
                b+=capo40(7011)+'[State 7011, aiuto]\ntrigger1=time=2\n'+crea
                b+=capo40(7012)+'[State 7012, colpo]\ntype=HitDef\ntrigger1=time=10\nattr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,0\nground.velocity=4,0\nground.hittime=12\nground.slidetime=5\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>41') for n in range(3))
                b=b.encode()
            open(D61+f'/{nome}.{e}','wb').write(b)
# Sessantunesima sonda, "proiev0..20": verso e posto di un proiettile fermo secondo "postype". Si misura dal colpo:
# P2 sta a 30 dal punto dove dovrebbe nascere il proiettile e si guarda da che parte viene spinto (ground.velocity=-4). (postype, spalle: 1 P2, 2 P1; pos; x di P2; velocita')
PROIEV=[('p1',0,40,20),('p1',2,-40,20),('p2',0,0,20),('p2',1,0,20),('p2',2,0,20),('front',0,-20,130),('front',2,-20,-130),('back',0,20,-130),('left',0,20,-130),('left',2,20,-130),('right',0,-20,130),('right',2,-20,130),('p2',0,-60,20,5),('p2',0,-60,20,-5),('p2',1,-60,20,5),('p2',1,-60,20,-5),('back',0,20,-60,5),('p1',2,60,-120,5),('p2',2,0,20),('back',2,20,60,5),('p2',3,-60,20,5)]
if __name__=='__main__':
    for k,(posto,spalle,dove,xp2,*vel) in enumerate(PROIEV):
        nome=f'proiev{k}'; D62=sys.argv[1]+'/'+nome; os.makedirs(D62,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n[Begin Action 7191]\nClsn1: 1\n Clsn1[0] = -15,-60,15,0\n0,0,0,0,-1\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,0,{xp2})\ny=0\n'
                if spalle&1: b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=2 && facing=-1\n'
                if spalle&2: b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=1 && facing=1\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','0')+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=3\nprojid=5\nprojanim=7191\npostype={posto}\noffset={dove},0\nvelocity={vel[0] if vel else 0},0\nprojhits=1\nprojremovetime=30\nprojremove=1\ndamage=1\nhitflag=MAFD\nattr=S,SP\npausetime=0,0\nground.velocity=-4,0\nground.hittime=20\nground.slidetime=10\n'
                b+='[State 7010, colpito]\ntype=VarSet\ntrigger1=time=40\nv=10\nvalue=20*((enemynear,lifemax)-(enemynear,life))\n[State 7010, spinto]\ntype=VarSet\ntrigger1=time=40\nv=11\nvalue=floor((enemynear,pos x)+.5)\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n[State -2, spinta]\ntype=VarSet\ntrigger1=movetype=H\nv=13\nvalue=floor(10*gethitvar(xvel)*facing)\n[State -2, porta]\ntype=VarSet\ntrigger1=teamside=1\nv=12\nvalue=enemynear,var(13)\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>41') for n in range(3))
                b=b.encode()
            open(D62+f'/{nome}.{e}','wb').write(b)
# Sessantaduesima sonda, "nasce0..16": dove appare e da che parte va un proiettile secondo "postype" (camera ferma, P1 in 0, P2 in 20). Il proiettile stesso e' il segno:
# in alto uno fermo, in basso uno che avanza di 10 punti (velocita' 5 che si dimezza). (postype, P1 girato a sinistra, pos; proj.doscale, yscale, lanciato da un aiutante)
NASCE=[('p1',0,-40),('p1',1,-40),('p2',0,-40),('p2',1,-40),('front',0,-40),('front',1,-40),('back',0,40),('back',1,40),('left',0,40),('left',1,40),('right',0,-40),('right',1,-40),
    ('p1',0,-40,1,2,0),('p1',0,-40,0,2,0),('p1',0,-40,0,1,1),('p1',0,-40,1,2,1),('p2',0,-40,0,1,1)]
if __name__=='__main__':
    for k,(posto,girato,dove,*altro) in enumerate(NASCE):
        conscala,grande,daaiuto=altro or (0,1,0)
        nome=f'nasce{k}'; D63=sys.argv[1]+'/'+nome; os.makedirs(D63,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')].replace('proj.doscale=0',f'proj.doscale={conscala}').replace('yscale=1',f'yscale={grande}')
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,0,20)\ny=0\n'
                if girato: b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=1 && facing=1\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'+capo40(7010).replace('7102','0')
                if daaiuto: b+='[State 7010, aiuto]\ntype=Helper\ntrigger1=time=1\nid=77\nstateno=7011\npos=0,0\npostype=p1\n'+capo40(7011).replace('7102','0')
                for m,(alto,vel) in enumerate([(-110,0),(-50,5)]):
                    b+=f'[State 7010, lancia{m}]\ntype=Projectile\ntrigger1=time=3\nprojid=5\nprojanim=7001\nprojscale=1,8\npostype={posto}\noffset={dove},{alto}\nvelocity={vel},0\nvelmul=.5,1\nprojhits=1\nprojremovetime=-1\nprojsprpriority=5\nprojpriority=1\ndamage=1\nhitflag=MAFD\nattr=S,SP\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b=b.encode()
            open(D63+f'/{nome}.{e}','wb').write(b)
# Sessantatreesima sonda, "scia0..22": i colori della scia (AfterImage). P1 corre di 6 punti a fotogramma, una copia ogni 4; poi Pause ferma tutto. Sfondo reso grigio 100 con BGPalFX.
# Si leggono i colori delle copie con scia.py. (figura: 0 verde 1 viola, righe dell'AfterImage;
# 'viola' = sfondo viola scuro; 'lento' = mezzo punto a fotogramma senza pausa, con length, timegap, framegap)
BASESCIA='palcolor=256\npalinvertall=0\npalbright=0,0,0\npalcontrast=256,256,256\npalpostbright=0,0,0\npaladd=0,0,0\npalmul=1,1,1\n'
SCIA=[(0,''),(1,''),(0,'trans=none\n'+BASESCIA),(0,'trans=add\n'+BASESCIA.replace('256,256,256','128,128,128')),(0,'trans=add1\n'+BASESCIA.replace('256,256,256','128,128,128')),(0,'trans=sub\n'+BASESCIA.replace('256,256,256','64,64,64')),
    (0,'trans=none\n'+BASESCIA.replace('palbright=0,0,0','palbright=40,0,80').replace('256,256,256','128,128,256').replace('palpostbright=0,0,0','palpostbright=0,20,30')),(1,'trans=none\n'+BASESCIA.replace('palbright=0,0,0','palbright=40,0,80').replace('256,256,256','128,128,256').replace('palpostbright=0,0,0','palpostbright=0,20,30')),
    (0,'trans=none\n'+BASESCIA.replace('paladd=0,0,0','paladd=10,10,25').replace('palmul=1,1,1','palmul=.65,.65,.75')),(0,'trans=none\n'+BASESCIA.replace('palcolor=256','palcolor=100')),(1,'trans=none\n'+BASESCIA.replace('palinvertall=0','palinvertall=1').replace('256,256,256','128,128,128')),
    (0,'trans=add1\npalcontrast=200,0,0\npalbright=10,10,10\n'),
    (0,'trans=none\n'+BASESCIA.replace('256,256,256','128,128,128'),'viola'),(0,'trans=add\n'+BASESCIA.replace('256,256,256','128,128,128'),'viola'),(0,'trans=add1\n'+BASESCIA.replace('256,256,256','128,128,128'),'viola'),(1,'trans=sub\n'+BASESCIA.replace('256,256,256','128,128,128'),'viola'),(0,'trans=addalpha\n'+BASESCIA.replace('256,256,256','128,128,128'),'viola'),
    (0,'trans=add1\npalcontrast=200,0,0\npalbright=10,10,10\n','viola'),(0,'trans=none\n'+BASESCIA,'lento',(60,1,30)),(0,'trans=none\n'+BASESCIA,'lento',(30,2,15)),(0,'trans=none\n'+BASESCIA,'lento',(59,1,20)),(0,'trans=none\n'+BASESCIA,'lento',(61,1,30)),(0,'trans=none\n'+BASESCIA,'lento',(20,1,7))]
if __name__=='__main__':
    for k,(figura,righe,*altro) in enumerate(SCIA):
        come=altro[0] if altro else ''; lung,salto,copie=altro[1] if len(altro)>1 else (36,1,4)
        nome=f'scia{k}'; D64=sys.argv[1]+'/'+nome; os.makedirs(D64,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                if figura: b=b.replace('xscale=1','xscale=5').replace('yscale=1','yscale=15')
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-120,140)\ny={-30 if figura else 0}\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                if figura: b+='[State 7000, viola]\ntype=ChangeAnim\ntrigger1=time=0 && teamside=1\nvalue=7001\n'
                b+=capo40(7010).replace('7102','7001' if figura else '0')
                b+='[State 7010, grigio]\ntype=BGPalFX\ntrigger1=time=0\ntime=3000\nmul=0,0,0\nadd=100,100,100\n[State 7010, scia]\ntype=AfterImage\ntrigger1=time=1\ntime=3000\nlength='+f'{lung}\ntimegap={salto}\nframegap={copie}\n'+righe
                b+='[State 7010, corre]\ntype=VelSet\ntrigger1=1\nx='+('.5' if come=='lento' else '6')+'\n[State 7010, ferma]\ntype=Pause\ntrigger1='+('0 && ' if come=='lento' else '')+'time=40\ntime=3000\n'
                if come=='viola': b+='[State 7010, fondo]\ntype=Explod\ntrigger1=time=0\nanim=7001\nid=99\npostype=left\npos=160,120\nscale=100,60\nsprpriority=-5\nbindtime=-1\nremovetime=-1\npausemovetime=-1\nownpal=1\npalfx.time=-1\npalfx.mul=128,128,128\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b=b.encode()
            open(D64+f'/{nome}.{e}','wb').write(b)
# Sessantaquattresima sonda, "blocco0..2": PosFreeze e cambio di stato nello stesso fotogramma. Lo stato nuovo parte da x=-50 (PosSet) con velocita' 4. 0 con PosFreeze, 1 senza, 2 PosFreeze senza PosSet
# Righe: 160+4*spostamento ai tempi 1, 2 e 5 dello stato nuovo
if __name__=='__main__':
    for k in range(3):
        nome=f'blocco{k}'; D65=sys.argv[1]+'/'+nome; os.makedirs(D65,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-50,100)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','0')+('' if k==1 else '[State 7010, fermo]\ntype=PosFreeze\ntrigger1=time=5\n')+'[State 7010, cambia]\ntype=ChangeState\ntrigger1=time=5\nvalue=7011\n'
                b+=capo40(7011).replace('7102','0').replace('velset=0,0','velset=4,0')+('' if k==2 else '[State 7011, posto]\ntype=PosSet\ntrigger1=time=0\nx=-50\n')
                b+=''.join(f'[State 7011, segna{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(4*(pos x+50)+.5)\n' for n,t in enumerate((1,2,5)))
                b+='[State 7011, basta]\ntype=VelSet\ntrigger1=time=6\nx=0\n[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7011 && time>7') for n in range(3))
                b=b.encode()
            open(D65+f'/{nome}.{e}','wb').write(b)
# Sessantacinquesima sonda, "elenco0..9": ChangeAnim2 a un'animazione che chi attacca non ha, con due personaggi diversi (P2 usa <nome>-2.def, con un altro file .air).
# P1 ha 58 animazioni comuni e poi 9100..9119, P2 le stesse 58 e poi 8000..8029. 0 di base (P2 e' nella 8005); 1 doppione nel file di P1 prima delle 9100; 2 doppione nel file di P2 prima delle 8000;
# 3 P2 nella 8025 (oltre la fine dell'elenco di P1); 4 come 0 poi P2 torna nei suoi stati e chiede un'animazione che non c'e'; 5 l'animazione che manca e' scritta nello Statedef; 6 ChangeAnim (non 2) che manca;
# 7 la 9105 ha un solo elemento; 8 p2stateno senza cambiare animazione; 9 come 4 ma ai suoi stati torna senza chiedere animazioni
# Righe: animazione di P2 (9100+n: 160+4n, 8000+n: 220+2n, la 0: 310, altre 300) ai tempi 8, 20, 45 di P1; 160+8*elemento ai tempi 8, 10, 12, 14, 18, 28, 45
if __name__=='__main__':
    for k in range(10):
        nome=f'elenco{k}'; D66=sys.argv[1]+'/'+nome; os.makedirs(D66,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def':
                b=b.replace(b'volo0',nome.encode())
                open(D66+f'/{nome}-2.def','wb').write(b.replace(f'{nome}.air'.encode(),f'{nome}-2.air'.encode()))
            if e=='air':
                doppia='[Begin Action 0]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,-1\n\n'
                def lista66(da,quante,elementi,durata): return ''.join(f'[Begin Action {da+n}]\n'+'Clsn2Default: 1\n Clsn2[0] = -10,-60,10,0\n'+f'0,0,0,0,{durata}\n'*elementi+'\n' for n in range(quante))
                b=b.decode().rstrip()+'\n\n'
                open(D66+f'/{nome}-2.air','w').write(b+(doppia if k==2 else '')+lista66(8000,30,4,10))
                b=(b+(doppia if k==1 else '')+lista66(9100,20,1 if k==7 else 8,7)).encode()
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+=f'[State 7000, parte]\ntype=ChangeAnim\ntrigger1=teamside=2 && time=184\nvalue={8025 if k==3 else 8005}\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+colpo40(7010,5,'MAFD')+'p2stateno=7018\n'
                a='(enemynear,anim)'
                b+=''.join(f'[State 7010, segna{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=ifelse({a}>=9100 && {a}<9200,4*({a}-9100),ifelse({a}>=8000 && {a}<8100,60+2*({a}-8000),ifelse({a}=0,150,140)))\n' for n,t in enumerate((8,20,45)))
                b+=''.join(f'[State 7010, segna{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=8*(enemynear,animelemno(0))\n' for n,t in enumerate((8,10,12,14,18,28,45),3))
                b+='[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nvelset=0,0\nctrl=0\n'+('anim=9876\n' if k==5 else '')
                if k not in (5,8): b+=f'[State 7018, anima]\ntype=ChangeAnim{"" if k==6 else 2}\ntrigger1=time=0\nvalue=9876\n'
                b+=f'[State 7018, torna]\ntype=SelfState\ntrigger1=time={6 if k in (4,9) else 100}\nvalue=7017\n[Statedef 7017]\ntype=S\nmovetype=I\nphysics=N\nctrl=0\n'
                b+=f'[State 7017, anima]\ntype=ChangeAnim\ntrigger1=time={0 if k==4 else 9999}\nvalue=9876\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>46') for n in range(10))
                b=b.encode()
            open(D66+f'/{nome}.{e}','wb').write(b)
# Sessantaseiesima sonda, "margine0..7": la telecamera tiene conto di Width? P1 corre verso il bordo. 0 senza Width; 1 edge=40,0; 2 player=40,0; 3 value=40; 4 all'indietro con edge=0,40;
# 5 come 3 ma a scatti di PosAdd; 6 come 1 ma Width solo fino al tempo 70; 7 come 1 ma corre all'indietro (il davanti guarda l'altro lato)
# Righe: 160+telecamera/2 e 160+(x di P1)/2 ai tempi 45, 60, 75, 90, 105 dello stato, dopo una corsa di 30 fotogrammi
if __name__=='__main__':
    for k in range(8):
        nome=f'margine{k}'; D67=sys.argv[1]+'/'+nome; os.makedirs(D67,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,0,40)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','0')
                b+='[State 7010, corre]\n'+('type=PosAdd\ntrigger1=time<30 && time%3=0\nx=18\n' if k==5 else f'type=VelSet\ntrigger1=1\nx=ifelse(time<30,{-6 if k in (4,7) else 6},0)\n')
                larga={1:'edge=40,0',2:'player=40,0',3:'value=40',4:'edge=0,40',5:'value=40',6:'edge=40,0',7:'edge=40,0'}.get(k)
                if larga: b+=f'[State 7010, larga]\ntype=Width\ntrigger1={"time<70" if k==6 else 1}\n{larga}\n'
                for n,t in enumerate((45,60,75,90,105)):
                    b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(camerapos x/2+.5)\n[State 7010, b{n}]\ntype=VarSet\ntrigger1=time={t}\nv={15+n}\nvalue=floor(pos x/2+camerapos x/2+.5)\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>106') for n in range(10))
                b=b.encode()
            open(D67+f'/{nome}.{e}','wb').write(b)
# Sessantasettesima sonda, "schizzo0..21": dove nasce la scintilla del colpo (sparkno propria senza fine, sparkxy = -20,-72), con larghezze ground 25/40 e air 15/30 (davanti/dietro).
# 0 P1 a sinistra; 1 come 0 con P2 girato di spalle; 2 P1 a destra; 3 come 2 con P2 di spalle; 4 sparkxy=30; 5 P1 colpisce dando le spalle a P2; 6 P2 in aria (type A); 7 P2 con Width player=50;
# 8 proiettile con P1 a sinistra; 9 proiettile con P1 a destra; 10 P1 e P2 nello stesso punto; 11 P2 lontano e P1 di spalle a destra
# 12 proiettile alto 30; 13 scintilla comune (sparkno=2); 14 scala 2x3 (P1 e P2, che sono lo stesso file); 15 P2 in alto di 40; 16 P1 in alto di 40; 17 come 14 senza fermarsi a terra; 18 proiettile con projscale=2,3; 19 come 8 con scala 2x3; 20 e 21 scintille comuni 2 e 71 fermate da una pausa (si confrontano a occhio)
# Si legge con schizzo.py: posto e grandezza della macchia viola; P2 sta a 30 (o a -30 se P1 e' a destra)
if __name__=='__main__':
    for k in range(22):
        nome=f'schizzo{k}'; D68=sys.argv[1]+'/'+nome; os.makedirs(D68,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                for m,v in (('ground.front',25),('ground.back',40),('air.front',15),('air.back',30)): b=re.sub(re.escape(m)+r' *= *\d+',f'{m}={v}',b)
                destra=k in (2,3,9,11); x1=(70 if destra else -70); x2=(30 if k!=11 else -60)*(-1 if destra and k!=11 else 1)
                if k==10: x1=x2=30
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,{x1},{x2})\ny=0\n[State 7000, verso]\ntype=Turn\ntrigger1=time=150 && facing!=ifelse(teamside=1,{-1 if destra else 1},{1 if destra else -1})\n'
                if k in (14,17,19): b=re.sub(r'yscale *= *[\d.]+','yscale=3',re.sub(r'xscale *= *[\d.]+','xscale=2',b))
                if k in (15,16): b=b.replace('\ny=0\n',f'\ny=ifelse(teamside={2 if k==15 else 1},-40,0)\n')
                if k in (1,3): b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=2 && time=160\n'
                if k in (5,11): b+='[State 7000, spalle]\ntype=Turn\ntrigger1=teamside=1 && time=160\n'
                if k==6: b+='[State 7000, aria]\ntype=StateTypeSet\ntrigger1=teamside=2 && time=160\nstatetype=A\n'
                if k==7: b+='[State 7000, larga]\ntype=Width\ntrigger1=teamside=2\nplayer=50,50\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                s=f'sparkno={2 if k in (13,20) else 71 if k==21 else "S7001"}\nsparkxy={30 if k==4 else -20},-72\n'
                if k in (8,9,12,18,19): b+=capo40(7010).replace('7102','0')+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=5\nprojanim=7102\nprojhits=1\nprojremove=1\nprojremovetime=3\noffset=20,{-30 if k==12 else 0}\nprojscale={'2,3' if k==18 else '1,1'}\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=1\npausetime=0,0\nground.hittime=12\nground.velocity=0,0\nair.velocity=0,0\n{s}'
                else: b+=capo40(7010)+colpo40(7010,5,'MAFD')+'air.velocity=0,0\n'+s+('[State 7010, ferma]\ntype=Pause\ntrigger1=time=9\ntime=3000\n' if k>19 else '')
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b=b.encode()
            open(D68+f'/{nome}.{e}','wb').write(b)
# Sessantottesima sonda, "conto0..5": quanto resta a schermo "N HITS". P1 da' due colpi (tempi 5 e 15), P2 resta movetype=H per 180 fotogrammi, poi movetype=I senza comandi per 180, poi coi comandi.
# 0 cosi'; 1 P2 e' libero coi comandi gia' dopo 30; 2 P2 H per 30 poi I senza comandi; 3 come 0 ma un terzo colpo al tempo 120; 4 come 3 ma al tempo 65; 5 come 0 ma colpisce P2 (scritta a destra).
# Il segno viola (riga 1) sta a -100 finche' P2 e' H, a 0 quando e' I senza comandi, a 100 coi comandi. Si filma con conto.sh
if __name__=='__main__':
    for k in range(6):
        nome=f'conto{k}'; D69=sys.argv[1]+'/'+nome; os.makedirs(D69,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                h,libero={0:(180,360),1:(30,30),2:(30,360),3:(180,360),4:(180,360),5:(180,360)}[k]
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+''.join(colpo40(7010,t,'MAFD')+'p2stateno=7018\n' for t in {3:(5,15,120),4:(5,15,65)}.get(k,(5,15)))
                b+=f'[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nanim=0\nvelset=0,0\nctrl=0\n[State 7018, via]\ntype=ChangeState\ntrigger1=time={h}\nvalue=7019\n'
                b+=f'[Statedef 7019]\ntype=S\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n[State 7019, libero]\ntype=CtrlSet\ntrigger1=time>={libero-h}\nvalue=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+ifelse((enemynear,stateno)=7018,-100,ifelse((enemynear,ctrl),100,0))').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>16')
                if k==5: b=b.replace('teamside=1','teamside=9').replace('teamside=2','teamside=1').replace('teamside=9','teamside=2')
                b=b.encode()
            open(D69+f'/{nome}.{e}','wb').write(b)
# Sessantanovesima sonda, "sblocca0..9": P2 colpito mentre e' fermo per una pausa di P1 (durata e movetime 80, colpo 10 fotogrammi dopo). Si muove subito o aspetta la fine?
# 0 SuperPause, pausetime 0,20; 1 Pause, uguale; 2 SuperPause, pausetime 0,0; 3 SuperPause, colpo in aria con caduta; 4 SuperPause con p2stateno (stato di P1 che si muove di 1 a fotogramma);
# 5 SuperPause, colpo di un proiettile; 6 come 0 ma il colpo e' parato (P2 in guardia); 7 come 2 e un secondo colpo dopo altri 30; 8 come 4 ma con Pause; 9 come 4 con p2getp1state=0
# Righe: 160+spostamento di P2 ai tempi 12, 20, 32, 45, 60, 85, 110 di P1; 100+(stato di P2 meno 5000) al 32 e al 60 (se fuori da 5000-5160: 250, stato 7018: 260); 160+tempo nello stato al 45
if __name__=='__main__':
    for k in range(10):
        nome=f'sblocca{k}'; D70=sys.argv[1]+'/'+nome; os.makedirs(D70,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                if k==6: b=b.replace('type=S\nmovetype=I','type=S\nmovetype=I')+'[State 7000, para]\ntype=ChangeState\ntrigger1=teamside=2 && time=150\nvalue=130\n'
                pausa=f'[State 7010, pausa]\ntype={"Pause" if k in (1,8) else "SuperPause"}\ntrigger1=time=1\ntime=80\nmovetime=80\n'+('' if k in (1,8) else 'anim=-1\nsound=-1\ndarken=0\n')
                extra='pausetime=0,'+('20' if k in (0,1,6) else '0')+'\nground.hittime=40\nground.slidetime=40\nground.velocity=-2,0\nair.velocity=-2,-4\nair.hittime=40\nguard.velocity=-2\nguardflag=MA\nguard.pausetime=0,20\n'
                if k==3: extra=extra.replace('ground.velocity=-2,0','ground.velocity=-2,-4')+'fall=1\n'
                if k in (4,8,9): extra+='p2stateno=7018\n'+('p2getp1state=0\n' if k==9 else '')
                def c70(t): return f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time={t}\nattr=S,HA\nhitflag=MAFD\ndamage=1\n{extra}'
                b+=capo40(7010)+pausa+(f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojanim=7102\nprojhits=1\nprojremove=1\nprojremovetime=20\nsupermovetime=100\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=1\n{extra}' if k==5 else c70(11)+(c70(41) if k==7 else ''))
                for n,t in enumerate((12,20,32,45,60,85,110)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor((enemynear,pos x)+camerapos x+20.5)\n'
                for n,t in ((7,32),(8,60)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=ifelse((enemynear,stateno)=7018,100,ifelse((enemynear,stateno)>=5000 && (enemynear,stateno)<=5160,(enemynear,stateno)-5060,90))\n'
                b+='[State 7010, a9]\ntype=VarSet\ntrigger1=time=45\nv=19\nvalue=ifelse((enemynear,time)>120,120,(enemynear,time))\n'
                b+='[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nanim=0\nvelset=0,0\nctrl=0\n[State 7018, va]\ntype=PosAdd\ntrigger1=1\nx=-1\n[State 7018, torna]\ntype=SelfState\ntrigger1=time=150\nvalue=0\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>111') for n in range(10))
                b=b.encode()
            open(D70+f'/{nome}.{e}','wb').write(b)
# Settantesima sonda, "dopomorte0..9": colpo mortale al tempo 11 e altri colpi, quando P2 e' ancora in piedi. Che animazione, che caduta e che spinta ha?
# 0 mortale fermo, secondo colpo (animtype light, spinta 0,0) dopo 10 e terzo (medium, 0,-5) dopo altri 10; 1 come 0 ma il mortale spinge -3,0; 2 come 0, pausetime 0,3 (P2 parte prima)
# 3 come 0 ma tutti "ground.type=low"; 4 come 0 ma senza colpo mortale (confronto); 5 secondo colpo hard; 6 secondo con forcenofall; 7 mortale con fall=1; 8 come 0 con pausetime 0,20 e secondo dopo 30; 9 mortale con spinta 0,-2
# 10 nessun mortale, il primo ha fall=1 e gli altri no; 11 come 10 ma il secondo ha forcenofall
# Righe: animazione di P2 (meno 5000) ai tempi 15, 25, 35, 50; gethitvar(fall)*40+stato/5030 al 15 e al 25; 160+10*gethitvar(yvel) al 15, 25, 35; 160+y di P2 al 50
if __name__=='__main__':
    for k in range(12):
        nome=f'dopomorte{k}'; D71=sys.argv[1]+'/'+nome; os.makedirs(D71,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                pausa=3 if k==2 else 20; tipo='low' if k==3 else 'high'; b+=capo40(7010)
                secondo=41 if k==8 else 21
                for t,danno,at,vel,altro in ((11,1 if k in (4,10,11) else 5000,'light','-3,0' if k==1 else '0,-2' if k==9 else '0,0','fall=1\n' if k in (7,10,11) else ''),(secondo,1,'hard' if k==5 else 'light','0,0','forcenofall=1\n' if k in (6,11) else ''),(secondo+10,1,'medium','0,-5','')):
                    b+=f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time={t}\nattr=S,HA\nhitflag=MAFD\ndamage={danno}\nanimtype={at}\nground.type={tipo}\npausetime=0,{pausa}\nground.hittime=9\nground.slidetime=9\nground.velocity={vel}\nair.velocity=0,-5\n{altro}'
                for n,t in enumerate((15,25,35,50)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=(enemynear,anim)-5000\n'
                for n,t in ((4,15),(5,25)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=(enemynear,gethitvar(fall))*40+ifelse((enemynear,stateno)>=5030,80,0)\n'
                for n,t in ((6,15),(7,25),(8,35)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(10*(enemynear,gethitvar(yvel))+.5)\n'
                b+='[State 7010, a9]\ntype=VarSet\ntrigger1=time=50\nv=19\nvalue=floor((enemynear,pos y)+.5)\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>51') for n in range(10))
                b=b.encode()
            open(D71+f'/{nome}.{e}','wb').write(b)
# Settantunesima sonda, "vuoto0..9": la spinta fra i due quando a uno (o a entrambi) manca il riquadro Clsn2. P1 a -60, P2 a -50, senza spinta fino al tempo 10.
# 0 riquadri a entrambi; 1 P2 senza; 2 P2 senza e sdraiato (L); 3 P1 senza; 4 nessuno dei due; 5 P2 senza e poi col riquadro dal tempo 30; 6 P2 col riquadro ma sdraiato;
# 7 P2 senza, P1 lo attraversa a 8 a fotogramma partendo da -160; 8 come 7 ma P2 sdraiato; 9 come 7 ma P2 col riquadro
# Righe: 160+posizione di P2 (+20) ai tempi 11, 12, 14, 20, 40; 160+posizione di P1 (+20) agli stessi tempi
if __name__=='__main__':
    for k in range(10):
        nome=f'vuoto{k}'; D72=sys.argv[1]+'/'+nome; os.makedirs(D72,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b=b'[Begin Action 7300]\n0,0,0,0,-1\n\n[Begin Action 7301]\nClsn2: 1\n Clsn2[0] = -12,-90,12,0\n0,0,0,0,-1\n\n'+b
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                p1=-160 if k>=7 else -60
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<=200\nx=ifelse(teamside=1,{p1},-50)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=time=200\nvalue=ifelse(teamside=1,7010,7011)\n'
                a1=7300 if k in (3,4) else 7301; a2=7300 if k in (1,2,4,5,7,8) else 7301; t2='L' if k in (2,6,8) else 'S'
                b+=f'[Statedef 7010]\ntype=S\nmovetype=I\nphysics=N\nanim={a1}\nvelset={8 if k>=7 else 0},0\nctrl=0\n'
                for n,t in enumerate((11,12,14,20,40)):
                    b+=f'[State 7010, a]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor((enemynear,pos x)+camerapos x+20.5)\n[State 7010, b]\ntype=VarSet\ntrigger1=time={t}\nv={15+n}\nvalue=floor(pos x+camerapos x+20.5)+(time<20)*60\n'
                b+=f'[Statedef 7011]\ntype={t2}\nmovetype=I\nphysics=N\nanim={a2}\nvelset=0,0\nctrl=0\n[State 7011, niente]\ntype=Null\ntrigger1=1\n'
                if k==5: b+='[State 7011, box]\ntype=ChangeAnim\ntrigger1=time=30\nvalue=7301\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=stateno=7000 || time<10\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>41') for n in range(10))
                b=b.encode()
            open(D72+f'/{nome}.{e}','wb').write(b)
# Settantaduesima sonda, "richiude0..9": i due sono lontani (telecamera allargata) e la telecamera smette di seguire P2 (ScreenBound value=1, movecamera=0,0). Come si richiude lo zoom, e chi viene trascinato?
# P1 a 90, P2 a -320, fermi per 200 fotogrammi; dal tempo 1 al tempo 8 (0) o per sempre (1) P2 non e' seguito; 2 come 0 con anche PosFreeze di P2; 3 come 2 ma P2 e' a 190 d'altezza; 4 come 1 con value=0 (P2 libero)
# 5 nessun ScreenBound, P2 torna di colpo a -100; 6 come 3 ma senza PosFreeze e per sempre; 7 come 1 con P1 a 0 e P2 a -400; 8 come 1 con tutti e due non seguiti; 9 come 2 ma per sempre
# Righe: 230+x di P1-90 ai tempi 4, 9, 20, 50; 220+camerapos x/2 ai tempi 4, 9, 20, 50; 160+(larghezza inquadrata-320)/2 al 9 e al 50
if __name__=='__main__':
    for k in range(10):
        nome=f'richiude{k}'; D73=sys.argv[1]+'/'+nome; os.makedirs(D73,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                x1,x2=(0,-400) if k==7 else (90,-320)
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<60\nx=ifelse(teamside=1,{x1},{x1}-60)-camerapos x\ny=0\n[State 7000, va]\ntype=PosAdd\ntrigger1=time>=60\nx=ifelse(teamside=1,ifelse(pos x+camerapos x>{x1},-2,0),ifelse(pos x+camerapos x>{x2},4,0))\n[State 7000, su]\ntype=PosSet\ntrigger1=teamside=2 && time>{60 if k in (3,6) else 9999}\ny=-190\n[State 7000, via]\ntype=ChangeState\ntrigger1=time=300\nvalue=ifelse(teamside=1,7010,7011)\n'
                b+='[Statedef 7010]\ntype=S\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n'
                for n,t in enumerate((4,9,20,50)):
                    b+=f'[State 7010, a]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(pos x+camerapos x+.5)+{160-x1}\n[State 7010, b]\ntype=VarSet\ntrigger1=time={t}\nv={14+n}\nvalue=floor((camerapos x)/2+60.5)\n'
                for n,t in ((8,9),(9,50)): b+=f'[State 7010, c]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor((frontedgedist+backedgedist-320)/2)\n'
                if k==8: b+='[State 7010, fuori]\ntype=ScreenBound\ntrigger1=time>=1\nvalue=1\nmovecamera=0,0\n'
                b+='[Statedef 7011]\ntype=S\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n[State 7011, niente]\ntype=Null\ntrigger1=1\n'
                if k!=5: b+=f'[State 7011, fuori]\ntype=ScreenBound\ntrigger1=time>=1{" && time<=8" if k in (0,2,3) else ""}\nvalue={0 if k==4 else 1}\nmovecamera=0,0\n'
                if k in (2,3,9): b+=f'[State 7011, ferma]\ntype=PosFreeze\ntrigger1=time>=1{" && time<=8" if k in (2,3) else ""}\nvalue=1\n'
                if k==5: b+='[State 7011, salta]\ntype=PosAdd\ntrigger1=time=1\nx=-220\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>51') for n in range(10))
                b=b.encode()
            open(D73+f'/{nome}.{e}','wb').write(b)
# Settantatreesima sonda, "tirato0..7": come "richiude", ma si guarda dove finisce P2, che la telecamera non segue piu' in orizzontale (ScreenBound value=1, movecamera=0,1).
# 0 per 8 fotogrammi con PosFreeze, a 190 d'altezza (Alberich, stato 1027); 1 senza PosFreeze; 2 come 0 a terra; 3 come 0 con movecamera=0,0; 4 come 0 per sempre; 5 come 1 a terra; 6 come 0 con PosAdd x=15 al tempo 1; 7 come 6 e poi si allontana dal bordo di 1,6 a fotogramma
# Righe: 160+(x di P2+320)/2 ai tempi 2, 3, 4, 6, 9, 10, 12, 20, 50; 220+camerapos x/2 al 50
if __name__=='__main__':
    for k in range(8):
        nome=f'tirato{k}'; D74=sys.argv[1]+'/'+nome; os.makedirs(D74,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]; alto=k not in (2,5); fine='' if k==4 else ' && time<=8'
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<60\nx=ifelse(teamside=1,90,30)-camerapos x\ny=0\n[State 7000, va]\ntype=PosAdd\ntrigger1=time>=60\nx=ifelse(teamside=1,0,ifelse(pos x+camerapos x>-320,4,0))\n'
                if alto: b+='[State 7000, su]\ntype=PosSet\ntrigger1=teamside=2 && time>60\ny=-190\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=time=300\nvalue=ifelse(teamside=1,7010,7011)\n[Statedef 7010]\ntype=S\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n'
                for n,t in enumerate((2,3,4,6,9,10,12,20,50)): b+=f'[State 7010, a]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(((enemynear,pos x)+camerapos x+320)/2+.5)\n'
                b+='[State 7010, b]\ntype=VarSet\ntrigger1=time=50\nv=19\nvalue=floor((camerapos x)/2+60.5)\n'
                b+=f'[Statedef 7011]\ntype=A\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n[State 7011, fuori]\ntype=ScreenBound\ntrigger1=time>=1{fine}\nvalue=1\nmovecamera=0,{0 if k==3 else 1}\n'
                if k in (6,7): b+='[State 7011, piu]\ntype=PosAdd\ntrigger1=time=1\nx=-15\n'
                if k not in (1,5): b+=f'[State 7011, ferma]\ntype=PosFreeze\ntrigger1=time>=1{fine}\nvalue=1\n'
                if k==7: b+='[State 7011, via]\ntype=VelSet\ntrigger1=time=9\nx=-1.6\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>51') for n in range(10))
                b=b.encode()
            open(D74+f'/{nome}.{e}','wb').write(b)
# Settantaquattresima sonda, "strappo0..9": P1 fermo a 90 al bordo destro, P2 (a -100) scappa a sinistra con VelSet. Chi viene trascinato mentre lo zoom si apre?
# 0 a 6; 1 a 9; 2 a 15; 3 a 30; 4 a 9 e a 190 d'altezza; 5 a 9, 20 fotogrammi in la' e 20 indietro; 6 come 5 in alto; 7 di colpo (PosAdd -220); 8 come 7 ma P1 a 0 (non al bordo); 9 a 9 salendo di 6 a fotogramma
# Righe: 230+(x di P1-90) ai tempi 5, 15, 30, 60; 160+(x di P2+320)/2 agli stessi tempi; 220+camerapos x/2 ai tempi 15 e 60
if __name__=='__main__':
    for k in range(10):
        nome=f'strappo{k}'; D75=sys.argv[1]+'/'+nome; os.makedirs(D75,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]; x1=0 if k==8 else 90; v={0:6,2:15,3:30,7:0,8:0}.get(k,9)
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<150\nx=ifelse(teamside=1,{x1},{x1}-190)-camerapos x\ny=0\n'
                if k in (4,6): b+='[State 7000, su]\ntype=PosSet\ntrigger1=teamside=2 && time>20\ny=-190\n'
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=time=200\nvalue=ifelse(teamside=1,7010,7011)\n[Statedef 7010]\ntype=S\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n'
                for n,t in enumerate((5,15,30,60)): b+=f'[State 7010, a]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor(pos x+camerapos x+.5)+{160-x1}\n[State 7010, b]\ntype=VarSet\ntrigger1=time={t}\nv={14+n}\nvalue=floor(((enemynear,pos x)+camerapos x+320)/2+.5)\n'
                for n,t in ((8,15),(9,60)): b+=f'[State 7010, c]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=floor((camerapos x)/2+60.5)\n'
                b+=f'[Statedef 7011]\ntype=A\nmovetype=I\nphysics=N\nvelset=0,0\nctrl=0\n[State 7011, scappa]\ntype=VelSet\ntrigger1=time=1\nx=-{v}*facing\ny={-6 if k==9 else 0}\n[State 7011, basta]\ntype=VelSet\ntrigger1=time=21\nx={9 if k in (5,6) else 0}*facing\ny=0\n[State 7011, fine]\ntype=VelSet\ntrigger1=time=41\nx=0\n'
                if k in (7,8): b+='[State 7011, salta]\ntype=PosAdd\ntrigger1=time=1\nx=-220*facing\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>61') for n in range(10))
                b=b.encode()
            open(D75+f'/{nome}.{e}','wb').write(b)
# Settantacinquesima sonda, "balzo0..5": dove si trova chi rimbalza a terra. 0 colpo di P1 da terra con caduta (-4,-6); 1 come 0 con yvelocity di caduta -4,5; 2 a colpirlo e' un proiettile; 3 come 0 ma P1 cambia stato mentre P2 e' a terra;
# 4 come 2 con pausetime 0,0 e colpi ripetuti; 5 come 0 con P1 e P2 vicini al bordo destro
# Righe: 160+2*y di P2 quando il suo stato 5101 e' al tempo 1, 2, 5; 160+4*(x di P2 - x all'inizio di 5100) agli stessi tempi; 160+4*(la stessa differenza) al tempo 1 e 3 di 5100; 160+x finale di P2 - x di inizio 5100; 160+durata di 5101
if __name__=='__main__':
    for k in range(6):
        nome=f'balzo{k}'; D76=sys.argv[1]+'/'+nome; os.makedirs(D76,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b=re.sub(rb'(?s)(Action 5100\].*?0,0,0,0),-1',rb'\1,4',b)
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]; dx=120 if k==5 else 0
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,{-60+dx},{-20+dx})\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                colpo=f'attr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,{0 if k==4 else 5}\nground.type=high\nground.hittime=20\nground.slidetime=20\nground.velocity=-4,-6\nair.velocity=-4,-6\nfall=1\nfall.recover=0\n'+('fall.yvelocity=-4.5\n' if k==1 else '')
                pro=lambda t: f'[State 7010, lancia]\ntype=Projectile\ntrigger1={t}\nprojanim=7102\nprojhits=1\nprojremove=1\nprojremovetime=20\noffset=20,0\nvelocity=0,0\n'+colpo
                b+=capo40(7010)+(pro('time=11') if k==2 else pro('time>=11 && time<20') if k==4 else '[State 7010, colpo]\ntype=HitDef\ntrigger1=time=11\n'+colpo)
                b+='[State 7010, x0]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5100 && (enemynear,time)<=1 && var(30)=0\nv=31\nvalue=floor(4*((enemynear,pos x)+camerapos x)+.5)\n[State 7010, x1]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5100 && (enemynear,time)<=1\nv=30\nvalue=1\n'
                for n,t in enumerate((1,2,5)): b+=f'[State 7010, y]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5101 && (enemynear,time)={t}\nv={10+n}\nvalue=floor(2*(enemynear,pos y)+.5)\n[State 7010, x]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5101 && (enemynear,time)={t}\nv={13+n}\nvalue=floor(4*((enemynear,pos x)+camerapos x)+.5)-var(31)\n'
                for n,t in ((6,2),(7,3)): b+=f'[State 7010, z]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5100 && (enemynear,time)={t}\nv={10+n}\nvalue=floor(4*((enemynear,pos x)+camerapos x)+.5)-var(31)\n'
                b+='[State 7010, f]\ntype=VarSet\ntrigger1=time=160\nv=18\nvalue=floor(((enemynear,pos x)+camerapos x)+.5)-var(31)/4\n[State 7010, d]\ntype=VarAdd\ntrigger1=(enemynear,stateno)=5101\nv=19\nvalue=1\n'
                if k==3: b=b.replace('[State 7010, f]','[State 7010, cambia]\ntype=StateTypeSet\ntrigger1=(enemynear,stateno)=5100\nmovetype=I\n[State 7010, f]')
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>161') for n in range(10))
                b=b.encode()
            open(D76+f'/{nome}.{e}','wb').write(b)
# Settantaseiesima sonda, "largo2_0..9": quanto si spingono due corpi con Width. P1 sta fermo a -20, P2 viene messo ogni fotogramma a 5 da lui (0..7) e si misura dove finiscono
# P1 ha: 0 niente; 1 value=15,0; 2 player=15,0; 3 edge=15,0; 4 player=0,15; 5 player=-5,0; 6 value=0,0; 7 player=15,0 su P1 e su P2; 8 come 1 ma in aria; 9 come 1 con P2 dietro a P1
# Righe: 160+2*distanza fra i due; 160+x P1; 160+x P2; frontedgebodydist/2; backedgebodydist/2; p2bodydist x+160
if __name__=='__main__':
    for k in range(10):
        nome=f'largo2_{k}'; D77=sys.argv[1]+'/'+nome; os.makedirs(D77,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b=b'[Begin Action 7301]\nClsn2: 1\n Clsn2[0] = -12,-90,12,0\n0,0,0,0,-1\n\n'+b
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                p2=-15 if k!=9 else -25; y=-60 if k==8 else 0
                larga={0:'',1:'value=15,0',2:'player=15,0',3:'edge=15,0',4:'player=0,15',5:'player=-5,0',6:'value=0,0',7:'player=15,0',8:'value=15,0',9:'value=0,15'}[k]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','7301')+f'[State 7010, posto]\ntype=PosSet\ntrigger1=time=1\nx=ifelse(teamside=1,-20,{p2})\ny={y}\n'
                if k==8: b+='[State 7010, aria]\ntype=StateTypeSet\ntrigger1=1\nstatetype=A\n'
                if larga: b+='[State 7010, larga]\ntype=Width\ntrigger1='+('1' if k==7 else 'teamside=1')+'\n'+larga+'\n'
                b+='[Statedef -2]\n'
                b+=''.join(punto(n+1,40+14*n,v).replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>30') for n,v in enumerate(['160+2*((enemynear,pos x)-pos x)','160+pos x','160+(enemynear,pos x)','frontedgebodydist/2','backedgebodydist/2','160+p2bodydist x']))
                b=b.encode()
            open(D77+f'/{nome}.{e}','wb').write(b)
# Settantasettesima sonda, "stretti0..9": quanto si spingono due corpi vicini secondo la distanza e il modo in cui ci sono arrivati. P1 sta fermo a -20, P2 viene messo ogni fotogramma a 5 da lui (0..7) e si misura dove finiscono
# distanza: 0 10, 1 20, 2 30, 3 -10; 4 e 5 come 0 e 1 ma senza spinta fino al tempo 10; 6 P2 si sposta un fotogramma dopo P1; 7 P1 arriva correndo a 8; 8 P1 corre a 3; 9 PosAdd invece di PosSet
# Righe: 160+2*distanza fra i due; 160+x P1; 160+x P2; frontedgebodydist/2; backedgebodydist/2; p2bodydist x+160
if __name__=='__main__':
    for k in range(10):
        nome=f'stretti{k}'; D78=sys.argv[1]+'/'+nome; os.makedirs(D78,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b=b'[Begin Action 7301]\nClsn2: 1\n Clsn2[0] = -12,-90,12,0\n0,0,0,0,-1\n\n'+b
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                d={1:20,2:30,3:-10,5:20}.get(k,10); p2=-20+d
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','7301')
                if k in (7,8): b+=f'[State 7010, corre]\ntype=VelSet\ntrigger1=teamside=1\nx=ifelse(time<20,{8 if k==7 else 3},0)\n'
                elif k==9: b+=f'[State 7010, posto]\ntype=PosAdd\ntrigger1=time=1\nx=ifelse(teamside=1,40,10)\n'
                elif k==6: b+=f'[State 7010, posto]\ntype=PosSet\ntrigger1=time=teamside\nx=ifelse(teamside=1,-20,{p2})\n'
                else: b+=f'[State 7010, posto]\ntype=PosSet\ntrigger1=time=1\nx=ifelse(teamside=1,-20,{p2})\n'
                b+='[Statedef -2]\n'+('[State -2, spinta]\ntype=PlayerPush\ntrigger1=stateno=7010 && time<10\nvalue=0\n' if k in (4,5) else '')
                b+=''.join(punto(n+1,40+14*n,v).replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>30') for n,v in enumerate(['160+2*((enemynear,pos x)-pos x)','160+pos x','160+(enemynear,pos x)','frontedgebodydist/2','backedgebodydist/2','160+p2bodydist x']))
                b=b.encode()
            open(D78+f'/{nome}.{e}','wb').write(b)
# Settantottesima sonda, "addosso0..9": quanto si spingono due corpi vicini secondo la distanza e il modo in cui ci sono arrivati. P1 sta fermo a -20, P2 viene messo ogni fotogramma a 5 da lui (0..7) e si misura dove finiscono
# distanza: 0, 1, 3, 7, 9, -1, -3, -7, 5 senza spinta fino al tempo 10, 5 con P1 spostato un fotogramma prima
# Righe: 160+2*distanza fra i due; 160+x P1; 160+x P2; frontedgebodydist/2; backedgebodydist/2; p2bodydist x+160
if __name__=='__main__':
    for k in range(10):
        nome=f'addosso{k}'; D79=sys.argv[1]+'/'+nome; os.makedirs(D79,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b=b'[Begin Action 7301]\nClsn2: 1\n Clsn2[0] = -12,-90,12,0\n0,0,0,0,-1\n\n'+b
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                d=[0,1,3,7,9,-1,-3,-7,5,5][k]; p2=-20+d
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','7301')
                if k in (): b+=f'[State 7010, corre]\ntype=VelSet\ntrigger1=teamside=1\nx=ifelse(time<20,{8 if k==7 else 3},0)\n'
                elif k==-1: b+=f'[State 7010, posto]\ntype=PosAdd\ntrigger1=time=1\nx=ifelse(teamside=1,40,10)\n'
                elif k==9: b+=f'[State 7010, posto]\ntype=PosSet\ntrigger1=time=teamside\nx=ifelse(teamside=1,-20,{p2})\n'
                else: b+=f'[State 7010, posto]\ntype=PosSet\ntrigger1=time=1\nx=ifelse(teamside=1,-20,{p2})\n'
                b+='[Statedef -2]\n'+('[State -2, spinta]\ntype=PlayerPush\ntrigger1=stateno=7010 && time<10\nvalue=0\n' if k==8 else '')
                b+=''.join(punto(n+1,40+14*n,v).replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>30') for n,v in enumerate(['160+2*((enemynear,pos x)-pos x)','160+pos x','160+(enemynear,pos x)','frontedgebodydist/2','backedgebodydist/2','160+p2bodydist x']))
                b=b.encode()
            open(D79+f'/{nome}.{e}','wb').write(b)
# Settantanovesima sonda, "raffica0..9": piu' colpi nello stesso fotogramma e i proiettili con piu' colpi. P2 fermo a 40 punti da P1, colpi al tempo 11, pausetime 0,0
# 0 due proiettili insieme (danno 10 e 3); 1 gli stessi in ordine contrario; 2 due proiettili da 3 colpi l'uno; 3 un proiettile da 3 colpi; 4 un proiettile e HitAdd 2 con projhit(5) = 1; 5 come 4 con projhit5 = 1;
# 6 HitDef di P1 (10) e proiettile (3) insieme; 7 raffica di un proiettile da 3 colpi ogni 2 fotogrammi (Gigante, stato 225); 8 come 3 con projmisstime=4; 9 tre proiettili insieme (10, 3, 5)
# Righe: 160+vita persa*2; 160+fotogrammi in cui P2 perde vita*2; 160+10*volte con projhit(5)=1; 160+10*volte con projhit5=1; 160+gethitvar(hitcount) di P2*2 (massimo); 160+hitcount di P1*2 (massimo); 160+10*volte con projcontact(5)=1; 160+numproj massimo*4; 160+(x di P2 alla fine); 160+10*(-projhittime(5)=0)
if __name__=='__main__':
    for k in range(10):
        nome=f'raffica{k}'; D80=sys.argv[1]+'/'+nome; os.makedirs(D80,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                comune=lambda d,v: f'attr=S,HP\nhitflag=MAFD\ndamage={d}\npausetime=0,0\nground.type=high\nground.hittime=16\nground.slidetime=14\nground.velocity={v}\nair.velocity={v}\ngetpower=0,0\n'
                pro=lambda t,d,v=-3,n=1,x='',vel=0: f'[State 7010, lancia]\ntype=Projectile\ntrigger1={t}\nprojid=5\nprojanim=7102\nprojhits={n}\nprojremovetime=40\noffset=20,0\nvelocity={vel},0\n{x}'+comune(d,v)
                b+=capo40(7010)
                b+={0:pro('time=11',10,-6)+pro('time=11',3,-2),1:pro('time=11',3,-2)+pro('time=11',10,-6),2:pro('time=11',10,-6,3)+pro('time=11',3,-2,3),3:pro('time=11',5,-3,3),4:pro('time=11',5),5:pro('time=11',5),
                    6:'[State 7010, colpo]\ntype=HitDef\ntrigger1=time=11\n'+comune(10,-6)+pro('time=11',3,-2),7:pro('time=[18,55]\ntrigger1=timemod=2,0',2,-3,3,'',16),8:pro('time=11',5,-3,3,'projmisstime=4\n'),9:pro('time=11',10,-6)+pro('time=11',3,-2)+pro('time=11',5,-4)}[k]
                if k in (4,7): b+='[State 7010, piu]\ntype=HitAdd\ntrigger1=projhit(5) = 1\nvalue=2\n'
                if k==5: b+='[State 7010, piu]\ntype=HitAdd\ntrigger1=projhit5 = 1\nvalue=2\n'
                b+='[State 7010, vita0]\ntype=VarSet\ntrigger1=time=1\nv=30\nvalue=(enemynear,life)\n[State 7010, vita]\ntype=VarSet\ntrigger1=time>1\nv=10\nvalue=2*(var(30)-(enemynear,life))\n'
                b+='[State 7010, perde]\ntype=VarAdd\ntrigger1=time>2 && var(31)!=(enemynear,life)\nv=11\nvalue=2\n[State 7010, prima]\ntype=VarSet\ntrigger1=1\nv=31\nvalue=(enemynear,life)\n'
                p=2 if k==7 else 10
                for v,t,q in ((12,'projhit(5) = 1',p),(13,'projhit5 = 1',p),(16,'projcontact(5) = 1',p),(19,'projhittime(5)=0',p)): b+=f'[State 7010, n]\ntype=VarAdd\ntrigger1={t}\nv={v}\nvalue={q}\n'
                for v,t in ((14,'2*(enemynear,gethitvar(hitcount))'),(15,'2*hitcount'),(17,'4*numproj')): b+=f'[State 7010, m]\ntype=VarSet\ntrigger1={t}>var({v})\nv={v}\nvalue={t}\n'
                b+='[State 7010, x]\ntype=VarSet\ntrigger1=time=120\nv=18\nvalue=floor((enemynear,pos x)+camerapos x+20.5)\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>121') for n in range(10))
                b=b.encode()
            open(D80+f'/{nome}.{e}','wb').write(b)
# Ottantesima sonda, "conta0..9": quale di due proiettili insieme colpisce per primo, quando e' vero projhit, e i conti dei colpi. Colpi al tempo 11
# 0 proiettili 10 e 3; 1 proiettili 3 e 10; 2 proiettili 10, 3, 5; 3 HitDef con numhits=3; 4 proiettile con numhits=3; 5 HitAdd 2 al tempo 20 senza colpi; 6 proiettile di P1 (10) e di un suo aiutante (3); 7 HitDef (10) e proiettile (3)
# 8 due HitDef di P1 (10) e di un aiutante (3); 9 HitDef e HitAdd 2 con movehit=1
# Righe: 160+2*vita persa ai tempi 12, 13, 14; 160+tempo del primo projhit(5)=1; 160+tempo del primo projhittime(5)=0; 160+5*(gethitvar(hitcount) di P2, hitcount, uniqhitcount di P1 al massimo); 160+2*spostamento di P2 ai tempi 15 e 22
if __name__=='__main__':
    for k in range(10):
        nome=f'conta{k}'; D81=sys.argv[1]+'/'+nome; os.makedirs(D81,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                comune=lambda d,v,x='': f'attr=S,HP\nhitflag=MAFD\ndamage={d}\npausetime=0,0\nground.type=high\nground.hittime=16\nground.slidetime=14\nground.velocity={v}\nair.velocity={v}\ngetpower=0,0\n{x}'
                pro=lambda d,v=-3,x='': '[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=7102\nprojhits=1\nprojremovetime=40\noffset=20,0\nvelocity=0,0\n'+comune(d,v,x)
                hit=lambda d,v=-3,x='': '[State 7010, colpo]\ntype=HitDef\ntrigger1=time=11\n'+comune(d,v,x)
                aiuto='[State 7010, aiuto]\ntype=Helper\ntrigger1=time=1\nname="a"\nid=77\nstateno=7020\npostype=p1\npos=0,0\nkeyctrl=0\nownpal=1\n'
                b+=capo40(7010)
                b+={0:pro(10,-6)+pro(3,-2),1:pro(3,-2)+pro(10,-6),2:pro(10,-6)+pro(3,-2)+pro(5,-4),3:hit(5,-3,'numhits=3\n'),4:pro(5,-3,'numhits=3\n'),5:'[State 7010, piu]\ntype=HitAdd\ntrigger1=time=20\nvalue=2\n',
                    6:aiuto+pro(10,-6),7:hit(10,-6)+pro(3,-2),8:aiuto+hit(10,-6),9:hit(5)+'[State 7010, piu]\ntype=HitAdd\ntrigger1=movehit=1\nvalue=2\npersistent=0\n'}[k]
                b+='[State 7010, vita0]\ntype=VarSet\ntrigger1=time=1\nv=30\nvalue=(enemynear,life)\n[State 7010, x0]\ntype=VarSet\ntrigger1=time=1\nv=31\nvalue=floor(2*((enemynear,pos x)+camerapos x)+.5)\n'
                for n in range(3): b+=f'[State 7010, vita]\ntype=VarSet\ntrigger1=time={12+n}\nv={10+n}\nvalue=2*(var(30)-(enemynear,life))\n'
                for v,t in ((13,'projhit(5) = 1'),(14,'projhittime(5)=0')): b+=f'[State 7010, n]\ntype=VarSet\ntrigger1=var({v})=0 && {t}\nv={v}\nvalue=time\n'
                for v,t in ((15,'5*(enemynear,gethitvar(hitcount))'),(16,'5*hitcount'),(17,'5*uniqhitcount')): b+=f'[State 7010, m]\ntype=VarSet\ntrigger1={t}>var({v})\nv={v}\nvalue={t}\n'
                for v,t in ((18,15),(19,22)): b+=f'[State 7010, x]\ntype=VarSet\ntrigger1=time={t}\nv={v}\nvalue=floor(2*((enemynear,pos x)+camerapos x)+.5)-var(31)\n'
                if k in (6,8): b+=capo40(7020)+(pro(3,-2) if k==6 else hit(3,-2)).replace('7010','7020')+'[State 7020, niente]\ntype=Null\ntrigger1=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && !ishelper && stateno=7010 && time>121') for n in range(10))
                b=b.encode()
            open(D81+f'/{nome}.{e}','wb').write(b)
# Ottantunesima sonda, "fila0..5": la raffica di "raffica7" istante per istante, tempi 20, 24, 28, 34, 40, 46, 52, 56, 60, 66. 0 e 1 velocita' 16 con 3 colpi, 2 e 3 velocita' 4 con 3 colpi, 4 e 5 velocita' 16 con 1 colpo
# Righe: 160+10*numproj (sonde pari) o 160+2*fotogrammi con projhittime(5)=0 fin li' (sonde dispari)
if __name__=='__main__':
    for k in range(6):
        nome=f'fila{k}'; D82=sys.argv[1]+'/'+nome; os.makedirs(D82,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/raffica7/raffica7.{e}','rb').read().replace(b'raffica7',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7010, piu]')]
                if k in (2,3): b=b.replace('velocity=16,0','velocity=4,0')
                if k in (4,5): b=b.replace('projhits=3','projhits=1')
                b+='[State 7010, n]\ntype=VarAdd\ntrigger1=projhittime(5)=0\nv=30\nvalue=2\n'
                for n,t in enumerate((20,24,28,34,40,46,52,56,60,66)): b+=f'[State 7010, s]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue={"var(30)" if k%2 else "10*numproj"}\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>121') for n in range(10))
                b=b.encode()
            open(D82+f'/{nome}.{e}','wb').write(b)
# Ottantaduesima sonda, "vana0..3": un'azione del file .air senza nemmeno un elemento. 0 vuota e poi la stessa con un elemento da 13; 1 vuota e basta; 2 come 0 ma quella vuota ha dei riquadri; 3 prima quella vera e poi la vuota
# Righe: 160+20*selfanimexist(9100); 160+anim-9100 dopo ChangeAnim 9100 (partendo dalla 7102); 160+animtime al tempo dopo; 160+20*selfanimexist(9101); 160+animtime dopo ChangeAnim 9101 (durata 21); 160+animelemno(0)*10
if __name__=='__main__':
    for k in range(4):
        nome=f'vana{k}'; D83=sys.argv[1]+'/'+nome; os.makedirs(D83,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            vera=b'[Begin Action 9100]\n0,0,0,0,13\n\n'
            if e=='air': b+=b'\n\n'+{0:b'[Begin Action 9100]\n'+vera,1:b'[Begin Action 9100]\n',2:b'[Begin Action 9100]\nClsn2: 1\n Clsn2[0] = -12,-90,12,0\n\n'+vera,3:vera+b'[Begin Action 9100]\n\n'}[k]+b'[Begin Action 9101]\n0,0,0,0,21\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,60)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)
                b+='[State 7010, a]\ntype=ChangeAnim\ntrigger1=time=10\nvalue=9100\n[State 7010, b]\ntype=ChangeAnim\ntrigger1=time=40\nvalue=9101\n'
                for v,t,q in ((10,5,'20*selfanimexist(9100)'),(11,12,'ifelse(anim=7102,-100,anim-9100)'),(12,12,'animtime'),(13,5,'20*selfanimexist(9101)'),(14,42,'animtime'),(15,12,'10*animelemno(0)')):
                    b+=f'[State 7010, l]\ntype=VarSet\ntrigger1=time={t}\nv={v}\nvalue={q}\n'
                b+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>60') for n in range(6))
                b=b.encode()
            open(D83+f'/{nome}.{e}','wb').write(b)
# Ottantatreesima sonda, "tondo0..3": AnimElem e AnimElemTime in un'animazione che gira in tondo da LoopStart. Animazione 9200: 0 elementi 7 [LoopStart] 1; 1 elementi 3 4 [LoopStart] 2 3; 2 elementi 3 4 2 senza LoopStart; 3 elementi 7 [LoopStart] -1
# Righe: 160+(quante volte in 60 fotogrammi e' vero "AnimElem = 1, = 7"); lo stesso per "AnimElem = 2, = 0"; per "AnimElem = 1, >= 7"; per "AnimElem = 2"; 160+animelemtime(1) ai tempi 5, 20 e 41; 160+animelemtime(2) ai tempi 20 e 41; 160+animtime+20 al 41
if __name__=='__main__':
    for k in range(4):
        nome=f'tondo{k}'; D84=sys.argv[1]+'/'+nome; os.makedirs(D84,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n\n[Begin Action 9200]\n'+[b'0,0,0,0,7\nLoopStart\n0,0,0,0,1\n',b'0,0,0,0,3\n0,0,0,0,4\nLoopStart\n0,0,0,0,2\n0,0,0,0,3\n',b'0,0,0,0,3\n0,0,0,0,4\n0,0,0,0,2\n',b'0,0,0,0,7\nLoopStart\n0,0,0,0,-1\n'][k]
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,60)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010).replace('7102','9200')
                for v,t in ((10,'AnimElem = 1, = 7'),(11,'AnimElem = 2, = 0'),(12,'AnimElem = 1, >= 7'),(13,'AnimElem = 2')): b+=f'[State 7010, n]\ntype=VarAdd\ntriggerall=time<60\ntrigger1={t}\nv={v}\nvalue=1\n'
                for v,t,q in ((14,5,'animelemtime(1)'),(15,20,'animelemtime(1)'),(16,41,'animelemtime(1)'),(17,20,'animelemtime(2)'),(18,41,'animelemtime(2)'),(19,41,'animtime+20')): b+=f'[State 7010, l]\ntype=VarSet\ntrigger1=time={t}\nv={v}\nvalue={q}\n'
                b+='[Statedef -2]\n'+''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>61') for n in range(10))
                b=b.encode()
            open(D84+f'/{nome}.{e}','wb').write(b)
# Ottantaquattresima sonda, "attesa0..9": ogni quanti fotogrammi colpisce un proiettile secondo projmisstime e pausetime. (projmisstime, pausetime di P1, di P2)
# Righe: 160+tempi dei colpi dal secondo al settimo, contati dal primo; 160+2*vita persa; 160+posizione del proiettile (velocita' 1) come distanza fra il primo colpo e la sua fine: spostamento/4
ATTESA=[(3,10,6),(3,0,6),(3,10,0),(0,0,6),(1,0,6),(8,0,6),(0,10,0),(6,0,6),(7,0,6),(3,6,12)]
if __name__=='__main__':
    for k,(m,p1,p2) in enumerate(ATTESA):
        nome=f'attesa{k}'; D85=sys.argv[1]+'/'+nome; os.makedirs(D85,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=7102\nprojhits=7\nprojmisstime={m}\nprojremovetime=300\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime={p1},{p2}\nground.type=high\nground.hittime=15\nground.slidetime=12\nground.velocity=0,-4\nair.velocity=0,-4\nfall=1\ngetpower=0,0\n'
                b+='[State 7010, vita0]\ntype=VarSet\ntrigger1=gametime<700 && time<=1\nv=31\nvalue=(enemynear,life)\nignorehitpause=1\n'
                b+='[State 7010, conta]\ntype=VarAdd\ntrigger1=time>2 && var(31)!=(enemynear,life)\nv=30\nvalue=1\nignorehitpause=1\n'
                b+='[State 7010, primo]\ntype=VarSet\ntrigger1=var(30)=1 && var(31)!=(enemynear,life)\nv=32\nvalue=gametime\nignorehitpause=1\n'
                for n in range(2,8): b+=f'[State 7010, t]\ntype=VarSet\ntrigger1=var(30)={n} && var(31)!=(enemynear,life)\nv={8+n}\nvalue=gametime-var(32)\nignorehitpause=1\n'
                b+='[State 7010, prima]\ntype=VarSet\ntrigger1=1\nv=31\nvalue=(enemynear,life)\nignorehitpause=1\n[State 7010, fine]\ntype=VarSet\ntrigger1=1\nv=16\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>130') for n in range(7))
                b=b.encode()
            open(D85+f'/{nome}.{e}','wb').write(b)
# Ottantacinquesima sonda, "gela0..11": durante la pausa di chi attacca il proiettile si gela? (projremovetime, pausetime di P1, projhits, velocita', projremove, animazione che finisce)
# Righe: 160+fotogrammi in cui il proiettile esiste (togliendo 100 se piu' di 100); 160+20*se erano piu' di 100; 160+2*vita persa
GELA=[(60,10,5,0,1,0),(60,0,5,0,1,0),(300,10,3,8,1,0),(300,0,3,8,1,0),(300,10,1,8,0,0),(300,0,1,8,0,0),(60,10,1,0,0,0),(60,20,1,0,0,0),(-1,10,1,0,1,1),(60,10,2,0,1,1),(60,0,1,0,0,0),(60,10,1,3,0,0)]
if __name__=='__main__':
    for k,(rt,p1,h,v,rm,an) in enumerate(GELA):
        nome=f'gela{k}'; D86=sys.argv[1]+'/'+nome; os.makedirs(D86,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n\n[Begin Action 9300]\nClsn1: 1\n Clsn1[0] = -200,-200,200,60\n0,0,0,0,9\n0,0,0,0,8\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=7102\n{"projhitanim=9300" if an else ""}\nprojhits={h}\nprojmisstime=3\nprojremove={rm}\nprojremovetime={rt}\noffset=20,0\nvelocity={v},0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime={p1},0\nground.type=high\nground.hittime=15\nground.slidetime=12\nground.velocity=0,-4\nair.velocity=0,-4\nfall=1\ngetpower=0,0\n'
                b+='[State 7010, dura]\ntype=VarAdd\ntrigger1=numproj>0\nv=30\nvalue=1\nignorehitpause=1\n'
                b+='[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=10\nvalue=ifelse(var(30)>100,var(30)-100,var(30))\n[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=11\nvalue=20*(var(30)>100)\n[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=12\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>251') for n in range(3))
                b=b.encode()
            open(D86+f'/{nome}.{e}','wb').write(b)
# Ottantaseiesima sonda, "scade0..7": quanto dura un proiettile con projremovetime (projremovetime, pausetime di P1, projhits, velocita', projremove, animazione che finisce)
# Righe: 160+fotogrammi in cui il proiettile esiste (togliendo 100 se piu' di 100); 160+20*se erano piu' di 100; 160+2*vita persa
SCADE=[(1,0,1,0,0,0),(2,0,1,0,0,0),(5,0,1,0,0,0),(0,0,1,0,0,0),(5,0,1,0,1,0),(20,0,9,0,1,0),(20,0,0,2,1,0),(20,0,99,0,1,1)]
if __name__=='__main__':
    for k,(rt,p1,h,v,rm,an) in enumerate(SCADE):
        nome=f'scade{k}'; D87=sys.argv[1]+'/'+nome; os.makedirs(D87,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n\n[Begin Action 9300]\nClsn1: 1\n Clsn1[0] = -200,-200,200,60\n0,0,0,0,9\n0,0,0,0,8\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=7102\n{"projhitanim=9300" if an else ""}\nprojhits={h}\nprojmisstime=3\nprojremove={rm}\nprojremovetime={rt}\noffset=20,0\nvelocity={v},0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime={p1},0\nground.type=high\nground.hittime=15\nground.slidetime=12\nground.velocity=0,-4\nair.velocity=0,-4\nfall=1\ngetpower=0,0\n'
                b+='[State 7010, dura]\ntype=VarAdd\ntrigger1=numproj>0\nv=30\nvalue=1\nignorehitpause=1\n'
                b+='[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=10\nvalue=ifelse(var(30)>100,var(30)-100,var(30))\n[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=11\nvalue=20*(var(30)>100)\n[State 7010, fine]\ntype=VarSet\ntrigger1=time=250\nv=12\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>251') for n in range(3))
                b=b.encode()
            open(D87+f'/{nome}.{e}','wb').write(b)
# Ottantasettesima sonda, "ampio0..7": projscale ingrandisce anche il riquadro di colpo? Proiettile fermo con riquadro -10..10 (x), -20..0 (y), P2 fermo piu' lontano o piu' in alto.
# (projscale x, y, distanza di P2 dal proiettile, altezza di P2). Riga: 160+vita persa*2 (20 = colpito)
AMPIO=[('1','1',15,0),('1','1',60,0),('4','1',40,0),('4','1',90,0),('1','4',0,-50),('1','1',0,-50),('.2','1',25,0),('1','1',25,0)]
if __name__=='__main__':
    for k,(sx,sy,dx,dy) in enumerate(AMPIO):
        nome=f'ampio{k}'; D88=sys.argv[1]+'/'+nome; os.makedirs(D88,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n\n[Begin Action 9400]\nClsn1: 1\n Clsn1[0] = -10,-20,10,0\n0,0,0,0,-1\n'
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-80,{-60+dx})\ny=0\n[State 7000, alto]\ntype=PosSet\ntrigger1=teamside=2\ny={dy}\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=9400\nprojhits=1\nprojremovetime=60\nprojscale={sx},{sy}\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime=0,0\nground.type=high\nground.hittime=15\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                b+='[State 7010, fine]\ntype=VarSet\ntrigger1=time=100\nv=10\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>101')
                b=b.encode()
            open(D88+f'/{nome}.{e}','wb').write(b)
# Ottantottesima sonda, "ampio2_0..9": come "ampio" ma con animazione di due elementi; modo p = proiettile, a = colpo di P1 con AngleDraw scale, s = colpo di P1 con size.xscale/yscale. Proiettile fermo con riquadro -10..10 (x), -20..0 (y), P2 fermo piu' lontano o piu' in alto.
# (projscale x, y, distanza di P2 dal proiettile, altezza di P2). Riga: 160+vita persa*2 (20 = colpito)
AMPIO2=[('4','1',40,0,'p'),('1','4',0,-50,'p'),('.2','1',15,0,'p'),('4','1',40,0,'a'),('1','4',0,-50,'a'),('.2','1',15,0,'a'),('4','1',40,0,'s'),('1','4',0,-50,'s'),('.2','1',15,0,'s'),('1','1',40,0,'s')]
if __name__=='__main__':
    for k,(sx,sy,dx,dy,modo) in enumerate(AMPIO2):
        nome=f'ampio2_{k}'; D89=sys.argv[1]+'/'+nome; os.makedirs(D89,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air': b+=b'\n\n[Begin Action 9400]\nClsn1: 1\n Clsn1[0] = -10,-20,10,0\n0,0,0,0,3\nClsn1: 1\n Clsn1[0] = -10,-20,10,0\n0,0,0,0,3\n'
            if e=='cns':
                b=b.decode()
                if modo=='s': b=re.sub(r'(?im)^ *xscale *=.*$',f'xscale = {sx}',b,count=1); b=re.sub(r'(?im)^ *yscale *=.*$',f'yscale = {sy}',b,count=1); assert f'xscale = {sx}' in b
                b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-80,{-60+dx})\ny=0\n[State 7000, alto]\ntype=PosSet\ntrigger1=teamside=2\ny={dy}\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                if modo!='p':
                    b=b.replace('x=ifelse(teamside=1,-80,','x=ifelse(teamside=1,-60,')
                    b+=capo40(7010)+f'[State 7010, anima]\ntype=ChangeAnim\ntrigger1=time=11\nvalue=9400\n[State 7010, colpo]\ntype=HitDef\ntrigger1=time=11\nattr=S,NA\nhitflag=MAFD\ndamage=10\npausetime=0,0\nground.type=high\nground.hittime=15\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                    if modo=='a': b+=f'[State 7010, scala]\ntype=AngleDraw\ntrigger1=1\nscale={sx},{sy}\n'
                else: b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=9400\nprojhits=1\nprojremovetime=60\nprojscale={sx},{sy}\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime=0,0\nground.type=high\nground.hittime=15\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                b+='[State 7010, fine]\ntype=VarSet\ntrigger1=time=100\nv=10\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=punto(1,40,'160+var(10)').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>101')
                b=b.encode()
            open(D89+f'/{nome}.{e}','wb').write(b)
# Ottantanovesima sonda, "tregua0..9": un proiettile gia' in volo durante una pausa di P1 colpisce, si muove, invecchia? (tipo, durata, movetime, supermovetime/pausemovetime del proiettile, projmisstime, pausetime)
# Righe: 160+3*colpi dati durante la pausa (dal fotogramma 40 in poi, contati fino a 120); 160+colpi totali*3; 160+fotogrammi di vita del proiettile - 60
TREGUA=[('SuperPause',60,60,0,5,0),('SuperPause',60,0,0,5,0),('SuperPause',60,20,0,5,0),('SuperPause',60,60,100,5,0),('Pause',60,60,0,5,0),('Pause',60,0,0,5,0),('SuperPause',60,60,30,5,0),('SuperPause',60,60,0,3,10),('SuperPause',60,0,100,5,0),('SuperPause',60,30,0,3,10)]
if __name__=='__main__':
    for k,(tipo,dur,mt,smt,m,pt) in enumerate(TREGUA):
        nome=f'tregua{k}'; D90=sys.argv[1]+'/'+nome; os.makedirs(D90,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time=11\nprojid=5\nprojanim=7102\nprojhits=40\nprojmisstime={m}\nprojremovetime={20 if pt else 100}\nsupermovetime={smt}\npausemovetime={smt}\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime={pt},0\nground.type=high\nground.hittime=15\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                b+=f'[State 7010, pausa]\ntype={tipo}\ntriggerall=var(29)=0\ntrigger1=time>=40\ntime={dur}\nmovetime={mt}\n'+('anim=-1\nsound=-1\ndarken=0\np2defmul=1\n' if tipo=='SuperPause' else '')+'ignorehitpause=1\n'
                b+='[State 7010, inizio]\ntype=VarSet\ntrigger1=time>=40 && var(29)=0\nv=28\nvalue=(enemynear,life)\nignorehitpause=1\n[State 7010, inizio]\ntype=VarSet\ntrigger1=time>=40 && var(29)=0\nv=29\nvalue=gametime\nignorehitpause=1\n'
                b+=f'[State 7010, dopo]\ntype=VarSet\ntrigger1=var(29)>0 && gametime>=var(29)+{dur}-1 && var(27)=0\nv=10\nvalue=3*(var(28)-(enemynear,life))/10\nignorehitpause=1\n[State 7010, dopo]\ntype=VarSet\ntrigger1=var(29)>0 && gametime>=var(29)+{dur}-1\nv=27\nvalue=1\nignorehitpause=1\n'
                b+='[State 7010, tot]\ntype=VarSet\ntrigger1=1\nv=11\nvalue=3*(1000-(enemynear,life))/10\n[State 7010, nasce]\ntype=VarSet\ntrigger1=numproj>0 && var(26)=0\nv=26\nvalue=gametime\nignorehitpause=1\n[State 7010, vive]\ntype=VarSet\ntrigger1=numproj>0\nv=12\nvalue=gametime-var(26)-60\nignorehitpause=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>270') for n in range(3))
                b=b.encode()
            open(D90+f'/{nome}.{e}','wb').write(b)
# Novantesima sonda, "tregua2_0..9": come "tregua", con in piu' il momento del lancio (dopo il 40 = durante la pausa) e il moto in pausa. Un proiettile durante una pausa di P1 colpisce, si muove, invecchia? (tipo, durata, movetime, supermovetime/pausemovetime del proiettile, projmisstime, pausetime)
# Righe: 160+3*colpi dati durante la pausa (dal fotogramma 40 in poi, contati fino a 120); 160+colpi totali*3; 160+fotogrammi di vita del proiettile - 60
TREGUA2=[('SuperPause',60,60,100,0,0,11),('SuperPause',60,20,100,0,0,11),('SuperPause',60,60,100,5,0,45),('SuperPause',60,60,0,5,0,45),('SuperPause',60,60,30,5,0,45),('SuperPause',60,60,100,0,0,45),('Pause',60,60,100,0,0,11),('Pause',60,20,100,5,0,11),('SuperPause',60,60,45,0,0,11),('Pause',60,60,30,5,0,45)]
if __name__=='__main__':
    for k,(tipo,dur,mt,smt,m,pt,lan) in enumerate(TREGUA2):
        nome=f'tregua2_{k}'; D91=sys.argv[1]+'/'+nome; os.makedirs(D91,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+f'[State 7010, lancia]\ntype=Projectile\ntrigger1=time={lan}\nprojid=5\nprojanim=7102\nprojhits=40\nprojmisstime={m}\nprojremovetime=100\nsupermovetime={smt}\npausemovetime={smt}\noffset=20,0\nvelocity=0,0\nattr=S,HP\nhitflag=MAFD\ndamage=10\npausetime={pt},0\nground.type=high\nground.hittime=15\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                b+=f'[State 7010, pausa]\ntype={tipo}\ntriggerall=var(29)=0\ntrigger1=time>=40\ntime={dur}\nmovetime={mt}\n'+('anim=-1\nsound=-1\ndarken=0\np2defmul=1\n' if tipo=='SuperPause' else '')+'ignorehitpause=1\n'
                b+='[State 7010, inizio]\ntype=VarSet\ntrigger1=time>=40 && var(29)=0\nv=28\nvalue=(enemynear,life)\nignorehitpause=1\n[State 7010, inizio]\ntype=VarSet\ntrigger1=time>=40 && var(29)=0\nv=29\nvalue=gametime\nignorehitpause=1\n'
                b+=f'[State 7010, dopo]\ntype=VarSet\ntrigger1=var(29)>0 && gametime>=var(29)+{dur}-1 && var(27)=0\nv=10\nvalue=(var(28)-(enemynear,life))/10\nignorehitpause=1\n[State 7010, dopo]\ntype=VarSet\ntrigger1=var(29)>0 && gametime>=var(29)+{dur}-1\nv=27\nvalue=1\nignorehitpause=1\n'
                b+='[State 7010, tot]\ntype=VarSet\ntrigger1=1\nv=11\nvalue=(1000-(enemynear,life))/10\n[State 7010, nasce]\ntype=VarSet\ntrigger1=numproj>0 && var(26)=0\nv=26\nvalue=gametime\nignorehitpause=1\n[State 7010, vive]\ntype=VarSet\ntrigger1=numproj>0\nv=12\nvalue=gametime-var(26)-60\nignorehitpause=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>270') for n in range(3))
                b=b.encode()
            open(D91+f'/{nome}.{e}','wb').write(b)
# Novantunesima sonda, "doppio0..7": quante volte puo' essere colpito chi e' fermo per una pausa di P1 (SuperPause 80, movetime 80, dal tempo 1)? h = HitDef, p = proiettile (1 colpo solo), ai tempi scritti.
# Righe: 160+2*vita persa ai tempi 30, 60, 78, 83, 140; danni 1, 2, 4, 8 nell'ordine dei colpi
DOPPIO=[([(11,'h'),(41,'h')],20),([(11,'p'),(41,'p')],20),([(11,'p'),(41,'h')],20),([(11,'h'),(41,'p')],20),([(11,'h'),(21,'h'),(41,'h')],0),([(11,'p'),(12,'p'),(13,'p')],0),([(11,'p'),(11,'p')],0),([(11,'h')],0)]
if __name__=='__main__':
    for k,(colpi,pt) in enumerate(DOPPIO):
        nome=f'doppio{k}'; D92=sys.argv[1]+'/'+nome; os.makedirs(D92,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<200\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+'[State 7010, pausa]\ntype=SuperPause\ntrigger1=time=1\ntime=80\nmovetime=80\nanim=-1\nsound=-1\ndarken=0\np2defmul=1\n'
                for n,(t,c) in enumerate(colpi):
                    com=f'trigger1=time={t}\nattr=S,HP\nhitflag=MAFD\ndamage={2**n}\npausetime=0,{pt}\nground.type=high\nground.hittime=20\nground.velocity=0,0\nair.velocity=0,0\ngetpower=0,0\n'
                    b+=f'[State 7010, colpo{n}]\ntype='+('HitDef\n'+com.replace('S,HP','S,HA') if c=='h' else 'Projectile\n'+com+'projanim=7102\nprojhits=1\nprojremovetime=100\nsupermovetime=100\noffset=20,0\nvelocity=0,0\n')
                for n,t in enumerate((30,60,78,83,140)): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue=2*(1000-(enemynear,life))\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>141') for n in range(5))
                b=b.encode()
            open(D92+f'/{nome}.{e}','wb').write(b)
# Novantaduesima sonda, "contofine0..9": quando se ne va la scritta HITS se P2 e' K.O. o a terra? Due colpi (tempi 5 e 15). Si filma con conto.sh
# 0 secondo colpo mortale, stati normali; 1 come 0 ma non mortale; 2 mortale, P2 in uno stato H in piedi per 180 e poi H sdraiato; 3 come 2 non mortale; 4 mortale, sempre H in piedi; 5 mortale, H in piedi per 30 poi I; 6 come 0 ma P2 arriva a 5150; 7 come 6 e P1 torna libero (stato 7020 coi comandi) dopo 40; 8 come 6 con 40 fotogrammi in piu' a terra; 9 come 6 con 110 in piu'. Da 6 in poi il segno in 5150 e' 50, e 100 quando roundstate e' 4
# Segno: in 0 e 1 -100 finche' non e' a terra, 0 in 5110, 100 in 5120 o 5150; negli altri -100 nello stato 7018, 0 nel 7019
if __name__=='__main__':
    for k in range(10):
        nome=f'contofine{k}'; D93=sys.argv[1]+'/'+nome; os.makedirs(D93,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air' and k>5: b=b.replace(b'[Begin Action 5170]',b'[Begin Action 9170]')+b'\n[Begin Action 5170]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,%d\n'%{8:50,9:120}.get(k,10)
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, via]')]
                b+='[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)
                for t in (5,15): b+=colpo40(7010,t,'MAFD').replace('damage=1\n','damage=2000\n' if t==15 and k not in (1,3) else 'damage=1\n')+('p2stateno=7018\n' if 1<k<6 else 'fall=1\nair.velocity=0,-4\n')
                if k==7: b+='[State 7010, libero]\ntype=ChangeState\ntrigger1=time=55\nvalue=7020\n[Statedef 7020]\ntype=S\nmovetype=I\nphysics=N\nanim=0\nctrl=1\n[State 7020, niente]\ntype=Null\ntrigger1=1\n'
                h={4:900,5:30}.get(k,180)
                b+=f'[Statedef 7018]\ntype=S\nmovetype=H\nphysics=N\nanim=0\nvelset=0,0\nctrl=0\n[State 7018, via]\ntype=ChangeState\ntrigger1=time={h}\nvalue=7019\n'
                b+=f'[Statedef 7019]\ntype={"S" if k==5 else "L"}\nmovetype={"I" if k==5 else "H"}\nphysics=N\nvelset=0,0\nctrl=0\n[State 7019, niente]\ntype=Null\ntrigger1=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                v='ifelse((enemynear,stateno)=5110,0,ifelse((enemynear,stateno)=5120 || (enemynear,stateno)=5150,100,-100))' if k<2 or k>5 else 'ifelse((enemynear,stateno)=7018,-100,0)'
                if k>5: v='ifelse((enemynear,stateno)=5110,0,ifelse((enemynear,stateno)=5150,ifelse(roundstate=4,100,50),-100))'
                b+=punto(1,40,'160+'+v).replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && ((stateno=7010 && time>16) || stateno=7020)')
                b=b.encode()
            open(D93+f'/{nome}.{e}','wb').write(b)
# Novantatreesima sonda, "terra0..31": colpo su P2 sdraiato (type=L, movetype=I, stato 7018 suo). Che velocita', tempo e stato prende?
# 0 ground -2,-3 air -1,-5; 1 anche down -3,-2; 2 down -3,0 e down.hittime 25; 3 down 0,0; 4 solo ground -2,-3 (air mancante); 5 come 1 con fall=1; 6 down -3,0 senza down.hittime; 7 down -3,-2 e pausetime 0,10; 8 P2 L movetype H; 9 come 2 con fall=1; 10 come 1 con down.bounce=1; 11 niente velocita'; 12 come 1 ma P2 in piedi; 13 come 1 ma P2 in aria (type=A); 14 come 2 ma P2 da' le spalle; 15 come 2 ma P1 a destra di P2 (P1 gli da' le spalle); 16 come 15 ma P2 in piedi; 17 come 15 ma P1 si gira; 18 come 2 ma P1 si gira e gli da' le spalle; 19 come 7 ma P2 alto 30 (y=-30); 20 come 7 con down.velocity 0,-6; 21 come 7 ma da terra con P2 movetype H; 22 come 19 ma P2 in piedi (S) a y=-30; 23 come 5 con down.bounce=1; 24-27 come 1, 2, 20 e 0 (e pausetime 0,0) ma con danno mortale; 28 come 19 con y=+10; 29 con y=+1; 30 y=-1; 31 y=0 ma P2 si muove di -1 a fotogramma da y=+5 (velocita' verticale)
# Righe: stato di P2 meno 5000 al 12, 30 e 60 (250 = 7018, 240 = altro); 160+10*xvel e 160+10*yvel del colpo; gethitvar(hittime)+100; 160+spostamento di P2 al 20 (positivo = verso destra); animazione meno 5000 al 12; 160+y al 20; 160+tipo di stato (S0 C10 A20 L30) al 12
TERRA=['ground.velocity=-2,-3\nair.velocity=-1,-5\n']*32
TERRA[1]+='down.velocity=-3,-2\n'; TERRA[2]+='down.velocity=-3,0\ndown.hittime=25\n'; TERRA[3]+='down.velocity=0,0\n'; TERRA[4]='ground.velocity=-2,-3\n'; TERRA[5]=TERRA[1]+'fall=1\n'; TERRA[6]+='down.velocity=-3,0\n'; TERRA[7]=TERRA[1]; TERRA[8]=TERRA[1]; TERRA[9]=TERRA[2]+'fall=1\n'; TERRA[10]=TERRA[1]+'down.bounce=1\n'; TERRA[11]=''; TERRA[12]=TERRA[1]; TERRA[13]=TERRA[1]; TERRA[14]=TERRA[2]; TERRA[15]=TERRA[2]; TERRA[16]=TERRA[2]; TERRA[17]=TERRA[2]; TERRA[18]=TERRA[2]; TERRA[19]=TERRA[1]; TERRA[20]=TERRA[0]+'down.velocity=0,-6\n'; TERRA[21]=TERRA[1]; TERRA[22]=TERRA[1]; TERRA[23]=TERRA[5]+'down.bounce=1\n'; TERRA[24]=TERRA[1]; TERRA[25]=TERRA[2]; TERRA[26]=TERRA[20]; TERRA[27]=TERRA[0]
for q in (28,29,30,31): TERRA[q]=TERRA[1]
if __name__=='__main__':
    for k in range(32):
        nome=f'terra{k}'; D94=sys.argv[1]+'/'+nome; os.makedirs(D94,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1=time<195\nx=ifelse(teamside=1,-60,{-100 if k in (15,16,17) else -20})\ny=0\n[State 7000, giu]\ntype=ChangeState\ntrigger1=teamside=2 && time=195\nvalue=7018\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)+('[State 7010, gira]\ntype=Turn\ntrigger1=time=1\n' if k in (17,18) else '')+f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time=5\nattr=S,HA\nhitflag=MAFD\ndamage={2000 if 24<=k<28 else 1}\npausetime=0,{10 if k in (7,19,20,21,22,28,29,30,31) else 0}\nground.type=high\nground.hittime=12\nair.hittime=18\nground.slidetime=9\n{TERRA[k]}'
                st='ifelse((enemynear,stateno)=7018,250,ifelse((enemynear,stateno)>=5000 && (enemynear,stateno)<=5160,(enemynear,stateno)-5000,240))'
                L=[(12,st),(30,st),(60,st),(7,'160+floor(10*abs((enemynear,gethitvar(xvel)))+.05)'),(7,'160+floor(10*(enemynear,gethitvar(yvel)))'),(7,'100+(enemynear,gethitvar(hittime))'),(20,f'160+floor((enemynear,pos x)+camerapos x+{20 if k not in (15,16,17) else 100})'),(12,'ifelse((enemynear,anim)>=5000 && (enemynear,anim)<=5250,(enemynear,anim)-5000,255)'),(20,'160+floor((enemynear,pos y))'),(12,'160+10*(enemynear,statetype=C)+20*(enemynear,statetype=A)+30*(enemynear,statetype=L)')]
                if 19<=k<=22: L[0]=(10 if k==21 else 16,'160+floor((enemynear,pos y))'); L[1]=(18,'160+floor((enemynear,pos y))')
                for n,(t,v) in enumerate(L): b+=f'[State 7010, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue={v}\n'
                b+=f'[Statedef 7018]\ntype={"S" if k in (12,16,22) else "A" if k==13 else "L"}\nmovetype={"H" if k in (8,21) else "I"}\nphysics=N\nanim=0\nvelset=0,0\nctrl=0\n[State 7018, alto]\ntype=PosSet\ntrigger1=time=0\ny={ {19:-30,22:-30,28:10,29:1,30:-1,31:12}.get(k,0)}\n{'[State 7018, su]'+chr(10)+'type=PosAdd'+chr(10)+'trigger1=time>0'+chr(10)+'y=-1'+chr(10) if k==31 else ''}[State 7018, niente]\ntype={"Turn" if k==14 else "Null"}\ntrigger1=time=0\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>61') for n in range(10))
                b=b.encode()
            open(D94+f'/{nome}.{e}','wb').write(b)
# Novantaquattresima sonda, "volta0..9": nello stato 7000 (senza comandi) quando ci si gira verso l'avversario passato dall'altra parte?
# 0 dal primo fotogramma P2 e' a sinistra di P1; 1 ci passa al 100; 2 ci passa al 220; 3 come 1 ma P1 e P2 hanno i comandi (ctrl=1); 4 P1 a 90 e P2 a 30; 5 P2 a -300; 6 come 0 ma PosSet solo per 60 fotogrammi; 7 come 6 e P2 poi va avanti di 4 a fotogramma; 8 P1 a 90 e P2 a 80; 9 come 0 con P1 a 0 e P2 a -60
# Righe: 160+20*verso di P1 ai tempi 2, 20, 98, 103, 150, 215, 225, 260; verso di P2 al 2 e al 260
if __name__=='__main__':
    for k,quando in enumerate((0,100,220,100,0,0,0,0,0,0)):
        nome=f'volta{k}'; D95=sys.argv[1]+'/'+nome; os.makedirs(D95,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1={'time<60' if k in (6,7) else 1}\nx=ifelse(teamside=1,{ {4:90,8:90,9:0}.get(k,-60)},ifelse(time>={quando},{ {4:30,5:-300,8:80,9:-60}.get(k,-100)},-20))\ny=0\n'+('[State 7000, va]\ntype=PosAdd\ntrigger1=teamside=2 && time>=60 && time<109\nx=4\n' if k==7 else '')
                if k==3: b+='[State 7000, comandi]\ntype=CtrlSet\ntrigger1=time=50\nvalue=1\n'
                for n,(t,v) in enumerate([(t,'facing') for t in (2,20,98,103,150,215,225,260)]+[(2,'(enemynear,facing)'),(260,'(enemynear,facing)')]): b+=f'[State 7000, a{n}]\ntype=VarSet\ntrigger1=time={t}\nv={10+n}\nvalue={v}\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'160+20*var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7000 && time>261') for n in range(10))
                b=b.encode()
            open(D95+f'/{nome}.{e}','wb').write(b)
# Novantacinquesima sonda, "svolta0..1": posizione e verso di P1 e P2 attorno all'inizio della lotta. Primo giro nello stato 7000 = entrata (var 5 = 0), secondo = lotta.
# 0 PosSet per 60 fotogrammi (P1 -60, P2 -100), 1 PosSet sempre. Righe: posizione di P1 e P2 al 100 del primo giro; all'ingresso del secondo prima di ogni comando; versi di P1 e P2 (160+20*verso) al 100 del primo giro, all'ingresso del secondo, al 30 del secondo
if __name__=='__main__':
    for k in range(2):
        nome=f'svolta{k}'; D96=sys.argv[1]+'/'+nome; os.makedirs(D96,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                P='(enemynear,pos x)'; F='(enemynear,facing)'
                b+='[State 7000, giro]\ntype=VarAdd\ntrigger1=time=0\nv=5\nvalue=1\n'
                L=[(1,100,'160+floor(pos x)'),(1,100,f'160+floor({P})'),(2,0,'160+floor(pos x)'),(2,0,f'160+floor({P})'),(1,100,'160+20*facing'),(1,100,f'160+20*{F}'),(2,0,'160+20*facing'),(2,0,f'160+20*{F}'),(2,30,'160+20*facing'),(2,30,f'160+20*{F}')]
                for n,(g,t,v) in enumerate(L): b+=f'[State 7000, a{n}]\ntype=VarSet\ntrigger1=time={t} && var(5)={g}\nv={10+n}\nvalue={v}\n'
                b+=f'[State 7000, posto]\ntype=PosSet\ntrigger1={"time<60" if k==0 else 1}\nx=ifelse(teamside=1,-60,-100)\ny=0\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7000 && var(5)>=2 && time>61') for n in range(10))
                b=b.encode()
            open(D96+f'/{nome}.{e}','wb').write(b)
# Novantaseiesima sonda, "entra0..5": posizione di P1 (160+x+70, letta prima dei comandi) durante l'entrata, nel primo giro dello stato 7000.
# 0 PosSet x=-30 sempre; 1 PosSet solo al tempo 0; 2 PosAdd x=1 sempre; 3 VelSet x=1 al tempo 0; 4 PosSet al tempo 50; 5 come 1 ma si legge y (PosSet y=-40)
# Righe: ai tempi 1, 5, 20, 40, 60, 80, 95, 105; fotogramma in cui roundstate diventa 1 (100+) e durata del primo giro (100+)
if __name__=='__main__':
    for k in range(6):
        nome=f'entra{k}'; D97=sys.argv[1]+'/'+nome; os.makedirs(D97,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='cns':
                b=b.decode(); b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, giro]\ntype=VarAdd\ntrigger1=time=0\nv=5\nvalue=1\n'
                v='230+floor(pos x)' if k!=5 else '160+floor(pos y)'
                for n,t in enumerate((1,5,20,40,60,80,95,105)): b+=f'[State 7000, a{n}]\ntype=VarSet\ntrigger1=time={t} && var(5)=1\nv={10+n}\nvalue={v}\n'
                b+='[State 7000, r]\ntype=VarSet\ntrigger1=roundstate=1 && var(18)=0\nv=18\nvalue=100+time\n[State 7000, d]\ntype=VarSet\ntrigger1=var(5)=1\nv=19\nvalue=100+time\n'
                b+={0:'[State 7000, m]\ntype=PosSet\ntrigger1=1\nx=-30\n',1:'[State 7000, m]\ntype=PosSet\ntrigger1=time=0 && var(5)=1\nx=-30\n',2:'[State 7000, m]\ntype=PosAdd\ntrigger1=var(5)=1\nx=1\n',3:'[State 7000, m]\ntype=VelSet\ntrigger1=time=0 && var(5)=1\nx=1\n',4:'[State 7000, m]\ntype=PosSet\ntrigger1=time=50 && var(5)=1\nx=-30\n',5:'[State 7000, m]\ntype=PosSet\ntrigger1=time=0 && var(5)=1\ny=-40\n'}[k]
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,f'var({10+n})').replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7000 && var(5)>=2 && time>61') for n in range(10))
                b=b.encode()
            open(D97+f'/{nome}.{e}','wb').write(b)
# Novantasettesima sonda, "giace0..25": quanto resta a terra chi viene colpito da sdraiato. (stato di partenza di P2: 7018 sdraiato senza colpi, down.hittime, scossa di P2, tempi dei colpi)
# Da 8 in poi P2 e' in piedi e il primo colpo lo fa cadere (fall=1): 8 solo quello; 9 un altro che lo rialza al 60; 10 due altri al 60 e 100; 11 colpi bassi (down 0,0) al 60 e 70; 12 rialzato mentre rimbalza (5101); 13 come 8 senza rimbalzo; 14 tre altri al 60, 100, 140; 15 come 9 ma il secondo quando e' gia' a terra da 30
# Da 16 in poi un colpo nuovo a ogni rimbalzo (5101, tempo 4) finche' fallcount e' sotto N: 16 N=2; 17 N=3; 18 N=4; 19 N=2 e poi un colpo dopo 10 fotogrammi in 5110; 20 un rimbalzo, poi dopo 30 in 5110 un colpo con down.bounce=1; 21 come 20 dopo 10; 22 come 8 ma fallcount letto in 5100; 23 stato imposto (7030, sdraiato) che usa HitFallVel e poi va in 5110; 24 lo stesso senza HitFallVel; 25 lo stesso ma va in 5101 (SelfState)
# Righe: 100+tempo di P1 in cui P2 entra in 5110 la prima volta; 100+tempo in cui entra in 5120, meno 60; 160+durata di 5110 (fra i due)
GIACE=[(10,0,(5,)),(30,0,(5,)),(50,0,(5,)),(10,20,(5,)),(10,40,(5,)),(70,0,(5,)),(10,0,(5,40)),(10,0,(5,12,19,26,33)),
    (10,0,(5,)),(10,0,(5,60)),(10,0,(5,60,100)),(10,0,(5,-60,-70)),(10,0,(5,43)),(10,0,(5,)),(10,0,(5,60,100,140)),(10,0,(5,90))]+[(10,0,(5,))]*10
if __name__=='__main__':
    for k,(dh,sc,tt) in enumerate(GIACE):
        nome=f'giace{k}'; D98=sys.argv[1]+'/'+nome; os.makedirs(D98,exist_ok=True)
        for e in ['sff','snd','cmd','air','def','cns']:
            b=open(sys.argv[1]+f'/volo0/volo0.{e}','rb').read()
            if e=='def': b=b.replace(b'volo0',nome.encode())
            if e=='air' and k>=8:
                for x in (5100,5101,5160,5170): b=b.replace(b'[Begin Action %d]'%x,b'[Begin Action %d]'%(x+4000))
                b+=b''.join(b'\n[Begin Action %d]\nClsn2: 1\n Clsn2[0] = -10,-60,10,0\n0,0,0,0,4\n'%x for x in (5100,5160,5170))
            if e=='cns':
                b=b.decode()
                if k>=8: b=b.replace('anim=5110','anim=5110')
                b=b[:b.index('[State 7000, posto]')]
                b+='[State 7000, posto]\ntype=PosSet\ntrigger1=time<195\nx=ifelse(teamside=1,-60,-20)\ny=0\n[State 7000, giu]\ntype=ChangeState\ntrigger1=teamside=2 && time=195\nvalue=7018\n[State 7000, via]\ntype=ChangeState\ntrigger1=teamside=1 && time=200\nvalue=7010\n'
                b+=capo40(7010)
                if k>=8:
                    for t in tt: b+=f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time={abs(t)}\nattr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,{sc}\nground.type=high\nground.velocity=0,-5\nair.velocity=0,-5\nfall=1\nair.juggle=0\n'+('fall.yvelocity=0\n' if k==13 else '')+('down.velocity=0,0\n' if t<0 else '')
                    if k>=16:
                        N={16:2,17:3,18:4,19:2}.get(k,1); q={19:10,20:30,21:10}.get(k)
                        colpo='attr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,0\nground.type=high\nground.velocity=0,-5\nair.velocity=0,-5\nfall=1\nair.juggle=0\n'
                        if N>1: b+=f'[State 7010, ancora]\ntype=HitDef\ntrigger1=(enemynear,stateno)=5101 && (enemynear,time)=4 && (enemynear,gethitvar(fallcount))<{N}\n'+colpo
                        if q: b+=f'[State 7010, giu]\ntype=HitDef\ntrigger1=(enemynear,stateno)=5110 && (enemynear,time)={q} && var(13)=0\n'+colpo+('down.bounce=1\n' if k>19 else '')+f'[State 7010, g]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5110 && (enemynear,time)={q}\nv=13\nvalue=1\n'
                else:
                  for t in tt: b+=f'[State 7010, colpo]\ntype=HitDef\ntrigger1=time={t}\nattr=S,HA\nhitflag=MAFD\ndamage=1\npausetime=0,{sc}\nground.type=high\ndown.hittime={dh}\ndown.velocity=0,0\n'
                b+='[State 7010, a]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5110\ntrigger1=var(20)!=5110\nv=10\nvalue=time\n[State 7010, b]\ntype=VarSet\ntrigger1=(enemynear,stateno)=5120 && var(11)=0\nv=11\nvalue=time\n[State 7010, c]\ntype=VarSet\ntrigger1=var(11)=0\nv=12\nvalue=(enemynear,gethitvar(fallcount))\n[State 7010, p]\ntype=VarSet\ntrigger1=1\nv=20\nvalue=(enemynear,stateno)\n'
                if k==22: b=b.replace('trigger1=var(11)=0\nv=12','trigger1=(enemynear,stateno)=5100\nv=12')
                if k>22:
                    b=b.replace('fall=1\n','fall=1\np2stateno=7030\n')
                    b+='[Statedef 7030]\ntype=L\nmovetype=H\nphysics=N\nanim=5160\nctrl=0\n'+('[State 7030, v]\ntype=HitFallVel\ntrigger1=time=0\n' if k==23 else '')+f'[State 7030, via]\ntype=SelfState\ntrigger1=time=5\nvalue={5101 if k==25 else 5110}\n'
                b+=f'[Statedef 7018]\ntype={"S" if k>=8 else "L"}\nmovetype=I\nphysics=N\nanim=0\nvelset=0,0\nctrl=0\n[State 7018, niente]\ntype=Null\ntrigger1=1\n'
                b+='[Statedef -2]\n[State -2, spinta]\ntype=PlayerPush\ntrigger1=1\nvalue=0\n'
                b+=''.join(punto(n+1,40+14*n,v).replace('State 7000','State -2').replace('trigger1=teamside=1','trigger1=teamside=1 && stateno=7010 && time>210') for n,v in enumerate(('100+var(10)','40+var(11)','160+var(11)-var(10)','160+20*var(12)')))
                b=b.encode()
            open(D98+f'/{nome}.{e}','wb').write(b)
