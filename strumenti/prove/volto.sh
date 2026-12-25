#!/bin/bash
# volto.sh casella : una partita in quella casella; esito e ritaglio della barra con i due volti
S=/tmp/claude-1000/s/084981175825/scratchpad; B=~/Scrivania/Saint-Seiya-Mugen; O=/dev/shm/cdz-prove/pegaso/volti; W=$O/w$1; mkdir -p $W; cd $W
for d in assets font fonts; do ln -sfn $B/$d $d; done
python3 $S/massa.py $1 41 x | grep -v fine > c.txt; F=$(tail -1 c.txt | cut -d' ' -f1); for k in 1500 2300 3100; do echo "$((F+k)) foto b$k.ppm"; done >> c.txt; echo "$((F+3600)) fine" >> c.txt
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_VINCI=100 CDZ_SEME=$((41000+$1)) CDZ_COPIONE=c.txt nice timeout 150 $S/bin/finale10 > log.txt 2>&1; e=$?
for k in 1500 2300 3100; do ffmpeg -loglevel error -y -i b$k.ppm -vf "crop=iw:ih/7:0:0,scale=480:-1" $O/$(printf %03d $1)-$k.png; done
echo "$e|$1" >> $O/esiti; [ $e = 0 ] && rm -r $W
