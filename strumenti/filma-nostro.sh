#!/bin/bash
# filma-nostro.sh personaggio livello.def ultimo-fotogramma : filma la nostra versione (un'immagine ogni 2 fotogrammi) in sonda/<personaggio>-nostro.mkv
R=/dev/shm/cavalieri-orig/sonda; D=$R/$1-nostro; cd "$(dirname "$0")/.."
TEMPO=100 ./prova-pc.sh $D "$1/$1.def|$1/$1.def|$2" $(seq ${PASSO:-2} ${PASSO:-2} $3)
for f in $(ls $D | grep png | sort -n); do echo "file '$D/$f'"; done > $D/l.txt
ffmpeg -loglevel error -y -r 30 -f concat -safe 0 -i $D/l.txt -vf "scale=960:544,crop=960:540:0:2" -c:v libx264rgb -qp 0 -preset ultrafast $R/$1-nostro.mkv; rm -- "${D:?}"/*.png
