#!/bin/bash
# lingua.sh programma lingua prova : apre il gioco in quella lingua e fotografa. Prove: menu opzioni tasti info scelta lotta
W=/dev/shm/cdz-prove/lingua/$2-$3; rm -rf $W; mkdir -p $W; cd $W; for d in assets font fonts; do ln -s ~/Scrivania/Saint-Seiya-Mugen/$d $d; done
giu() { for ((k=0;k<$2;k++)); do echo "$(($1+k*10)) giu 4"; done; }
case $3 in
menu) echo "300 foto a.ppm"; echo "310 fine";;
info) echo "200 f1 4"; echo "300 foto a.ppm"; echo "310 fine";;
opzioni) giu 200 9; echo "320 a 4"; echo "420 foto a.ppm"; giu 430 8; echo "530 a 4"; echo "560 foto b.ppm"; echo "570 b 4"; echo "600 fine";;
tasti) giu 200 9; echo "320 a 4"; giu 420 7; echo "520 a 4"; echo "550 foto a.ppm"; echo "560 a 4"; echo "600 foto b.ppm"; echo "610 fine";;
scelta) giu 200 ${VOCE:-1}; echo "300 a 4"; for t in 380 420 460 500 540 580 620 660 700; do echo "$t foto $t.ppm"; echo "$((t+5)) a 4"; done; echo "720 fine";;
lotta) for t in 500 700 900 1100 1300 1500 1700 1900 2100; do echo "$t foto $t.ppm"; done; echo "2110 fine";;
esac | sort -n > c.txt
export SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=1 CDZ_LINGUA=$2 CDZ_COPIONE=c.txt
[ $3 = lotta ] && export CDZ_LOTTA="$LOTTA" CDZ_VINCI=300
timeout 55 $1 > log.txt 2>&1; echo "$2 $3 esito $? foto $(ls *.ppm 2>/dev/null | wc -l)"
