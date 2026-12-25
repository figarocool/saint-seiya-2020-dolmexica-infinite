#!/bin/bash
# fianco.sh id def inizioOriginale inizioNostro passo : affianca i fotogrammi del video di debug (60 al secondo) e i nostri, righe alternate
S=/tmp/claude-1000/s/084981175825/scratchpad; W=/dev/shm/cdz-prove/fianco/$1; rm -rf $W; mkdir -p $W/o $W/n; cd $W/n; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done
F=$(python3 -c "print(' '.join(str($4+$5*k) for k in range(24)))"); { for i in $F; do echo "$i foto $(printf %05d $i).ppm"; done; echo "$(($4+$5*24+2)) fine"; } > c.txt
CDZ_FERMI=1 CDZ_TELECAMERA=t.txt CDZ_LOTTA="Prova/$1/$2|Bronze Saints/Shiryu/Shiryu.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt nice timeout 60 $S/bin/${FINALE:-finale6} >log.txt 2>&1
ffmpeg -loglevel error -y -i /dev/shm/cdz-prove/mossf/$1-d.mp4 -vf "select='gte(n,$3)*not(mod(n-$3,$5))',scale=320:180" -vsync 0 -frames:v 24 $W/o/%03d.png
python3 - $W $3 $5 <<'Q'
import sys,glob
from PIL import Image,ImageDraw
W,ini,p=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
o=Image.new('RGB',(1920,1440)); a=sorted(glob.glob(W+'/o/*.png')); b=sorted(glob.glob(W+'/n/*.ppm'))
for k in range(24):
    r,c=divmod(k,6)
    for q,l in enumerate((a,b)):
        if k<len(l):
            i=Image.open(l[k]).convert('RGB').resize((320,180)); ImageDraw.Draw(i).text((130,30),('MUGEN %d'%(ini+k*p)) if q==0 else 'nostro '+l[k][-9:-4],(255,255,0)); o.paste(i,(c*320,(2*r+q)*180))
o.save('/dev/shm/cdz-prove/d.png')
Q
