#include "lingua.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#ifdef VITA
#include <psp2/apputil.h>
#include <psp2/system_param.h>
#else
#include <SDL.h>
#endif
#include <prism/mugentexthandler.h>

using namespace std;

// I caratteri del gioco non hanno lettere accentate: si usa l'apostrofo o una parola che non ne ha bisogno.
struct Scritta { const char* mInglese; const char* mTesti[2]; }; // italiano, spagnolo
struct Nome { const char* mFile; const char* mTesti[3]; }; // italiano, inglese, spagnolo

static const Scritta SCRITTE[] = {
	// menu principale
	{ "ARCADE", { "ARCADE", "ARCADE" } },
	{ "VS MODE", { "SFIDA", "VERSUS" } },
	{ "TEAM ARCADE", { "ARCADE A SQUADRE", "ARCADE EN EQUIPO" } },
	{ "TEAM VS", { "SFIDA A SQUADRE", "VERSUS EN EQUIPO" } },
	{ "TEAM CO-OP", { "COOPERATIVA", "COOPERATIVO" } },
	{ "SURVIVAL", { "SOPRAVVIVENZA", "SUPERVIVENCIA" } },
	{ "SURVIVAL CO-OP", { "SOPRAVVIVENZA IN DUE", "SUPERVIVENCIA A DOS" } },
	{ "TRAINING", { "ALLENAMENTO", "ENTRENAMIENTO" } },
	{ "WATCH", { "GUARDA", "OBSERVAR" } },
	{ "OPTIONS", { "OPZIONI", "OPCIONES" } },
	{ "EXIT", { "ESCI", "SALIR" } },
	// titoli della scelta dei personaggi
	{ "Arcade", { "Arcade", "Arcade" } },
	{ "Versus Mode", { "Sfida", "Versus" } },
	{ "Team Arcade", { "Arcade a squadre", "Arcade en equipo" } },
	{ "Team Versus", { "Sfida a squadre", "Versus en equipo" } },
	{ "Team Cooperative", { "Cooperativa", "Cooperativo" } },
	{ "Survival", { "Sopravvivenza", "Supervivencia" } },
	{ "Survival Cooperative", { "Sopravvivenza in due", "Supervivencia a dos" } },
	{ "Training Mode", { "Allenamento", "Entrenamiento" } },
	{ "Watch Mode", { "Guarda", "Observar" } },
	{ "TEAM MODE", { "SQUADRA", "EQUIPO" } },
	{ "Single", { "Singolo", "Individual" } },
	{ "Simul", { "In coppia", "En pareja" } },
	{ "Turns", { "A turni", "Por turnos" } },
	{ "Random", { "A caso", "Al azar" } },
	{ "Stage", { "Livello", "Escenario" } },
	{ "Stage: ", { "Livello: ", "Escenario: " } },
	{ "Stage %d: %s", { "Livello %d: %s", "Escenario %d: %s" } },
	{ "Stage: %s", { "Livello: %s", "Escenario: %s" } },
	{ "NEXT MATCH", { "PROSSIMO SCONTRO", "PROXIMO COMBATE" } },
	{ "Match %i", { "Scontro %i", "Combate %i" } },
	// fine della partita
	{ "CONTINUE?", { "CONTINUI?", "CONTINUAR?" } },
	{ "Continue?", { "Continui?", "Continuar?" } },
	{ "YES", { "SI", "SI" } },
	{ "NO", { "NO", "NO" } },
	{ "Winner!", { "Vittoria!", "Victoria!" } },
	{ "Congratulations!", { "Complimenti!", "Felicidades!" } },
	{ "Rounds survived: %i", { "Scontri superati: %i", "Combates superados: %i" } },
	{ "%s Wins", { "Vince %s", "Gana %s" } },
	{ "Team %s Wins", { "Vince la squadra %s", "Gana el equipo %s" } },
	{ "Draw Game", { "Pareggio", "Empate" } },
	// striscia e riquadro del menu
	{ "PRESS F1 FOR INFO", { "F1 PER LE INFORMAZIONI", "F1 PARA INFORMACION" } },
	{ "PRESS F1 TO CONTINUE", { "F1 PER CONTINUARE", "F1 PARA CONTINUAR" } },
	{ "This is the \"big\" motif with 60 character slots.", { "Questo e' il menu \"big\", con 60 caselle per i personaggi.", "Este es el menu \"big\", con 60 casillas para personajes." } },
	{ "To add even more character slots, open data/big/system.def with a text editor such as Notepad. Search for the", { "Per aggiungere altre caselle apri data/big/system.def con un programma di testo come Blocco note. Cerca", "Para agregar mas casillas abre data/big/system.def con un editor de texto como el Bloc de notas. Busca" } },
	{ "[Select Info] group, then increase the number of rows and columns. You can reposition and resize the portrait cells", { "il gruppo [Select Info] e aumenta righe e colonne. Le caselle si possono spostare e rimpicciolire", "el grupo [Select Info] y aumenta filas y columnas. Puedes mover y reducir las casillas" } },
	{ "to make more room.", { "per fare posto.", "para hacer sitio." } },
	{ "This game is powered by M.U.G.E.N version 1.1.0 Beta 1 P1 (2013.08.11)   (c) Elecbyte 1999-2013", { "Questo gioco nasce per M.U.G.E.N versione 1.1.0 Beta 1 P1 (2013.08.11)   (c) Elecbyte 1999-2013", "Este juego nace para M.U.G.E.N version 1.1.0 Beta 1 P1 (2013.08.11)   (c) Elecbyte 1999-2013" } },
	{ "This version of M.U.G.E.N is a development build, but free for non-commercial use only.", { "Questa versione di M.U.G.E.N e' di sviluppo ed e' gratuita solo per uso non commerciale.", "Esta version de M.U.G.E.N es de desarrollo y es gratuita solo para uso no comercial." } },
	{ "Please read the license in readme.txt before using this software.", { "Leggi la licenza in readme.txt prima di usare questo programma.", "Lee la licencia en readme.txt antes de usar este programa." } },
	{ "Press F1 to continue.", { "Premi F1 per continuare.", "Pulsa F1 para continuar." } },
	// opzioni
	{ "INPUT CONFIG", { "COMANDI", "CONTROLES" } },
	{ "TEAM MODE CONFIG", { "SQUADRE", "EQUIPOS" } },
	{ "KEY CONFIG", { "TASTI", "TECLAS" } },
	{ "PLAYER 1", { "GIOCATORE 1", "JUGADOR 1" } },
	{ "PLAYER 2", { "GIOCATORE 2", "JUGADOR 2" } },
	{ "Difficulty", { "Difficolta'", "Dificultad" } },
	{ "Easy 1", { "Facile 1", "Facil 1" } }, { "Easy 2", { "Facile 2", "Facil 2" } },
	{ "Medium 3", { "Media 3", "Media 3" } }, { "Medium 4", { "Media 4", "Media 4" } }, { "Medium 5", { "Media 5", "Media 5" } },
	{ "Hard 6", { "Difficile 6", "Dificil 6" } }, { "Hard 7", { "Difficile 7", "Dificil 7" } }, { "Hard 8", { "Difficile 8", "Dificil 8" } },
	{ "Life", { "Vita", "Vida" } },
	{ "Time Limit", { "Tempo", "Tiempo" } },
	{ "None", { "Nessuno", "Ninguno" } },
	{ "Game Speed", { "Velocita'", "Velocidad" } },
	{ "Normal", { "Normale", "Normal" } },
	{ "Fast ", { "Veloce ", "Rapida " } },
	{ "Slow ", { "Lenta ", "Lenta " } },
	{ "Master Volume", { "Volume generale", "Volumen general" } },
	{ "Wave/SFX Volume", { "Volume effetti", "Volumen efectos" } },
	{ "BGM Volume", { "Volume musica", "Volumen musica" } },
	{ "Off", { "Spento", "Apagado" } },
	{ "Max", { "Max", "Max" } },
	{ "Input Config", { "Comandi", "Controles" } },
	{ "Team Mode Config", { "Squadre", "Equipos" } },
	{ "Language", { "Lingua", "Idioma" } },
	{ "Load/Save", { "Carica/Salva", "Cargar/Guardar" } },
	{ "Load", { "Carica", "Cargar" } },
	{ "Save", { "Salva", "Guardar" } },
	{ "Options Saved", { "Opzioni salvate", "Opciones guardadas" } },
	{ "Options Loaded", { "Opzioni caricate", "Opciones cargadas" } },
	{ "Could not save options", { "Impossibile salvare", "No se pudo guardar" } },
	{ "No saved options", { "Nessuna opzione salvata", "No hay opciones guardadas" } },
	{ "Default Values", { "Valori iniziali", "Valores iniciales" } },
	{ "Return to Main Menu", { "Torna al menu", "Volver al menu" } },
	{ "Return to Options", { "Torna indietro", "Volver" } },
	{ "Key Config", { "Tasti", "Teclas" } },
	{ "Joystick Config", { "Tasti joystick", "Botones joy" } },
	{ "Enabled", { "Attivo", "Activo" } },
	{ "Disabled", { "Spento", "Apagado" } },
	{ "Config all", { "Tutti", "Todos" } },
	{ "Key Up", { "Su", "Arriba" } }, { "Key Down", { "Giu'", "Abajo" } }, { "Key Left", { "Sinistra", "Izquierda" } }, { "Key Right", { "Destra", "Derecha" } },
	// nomi dei tasti: corti, perche' stanno accanto alle parole qui sopra
	{ "Up", { "Su", "Arr." } }, { "Down", { "Giu'", "Ab." } }, { "Left", { "Sin.", "Izq." } }, { "Right", { "Des.", "Der." } },
	{ "up", { "su", "arr." } }, { "down", { "giu'", "ab." } }, { "left", { "sin.", "izq." } }, { "right", { "des.", "der." } },
	{ "Return", { "Invio", "Intro" } }, { "Space", { "Spazio", "Espacio" } },
	{ "Cross", { "Croce", "Equis" } }, { "Circle", { "Cerchio", "Circulo" } }, { "Square", { "Quadrato", "Cuadrado" } }, { "Triangle", { "Triangolo", "Triang." } },
	{ "Default", { "Iniziali", "Iniciales" } },
	{ "Exit", { "Esci", "Salir" } },
	{ "Single VS Simul Advantage", { "Vita da solo contro due", "Vida solo contra dos" } },
	{ "If player KOed", { "Se cadi", "Si caes" } },
	{ "AI keeps fighting", { "Lotta il compagno", "Sigue el companero" } },
	{ "Team loses", { "Perde la squadra", "Pierde el equipo" } },
	// menu dell'allenamento
	{ "Dummy control", { "Avversario", "Rival" } },
	{ "Guard mode", { "Parata", "Guardia" } },
	{ "Dummy mode", { "Posizione", "Posicion" } },
	{ "Distance", { "Distanza", "Distancia" } },
	{ "Button jam", { "Tasti a raffica", "Botones" } },
	{ "AI Level", { "Bravura", "Nivel" } },
	{ "Manual", { "Manuale", "Manual" } }, { "Cooperative", { "Assistito", "Cooperativo" } }, { "AI", { "Computer", "Ordenador" } },
	{ "Auto", { "Automatica", "Automatica" } },
	{ "Stand", { "In piedi", "De pie" } }, { "Crouch", { "Accucciato", "Agachado" } }, { "Jump", { "Salta", "Salta" } }, { "W Jump", { "Salto doppio", "Doble salto" } },
	{ "Any", { "Qualsiasi", "Cualquiera" } }, { "Close", { "Vicino", "Cerca" } }, { "Medium", { "Media", "Media" } }, { "Far", { "Lontano", "Lejos" } },
};

// Nomi italiani: quelli del doppiaggio televisivo. Le ultime due parti del percorso, in minuscolo, bastano a riconoscere il personaggio.
static const Nome NOMI[] = {
	{ "seiya de pegaso/seiya de pegaso.def", { "Pegasus", "Pegasus Seiya", "Seiya de Pegaso" } },
	{ "pegasusadd/pegasusadd.def", { "Pegasus Allievo", "Trainee Seiya", "Seiya Aprendiz" } },
	{ "seiya/seiya.def", { "Pegasus di Bronzo", "Pegasus Seiya", "Seiya de Pegaso" } },
	{ "seiya de pegaso ii/seiya de pegaso ii.def", { "Pegasus II", "Pegasus Seiya II", "Seiya de Pegaso II" } },
	{ "seiya de pegaso iii/seiya de pegaso iii.def", { "Pegasus III", "Pegasus Seiya III", "Seiya de Pegaso III" } },
	{ "seiya de pegaso v3/seiya de pegaso v3.def", { "Pegasus V3", "Pegasus Seiya V3", "Seiya de Pegaso V3" } },
	{ "seiya sagitario/seiya sagitario.def", { "Pegasus di Sagitter", "Sagittarius Seiya", "Seiya de Sagitario" } },
	{ "seiya sin casco/seiya sin casco.def", { "Pegasus senza Elmo", "Seiya (No Helmet)", "Seiya sin Casco" } },
	{ "seiyadivin 2/seiyadivin 2.def", { "Pegasus Divino", "God Cloth Seiya", "Seiya Divino" } },
	{ "furious seiya/furious seiya.def", { "Pegasus Furioso", "Furious Seiya", "Seiya Furioso" } },
	{ "shiryu/shiryu.def", { "Sirio il Dragone", "Dragon Shiryu", "Shiryu de Dragon" } },
	{ "sirio2/sirio2.def", { "Sirio", "Shiryu", "Shiryu" } },
	{ "shiryu de libra/shiryu de libra.def", { "Sirio di Libra", "Libra Shiryu", "Shiryu de Libra" } },
	{ "shiryu del dragon ii/shiryu del dragon ii.def", { "Sirio II", "Dragon Shiryu II", "Shiryu de Dragon II" } },
	{ "shiryu divino/shiryu divino.def", { "Sirio Divino", "God Cloth Shiryu", "Shiryu Divino" } },
	{ "ikki/ikki.def", { "Phoenix", "Phoenix Ikki", "Ikki de Fenix" } },
	{ "ikki de leo/ikki de leo.def", { "Phoenix di Leo", "Leo Ikki", "Ikki de Leo" } },
	{ "ikki del fenix ii/ikki del fenix ii.def", { "Phoenix II", "Phoenix Ikki II", "Ikki de Fenix II" } },
	{ "cisne/cisne.def", { "Cristal il Cigno", "Cygnus Hyoga", "Hyoga de Cisne" } },
	{ "crystal/crystal.def", { "Cristal", "Hyoga", "Hyoga" } },
	{ "hyoga del cisne ii/hyoga del cisne ii.def", { "Cristal II", "Cygnus Hyoga II", "Hyoga de Cisne II" } },
	{ "hyoga del cisne iii/hyoga del cisne iii.def", { "Cristal III", "Cygnus Hyoga III", "Hyoga de Cisne III" } },
	{ "hyoga de acuario/hyoga de acuario.def", { "Cristal di Acquarius", "Aquarius Hyoga", "Hyoga de Acuario" } },
	{ "shun/shun.def", { "Andromeda", "Andromeda Shun", "Shun de Andromeda" } },
	{ "shun de andromeda iii/shun de andromeda iii.def", { "Andromeda III", "Andromeda Shun III", "Shun de Andromeda III" } },
	{ "shun de hades/shun de hades.def", { "Andromeda Hades", "Hades Shun", "Shun Hades" } },
	{ "shun de virgo/shun de virgo.def", { "Andromeda di Virgo", "Virgo Shun", "Shun de Virgo" } },
	{ "shun2/shun2.def", { "Andromeda II", "Andromeda Shun II", "Shun de Andromeda II" } },
	{ "jabu/jabu.def", { "Asher", "Unicorn Jabu", "Jabu de Unicornio" } },
	{ "nachi/nachi.def", { "Black", "Wolf Nachi", "Nachi de Lobo" } },
	{ "ichi/ichi.def", { "Aspides", "Hydra Ichi", "Ichi de Hidra" } },
	{ "geki/geki.def", { "Gerki", "Bear Geki", "Geki de Oso" } },
	{ "ban de leoncillo/ban de leoncillo.def", { "Ban", "Lionet Ban", "Ban de Leon Menor" } },
	{ "pegaso_negro/pegaso_negro.def", { "Pegasus Nero", "Black Pegasus", "Pegaso Negro" } },
	{ "dragonnegro/dragonnegro.def", { "Dragone Nero", "Black Dragon", "Dragon Negro" } },
	{ "phoenixnero/phoenixnero.def", { "Phoenix Nero", "Black Phoenix", "Fenix Negro" } },
	{ "cisne negro devlin/cisne negro devlin.def", { "Cigno Nero", "Black Swan", "Cisne Negro" } },
	{ "andromeda negro/andromeda negro.def", { "Andromeda Nero", "Black Andromeda", "Andromeda Negro" } },
	{ "agora/agora.def", { "Loto", "Lotus Agora", "Agora de Loto" } },
	{ "albior/albior.def", { "Albione", "Cepheus Albiore", "Albiore de Cefeo" } },
	{ "shina/shina.def", { "Tisifone", "Ophiuchus Shaina", "Shaina de Ofiuco" } },
	{ "marin/marin.def", { "Castalia", "Eagle Marin", "Marin de Aguila" } },
	{ "aracne 2/aracne 2.def", { "Aracne", "Tarantula Arachne", "Aracne de Tarantula" } },
	{ "argettis/argettis.def", { "Argetti", "Hercules Algethi", "Algethi de Heracles" } },
	{ "argol de perseo/argol de perseo.def", { "Argor", "Perseus Algol", "Algol de Perseo" } },
	{ "asterione/asterione.def", { "Asterione", "Hound Asterion", "Asterion de Lebreles" } },
	{ "babel/babel.def", { "Babel", "Centaurus Babel", "Babel de Centauro" } },
	{ "betelgeuse/betelgeuse.def", { "Betelgeuse", "Sagitta Ptolemy", "Ptolemy de Sagitta" } },
	{ "capella/capella.def", { "Agape", "Auriga Capella", "Capella de Auriga" } },
	{ "dante/dante.def", { "Vesta", "Cerberus Dante", "Dante de Cerbero" } },
	{ "jamian/jamian.def", { "Damian", "Crow Jamian", "Jamian de Cuervo" } },
	{ "misty/misty.def", { "Eris", "Lizard Misty", "Misty de Lagarto" } },
	{ "moses/moses.def", { "Moses", "Whale Moses", "Moses de Ballena" } },
	{ "shiva/shiva.def", { "Pavone", "Peacock Shiva", "Shiva de Pavo Real" } },
	{ "darksirios/darksirios.def", { "Orione Spettro", "Specter Sirius", "Sirius Espectro" } },
	{ "mu/mu.def", { "Mur", "Aries Mu", "Mu de Aries" } },
	{ "afrodita28/afrodita.def", { "Fish", "Pisces Aphrodite", "Afrodita de Piscis" } },
	{ "aioria/aioria.def", { "Ioria", "Leo Aiolia", "Aioria de Leo" } },
	{ "aioros de sagitario/aioros de sagitario.def", { "Micene", "Sagittarius Aiolos", "Aioros de Sagitario" } },
	{ "aldebaran/aldebaran.def", { "Toro", "Taurus Aldebaran", "Aldebaran de Tauro" } },
	{ "shura/shura.def", { "Capricorn", "Capricorn Shura", "Shura de Capricornio" } },
	{ "camus/camus.def", { "Acquarius", "Aquarius Camus", "Camus de Acuario" } },
	{ "cancer/cancer.def", { "Cancer", "Cancer Deathmask", "Mascara de Muerte" } },
	{ "dohko/dohko.def", { "Dohko di Libra", "Libra Dohko", "Dohko de Libra" } },
	{ "milo2/milo2.def", { "Scorpio", "Scorpio Milo", "Milo de Escorpio" } },
	{ "shaka de virgo/shaka de virgo.def", { "Virgo", "Virgo Shaka", "Shaka de Virgo" } },
	{ "saga/saga.def", { "Gemini", "Gemini Saga", "Saga de Geminis" } },
	{ "jisty de varan/jisty de varan.def", { "Morgana", "Geist", "Geist" } },
	{ "medusa/medusa.def", { "Medusa", "Jellyfish", "Medusa" } },
	{ "serpiente marina/serpiente marina.def", { "Serpente di Mare", "Sea Serpent", "Serpiente Marina" } },
	{ "tiburon/tiburon.def", { "Delfino", "Dolphin", "Delfin" } },
	{ "docrates/docrates.def", { "Docrates", "Docrates", "Docrates" } },
	{ "cristal 2/cristal 2.def", { "Maestro dei Ghiacci", "Crystal Saint", "Maestro Cristal" } },
	{ "llama/llama.def", { "Cav. della Fiamma", "Flame Saint", "Caballero de la Llama" } },
	{ "spartan/spartan.def", { "Virnam", "Spartan", "Spartan" } },
	{ "benam/benam.def", { "Benam", "Steel Daichi", "Daichi" } },
	{ "ushio/ushio.def", { "Lear", "Steel Ushio", "Ushio" } },
	{ "shadir/shadir.def", { "Shadir", "Steel Sho", "Sho" } },
	{ "hilda 3/hilda 3.def", { "Ilda di Polaris", "Polaris Hilda", "Hilda de Polaris" } },
	{ "sigfried de doble alfa/sigfried de doble alfa.def", { "Orion", "Alpha Siegfried", "Siegfried de Dubhe" } },
	{ "tholl de penta gamma/tholl de penta gamma.def", { "Thor", "Gamma Thor", "Thor de Phecda" } },
	{ "alberich de delta de megres/alberich de delta de megres.def", { "Megres", "Delta Alberich", "Alberich de Megrez" } },
	{ "bud de alckor zeta/bud de alckor zeta.def", { "Alcor", "Alcor Bud", "Bud de Alcor" } },
	{ "cid de mizar zeta/cid de mizar zeta.def", { "Mizar", "Mizar Syd", "Syd de Mizar" } },
	{ "fenrill de ariotto epsilon/fenrill de ariotto epsilon.def", { "Luxor", "Epsilon Fenrir", "Fenrir de Alioth" } },
	{ "hagen de merak beta/hagen de merak beta.def", { "Artax", "Beta Hagen", "Hagen de Merak" } },
	{ "mime de eta de bennet-ash/mime de eta de bennet-ash.def", { "Mime", "Eta Mime", "Mime de Benetnasch" } },
	{ "arles_saga/arles_saga.def", { "Arles", "Grand Pope Arles", "Patriarca Arles" } },
	{ "athena 2/athena 2.def", { "Lady Isabel", "Saori - Athena", "Saori - Atenea" } },
	{ "june/june.def", { "Nemes", "Chameleon June", "June de Camaleon" } },
	{ "cassios/cassios.def", { "Cassios", "Cassios", "Cassios" } },
	{ "poseidon/poseidon.def", { "Nettuno", "Poseidon", "Poseidon" } },
	{ "tethys/tethys.def", { "Titis", "Mermaid Thetis", "Tetis de Sirena" } },
	{ "cavallodelmare/cavallodelmare.def", { "Cavallo del Mare", "Sea Horse Baian", "Baian de Caballo Marino" } },
	{ "krista/krista.def", { "Crisaore", "Chrysaor Krishna", "Krishna de Crisaor" } },
	{ "isaac de kraken/isaac de kraken.def", { "Abadir", "Kraken Isaac", "Isaac de Kraken" } },
	{ "kanon/kanon.def", { "Dragone del Mare", "Sea Dragon Kanon", "Kanon de Dragon Marino" } },
	{ "kaysa_de_leumnades/kaysa_de_leumnades.def", { "Lemuri", "Lymnades Kasa", "Kasa de Limnades" } },
	{ "scylla1/scylla1.def", { "Kira", "Scylla Io", "Io de Escila" } },
	{ "hades/hades.def", { "Hades", "Hades", "Hades" } },
	{ "afrodita espectro/afrodita espectro.def", { "Fish Spettro", "Specter Aphrodite", "Afrodita Espectro" } },
	{ "aiacos de garuda/aiacos de garuda.def", { "Eaco", "Garuda Aiacos", "Aiacos de Garuda" } },
	{ "camus de acuario/camus de acuario.def", { "Acquarius Spettro", "Specter Camus", "Camus Espectro" } },
	{ "cancer_specter/cancer_specter.def", { "Cancer Spettro", "Specter Deathmask", "Mascara M. Espectro" } },
	{ "mistyspectre/mistyspectre.def", { "Eris Spettro", "Specter Misty", "Misty Espectro" } },
	{ "giganto de cyclope/giganto de cyclope.def", { "Giganto", "Cyclops Giganto", "Giganto de Ciclope" } },
	{ "shion de aries version tecla 2000/shion de aries version tecla 2000.def", { "Shin", "Aries Shion", "Shion de Aries" } },
	{ "hypnos/hypnos.def", { "Hypnos", "Hypnos", "Hypnos" } },
	{ "thanatos/thanatos.def", { "Thanatos", "Thanatos", "Thanatos" } },
	{ "pandora/pandora.def", { "Pandora", "Pandora", "Pandora" } },
	{ "radamanthys de wyvern/radamanthys de wyvern.def", { "Rhadamante", "Wyvern Rhadamanthys", "Radamanthys" } },
	{ "shura espectro devlin/shura espectro devlin.def", { "Capricorn Spettro", "Specter Shura", "Shura Espectro" } },
	{ "lune de balrog/lune de balrog.def", { "Rune", "Balrog Lune", "Lune de Balrog" } },
	{ "raimi de gusano/raimi de gusano.def", { "Raimi", "Worm Raimi", "Raimi de Gusano" } },
	{ "saga espectro/saga espectro.def", { "Gemini Spettro", "Specter Saga", "Saga Espectro" } },
	{ "espectro/espectro.def", { "Spettro", "Specter", "Espectro" } },
	{ "hypnos y thanatos/hypnos y thanatos.def", { "Hypnos e Thanatos", "Hypnos & Thanatos", "Hypnos y Thanatos" } },
	{ "kancervero/kancervero.def", { "Cerbero", "Cerberus", "Cancerbero" } },
	{ "apolo/apolo.def", { "Apollo", "Apollo", "Apolo" } },
	{ "atlaz/atlaz.def", { "Atlas", "Carina Atlas", "Atlas de Carina" } },
	{ "berenice de koma/berenice de koma.def", { "Berenice", "Coma Berenike", "Berenice de Coma" } },
	{ "jao del lynce leopardo/jao del lynce leopardo.def", { "Jao", "Lynx Jao", "Jao de Lince" } },
	{ "craifus de la cruz/craifus de la cruz.def", { "Croce del Sud", "Southern Cross Christ", "Christ de Cruz del Sur" } },
	{ "eris/eris.def", { "Eris Dea Discordia", "Eris Goddess of Strife", "Eris de la Discordia" } },
	{ "yan/yan.def", { "Yan dello Scudo", "Scutum Jan", "Jan de Escudo" } },
	{ "maya/maya.def", { "Maya della Freccia", "Sagitta Maya", "Maya de Sagitta" } },
	{ "orfeo de la cobra/orfeo de la cobra.def", { "Orfeo della Lira", "Lyra Orpheus", "Orfeo de Lira" } },
	{ "yaga de orion/yaga de orion.def", { "Jagger di Orione", "Orion Jager", "Jagger de Orion" } },
	{ "fiore di luna/fiore di luna.def", { "Fiore di Luna", "Shunrei", "Shunrei" } },
	{ "esmeralda/esmeralda.def", { "Esmeralda", "Esmeralda", "Esmeralda" } },
	{ "dohkov 2/dohkov 2.def", { "Maestro 5 Picchi", "Old Master", "Viejo Maestro" } },
	{ "esqueleto de jamir/esqueleto de jamir.def", { "Scheletro", "Jamir Skeleton", "Esqueleto de Jamir" } },
	{ "guilty/guilty.def", { "Guilty", "Guilty", "Guilty" } },
	{ "kikijamir/kikijamir.def", { "Kiki", "Kiki", "Kiki" } },
	{ "ohko/ohko.def", { "Ohko", "Tiger Ohko", "Ohko de Tigre" } },
	{ "albafica/albafica.def", { "Albafica di Fish", "Pisces Albafica", "Albafica de Piscis" } },
	{ "eligol/eligol.def", { "Eligor", "Mantis Eligor", "Eligor de Mantis" } },
	{ "lucifer/lucifer.def", { "Lucifero", "Lucifer", "Lucifer" } },
	{ "odin/odin.def", { "Odino", "Odin", "Odin" } },
	{ "belzebu/belzebu.def", { "Belzebu'", "Beelzebub", "Belcebu" } },
	{ "shion dorado/shion dorado.def", { "Shin d'Oro", "Gold Shion", "Shion Dorado" } },
	{ "tenma de pegaso/tenma de pegaso.def", { "Tenma", "Pegasus Tenma", "Tenma de Pegaso" } },
	// livelli
	{ "stages/asgardfrozenfalls.def", { "Cascate di ghiaccio di Asgard", "Asgard Frozen Falls", "Cascadas heladas de Asgard" } },
	{ "stages/asgardfrozenfalls.it.def", { "Cascate di ghiaccio di Asgard", "Asgard Frozen Falls", "Cascadas heladas de Asgard" } },
	{ "stages/coliseo-santuario.def", { "Arena del Grande Tempio", "Sanctuary Coliseum", "Coliseo del Santuario" } },
	{ "stages/vp_atlach.def", { "Atlach", "Atlach", "Atlach" } },
	{ "stages/sa_beach.def", { "Spiaggia", "Beach", "Playa" } },
	{ "stages/argol.def", { "Vittime di Argor", "Algol's Victims", "Victimas de Algol" } },
	{ "stages/stage dioses.def", { "Regno degli Dei", "Realm of the Gods", "Reino de los Dioses" } },
	{ "stages/ab_fenril_falls.def", { "Cascate di Luxor", "Fenrir Falls", "Cascadas de Fenrir" } },
	{ "stages/ab_hagen_cave.def", { "Grotta di Artax", "Hagen's Cave", "Cueva de Hagen" } },
	{ "stages/ab_polaris_throne.def", { "Trono di Polaris", "Polaris Throne", "Trono de Polaris" } },
	{ "stages/medusa.def", { "Medusa", "Medusa", "Medusa" } },
	{ "stages/torneo g.def", { "Guerra Galattica", "Galaxian Wars", "Torneo Galactico" } },
	{ "stages/arena(normal).def", { "Arena di Cassios", "Cassios Arena", "Arena de Cassios" } },
	{ "stages/arena(zoom).def", { "Arena di Cassios", "Cassios Arena", "Arena de Cassios" } },
	{ "stages/arena2(normal).def", { "Arena di Cassios 2", "Cassios Arena 2", "Arena de Cassios 2" } },
	{ "stages/arena2(zoom).def", { "Arena di Cassios 2", "Cassios Arena 2", "Arena de Cassios 2" } },
	{ "stages/stage-garde.def", { "Trappola di Tisifone - Giorno", "Shaina's Trap - Day", "Trampa de Shaina - Dia" } },
	{ "stages/stage-garde2.def", { "Trappola di Tisifone - Sera", "Shaina's Trap - Evening", "Trampa de Shaina - Tarde" } },
	{ "stages/stage-garde3.def", { "Trappola di Tisifone - Notte", "Shaina's Trap - Night", "Trampa de Shaina - Noche" } },
	{ "stages/stage-garde4.def", { "Trappola di Tisifone - Giorno 2", "Shaina's Trap - Day 2", "Trampa de Shaina - Dia 2" } },
	{ "stages/stage-garde5.def", { "Trappola di Tisifone - Sera 2", "Shaina's Trap - Evening 2", "Trampa de Shaina - Tarde 2" } },
	{ "stages/stage-garde6.def", { "Trappola di Tisifone - Notte 2", "Shaina's Trap - Night 2", "Trampa de Shaina - Noche 2" } },
	{ "stages/hs_eurydice_garden.def", { "Giardino di Euridice", "Eurydice's Garden", "Jardin de Euridice" } },
	{ "stages/hs_giudecca_throne.def", { "Trono della Giudecca", "Giudecca Throne", "Trono de Giudecca" } },
	{ "stages/hs_acheron.def", { "Acheronte", "Acheron", "Aqueronte" } },
	{ "stages/arieshousenight(1.1).def", { "Prima Casa di notte", "Aries House at Night", "Casa de Aries de noche" } },
	{ "stages/arieshousenight(normal).def", { "Prima Casa di notte", "Aries House at Night", "Casa de Aries de noche" } },
	{ "stages/pandora(1.1).def", { "Castello di Pandora", "Pandora's Castle", "Castillo de Pandora" } },
	{ "stages/pandemonium(1,1).def", { "Pandemonium di Lucifero", "Lucifer's Pandemonium", "Pandemonium de Lucifer" } },
	{ "stages/pharao.def", { "Ingresso della Seconda Prigione", "Second Prison Entrance", "Entrada a la Segunda Prision" } },
	{ "stages/escamas.def", { "Sala delle Armature del Mare", "Hall of the Scales", "Camara de las Escamas" } },
};

static int gScelta = -1;
static const char* CODICI[] = { "it", "en", "es" };

// La scelta sta in un file suo, cosi' vale subito e non tocca le altre opzioni non ancora salvate.
#ifdef VITA
static const char* FILE_LINGUA = "ux0:data/cavalieri/lingua.txt";
#else
static const char* FILE_LINGUA = "lingua.txt";
#endif

bool salvaSceltaLingua() {
	FILE* f = fopen(FILE_LINGUA, "w");
	if (!f) return false;
	fprintf(f, "%s\n", gScelta < 0 ? "auto" : CODICI[gScelta]);
	return fclose(f) == 0;
}

static void caricaSceltaLingua() {
	FILE* f = fopen(FILE_LINGUA, "r");
	if (!f) return;
	char nome[8] = "";
	if (fscanf(f, "%7s", nome) == 1) for (int i = 0; i < 3; i++) if (!strcmp(nome, CODICI[i])) gScelta = i;
	fclose(f);
}

static Lingua daCodice(const char* t) {
	if (!strncmp(t, "it", 2)) return LINGUA_ITALIANO;
	if (!strncmp(t, "es", 2)) return LINGUA_SPAGNOLO;
	if (!strncmp(t, "or", 2)) return LINGUA_ORIGINALE; // solo per i confronti con il MUGEN vero
	return LINGUA_INGLESE;
}

static Lingua linguaDelSistema() {
	if (const char* prova = getenv("CDZ_LINGUA")) return daCodice(prova);
#ifdef VITA
	SceAppUtilInitParam inizio;
	SceAppUtilBootParam avvio;
	memset(&inizio, 0, sizeof inizio);
	memset(&avvio, 0, sizeof avvio);
	sceAppUtilInit(&inizio, &avvio); // se e' gia' aperta da' errore, ma la lettura funziona lo stesso
	int lingua = SCE_SYSTEM_PARAM_LANG_ENGLISH_US;
	sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &lingua);
	if (lingua == SCE_SYSTEM_PARAM_LANG_ITALIAN) return LINGUA_ITALIANO;
	if (lingua == SCE_SYSTEM_PARAM_LANG_SPANISH) return LINGUA_SPAGNOLO;
	return LINGUA_INGLESE;
#else
	Lingua trovata = LINGUA_INGLESE;
	if (SDL_Locale* preferite = SDL_GetPreferredLocales()) {
		if (preferite[0].language) trovata = daCodice(preferite[0].language);
		SDL_free(preferite);
	}
	return trovata == LINGUA_ORIGINALE ? LINGUA_INGLESE : trovata; // "or" e' anche il codice dell'oriya
#endif
}

void impostaSceltaLingua(int t) { gScelta = t < -1 || t > LINGUA_SPAGNOLO ? -1 : t; }
int getSceltaLingua() { return gScelta; }

Lingua getLingua() {
	static const Lingua sistema = linguaDelSistema();
	return gScelta < 0 ? sistema : Lingua(gScelta);
}

string getNomeSceltaLingua() {
	static const char* nomi[] = { "Italiano", "English", "Espanol" };
	static const char* automatica[] = { "Automatica", "Automatic", "Automatico", "Automatic" };
	return gScelta < 0 ? automatica[getLingua()] : nomi[gScelta];
}

string traduci(const string& t) {
	const auto lingua = getLingua();
	if (lingua == LINGUA_INGLESE || lingua == LINGUA_ORIGINALE) return t;
	static const map<string, const Scritta*> tabella = [] { map<string, const Scritta*> m; for (const auto& s : SCRITTE) m[s.mInglese] = &s; return m; }();
	const auto trovata = tabella.find(t);
	return trovata == tabella.end() ? t : trovata->second->mTesti[lingua == LINGUA_ITALIANO ? 0 : 1];
}

string traduciNome(const string& tPercorso, const string& tOriginale) {
	const auto lingua = getLingua();
	if (lingua == LINGUA_ORIGINALE) return tOriginale;
	string p;
	for (char c : tPercorso) p += c == '\\' ? '/' : char(tolower((unsigned char)c));
	const auto ultima = p.rfind('/');
	if (ultima == string::npos) return tOriginale;
	const auto prima = ultima ? p.rfind('/', ultima - 1) : string::npos;
	if (prima != string::npos) p = p.substr(prima + 1);
	static const map<string, const Nome*> tabella = [] { map<string, const Nome*> m; for (const auto& n : NOMI) m[n.mFile] = &n; return m; }();
	const auto trovato = tabella.find(p);
	return trovato == tabella.end() ? tOriginale : trovato->second->mTesti[lingua];
}

void attivaTraduzioneTesti() {
	if (!getenv("CDZ_LINGUA")) caricaSceltaLingua(); // nelle prove decide solo la variabile
	prism::setMugenTextTranslator(traduci);
}
