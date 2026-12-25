#!/bin/bash
# semi.sh "4 5 6" ID... : rifilma i personaggi con altri semi del caso e dice quale somiglia di piu' all'originale (entrate e mosse scelte a sorte).
# I filmati provvisori stanno in mossf/ID_sN-n.mp4 e si cancellano da soli. PROG=nome del programma in bin/
S=/tmp/claude-1000/s/084981175825/scratchpad; D=/dev/shm/cdz-prove; semi=$1; shift
uno(){ i=$1; s=$2; d=$(grep -P "^$i\t" $D/elenco.tsv | cut -f2); W=$D/mossf/${i}_s$s; rm -rf $W; mkdir -p $W; cd $W; for x in assets font fonts; do ln -sfn $D/mossen/$x $x; done
{ for t in $(seq 200 6 3200); do printf '%d foto tubo.ppm\n' $t; done; echo 3205 fine; } > c.txt; mkfifo tubo.ppm
ffmpeg -loglevel error -y -f image2pipe -c:v ppm -framerate 10 -i tubo.ppm -vf scale=320:180 -c:v libx264 -preset ultrafast -crf 18 ../${i}_s$s-n.mp4 & F=$!; exec 7>tubo.ppm
CDZ_FERMI=1 CDZ_LOTTA="Prova/$i/$d|Bronze Saints/Shiryu/Shiryu.def|stage-garde4.def" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy CDZ_VELOCE=1 CDZ_SEME=$s CDZ_COPIONE=c.txt nice timeout 80 $S/bin/${PROG:-finale7} > log.txt 2>&1 7>&-
exec 7>&-; wait $F; ln -sfn $D/mossf/$i-o.mp4 $D/mossf/${i}_s$s-o.mp4; python3 $S/cfr.py punti ${i}_s$s; rm -rf $W $D/mossf/${i}_s$s-o.mp4; [ -n "$TIENI" ] || rm -f $D/mossf/${i}_s$s-n.mp4; }
export -f uno; export S D PROG TIENI; for i in "$@"; do for s in $semi; do echo $i $s; done; done | xargs -n2 -P6 bash -c 'uno $0 $1' | sort -k1,1.3 -k3,3n | awk '{k=substr($1,1,3)} k!=p{print} {p=k}'
