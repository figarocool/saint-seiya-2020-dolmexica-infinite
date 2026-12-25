#!/bin/bash
# giroparte.sh ID... : rifilma solo questi personaggi con bin/finale7 e ne aggiorna i punteggi
S=/tmp/claude-1000/s/084981175825/scratchpad; cd /dev/shm/cdz-prove; E=$(mktemp -p $S); P=$(mktemp -p $S)
for i in "$@"; do grep -P "^$i\t" elenco.tsv; done | tr '\t' '\n' | FINALE=finale7 xargs -d '\n' -n2 -P5 nice $S/mossen6.sh > $E
printf '%s\n' "$@" | xargs -n4 -P5 nice python3 $S/cfr.py punti > $P
echo "falliti:"; grep -v ' 0$' $E; grep ERR $P; sort -k3,3 -nr $P
(flock 9; awk 'NR==FNR{v[$1]=$0;next} ($1 in v){print v[$1];next} {print}' $P punti.txt > punti.tmp && mv punti.tmp punti.txt) 9>punti.lock
