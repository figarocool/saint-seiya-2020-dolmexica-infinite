#!/bin/bash
# arcade-originale.sh uscita.mkv secondi : arcade completa nell'originale, abbattendo ogni avversario con F1
S=81; R=/dev/shm/cavalieri-orig; T=$2; export DISPLAY=:$S; pgrep -f "Xvfb :$S" >/dev/null || { setsid Xvfb :$S -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1; }
ffmpeg -loglevel error -y -f x11grab -framerate 4 -video_size 960x540 -i :$S+32,127 -t $((T+12)) -c:v libx264 -qp 20 -preset ultrafast "$1" &
SCHERMO=$S "$(dirname "$0")/../gioca-originale.sh" $R/arc "9 p 3 p 2 p 2 p $(for i in $(seq $((T/4))); do echo -n '3.5 F1 '; done)"; wait
