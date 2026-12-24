#!/bin/bash
# Fa combattere ogni personaggio dell'elenco e scrive l'esito in personaggi-esito.txt
export R=/dev/shm/cavalieri-orig; mkdir -p $R/pers; : > $R/personaggi-esito.txt
uno() { i=$1; p=$2; a=$(date +%s); rm -f $R/pers/$i/*.png
  e=$(ESEGUIBILE=$R/cavalieri-prova TEMPO=60 /home/stefano/Scrivania/sorgenti/cavalieri-vita/prova-pc.sh "$R/pers/$i" "$p|Bronze Saints/Shiryu/Shiryu.def|SA_Beach.def" 150 900 1500 2>/dev/null)
  echo "$i|$e|$(( $(date +%s)-a ))s|$p|$(tail -c 300 $R/pers/$i/log.txt | tr '\n' ' ')" >> $R/personaggi-esito.txt; }
export -f uno
nl -ba -w3 -nrz -s'|' $R/personaggi.txt | tr '|' '\n' | xargs -d '\n' -n 2 -P 6 bash -c 'uno "$1" "$2"' _
echo FINE >> $R/personaggi-esito.txt
