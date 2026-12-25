#include "versusmode.h"

#include "squadre.h"

#include "characterselectscreen.h"
#include "titlescreen.h"
#include "fightscreen.h"
#include "gamelogic.h"
#include "versusscreen.h"
#include "fightscreen.h"
#include "playerdefinition.h"
#include "fightui.h"
#include "fightresultdisplay.h"


static bool gVersusASquadre = false;

static void fightFinishedCB();

static void versusScreenFinishedCB() {
	setGameModeVersus();
	preparaCompagni();
	startFightScreen(fightFinishedCB);
}

static void characterSelectFinishedCB() {
	setVersusScreenNoMatchNumber();
	setVersusScreenFinishedCB(versusScreenFinishedCB);
	setNewScreen(getVersusScreen());
}

static void fightFinishedCB() {
	azzeraSquadre();
	setCharacterSelectScreenModeName(gVersusASquadre ? "Team Versus" : "Versus Mode");
	setCharacterSelectTwoPlayers();
	if (gVersusASquadre) setCharacterSelectSquadre(SCELTA_SQUADRE_VERSUS);
	setCharacterSelectStageActive();
	setCharacterSelectFinishedCB(characterSelectFinishedCB);
	setNewScreen(getCharacterSelectScreen());
}

void startVersusMode()
{
	gVersusASquadre = false;
	fightFinishedCB();
}

void startVersusSquadre()
{
	gVersusASquadre = true;
	fightFinishedCB();
}
