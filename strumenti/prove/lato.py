# lato.py ID da passo [n] : fianco a fianco, tre righe originale e tre nostre, 10 fps dall'inizio dell'incontro
import sys; a=sys.argv; sys.argv=['x','punti']
exec(open('/tmp/claude-1000/s/084981175825/scratchpad/cfr.py').read())
i,da,passo=a[1],int(a[2]),int(a[3]); F=Image.new('RGB',(1920,1080))
for r,s in enumerate('on'):
    G=leggi(D+i+f'-{s}.mp4',320,180,10); ia=inizio(leggi(D+i+f'-{s}.mp4',48,27,10)); print(s,len(G),ia)
    for k in range(18): F.paste(Image.fromarray(G[min(len(G)-1,ia+da+k*passo)]),(k%6*320,k//6*180+r*540))
F.save('/dev/shm/cdz-prove/d.png')
