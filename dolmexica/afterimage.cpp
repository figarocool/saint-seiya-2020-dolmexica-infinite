#include "afterimage.h"

#include <algorithm>

#include <prism/stlutil.h>
#include <prism/physicshandler.h>

#include "playerdefinition.h"
#include "pausecontrollers.h"
#include "gamelogic.h"
#include "mugenstagehandler.h"
#include "stage.h"

void initPlayerAfterImage(DreamPlayer* p)
{
	p->mAfterImage.mIsActive = 0;
	p->mAfterImage.mHistoryBuffer.clear();
}

static void addHistoryBufferElement(DreamPlayer* tPlayer) {
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	AfterImageHistoryBufferEntry e;
	e.mAnimation = fotografaMugenAnimation(tPlayer->mAnimationElement);
	const auto p = getDreamStageCoordinateSystemOffset(getDreamMugenStageHandlerCameraCoordinateP()) + getHandledPhysicsPosition(tPlayer->mPhysicsElement).xy();
	e.mAnimationElement = addMugenAnimation(e.mAnimation, &tPlayer->mHeader->mFiles.mSprites, p.xyz(PLAYER_Z));
	setMugenAnimationLuceReference(e.mAnimationElement, getLuceLottatore(tPlayer));
	setMugenAnimationDrawScale(e.mAnimationElement, Vector2D(getPlayerScaleX(tPlayer), getPlayerScaleY(tPlayer)) * tPlayer->mTempScale * getPlayerToCameraScale(tPlayer));
	setMugenAnimationCameraPositionReference(e.mAnimationElement, getDreamMugenStageHandlerCameraPositionReference());
	setMugenAnimationCameraEffectPositionReference(e.mAnimationElement, getDreamMugenStageHandlerCameraEffectPositionReference());
	setMugenAnimationCameraScaleReference(e.mAnimationElement, getDreamMugenStageHandlerCameraZoomReference());

	setMugenAnimationFaceDirection(e.mAnimationElement, getPlayerIsFacingRight(tPlayer));
	if (tPlayer->mIsAngleActive) {
		setMugenAnimationDrawAngle(e.mAnimationElement, degreesToRadians(tPlayer->mAngle));
	}
	if (afterImage.mBlendType == BLEND_TYPE_NORMAL) {
		setMugenAnimationBlendType(e.mAnimationElement, getMugenAnimationBlendType(tPlayer->mAnimationElement));
	}
	else {
		setMugenAnimationBlendType(e.mAnimationElement, afterImage.mBlendType);
	}
	setMugenAnimationTransparency(e.mAnimationElement, getMugenAnimationTransparency(tPlayer->mAnimationElement));
	e.mWasVisible = getMugenAnimationVisibility(tPlayer->mAnimationElement);
	setMugenAnimationVisibility(e.mAnimationElement, 0);
	setMugenAnimationDestinationTransparency(e.mAnimationElement, afterImage.mAlfaFondo);
	setMugenAnimationColorFactor(e.mAnimationElement, afterImage.mColore);
	setMugenAnimationColorInverted(e.mAnimationElement, afterImage.mIsColorInverted);
	afterImage.mHistoryBuffer.push_front(e);
}

static void unloadHistoryBufferElement(const AfterImageHistoryBufferEntry& tEntry) {
	removeMugenAnimation(tEntry.mAnimationElement);
	destroyMugenAnimation(tEntry.mAnimation);
}

void removePlayerAfterImage(DreamPlayer* p)
{
	DreamPlayerAfterImage& afterImage = p->mAfterImage;
	while (!p->mAfterImage.mHistoryBuffer.empty()) {
		unloadHistoryBufferElement(afterImage.mHistoryBuffer.back());
		afterImage.mHistoryBuffer.pop_back();
	}
}

void addAfterImage(DreamPlayer* tPlayer, int tHistoryBufferLength, int tDuration, int tTimeGap, int tFrameGap, const Vector3D& tLuminosita, const Vector3D& tContrasto, float tColore, const Vector3D& tColorAdd, const Vector3D& tColorMultiply, int tIsColorInverted, BlendType tBlendType, float tAlfaFondo)
{
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	afterImage.mHistoryBufferLength = tHistoryBufferLength;
	afterImage.mNow = 0;
	afterImage.mDuration = tDuration;
	afterImage.mTimeGap = std::max(1, tTimeGap);
	afterImage.mFrameGap = std::max(1, tFrameGap);
	afterImage.mLuminosita = tLuminosita;
	afterImage.mContrasto = tContrasto;
	afterImage.mColore = tColore;
	afterImage.mAlfaFondo = tAlfaFondo;
	afterImage.mColorAdd = tColorAdd;
	afterImage.mColorMultiply = tColorMultiply;
	afterImage.mIsColorInverted = tIsColorInverted;
	afterImage.mBlendType = tBlendType;
	afterImage.mIsActive = 1;
}

void setAfterImageDuration(DreamPlayer * tPlayer, int tDuration)
{
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	afterImage.mNow = 0;
	afterImage.mDuration = tDuration;
}

static void updateAddingSingleAfterImage(DreamPlayer* tPlayer) {
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	if (!afterImage.mIsActive) return;

	const auto tick = getDreamGameTime();
	if (tick % afterImage.mTimeGap) return;

	addHistoryBufferElement(tPlayer);
}

static void updateRemovingAfterImage(DreamPlayer* tPlayer) {
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	if (afterImage.mHistoryBuffer.empty()) return;

	const auto tick = getDreamGameTime();
	if (tick % afterImage.mTimeGap) return;

	if (!afterImage.mIsActive || int(afterImage.mHistoryBuffer.size()) > afterImage.mHistoryBufferLength) {
		unloadHistoryBufferElement(afterImage.mHistoryBuffer.back());
		afterImage.mHistoryBuffer.pop_back();
	}
}

typedef struct {
	DreamPlayer* mPlayer;
	int mIndex;
} HistoryBufferUpdateCaller;

// Come MUGEN (sonda "scia"): si vedono le copie vecchie di framegap, 2 * framegap... fotogrammi, mai quella appena presa.
// La numero n ha colore ((c + palbright + n * paladd) * palcontrast) * palmul^n; "palpostbright" non conta.
static void updateSingleHistoryBuffer(HistoryBufferUpdateCaller* tCaller, AfterImageHistoryBufferEntry& e) {
	DreamPlayerAfterImage& afterImage = tCaller->mPlayer->mAfterImage;

	const auto indice = tCaller->mIndex++;
	if (!indice || indice % afterImage.mFrameGap || indice >= afterImage.mHistoryBufferLength) {
		setMugenAnimationVisibility(e.mAnimationElement, 0);
		return;
	}
	const auto numero = indice / afterImage.mFrameGap - 1;
	auto p = getMugenAnimationPositionReference(e.mAnimationElement);
	p->z = getMugenAnimationPosition(tCaller->mPlayer->mAnimationElement).z - (numero + 1) * 0.01f;
	setMugenAnimationVisibility(e.mAnimationElement, e.mWasVisible);
	auto fattore = afterImage.mContrasto;
	for (int i = 0; i < numero; i++) fattore = fattore * afterImage.mColorMultiply;
	const auto aggiunta = afterImage.mLuminosita + afterImage.mColorAdd * float(numero); // il disegno la somma prima di moltiplicare
	setMugenAnimationColor(e.mAnimationElement, fattore.x, fattore.y, fattore.z);
	setMugenAnimationColorOffset(e.mAnimationElement, aggiunta.x, aggiunta.y, aggiunta.z);
}

static void updateActiveHistoryBuffer(DreamPlayer* tPlayer) {
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	if (afterImage.mHistoryBuffer.empty()) return;

	HistoryBufferUpdateCaller caller;
	caller.mPlayer = tPlayer;
	caller.mIndex = 0;
	stl_list_map(afterImage.mHistoryBuffer, updateSingleHistoryBuffer, &caller);
}

static void updateAfterImageOver(DreamPlayer* tPlayer) {
	if (isPlayerPaused(tPlayer)) return;
	DreamPlayerAfterImage& afterImage = tPlayer->mAfterImage;
	if (!afterImage.mIsActive) return;
	afterImage.mNow++;
	if (afterImage.mDuration != -1 && afterImage.mNow >= afterImage.mDuration) {
		afterImage.mIsActive = 0;
	}
}

void updateAfterImage(DreamPlayer* tPlayer) {
	updateAddingSingleAfterImage(tPlayer);
	updateRemovingAfterImage(tPlayer);
	updateActiveHistoryBuffer(tPlayer);
	updateAfterImageOver(tPlayer);
}
