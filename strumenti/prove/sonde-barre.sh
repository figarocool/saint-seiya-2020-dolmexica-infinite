#!/bin/bash
# sonde-barre.sh : dalle sonde "arbitro" e "barre" ricava "arbko" (K.O. al primo colpo) e "livelli2" (energia a 2500 e poi a 500)
C=/dev/shm/cavalieri-orig/gioco/chars
for c in "arbitro arbko" "barre livelli2"; do read da a <<< "$c"; mkdir -p $C/$a
for f in $C/$da/*; do b=$(basename $f); cp $f $C/$a/${b/$da/$a}; done; sed -i "s/$da/$a/g" $C/$a/$a.def; done
sed -i 's/damage=ifelse(var(0)=1,300,2000),0/damage=2000,0/' $C/arbko/arbko.cns
python3 - $C/livelli2/livelli2.cns <<'P'
import sys
f=sys.argv[1]; c=open(f).read()
c=c.replace('value=1500\n','value=2500\n[State -2, energia2]\ntype=PowerSet\ntrigger1=gametime=330\nvalue=500\n',1); open(f,'w').write(c)
P
