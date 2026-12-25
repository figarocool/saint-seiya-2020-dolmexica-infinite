#!/bin/bash
# vec.sh schermo sonda.sh [secondi] : rifa' una sonda dichiarando il personaggio per il MUGEN vecchio
S=/tmp/claude-1000/s/084981175825/scratchpad; n=$(grep -o -m1 "T=/dev/shm/cdz-prove/[a-z0-9]*" $S/$2 | sed 's/.*\///'); m=vec-$n
sed -E "s#cdz-prove/$n([/;' ]|\$)#cdz-prove/$m\1#g; s/:81/:$1/g; s/wine-81/wine-$1/g; s#(python3 strumenti/crea-sonda.py [^;&]*>/dev/null)#\1; sed -i -E 's/^mugenversion.*/mugenversion=04,14,2002/I' \$T/*/*.def#" $S/$2 > /dev/shm/cdz-prove/$m.sh
grep -q 'mugenversion=04' /dev/shm/cdz-prove/$m.sh || { echo "$2 non adattata"; exit; }
bash /dev/shm/cdz-prove/$m.sh $3 2>&1 | sed 's/np.float64//g' | sed "s/^/$2 /"
