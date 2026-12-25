#pragma once

#include "squadre.h"
#include <prism/wrapper.h>
#include <prism/mugendefreader.h>

using namespace prism;

Screen* getCharacterSelectScreen();

void setCharacterSelectCustomSelectFile(const std::string& tFileName);
void setCharacterSelectScreenModeName(const char* tModeName);
void setCharacterSelectFinishedCB(void(*tCB)());
void setCharacterSelectStageActive(int tUseOnlyOsuStages = 0);
void setCharacterSelectStageInactive();
void setCharacterSelectOnePlayer();
void setCharacterSelectOnePlayerSelectAll();
void setCharacterSelectTwoPlayers();
void setCharacterSelectNetplay(int isHost);

// Scelta a squadre (menu "TEAM MODE"): da chiamare dopo setCharacterSelectOnePlayer/TwoPlayers.
enum SceltaSquadre {
	SCELTA_SENZA_SQUADRE,
	SCELTA_SQUADRE_ARCADE,
	SCELTA_SQUADRE_VERSUS,
	SCELTA_SQUADRE_COOP,
	SCELTA_SQUADRE_SOPRAVVIVENZA,
	SCELTA_SQUADRE_SOPRAVVIVENZA_COOP,
};
void setCharacterSelectSquadre(SceltaSquadre tScelta);
void getSquadraAvversaria(ModoSquadra* oModo, int* oMembri); // come il giocatore ha voluto la squadra del computer

void setCharacterSelectCredits();
void setCharacterSelectStory();
void setCharacterSelectDisableReturnOneTime();
void resetCharacterSelectSelectors();

void parseOptionalCharacterSelectParameters(const MugenStringVector& tVector, int* oOrder, int* oDoesIncludeStage, char* oMusicPath, int* oIsValid, char* oDisplayName);
void getCharacterSelectNamePath(const char* tName, char* oDst);

int setCharacterRandomAndReturnIfSuccessful(MugenDefScript* tScript, int i);
void setStageRandom(MugenDefScript* tScript);