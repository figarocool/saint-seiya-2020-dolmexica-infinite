#!/bin/bash
# filma nel MUGEN vero tutti i personaggi mancanti, 5 schermi in parallelo
S=/tmp/claude-1000/s/084981175825/scratchpad
python3 -c "
import json
d=json.load(open('/dev/shm/cdz-prove/mosse/lista.json'))
it=d.items() if isinstance(d,dict) else ((v.get('id'),v) for v in d)
for k,v in it: print(str(k)+'\t'+v['defi'].split('/')[-1].split('\\\\')[-1])" > /dev/shm/cdz-prove/elenco.tsv
for w in 0 1 2 3 4; do ( awk -v w=$w 'NR%5==w' /dev/shm/cdz-prove/elenco.tsv | while IFS=$'\t' read id def; do
 [ -s /dev/shm/cdz-prove/mossf/$id-o.mp4 ] || $S/mosseo.sh $((91+w)) $id "$def" 50 </dev/null; done ) & done; wait
