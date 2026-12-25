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
Non è ancora fedele al 100%. Le mosse di 141 personaggi sono state filmate e confrontate con quelle del MUGEN 1.1 vero:
arrivano tutte in fondo senza errori, ma 27 hanno ancora differenze evidenti (tempi, posizioni o effetti) e si stanno correggendo.
La velocità sulla PS Vita vera non è ancora stata misurata.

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
