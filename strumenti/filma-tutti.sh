#!/bin/bash
# filma l'originale con la sonda su tutti i livelli: cinque alla volta, ognuno sul proprio schermo
Q=$(dirname "$(dirname "$(realpath "$0")")"); G=/dev/shm/cavalieri-orig/gioco/stages
mapfile -t L < <(ls $G/*.def | xargs -d '\n' -n1 basename | sed 's/\.def$//')
for n in 0 1 2 3 4; do (for ((i=n;i<${#L[@]};i+=5)); do "$Q/strumenti/filma-sonda.sh" "${L[$i]}" $((81+n)) 42; done) & done; wait; echo fatto ${#L[@]}
