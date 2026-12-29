#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <prism/framerateselectscreen.h>
#include <prism/physics.h>
#include <prism/file.h>
#include <prism/drawing.h>
#include <prism/log.h>
#include <prism/wrapper.h>
#include <prism/system.h>
#include <prism/stagehandler.h>
#include <prism/logoscreen.h>
#include <prism/mugentexthandler.h>
#include <prism/clipboardhandler.h>
#include <prism/sound.h>
#include <prism/screeneffect.h>
#include <prism/profiling.h>
#include <prism/debug.h>
#include <prism/soundeffect.h>

#include "titlescreen.h"
#include "lingua.h"
#include "storyscreen.h"
#include "fightscreen.h"
#include "playerdefinition.h"
#include "dolmexicastoryscreen.h"
#include "stage.h"
#include "config.h"
#include "dolmexicadebug.h"
#include "gamelogic.h"
#include "initscreen.h"

char romdisk_buffer[1];
int romdisk_buffer_length;

// #define DEVELOP

#ifdef DREAMCAST
KOS_INIT_FLAGS(INIT_DEFAULT | INIT_MALLOCSTATS);

#endif

#ifdef VITA
// Memoria del gioco: suoni e immagini compresse di due personaggi e di un livello. Il pacchetto chiede la memoria estesa (ATTRIBUTE2=12);
// il resto va a vitaGL per le texture (vedi prism/gl/vita.cpp).
extern "C" {
	unsigned int _newlib_heap_size_user = 200 * 1024 * 1024;
	unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;
}
#endif

void exitGame() {
	shutdownPrismWrapper();

#ifdef DEVELOP
	if (isOnDreamcast()) {
		abortSystem();
	}
	else {
		returnToMenu();
	}
#else
	returnToMenu();
#endif
}

// Per le prove: CDZ_LOTTA="personaggio1.def|personaggio2.def|livello.def" salta i menu
// e fa combattere due avversari guidati dal computer.
static void fineLottaDiretta() {
	abortScreenHandling();
}

// CDZ_FILMATO="primo.def|secondo.def" (dalla cartella chars): i filmati uno dopo l'altro, poi si esce.
static void filmatoSuccessivo() {
	static std::string daVedere = getenv("CDZ_FILMATO");
	if (daVedere.empty()) { fineLottaDiretta(); return; }
	const auto fine = daVedere.find('|');
	const auto filmato = daVedere.substr(0, fine);
	daVedere = fine == std::string::npos ? "" : daVedere.substr(fine + 1);
	setStoryDefinitionFileAndPrepareScreen((getDolmexicaAssetFolder() + "chars/" + filmato).c_str());
	setStoryScreenFinishedCB(filmatoSuccessivo);
	setNewScreen(getStoryScreen());
}

bool avviaLottaDiretta() {
	if (getenv("CDZ_FILMATO")) {
		filmatoSuccessivo();
		return true;
	}
	const char* lotta = getenv("CDZ_LOTTA");
	if (!lotta) return false;
	const std::string testo = lotta;
	const auto a = testo.find('|');
	const auto b = testo.find('|', a + 1);
	if (a == std::string::npos || b == std::string::npos) return false;
	const auto base = getDolmexicaAssetFolder();
	setPlayerDefinitionPath(0, (base + "chars/" + testo.substr(0, a)).c_str());
	setPlayerDefinitionPath(1, (base + "chars/" + testo.substr(a + 1, b - a - 1)).c_str());
	setDreamStageMugenDefinition((base + "stages/" + testo.substr(b + 1)).c_str(), "");
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 1);
	if (getenv("CDZ_FERMI")) setGameModeVersus(); // nessuno guidato dal computer: per confrontare i livelli
	else setGameModeWatch();
	startFightScreen(fineLottaDiretta, fineLottaDiretta);
	return true;
}

#ifdef VITA
// Per le prove sulla console: ux0:data/cavalieri/prova.txt contiene righe NOME=VALORE,
// che valgono come le variabili d'ambiente usate su PC (CDZ_LOTTA, CDZ_SEME, CDZ_STATO...).
extern "C" int setenv(const char*, const char*, int); // nascosta dalle intestazioni in C++ stretto
static void leggiProveVita() {
	FILE* f = fopen("ux0:data/cavalieri/prova.txt", "r");
	if (!f) return;
	char riga[4096]; // CDZ_FILMATO puo' elencare tutti i filmati
	while (fgets(riga, sizeof riga, f)) {
		riga[strcspn(riga, "\r\n")] = '\0';
		char* uguale = strchr(riga, '=');
		if (!uguale) continue;
		*uguale = '\0';
		setenv(riga, uguale + 1, 1);
	}
	fclose(f);
}
#endif

int main(int argc, char** argv) {
	(void)argc;
	(void)argv;
#ifdef VITA
	leggiProveVita();
#endif

#ifdef DEVELOP
	setDevelopMode();
	setMinimumLogType((isOnDreamcast() || isOnVita()) ? LOG_TYPE_NORMAL : LOG_TYPE_NORMAL);
#else
	setMinimumLogType(LOG_TYPE_NONE);
#endif

	setGameName("DOLMEXICA INFINITE");
	setScreenSize(320, 180); // 16:9 come il gioco originale (1280x720)

	if (!isOnDreamcast()) {
		setMugenSpriteFileReaderSubTextureSplit(8, 1024);
	}

	initPrismWrapperWithMugenFlags();
	attivaTraduzioneTesti();
	loadMugenConfig();
	loadGlobalVariables(PrismSaveSlot::AMOUNT);
	setFont("$/rd/fonts/segoe.hdr", "$/rd/fonts/segoe.pkg");
	loadMugenSystemFonts();
	logg("Check framerate");
	FramerateSelectReturnType framerateReturnType = selectFramerate();
	if (framerateReturnType == FRAMERATE_SCREEN_RETURN_ABORT) {
		exitGame();
	}

	setMemoryHandlerCompressionActive();
	setSoundEffectCompression(1);
	initClipboardForGame();
	setScreenEffectZ(99);
	setMugenAnimationHandlerPixelCenter(Vector2D(0.0, 0.0));
	setScreenAfterWrapperLogoScreen(getInitScreen());
	
#ifdef DEVELOP	
	setUnscaledGameWavVolume(0);
	setUnscaledGameMidiVolume(0);

	if (isOnWindows())
	{
		//setDisplayedScreenSize(1356, 1017);
		//setDisplayedScreenSize(320, 240);
		//setScreenPosition(0, -1080); // TODO: move to user cfg
	}

	disableWrapperErrorRecovery();
	initDolmexicaDebug();
	setDebugMinusCheckEnabled(1);
#endif

	startScreenHandling(getInitScreen());
	
	exitGame();
	
	return 0;
}
