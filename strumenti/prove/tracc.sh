#!/bin/bash
# tracc.sh id def [prog] : traccia (CDZ_TELECAMERA) riassunta ai cambi di stato
W=/dev/shm/cdz-prove/tr-$1; rm -rf $W; mkdir -p $W; cd $W; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; echo '3205 fine' > c.txt
CDZ_TELECAMERA=t.txt CDZ_FERMI=1 CDZ_LOTTA="Prova/$1/$2|Bronze Saints/Shiryu/Shiryu.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 ${3:-~/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc} > log.txt 2>&1
awk '{k=$1"|"$6"|"$8} k!=p{print NR,"P1",$1,"t",$2,"cam",$3,$4,$5,"P2",$6,"vita",$8,"rs",$9,"y",$10,"x",$12,$13} {p=k}' t.txt
