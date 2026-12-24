#include "initscreen.h"

#include "intro.h"

#ifndef VITA
bool avviaLottaDiretta(); // in main.cpp, solo per le prove
#endif

static void loadInitScreen() {
#ifndef VITA
	if (avviaLottaDiretta()) return;
#endif
	setNewScreen(startIntroFirstTimeAndReturnScreen());
}

static Screen gInitScreen;

Screen* getInitScreen()
{
	gInitScreen = makeScreen(loadInitScreen);
	return &gInitScreen;
}
