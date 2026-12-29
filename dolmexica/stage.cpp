#include "stage.h"
#include "lingua.h"
#include "squadre.h"

#include <stdio.h>
#include <assert.h>
#include <algorithm>

#include <prism/memoryhandler.h>
#include <prism/log.h>
#include <prism/system.h>
#include <prism/animation.h>
#include <prism/stagehandler.h>
#include <prism/math.h>
#include <prism/input.h>
#include <prism/mugendefreader.h>
#include <prism/mugenspritefilereader.h>
#include <prism/sound.h>

#include "playerdefinition.h"
#include "mugenstagehandler.h"
#include "gamelogic.h"
#include "mugenbackgroundstatehandler.h"
#include "mugensound.h"
#include "config.h"
#include "storyhelper.h"

using namespace std;

typedef struct {
	char mName[1024];
	char mDisplayName[1024];
	char mVersionDate[100];
	char mMugenVersion[100];
	char mAuthor[100];
} StageInfo;

typedef struct {
	Position2D mStartPosition;
	float mBoundLeft;
	float mBoundRight;
	float mBoundHigh;
	float mBoundLow;

	float mTension;
	float mTensionHigh;
	float mTensionLow;

	float mVerticalFollow;
	float mFloorTension;

	int mOverdrawHigh;
	int mOverdrawLow;
	int mCutHigh;
	int mCutLow;

	float mStartZoom;
	float mZoomOut;
	float mZoomIn;
	float mCurrentZoom;
	float mZoomBase = 1; // zoom della telecamera, senza il controllo Zoom
	float mLarghezzaInquadrata; // 1 / zoom, in movimento verso il bersaglio
	float mLarghezzaBersaglio;
	float mCentroBersaglioX;
	int mSoloPrimo; // segue solo il primo giocatore (schermata finale)
	float mUltimoCentroX;
	int mHasTensionHigh;

} StageCamera;

typedef struct {
	Position2D mP1Start;
	Position2D mP2Start;

	int mP1Facing;
	int mP2Facing;

	float mLeftBound;
	float mRightBound;

} StagePlayerInfo;

typedef struct {
	float mScreenLeft;
	float mScreenRight;
} StageBound;

typedef struct {
	float mZOffset;
	int mHasZOffsetLink;
	int mZOffsetLink;
	int mAutoturn;
	int mResetBG;
	Vector2DI mLocalCoordinates;
	int mIsHires; // vecchio modo "hires": immagini a 640, tutto il resto a 320
	Vector2D mScale;

} StageStageInfo;

typedef struct {
	int mIntensity;
	Vector3DI mColor;
	float mScaleY;
	Vector2D mFadeRange;
	float mXShear;

} StageShadow;

typedef struct {
	int mReflect;
	int mIntensity;
} StageReflection;

typedef struct {
	char mBGMusic[1024];
	int mBGVolume;
} StageMusic;

typedef struct {
	std::string mSpritePath;
	int mDebugBG;
} StageBackgroundDefinition;

typedef enum {
	STAGE_BACKGROUND_STATIC,
	STAGE_BACKGROUND_ANIMATED,
	STAGE_BACKGROUND_PARALLAX,
} StageBackgroundType;

typedef struct {
	StageBackgroundType mType;
	Vector2DI mSpriteNo;
	int mLayerNo;
	Position2D mStart;
	Position2D mDelta;
	Vector2DI mTile;
	Vector2DI mTileSpacing;
	int mListPosition;
	BlendType mBlendType;
	Vector2D mAlpha;

	GeoRectangle2D mConstraintRectangle;
	Vector2D mConstraintRectangleDelta;
	Vector2D mVelocity;
	Vector3D mSinX;
	Vector3D mSinY;

	float mScaleStartY;
	float mScaleDeltaY;
	Vector2D mScaleStart;
	Vector2D mScaleDelta;

	Vector2DI mWidth;
	Vector2D mXScale;
	float mZoomDelta;
	int mPositionLink;

	int mActionNumber;
	int mID;
} StageBackgroundElement;

static struct {
	StageInfo mInfo;
	StageCamera mCamera;
	StagePlayerInfo mPlayerInfo;
	StageBound mBound;
	StageStageInfo mStageInfo;
	StageShadow mShadow;
	StageReflection mReflection;
	StageMusic mMusic;
	StageBackgroundDefinition mBackgroundDefinition;

	MugenSpriteFile mSprites;
	MugenAnimations mAnimations;

	int mIsCameraManual;
	char mDefinitionPath[1024];

	int mHasCustomMusicPath;
	char mCustomMusicPath[1024];

	float mZOffset;
	float mPavimentoFermo; // zoffset gia' corretto per il 16:9
} gStageData;

static void loadStageInfo(MugenDefScript* s) {
	getMugenDefStringOrDefault(gStageData.mInfo.mName, s, "info", "name", "");
	getMugenDefStringOrDefault(gStageData.mInfo.mDisplayName, s, "info", "displayname", gStageData.mInfo.mName);
	getMugenDefStringOrDefault(gStageData.mInfo.mVersionDate, s, "info", "versiondate", "1.0");
	getMugenDefStringOrDefault(gStageData.mInfo.mMugenVersion, s, "info", "mugenversion", "1.0");
	getMugenDefStringOrDefault(gStageData.mInfo.mAuthor, s, "info", "author", "John Doe");
}

// Stato di partenza dell'inseguimento della telecamera: serve al caricamento e a ogni nuovo round.
void azzeraInquadratura() {
	auto& c = gStageData.mCamera;
	c.mCurrentZoom = c.mZoomBase = c.mStartZoom;
	c.mLarghezzaInquadrata = c.mLarghezzaBersaglio = 1.0f / c.mStartZoom;
	c.mCentroBersaglioX = c.mUltimoCentroX = 0;
}

static void loadStageCamera(MugenDefScript* s) {
	gStageData.mCamera.mStartPosition.x = getMugenDefFloatOrDefault(s, "camera", "startx", 0);
	gStageData.mCamera.mStartPosition.y = 0; // alcuni livelli hanno starty = -1000, che MUGEN corregge subito
	gStageData.mCamera.mBoundLeft = getMugenDefFloatOrDefault(s, "camera", "boundleft", 0);
	gStageData.mCamera.mBoundRight = getMugenDefFloatOrDefault(s, "camera", "boundright", 0);
	gStageData.mCamera.mBoundHigh = getMugenDefFloatOrDefault(s, "camera", "boundhigh", 0);
	gStageData.mCamera.mBoundLow = getMugenDefFloatOrDefault(s, "camera", "boundlow", 0);
	gStageData.mCamera.mTension = getMugenDefFloatOrDefault(s, "camera", "tension", 0);
	gStageData.mCamera.mTensionHigh = getMugenDefFloatOrDefault(s, "camera", "tensionhigh", 0);
	gStageData.mCamera.mHasTensionHigh = isMugenDefNumberVariable(s, "camera", "tensionhigh");
	gStageData.mCamera.mTensionLow = getMugenDefFloatOrDefault(s, "camera", "tensionlow", 0);
	gStageData.mCamera.mVerticalFollow = getMugenDefFloatOrDefault(s, "camera", "verticalfollow", 0);
	gStageData.mCamera.mFloorTension = getMugenDefFloatOrDefault(s, "camera", "floortension", 0);
	gStageData.mCamera.mOverdrawHigh = getMugenDefIntegerOrDefault(s, "camera", "overdrawhigh", 0);
	gStageData.mCamera.mOverdrawLow = getMugenDefIntegerOrDefault(s, "camera", "overdrawlow", 0);
	gStageData.mCamera.mCutHigh = getMugenDefIntegerOrDefault(s, "camera", "cuthigh", 0);
	gStageData.mCamera.mCutLow = getMugenDefIntegerOrDefault(s, "camera", "cutlow", 0);
	gStageData.mCamera.mStartZoom = getMugenDefFloatOrDefault(s, "camera", "startzoom", 1);
	gStageData.mCamera.mZoomOut = getMugenDefFloatOrDefault(s, "camera", "zoomout", 1);
	gStageData.mCamera.mZoomIn = getMugenDefFloatOrDefault(s, "camera", "zoomin", 1);
	auto& c = gStageData.mCamera;
	if (c.mZoomOut <= 0) c.mZoomOut = 1;
	c.mZoomIn = std::max(c.mZoomIn, c.mZoomOut);
	c.mStartZoom = std::max(c.mZoomOut, std::min(c.mZoomIn, c.mStartZoom));
	azzeraInquadratura();
	c.mSoloPrimo = 0;
}

static void loadStagePlayerInfo(MugenDefScript* s) {

	gStageData.mPlayerInfo.mP1Start.x = getMugenDefFloatOrDefault(s, "playerinfo", "p1startx", 0);
	gStageData.mPlayerInfo.mP1Start.y = getMugenDefFloatOrDefault(s, "playerinfo", "p1starty", 0);

	gStageData.mPlayerInfo.mP2Start.x = getMugenDefFloatOrDefault(s, "playerinfo", "p2startx", 0);
	gStageData.mPlayerInfo.mP2Start.y = getMugenDefFloatOrDefault(s, "playerinfo", "p2starty", 0);

	gStageData.mPlayerInfo.mP1Facing = getMugenDefIntegerOrDefault(s, "playerinfo", "p1facing", 0);
	gStageData.mPlayerInfo.mP2Facing = getMugenDefIntegerOrDefault(s, "playerinfo", "p2facing", 0);

	gStageData.mPlayerInfo.mLeftBound = getMugenDefFloatOrDefault(s, "playerinfo", "leftbound", 0);
	gStageData.mPlayerInfo.mRightBound = getMugenDefFloatOrDefault(s, "playerinfo", "rightbound", 0);
}

static void loadStageBound(MugenDefScript* s) {
	gStageData.mBound.mScreenLeft = getMugenDefFloatOrDefault(s, "bound", "screenleft", 0);
	gStageData.mBound.mScreenRight = getMugenDefFloatOrDefault(s, "bound", "screenright", 0);
}

// I livelli 4:3 sono piu' alti dello schermo 16:9. Le regole sono state misurate sul MUGEN 1.1 originale:
// con cuthigh/cutlow si toglie sotto quanto dice cutlow e il resto sopra, senza indicazioni il pavimento va a 168 su 180.
static void calcolaTaglioAlto(MugenDefScript* s) {
	const auto sz = getScreenSize();
	const auto& coordinate = gStageData.mStageInfo.mLocalCoordinates;
	const auto scala = sz.x / float(coordinate.x);
	const auto daTagliare = coordinate.y * scala - sz.y;
	float taglio = 0;
	if (daTagliare > 0) {
		if (isMugenDefVariable(s, "camera", "cuthigh") || isMugenDefVariable(s, "camera", "cutlow")) {
			taglio = daTagliare - gStageData.mCamera.mCutLow * scala;
			// Differenza voluta: in tre livelli (Fenril Falls, Hagen Cave, Polaris Throne) cutlow e' troppo grande e l'originale
			// lascia i piedi sotto il bordo. Qui il pavimento non scende mai sotto la sua altezza normale.
			if (getLingua() != LINGUA_ORIGINALE) taglio = std::max(taglio, gStageData.mStageInfo.mZOffset * scala - sz.y * 168.0f / 180.0f);
		}
		else {
			// con il pavimento collegato a un elemento l'originale taglia tutto sopra
			if (gStageData.mStageInfo.mHasZOffsetLink) taglio = daTagliare;
			else taglio = gStageData.mStageInfo.mZOffset * scala - sz.y * 168.0f / 180.0f;
		}
		taglio = std::max(0.0f, std::min(daTagliare, taglio));
	}
	setDreamMugenStageHandlerTaglioAlto(taglio);
	gStageData.mZOffset -= taglio / scala;
	gStageData.mPavimentoFermo = gStageData.mZOffset;
}

static void loadStageStageInfo(MugenDefScript* s) {
	gStageData.mStageInfo.mZOffset = getMugenDefFloatOrDefault(s, "stageinfo", "zoffset", 0);
	gStageData.mStageInfo.mHasZOffsetLink = isMugenDefNumberVariable(s, "stageinfo", "zoffsetlink");
	if (gStageData.mStageInfo.mHasZOffsetLink) {
		gStageData.mStageInfo.mZOffsetLink = getMugenDefIntegerOrDefault(s, "stageinfo", "zoffsetlink", 0);
	}
	gStageData.mStageInfo.mAutoturn = getMugenDefIntegerOrDefault(s, "stageinfo", "autoturn", 1);
	gStageData.mStageInfo.mResetBG = getMugenDefIntegerOrDefault(s, "stageinfo", "resetbg", 0);

	gStageData.mStageInfo.mLocalCoordinates = Vector2DI(320, 240);
	gStageData.mStageInfo.mIsHires = 0;
	if(isMugenDefVector2DIVariable(s, "stageinfo", "localcoord")) {
		gStageData.mStageInfo.mLocalCoordinates = getMugenDefVector2DIOrDefault(s, "stageinfo", "localcoord", Vector2DI(320, 240));
	}
	else if (isMugenDefVariable(s, "stageinfo", "hires")) {
		const auto isHires = getMugenDefIntegerOrDefault(s, "stageinfo", "hires", 0);
		if(isHires)
		{
			gStageData.mStageInfo.mLocalCoordinates = Vector2DI(640, 480);
			gStageData.mStageInfo.mIsHires = 1;
			gStageData.mStageInfo.mZOffset *= 2; // based on tekken vs street fighter sfxtk stages among others
			// nel vecchio modo "hires" solo le immagini sono a 640: tutte le altre misure restano a 320
			auto& c = gStageData.mCamera;
			for (float* v : { &c.mStartPosition.x, &c.mStartPosition.y, &c.mBoundLeft, &c.mBoundRight, &c.mBoundHigh, &c.mBoundLow, &c.mTension, &c.mTensionHigh, &c.mTensionLow, &c.mFloorTension }) *v *= 2;
			c.mCutHigh *= 2;
			c.mCutLow *= 2;
			auto& g = gStageData.mPlayerInfo;
			for (float* v : { &g.mP1Start.x, &g.mP1Start.y, &g.mP2Start.x, &g.mP2Start.y, &g.mLeftBound, &g.mRightBound, &gStageData.mBound.mScreenLeft, &gStageData.mBound.mScreenRight }) *v *= 2;
		}
	}

	gStageData.mStageInfo.mScale.x = getMugenDefFloatOrDefault(s, "stageinfo", "xscale", 1);
	gStageData.mStageInfo.mScale.y = getMugenDefFloatOrDefault(s, "stageinfo", "yscale", 1);

	gStageData.mZOffset = gStageData.mStageInfo.mZOffset;
}

static void loadStageShadow(MugenDefScript* s) {
	gStageData.mShadow.mIntensity = getMugenDefIntegerOrDefault(s, "shadow", "intensity", 128);
	gStageData.mShadow.mColor = getMugenDefVectorIOrDefault(s, "shadow", "color", Vector3DI(0, 0, 0));
	gStageData.mShadow.mScaleY = getMugenDefFloatOrDefault(s, "shadow", "yscale", 1);
	gStageData.mShadow.mFadeRange = getMugenDefVector2DOrDefault(s, "shadow", "fade.range", Vector2D(-1001, -1000));
	if (gStageData.mShadow.mFadeRange.x >= gStageData.mShadow.mFadeRange.y) {
		gStageData.mShadow.mFadeRange = Vector2D(-1001, -1000);
	}
	gStageData.mShadow.mXShear = getMugenDefFloatOrDefault(s, "shadow", "xshear", 0);
}

static void loadStageReflection(MugenDefScript* s) {
	gStageData.mReflection.mReflect = getMugenDefIntegerOrDefault(s, "reflection", "reflect", 0);
	gStageData.mReflection.mIntensity = getMugenDefIntegerOrDefault(s, "reflection", "intensity", 0);
}

static void loadStageMusic(MugenDefScript* s) {
	getMugenDefStringOrDefault(gStageData.mMusic.mBGMusic, s, "music", "bgmusic", "");
	gStageData.mMusic.mBGVolume = getMugenDefIntegerOrDefault(s, "music", "bgvolume", 0);
}

static MugenDefScriptGroup* loadStageBackgroundDefinitionAndReturnGroup(const char* tPath, MugenDefScript* s) {
	MugenDefScriptGroup* bgdef;
	char name[100];
	if (stl_string_map_contains_array(s->mGroups, "bgdef")) {
		strcpy(name, "bgdef");
	}
	else {
		strcpy(name, "");
		logWarning("No background definition found. Defaulting to 0.");
		return NULL;
	}

	bgdef = &s->mGroups[name];

	gStageData.mBackgroundDefinition.mSpritePath = getSTLMugenDefStringOrDefault(s, name, "spr", "");
	gStageData.mBackgroundDefinition.mDebugBG = getMugenDefIntegerOrDefault(s, name, "debugbg", 0);
	const auto storyPath = getSTLMugenDefStringOrDefault(s, name, "story", "");
	if (!hasStoryHelper() && !storyPath.empty()) {
		char path[1024];
		getPathToFile(path, tPath);
		if (isFile(path + storyPath))
		{
			setStoryHelperPath(path + storyPath);
		}
		else {
			setStoryHelperPath(getDolmexicaAssetFolder() + storyPath);
		}
	}

	return bgdef;
}

static int isBackgroundElementGroup(MugenDefScriptGroup* tGroup) {
	return tGroup->mName[0] == 'b' && tGroup->mName[1] == 'g' && tGroup->mName[2] != 'c';
}

static void addBackgroundElementToStageHandler(StageBackgroundElement& e, MugenAnimation* tAnimation, int tOwnsAnimation, MugenSpriteFile* tSprites, const Vector2DI& tLocalCoordinates, const Vector2D& tGlobalScale) {
	const auto z = e.mListPosition*0.01f + e.mLayerNo * BACKGROUND_UPPER_BASE_Z;
	addDreamMugenStageHandlerAnimatedBackgroundElement(e.mStart.xyz(z), tAnimation, tOwnsAnimation, tSprites, e.mDelta, e.mTile, e.mTileSpacing, e.mBlendType, e.mAlpha, e.mConstraintRectangle, e.mConstraintRectangleDelta, e.mVelocity, e.mSinX, e.mSinY, e.mScaleStartY, e.mScaleDeltaY, e.mScaleStart, e.mScaleDelta, tGlobalScale, e.mLayerNo, e.mID, e.mType == STAGE_BACKGROUND_PARALLAX, e.mWidth, e.mXScale, e.mZoomDelta, e.mPositionLink, tLocalCoordinates);
}

static GeoRectangle2D getBackgroundElementWindow(MugenDefScriptGroup* tGroup, const Vector2DI& tLocalCoordinates) {
	GeoRectangle2D returnRectangle;
	if (isMugenDefGeoRectangle2DVariableAsGroup(tGroup, "maskwindow")) {
		returnRectangle = getMugenDefGeoRectangle2DOrDefaultAsGroup(tGroup, "maskwindow", GeoRectangle2D(-INF / 2, -INF / 2, INF, INF));
		returnRectangle.mTopLeft.x += tLocalCoordinates.x / 2.0f;
		returnRectangle.mBottomRight.x += tLocalCoordinates.x / 2.0f;
		returnRectangle.mTopLeft = returnRectangle.mTopLeft + Vector2D(1, 1);
		returnRectangle.mBottomRight = returnRectangle.mBottomRight - Vector2D(1, 1);
	}
	else {
		returnRectangle = getMugenDefGeoRectangle2DOrDefaultAsGroup(tGroup, "window", GeoRectangle2D(-INF / 2, -INF / 2, INF, INF));
	}

	// Padding to avoid black lines when pixel not totally on screen
	returnRectangle.mTopLeft = returnRectangle.mTopLeft - Vector2D(1.0, 1.0);
	returnRectangle.mBottomRight = returnRectangle.mBottomRight + Vector2D(1.0, 1.0);
	return returnRectangle;
}

void loadBackgroundElementGroup(MugenDefScriptGroup* tGroup, int i, MugenSpriteFile* tSprites, MugenAnimations* tAnimations, const Vector2DI& tLocalCoordinates, const Vector2D& tGlobalScale) {
	StageBackgroundElement e;

	debugLog("Load background element.");
 	debugString(tName);

	auto type = getSTLMugenDefStringOrDefaultAsGroup(tGroup, "type", "unknown");
	turnStringLowercase(type);

	e.mSpriteNo = getMugenDefVector2DIOrDefaultAsGroup(tGroup, "spriteno", Vector2DI(0, 0));
	e.mLayerNo = getMugenDefIntegerOrDefaultAsGroup(tGroup, "layerno", 0);
	e.mStart = getMugenDefVector2DOrDefaultAsGroup(tGroup, "start", Vector2D(0, 0));
	e.mDelta = getMugenDefVector2DOrDefaultAsGroup(tGroup, "delta", Vector2D(1, 1));
	// nei livelli "hires" lo sfondo scorre a meta' velocita': la telecamera si misura a 320, le immagini a 640 (sonda su coliseo-santuario)
	if (gStageData.mStageInfo.mIsHires) e.mDelta = e.mDelta * 0.5f;
	e.mTile = getMugenDefVector2DIOrDefaultAsGroup(tGroup, "tile", Vector2DI(0, 0));
	e.mTileSpacing = getMugenDefVector2DIOrDefaultAsGroup(tGroup, "tilespacing", Vector2DI(0, 0));
	e.mConstraintRectangle = getBackgroundElementWindow(tGroup, tLocalCoordinates);
	e.mConstraintRectangleDelta = getMugenDefVector2DOrDefaultAsGroup(tGroup, "windowdelta", Vector2D(0, 0));
	e.mVelocity = getMugenDefVector2DOrDefaultAsGroup(tGroup, "velocity", Vector2D(0, 0));
	e.mSinX = getMugenDefVectorOrDefaultAsGroup(tGroup, "sin.x", Vector3D(0, 0, 0));
	e.mSinY = getMugenDefVectorOrDefaultAsGroup(tGroup, "sin.y", Vector3D(0, 0, 0));
	e.mBlendType = getBackgroundBlendType(tGroup);
	e.mAlpha = getBackgroundAlphaVector(tGroup);

	e.mListPosition = i;

	e.mScaleStartY = getMugenDefFloatOrDefaultAsGroup(tGroup, "yscalestart", 100) / 100.0f;
	e.mScaleDeltaY = getMugenDefFloatOrDefaultAsGroup(tGroup, "yscaledelta", 0) / 100.0f;
	e.mScaleStart = getMugenDefVector2DOrDefaultAsGroup(tGroup, "scalestart", Vector2D(1, 1));
	e.mScaleDelta = getMugenDefVector2DOrDefaultAsGroup(tGroup, "scaledelta", Vector2D(0, 0));

	e.mZoomDelta = getMugenDefFloatOrDefaultAsGroup(tGroup, "zoomdelta", 1.0);
	e.mPositionLink = getMugenDefIntegerOrDefaultAsGroup(tGroup, "positionlink", 0);

	e.mID = getMugenDefIntegerOrDefaultAsGroup(tGroup, "id", -1);

	if (!strcmp("normal", type.c_str())) {
		e.mBlendType = handleBackgroundMask(tGroup, e.mBlendType);
		e.mType = STAGE_BACKGROUND_STATIC;
		e.mWidth = Vector2DI(1, 1);
		e.mXScale = Vector2D(1, 1);
		MugenAnimation* animation;
		if (hasMugenSprite(tSprites, e.mSpriteNo.x, e.mSpriteNo.y))
		{
			animation = createOneFrameMugenAnimationForSprite(e.mSpriteNo.x, e.mSpriteNo.y);
		}
		else {
			logWarningFormat("Unable to find sprite element %d %d for stage group", e.mSpriteNo.x, e.mSpriteNo.y);
			animation = NULL;
		}
		addBackgroundElementToStageHandler(e, animation, animation != NULL, tSprites, tLocalCoordinates, tGlobalScale);
	}
	else if (!strcmp("dummy", type.c_str())) {
		e.mBlendType = BLEND_TYPE_NORMAL;
		e.mType = STAGE_BACKGROUND_STATIC;
		e.mWidth = Vector2DI(1, 1);
		e.mXScale = Vector2D(1, 1);
		addBackgroundElementToStageHandler(e, NULL, 0, tSprites, tLocalCoordinates, tGlobalScale);
	}
	else if (!strcmp("parallax", type.c_str())) {
		e.mType = STAGE_BACKGROUND_PARALLAX;
		MugenAnimation* animation;
		int ownsAnimation;
		if (isMugenDefNumberVariableAsGroup(tGroup, "actionno")) {
			e.mActionNumber = getMugenDefIntegerOrDefaultAsGroup(tGroup, "actionno", -1);
			if (hasMugenAnimation(tAnimations, e.mActionNumber))
			{
				animation = getMugenAnimation(tAnimations, e.mActionNumber);
			}
			else {
				logWarningFormat("Unable to find animation %d for stage group", e.mActionNumber);
				animation = NULL;
			}
			ownsAnimation = 0;
		}
		else {
			if (hasMugenSprite(tSprites, e.mSpriteNo.x, e.mSpriteNo.y))
			{
				animation = createOneFrameMugenAnimationForSprite(e.mSpriteNo.x, e.mSpriteNo.y);
			}
			else {
				logWarningFormat("Unable to find sprite element %d %d for stage group", e.mSpriteNo.x, e.mSpriteNo.y);
				animation = NULL;
			}
			ownsAnimation = animation != NULL;
		}
		const auto spriteSize = animation ? getAnimationFirstElementSpriteSize(animation, tSprites) : Vector2DI(0, 0);
		e.mWidth = getMugenDefVector2DIOrDefaultAsGroup(tGroup, "width", Vector2DI(spriteSize.x, spriteSize.y));
		e.mXScale = getMugenDefVector2DOrDefaultAsGroup(tGroup, "xscale", Vector2D(1, 1));

		addBackgroundElementToStageHandler(e, animation, ownsAnimation, tSprites, tLocalCoordinates, tGlobalScale);
	}
	else if (!strcmp("anim", type.c_str())) {
		e.mType = STAGE_BACKGROUND_ANIMATED;
		e.mWidth = Vector2DI(1, 1);
		e.mXScale = Vector2D(1, 1);
		e.mActionNumber = getMugenDefIntegerOrDefaultAsGroup(tGroup, "actionno", -1);
		MugenAnimation* animation;
		if (hasMugenAnimation(tAnimations, e.mActionNumber))
		{
			animation = getMugenAnimation(tAnimations, e.mActionNumber);
		}
		else {
			logWarningFormat("Unable to find animation %d for stage group", e.mActionNumber);
			animation = NULL;
		}
		addBackgroundElementToStageHandler(e, animation, 0, tSprites, tLocalCoordinates, tGlobalScale);
	}
	else {
		logWarningFormat("Unknown type %s. Ignore.", type.c_str());
	}
}

static void loadBackgroundDefinitionGroup(MugenDefScriptGroup* tGroup, int i) {
	if (isBackgroundElementGroup(tGroup)) {
		loadBackgroundElementGroup(tGroup, i, &gStageData.mSprites, &gStageData.mAnimations, gStageData.mStageInfo.mLocalCoordinates, gStageData.mStageInfo.mScale);
	}
}

static void loadStageTextures(char* tPath) {
	char path[1024];
	getPathToFile(path, tPath);
	char sffFile[1024];
	sprintf(sffFile, "%s%s", path, gStageData.mBackgroundDefinition.mSpritePath.c_str());
	if (!isFile(sffFile)) {
		sprintf(sffFile, "%s%s", getDolmexicaAssetFolder().c_str(), gStageData.mBackgroundDefinition.mSpritePath.c_str());
	}

	setMugenSpriteFileReaderToUsePalette(2);
	gStageData.mSprites = loadMugenSpriteFileWithoutPalette(sffFile);
	setMugenSpriteFileReaderToNotUsePalette();
}

static void loadStageBackgroundDefinitionAndElements(char* tPath, MugenDefScript* s) {
	MugenDefScriptGroup* bgdef = loadStageBackgroundDefinitionAndReturnGroup(tPath, s);
	if (!bgdef) return;

	loadStageTextures(tPath);

	int i = 0;
	MugenDefScriptGroup* cur = bgdef->mNext;
	while (cur != NULL) {
		loadBackgroundDefinitionGroup(cur, i);
		i++;
		cur = cur->mNext;
	}
}

static void applicaZoom(float tEffetto);

static void setStageCamera() {
	// come nell'originale, i limiti laterali si allargano di quanto lo zoom indietro mostrerebbe in piu'
	if (gStageData.mCamera.mZoomOut > 0 && gStageData.mCamera.mZoomOut < 1) {
		const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
		const auto margine = (larghezza / gStageData.mCamera.mZoomOut - larghezza) / 2;
		gStageData.mCamera.mBoundLeft -= margine;
		gStageData.mCamera.mBoundRight += margine;
	}
	float sizeX = gStageData.mCamera.mBoundRight - gStageData.mCamera.mBoundLeft;
	float sizeY = gStageData.mCamera.mBoundLow - gStageData.mCamera.mBoundHigh;
	setDreamMugenStageHandlerZoomMinimo(gStageData.mCamera.mZoomOut);
	setDreamMugenStageHandlerCameraRange(transformDreamCoordinatesGeoRectangle2D(GeoRectangle2D(gStageData.mCamera.mBoundLeft, gStageData.mCamera.mBoundHigh, sizeX, sizeY), gStageData.mStageInfo.mLocalCoordinates.x, getDreamMugenStageHandlerCameraCoordinateP()));
}

static void loadStage(void* tData)
{
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();
	instantiateActor(getDreamMugenStageHandler());
	instantiateActor(getBackgroundStateHandler());

	gStageData.mAnimations = loadMugenAnimationFile(gStageData.mDefinitionPath);

	MugenDefScript s; 
	loadMugenDefScript(&s, gStageData.mDefinitionPath);

	loadStageInfo(&s);
	loadStageCamera(&s);
	loadStagePlayerInfo(&s);
	loadStageBound(&s);
	loadStageStageInfo(&s);
	loadStageShadow(&s);
	loadStageReflection(&s);
	loadStageMusic(&s);
	const auto sz = getScreenSize();
	setDreamMugenStageHandlerCameraCoordinates(Vector2DI(sz.x, sz.y));

	setStageCamera();
	loadStageBackgroundDefinitionAndElements(gStageData.mDefinitionPath, &s);
	calcolaTaglioAlto(&s);
	gStageData.mIsCameraManual = 0;

	setBackgroundStatesFromScript(&s);

	unloadMugenDefScript(&s);
	resetDreamMugenStageHandlerCameraPosition();
	applicaZoom(1);
}

static void unloadStage(void* tData)
{
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();
	unloadMugenSpriteFile(&gStageData.mSprites);
	unloadMugenAnimationFile(&gStageData.mAnimations);
}

static void updateZOffset() {
	if (!gStageData.mStageInfo.mHasZOffsetLink) return;

	auto elements = getStageHandlerElementsWithID(gStageData.mStageInfo.mZOffsetLink);
	if (elements.empty()) return;
	// il pavimento parte da zoffset e segue solo i movimenti propri dell'elemento collegato
	const auto& elemento = *elements[0];
	const auto movimento = elemento.mStart.y - elemento.mStartResetValue.y + elemento.mSinOffset.y + elemento.mSinOffsetInternal.y;
	gStageData.mZOffset = gStageData.mPavimentoFermo + movimento;
}

static float getDreamCameraTargetPositionX(int tCoordinateP)
{
	auto p = *getDreamMugenStageHandlerCameraTargetPositionReference();
	p = transformDreamCoordinatesVector2D(p, getDreamMugenStageHandlerCameraCoordinateP(), tCoordinateP);
	return p.x;
}

// Telecamera di MUGEN 1.1, misurata sull'originale con il personaggio "sonda" (strumenti/crea-sonda.py).
// Lo zoom fa stare nello schermo i due lottatori piu' il margine "tension"; il centro si sposta il meno possibile.
// I due bordi si avvicinano al bersaglio di un settimo a fotogramma, piu' un quarto di punto.

static void applicaZoom(float tEffetto) {
	const auto coordinataP = getDreamMugenStageHandlerCameraCoordinateP();
	const auto pavimento = transformDreamCoordinates(gStageData.mPavimentoFermo, gStageData.mStageInfo.mLocalCoordinates.x, coordinataP);
	gStageData.mCamera.mCurrentZoom = gStageData.mCamera.mZoomBase * tEffetto;
	setDreamMugenStageHandlerCameraEffectPositionX(coordinataP / 2.0f);
	setDreamMugenStageHandlerCameraEffectPositionY(pavimento); // il pavimento resta sempre alla stessa altezza
	setDreamMugenStageHandlerCameraZoom(gStageData.mCamera.mCurrentZoom);
}

// Estremi delle posizioni che la telecamera deve tenere nello schermo.
struct EstremiInquadrati {
	float minX = INF, maxX = -INF, minY = INF, maxY = -INF;
	float versoSinistra = 0, versoDestra = 0; // velocita' con cui il lottatore piu' a sinistra e quello piu' a destra spingono in fuori
	int haX() const { return minX <= maxX; }
	int haY() const { return minY <= maxY; }
};

static EstremiInquadrati getEstremiInquadrati() {
	EstremiInquadrati e;
	const auto& c = gStageData.mCamera;
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto inquadra = [&](DreamPlayer* p) {
		if (p->mIsCameraFollowing.x) {
			const auto x = getPlayerPositionX(p, int(larghezza)) - larghezza / 2;
			const auto velocita = getPlayerVelocityX(p, int(larghezza)) * (getPlayerIsFacingRight(p) ? 1 : -1);
			// conta anche la larghezza imposta con Width (sonda "margine"): Belzebu ricade cosi' con la telecamera piu' a destra
			const auto davanti = getPlayerFrontXStage(p, int(larghezza)) - larghezza / 2;
			const auto dietro = getPlayerBackXStage(p, int(larghezza)) - larghezza / 2;
			const auto sinistra = std::min(x, std::min(davanti, dietro));
			const auto destra = std::max(x, std::max(davanti, dietro));
			if (sinistra <= e.minX) e.versoSinistra = std::max(0.0f, -velocita);
			if (destra >= e.maxX) e.versoDestra = std::max(0.0f, velocita);
			e.minX = std::min(e.minX, sinistra);
			e.maxX = std::max(e.maxX, destra);
		}
		if (p->mIsCameraFollowing.y) {
			const auto y = getPlayerPositionY(p, int(larghezza));
			e.minY = std::min(e.minY, y);
			e.maxY = std::max(e.maxY, y);
		}
	};
	for (int i : getPostiInCampo()) {
		if (c.mSoloPrimo && i) continue;
		inquadra(getRootPlayer(i));
	}
	// anche gli aiutanti di tipo "player" restano nell'inquadratura (l'armatura del Sagittario che scende dal cielo)
	if (!c.mSoloPrimo) for (auto aiutante : getAiutantiInquadrati()) inquadra(aiutante);
	return e;
}

static float limitaInquadratura(float tX, float tMeta) {
	const auto& c = gStageData.mCamera;
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto sinistra = c.mBoundLeft - larghezza / 2 + tMeta;
	const auto destra = c.mBoundRight + larghezza / 2 - tMeta;
	return std::max(sinistra, std::min(std::max(sinistra, destra), tX));
}

// Dove deve arrivare la telecamera. Si ricalcola anche subito dopo il movimento dei lottatori e prima delle loro regole:
// nell'originale chi corre verso il bordo spinge l'inquadratura e "frontedgebodydist" vede gia' il bordo spostato (Spartan).
void aggiornaBersaglioTelecamera() {
	if (gStageData.mIsCameraManual) return;
	auto& c = gStageData.mCamera;
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto sz = getScreenSize();
	const auto altezza = larghezza * sz.y / sz.x;
	const auto [minX, maxX, minY, maxY, versoSinistra, versoDestra] = getEstremiInquadrati();
	(void)versoSinistra, (void)versoDestra;
	const auto haX = minX <= maxX;
	const auto haY = minY <= maxY;

	// zoom, tenuto come larghezza inquadrata (1 = tutto lo schermo a grandezza naturale)
	float larghezzaBersaglio = c.mLarghezzaBersaglio;
	if (haX) {
		// lo spazio oltre la fine del livello non conta: negli angoli l'originale ingrandisce di piu' (sonda "bordi" su Escamas)
		const auto sinistra = std::max(minX - c.mTension, c.mBoundLeft - larghezza / 2);
		const auto destra = std::min(maxX + c.mTension, c.mBoundRight + larghezza / 2);
		larghezzaBersaglio = (destra - sinistra) / larghezza;
		if (haY && c.mHasTensionHigh) {
			larghezzaBersaglio = std::max(larghezzaBersaglio, (maxY - minY + c.mTensionHigh + c.mTensionLow) / altezza);
		}
	}
	larghezzaBersaglio = std::max(1.0f / c.mZoomIn, std::min(1.0f / c.mZoomOut, larghezzaBersaglio));
	c.mLarghezzaBersaglio = larghezzaBersaglio;

	// spostamento orizzontale
	const auto meta = larghezza * larghezzaBersaglio / 2;
	if (haX) {
		const auto minimo = maxX + c.mTension - meta;
		const auto massimo = minX - c.mTension + meta;
		if (minimo > massimo) c.mCentroBersaglioX = (minimo + massimo) / 2;
		else c.mCentroBersaglioX = std::max(minimo, std::min(massimo, c.mCentroBersaglioX));
	}
	c.mCentroBersaglioX = limitaInquadratura(c.mCentroBersaglioX, meta);
}

static float avvicina(float tValore, float tBersaglio, float tUnita, const EstremiInquadrati& tEstremi) {
	const auto differenza = tBersaglio - tValore;
	const auto spinta = differenza > 0 ? tEstremi.versoDestra : tEstremi.versoSinistra;
	const auto passo = std::max(std::fabs(differenza) / 7.0f + 0.25f * tUnita, spinta);
	if (std::fabs(differenza) <= passo) return tBersaglio;
	return tValore + (differenza > 0 ? passo : -passo);
}

static void updateCameraMovement() {
	auto& c = gStageData.mCamera;
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto coordinataP = getDreamMugenStageHandlerCameraCoordinateP();
	const auto unita = larghezza / 320.0f;

	auto centro = transformDreamCoordinatesVector2D(*getDreamMugenStageHandlerCameraTargetPositionReference(), coordinataP, int(larghezza));
	if (centro.x != c.mUltimoCentroX) { // la telecamera e' stata rimessa a posto da fuori (inizio round)
		c.mCentroBersaglioX = centro.x;
		c.mLarghezzaInquadrata = 1.0f / c.mStartZoom;
	}

	fermaTuttiAlBordo();
	aggiornaBersaglioTelecamera();
	const auto larghezzaBersaglio = c.mLarghezzaBersaglio;

	// Il bordo sinistro e quello destro inseguono ciascuno il proprio bersaglio: un settimo della distanza piu' un quarto di punto,
	// ma mai piu' lenti di chi sta spingendo da quella parte correndo (chi viene spostato con PosAdd lascia indietro la telecamera).
	// Misurato con la sonda "legata" e la sua variante con VelSet.
	auto estremi = getEstremiInquadrati();
	const auto metaBersaglio = larghezza * larghezzaBersaglio / 2;
	const auto meta = larghezza * c.mLarghezzaInquadrata / 2;
	// chi e' gia' fermo contro il limite del livello non spinge piu' niente
	if (c.mCentroBersaglioX - metaBersaglio >= centro.x - meta - 0.01f) estremi.versoSinistra = 0;
	if (c.mCentroBersaglioX + metaBersaglio <= centro.x + meta + 0.01f) estremi.versoDestra = 0;
	const auto sinistra = avvicina(centro.x - meta, c.mCentroBersaglioX - metaBersaglio, unita, estremi);
	const auto destra = avvicina(centro.x + meta, c.mCentroBersaglioX + metaBersaglio, unita, estremi);
	c.mLarghezzaInquadrata = std::max(1.0f / c.mZoomIn, std::min(1.0f / c.mZoomOut, (destra - sinistra) / larghezza));
	c.mZoomBase = 1.0f / c.mLarghezzaInquadrata;
	centro.x = limitaInquadratura((sinistra + destra) / 2, larghezza * c.mLarghezzaInquadrata / 2);

	// spostamento verticale: con "tensionhigh" insegue subito, altrimenti valgono verticalfollow e floortension
	const auto minY = estremi.minY;
	if (estremi.haY()) {
		if (c.mHasTensionHigh) {
			centro.y = std::min(0.0f, minY - c.mTensionHigh + gStageData.mPavimentoFermo * larghezzaBersaglio);
		}
		else if (c.mVerticalFollow > 0) {
			// il passo si misura in unita' del lottatore e poi si moltiplica per verticalfollow
			const auto distanza = (minY + c.mFloorTension) - centro.y / c.mVerticalFollow;
			const auto passo = std::min(13.5f * unita, std::fabs(distanza) / 7.0f + 2 * unita);
			centro.y += c.mVerticalFollow * std::max(-passo, std::min(passo, distanza));
		}
		centro.y = std::max(c.mBoundHigh, std::min(c.mBoundLow, centro.y)); // starty non conta: a terra l'originale inquadra sempre il pavimento
	}

	setDreamMugenStageHandlerCameraPositionImmediata(transformDreamCoordinatesVector2D(centro, int(larghezza), coordinataP));
	c.mUltimoCentroX = transformDreamCoordinates(getDreamMugenStageHandlerCameraTargetPositionReference()->x, coordinataP, int(larghezza));
	applicaZoom(1);
}

// Per le prove: con CDZ_TELECAMERA=file scrive a ogni fotogramma stato e tempo di P1, telecamera e zoom,
// da confrontare con i filmati dell'originale (strumenti/confronta-telecamera.py).
static void scriviTelecamera() {
	static const char* percorso = getenv("CDZ_TELECAMERA");
	if (!percorso) return;
	static FILE* file = fopen(percorso, "w");
	if (!file) return;
	const auto p = getRootPlayer(0);
	const auto p2 = getRootPlayer(1);
	fprintf(file, "%d %d %.2f %.2f %.4f %d %d %d %d %.1f %08x %.17g %.17g %d %d %d %d\n", getPlayerState(p), getPlayerTimeInState(p) - p->mRegisteredStateMachine->mIsTempoAvanzato, getDreamCameraPositionX(320), getDreamCameraPosYTrigger(320), gStageData.mCamera.mZoomBase,
		getPlayerState(p2), getPlayerTimeInState(p2) - p2->mRegisteredStateMachine->mIsTempoAvanzato, getPlayerLife(p2), getDreamRoundStateNumber(), getPlayerPositionY(p2, 320), getRandomState(), getPlayerPositionX(getRootPlayer(0), 320), getPlayerPositionX(getRootPlayer(1), 320),
		getPlayerAnimationNumber(p), getPlayerIsFacingRight(p), getPlayerAnimationNumber(p2), getPlayerIsFacingRight(p2));
	fflush(file);
}

void setDreamStageSoloPrimoGiocatore(int tSoloPrimo) {
	gStageData.mCamera.mSoloPrimo = tSoloPrimo;
}

static void updateCameraActions() {
	if (gStageData.mIsCameraManual) return;

	updateCameraMovement();
	scriviTelecamera();
}

static void updateStage(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();
	updateZOffset();
	updateCameraActions();
}

ActorBlueprint getDreamStageBP() {
	return makeActorBlueprint(loadStage, unloadStage, updateStage);
}

void setDreamStageMugenDefinition(const char * tPath, const char* tCustomMusicPath)
{
	std::string sanitizedPath = tPath ? tPath : "";
	cleanPathSlashes(sanitizedPath);
	strcpy(gStageData.mDefinitionPath, sanitizedPath.c_str());
	strcpy(gStageData.mCustomMusicPath, tCustomMusicPath);
}

MugenAnimations * getStageAnimations()
{
	return &gStageData.mAnimations;
}

void playDreamStageMusic()
{
	if (isMugenBGMMusicPath(gStageData.mCustomMusicPath, gStageData.mDefinitionPath)) {
		playMugenBGMMusicPath(gStageData.mCustomMusicPath, gStageData.mDefinitionPath, 1);
	}
	else if (isMugenBGMMusicPath(gStageData.mMusic.mBGMusic, gStageData.mDefinitionPath)) {
		playMugenBGMMusicPath(gStageData.mMusic.mBGMusic, gStageData.mDefinitionPath, 1);
	}
}

float parseDreamCoordinatesToLocalCoordinateSystem(float tCoordinate, int tOtherCoordinateSystemAsP)
{
	int currentP = gStageData.mStageInfo.mLocalCoordinates.x; 
	float fac = currentP / (float)tOtherCoordinateSystemAsP;

	return tCoordinate*fac;
}

static const float DISTANZA_COMPAGNO = 24; // misurata sull'originale

Position2D getDreamPlayerStartingPositionInCameraCoordinates(int i)
{
	Position2D ret;
	if (i % 2 == 0) ret = gStageData.mPlayerInfo.mP1Start;
	else ret = gStageData.mPlayerInfo.mP2Start;
	if (i >= 2) ret.x += (i == 2 ? -1 : 1) * DISTANZA_COMPAGNO * gStageData.mStageInfo.mLocalCoordinates.x / 320.0f; // il compagno sta dietro

	ret = ret + Vector2D(gStageData.mStageInfo.mLocalCoordinates.x / 2, 0);
	return ret * (getDreamMugenStageHandlerCameraCoordinateP() / (float)gStageData.mStageInfo.mLocalCoordinates.x);
}

Position2D getDreamCameraStartPosition(int tCoordinateP)
{
	return transformDreamCoordinatesVector2D(gStageData.mCamera.mStartPosition, getDreamStageCoordinateP(), tCoordinateP);
}

Position2D getDreamStageCoordinateSystemOffset(int tCoordinateP)
{
	const auto ret = Vector2D(0, gStageData.mZOffset);
	return ret * (tCoordinateP / (float)gStageData.mStageInfo.mLocalCoordinates.x);
}

int doesDreamPlayerStartFacingLeft(int i)
{
	if (i % 2 == 0) return gStageData.mPlayerInfo.mP1Facing == -1;
	else return gStageData.mPlayerInfo.mP2Facing == -1;
}

float getDreamCameraPositionX(int tCoordinateP)
{
	Position p = *getDreamMugenStageHandlerCameraPositionReference();
	p = transformDreamCoordinatesVector(p, getDreamMugenStageHandlerCameraCoordinateP(), tCoordinateP);

	return p.x;
}

float getDreamCameraPositionY(int tCoordinateP)
{
	Position p = *getDreamMugenStageHandlerCameraPositionReference();
	p = transformDreamCoordinatesVector(p, getDreamMugenStageHandlerCameraCoordinateP(), tCoordinateP);

	return p.y;
}

// "camerapos y" dell'originale comprende il taglio dei livelli 4:3 e lo zoom
float getDreamCameraPosYTrigger(int tCoordinateP)
{
	const auto taglio = gStageData.mStageInfo.mZOffset - gStageData.mPavimentoFermo;
	return transformDreamCoordinates(taglio, getDreamStageCoordinateP(), tCoordinateP) + getDreamCameraPositionY(tCoordinateP) * gStageData.mCamera.mZoomBase;
}

float getDreamCameraZoom()
{
	return gStageData.mCamera.mCurrentZoom;
}

void setDreamStageZoomOneFrame(float tScale, const Position2D& tStagePos)
{
	// MUGEN 1.1b col controllo Zoom puo' solo ingrandire; l'effetto si somma allo zoom della telecamera e dura un fotogramma
	applicaZoom(std::max(tScale, 1.0f));
	const auto z = gStageData.mCamera.mZoomBase;
	const auto zTotale = gStageData.mCamera.mCurrentZoom;
	if (zTotale == z || zTotale == 1) return;
	const auto coordinataP = getDreamMugenStageHandlerCameraCoordinateP();
	const auto effetto = zTotale / z;
	// centro unico equivalente ai due ingrandimenti uno dopo l'altro
	const auto base = *getDreamMugenStageHandlerCameraEffectPositionReference();
	const auto punto = base + transformDreamCoordinatesVector2D(tStagePos, getDreamStageCoordinateP(), coordinataP);
	const auto centro = (punto * (1 - effetto) + base * (effetto * (1 - z))) * (1 / (1 - zTotale));
	setDreamMugenStageHandlerCameraEffectPositionX(centro.x);
	setDreamMugenStageHandlerCameraEffectPositionY(centro.y);
}

float getDreamScreenFactorFromCoordinateP(int tCoordinateP)
{
	return gStageData.mStageInfo.mLocalCoordinates.x / (float)tCoordinateP;
}

int getDreamStageCoordinateP()
{
	return gStageData.mStageInfo.mLocalCoordinates.x;
}

float getDreamStageLeftEdgeX(int tCoordinateP)
{
	const auto center = getDreamStageCenterOfScreenBasedOnPlayer(tCoordinateP);
	return center.x - (getDreamGameWidth(tCoordinateP) / 2);
}

float getDreamStageRightEdgeX(int tCoordinateP)
{
	const auto center = getDreamStageCenterOfScreenBasedOnPlayer(tCoordinateP);
	return center.x + (getDreamGameWidth(tCoordinateP) / 2);
}

float getDreamStageTopEdgeY(int tCoordinateP)
{
	return getDreamStageTopOfScreenBasedOnPlayerInStageCoordinateOffset(tCoordinateP);
}

float getDreamStageBottomEdgeY(int tCoordinateP)
{
	return getDreamStageTopEdgeY(tCoordinateP) + getDreamGameHeight(tCoordinateP);
}

float getDreamStageBoundLeft(int tCoordinateP)
{
	return transformDreamCoordinates(gStageData.mCamera.mBoundLeft, getDreamStageCoordinateP(), tCoordinateP);
}

float getDreamStageBoundRight(int tCoordinateP)
{
	return transformDreamCoordinates(gStageData.mCamera.mBoundRight + gStageData.mStageInfo.mLocalCoordinates.x, getDreamStageCoordinateP(), tCoordinateP);
}

float transformDreamCoordinates(float tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return tVal * (tDstP / (float) tSrcP);
}

int transformDreamCoordinatesI(int tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return int(tVal * (tDstP / (float)tSrcP));
}

Vector2D transformDreamCoordinatesVector2D(const Vector2D& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return tVal * (tDstP / (float)tSrcP);
}

Vector3D transformDreamCoordinatesVector(const Vector3D& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return vecScale(tVal, (tDstP / (float)tSrcP));
}

Vector2DI transformDreamCoordinatesVector2DI(const Vector2DI& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return vecScaleI2D(tVal, (tDstP / (float)tSrcP));
}

Vector3DI transformDreamCoordinatesVectorI(const Vector3DI& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return vecScaleI(tVal, (tDstP / (float)tSrcP));
}

Vector3D transformDreamCoordinatesVectorXY(const Vector3D& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	return transformDreamCoordinatesVector2D(tVal.xy(), tSrcP, tDstP).xyz(tVal.z);
}

GeoRectangle2D transformDreamCoordinatesGeoRectangle2D(const GeoRectangle2D& tVal, int tSrcP, int tDstP)
{
	if (tSrcP == tDstP) return tVal;
	GeoRectangle2D ret;
	ret.mTopLeft = transformDreamCoordinatesVector2D(tVal.mTopLeft, tSrcP, tDstP);
	ret.mBottomRight = transformDreamCoordinatesVector2D(tVal.mBottomRight, tSrcP, tDstP);
	return ret;
}

float getDreamStageTopOfScreenBasedOnPlayer(int tCoordinateP)
{
	return getDreamStageTopOfScreenBasedOnPlayerInStageCoordinateOffset(tCoordinateP) + getDreamStageCoordinateSystemOffset(tCoordinateP).y;
}

float getDreamStageTopOfScreenBasedOnPlayerInStageCoordinateOffset(int tCoordinateP)
{
	// il pavimento resta fermo sullo schermo: il bordo alto si allontana quanto piu' la telecamera si allarga
	const auto pavimento = transformDreamCoordinates(gStageData.mPavimentoFermo, getDreamStageCoordinateP(), tCoordinateP);
	return getDreamCameraPositionY(tCoordinateP) - pavimento / gStageData.mCamera.mZoomBase;
}

float getDreamStageLeftOfScreenBasedOnPlayer(int tCoordinateP)
{
	return getDreamStageCenterOfScreenBasedOnPlayer(tCoordinateP).x - getDreamGameWidth(tCoordinateP) / 2;
}

float getDreamStageRightOfScreenBasedOnPlayer(int tCoordinateP)
{
	return getDreamStageCenterOfScreenBasedOnPlayer(tCoordinateP).x + getDreamGameWidth(tCoordinateP) / 2;
}

// Bordi che fermano i lottatori. Nell'originale contano la telecamera d'arrivo (non quella che si vede, che la insegue)
// e il margine "screenleft"/"screenright" del livello; la larghezza del corpo non c'entra. Misurato con la sonda "largo".
float getDreamStageBordoSinistro(int tCoordinateP)
{
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto x = larghezza / 2 + gStageData.mCamera.mCentroBersaglioX - larghezza * gStageData.mCamera.mLarghezzaBersaglio / 2 + gStageData.mBound.mScreenLeft;
	return transformDreamCoordinates(x, getDreamStageCoordinateP(), tCoordinateP);
}

float getDreamStageBordoDestro(int tCoordinateP)
{
	const auto larghezza = float(gStageData.mStageInfo.mLocalCoordinates.x);
	const auto x = larghezza / 2 + gStageData.mCamera.mCentroBersaglioX + larghezza * gStageData.mCamera.mLarghezzaBersaglio / 2 - gStageData.mBound.mScreenRight;
	return transformDreamCoordinates(x, getDreamStageCoordinateP(), tCoordinateP);
}

Position2D getDreamStageCenterOfScreenBasedOnPlayer(int tCoordinateP)
{
	const auto coordinataP = getDreamMugenStageHandlerCameraCoordinateP();
	const auto ret = getDreamMugenStageHandlerCameraPositionReference()->xy() + Vector2D(coordinataP / 2.0f, 0);
	return ret * (tCoordinateP / float(coordinataP));
}

float getDreamGameWidth(int tCoordinateP)
{
	return tCoordinateP / gStageData.mCamera.mZoomBase; // quanto livello si vede: cambia con lo zoom
}

float getDreamGameHeight(int tCoordinateP)
{
	return tCoordinateP * 9 / 16.0f / gStageData.mCamera.mZoomBase; // schermo 16:9
}

int getDreamScreenWidth(int tCoordinateP)
{
	return tCoordinateP; // lo schermo non cambia con lo zoom
}

int getDreamScreenHeight(int tCoordinateP)
{
	return tCoordinateP * 9 / 16;
}

char * getDreamStageAuthor()
{
	return gStageData.mInfo.mAuthor;
}

char * getDreamStageDisplayName()
{
	return gStageData.mInfo.mDisplayName;
}

char * getDreamStageName()
{
	return gStageData.mInfo.mName;
}

int getDreamStageLeftEdgeMinimumPlayerDistance(int tCoordinateP)
{
	return (int)transformDreamCoordinates(gStageData.mBound.mScreenLeft, getDreamStageCoordinateP(), tCoordinateP);
}

int getDreamStageRightEdgeMinimumPlayerDistance(int tCoordinateP)
{
	return (int)transformDreamCoordinates(gStageData.mBound.mScreenRight, getDreamStageCoordinateP(), tCoordinateP);
}

void setDreamStageCoordinates(const Vector2DI& tCoordinates)
{
	gStageData.mStageInfo.mLocalCoordinates = tCoordinates;
	gStageData.mZOffset = gStageData.mStageInfo.mZOffset = 0;
}

float getDreamStageShadowTransparency()
{
	return gStageData.mShadow.mIntensity / 255.0f;
}

Vector3D getDreamStageShadowColor()
{
	return Vector3D(gStageData.mShadow.mColor.x / 255.0f, gStageData.mShadow.mColor.y / 255.0f, gStageData.mShadow.mColor.z / 255.0f);
}

float getDreamStageShadowScaleY()
{
	return gStageData.mShadow.mScaleY;
}

static Vector2D getDreamStageShadowFadeRange(int tCoordinateP)
{
	return transformDreamCoordinatesVector2D(gStageData.mShadow.mFadeRange, getDreamStageCoordinateP(), tCoordinateP);
}

float getDreamStageReflectionTransparency()
{
	return gStageData.mReflection.mIntensity / 256.0f;
}

float getDreamStageShadowFadeRangeFactor(float tPosY, int tCoordinateP)
{
	auto fadeRange = getDreamStageShadowFadeRange(tCoordinateP);
	fadeRange = fadeRange * 0.5;
	if (tPosY <= fadeRange.x) {
		return 0;
	}
	else if (tPosY <= fadeRange.y) {
		return 1 - (((-tPosY) - (-fadeRange.y)) / ((-fadeRange.x) - (-fadeRange.y)));
	}
	else {
		return 1;
	}
}

void setDreamStageNoAutomaticCameraMovement()
{
	gStageData.mIsCameraManual = 1;
}

void setDreamStageAutomaticCameraMovement()
{
	gStageData.mIsCameraManual = 0;
}

BlendType getBackgroundBlendType(MugenDefScriptGroup* tGroup) {
	if (!isMugenDefStringVariableAsGroup(tGroup, "trans")) return BLEND_TYPE_NORMAL;

	BlendType ret;
	char* text = getAllocatedMugenDefStringVariableAsGroup(tGroup, "trans");
	turnStringLowercase(text);

	if (!strcmp("add", text) || !strcmp("addalpha", text)) {
		ret = BLEND_TYPE_ADDITION;
	}
	else if (!strcmp("sub", text)) {
		ret = BLEND_TYPE_SUBTRACTION;
	}
	else if (!strcmp("none", text)) {
		ret = BLEND_TYPE_NORMAL;
	}
	else {
		ret = BLEND_TYPE_NORMAL;
		logWarningFormat("Unknown transparency type %s. Default to normal.", text);
	}

	freeMemory(text);

	return ret;
}

BlendType handleBackgroundMask(MugenDefScriptGroup* tGroup, BlendType tBlendType) {
	const auto mask = getMugenDefIntegerOrDefaultAsGroup(tGroup, "mask", (tBlendType == BLEND_TYPE_NORMAL) ? 0 : 1);
	return (mask || tBlendType != BLEND_TYPE_NORMAL) ? tBlendType : BLEND_TYPE_ONE;
}

Vector2D getBackgroundAlphaVector(MugenDefScriptGroup* tGroup)
{
	const auto text = getSTLMugenDefStringOrDefaultAsGroup(tGroup, "alpha", "256 , 256");

	const auto commaPos = text.find(',');
	std::string t1 = text.substr(0, commaPos);
	std::string t2;
	if (commaPos != text.npos) {
		t2 = text.substr(commaPos + 1, text.npos);
	}

	Vector2D ret;
	if (t1 == "") ret.x = 1.0f;
	else ret.x = (float)atof(t1.c_str()) / 256.0f;
	if (t2 == "") ret.y = 1.0f;
	else ret.y = (float)atof(t2.c_str()) / 256.0f;
	return ret;
}

static void resetStage()
{
	resetDreamMugenStageHandler();
	resetBackgroundStateHandler();
}

void resetStageIfNotResetForRound()
{
	if (gStageData.mStageInfo.mResetBG) return;
	resetStage();
}

void resetStageForRound()
{
	if (!gStageData.mStageInfo.mResetBG) return;
	resetStage();
}