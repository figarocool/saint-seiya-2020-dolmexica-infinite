#include "initscreen.h"

#include "intro.h"

bool avviaLottaDiretta(); // in main.cpp, solo per le prove

static void loadInitScreen() {
	if (avviaLottaDiretta()) return;
	setNewScreen(startIntroFirstTimeAndReturnScreen());
}

static Screen gInitScreen;

Screen* getInitScreen()
{
	gInitScreen = makeScreen(loadInitScreen);
	return &gInitScreen;
}
