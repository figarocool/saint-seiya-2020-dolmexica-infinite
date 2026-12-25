#!/bin/bash
# dbgp2.sh sonda primo passo [volte] : MUGEN vero con le scritte di P2, foglio di 100 fotogrammi da "primo" ogni "passo"
n=$1; export DISPLAY=:81 G=/dev/shm/cavalieri-orig WINEPREFIX=/dev/shm/cavalieri-orig/wine-81 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/corto
wine cdz.exe -nosound -p1 "$n\\$n.def" -p2 "$n\\$n.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep ${INI:-3.5}; for i in $(seq ${4:-2}); do xdotool keydown ctrl keydown d; sleep .1; xdotool keyup d keyup ctrl; sleep .2; done
ffmpeg -loglevel error -y -f x11grab -framerate 60 -video_size 960x540 -i :81+32,127 -t ${5:-6} -c:v libx264 -preset ultrafast -crf 12 /dev/shm/cdz-prove/volo.mp4
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:81" /proc/$p/environ 2>/dev/null && kill $p; done
cd /dev/shm/cdz-prove; rm -f dd/*; ffmpeg -loglevel error -y -i volo.mp4 -vf "crop=345:27:0:508" dd/a%04d.png; python3 - $2 $3 <<'Q'
from PIL import Image,ImageDraw
import glob,sys
f=sorted(glob.glob('/dev/shm/cdz-prove/dd/a*.png'))[int(sys.argv[1])::int(sys.argv[2])]
o=Image.new('RGB',(1920,1075))
for k,x in enumerate(f[:100]):
    a=Image.open(x).convert('RGB').resize((480,42)); ImageDraw.Draw(a).text((440,2),x[-8:-4],(255,0,0)); o.paste(a,(k//25*480,k%25*43))
o.save('/dev/shm/cdz-prove/d.png')
Q
