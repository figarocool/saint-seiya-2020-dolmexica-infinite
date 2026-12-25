#!/bin/bash
# confsonda.sh nome... : la nostra telecamera contro quella filmata nell'originale, tappa per tappa
cd ~/Scrivania/sorgenti/cavalieri-vita; R=/dev/shm/cavalieri-orig/sonda
for n in "$@"; do T=/dev/shm/cdz-prove/cs-$n; mkdir -p $T; cd $T; for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done; echo "1500 fine" > c.txt
CDZ_TELECAMERA=$R/$n.nostro CDZ_FERMI=1 CDZ_LOTTA="$n/$n.def|$n/$n.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 ~/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > log.txt 2>&1
cd ~/Scrivania/sorgenti/cavalieri-vita; SOGLIA=1 python3 strumenti/confronta-telecamera.py $R/$n.mkv $R/$n.nostro 2>/dev/null; done
