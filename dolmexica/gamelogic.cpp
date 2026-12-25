#include "gamelogic.h"
#include "squadre.h"

#include <algorithm>

#include <assert.h>

#include <prism/screeneffect.h>
#include <prism/wrapper.h>
#include <prism/system.h>
#include <prism/input.h>
#include <prism/log.h>
#include <prism/math.h>

#include "playerdefinition.h"
#include "fightui.h"
#include "mugenstagehandler.h"
#include "titlescreen.h"
#include "fightscreen.h"
#include "fightdebug.h"
#include "fightresultdisplay.h"
#include "mugenexplod.h"
#include "config.h"
#include "osuhandler.h"
#include "arcademode.h"
#include "survivalmode.h"
#include "victoryquotescreen.h"
#include "stage.h"
#include "storyhelper.h"

typedef enum {
	ROUND_STATE_FADE_IN = 0,
	ROUND_STATE_INTRO = 1,
	ROUND_STATE_FIGHT = 2,
	ROUND_STATE_OVER = 3,
	ROUND_STATE_WIN_POSE = 4,

} RoundState;

typedef struct {
	int mEndTime;
	int mIsDisplayingBars;
	int mIsFadingOut;
} ExhibitLogic;

typedef struct {
	int mIsActive;

	int mNow;
} Slowdown;

typedef struct {
	int mIsActive;

	int mNow;
} GameLogicWait;

static struct {
	int mGameTime;
	int mRoundNumber;
	RoundState mRoundStateNumber;
	int mRoundsToWin;
	int mPareggi; // round finiti senza vincitore in questo incontro
	int mHasCustomRoundsToWinAmount;
	int mStartRound;

	int mHasCustomTimerDuration;
	int mTimerDuration;

	int mIsDisplayingIntro;
	int mIsDisplayingWinPose;

	int mTimeSinceKO;
	int mScrittaKODaMostrare; // la scritta K.O. aspetta over.hittime, quando l'esito e' deciso
	int mTornatoLibero[POSTI_MASSIMI]; // dopo il KO il lottatore ha riavuto il controllo
	int mTempoFineRound;

	int mRoundNotOverFlag;

	DreamPlayer* mRoundWinner;
	int mMatchWinnerIndex;

	int mIsInSinglePlayerMode;
	int mIsContinueActive;

	ExhibitLogic mExhibit;
	Slowdown mSlowdown;

	GameLogicWait mIntroWait;
	GameLogicWait mWinPoseWait;
	GameLogicWait mNextRoundWait;

	GameMode mMode;
} gGameLogicData;

static void startWait(GameLogicWait* tWait) {
	tWait->mNow = 0;
	tWait->mIsActive = 1;
}

static void stopWait(GameLogicWait* tWait) {
	tWait->mIsActive = 0;
}

static void stopAllWaits() {
	stopWait(&gGameLogicData.mIntroWait);
	stopWait(&gGameLogicData.mWinPoseWait);
	stopWait(&gGameLogicData.mNextRoundWait);
}

static int updateWaitAndCheckIfOver(GameLogicWait* tWait, int tDuration) {
	if (!tWait->mIsActive) return 0;

	tWait->mNow++;
	if (tWait->mNow >= tDuration) {
		stopWait(tWait);
		return 1;
	}

	return 0;
}

// Nell'originale la lotta (roundstate 2) e il cronometro partono con la scritta "Fight", non alla sua fine.
static void startFight() {
	gGameLogicData.mRoundStateNumber = ROUND_STATE_FIGHT;
	// Dovunque li abbia lasciati l'entrata, i lottatori tornano fermi al posto di partenza (sonde "entra" e "svolta").
	for (int i : getPostiInCampo()) {
		const auto p = getRootPlayer(i);
		resetPlayerPosition(p);
		setPlayerVelocityX(p, 0, getPlayerCoordinateP(p));
		setPlayerVelocityY(p, 0, getPlayerCoordinateP(p));
	}
	enableDreamTimer();
	// Comandi e stato 0 arrivano ctrl.time fotogrammi dopo, insieme (sonda "inizio2"): vedi updateControlCountdown.
}

static void fightAnimationFinishedCB() {}

static void roundAnimationFinishedCB() {
	startFight();
	playDreamFightAnimation(fightAnimationFinishedCB);
}

static void introFinished() {
	gGameLogicData.mIsDisplayingIntro = 0;
	if (getGameMode() == GAME_MODE_OSU && !shouldPlayOsuMusicInTheBeginning()) {
		startPlayingOsuSong();
	}
	playDreamRoundAnimation(gGameLogicData.mRoundNumber, roundAnimationFinishedCB);
}

static void startIntro() {
	gGameLogicData.mRoundStateNumber = ROUND_STATE_INTRO;
	gGameLogicData.mIsDisplayingIntro = 2;
}

static void updateIntroWait() {
	if (updateWaitAndCheckIfOver(&gGameLogicData.mIntroWait, getStartWaitTime() - 2)) { // due fotogrammi se ne vanno nel passaggio (sonda "inizio2")
		startIntro();
	}
}

#define DURATA_DISSOLVENZA 16 // misurata sull'originale, in entrata e in uscita

static void startRound() {
	disableDreamTimer();
	gGameLogicData.mRoundWinner = nullptr;
	gGameLogicData.mRoundStateNumber = ROUND_STATE_FADE_IN;
	gGameLogicData.mTimeSinceKO = 0;
	gGameLogicData.mScrittaKODaMostrare = 0;
	for (auto& e : gGameLogicData.mTornatoLibero) e = 0;
	gGameLogicData.mTempoFineRound = -1;
	gGameLogicData.mIsDisplayingIntro = 0;
	gGameLogicData.mIsDisplayingWinPose = 0;
	for (int i : getPostiInCampo()) {
		setPlayerControl(getRootPlayer(i), 0);
		if (!hasLoadedPlayerSprites()) continue;
		changePlayerState(getRootPlayer(i), 5900);
		setPlayerStatemachineToUpdateAgain(getRootPlayer(i));
	}
	allineaBarre();
	startWait(&gGameLogicData.mIntroWait); // start.waittime conta gia' durante la dissolvenza
	addFadeIn(DURATA_DISSOLVENZA, NULL, NULL);
}

static void gotoNextRound(void*);

static void setWinIcon() {
	VictoryType type = getPlayerVictoryType(gGameLogicData.mRoundWinner);
	int isPerfect = isPlayerAtFullLife(gGameLogicData.mRoundWinner);

	if (type == VICTORY_TYPE_NORMAL) {
		addNormalWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_SPECIAL) {
		addSpecialWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_HYPER) {
		addHyperWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_THROW) {
		addThrowWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_CHEESE) {
		addCheeseWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_TIMEOVER) {
		addTimeoverWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_SUICIDE) {
		addSuicideWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else if (type == VICTORY_TYPE_TEAMMATE) {
		addTeammateWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
	else {
		logWarningFormat("Unrecognized win icon type %d. Defaulting to normal.", type);
		addNormalWinIcon(gGameLogicData.mRoundWinner->mRootID, isPerfect);
	}
}

static void setRoundOver() {
	gGameLogicData.mRoundStateNumber = ROUND_STATE_OVER;
}

static void setRoundWinner() {
	int lato;
	if (isLatoSconfitto(0) != isLatoSconfitto(1)) lato = isLatoSconfitto(0) ? 1 : 0;
	else lato = getVitaLato(0) >= getVitaLato(1) ? 0 : 1;
	gGameLogicData.mRoundWinner = getRootPlayer(lato);
	if (!isPlayerAlive(gGameLogicData.mRoundWinner) && isPostoInCampo(lato + 2)) gGameLogicData.mRoundWinner = getRootPlayer(lato + 2);

	setWinIcon();
	setRoundOver();
}

static void setMatchWinner() {
	gGameLogicData.mMatchWinnerIndex = gGameLogicData.mRoundWinner->mRootID;
}

static void setWinVictoryQuote() {
	if (gGameLogicData.mMode != GAME_MODE_ARCADE) return;
	setVictoryQuoteScreenQuoteIndex(getPlayerVictoryQuoteIndex(gGameLogicData.mRoundWinner));
}

static void scrittaFinitaCB() {} // il seguito del round non dipende dalla durata delle scritte

static void timerFinishedCB() {
	disableDreamTimer();
	if (getVitaLato(0) == getVitaLato(1)) {
		setRoundOver();
	}
	else {
		setRoundWinner();
	}
	playDreamTOAnimation(scrittaFinitaCB);
}

static void stopSlowdown();

static void loadGameLogic(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();

	setDreamTimeDisplayFinishedCB(timerFinishedCB);

	gGameLogicData.mGameTime = 0;
	gGameLogicData.mPareggi = 0;
	gGameLogicData.mRoundNumber = isRipresaTurni() ? getRoundRipresa() : gGameLogicData.mStartRound;
	stopSlowdown();
	stopAllWaits();
	riprendiTurni();
	startRound();
}

static void updateIntro() {
	if (!gGameLogicData.mIsDisplayingIntro) return;
	
	if (gGameLogicData.mIsDisplayingIntro == 2) {
		gGameLogicData.mIsDisplayingIntro--;
		return;
	}
	
	for (int i : getPostiInCampo()) if (isPlayerInIntro(getRootPlayer(i))) return;
	introFinished();
}

static void goToNextScreen(void* tCaller) {
	(void)tCaller;

	stopFightScreenWin();
}

static void goToLoseScreen(void* tCaller) {
	(void)tCaller;
	stopFightScreenLose();
}

static void continueAnimationFinishedCB() {
	addFadeOut(30, goToLoseScreen, NULL);
}

static void resetGameLogic(void* tCaller) {
	(void)tCaller;

	// continua con una squadra a turni: si ricomincia dal primo di ogni squadra
	if (getModoSquadra(0) == SQUADRA_TURNI || getModoSquadra(1) == SQUADRA_TURNI) {
		iniziaLottaSquadre();
		reloadFightScreen();
		return;
	}

	gotoNextRound(NULL);
	removeAllWinIcons();
	resetPlayersEntirely();
	resetStageIfNotResetForRound();
	if (getGameMode() == GAME_MODE_OSU) {
		resetOsuHandler();
	}

	gGameLogicData.mGameTime = 0;
	gGameLogicData.mPareggi = 0;
	gGameLogicData.mRoundNumber = gGameLogicData.mStartRound;
	stopSlowdown();
}

static void resetGameStart() {
	addFadeOut(30, resetGameLogic, NULL);
}

static void continuePressedCB() {
	resetGameStart();
}

static void startContinue() {
	playDreamContinueAnimation(continueAnimationFinishedCB, continuePressedCB);
}

static void gotoNextScreenWaitCB(void*) {
	addFadeOut(DURATA_DISSOLVENZA, goToNextScreen, NULL);
}

static void vaiAlloStato(DreamPlayer* p, int tStato) {
	if (hasPlayerStateSelf(p, tStato)) changePlayerState(p, tStato);
}

static void winPoseWaitFinished() {
	if (isDreamRoundDraw()) {
		for (int i : getPostiInCampo()) {
			if (isPlayerAlive(getRootPlayer(i))) vaiAlloStato(getRootPlayer(i), 175);
		}
		return;
	}
	for (int i : getPostiInCampo()) {
		const auto p = getRootPlayer(i);
		if (!isPlayerAlive(p)) continue;
		if (p->mRootID == gGameLogicData.mRoundWinner->mRootID) {
			turnPlayerTowardsOtherPlayer(p);
			vaiAlloStato(p, 180);
		}
		else vaiAlloStato(p, 170); // sconfitto a tempo scaduto
	}
}

static void updateWinPoseWait() {
	if (updateWaitAndCheckIfOver(&gGameLogicData.mWinPoseWait, getOverWinTime())) {
		winPoseWaitFinished();
	}
}

static void playWinAnimation() {
	playDreamWinAnimation(getPlayerDisplayName(gGameLogicData.mRoundWinner));
}

static void restoreSurvivalHealth() {
	if (gGameLogicData.mMode != GAME_MODE_SURVIVAL) return;
	if (!isPlayerHuman(gGameLogicData.mRoundWinner)) return;

	addPlayerLife(gGameLogicData.mRoundWinner, gGameLogicData.mRoundWinner, getPlayerLifeMax(gGameLogicData.mRoundWinner) / 2);
}

static void ricaricaTurnoCB(void*) {
	reloadFightScreen();
}

static void nextRoundWaitFinished() {
	gGameLogicData.mIsDisplayingWinPose = 0;

	if (gGameLogicData.mRoundWinner && hasPlayerWon(gGameLogicData.mRoundWinner))
	{
		restoreSurvivalHealth();

		setMatchWinner();
		setWinVictoryQuote();

		int isShowingResultsSurvival = gGameLogicData.mMode == GAME_MODE_SURVIVAL && !isPlayerHuman(gGameLogicData.mRoundWinner);
		if (gGameLogicData.mIsContinueActive && getPlayerAILevel(gGameLogicData.mRoundWinner))
		{
			startContinue();
		}
		else if (isShowingFightResults() || isShowingResultsSurvival)
		{
			showFightResults(goToNextScreen, goToLoseScreen);
		}
		else
		{
			gotoNextScreenWaitCB(nullptr);
		}
	}
	else if (!gGameLogicData.mRoundWinner && getPareggiMassimi() >= 0 && ++gGameLogicData.mPareggi > getPareggiMassimi())
	{
		// troppi pareggi (match.maxdrawgames): l'incontro finisce senza vincitore, come una sconfitta
		if (gGameLogicData.mIsContinueActive) startContinue();
		else addFadeOut(DURATA_DISSOLVENZA, goToLoseScreen, NULL);
	}
	else
	{
		// in una squadra a turni entra il prossimo: la lotta si ricarica con lui
		if (gGameLogicData.mRoundWinner && preparaProssimoTurno(gGameLogicData.mRoundWinner->mRootID ^ 1, gGameLogicData.mRoundNumber + 1)) {
			addFadeOut(DURATA_DISSOLVENZA, ricaricaTurnoCB, NULL);
		}
		else addFadeOut(DURATA_DISSOLVENZA, gotoNextRound, NULL);
	}
}

static void updateNextRoundWait() {
	if (updateWaitAndCheckIfOver(&gGameLogicData.mNextRoundWait, std::max(1, getOverTime() - DURATA_DISSOLVENZA + 2))) {
		nextRoundWaitFinished();
	}
}

static void gotoNextRoundWait() {
	startWait(&gGameLogicData.mNextRoundWait);
	gGameLogicData.mIsDisplayingWinPose = 1;
}

static void startSlowdown() {
	if (gGameLogicData.mSlowdown.mIsActive) return;
	if (!getSlowTime()) return;
	for (int i : getPostiInCampo()) if (getPlayerNoKOSlowdownFlag(getRootPlayer(i))) return;

	gGameLogicData.mSlowdown.mNow = 0;
	gGameLogicData.mSlowdown.mIsActive = 1;
}

static void stopSlowdown() {
	gGameLogicData.mSlowdown.mIsActive = 0;
	saltaAggiornamenti(0);
}

// Rallentatore del KO. L'originale ferma tutto il gioco e lo fa avanzare a scatti: un aggiornamento ogni 6 fotogrammi,
// poi ogni 3, poi riaccelera. Ritmo misurato con slow.time = 50 (due registrazioni uguali alla cifra: 0 1 6 12 18 24 30 32 35 ... 89 90 92
// ... 108 109 110 112 113 115 116 118 119 121) e riportato in proporzione; gametime conta anche i fermi. La scritta K.O. non rallenta.
static void updateSlowdown() {
	if (!gGameLogicData.mSlowdown.mIsActive) return;

	const auto ora = gGameLogicData.mSlowdown.mNow * 50 / getSlowTime();
	int passo;
	if (ora < 1) passo = 1;
	else if (ora < 6) passo = 5;
	else if (ora < 30) passo = 6;
	else if (ora < 32) passo = 2;
	else if (ora < 89) passo = 3;
	else if (ora < 90) passo = 1;
	else if (ora < 108) passo = 2;
	else if (ora < 121) passo = ora % 3 == 2 ? 2 : 1;
	else {
		stopSlowdown();
		return;
	}
	saltaAggiornamenti(passo - 1, avanzaScrittaKO);
	gGameLogicData.mSlowdown.mNow += passo;
	gGameLogicData.mGameTime += passo - 1;
}

static void startKO() {
	disableDreamTimer();
	startSlowdown();

	if (getGameMode() == GAME_MODE_OSU) {
		stopOsuHandler();
	}
	setRoundWinner();
	gGameLogicData.mScrittaKODaMostrare = 1;
}

static void startDKO() {
	disableDreamTimer();
	startSlowdown();
	setRoundOver();
	gGameLogicData.mScrittaKODaMostrare = 1;
}

// Solo per le prove: CDZ_VINCI=n abbatte l'avversario dopo n fotogrammi di lotta (CDZ_PERDI=n il primo giocatore),
// per arrivare in fretta al finale dell'arcade come col tasto F1 dell'originale.
static void updateScorciatoiaProve() {
	static const char* vinci = getenv("CDZ_VINCI");
	static const char* perdi = getenv("CDZ_PERDI");
	static int tempo = 0;
	if (!vinci && !perdi) return;
	if (++tempo < atoi(vinci ? vinci : perdi)) return;
	tempo = 0;
	for (int i : getPostiInCampo()) {
		if (i % 2 == (vinci ? 1 : 0)) setPlayerLife(getRootPlayer(i), getRootPlayer(i), 0);
	}
}

static void updateWinCondition() {
	if (gGameLogicData.mRoundStateNumber != 2) return;
	updateScorciatoiaProve();

	int i;
	for (i = 0; i < 2; i++) {

		if (isLatoSconfitto(i)) {
			if (getGameMode() != GAME_MODE_OSU && isLatoSconfitto(i ^ 1)) {
				startDKO();
			}
			else {
				startKO();
			}
			break;
		}
	}
}

static void updateWinPose()
{
	if (!gGameLogicData.mIsDisplayingWinPose) return;

	if (hasPressedStartFlankSingle(0) || hasPressedStartFlankSingle(1))
	{
		stopAllWaits();
		nextRoundWaitFinished();
	}
}

static void resetRoundData(void* /*tCaller*/) {
	enableDrawing();
	stopAllWaits();
	azzeraInquadratura();
	resetDreamMugenStageHandlerCameraPosition(); // prima dei giocatori: altrimenti restano dentro i bordi della vecchia inquadratura
	resetPlayers();
	resetStageForRound();
	resetDreamTimer();
	stopKOAndWinAnimation();
	for (int i : getPostiInCampo()) changePlayerState(getRootPlayer(i), 0);
	startRound();
}

static void gotoNextRound(void* tCaller) {
	(void)tCaller;
	increasePlayerRoundsExisted();
	gGameLogicData.mRoundNumber++;
	resetRoundData(NULL);
}

static void updateRoundNotOverFlag() {
	gGameLogicData.mRoundNotOverFlag = 0;
}

static void updateExhibitMode() {
	if (gGameLogicData.mMode != GAME_MODE_EXHIBIT) return;

	if (!gGameLogicData.mExhibit.mIsDisplayingBars) {
		setDreamBarInvisibleForOneFrame();
	}

	int isOver = (hasPressedStartFlank() || gGameLogicData.mGameTime >= gGameLogicData.mExhibit.mEndTime);
	if (!gGameLogicData.mExhibit.mIsFadingOut && isOver) {
		addFadeOut(180, goToNextScreen, NULL);
		gGameLogicData.mExhibit.mIsFadingOut = 1;
	}
}


static void skipIntroFinishedCB(void* tCaller) {
	(void)tCaller;
	for (int i : getPostiInCampo()) changePlayerStateIfDifferent(getRootPlayer(i), 0);
	for (int i : getPostiInCampo()) setPlayerControl(getRootPlayer(i), 1);
	startFight();
}

static void skipIntroCB(void* tCaller) {
	(void)tCaller;
	enableDrawing();
	stopFightAndRoundAnimation();
	if (getGameMode() == GAME_MODE_OSU && !shouldPlayOsuMusicInTheBeginning() && !isOsuHandlerActive()) {
		startPlayingOsuSong();
	}
	gGameLogicData.mIsDisplayingIntro = 0;
	for (int i : getPostiInCampo()) changePlayerState(getRootPlayer(i), 0);
	for (int i : getPostiInCampo()) resetPlayerPosition(getRootPlayer(i));
	removeAllExplods();
	addFadeIn(10, skipIntroFinishedCB, NULL);
}

static void updateIntroSkip() {
	if (gGameLogicData.mRoundStateNumber != ROUND_STATE_INTRO) return;

	if (hasPressedStartFlankSingle(0) || hasPressedStartFlankSingle(1)) {
		addFadeOut(10, skipIntroCB, NULL);
	}
}

// Un lottatore e' a posto quando e' fermo a terra e libero. Chi e' sconfitto resta "sotto colpo" fino allo stato 5150;
// alcuni (Kancervero) hanno una caduta tutta loro, e nell'originale basta che tocchino terra.
static int isLottatoreAPosto(int tIndice) {
	const auto p = getRootPlayer(tIndice);
	const auto stato = getPlayerState(p);
	if (!isPlayerAlive(p)) return stato == 5150; // misurato con la sonda "morteP": nessun altro stato vale
	return gGameLogicData.mTornatoLibero[tIndice] && getPlayerStateMoveType(p) == MUGEN_STATE_MOVE_TYPE_IDLE && getPlayerStateType(p) != MUGEN_STATE_TYPE_AIR && (stato < 120 || stato > 155); // vale anche uno stato suo (sonda "contofine7")
}

static void updateTimeSinceKO() {
	if (gGameLogicData.mRoundStateNumber < ROUND_STATE_OVER) return;
	const auto tempo = ++gGameLogicData.mTimeSinceKO;

	// Se entro over.hittime cade anche l'altro (Dante si sacrifica) il K.O. diventa doppio: niente vincitore, e al posto della scritta
	// K.O. quella del doppio K.O., che in questo gioco non c'e'.
	if (tempo <= getOverHitTime() && gGameLogicData.mRoundWinner && isLatoSconfitto(0) && isLatoSconfitto(1)) {
		gGameLogicData.mRoundWinner = nullptr;
	}
	if (tempo > getOverHitTime() && gGameLogicData.mScrittaKODaMostrare) {
		gGameLogicData.mScrittaKODaMostrare = 0;
		if (gGameLogicData.mRoundWinner) playDreamKOAnimation(scrittaFinitaCB);
		else playDreamDKOAnimation(scrittaFinitaCB);
	}

	// passato over.hittime l'esito non cambia piu' (da qui vale matchover)
	if (tempo == getOverHitTime() + 1 && gGameLogicData.mRoundWinner) increasePlayerRoundsWon(gGameLogicData.mRoundWinner);

	if (gGameLogicData.mRoundStateNumber == ROUND_STATE_WIN_POSE) {
		gGameLogicData.mTempoFineRound++;
		return;
	}
	// da over.waittime in poi si toglie il controllo a chi lo ha o lo riprende
	if (tempo >= getOverWaitTime()) {
		for (int i : getPostiInCampo()) {
			if (!getPlayerControl(getRootPlayer(i))) continue;
			gGameLogicData.mTornatoLibero[i] = 1;
			setPlayerControl(getRootPlayer(i), 0);
		}
	}
	if (tempo < getOverWaitTime() || tempo <= getOverHitTime() || gGameLogicData.mRoundNotOverFlag) return;

	static const auto ATTESA_MASSIMA = 900; // se il vincitore non torna mai libero anche l'originale smette di aspettare (sonda "morteM")
	if (tempo < ATTESA_MASSIMA) for (int i : getPostiInCampo()) if (!isLottatoreAPosto(i)) return;

	// roundstate 4: da qui contano win.time, over.wintime e over.time
	gGameLogicData.mRoundStateNumber = ROUND_STATE_WIN_POSE;
	gGameLogicData.mTempoFineRound = 0;
	for (int i : getPostiInCampo()) setPlayerControl(getRootPlayer(i), 0);
	if (isDreamRoundDraw()) playDreamDrawAnimation();
	else playWinAnimation();
	startWait(&gGameLogicData.mWinPoseWait);
	gotoNextRoundWait();
}

static void updateGameLogic(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();

	gGameLogicData.mGameTime++;

	updateIntroWait();
	updateWinPoseWait();
	updateNextRoundWait();
	updateIntro();
	updateWinCondition();
	updateWinPose();
	updateExhibitMode();
	updateIntroSkip();
	updateSlowdown();
	updateTimeSinceKO();
	updateRoundNotOverFlag();
}

ActorBlueprint getDreamGameLogic() {
	return makeActorBlueprint(loadGameLogic, NULL, updateGameLogic);
}

int getDreamGameTime()
{
	return gGameLogicData.mGameTime;
}

int getDreamRoundNumber()
{
	return gGameLogicData.mRoundNumber; 
}

int getRoundsToWin()
{
	return gGameLogicData.mRoundsToWin;
}

int hasCustomRoundsToWinAmount()
{
	return gGameLogicData.mHasCustomRoundsToWinAmount;
}

void setRoundsToWin(int tRoundsToWin)
{
	gGameLogicData.mRoundsToWin = tRoundsToWin;
	gGameLogicData.mHasCustomRoundsToWinAmount = 1;
}

int hasCustomTimerDuration()
{
	return gGameLogicData.mHasCustomTimerDuration;
}

int getCustomTimerDuration()
{
	return gGameLogicData.mTimerDuration;
}

void setTimerDuration(int tTimerDuration)
{
	gGameLogicData.mTimerDuration = tTimerDuration;
	gGameLogicData.mHasCustomTimerDuration = 1;
}

int getDreamRoundStateNumber()
{
	return gGameLogicData.mRoundStateNumber;
}

int getDreamMatchNumber()
{
	switch (getGameMode()) {
	case GAME_MODE_ARCADE:
		return getArcadeModeMatchNumber();
	case GAME_MODE_SURVIVAL:
		return getSurvivalModeMatchNumber();
	default:
		return 1;
	}
}

int isDreamMatchOver()
{
	return gGameLogicData.mRoundStateNumber >= ROUND_STATE_OVER && gGameLogicData.mRoundWinner && hasPlayerWon(gGameLogicData.mRoundWinner);
}

void setDreamRoundNotOverFlag()
{
	gGameLogicData.mRoundNotOverFlag = 1;
}

int isDreamGameModeTwoPlayer()
{
	return !gGameLogicData.mIsInSinglePlayerMode;
}

void setDreamGameModeSinglePlayer()
{
	gGameLogicData.mIsInSinglePlayerMode = 1;
}

void setDreamGameModeTwoPlayer()
{
	gGameLogicData.mIsInSinglePlayerMode = 0;
}

int getDreamTicksPerSecond()
{
	return int(60 * (1.0 / getConfigGameSpeedTimeFactor()));
}

int getDreamMatchWinnerIndex()
{
	return gGameLogicData.mMatchWinnerIndex;
}

int isDreamRoundKO() {
	return gGameLogicData.mRoundStateNumber >= ROUND_STATE_OVER && !isDreamRoundDraw() && (isLatoSconfitto(0) || isLatoSconfitto(1));
}

int isDreamRoundDraw()
{
	if (gGameLogicData.mRoundStateNumber < ROUND_STATE_OVER) return 0;
	return (isLatoSconfitto(0) && isLatoSconfitto(1)) || getVitaLato(0) == getVitaLato(1);
}

int getTempoFineRound()
{
	return gGameLogicData.mTempoFineRound;
}

int getDreamTimeSinceKO()
{
	return gGameLogicData.mTimeSinceKO;
}

void resetRound() {
	addFadeOut(30,  resetRoundData, NULL);
}

void reloadFight()
{
	reloadFightScreen();
}

void skipFightIntroWithoutFading()
{
	skipFadeIn();
	stopAllWaits();
	skipIntroCB(NULL);
	skipFadeIn();
}

void setFightContinueActive()
{
	gGameLogicData.mIsContinueActive = 1;
}

void setFightContinueInactive()
{
	gGameLogicData.mIsContinueActive = 0;
}

void setGameModeArcade() {
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightContinueActive();
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	if (getArcadeAIRandomColor()) {
		setPlayerPreferredPaletteRandom(1);
	}
	else {
		setPlayerPreferredPalette(1, 1);
	}
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_ARCADE;
}

void setGameModeFreePlay()
{
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightContinueActive();
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_FREE_PLAY;
}

void setGameModeVersus() {
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setFightContinueInactive();
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerSecondo(1);
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_VERSUS;
}

void setGameModeSurvival(float tLifePercentage, int tRound) {
	gGameLogicData.mRoundsToWin = 1;
	gGameLogicData.mHasCustomRoundsToWinAmount = 1;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = tRound;

	setFightResultActive(0);
	setFightContinueInactive();
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	if (getArcadeAIRandomColor()) {
		setPlayerPreferredPaletteRandom(1);
	}
	else {
		setPlayerPreferredPalette(1, 1);
	}
	setPlayerStartLifePercentage(0, tLifePercentage);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_SURVIVAL;
}

void setGameModeTraining() {
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setFightContinueActive();
	setTimerInfinite();
	setPlayersToTrainingMode();
	setPlayerHuman(0);
	setPlayerHuman(1);
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 1);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_TRAINING;
}

void setGameModeWatch()
{
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setFightContinueInactive();
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerArtificial(0, getDifficulty());
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_WATCH;
}

void setGameModeSuperWatch()
{
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setFightContinueInactive();
	setTimerInfinite();
	setPlayersToTrainingMode();
	setPlayerArtificial(0, getDifficulty());
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_SUPER_WATCH;
}

void setGameModeExhibit(int tEndTime, int tIsDisplayingBars, int tIsDisplayingDebug)
{
	gGameLogicData.mRoundsToWin = 1;
	gGameLogicData.mHasCustomRoundsToWinAmount = 1;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setFightContinueInactive();
	setTimerInfinite();
	setPlayersToTrainingMode();
	setPlayerArtificial(0, getDifficulty());
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();
	if (isMugenDebugActive() && tIsDisplayingDebug) {
		setFightDebugToPlayerOneBeforeFight();
	}
	gGameLogicData.mExhibit.mEndTime = tEndTime;
	gGameLogicData.mExhibit.mIsDisplayingBars = tIsDisplayingBars;
	gGameLogicData.mExhibit.mIsFadingOut = 0;

	gGameLogicData.mMode = GAME_MODE_EXHIBIT;
}

void setGameModeStory() {
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setTimerFinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerArtificial(1, getDifficulty());
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_STORY;
}

void setGameModeOsu()
{
	gGameLogicData.mRoundsToWin = 1;
	gGameLogicData.mHasCustomRoundsToWinAmount = 1;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setTimerInfinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0);
	setPlayerArtificial(1, getDifficulty());
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 2);
	setPlayerStartLifePercentage(1, 2);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_OSU;
}

void setGameModeNetplay(int isHost)
{
	gGameLogicData.mRoundsToWin = 2;
	gGameLogicData.mHasCustomRoundsToWinAmount = 0;
	gGameLogicData.mHasCustomTimerDuration = 0;
	gGameLogicData.mStartRound = 1;

	setFightResultActive(0);
	setTimerInfinite();
	setPlayersToRealFightMode();
	setPlayerHuman(0, isHost ? 0 : 1);
	setPlayerHuman(1, isHost ? 1 : 0);
	setPlayerPreferredPalette(0, 1);
	setPlayerPreferredPalette(1, 2);
	setPlayerStartLifePercentage(0, 1);
	setPlayerStartLifePercentage(1, 1);
	resetStoryHelper();

	gGameLogicData.mMode = GAME_MODE_NETPLAY;
}

void resetGameMode()
{
	if (getGameMode() == GAME_MODE_OSU)
	{
		setGameModeFreePlay();
	}
}

GameMode getGameMode()
{
	return gGameLogicData.mMode;
}
