#include "arcademode.h"
#include "squadre.h"

#include <assert.h>
#include <algorithm>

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
#include "victoryquotescreen.h"

using namespace std;

typedef struct {
	char mDefinitionPath[300];
	char mStagePath[300];
	char mMusicPath[300];
	std::vector<std::string> mSquadra; // tutti gli avversari dell'incontro
} ArcadeCharacter;

static struct {
	bool mASquadre;
	int mEnemyAmount;
	ArcadeCharacter mEnemies[100];
	int mCurrentEnemy;
	int mHasEnding;

	int mHasGameOver;
	char mGameOverPath[300];

	int mHasDefaultEnding;
	char mDefaultEndingPath[300];

	int mHasCredits;
	char mCreditsPath[300];

	int mHasVictoryQuoteScreen;
} gArcadeModeData;

static void fightFinishedCB();

static void gameOverFinishedCB() {
	setNewScreen(getDreamTitleScreen());
}

static void fightLoseCB() {
	if (gArcadeModeData.mHasGameOver) {
		setStoryDefinitionFileAndPrepareScreen(gArcadeModeData.mGameOverPath);
		setStoryScreenFinishedCB(gameOverFinishedCB);
		setNewScreen(getStoryScreen());
	}
	else {
		gameOverFinishedCB();
	}
}

static void versusScreenFinishedCB() {

	int isFinalFight = gArcadeModeData.mCurrentEnemy == gArcadeModeData.mEnemyAmount - 1;
	setGameModeArcade();
	setPlayerArtificial(1, calculateAIRampDifficulty(gArcadeModeData.mCurrentEnemy,
		gArcadeModeData.mASquadre ? getSquadreAIRampStart() : getArcadeAIRampStart(), gArcadeModeData.mASquadre ? getSquadreAIRampEnd() : getArcadeAIRampEnd()));
	preparaCompagni();
	setFightResultActive(isFinalFight && !gArcadeModeData.mHasEnding);
	startFightScreen(fightFinishedCB, fightLoseCB);
}

typedef struct {
	int mIsSelected;
	int mOrder;
	char mDefinitionPath[300];
	char mStagePath[300];
	char mMusicPath[300];
} SingleArcadeEnemy;

typedef struct {
	Vector mEnemies;
} Order;

typedef struct {
	IntMap mOrders;
} AddEnemyCaller;

static void addNewEnemyOrderToCaller(AddEnemyCaller* tCaller, int tOrder) {
	Order* e = (Order*)allocMemory(sizeof(Order));
	e->mEnemies = new_vector();

	int_map_push_owned(&tCaller->mOrders, tOrder, e);
}

static void addSingleEnemyToSelection(AddEnemyCaller* caller, const MugenStringVector& tStringVector) {
	assert(tStringVector.mSize >= 1);

	SingleArcadeEnemy* e = (SingleArcadeEnemy*)allocMemory(sizeof(SingleArcadeEnemy));
	e->mIsSelected = 0;
	e->mOrder = 1;
	getCharacterSelectNamePath(tStringVector.mElement[0], e->mDefinitionPath);
	if (!isFile(e->mDefinitionPath)) {
		logWarningFormat("Unable to find def file %s. Ignoring character.", e->mDefinitionPath);
		freeMemory(e);
		return;
	}
	if (tStringVector.mSize >= 2) {
		if (!strcmp("random", tStringVector.mElement[1]) || !*tStringVector.mElement[1]) { // livello vuoto = a caso
			strcpy(e->mStagePath, "random");
		}
		else {
			sprintf(e->mStagePath, "%s%s", getDolmexicaAssetFolder().c_str(), tStringVector.mElement[1]);
		}
	}
	else {
		strcpy(e->mStagePath, "random");
	}
	*e->mMusicPath = '\0';

	int isValid = 1;
	parseOptionalCharacterSelectParameters(tStringVector, &e->mOrder, NULL, e->mMusicPath, &isValid, NULL);

	if (!int_map_contains(&caller->mOrders, e->mOrder)) {
		addNewEnemyOrderToCaller(caller, e->mOrder);
	}
	Order* order = (Order*)int_map_get(&caller->mOrders, e->mOrder);

	vector_push_back_owned(&order->mEnemies, e);
}

static void addSingleEnemyToSelection(void* tCaller, void* tData) {
	AddEnemyCaller* caller = (AddEnemyCaller*)tCaller;
	MugenDefScriptGroupElement* element = (MugenDefScriptGroupElement*)tData;

	if (isMugenDefStringVectorVariableAsElement(element)) {
		const auto stringVector = getMugenDefStringVectorVariableAsElement(element);
		addSingleEnemyToSelection(caller, stringVector);
	}
	else if (isMugenDefStringVariableAsElement(element)) {
		const auto string = getSTLMugenDefStringVariableAsElement(element);
		if (string != "randomselect") {
			auto stringVector = createAllocatedMugenStringVectorFromString(string.c_str());
			addSingleEnemyToSelection(caller, stringVector);
			destroyMugenStringVector(stringVector);
		}
	}
}

static void addArcadeEnemy(SingleArcadeEnemy* tEnemy) {
	int index = gArcadeModeData.mEnemyAmount;
	ArcadeCharacter* e = &gArcadeModeData.mEnemies[index];
	strcpy(e->mDefinitionPath, tEnemy->mDefinitionPath);
	strcpy(e->mStagePath, tEnemy->mStagePath);
	strcpy(e->mMusicPath, tEnemy->mMusicPath);
	e->mSquadra = { tEnemy->mDefinitionPath };

	gArcadeModeData.mEnemyAmount++;
}

static void addOrderEnemies(int tOrder, int tAmount, AddEnemyCaller* tCaller) {
	if (!int_map_contains(&tCaller->mOrders, tOrder)) return;

	Order* order = (Order*)int_map_get(&tCaller->mOrders, tOrder);

	tAmount = min(tAmount, vector_size(&order->mEnemies));

	int i;
	for (i = 0; i < tAmount; i++) {
		int j;
		for (j = 0; j < 100; j++) {
			int index = randfromInteger(0, vector_size(&order->mEnemies) - 1);
			SingleArcadeEnemy* enemy = (SingleArcadeEnemy*)vector_get(&order->mEnemies, index);

			if (enemy->mIsSelected) continue;

			addArcadeEnemy(enemy);
			enemy->mIsSelected = 1;
			break;
		}
	}
}

// A squadre ogni incontro prende piu' avversari dello stesso ordine; il livello e' quello del primo.
static void addOrderSquadre(int tOrder, int tIncontri, int tMembri, AddEnemyCaller* tCaller) {
	if (!int_map_contains(&tCaller->mOrders, tOrder)) return;
	Order* order = (Order*)int_map_get(&tCaller->mOrders, tOrder);
	const auto quanti = vector_size(&order->mEnemies);
	tIncontri = min(tIncontri, max(1, quanti / tMembri));

	for (int i = 0; i < tIncontri; i++) {
		for (int k = 0; k < tMembri; k++) {
			std::vector<SingleArcadeEnemy*> liberi;
			for (int j = 0; j < quanti; j++) {
				const auto nemico = (SingleArcadeEnemy*)vector_get(&order->mEnemies, j);
				if (!nemico->mIsSelected) liberi.push_back(nemico);
			}
			// meno personaggi dei posti: qualcuno si ripete
			const auto scelto = liberi.empty() ? (SingleArcadeEnemy*)vector_get(&order->mEnemies, randfromInteger(0, quanti - 1)) : liberi[randfromInteger(0, int(liberi.size()) - 1)];
			scelto->mIsSelected = 1;
			if (!k) addArcadeEnemy(scelto);
			else gArcadeModeData.mEnemies[gArcadeModeData.mEnemyAmount - 1].mSquadra.push_back(scelto->mDefinitionPath);
		}
	}
}

static int unloadSingleOrder(void* tCaller, void* tData) {
	(void)tCaller;
	Order* e = (Order*)tData;
	delete_vector(&e->mEnemies);
	return 1;
}

static void generateEnemies() {
	MugenDefScript script;
	loadMugenDefScript(&script, getDolmexicaAssetFolder() + "data/select.def");

	MugenStringVector enemyTypeAmountVector = getMugenDefStringVectorVariable(&script, "options", gArcadeModeData.mASquadre ? "team.maxmatches" : "arcade.maxmatches");
	ModoSquadra modo = SQUADRA_SINGOLA;
	int quanti = 1;
	if (gArcadeModeData.mASquadre) getSquadraAvversaria(&modo, &quanti);

	MugenDefScriptGroup* group = &script.mGroups["characters"];
	AddEnemyCaller caller;
	caller.mOrders = new_int_map();
	list_map(&group->mOrderedElementList, addSingleEnemyToSelection, &caller);


	gArcadeModeData.mEnemyAmount = 0;
	int i;
	for (i = 0; i < enemyTypeAmountVector.mSize; i++) {
		if (gArcadeModeData.mASquadre) addOrderSquadre(i + 1, atoi(enemyTypeAmountVector.mElement[i]), quanti, &caller);
		else addOrderEnemies(i+1, atoi(enemyTypeAmountVector.mElement[i]), &caller);
	}

	int_map_remove_predicate(&caller.mOrders, unloadSingleOrder, NULL);
	delete_int_map(&caller.mOrders);

	unloadMugenDefScript(&script);
}

static void creditsFinishedCB() {
	setNewScreen(getDreamTitleScreen()); // finita l'arcade l'originale torna al titolo
}

static void endingScreenFinishedCB() {
	if (gArcadeModeData.mHasCredits) {
		setStoryDefinitionFileAndPrepareScreen(gArcadeModeData.mCreditsPath);
		setStoryScreenFinishedCB(creditsFinishedCB);
		setNewScreen(getStoryScreen());
		return;
	}

	creditsFinishedCB();
}

// I percorsi dei filmati usano la barra di Windows ("Filme\\Ending\\EndingShion.def").
static std::string leggiPercorsoFilmato(MugenDefScript* tScript, const char* tNome) {
	auto percorso = getSTLMugenDefStringOrDefault(tScript, "arcade", tNome, "");
	cleanPathSlashes(percorso);
	return percorso;
}

// Intro e finale sono quelli del primo della squadra, anche se in campo e' rimasto un altro.
static void getPercorsoCapo(char* oPercorso) {
	const auto& membri = getMembriSquadra(0);
	if (membri.empty()) getPlayerDefinitionPath(oPercorso, 0);
	else strcpy(oPercorso, membri[0].c_str());
}

static void startEnding() {
	char folder[1024];
	char path[1024];
	getPercorsoCapo(path);
	getPathToFile(folder, path);
	MugenDefScript script;
	loadMugenDefScript(&script, path);

	if (gArcadeModeData.mHasEnding) {
		sprintf(path, "%s%s", folder, leggiPercorsoFilmato(&script, "ending.storyboard").c_str());
		if (isFile(path)) {
			setStoryDefinitionFileAndPrepareScreen(path);
			setStoryScreenFinishedCB(endingScreenFinishedCB);
			setNewScreen(getStoryScreen());
			return;
		}
	}
	else if (gArcadeModeData.mHasDefaultEnding) {
		setStoryDefinitionFileAndPrepareScreen(gArcadeModeData.mDefaultEndingPath);
		setStoryScreenFinishedCB(endingScreenFinishedCB);
		setNewScreen(getStoryScreen());
		return;
	}

	endingScreenFinishedCB();

}

static void victoryQuoteFinishedCB() {
	setPlayerDefinitionPath(1, gArcadeModeData.mEnemies[gArcadeModeData.mCurrentEnemy].mDefinitionPath);
	if (gArcadeModeData.mASquadre) {
		ModoSquadra modo;
		int quanti;
		getSquadraAvversaria(&modo, &quanti);
		impostaSquadra(1, modo, gArcadeModeData.mEnemies[gArcadeModeData.mCurrentEnemy].mSquadra);
		iniziaLottaSquadre(); // la schermata Next Match mostra il primo di ogni squadra
	}

	if (!strcmp("random", gArcadeModeData.mEnemies[gArcadeModeData.mCurrentEnemy].mStagePath)) {
		MugenDefScript script;
		loadMugenDefScript(&script, getDolmexicaAssetFolder() + "data/select.def");
		setStageRandom(&script);
	}
	else {
		setDreamStageMugenDefinition(gArcadeModeData.mEnemies[gArcadeModeData.mCurrentEnemy].mStagePath, gArcadeModeData.mEnemies[gArcadeModeData.mCurrentEnemy].mMusicPath);
	}
	setVersusScreenMatchNumber(gArcadeModeData.mCurrentEnemy + 1);
	setVersusScreenFinishedCB(versusScreenFinishedCB);
	setNewScreen(getVersusScreen());
}

static void fightFinishedCB() {
	gArcadeModeData.mCurrentEnemy++;

	if (gArcadeModeData.mCurrentEnemy == gArcadeModeData.mEnemyAmount) {
		startEnding();
		return;
	}

	if (gArcadeModeData.mCurrentEnemy > 0 && gArcadeModeData.mHasVictoryQuoteScreen) {
		setVictoryQuoteScreenFinishedCB(victoryQuoteFinishedCB);
		setNewScreen(getVictoryQuoteScreen());
	}
	else {
		victoryQuoteFinishedCB();
	}
}

static void introScreenFinishedCB() {
	gArcadeModeData.mCurrentEnemy = -1;
	fightFinishedCB();
}

static void characterSelectFinishedCB() {
	generateEnemies();

	char folder[1024];
	char path[1024];
	getPercorsoCapo(path);
	getPathToFile(folder, path);
	MugenDefScript script; 
	loadMugenDefScript(&script, path);
	int hasIntro;
	hasIntro = isMugenDefStringVariable(&script, "arcade", "intro.storyboard");
	gArcadeModeData.mHasEnding = isMugenDefStringVariable(&script, "arcade", "ending.storyboard");

	int isGoingToStory = 0;

	if (hasIntro) {
		sprintf(path, "%s%s", folder, leggiPercorsoFilmato(&script, "intro.storyboard").c_str());
		if (isFile(path)) {
			setStoryDefinitionFileAndPrepareScreen(path);
			setStoryScreenFinishedCB(introScreenFinishedCB);
			isGoingToStory = 1;
		}
	}


	unloadMugenDefScript(&script);

	if (isGoingToStory) {
		setNewScreen(getStoryScreen());
	}
	else {
		introScreenFinishedCB();
	}
}

static void loadWinScreenFromScript(MugenDefScript* tScript) {
	int isEnabled = getMugenDefIntegerOrDefault(tScript, "win screen", "enabled", 0);
	char* message = getAllocatedMugenDefStringOrDefault(tScript, "win screen", "wintext.text", "Congratulations!");
	Vector3DI font = getMugenDefVectorIOrDefault(tScript, "win screen", "wintext.font", Vector3DI(2, 0, 0));
	Position2D offset = getMugenDefVector2DOrDefault(tScript, "win screen", "wintext.offset", Vector2D(0, 0));
	int displayTime = getMugenDefIntegerOrDefault(tScript, "win screen", "wintext.displaytime", -1);
	int layerNo = getMugenDefIntegerOrDefault(tScript, "win screen", "wintext.layerno", 2);
	int fadeInTime = getMugenDefIntegerOrDefault(tScript, "win screen", "fadein.time", 30);
	int poseTime = getMugenDefIntegerOrDefault(tScript, "win screen", "pose.time", 300);
	int fadeOutTime = getMugenDefIntegerOrDefault(tScript, "win screen", "fadeout.time", 30);

	setFightResultLocalCoord(getMugenDefVectorIOrDefault(tScript, "info", "localcoord", Vector3DI(320, 240, 0)).x);
	setFightResultData(isEnabled, message, font, offset, displayTime, layerNo, fadeInTime, poseTime, fadeOutTime, 1);

	freeMemory(message);
}

static void loadSingleStoryboard(MugenDefScript* tScript, const char* tFolder, const char* tGroup, int* oHasStoryboard, char* oStoryBoardPath) {

	*oHasStoryboard = getMugenDefIntegerOrDefault(tScript, tGroup, "enabled", 0);
	if (!(*oHasStoryboard)) return;

	const auto name = isMugenDefStringVariable(tScript, tGroup, "storyboard") ? getSTLMugenDefStringOrDefault(tScript, tGroup, "storyboard", "") : std::string();
	if (name.empty()) { // schermata attiva ma senza filmato: non c'e' niente da mostrare
		*oHasStoryboard = 0;
		return;
	}
	if (isFile(name.c_str())) {
		strcpy(oStoryBoardPath, name.c_str());
	}
	else {
		sprintf(oStoryBoardPath, "%s%s", tFolder, name.c_str());
		if (!isFile(oStoryBoardPath)) *oHasStoryboard = 0;
	}
}

static void loadStoryboardsFromScript(MugenDefScript* tScript, const char* tFolder) {
	
	loadSingleStoryboard(tScript, tFolder, "game over screen", &gArcadeModeData.mHasGameOver, gArcadeModeData.mGameOverPath);
	loadSingleStoryboard(tScript, tFolder, "default ending", &gArcadeModeData.mHasDefaultEnding, gArcadeModeData.mDefaultEndingPath);
	loadSingleStoryboard(tScript, tFolder, "end credits", &gArcadeModeData.mHasCredits, gArcadeModeData.mCreditsPath);
}

static void loadVictoryQuoteScreenFromScript(MugenDefScript* tScript) {
	gArcadeModeData.mHasVictoryQuoteScreen = getMugenDefIntegerOrDefault(tScript, "victory screen", "enabled", 0);
}

static void loadArcadeModeHeaderFromScript() {
	char scriptPath[1000];
	char folder[1000];

	strcpy(scriptPath, (getDolmexicaAssetFolder() + getMotifPath()).c_str());
	getPathToFile(folder, scriptPath);

	MugenDefScript script;
	loadMugenDefScript(&script, scriptPath);

	loadWinScreenFromScript(&script);
	loadStoryboardsFromScript(&script, folder);
	loadVictoryQuoteScreenFromScript(&script);

	unloadMugenDefScript(&script);
}

static void iniziaArcade(const char* tNome, bool tASquadre, bool tCooperativa)
{
	azzeraSquadre();
	impostaCooperativa(tCooperativa);
	gArcadeModeData.mASquadre = tASquadre;
	loadArcadeModeHeaderFromScript();

	setCharacterSelectScreenModeName(tNome);
	setCharacterSelectOnePlayer();
	if (tASquadre) setCharacterSelectSquadre(tCooperativa ? SCELTA_SQUADRE_COOP : SCELTA_SQUADRE_ARCADE);
	setCharacterSelectStageInactive();
	setCharacterSelectFinishedCB(characterSelectFinishedCB);
	setNewScreen(getCharacterSelectScreen());
}

void startArcadeMode() { iniziaArcade("Arcade", false, false); }
void startArcadeSquadre() { iniziaArcade("Team Arcade", true, false); }
void startArcadeCooperativa() { iniziaArcade("Team Cooperative", true, true); }

int getArcadeModeMatchNumber()
{
	return gArcadeModeData.mCurrentEnemy + 1;
}