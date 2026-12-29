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
- 141 personaggi, tutti arrivano in fondo senza errori; differenza media 11,9 (0 = immagini identiche), 7 personaggi sopra 25.
  Tre di questi (008, 024, 089) scendono sotto 13 quando esce la stessa entrata, che il gioco sceglie a sorte; restano 029, 075, 082 e 119;
- 207 caselle della scelta, una partita ciascuna senza arresti; tutte le modalità del menu e l'Arcade fino al finale;
- regole del motore misurate con 488 prove su personaggi fatti apposta (`strumenti/crea-sonda.py`): 485 danno lo stesso risultato
  dell'originale, 3 no (`doppio5`, `doppio6`, `passa1`), più poche altre lasciate fuori (`strappo`, `fila0`, `richiude8`).

Differenze volute: nella barra della vita alcune foto piccole (Pegasus, Shiryu, Hades 2...) nell'originale escono nere o rovinate; qui hanno i colori giusti.
In tre livelli (Fenril Falls, Hagen Cave, Polaris Throne) l'originale su schermo largo taglia i piedi dei personaggi; qui il pavimento resta visibile.

Differenze note: nelle mosse molto lunghe i personaggi possono finire spostati di qualche punto (per esempio Alberich, circa 25 su 320)
o la scena arrivare un po' prima o dopo; se per un attimo la telecamera non segue nessuno dei due, l'originale richiude subito lo zoom
e qui no; chi attacca vede calare la vita dell'avversario un fotogramma prima.
Sulla PS Vita vera gira a 60 fotogrammi al secondo; dall'avvio alla lotta passano circa 25-30 secondi, quasi tutti di lettura dei personaggi.

Su PS Vita le modalità in due usano un secondo controller collegato (PS TV o controller esterno; non ancora provato con controller veri).
Senza, il primo giocatore sceglie tutti i personaggi e il secondo lo guida il computer.

## Lingue
Italiano, inglese e spagnolo. All'avvio vale la lingua del PC o della console (se è un'altra, inglese); si cambia in Opzioni → Lingua.
- in italiano i personaggi hanno i nomi del doppiaggio televisivo (Sirio, Cristal, Castalia, Tisifone...): `dolmexica/lingua.cpp`;
- le frasi dei filmati sono disegnate nelle immagini: il gioco le riscrive mentre le carica, i dati originali non si toccano
  (`dolmexica/storietradotte.cpp`);
- le voci sono ancora quelle originali; restano uguali anche le scritte disegnate come FIGHT, K.O. e WIN;
- `CDZ_LINGUA=it|en|es` sceglie la lingua nelle prove; `CDZ_LINGUA=originale` lascia tutto com'è, per i confronti con il MUGEN vero.

## Compilare
- Linux: `make -f Makefile.pc -j8` → `cavalieri-pc` (servono SDL2, freetype, libpng, zstd)
- Windows (da Linux con mingw): `strumenti/librerie-windows.sh librerie-windows`, poi `make -f Makefile.windows -j8`
- PS Vita: `make -f Makefile.vita -j8` → `cavalieri.vpk` (VitaSDK con vitaGL)
- `strumenti/prepara-gioco.sh archivio.rar cartella` crea la cartella pronta da giocare, con i dati originali
- `strumenti/aggiungi-filmati.py dati raccolta sfondi` aggiunge ai propri dati i finali dei protagonisti e dei cavalieri d'oro (testi in `dolmexica/finali.h`), i filmati e le voci italiane che mancavano

## Installare sulla PS Vita
1. `cavalieri.vpk` con VitaShell
2. cartella `assets` in `ux0:data/cavalieri/assets`
3. `libshacccg.suprx` in `ur0:data`

Se il gioco si ferma lascia il motivo in `ux0:data/cavalieri/errore.txt`.

## Prove
`prova-pc.sh` fa giocare da sola la versione PC (muta) e scatta foto. Sulla Vita lo stesso si ottiene con
`ux0:data/cavalieri/prova.txt`, righe `NOME=VALORE`: `CDZ_STATO=1` scrive velocità e memoria in `stato.txt`,
`CDZ_LOTTA=p1.def|p2.def|livello.def` avvia una lotta, `CDZ_FILMATO=intro.def` un filmato (dalla cartella `chars`), `CDZ_COPIONE=file` gioca seguendo un copione,
`CDZ_MUTO=1` toglie l'audio, `CDZ_SEME=n` rende ripetibile la partita: con lo stesso seme PC e Vita danno la stessa lotta, fotogramma per fotogramma.
`CDZ_PASSI=1` scrive in `passi.txt` i messaggi e i file aperti (`2` = solo i file), `CDZ_GUARDIANO=secondi` salva un rapporto in `guardiano.txt`
se per tanto tempo non esce un'immagine.

## Contenuto e autori
- `dolmexica/` – motore, versione 1.8, commit originale `a6d63e9df096beb3baf4109d0ed9b44e68632895` (MIT, Josh Tari)
- `prism/` – libreria di base, commit originale `0bf177e07f9946f4cd299df4dca8d9f7e5a5a170` (MIT, Josh Tari)
- `prism/gl/` – motore grafico OpenGL comune a PC e Vita (vitaGL)
- `recuperato-settembre/` – libreria compilata nel primo tentativo (sorgenti persi)
