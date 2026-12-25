#!/bin/bash
export FINALE=finale5; S=/tmp/claude-1000/s/084981175825/scratchpad
tr '\t' '\n' < /dev/shm/cdz-prove/elenco.tsv | xargs -d '\n' -n2 -P5 $S/mossen6.sh | tee /dev/shm/cdz-prove/tuttin.txt
