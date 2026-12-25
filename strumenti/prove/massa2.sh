#!/bin/bash
S=/tmp/claude-1000/s/084981175825/scratchpad; n=$1-$2; W=/dev/shm/cdz-prove/massa2/w$n; mkdir -p $W; cd $W; ln -sfn ~/Scrivania/Saint-Seiya-Mugen/assets assets; ln -sfn ~/Scrivania/Saint-Seiya-Mugen/font font; ln -sfn ~/Scrivania/Saint-Seiya-Mugen/fonts fonts
python3 $S/massa.py $1 $2 /dev/shm/cdz-prove/massa2/$n > c.txt
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_VINCI=100 CDZ_SEME=$(($2*1000+$1)) CDZ_COPIONE=c.txt nice timeout 240 $S/bin/finale8 > log.txt 2>&1; e=$?
echo "$e|$1|$2" >> /dev/shm/cdz-prove/massa2/esiti; [ $e = 0 ] && rm -r $W
