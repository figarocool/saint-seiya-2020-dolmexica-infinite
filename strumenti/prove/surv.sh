#!/bin/bash
# surv.sh schermo voce nome : Survival nel MUGEN vero, F1 abbatte l'avversario; una foto ogni 2 secondi
G=/dev/shm/cavalieri-orig; T=/dev/shm/cdz-prove/volti; S=$1; export DISPLAY=:$1 WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/gioco
k(){ xdotool keydown $1; sleep 0.08; xdotool keyup $1; sleep 0.25; }
wine cdz.exe -nosound >/dev/null 2>&1 & sleep 15; for i in $(seq $2); do k s; done; k p; sleep 7; k p; sleep 1; k p; sleep 1; k p; sleep 1; k p
for i in $(seq -w 0 39); do ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$S+32,127 -frames:v 1 -vf scale=240:135 $T/$3-$i.png; k minus; k F1; sleep 1; done
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$S" /proc/$p/environ 2>/dev/null && kill $p; done
cd $T; python3 -c "
from PIL import Image
F=Image.new('RGB',(1920,675))
for i in range(40): F.paste(Image.open(f'$3-{i:02d}.png').convert('RGB'),((i%8)*240,(i//8)*135))
F.save('$3.png')"; rm $T/$3-??.png
