#!/bin/bash
# mossen6.sh id def : mosse automatiche nel nostro gioco -> filmato a 10 al secondo; le foto passano da un tubo, senza occupare spazio
S=/tmp/claude-1000/s/084981175825/scratchpad; W=/dev/shm/cdz-prove/mossf/$1; rm -rf $W; mkdir -p $W; cd $W; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done
{ for i in $(seq 200 6 3200); do printf '%d foto tubo.ppm\n' $i; done; echo 3205 fine; } > c.txt; mkfifo tubo.ppm
ffmpeg -loglevel error -y -f image2pipe -c:v ppm -framerate 10 -i tubo.ppm -vf scale=320:180 -c:v libx264 -preset ultrafast -crf 18 ../$1-n.mp4 & F=$!
exec 7>tubo.ppm
CDZ_FERMI=1 CDZ_LOTTA="Prova/$1/$2|Bronze Saints/Shiryu/Shiryu.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt nice timeout 80 $S/bin/${FINALE:-finale6} > log.txt 2>&1 7>&-; e=$?
exec 7>&-; wait $F; echo "$1 $e"
