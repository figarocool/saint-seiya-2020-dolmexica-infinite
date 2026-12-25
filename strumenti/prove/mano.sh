#!/bin/bash
S=/tmp/claude-1000/s/084981175825/scratchpad; n=$2-$1-$3; python3 $S/mano.py $1 $2 $3 $S/mano/$n > $S/mano/$n.txt; cd ~/Scrivania/Saint-Seiya-Mugen
ASAN_OPTIONS=detect_leaks=0:log_path=$S/mano/$n.asan SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy LP_NUM_THREADS=1 CDZ_VELOCE=1 CDZ_SEME=$3 CDZ_COPIONE=$S/mano/$n.txt nice timeout 280 ${E:-$HOME/Scrivania/sorgenti/cavalieri-vita/cavalieri-controllo} > $S/mano/$n.log 2>&1
echo "$?|$n" >> $S/mano/esiti
