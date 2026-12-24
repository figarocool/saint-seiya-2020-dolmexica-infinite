# Legge i filmati della sonda. leggi() da' per ogni fotogramma del gioco i valori scritti sullo schermo (unita' da 320).
import subprocess,sys
import numpy as np
W,H=960,540
NOMI='x y zoom tempo tappa gamew sinistra destra spx spy fronte alto screenw gameh dietro'.split()
FAT=[(-160,2),(-160,2),(0,1/250),(-20,1),(-20,1/5),(0,4),(-160,3),(-160,3),(0,2),(-100,2),(0,3),(-160,3),(0,4),(0,4),(0,3)]
def valori(a):
    v={}
    for n,(nome,(o,f)) in enumerate(zip(NOMI,FAT)):
        r=a[120+24*n].astype(int); m=np.where((r[:,0]>240)&(r[:,1]<20)&(r[:,2]>240))[0]
        # i due effetti di prova sono piu' larghi: si tengono solo i tratti da 12 punti
        t=[g for g in np.split(m,np.where(np.diff(m)>1)[0]+1) if 9<=len(g)<=14]
        v[nome]=(t[0].mean()/3+0.2+o)*f if t else None
    if None in (v['tempo'],v['tappa'],v['x'],v['y'],v['zoom']): return None
    v['k']=round(v['tappa']); v['t']=(round(v['tempo'])-v['k']*80)%240
    return v
def leggi(f):
    p=subprocess.Popen(['ffmpeg','-loglevel','error','-i',f,'-f','rawvideo','-pix_fmt','rgb24','-'],stdout=subprocess.PIPE)
    visti=set()
    while True:
        b=p.stdout.read(W*H*3)
        if len(b)<W*H*3: break
        v=valori(np.frombuffer(b,np.uint8).reshape(H,W,3))
        if v and v['t']<80 and (v['k'],v['t']) not in visti: visti.add((v['k'],v['t'])); yield v
if __name__=='__main__':
    for f in sys.argv[1:]:
        print('==',f.split('/')[-1])
        for v in leggi(f):
            if v['t'] in (60,61) or (v['k']>=17 and v['t']%8<2): print(v['k'],v['t'],' '.join(f'{n}={v[n]:.1f}' if n!='zoom' else f'z={v[n]:.3f}' for n in NOMI if n not in('tempo','tappa') and v[n] is not None))
