#!/bin/bash
# pers.sh id : tutti i comandi del personaggio, uno per riga, in <scratch>/p-id.txt
S=/tmp/claude-1000/s/084981175825/scratchpad; cd /dev/shm/cdz-prove/mosse/Prova/$1; for f in *.cns *.st *.cmd *.CNS *.CMD; do [ -f "$f" ] && { tr -d '\r' < "$f"; echo; }; done | LC_ALL=C grep -av '^ *;' | LC_ALL=C sed 's/ *;.*//;s/	/ /g;s/  */ /g' | LC_ALL=C grep -av '^ *$' | paste -sd'|' | sed 's/|\[/\n[/g;s/ = /=/g' > $S/p-$1.txt
