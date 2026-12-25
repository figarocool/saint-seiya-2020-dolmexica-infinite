#!/bin/bash
# nuo.sh schermo sonda.sh [secondi] : la sonda com'e' (1.1), su uno schermo a scelta
S=/tmp/claude-1000/s/084981175825/scratchpad
sed -E "s/:81/:$1/g; s/wine-81/wine-$1/g" $S/$2 > /dev/shm/cdz-prove/nuo-$2; bash /dev/shm/cdz-prove/nuo-$2 $3 2>&1 | sed 's/np.float64//g' | sed "s/^/1.1 $2 /"
