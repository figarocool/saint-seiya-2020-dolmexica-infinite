#!/bin/bash
# prova-telecamera.sh livello... : la nostra versione con la sonda, confrontata col filmato dell'originale (4 alla volta)
Q=$(dirname "$(dirname "$(realpath "$0")")"); export Q R=/dev/shm/cavalieri-orig
una(){ CDZ_TELECAMERA="$R/sonda/$1.nostro" TEMPO=55 "$Q/prova-pc.sh" "$R/sonda/p-$1" "sonda/sonda.def|sonda/sonda.def|$1.def" ${FOTO:-420 940} > "$R/sonda/$1.esito" 2>&1; echo "$(cat "$R/sonda/$1.esito") $(python3 "$Q/strumenti/confronta-telecamera.py" "$R/sonda/$1.mkv" "$R/sonda/$1.nostro" 2>&1 | tail -22)"; }
export -f una; printf '%s\0' "$@" | xargs -0 -P 5 -I{} bash -c 'una "$1"' _ {}
