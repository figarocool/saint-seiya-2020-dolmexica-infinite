#!/bin/bash
# prepara-gioco.sh archivio.rar cartella : crea la cartella pronta da giocare su Linux, Windows e da copiare sulla PS Vita.
# Se i dati ci sono gia', aggiorna solo i programmi. (LIBRERIE = cartella fatta da librerie-windows.sh)
set -e
Q=$(dirname "$(dirname "$(realpath "$0")")"); D=$2; mkdir -p "$D"; D=$(realpath "$D")
if [ ! -f "$D/assets/data/mugen.cfg" ]; then
  RAR=$(realpath "$1"); T=$(mktemp -d "$D/estrazione.XXXX")
  for c in chars data font sound stages; do unrar x -idq "$RAR" "*/$c/*" "$T/"; done
  mv "$T"/*/ "$D/assets"; rmdir "$T"; rm -rf "$D/assets/old_tools"
fi
cp "$Q/cavalieri-pc" "$D/cavalieri"; strip "$D/cavalieri"
cp "$Q/build-windows/cavalieri.exe" "${LIBRERIE:-$Q/librerie-windows}/bin/SDL2.dll" "$D/"
cp "$Q/cavalieri.vpk" "$D/cavalieri-psvita.vpk"
cp -r "$Q/vita/dati/font" "$Q/vita/dati/fonts" "$D/"
cat > "$D/LEGGIMI.txt" <<'F'
SAINT SEIYA MUGEN - versione Dolmexica

LINUX    doppio clic su "cavalieri"
WINDOWS  copia tutta questa cartella sul PC e apri "cavalieri.exe"

PS VITA (con HENkaku/Enso)
 1. installa "cavalieri-psvita.vpk" con VitaShell
 2. copia la cartella "assets" in   ux0:data/cavalieri/assets   (1,8 GB: meglio col cavo USB)
 3. serve il file libshacccg.suprx in ur0:data (come per gli altri giochi con vitaGL)

LINGUA     quella del sistema; si cambia in Opzioni, voce "Lingua" (italiano, inglese, spagnolo)

TASTI PC   giocatore 1: frecce, Z X C = calci, A S D = pugni, Invio = start
           giocatore 2: I J K L, F G H = calci, R T Y = pugni, Maiuscolo destro = start
           Esc = indietro, F11 = schermo intero; i joystick si riconoscono da soli
TASTI VITA croce/levetta; X, O, R = calci; quadrato, triangolo, L = pugni; START
           in due serve un secondo controller collegato; senza, il secondo lo guida il computer
F
echo "Pronto: $D"; du -sh "$D"
