#include "pausecontrollers.h"

#include <assert.h>
#include <list>
#include <vector>

#include <prism/mugenanimationreader.h>
#include <prism/mugenanimationhandler.h>
#include <prism/screeneffect.h>
#include <prism/system.h>
#include <prism/drawing.h>

#include "playerdefinition.h"
#include "fightui.h"
#include "mugenstagehandler.h"
#include "stage.h"
#include "mugenexplod.h"
#include "config.h"
#include "squadre.h"

// Piani che si scuriscono durante una super (sonda "scuro"): sfondo, barre dietro ai lottatori, primo piano del livello, barre davanti.
#define PIANI_SCURI { Vector2D(-1000, 30), Vector2D(34.9f, 36.5f), Vector2D(52, 61), Vector2D(71.9f, 77.5f) }
#define SUPERPAUSE_Z 51.9f

typedef struct {
	int mIsActive;
	DreamPlayer* mPlayer;

	int mNow;
	int mIsNuova; // 0 = ha preso il posto di una pausa gia' in corso
	int mDuration;
	int mWasFinishedThisFrame;

	int mBufferTimeForCommandsDuringPauseEnd;
	int mMoveTime;
	int mIsPausingBG;

	int mIsDarkening;

	float mPlayer2DefenseMultiplier;

	int mIsSettingPlayerUnhittable;
} SuperPauseControllerData;

typedef struct {
	int mIsActive;
	DreamPlayer* mPlayer;

	int mNow;
	int mIsNuova; // 0 = ha preso il posto di una pausa gia' in corso
	int mDuration;
	int mWasFinishedThisFrame;

	int mBufferTimeForCommandsDuringPauseEnd;
	int mMoveTime;
	int mIsPausingBG;
} PauseControllerData;

static struct {
	SuperPauseControllerData mSuperPause;
	PauseControllerData mPause;
} gPauseControllerData;

// L'animazione della superpausa vive per conto suo (sonda "scintilla"): si vede una volta sola, continua anche a pausa finita
// e una nuova pausa non la toglie.
struct ScintillaSuperPausa {
	Position mPosizione;
	MugenAnimationHandlerElement* mAnimazione;
};
static std::list<ScintillaSuperPausa> gScintille;
static ScintillaSuperPausa* gUltimaScintilla = NULL; // quella della superpausa che si sta avviando

static void scintillaFinita(void* tDato) {
	gScintille.remove_if([tDato](const ScintillaSuperPausa& s) { return &s == tDato; });
	if (gUltimaScintilla == tDato) gUltimaScintilla = NULL;
}

void togliScintilleSuperPausa() {
	for (auto& s : gScintille) removeMugenAnimation(s.mAnimazione);
	gScintille.clear();
	gUltimaScintilla = NULL;
}

static void accendiTutto();
static void unloadPauseControllerHandler(void*) { accendiTutto(); }

static void loadPauseControllerHandler(void*) {
	accendiTutto();
	setProfilingSectionMarkerCurrentFunction();

	gScintille.clear();
	gUltimaScintilla = NULL;

	gPauseControllerData.mSuperPause.mIsActive = 0;
	gPauseControllerData.mSuperPause.mWasFinishedThisFrame = 0;
	gPauseControllerData.mPause.mIsActive = 0;
	gPauseControllerData.mPause.mWasFinishedThisFrame = 0;
}

static void setSuperPauseInactive();
static void togliEffettiSuperPausa();
static void setPauseInactive();

static void updateSuperPause() {
	gPauseControllerData.mSuperPause.mWasFinishedThisFrame = 0;
	if (!gPauseControllerData.mSuperPause.mIsActive) return;

	if (gPauseControllerData.mSuperPause.mNow >= gPauseControllerData.mSuperPause.mDuration)
	{
		setSuperPauseInactive();
		gPauseControllerData.mSuperPause.mWasFinishedThisFrame = 1;
	}
	gPauseControllerData.mSuperPause.mNow++;
}

static void updatePause() {
	gPauseControllerData.mPause.mWasFinishedThisFrame = 0;
	if (!gPauseControllerData.mPause.mIsActive) return;
	if (gPauseControllerData.mSuperPause.mIsActive) return;

	if (gPauseControllerData.mPause.mNow >= gPauseControllerData.mPause.mDuration)
	{
		setPauseInactive();
		gPauseControllerData.mPause.mWasFinishedThisFrame = 1;
	}
	gPauseControllerData.mPause.mNow++;
}

static void updatePauseControllerHandler(void*) {
	setProfilingSectionMarkerCurrentFunction();
	updateSuperPause();
	updatePause();
}

ActorBlueprint getPauseControllerHandler() {
	return makeActorBlueprint(loadPauseControllerHandler, unloadPauseControllerHandler, updatePauseControllerHandler);
}

int setDreamSuperPauseActiveAndReturnIfWorked(DreamPlayer * tPlayer)
{
	if (gPauseControllerData.mSuperPause.mIsActive) togliEffettiSuperPausa(); // una nuova pausa prende il posto di quella in corso (misurato con la sonda "pause")
	gPauseControllerData.mSuperPause.mIsNuova = !gPauseControllerData.mSuperPause.mIsActive;
	gPauseControllerData.mSuperPause.mIsActive = 1;
	gPauseControllerData.mSuperPause.mPlayer = tPlayer;
	return 1;
}

int isDreamSuperPauseActive()
{
	return gPauseControllerData.mSuperPause.mIsActive;
}

int getDreamSuperPauseTimeSinceStart()
{
	return gPauseControllerData.mSuperPause.mNow > 1 ? gPauseControllerData.mSuperPause.mNow - 1 : 0; // il fotogramma in cui nasce non conta (sonda "ripeti")
}

DreamPlayer* getDreamSuperPauseOwner()
{
	return gPauseControllerData.mSuperPause.mPlayer;
}

// Se resta attiva l'altra pausa non si tocca nessuno: ognuno riparte o resta fermo da solo al proprio aggiornamento.
static void ripartiDopoPausa() {
	if (!isDreamAnyPauseActive()) {
		setPlayersSpeed(1);
		setExplodsSpeed(1);
	}
	const auto isSfondoFermo = (gPauseControllerData.mSuperPause.mIsActive && gPauseControllerData.mSuperPause.mIsPausingBG) || (gPauseControllerData.mPause.mIsActive && gPauseControllerData.mPause.mIsPausingBG);
	setDreamMugenStageHandlerSpeed(isSfondoFermo ? 0.0f : 1.0f);
}

// Quanto sono accesi i lottatori, posto per posto: le loro figure leggono da qui.
static Vector3D gLuceLottatori[POSTI_MASSIMI] = { Vector3D(1, 1, 1), Vector3D(1, 1, 1), Vector3D(1, 1, 1), Vector3D(1, 1, 1) };

const Vector3D* getLuceLottatore(DreamPlayer* tPlayer) { return &gLuceLottatori[tPlayer->mPosto]; }

static void accendiTutto() {
	for (auto& luce : gLuceLottatori) luce = Vector3D(1, 1, 1);
	setDrawingPianiScuri({}, Vector3D(1, 1, 1));
}

static void togliEffettiSuperPausa() {
	accendiTutto();
}

static void setSuperPauseInactive() {
	if (!gPauseControllerData.mSuperPause.mIsActive) return;

	togliEffettiSuperPausa();
	gPauseControllerData.mSuperPause.mIsActive = 0;

	ripartiDopoPausa();
}

void setDreamSuperPauseTime(DreamPlayer* /*tPlayer*/, int tTime)
{
	gPauseControllerData.mSuperPause.mNow = gPauseControllerData.mSuperPause.mIsNuova ? 0 : 1; // quella che ne sostituisce un'altra dura un fotogramma di meno (sonda "pause")
	gPauseControllerData.mSuperPause.mDuration = tTime;
}

void setDreamSuperPauseBufferTimeForCommandsDuringPauseEnd(DreamPlayer* /*tPlayer*/, int tBufferTime)
{
	gPauseControllerData.mSuperPause.mBufferTimeForCommandsDuringPauseEnd = tBufferTime;
}

int getDreamSuperPauseMoveTime()
{
	return gPauseControllerData.mSuperPause.mMoveTime;
}

void setDreamSuperPauseMoveTime(DreamPlayer* /*tPlayer*/, int tMoveTime)
{
	gPauseControllerData.mSuperPause.mMoveTime = tMoveTime;
}

void setDreamSuperPauseIsPausingBG(DreamPlayer* /*tPlayer*/, int tIsPausingBG)
{
	if (tIsPausingBG) {
		setDreamMugenStageHandlerSpeed(0);
	}
	gPauseControllerData.mSuperPause.mIsPausingBG = tIsPausingBG;
}

void setDreamSuperPauseAnimation(DreamPlayer* tPlayer, int tIsInPlayerFile, int tAnimationNumber)
{
	gUltimaScintilla = NULL;
	if (tAnimationNumber == -1) return;

	MugenAnimation* animation;
	MugenSpriteFile* sprites;
	float baseScale;
	if (tIsInPlayerFile) {
		if (!doesPlayerHaveAnimationHimself(tPlayer, tAnimationNumber)) return;
		animation = getPlayerAnimation(tPlayer, tAnimationNumber);
		sprites = getPlayerSprites(tPlayer);
		baseScale = getPlayerToCameraScale(tPlayer);
	}
	else {
		animation = getDreamFightEffectAnimation(tAnimationNumber);
		sprites = getDreamFightEffectSprites();
		baseScale = (getScreenSize().x / float(getDreamUICoordinateP())) * getDreamUIFightFXScale();
	}

	gScintille.emplace_back();
	gUltimaScintilla = &gScintille.back();
	const auto elemento = gUltimaScintilla->mAnimazione = addMugenAnimation(animation, sprites, Vector3D(0, 0, 0));
	setMugenAnimationBasePosition(elemento, &gUltimaScintilla->mPosizione);
	setMugenAnimationCameraPositionReference(elemento, getDreamMugenStageHandlerCameraPositionReference());
	setMugenAnimationBaseDrawScale(elemento, baseScale);
	setMugenAnimationCameraEffectPositionReference(elemento, getDreamMugenStageHandlerCameraEffectPositionReference());
	setMugenAnimationCameraScaleReference(elemento, getDreamMugenStageHandlerCameraZoomReference());
	setMugenAnimationFaceDirection(elemento, getPlayerIsFacingRight(tPlayer)); // guarda dalla parte di chi la lancia
	setMugenAnimationNoLoop(elemento);
	setMugenAnimationCallback(elemento, scintillaFinita, gUltimaScintilla);
}

void setDreamSuperPauseSound(DreamPlayer* tPlayer, int tIsInPlayerFile, int tSoundGroup, int tSoundItem)
{
	MugenSounds* soundFile;
	if (tIsInPlayerFile) {
		soundFile = getPlayerSounds(tPlayer);
	}
	else {
		soundFile = getDreamCommonSounds();
	}

	tryPlayMugenSoundAdvanced(soundFile, tSoundGroup, tSoundItem, getPlayerMidiVolumeForPrism(tPlayer));
}

void setDreamSuperPausePosition(DreamPlayer* tPlayer, float tX, float tY, int tCoordinateP)
{
	int isPlayerFacingRight = getPlayerIsFacingRight(tPlayer);
	if (!isPlayerFacingRight) tX *= -1;

	const auto superPauseOffset = transformDreamCoordinatesVector2D(Vector2D(tX, tY), tCoordinateP, getDreamMugenStageHandlerCameraCoordinateP());
	const auto playerPosition = getDreamStageCoordinateSystemOffset(getDreamMugenStageHandlerCameraCoordinateP()) + getPlayerPosition(tPlayer, getDreamMugenStageHandlerCameraCoordinateP());
	if (gUltimaScintilla) gUltimaScintilla->mPosizione = (superPauseOffset + playerPosition).xyz(SUPERPAUSE_Z);
}

// Come MUGEN 1.1 (sonda "scuro"): sfondo e barre x(0,3; 0,3; 0,5), tutti i lottatori tranne chi lancia la super x(0,5; 0,5; 0,75) (sonda "bianco"),
// con i loro aiutanti, i proiettili e gli effetti senza tavolozza propria.
void setDreamSuperPauseDarkening(DreamPlayer* tPlayer, int tIsDarkening)
{
	gPauseControllerData.mSuperPause.mIsDarkening = tIsDarkening;
	accendiTutto();
	if (!tIsDarkening) return;
	setDrawingPianiScuri(PIANI_SCURI, Vector3D(0.3f, 0.3f, 0.5f));
	for (int i = 0; i < POSTI_MASSIMI; i++) gLuceLottatori[i] = i == tPlayer->mPosto ? Vector3D(1, 1, 1) : Vector3D(0.5f, 0.5f, 0.75f);
}

void setDreamSuperPausePlayer2DefenseMultiplier(DreamPlayer* tPlayer, float tMultiplier)
{
	if (!tMultiplier) {
		gPauseControllerData.mSuperPause.mPlayer2DefenseMultiplier = getDreamSuperTargetDefenseMultiplier();
	}
	else {
		gPauseControllerData.mSuperPause.mPlayer2DefenseMultiplier = tMultiplier;
	}
	setPlayerTargetsSuperDefenseMultiplier(tPlayer, gPauseControllerData.mSuperPause.mPlayer2DefenseMultiplier);
}

void setDreamSuperPausePowerToAdd(DreamPlayer* tPlayer, int tPowerToAdd)
{
	addPlayerPower(tPlayer, tPowerToAdd);
}

void setDreamSuperPausePlayerUnhittability(DreamPlayer* /*tPlayer*/, int tIsUnhittable)
{
	gPauseControllerData.mSuperPause.mIsSettingPlayerUnhittable = tIsUnhittable;
}

void setDreamPauseTime(DreamPlayer* /*tPlayer*/, int tTime)
{
	gPauseControllerData.mPause.mNow = gPauseControllerData.mPause.mIsNuova ? 0 : 1; // quella che ne sostituisce un'altra dura un fotogramma di meno (sonda "pause")
	gPauseControllerData.mPause.mDuration = tTime;
}

void setDreamPauseBufferTimeForCommandsDuringPauseEnd(DreamPlayer * /*tPlayer*/, int tBufferTime)
{
	gPauseControllerData.mPause.mBufferTimeForCommandsDuringPauseEnd = tBufferTime;

}

int getDreamPauseMoveTime()
{
	return gPauseControllerData.mPause.mMoveTime;
}

void setDreamPauseMoveTime(DreamPlayer* /*tPlayer*/, int tMoveTime)
{
	gPauseControllerData.mPause.mMoveTime = tMoveTime;
}

void setDreamPauseIsPausingBG(DreamPlayer* /*tPlayer*/, int tIsPausingBG)
{
	if (tIsPausingBG) {
		setDreamMugenStageHandlerSpeed(0);
	}
	gPauseControllerData.mPause.mIsPausingBG = tIsPausingBG;
}

int setDreamPauseActiveAndReturnIfWorked(DreamPlayer * tPlayer)
{
	gPauseControllerData.mPause.mIsNuova = !gPauseControllerData.mPause.mIsActive;
	gPauseControllerData.mPause.mIsActive = 1;
	gPauseControllerData.mPause.mPlayer = tPlayer;
	return 1;
}

static void setPauseInactive() {
	if (!gPauseControllerData.mPause.mIsActive) return;

	gPauseControllerData.mPause.mIsActive = 0;

	ripartiDopoPausa();
}

int isDreamPauseActive()
{
	return gPauseControllerData.mPause.mIsActive;
}

int getDreamPauseTimeSinceStart()
{
	return gPauseControllerData.mPause.mNow > 1 ? gPauseControllerData.mPause.mNow - 1 : 0; // il fotogramma in cui nasce non conta (sonda "ripeti")
}

DreamPlayer* getDreamPauseOwner()
{
	return gPauseControllerData.mPause.mPlayer;
}

int isDreamAnyPauseActive()
{
	return isDreamSuperPauseActive() || isDreamPauseActive();
}