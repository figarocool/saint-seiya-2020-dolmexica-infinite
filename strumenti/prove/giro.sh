#!/bin/bash
# giro completo: filma tutti i nostri, poi punteggi
S=/tmp/claude-1000/s/084981175825/scratchpad; $S/tuttin.sh >/dev/null; cd /dev/shm/cdz-prove
cut -f1 elenco.tsv | xargs -n6 -P5 nice python3 $S/cfr.py punti > punti-nuovi.txt; mv punti-nuovi.txt punti.txt
echo "falliti:"; grep -v ' 0$' tuttin.txt; grep ERR punti.txt; sort -k3,3 -n -r punti.txt | awk '{n++; s+=$3; if($3>25)a++; if($3>15)b++} END{print n" personaggi, media "s/n", sopra 25: "a", sopra 15: "b}'; sort -k3,3 -n -r punti.txt | head -40
