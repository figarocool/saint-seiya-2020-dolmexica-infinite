#!/bin/bash
# livnostro.sh livello : lottatori fermi nel nostro gioco
S=/tmp/claude-1000/s/084981175825/scratchpad; W="/dev/shm/cdz-prove/liv/$1"; mkdir -p "$W"; cd "$W"; for d in assets font fonts; do ln -sfn ~/Scrivania/Saint-Seiya-Mugen/$d $d; done
printf '1500 foto a.ppm\n1530 foto b.ppm\n1560 foto c.ppm\n1570 fine\n' > c.txt
CDZ_FERMI=1 CDZ_LOTTA="Bronze Saints/Seiya de Pegaso/Seiya de Pegaso.def|Bronze Saints/Shiryu/Shiryu.def|$1.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt nice timeout 50 $S/bin/finale3 > log.txt 2>&1; echo "$1 $?"
