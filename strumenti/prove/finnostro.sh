#!/bin/bash
# finnostro.sh nome giu destra(-sinistra) fotogrammi : arcade di un incontro nel nostro gioco, una foto ogni 180 fotogrammi (3 s)
S=/tmp/claude-1000/s/084981175825/scratchpad; W=/dev/shm/cdz-prove/fin/$1; mkdir -p $W; cd $W; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/corto/$d $d; done
{ echo "230 a 4"; t=330; for((i=0;i<$2;i++)); do echo "$t giu 4"; t=$((t+10)); done; n=$3; k=destra; [ $n -lt 0 ] && k=sinistra && n=$((-n)); for((i=0;i<n;i++)); do echo "$t $k 4"; t=$((t+10)); done
echo "$((t+10)) foto sel.ppm"; echo "$((t+20)) a 4"; for((i=t+60;i<$4;i+=180)); do printf "%d foto n%05d.ppm\n" $i $i; done; echo "$4 fine"; } > c.txt
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_VINCI=60 CDZ_SEME=3 CDZ_COPIONE=c.txt nice timeout 100 $S/bin/finale8 > log.txt 2>&1; echo "$1 $?"
python3 - "$1" <<'P'
import glob,sys
from PIL import Image
f=sorted(glob.glob('n*.ppm'))[:36]; o=Image.new('RGB',(1920,180*((len(f)+5)//6)))
for i,p in enumerate(f): o.paste(Image.open(p).convert('RGB').resize((320,180)),(i%6*320,i//6*180))
o.save('../'+sys.argv[1]+'.png')
P
rm -f n*.ppm
