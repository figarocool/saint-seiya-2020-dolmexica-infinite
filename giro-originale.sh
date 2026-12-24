#!/bin/bash
# Fotografa nell'originale ogni personaggio dell'elenco, su tre schermi virtuali sfasati.
export R=/dev/shm/cavalieri-orig Q=$(dirname "$(realpath "$0")"); mkdir -p $R/pers-orig
giro() { sleep $(($1*3)); n=0; while IFS= read -r p; do n=$((n+1)); [ $((n%3)) = $1 ] || continue
  i=$(printf %03d $n); e=$(SCHERMO=$((81+$1)) timeout 40 "$Q/strumenti-originale.sh" "$R/pers-orig/$i" SA_Beach.def "${p//\//\\}" 'Bronze Saints\Shiryu\Shiryu.def' 7 10 2>&1); echo "$i|$e|$p" >> $R/pers-orig/esito.txt; done < $R/personaggi.txt; }
: > $R/pers-orig/esito.txt; giro 0 & giro 1 & giro 2 & wait; echo FINE >> $R/pers-orig/esito.txt
