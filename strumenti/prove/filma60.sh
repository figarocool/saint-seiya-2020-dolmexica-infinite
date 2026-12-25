#!/bin/bash
# filma60.sh personaggio ultimo-fotogramma : filma il nostro gioco con una sonda, un'immagine per ogni fotogramma, senza file intermedi
P=/home/stefano/Scrivania/sorgenti/cavalieri-vita; n=$1; W=/dev/shm/cdz-prove/f60-$n; rm -rf "$W"; mkdir -p $W; cd $W
mkdir -p /dev/shm/cdz-prove/mosse/$n; cp /dev/shm/cavalieri-orig/gioco/chars/$n/* /dev/shm/cdz-prove/mosse/$n/
for d in assets font fonts; do ln -sfn /dev/shm/cdz-prove/mossen/$d $d; done
{ for i in $(seq 1 $2); do echo "$i foto tubo.ppm"; done; echo "$(($2+5)) fine"; } > c.txt; mkfifo tubo.ppm
ffmpeg -loglevel error -y -f image2pipe -c:v ppm -framerate 60 -i tubo.ppm -vf "scale=960:-2,crop=960:540" -c:v libx264rgb -qp 0 -preset ultrafast n.mkv & F=$!
exec 7>tubo.ppm
CDZ_FERMI=1 CDZ_LOTTA="$n/$n.def|$n/$n.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=3 CDZ_COPIONE=c.txt timeout 200 ${ESEGUIBILE:-$P/cavalieri-pc} > log.txt 2>&1 7>&-; echo "$n esito $?"
exec 7>&-; wait $F
