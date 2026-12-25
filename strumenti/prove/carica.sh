#!/bin/bash
# carica.sh schermo nome : dice se il MUGEN vero carica il personaggio
export DISPLAY=:$1 G=/dev/shm/cavalieri-orig; export WINEPREFIX=$G/wine-$1 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; cd $G/corto
wine cdz.exe -nosound -p1 "$2\\$2.def" -p2 "$2\\$2.def" -s stage-garde4.def -rounds 1 >/dev/null 2>&1 & sleep 6
ffmpeg -loglevel error -y -f x11grab -video_size 960x540 -i :$1+32,127 -frames:v 1 /dev/shm/cdz-prove/car-$2.png
for p in $(pgrep -f cdz.exe); do grep -qzx "DISPLAY=:$1" /proc/$p/environ 2>/dev/null && kill $p; done
python3 -c "
from PIL import Image
p=Image.open('/dev/shm/cdz-prove/car-$2.png').convert('RGB').getpixel((600,350)); print('$2','NON CARICA' if p==(255,255,255) else 'ok',p)"
