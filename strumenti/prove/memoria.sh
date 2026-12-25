#!/bin/bash
# memoria.sh casella seme : una partita con il controllo degli errori di memoria (make CONTROLLO=1)
S=/tmp/claude-1000/s/084981175825/scratchpad; O=/dev/shm/cdz-prove/pegaso/memoria; W=$O/w$1-$2; mkdir -p $W; cd $W
for d in assets font fonts; do ln -sfn ~/Scrivania/Saint-Seiya-Mugen/$d $d; done
python3 $S/massa.py $1 $2 x | grep -v foto > c.txt
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ASAN_OPTIONS=halt_on_error=0:detect_leaks=0 CDZ_VELOCE=1 CDZ_VINCI=100 CDZ_SEME=$(($2*1000+$1)) CDZ_COPIONE=c.txt nice timeout 240 $S/bin/controllo10 > log.txt 2>&1; e=$?
n=$(grep -ac 'ERROR: AddressSanitizer' log.txt); echo "$e|$n|$1|$2" >> $O/esiti; [ $e$n = 00 ] && rm -r $W
