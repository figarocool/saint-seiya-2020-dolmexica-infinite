#include "survivalmode.h"
#include "lingua.h"
#include "squadre.h"

#include <assert.h>

#include <prism/tasti.h>
#include <prism/mugendefreader.h>
#include <prism/math.h>
#include <prism/log.h>

#include "characterselectscreen.h"
#include "titlescreen.h"
#include "storyscreen.h"
#include "playerdefinition.h"
#include "versusscreen.h"
#include "fightscreen.h"
#include "gamelogic.h"
#include "stage.h"
#include "fightui.h"
#include "fightresultdisplay.h"
#include "config.h"

static struct {
	int mCurrentEnemy;

	char mResultMessageFormat[100];
	int mRoundsToWin;

	float mLifePercentage;
	float mVitaCompagno;
	int mComandi; // in cooperativa puo' restare in piedi solo il secondo giocatore
} gSurvivalModeData;

static void updateSurvivalResultMessage() {
	char message[100];


	int srcI;
	char* dst = message;
	int len = int(strlen(gSurvivalModeData.mResultMessageFormat));
	for (srcI = 0; srcI < len; srcI++) {
		if (gSurvivalModeData.mResultMessageFormat[srcI] == '%' && gSurvivalModeData.mResultMessageFormat[srcI + 1] == 'i') {
			sprintf(dst, "%d", gSurvivalModeData.mCurrentEnemy);
			dst += strlen(dst);
			srcI++;
		}
		else {
			*dst = gSurvivalModeData.mResultMessageFormat[srcI];
			dst++;
		}

	}
	*dst = '\0';

	setFightResultMessage(message);
}

static void updateSurvivalResultIsShowingWinPose() {
	setFightResultIsShowingWinPose(gSurvivalModeData.mCurrentEnemy >= gSurvivalModeData.mRoundsToWin);
}

static void updateSurvivalEnemy() {
	MugenDefScript script;
	loadMugenDefScript(&script, getDolmexicaAssetFolder() + "data/select.def");
	ModoSquadra modo;
	int quanti;
	getSquadraAvversaria(&modo, &quanti);
	std::vector<std::string> nemici;
	for (int i = 0; i < quanti; i++) {
		if (!setCharacterRandomAndReturnIfSuccessful(&script, 1)) break;
		char percorso[1024];
		getPlayerDefinitionPath(percorso, 1);
		nemici.push_back(percorso);
	}
	impostaSquadra(1, modo, nemici);
	unloadMugenDefScript(&script);
}


// Tra un incontro e l'altro chi e' stato sconfitto lascia la squadra.
static void togliSconfitti() {
	auto membri = getMembriSquadra(0);
	const auto modo = getModoSquadra(0);
	if (modo == SQUADRA_TURNI && getTurno(0) > 0) {
		membri.erase(membri.begin(), membri.begin() + getTurno(0));
		impostaSquadra(0, modo, membri);
	}
	else if (modo == SQUADRA_COPPIA && gSurvivalModeData.mVitaCompagno <= 0) {
		impostaSquadra(0, SQUADRA_SINGOLA, { membri[0] });
	}
	else if (modo == SQUADRA_COPPIA && gSurvivalModeData.mLifePercentage <= 0) {
		impostaSquadra(0, SQUADRA_SINGOLA, { membri[1] });
		gSurvivalModeData.mLifePercentage = gSurvivalModeData.mVitaCompagno;
		gSurvivalModeData.mComandi = isCooperativa() ? 1 : 0;
	}
}

static void versusScreenFinishedCB();

static void fightFinishedCB() {
	gSurvivalModeData.mCurrentEnemy++;
	if (gSurvivalModeData.mCurrentEnemy) {
		gSurvivalModeData.mLifePercentage = getPlayerLifePercentage(getRootPlayer(0));
		if (isPostoInCampo(2)) gSurvivalModeData.mVitaCompagno = getPlayerLifePercentage(getRootPlayer(2));
		togliSconfitti();
	}

	updateSurvivalEnemy();
	updateSurvivalResultMessage();
	updateSurvivalResultIsShowingWinPose();
	// Come MUGEN 1.1: la schermata "versus" si vede solo prima del primo avversario, poi una lotta segue l'altra.
	if (gSurvivalModeData.mCurrentEnemy) {
		versusScreenFinishedCB();
		return;
	}
	setVersusScreenNoMatchNumber();
	setVersusScreenFinishedCB(versusScreenFinishedCB);
	setNewScreen(getVersusScreen());
}

static void versusScreenFinishedCB() {
	setGameModeSurvival(gSurvivalModeData.mLifePercentage, gSurvivalModeData.mCurrentEnemy+1);
	setPlayerArtificial(1, calculateAIRampDifficulty(gSurvivalModeData.mCurrentEnemy, getSurvivalAIRampStart(), getSurvivalAIRampEnd()));
	if (gSurvivalModeData.mComandi && secondoGiocatorePresente()) setPlayerHuman(0, gSurvivalModeData.mComandi);
	preparaCompagni();
	if (isPostoInCampo(2)) setPlayerStartLifePercentage(2, gSurvivalModeData.mVitaCompagno);
	startFightScreen(fightFinishedCB);
}

static void loadResultScreenFromScript(MugenDefScript* tScript) {
	int isEnabled = getMugenDefIntegerOrDefault(tScript, "survival results screen", "enabled", 0);
	char* message = getAllocatedMugenDefStringOrDefault(tScript, "survival results screen", "winstext.text", "Congratulations!");
	snprintf(gSurvivalModeData.mResultMessageFormat, sizeof gSurvivalModeData.mResultMessageFormat, "%s", traduci(message).c_str());
	Vector3DI font = getMugenDefVectorIOrDefault(tScript, "survival results screen", "winstext.font", Vector3DI(-1, 0, 0));
	Position2D offset = getMugenDefVector2DOrDefault(tScript, "survival results screen", "winstext.offset", Vector2D(0, 0));
	int displayTime = getMugenDefIntegerOrDefault(tScript, "survival results screen", "winstext.displaytime", -1);
	int layerNo = getMugenDefIntegerOrDefault(tScript, "survival results screen", "winstext.layerno", 2);
	int fadeInTime = getMugenDefIntegerOrDefault(tScript, "survival results screen", "fadein.time", 30);
	int poseTime = getMugenDefIntegerOrDefault(tScript, "survival results screen", "pose.time", 300);
	int fadeOutTime = getMugenDefIntegerOrDefault(tScript, "survival results screen", "fadeout.time", 30);
	gSurvivalModeData.mRoundsToWin = getMugenDefIntegerOrDefault(tScript, "survival results screen", "roundstowin", 5);

	setFightResultLocalCoord(getMugenDefVectorIOrDefault(tScript, "info", "localcoord", Vector3DI(320, 240, 0)).x);
	setFightResultData(isEnabled, message, font, offset, displayTime, layerNo, fadeInTime, poseTime, fadeOutTime, 1);

	freeMemory(message);
}

static void loadSurvivalModeHeaderFromScript() {
	char scriptPath[1000];

	strcpy(scriptPath, (getDolmexicaAssetFolder() + getMotifPath()).c_str());

	MugenDefScript script; 
	loadMugenDefScript(&script, scriptPath);

	loadResultScreenFromScript(&script);

	unloadMugenDefScript(&script);
}

static void iniziaSopravvivenza(bool tCooperativa)
{
	azzeraSquadre();
	impostaCooperativa(tCooperativa);
	gSurvivalModeData.mComandi = 0;
	gSurvivalModeData.mVitaCompagno = 1;
	gSurvivalModeData.mCurrentEnemy = -1;
	gSurvivalModeData.mLifePercentage = 1;
	setPlayerStartLifePercentage(0, 1);

	loadSurvivalModeHeaderFromScript();
	setCharacterSelectScreenModeName(tCooperativa ? "Survival Cooperative" : "Survival");
	setCharacterSelectOnePlayer();
	setCharacterSelectSquadre(tCooperativa ? SCELTA_SQUADRE_SOPRAVVIVENZA_COOP : SCELTA_SQUADRE_SOPRAVVIVENZA);
	setCharacterSelectStageActive();
	setCharacterSelectFinishedCB(fightFinishedCB);
	setNewScreen(getCharacterSelectScreen());
}

void startSurvivalMode() { iniziaSopravvivenza(false); }
void startSurvivalCooperativa() { iniziaSopravvivenza(true); }

int getSurvivalModeMatchNumber()
{
	return gSurvivalModeData.mCurrentEnemy + 1;
}
