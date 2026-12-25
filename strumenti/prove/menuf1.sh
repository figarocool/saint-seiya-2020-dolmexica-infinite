#!/bin/bash
# menuf1.sh : menu principale, riquadro F1 aperto e richiuso, nel nostro gioco (foto m0 m1 m2 e il movimento s*)
W=/dev/shm/cdz-prove/menuf1; mkdir -p $W; cd $W; for d in assets font fonts; do ln -sfn ~/Scrivania/Saint-Seiya-Mugen/$d $d; done
{ echo "400 foto m0.ppm"; echo "410 f1"; for k in 1 7 14 23; do echo "$((410+k)) foto s$k.ppm"; done; echo "500 foto m1.ppm"; echo "510 giu 6"; echo "540 foto m2.ppm"; echo "550 f1"; echo "640 foto m3.ppm"; echo "645 fine"; } > c.txt
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 60 /home/stefano/Scrivania/sorgenti/cavalieri-vita/cavalieri-pc > log.txt 2>&1; echo "esito $?"
