#!/bin/bash
# stato.sh id numero... : stampa gli stati di un personaggio di prova
cd /dev/shm/cdz-prove/mosse/Prova/$1; shift; for n in "$@"; do for f in *.cns *.cmd *.st *.CNS *.ST; do [ -f "$f" ] && LC_ALL=C tr -d '\r' < "$f" | LC_ALL=C awk -v n=$n 'tolower($0)~/^ *\[ *statedef/{c=0} tolower($0)~("^ *\\[ *statedef *"n"[^0-9]"){c=1} c' | grep -av '^ *;' | grep -av '^ *$' | sed 's/ *;.*//'; done; done
