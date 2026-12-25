# tanti.py passo id... : per ogni personaggio una riga originale e una nostra, 12 riquadri, allineati all'inizio dell'incontro
import sys; a=sys.argv; sys.argv=['x','punti']
exec(open('/tmp/claude-1000/s/084981175825/scratchpad/cfr.py').read())
passo=int(a[1]); ids=a[2:]; F=Image.new('RGB',(1920,180*len(ids)))
for q,i in enumerate(ids):
    for r,s in enumerate('on'):
        G=leggi(D+i+f'-{s}.mp4',160,90,10); ia=inizio(leggi(D+i+f'-{s}.mp4',48,27,10))
        for k in range(12): 
            z=ia+k*passo
            if z<len(G): F.paste(Image.fromarray(G[z]),(k*160,q*180+r*90))
F.save('/dev/shm/cdz-prove/d.png')
