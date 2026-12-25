# Saint Seiya Mugen 2020 con Dolmexica Infinite

Porting su **PS Vita, Linux e Windows** di «Saint Seiya Mugen 2020 – Update 2.0» (Mugenation), basato su
[Dolmexica Infinite](https://github.com/CaptainDreamcast/DolmexicaInfinite) e prism (licenza MIT).
L'obiettivo è una copia fedele: comportamento e grafica si misurano sul MUGEN 1.1 originale.

**I dati del gioco (personaggi, livelli, suoni) non sono qui**: sono di altri autori e si prendono dal gioco originale.

## Immagini
Prese dalla versione PC di questo porting (sulla Vita il motore grafico è lo stesso).

| | |
|---|---|
| ![Menu principale](immagini/menu.jpg) | ![Scelta del personaggio](immagini/scelta.jpg) |
| ![Seiya indossa l'armatura](immagini/intro.jpg) | ![Inizio della lotta](immagini/lotta.jpg) |
| ![Mossa speciale](immagini/mossa1.jpg) | ![Mossa speciale](immagini/mossa2.jpg) |

## A che punto è
Si gioca dall'inizio alla fine su Linux, Windows e PS Vita, in tutte le modalità del menu, finali compresi.

È molto vicino all'originale ma non identico fotogramma per fotogramma. Il confronto si fa filmando le stesse mosse qui e nel MUGEN 1.1 vero:
- 141 personaggi, tutti arrivano in fondo senza errori; differenza media 14,4 (0 = immagini identiche), 14 personaggi sopra 25.
  Quelli guardati a mano fanno la stessa scena ma spostata nel tempo, oppure nell'originale scelgono a caso;
- regole del motore misurate con circa 160 personaggi di prova fatti apposta (`strumenti/crea-sonda.py`).

Differenze note: qualche mossa molto lunga finisce con i personaggi spostati di qualche punto (per esempio Alberich, circa 25 su 320);
se per un attimo la telecamera non segue nessuno dei due, l'originale richiude subito lo zoom e qui no; alcune scritte animate possono
arrivare uno o due fotogrammi prima o dopo.
Sulla PS Vita è stato provato con l'emulatore Vita3K: la velocità sulla console vera non è ancora stata misurata.

Su PS Vita le modalità in due usano un secondo controller collegato (PS TV o controller esterno; non ancora provato con controller veri).
Senza, il primo giocatore sceglie tutti i personaggi e il secondo lo guida il computer.

## Compilare
- Linux: `make -f Makefile.pc -j8` → `cavalieri-pc` (servono SDL2, freetype, libpng, zstd)
- Windows (da Linux con mingw): `strumenti/librerie-windows.sh librerie-windows`, poi `make -f Makefile.windows -j8`
- PS Vita: `make -f Makefile.vita -j8` → `cavalieri.vpk` (VitaSDK con vitaGL)
- `strumenti/prepara-gioco.sh archivio.rar cartella` crea la cartella pronta da giocare, con i dati originali

## Installare sulla PS Vita
1. `cavalieri.vpk` con VitaShell
2. cartella `assets` in `ux0:data/cavalieri/assets`
3. `libshacccg.suprx` in `ur0:data`

Se il gioco si ferma lascia il motivo in `ux0:data/cavalieri/errore.txt`.

## Prove
`prova-pc.sh` fa giocare da sola la versione PC (muta) e scatta foto. Sulla Vita lo stesso si ottiene con
`ux0:data/cavalieri/prova.txt`, righe `NOME=VALORE`: `CDZ_STATO=1` scrive velocità e memoria in `stato.txt`,
`CDZ_LOTTA=p1.def|p2.def|livello.def` avvia una lotta, `CDZ_COPIONE=file` gioca seguendo un copione,
`CDZ_SEME=n` rende ripetibile la partita: con lo stesso seme PC e Vita danno la stessa lotta, fotogramma per fotogramma.

## Contenuto e autori
- `dolmexica/` – motore, versione 1.8, commit originale `a6d63e9df096beb3baf4109d0ed9b44e68632895` (MIT, Josh Tari)
- `prism/` – libreria di base, commit originale `0bf177e07f9946f4cd299df4dca8d9f7e5a5a170` (MIT, Josh Tari)
- `prism/gl/` – motore grafico OpenGL comune a PC e Vita (vitaGL)
- `recuperato-settembre/` – libreria compilata nel primo tentativo (sorgenti persi)
