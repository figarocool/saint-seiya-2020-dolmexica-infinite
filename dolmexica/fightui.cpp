#include "fightui.h"
#include "lingua.h"
#include "pausecontrollers.h"

#include <assert.h>
#include <algorithm>

#include <prism/file.h>
#include <prism/math.h>
#include <prism/input.h>
#include <prism/mugendefreader.h>
#include <prism/mugenspritefilereader.h>
#include <prism/mugenanimationreader.h>
#include <prism/mugenanimationhandler.h>
#include <prism/mugentexthandler.h>
#include <prism/system.h>
#include <prism/screeneffect.h>

#include "stage.h"
#include "playerdefinition.h"
#include "squadre.h"
#include "mugenstagehandler.h"
#include "mugenanimationutilities.h"
#include "config.h"
#include "gamelogic.h"
#include "osuhandler.h"

using namespace std;

#define ENVIRONMENT_COLOR_LOWER_Z 34
#define HITSPARK_BASE_Z 51
#define ENVIRONMENT_COLOR_UPPER_Z 62
#define UI_BASE_Z 72

typedef struct {
	float mScale;
	int mCoordinateP;
} FightFX;

typedef struct {
	Position mBG0Position;
	int mOwnsBG0Animation;
	MugenAnimation* mBG0Animation;
	MugenAnimationHandlerElement* mBG0AnimationElement;

	Position mBG1Position;
	int mOwnsBG1Animation;
	MugenAnimation* mBG2Animation;
	int mOwnsBG2Animation;
	Position mBG2Position;
	MugenAnimationHandlerElement* mBG2AnimationElement;
	MugenAnimation* mBG1Animation;
	MugenAnimationHandlerElement* mBG1AnimationElement;

	Position mMidPosition;
	int mOwnsMidAnimation;
	MugenAnimation* mMidAnimation;
	MugenAnimationHandlerElement* mMidAnimationElement;

	Position mFrontPosition;
	int mOwnsFrontAnimation;
	MugenAnimation* mFrontAnimation;
	MugenAnimationHandlerElement* mFrontAnimationElement;

	Vector2D mHealthRangeX;

	float mPercentage;          // vita vera
	float mFrontPercentage;     // vita disegnata, che la insegue
	float mDisplayedPercentage; // striscia rossa

} HealthBar;

typedef struct {
	Position mBG0Position;
	int mOwnsBG0Animation;
	MugenAnimation* mBG0Animation;
	MugenAnimationHandlerElement* mBG0AnimationElement;

	Position mBG1Position;
	int mOwnsBG1Animation;
	MugenAnimation* mBG1Animation;
	MugenAnimationHandlerElement* mBG1AnimationElement;

	Position mMidPosition;
	int mOwnsMidAnimation;
	MugenAnimation* mMidAnimation;
	MugenAnimationHandlerElement* mMidAnimationElement;

	Position mFrontPosition;
	int mOwnsFrontAnimation;
	MugenAnimation* mFrontAnimation;
	MugenAnimationHandlerElement* mFrontAnimationElement;

	Vector2D mPowerRangeX;
	float mPercentage;      // energia vera
	float mFrontPercentage; // energia disegnata, che la insegue

	int mLevel;

	int mCounterTextID;
	Position mCounterPosition;
	Vector3DI mCounterFont;
	char mCounterText[10];

	int mHasLevelSound[9];
	Vector2DI mLevelSounds[9];
	int mLivelloVero; // energia / 1000
	float mLivelliMassimi; // livelli della barra piena
} PowerBar;

typedef struct {
	Position mBGPosition;
	int mOwnsBGAnimation;
	MugenAnimation* mBGAnimation;
	MugenAnimationHandlerElement* mBGAnimationElement;

	Position mBG0Position;
	int mOwnsBG0Animation;
	MugenAnimation* mBG0Animation;
	MugenAnimationHandlerElement* mBG0AnimationElement;

	Position mBG1Position;
	int mOwnsBG1Animation;
	MugenAnimation* mBG1Animation;
	MugenAnimationHandlerElement* mBG1AnimationElement;

	Position mFacePosition;
	int mOwnsFaceAnimation;
	MugenAnimation* mFaceAnimation;
	MugenAnimationHandlerElement* mFaceAnimationElement;
} Face;

typedef struct {
	Position mBGPosition;
	int mOwnsBGAnimation;
	MugenAnimation* mBGAnimation;
	MugenAnimationHandlerElement* mBGAnimationElement;

	Position mTextPosition;
	int mTextID;

	Vector3DI mFont;
} DisplayName;

typedef struct {
	int mIsActive;
	int mIsInfinite;
	int mIsFinished;

	int mValue;
	Position mPosition;

	Position mBGPosition;
	int mOwnsBGAnimation;
	MugenAnimation* mBGAnimation;
	MugenAnimationHandlerElement* mBGAnimationElement;

	Vector3DI mFont;

	int mTextID;
	int mFramesPerCount;
	int mNow;
	int mTimerFreezeFlag;

	void(*mFinishedCB)();
} TimeCounter;

typedef struct {
	int mIsActive;

	Position mPosition;
	float mStartX;

	Vector3DI mCounterFont;

	char mText[1024];
	Vector3DI mFont;
	Position mTextOffset;

	int mTextID;
	int mNumberTextID;

	float mCurrentX;

	int mDisplayNow;
	int mDisplayTime;

} Combo;

typedef struct {
	int mTime;

	Position mPosition;
	int mOwnsDefaultAnimation;
	MugenAnimation* mDefaultAnimation;
	int mDefaultFaceDirection;
	Vector2D mDefaultScale;
	int mHasDefaultAnimation;
	Vector3DI mFont;

	int mHasCustomRoundAnimation[10];
	int mOwnsCustomRoundAnimations[10];
	MugenAnimation* mCustomRoundAnimations[10];
	Position mCustomRoundPositions[10];
	int mCustomRoundFaceDirection[10];
	Vector2D mCustomRoundScale[10];

	int mHasRoundSound[10];
	Vector2DI mRoundSounds[10];
	int mSoundTime;

	char mText[1024];
	char mDisplayedText[1024];
	int mDisplayTime;

	int mIsActive;
	int mIsDisplayingRound;
	int mDisplayNow;
	int mHasPlayedSound;
	int mRoundIndex;

	int mHasActiveAnimation;
	MugenAnimationHandlerElement* mAnimationElement;
	int mTextID;


	void(*mCB)();
} Round;

typedef struct {
	int mTime;

	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;

	char mText[1024];
	Vector3DI mFont;
	int mDisplayTime;
	int mTextID;

	int mDisplayNow;
	int mIsActive;
	int mIsDisplayingFight;

	MugenAnimationHandlerElement* mAnimationElement;

	int mHasPlayedSound;
	int mSoundTime;
	int mHasSound;
	Vector2DI mSound;

	void(*mCB)();

} FightDisplay;

typedef struct {
	int mTime;

	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;

	char mText[1024];
	Vector3DI mFont;
	int mTextID;

	int mDisplayNow;
	int mDisplayTime;
	int mIsActive;
	int mIsDisplaying;

	int mHasPlayedSound;
	int mSoundTime;
	int mHasSound;
	Vector2DI mSound;

	MugenAnimationHandlerElement* mAnimationElement;

	void(*mCB)();
} KO;

typedef struct {
	int mTextID;

	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;
	MugenAnimationHandlerElement* mAnimationElement;

	char mText[1024];
	int mNow;
	int mDisplayTime;

	Vector3DI mFont;

	int mHasPlayedSound;
	int mHasSound;
	Vector2DI mSound;

	int mIsActive;
	int mIsDisplaying;
	void(*mCB)();
} DKO;

typedef struct {
	int mTextID;

	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;
	MugenAnimationHandlerElement* mAnimationElement;

	char mText[1024];
	int mNow;
	int mDisplayTime;

	Vector3DI mFont;

	int mHasPlayedSound;
	int mHasSound;
	Vector2DI mSound;

	int mIsActive;
	int mIsDisplaying;
	void(*mCB)();
} TO;

typedef struct {
	int mTime;

	int mTextID;
	
	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;
	MugenAnimationHandlerElement* mAnimationElement;

	Position mDisplayPosition;
	char mText[1024];
	char mDisplayedText[1024];
	int mNow;
	int mDisplayTime;

	Vector3DI mFont;

	int mIsActive;
	int mIsDisplaying;
} WinDisplay;

typedef struct {
	int mTextID;

	int mIsAnimation;
	Position mPosition;
	int mOwnsAnimation;
	MugenAnimation* mAnimation;
	int mFaceDirection;
	Vector2D mScale;
	MugenAnimationHandlerElement* mAnimationElement;

	char mText[1024];
	int mNow;
	int mDisplayTime;

	Vector3DI mFont;

	int mIsActive;
	int mIsDisplaying;
} DrawDisplay;

typedef struct {
	int mIsCountingDownControl;
	int mControlReturnTime;
	int mNow;
} ControlCountdown;

typedef struct {
	int mIsEnabled;
	int mIsActive;

	Position2D mContinueTextPosition;
	std::string mContinueText;
	Vector3DI mContinueFont;

	Position2D mCounterTextPosition;
	Vector3DI mCounterFont;
	int mCounterStartValue;
	int mCounterDuration;

	int mContinueTextID;
	int mValueTextID;

	int mValue;
	int mNow;
	int mDuration;

	void(*mFinishedCB)();
	void(*mPressedContinueCB)();

} Continue;

typedef struct {
	Vector2DI mSprite;
	Vector2D mScale;
} WinIconType;

typedef struct {
	Position mPosition;
	Position mOffset;

	Position mCounterOffset;
	Vector3DI mCounterFont;

	WinIconType mNormalWin;
	WinIconType mSpecialWin;
	WinIconType mHyperWin;
	WinIconType mThrowWin;
	WinIconType mCheeseWin;
	WinIconType mTimeOverWin;
	WinIconType mSuicideWin;
	WinIconType mTeammateWin;
	WinIconType mPerfectWin;

	int mIconUpToAmount;

	int mIconAmount;
	MugenAnimation** mIconAnimations;
	MugenAnimationHandlerElement** mIconAnimationElements;
	int* mHasIsPerfectIcon;
	MugenAnimation** mPerfectIconAnimations;
	MugenAnimationHandlerElement** mPerfectIconAnimationElements;
} WinIcon;

typedef struct {
	TextureData mWhiteTexture;
	AnimationHandlerElement* mAnimationElement;

	int mIsActive;
	int mNow;
	int mDuration;
} EnvironmentColorEffect;

typedef struct {
	float mFrequency;
	int mAmplitude;
	float mPhaseOffset;

	int mIsActive;
	int mNow;
	int mDuration;
} EnvironmentShakeEffect;

typedef struct {
	Position mPosition;
	MugenAnimationHandlerElement* mAnimationElement;
} HitSpark;

typedef struct {
	int mTime;
} Slowdown;

typedef struct {
	int mWaitTime;
} Start;

typedef struct {
	int mWaitTime;
	int mHitTime;
	int mWinTime;
	int mTime;
} Over;

typedef struct {
	int mSconfitto;
	Position mPosizione;
	MugenSpriteFile mImmagini;
	std::vector<MugenAnimation*> mAnimazioni;
} Compagno;

static struct {
	MugenSpriteFile mFightSprites;
	MugenAnimations mFightAnimations;
	MugenSounds mFightSounds;

	MugenSounds mCommonSounds;

	MugenSpriteFile mFightFXSprites;
	MugenAnimations mFightFXAnimations;

	FightFX mFightFX;
	HealthBar mHealthBars[POSTI_MASSIMI];
	PowerBar mPowerBars[2];
	Face mFaces[POSTI_MASSIMI];
	DisplayName mDisplayName[POSTI_MASSIMI];
	std::vector<Compagno> mCompagni; // volti piccoli delle squadre a turni
	TimeCounter mTime;
	Combo mCombos[2];
	Round mRound;
	FightDisplay mFight;
	KO mKO;
	DKO mDKO;
	TO mTO;
	WinDisplay mWin;
	DrawDisplay mDraw;
	Continue mContinue;
	WinIcon mWinIcons[2];

	ControlCountdown mControl;
	Slowdown mSlow;
	Start mStart;
	Over mOver;

	EnvironmentColorEffect mEnvironmentEffects;
	EnvironmentShakeEffect mEnvironmentShake;

	list<HitSpark> mHitSparks;

	std::string mCustomFightMotifPath;
} gFightUIData;

static void loadFightDefScript(MugenDefScript* tScript, char* tDefPath) {
	strcpy(tDefPath, (getDolmexicaAssetFolder() + "data/480p/fight.def").c_str());
	if (isFile(tDefPath)) {
		gFightUIData.mFightFX.mCoordinateP = 640;
	}
	else {
		const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
		std::string folder;
		getPathToFile(folder, motifPath.c_str());
		std::string fightPath;
		int coordinateMotif = 320;
		if (!gFightUIData.mCustomFightMotifPath.empty()) {
			fightPath = gFightUIData.mCustomFightMotifPath;
			fightPath = findMugenSystemOrFightFilePath(fightPath, folder);
			gFightUIData.mCustomFightMotifPath = "";
		}
		else
		{
			MugenDefScript script;
			loadMugenDefScript(&script, motifPath);
			coordinateMotif = getMugenDefVector2DIOrDefault(&script, "info", "localcoord", Vector2DI(320, 240)).x;
			fightPath = getSTLMugenDefStringVariable(&script, "files", "fight");
			fightPath = findMugenSystemOrFightFilePath(fightPath, folder);
			unloadMugenDefScript(&script);
		}

		strcpy(tDefPath, fightPath.c_str());
		// senza indicazioni proprie, le barre usano le misure del menu
		gFightUIData.mFightFX.mCoordinateP = coordinateMotif;
	}

	loadMugenDefScript(tScript, tDefPath);
	if (isMugenDefVector2DIVariable(tScript, "info", "localcoord")) {
		gFightUIData.mFightFX.mCoordinateP = getMugenDefVector2DIOrDefault(tScript, "info", "localcoord", Vector2DI(320, 240)).x;
	}
}

static void loadFightDefFilesFromScript(MugenDefScript* tScript, char* tDefPath) {
	std::string folder;
	getPathToFile(folder, tDefPath);

	auto file = getSTLMugenDefStringOrDefault(tScript, "files", "sff", "NO_FILE");
	file = findMugenSystemOrFightFilePath(file, folder);
	setMugenSpriteFileReaderToUsePalette(3);
	gFightUIData.mFightSprites = loadMugenSpriteFileWithoutPalette(file);
	setMugenSpriteFileReaderToNotUsePalette();

	gFightUIData.mFightAnimations = loadMugenAnimationFile(tDefPath);

	file = getSTLMugenDefStringOrDefault(tScript, "files", "fightfx.sff", "NO_FILE");
	file = findMugenSystemOrFightFilePath(file, folder);
	gFightUIData.mFightFXSprites = loadMugenSpriteFileWithoutPalette(file);

	file = getSTLMugenDefStringOrDefault(tScript, "files", "fightfx.air", "NO_FILE");
	file = findMugenSystemOrFightFilePath(file, folder);
	gFightUIData.mFightFXAnimations = loadMugenAnimationFile(file);

	file = getSTLMugenDefStringOrDefault(tScript, "files", "snd", "NO_FILE");
	file = findMugenSystemOrFightFilePath(file, folder);
	gFightUIData.mFightSounds = loadMugenSoundFile(file.c_str());

	file = getSTLMugenDefStringOrDefault(tScript, "files", "common.snd", "NO_FILE");
	file = findMugenSystemOrFightFilePath(file, folder);
	gFightUIData.mCommonSounds = loadMugenSoundFile(file.c_str());
}

static void loadFightFX(MugenDefScript* tScript) {
	gFightUIData.mFightFX.mScale = getMugenDefFloatOrDefault(tScript, "fightfx", "scale", 1.0);
}

// "layerno" delle barre in MUGEN 1.1: 0 dietro ai lottatori, 1 davanti, 2 sopra a tutto. Se manca, barre, volti,
// nomi e tempo stanno dietro; per le scritte del round resta la profondita' di sempre.
static float leggiProfonditaBarre(MugenDefScript* tScript, const char* tGruppo, const char* tNome, float tZ, float tBase) {
	char nome[1024];
	sprintf(nome, "%s.layerno", tNome);
	std::string gruppo = tGruppo;
	for (const char* squadra : { "simul ", "turns " }) if (!gruppo.compare(0, 6, squadra)) gruppo = gruppo.substr(6);
	const auto haLivello = isMugenDefNumberVariable(tScript, tGruppo, nome);
	if (!haLivello && gruppo != "lifebar" && gruppo != "powerbar" && gruppo != "face" && gruppo != "name" && gruppo != "time") return tZ;
	const auto livello = haLivello ? getMugenDefIntegerOrDefault(tScript, tGruppo, nome, 0) : 0;
	const float piani[] = { PLAYER_Z - 5.0f, UI_BASE_Z, UI_BASE_Z + 2.0f };
	return piani[std::max(0, std::min(2, livello))] + tZ * 0.1f - tBase;
}

static bool isSingleUIAnimComponent(MugenDefScript* tScript, const char* tGroupName, const char* tComponentName)
{
	char name[1024];
	sprintf(name, "%s.anim", tComponentName);
	if (isMugenDefStringVariable(tScript, tGroupName, name)) return 1;

	sprintf(name, "%s.spr", tComponentName);
	return (isMugenDefStringVariable(tScript, tGroupName, name));
}

// Le squadre hanno i loro gruppi nel file delle barre: "Simul Lifebar", "Turns Face"...
static std::string gruppoSquadra(MugenDefScript* tScript, int tPosto, const char* tGruppo) {
	const auto modo = getModoSquadra(tPosto % 2);
	const auto nome = (modo == SQUADRA_COPPIA ? "simul " : modo == SQUADRA_TURNI ? "turns " : "") + std::string(tGruppo);
	return tScript->mGroups.count(nome) ? nome : tGruppo;
}

static int loadSingleUIComponentWithFullComponentNameForStorageAndReturnIfLegit(MugenDefScript* tScript, MugenAnimations* tAnimations, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, MugenAnimation** oAnimation, int* oOwnsAnimation, Position* oPosition, int* oFaceDirection, Vector2D* oScale, float tCoordinateScale) {
	char name[1024];

	int animation;
	sprintf(name, "%s.anim", tComponentName);
	animation = getMugenDefIntegerOrDefault(tScript, tGroupName, name, -1);

	if (animation == -1) {
		Vector2DI sprite;
		sprintf(name, "%s.spr", tComponentName);
		sprite = getMugenDefVector2DIOrDefault(tScript, tGroupName, name, Vector2DI(-1, -1));

		*oAnimation = createOneFrameMugenAnimationForSprite(sprite.x, sprite.y);
		*oOwnsAnimation = 1;
	}
	else {
		*oAnimation = getMugenAnimation(tAnimations, animation);
		*oOwnsAnimation = 0;
	}

	sprintf(name, "%s.offset", tComponentName);
	*oPosition = getMugenDefVectorOrDefault(tScript, tGroupName, name, Vector3D(0, 0, 0));
	*oPosition *= tCoordinateScale;
	oPosition->z = leggiProfonditaBarre(tScript, tGroupName, tComponentName, tZ, float(tBasePosition.z));
	*oPosition = vecAdd(*oPosition, tBasePosition);

	sprintf(name, "%s.facing", tComponentName);
	*oFaceDirection = getMugenDefIntegerOrDefault(tScript, tGroupName, name, 1);

	sprintf(name, "%s.scale", tComponentName);
	*oScale = getMugenDefVector2DOrDefault(tScript, tGroupName, name, Vector2D(1.0, 1.0));

	return 1;
}

static void loadSingleUIComponentWithFullComponentName(MugenDefScript* tScript, MugenSpriteFile* tSprites, MugenAnimations* tAnimations, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, MugenAnimation** oAnimation, int* oOwnsAnimation, MugenAnimationHandlerElement** oAnimationElement, Position* oPosition, float tCoordinateScale, float tAdditionalDrawScale) {
	int faceDirection;
	Vector2D scale;
	if (!loadSingleUIComponentWithFullComponentNameForStorageAndReturnIfLegit(tScript, tAnimations, tBasePosition, tGroupName, tComponentName, tZ, oAnimation, oOwnsAnimation, oPosition, &faceDirection, &scale, tCoordinateScale)) {
		*oAnimationElement = NULL;
		return;
	}

	*oAnimationElement = addMugenAnimation(*oAnimation, tSprites, Vector3D(0,0,0));
	setMugenAnimationBasePosition(*oAnimationElement, oPosition);
	setMugenAnimationBaseDrawScale(*oAnimationElement, tCoordinateScale * tAdditionalDrawScale);
	setMugenAnimationDrawScale(*oAnimationElement, scale);

	if (faceDirection == -1) {
		setMugenAnimationFaceDirection(*oAnimationElement, 0);
	}

}

static void loadSingleUIComponent(int i, MugenDefScript* tScript, MugenSpriteFile* tSprites, MugenAnimations* tAnimations, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, MugenAnimation** oAnimation, int* oOwnsAnimation, MugenAnimationHandlerElement** oAnimationElement, Position* oPosition, float tCoordinateScale, float tAdditionalDrawScale) {
	char name[1024];

	sprintf(name, "p%d.%s", i + 1, tComponentName);
	loadSingleUIComponentWithFullComponentName(tScript, tSprites, tAnimations, tBasePosition, tGroupName, name, tZ, oAnimation, oOwnsAnimation, oAnimationElement, oPosition, tCoordinateScale, tAdditionalDrawScale);
}

static void loadSingleUITextWithFullComponentNameForStorage(MugenDefScript* tScript, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, Position* oPosition, int tIsReadingText, char* tText, Vector3DI* oFontData, float tCoordinateScale) {
	char name[1024];

	sprintf(name, "%s.offset", tComponentName);
	*oPosition = getMugenDefVectorOrDefault(tScript, tGroupName, name, Vector3D(0, 0, 0));
	*oPosition *= tCoordinateScale;
	oPosition->z = leggiProfonditaBarre(tScript, tGroupName, tComponentName, tZ, float(tBasePosition.z));
	*oPosition = vecAdd(*oPosition, tBasePosition);

	if (tIsReadingText) {
		sprintf(name, "%s.text", tComponentName);
		if (isMugenDefStringVariable(tScript, tGroupName, name)) {
			char* text = getAllocatedMugenDefStringVariable(tScript, tGroupName, name);
			strcpy(tText, text);
			freeMemory(text);
		}
		else {
			tText[0] = '\0';
		}
	}

	sprintf(name, "%s.font", tComponentName);
	*oFontData = getMugenDefVectorIOrDefault(tScript, tGroupName, name, Vector3DI(-1, 0, 0));
}


// Scala scritta nel file delle barre per un testo, per esempio "p1.name.scale = 2,2"
static float leggiScalaTesto(MugenDefScript* tScript, const char* tGruppo, const char* tNome) {
	char nome[1024];
	sprintf(nome, "%s.scale", tNome);
	return getMugenDefVector2DOrDefault(tScript, tGruppo, nome, Vector2D(1, 1)).x;
}

static float getScalaBarre() {
	return getScreenSize().x / float(getDreamUICoordinateP());
}

static void loadSingleUITextWithFullComponentName(MugenDefScript* tScript, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, int* oTextID, Position* oPosition, int tIsReadingText, char* tText, Vector3DI* oFontData, float tCoordinateScale) {
	loadSingleUITextWithFullComponentNameForStorage(tScript, tBasePosition, tGroupName, tComponentName, tZ, oPosition, tIsReadingText, tText, oFontData, tCoordinateScale);

	*oTextID = addMugenText(tText, *oPosition, oFontData->x);
	setMugenTextColor(*oTextID, getMugenTextColorFromMugenTextColorIndex(oFontData->y));
	setMugenTextAlignment(*oTextID, getMugenTextAlignmentFromMugenAlignmentIndex(oFontData->z));
	setMugenTextScale(*oTextID, tCoordinateScale * leggiScalaTesto(tScript, tGroupName, tComponentName));
}


static void loadSingleUIText(int i, MugenDefScript* tScript, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, int* oTextID, Position* oPosition, int tIsReadingText, char* tText, Vector3DI* oFontData, float tCoordinateScale) {
	char name[1024];

	sprintf(name, "p%d.%s", i + 1, tComponentName);
	loadSingleUITextWithFullComponentName(tScript, tBasePosition, tGroupName, name, tZ, oTextID, oPosition, tIsReadingText, tText, oFontData, tCoordinateScale);
}

static void loadSingleHealthBar(int i, MugenDefScript* tScript) {
	char name[1024];
	const auto gruppo = gruppoSquadra(tScript, i, "lifebar");

	HealthBar* bar = &gFightUIData.mHealthBars[i];

	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	sprintf(name, "p%d.pos", i + 1);
	basePosition = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), name, Vector3D(0,0,0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg0", 1, &bar->mBG0Animation, &bar->mOwnsBG0Animation, &bar->mBG0AnimationElement, &bar->mBG0Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg1", 2, &bar->mBG1Animation, &bar->mOwnsBG1Animation, &bar->mBG1AnimationElement, &bar->mBG1Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg2", 2.5f, &bar->mBG2Animation, &bar->mOwnsBG2Animation, &bar->mBG2AnimationElement, &bar->mBG2Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "mid", 3, &bar->mMidAnimation, &bar->mOwnsMidAnimation,  &bar->mMidAnimationElement, &bar->mMidPosition, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "front", 4, &bar->mFrontAnimation, &bar->mOwnsFrontAnimation, &bar->mFrontAnimationElement, &bar->mFrontPosition, coordinateScale, 1.0);

	sprintf(name, "p%d.range.x", i + 1);
	bar->mHealthRangeX = getMugenDefVector2DOrDefault(tScript, gruppo.c_str(), name, Vector2D(0, 0));

	bar->mPercentage = 1;
	bar->mFrontPercentage = 1;
	bar->mDisplayedPercentage = 1;
}

static void loadSinglePowerBar(int i, MugenDefScript* tScript) {
	char name[1024];

	PowerBar* bar = &gFightUIData.mPowerBars[i];

	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	sprintf(name, "p%d.pos", i + 1);
	basePosition = getMugenDefVectorOrDefault(tScript, "powerbar", name, Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, "powerbar", "bg0", 1, &bar->mBG0Animation, &bar->mOwnsBG0Animation, &bar->mBG0AnimationElement, &bar->mBG0Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, "powerbar", "bg1", 2, &bar->mBG1Animation, &bar->mOwnsBG1Animation, &bar->mBG1AnimationElement, &bar->mBG1Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, "powerbar", "mid", 3, &bar->mMidAnimation, &bar->mOwnsMidAnimation, &bar->mMidAnimationElement, &bar->mMidPosition, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, "powerbar", "front", 4, &bar->mFrontAnimation, &bar->mOwnsFrontAnimation, &bar->mFrontAnimationElement, &bar->mFrontPosition, coordinateScale, 1.0);
	
	strcpy(bar->mCounterText, "0");
	loadSingleUIText(i, tScript, basePosition, "powerbar", "counter", 5, &bar->mCounterTextID, &bar->mCounterPosition, 0, bar->mCounterText, &bar->mCounterFont, coordinateScale);

	sprintf(name, "p%d.range.x", i + 1);
	bar->mPowerRangeX = getMugenDefVector2DOrDefault(tScript, "powerbar", name, Vector2D(0, 0));
	bar->mPercentage = bar->mFrontPercentage = 0;

	int j;
	for (j = 0; j < 9; j++) {
		sprintf(name, "level%d.snd", j + 1);
		bar->mHasLevelSound[j] = isMugenDefVector2DIVariable(tScript, "powerbar", name);
		if (bar->mHasLevelSound[j]) {
			bar->mLevelSounds[j] = getMugenDefVector2DIOrDefault(tScript, "powerbar", name, Vector2DI(1, 0));
		}
	}

	bar->mLevel = 0;
}

static const auto VOLTO_COMPAGNO = Vector3D(-34, 145, 0);

static void loadSingleFace(int i, MugenDefScript* tScript) {
	char name[1024];
	const auto gruppo = gruppoSquadra(tScript, i, "face");

	Face* face = &gFightUIData.mFaces[i];

	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	sprintf(name, "p%d.pos", i + 1);
	// il file delle barre non dice dove va il volto del compagno: posizione misurata sull'originale
	const auto predefinita = i == 2 ? VOLTO_COMPAGNO : Vector3D(float(getDreamUICoordinateP()) - VOLTO_COMPAGNO.x, VOLTO_COMPAGNO.y, 0);
	basePosition = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), name, i < 2 ? Vector3D(0, 0, 0) : predefinita);
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	const auto playerScale = getDreamUICoordinateP() / float(getPlayerCoordinateP(getRootPlayer(i)));
	DreamPlayer* p = getRootPlayer(i);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg", 1, &face->mBGAnimation, &face->mOwnsBGAnimation, &face->mBGAnimationElement, &face->mBGPosition, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg0", 1, &face->mBG0Animation, &face->mOwnsBG0Animation, &face->mBG0AnimationElement, &face->mBG0Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg1", 2, &face->mBG1Animation, &face->mOwnsBG1Animation, &face->mBG1AnimationElement, &face->mBG1Position, coordinateScale, 1.0);
	loadSingleUIComponent(i, tScript, NULL, getPlayerAnimations(p), basePosition, gruppo.c_str(), "face", 3, &face->mFaceAnimation, &face->mOwnsFaceAnimation, &face->mFaceAnimationElement, &face->mFacePosition, coordinateScale, playerScale);
	if (i >= 2) {
		static const auto SPRITE_VOLTO = 9000;
		if (face->mOwnsFaceAnimation) destroyMugenAnimation(face->mFaceAnimation);
		removeMugenAnimation(face->mFaceAnimationElement);
		face->mFaceAnimation = createOneFrameMugenAnimationForSprite(SPRITE_VOLTO, 0);
		face->mOwnsFaceAnimation = 1;
		face->mFaceAnimationElement = addMugenAnimation(face->mFaceAnimation, NULL, Vector3D(0, 0, 0));
		setMugenAnimationBasePosition(face->mFaceAnimationElement, &face->mFacePosition);
		setMugenAnimationBaseDrawScale(face->mFaceAnimationElement, coordinateScale * playerScale);
		if (i == 3) setMugenAnimationFaceDirection(face->mFaceAnimationElement, 0);
	}

}

static void loadSingleName(int i, MugenDefScript* tScript) {
	char name[1024];
	const auto gruppo = gruppoSquadra(tScript, i, "name");

	DisplayName* displayName = &gFightUIData.mDisplayName[i];

	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	sprintf(name, "p%d.pos", i + 1);
	basePosition = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), name, Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIComponent(i, tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, gruppo.c_str(), "bg", 0, &displayName->mBGAnimation, &displayName->mOwnsBGAnimation, &displayName->mBGAnimationElement, &displayName->mBGPosition, coordinateScale, 1.0);

	char displayNameText[1024];
	sprintf(displayNameText, "%s", getPlayerDisplayName(getRootPlayer(i)));
	loadSingleUIText(i, tScript, basePosition, gruppo.c_str(), "name", 10, &displayName->mTextID, &displayName->mTextPosition, 0, displayNameText, &displayName->mFont, coordinateScale);
}

static void loadSingleWinIconType(WinIconType* oType, int i, MugenDefScript* tScript, const char* tName, char* tBuffer) {
	sprintf(tBuffer, "p%d.%s.spr", i + 1, tName);
	oType->mSprite = getMugenDefVector2DIOrDefault(tScript, "winicon", tBuffer, Vector2DI(-1, -1));
	sprintf(tBuffer, "p%d.%s.scale", i + 1, tName);
	oType->mScale = getMugenDefVector2DOrDefault(tScript, "winicon", tBuffer, Vector2D(1.0, 1.0));
}

static void loadSingleWinIcon(int i, MugenDefScript* tScript) {
	char name[1024];

	WinIcon* winIcon = &gFightUIData.mWinIcons[i];

	sprintf(name, "p%d.pos", i + 1);
	winIcon->mPosition = getMugenDefVectorOrDefault(tScript, "winicon", name, Vector3D(0, 0, 0));
	winIcon->mPosition *= getScalaBarre();
	winIcon->mPosition.z = UI_BASE_Z;

	sprintf(name, "p%d.iconoffset", i + 1);
	winIcon->mOffset = getMugenDefVectorOrDefault(tScript, "winicon", name, Vector3D(0, 0, 0)) * getScalaBarre();

	sprintf(name, "p%d.counter.offset", i + 1);
	winIcon->mCounterOffset = getMugenDefVectorOrDefault(tScript, "winicon", name, Vector3D(0, 0, 0));

	sprintf(name, "p%d.counter.font", i + 1);
	winIcon->mCounterFont = getMugenDefVectorIOrDefault(tScript, "winicon", name, Vector3DI(-1, 0, 0));

	loadSingleWinIconType(&winIcon->mNormalWin, i, tScript, "n", name);
	loadSingleWinIconType(&winIcon->mSpecialWin, i, tScript, "s", name);
	loadSingleWinIconType(&winIcon->mHyperWin, i, tScript, "h", name);
	loadSingleWinIconType(&winIcon->mThrowWin, i, tScript, "throw", name);
	loadSingleWinIconType(&winIcon->mCheeseWin, i, tScript, "c", name);
	loadSingleWinIconType(&winIcon->mTimeOverWin, i, tScript, "t", name);
	loadSingleWinIconType(&winIcon->mSuicideWin, i, tScript, "suicide", name);
	loadSingleWinIconType(&winIcon->mTeammateWin, i, tScript, "teammate", name);
	loadSingleWinIconType(&winIcon->mPerfectWin, i, tScript, "perfect", name);

	winIcon->mIconUpToAmount = getMugenDefIntegerOrDefault(tScript, "winicon", "useiconupto", 4);

	winIcon->mIconAnimationElements = (MugenAnimationHandlerElement**)allocMemory(sizeof(MugenAnimationHandlerElement*) * winIcon->mIconUpToAmount);
	winIcon->mIconAnimations = (MugenAnimation**)allocMemory(sizeof(MugenAnimation*) * winIcon->mIconUpToAmount);
	winIcon->mHasIsPerfectIcon = (int*)allocMemory(sizeof(int) * winIcon->mIconUpToAmount);
	winIcon->mPerfectIconAnimations = (MugenAnimation**)allocMemory(sizeof(MugenAnimation*) * winIcon->mIconUpToAmount);
	winIcon->mPerfectIconAnimationElements = (MugenAnimationHandlerElement**)allocMemory(sizeof(MugenAnimationHandlerElement*) * winIcon->mIconUpToAmount);
	winIcon->mIconAmount = 0;
}

static void setComboPosition(int i) {
	Combo* combo = &gFightUIData.mCombos[i];
	const auto isNascosto = !combo->mIsActive && combo->mCurrentX == combo->mStartX;
	setMugenTextVisibility(combo->mNumberTextID, !isNascosto);
	setMugenTextVisibility(combo->mTextID, !isNascosto);

	if (i == 0) {
		Position startPosition = Vector3D(combo->mCurrentX, combo->mPosition.y, combo->mPosition.z);
		setMugenTextPosition(combo->mNumberTextID, startPosition);
		startPosition.x += getMugenTextSizeX(combo->mNumberTextID);
		startPosition = vecAdd(startPosition, combo->mTextOffset);
		setMugenTextPosition(combo->mTextID, startPosition);
	}
	else {
		// a destra la scritta finisce quattro punti (su 320) prima di "pos" (sonda "conto5")
		Position startPosition = Vector3D(combo->mCurrentX - 4 * getScreenSize().x / 320.0f, combo->mPosition.y, combo->mPosition.z);
		setMugenTextPosition(combo->mTextID, startPosition);
		startPosition.x -= getMugenTextSizeX(combo->mTextID);
		startPosition = vecSub(startPosition, combo->mTextOffset);
		setMugenTextPosition(combo->mNumberTextID, startPosition);
	}
}

static void loadSingleCombo(int i, MugenDefScript* tScript) {
	char name[1024];

	Combo* combo = &gFightUIData.mCombos[i];

	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	sprintf(name, "team%d.pos", i + 1);
	combo->mPosition = getMugenDefVectorOrDefault(tScript, "combo", name, Vector3D(0, 0, 0));
	combo->mPosition *= coordinateScale;
	combo->mPosition.z = UI_BASE_Z;

	sprintf(name, "team%d.start.x", i + 1);
	combo->mStartX = getMugenDefFloatOrDefault(tScript, "combo", name, 0) * coordinateScale;

	sprintf(name, "team%d.counter.font", i + 1);
	combo->mCounterFont = getMugenDefVectorIOrDefault(tScript, "combo", name, Vector3DI(-1, 0, 1));

	sprintf(name, "team%d.text.text", i + 1);
	getMugenDefStringOrDefault(combo->mText, tScript, "combo", name, "combo");
	sprintf(name, "team%d.text.font", i + 1);
	combo->mFont = getMugenDefVectorIOrDefault(tScript, "combo", name, Vector3DI(-1, 0, 1));
	sprintf(name, "team%d.text.offset", i + 1);
	combo->mTextOffset = getMugenDefVectorOrDefault(tScript, "combo", name, Vector3D(0, 0, 0));
	combo->mTextOffset *= coordinateScale;
	combo->mTextOffset.z = 0;

	sprintf(name, "team%d.displaytime", i + 1);
	combo->mDisplayTime = getMugenDefIntegerOrDefault(tScript, "combo", name, 0);

	const auto startPosition = Vector3D(combo->mPosition.x, combo->mPosition.y, combo->mPosition.z);
	combo->mNumberTextID = addMugenTextMugenStyle("111", startPosition, combo->mCounterFont);
	combo->mTextID = addMugenTextMugenStyle(combo->mText, startPosition, combo->mFont);
	sprintf(name, "team%d.counter", i + 1);
	setMugenTextScale(combo->mNumberTextID, coordinateScale * leggiScalaTesto(tScript, "combo", name));
	sprintf(name, "team%d.text", i + 1);
	setMugenTextScale(combo->mTextID, coordinateScale * leggiScalaTesto(tScript, "combo", name));
	
	combo->mCurrentX = combo->mStartX;
	combo->mIsActive = 0;
	setComboPosition(i);
}

static void setBarToPercentage(MugenAnimationHandlerElement* tAnimationElement, const Vector2D& tRange, float tPercentage);

static void aggiornaBarraVita(int i) {
	HealthBar* vita = &gFightUIData.mHealthBars[i];
	vita->mFrontPercentage = vita->mDisplayedPercentage = vita->mPercentage;
	if (vita->mFrontAnimationElement) setBarToPercentage(vita->mFrontAnimationElement, vita->mHealthRangeX, vita->mFrontPercentage);
	if (vita->mMidAnimationElement) setBarToPercentage(vita->mMidAnimationElement, vita->mHealthRangeX, vita->mDisplayedPercentage);
}

// Porta subito le barre al valore vero, senza scorrere (inizio del round).
void allineaBarre() {
	for (int i = 0; i < 2; i++) {
		aggiornaBarraVita(i);
		if (isPostoInCampo(i + 2)) aggiornaBarraVita(i + 2);
		PowerBar* energia = &gFightUIData.mPowerBars[i];
		energia->mFrontPercentage = energia->mPercentage;
		if (energia->mFrontAnimationElement) setBarToPercentage(energia->mFrontAnimationElement, energia->mPowerRangeX, energia->mFrontPercentage);
	}
}

// Squadre a turni: accanto alla barra i volti piccoli di chi deve ancora combattere e di chi ha gia' perso.
static void loadCompagniTurni(int tLato, MugenDefScript* tScript) {
	if (getModoSquadra(tLato) != SQUADRA_TURNI) return;
	const auto gruppo = gruppoSquadra(tScript, tLato, "face");
	const auto scala = getScalaBarre();
	const auto p = "p" + std::to_string(tLato + 1) + ".teammate.";
	auto posizione = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), (p + "pos").c_str(), Vector3D(0, 0, 0)) * scala;
	const auto passo = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), (p + "spacing").c_str(), Vector3D(0, 0, 0)) * scala;
	const auto& membri = getMembriSquadra(tLato);
	const auto turno = getTurno(tLato);
	for (int k = 1; k < int(membri.size()); k++) {
		const auto chi = (turno + k) % int(membri.size()); // prima i prossimi, poi gli sconfitti
		gFightUIData.mCompagni.emplace_back();
		auto& c = gFightUIData.mCompagni.back();
		c.mSconfitto = chi < turno;
		c.mPosizione = posizione;
		c.mPosizione.z = UI_BASE_Z;
		c.mPosizione.z = leggiProfonditaBarre(tScript, gruppo.c_str(), (p + "bg0").c_str(), 1, 0);

		MugenDefScript script;
		loadMugenDefScript(&script, membri[chi]);
		std::string cartella;
		getPathToFile(cartella, membri[chi].c_str());
		const auto immagini = cartella + getSTLMugenDefStringOrDefault(&script, "files", "sprite", "");
		const auto larghezza = getMugenDefVectorIOrDefault(&script, "info", "localcoord", Vector3DI(320, 240, 0)).x;
		unloadMugenDefScript(&script);
		c.mImmagini = loadMugenSpriteFilePortraits(immagini.c_str(), 0, "");

		const auto aggiungi = [&](MugenAnimation* tAnimazione, int tPosseduta, MugenSpriteFile* tImmagini, const std::string& tNome, float tZ, float tScalaExtra) {
			auto dove = getMugenDefVectorOrDefault(tScript, gruppo.c_str(), (p + tNome + ".offset").c_str(), Vector3D(0, 0, 0)) * scala;
			dove.x += c.mPosizione.x;
			dove.y += c.mPosizione.y;
			dove.z = c.mPosizione.z + tZ * 0.1f;
			const auto e = addMugenAnimation(tAnimazione, tImmagini, dove);
			setMugenAnimationBaseDrawScale(e, scala * tScalaExtra);
			setMugenAnimationDrawScale(e, getMugenDefVector2DOrDefault(tScript, gruppo.c_str(), (p + tNome + ".scale").c_str(), Vector2D(1, 1)));
			if (getMugenDefIntegerOrDefault(tScript, gruppo.c_str(), (p + tNome + ".facing").c_str(), 1) == -1) setMugenAnimationFaceDirection(e, 0);
			if (tPosseduta) c.mAnimazioni.push_back(tAnimazione);
		};
		const auto sfondo = getMugenDefVector2DIOrDefault(tScript, gruppo.c_str(), (p + "bg0.spr").c_str(), Vector2DI(-1, -1));
		aggiungi(createOneFrameMugenAnimationForSprite(sfondo.x, sfondo.y), 1, &gFightUIData.mFightSprites, "bg0", 0, 1);
		const auto volto = getMugenDefVector2DIOrDefault(tScript, gruppo.c_str(), (p + "face.spr").c_str(), Vector2DI(9000, 0));
		aggiungi(createOneFrameMugenAnimationForSprite(volto.x, volto.y), 1, &c.mImmagini, "face", 1, getDreamUICoordinateP() / float(larghezza));
		const auto ko = getMugenDefIntegerOrDefault(tScript, gruppo.c_str(), (p + "ko.anim").c_str(), -1);
		if (c.mSconfitto && ko >= 0) aggiungi(getMugenAnimation(&gFightUIData.mFightAnimations, ko), 0, &gFightUIData.mFightSprites, "ko", 2, 1);
		posizione = posizione + passo;
	}
}

static void unloadCompagniTurni() {
	for (auto& c : gFightUIData.mCompagni) {
		for (auto a : c.mAnimazioni) destroyMugenAnimation(a);
		unloadMugenSpriteFile(&c.mImmagini);
	}
	gFightUIData.mCompagni.clear();
}

static void loadPlayerUIs(MugenDefScript* tScript) {
	int i;
	for (i = 0; i < 2; i++) {
		loadSingleCombo(i, tScript);
		loadSingleHealthBar(i, tScript);
		loadSinglePowerBar(i, tScript);
		loadSingleFace(i, tScript);
		loadSingleName(i, tScript);
		loadSingleWinIcon(i, tScript);
		setDreamLifeBarPercentage(getRootPlayer(i), getPlayerLifePercentage(getRootPlayer(i)));
		setDreamPowerBarPercentage(getRootPlayer(i), 0, 0);
		loadCompagniTurni(i, tScript);
	}
	for (i = 2; i < POSTI_MASSIMI; i++) {
		if (!isPostoInCampo(i)) continue;
		loadSingleHealthBar(i, tScript);
		loadSingleFace(i, tScript);
		loadSingleName(i, tScript);
		setDreamLifeBarPercentage(getRootPlayer(i), getPlayerLifePercentage(getRootPlayer(i)));
	}
	allineaBarre();
}

static void playDisplayText(int* oTextID, const char* tText, const Position& tPosition, const Vector3DI& tFont, int tTime);

static void loadTimer(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "time", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIComponentWithFullComponentName(tScript, &gFightUIData.mFightSprites, &gFightUIData.mFightAnimations, basePosition, "time", "bg", 0, &gFightUIData.mTime.mBGAnimation, &gFightUIData.mTime.mOwnsBGAnimation, &gFightUIData.mTime.mBGAnimationElement, &gFightUIData.mTime.mBGPosition, coordinateScale, 1.0);

	gFightUIData.mTime.mPosition = getMugenDefVectorOrDefault(tScript, "time", "counter.offset", Vector3D(0, 0, 0)) * coordinateScale;
	gFightUIData.mTime.mPosition.z = 0;
	gFightUIData.mTime.mPosition = vecAdd(gFightUIData.mTime.mPosition, basePosition);
	// Il cronometro sta dietro agli sfondi delle mosse, come le barre senza layerno.
	gFightUIData.mTime.mPosition.z = leggiProfonditaBarre(tScript, "time", "counter", 10, 0);

	gFightUIData.mTime.mFramesPerCount = getMugenDefIntegerOrDefault(tScript, "time", "framespercount", 60);

	gFightUIData.mTime.mIsActive = 0;

	gFightUIData.mTime.mFont = getMugenDefVectorIOrDefault(tScript, "time", "counter.font", Vector3DI(-1, 0, 0));

	playDisplayText(&gFightUIData.mTime.mTextID, "99", gFightUIData.mTime.mPosition, gFightUIData.mTime.mFont, 0);
	setMugenTextScale(gFightUIData.mTime.mTextID, coordinateScale * leggiScalaTesto(tScript, "time", "counter"));
	
	gFightUIData.mTime.mTimerFreezeFlag = 0;
	resetDreamTimer();
}

static void loadRound(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0,0,0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	gFightUIData.mRound.mTime = getMugenDefIntegerOrDefault(tScript, "round", "round.time", 0);
	gFightUIData.mRound.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "round.default.displaytime", isMugenDefVariable(tScript, "round", "round.default.anim") ? -1 : 0);
	gFightUIData.mRound.mSoundTime = getMugenDefIntegerOrDefault(tScript, "round", "round.sndtime", 0);

	if (isMugenDefVariable(tScript, "round", "round.default.anim")) {
		gFightUIData.mRound.mHasDefaultAnimation = 1;
		loadSingleUIComponentWithFullComponentNameForStorageAndReturnIfLegit(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "round.default", 1, &gFightUIData.mRound.mDefaultAnimation, &gFightUIData.mRound.mOwnsDefaultAnimation, &gFightUIData.mRound.mPosition, &gFightUIData.mRound.mDefaultFaceDirection, &gFightUIData.mRound.mDefaultScale, coordinateScale);
	}
	else {
		gFightUIData.mRound.mHasDefaultAnimation = 0;
		loadSingleUITextWithFullComponentNameForStorage(tScript, basePosition, "round", "round.default", 1, &gFightUIData.mRound.mPosition, 1, gFightUIData.mRound.mText, &gFightUIData.mRound.mFont, coordinateScale);
	}


	int i;
	for (i = 0; i < 9; i++) {
		char name[1024];
		sprintf(name, "round%d.anim", i + 1);
		if (!isMugenDefVariable(tScript, "round", name)) {
			gFightUIData.mRound.mHasCustomRoundAnimation[i] = 0;
		}
		else {
			gFightUIData.mRound.mHasCustomRoundAnimation[i] = 1;
			sprintf(name, "round%d", i + 1);
			loadSingleUIComponentWithFullComponentNameForStorageAndReturnIfLegit(tScript, &gFightUIData.mFightAnimations, basePosition, "round", name, 1, &gFightUIData.mRound.mCustomRoundAnimations[i], &gFightUIData.mRound.mOwnsCustomRoundAnimations[i], &gFightUIData.mRound.mCustomRoundPositions[i], &gFightUIData.mRound.mCustomRoundFaceDirection[i], &gFightUIData.mRound.mCustomRoundScale[i], coordinateScale);
		}

		sprintf(name, "round%d.snd", i + 1);
		if (!isMugenDefVariable(tScript, "round", name)) {
			gFightUIData.mRound.mHasRoundSound[i] = 0;
		}
		else {
			gFightUIData.mRound.mHasRoundSound[i] = 1;
			gFightUIData.mRound.mRoundSounds[i] = getMugenDefVector2DIVariable(tScript, "round", name);
		}
	}

	gFightUIData.mRound.mIsActive = 0;
	gFightUIData.mRound.mIsDisplayingRound = 0;
}

static int loadSingleUIDuplicateComponentWithFullComponentNameForStorage(MugenDefScript* tScript, MugenAnimations* tAnimations, const Position& tBasePosition, const char* tGroupName, const char* tComponentName, float tZ, int* oIsAnimation, MugenAnimation** oAnimation, int* oOwnsAnimation, Position* oPosition, int* oFaceDirection, Vector2D* oScale, int tIsReadingText, char* tText, Vector3DI* oFontData, float tCoordinateScale)
{
	*oIsAnimation = isSingleUIAnimComponent(tScript, tGroupName, tComponentName);
	if(*oIsAnimation)
	{
		return loadSingleUIComponentWithFullComponentNameForStorageAndReturnIfLegit(tScript, tAnimations, tBasePosition, tGroupName, tComponentName, tZ, oAnimation, oOwnsAnimation, oPosition, oFaceDirection, oScale, tCoordinateScale);
	}
	else
	{
		loadSingleUITextWithFullComponentNameForStorage(tScript, tBasePosition, tGroupName, tComponentName, tZ, oPosition, tIsReadingText, tText, oFontData, tCoordinateScale);
		return 1;
	}
}

static void loadFight(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "fight", 1, &gFightUIData.mFight.mIsAnimation, &gFightUIData.mFight.mAnimation, &gFightUIData.mFight.mOwnsAnimation, &gFightUIData.mFight.mPosition, &gFightUIData.mFight.mFaceDirection, &gFightUIData.mFight.mScale, 1, gFightUIData.mFight.mText, &gFightUIData.mFight.mFont, coordinateScale);
	gFightUIData.mFight.mTime = getMugenDefIntegerOrDefault(tScript, "round", "fight.time", 0);
	gFightUIData.mFight.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "fight.displaytime", gFightUIData.mFight.mIsAnimation ? -1 : 0);
	gFightUIData.mFight.mSoundTime = getMugenDefIntegerOrDefault(tScript, "round", "fight.sndtime", 0);
	gFightUIData.mFight.mHasSound = isMugenDefVector2DIVariable(tScript, "round", "fight.snd");
	if (gFightUIData.mFight.mHasSound) {
		gFightUIData.mFight.mSound = getMugenDefVector2DIOrDefault(tScript, "round", "fight.snd", Vector2DI(1, 0));
	}

	gFightUIData.mFight.mIsActive = 0;
	gFightUIData.mFight.mIsDisplayingFight = 0;
}

static void loadKO(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "ko", 1, &gFightUIData.mKO.mIsAnimation, &gFightUIData.mKO.mAnimation, &gFightUIData.mKO.mOwnsAnimation, &gFightUIData.mKO.mPosition, &gFightUIData.mKO.mFaceDirection, &gFightUIData.mKO.mScale, 1, gFightUIData.mKO.mText, &gFightUIData.mKO.mFont, coordinateScale);
	gFightUIData.mKO.mTime = getMugenDefIntegerOrDefault(tScript, "round", "ko.time", 0);
	gFightUIData.mKO.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "ko.displaytime", gFightUIData.mKO.mIsAnimation ? -1 : 0);
	gFightUIData.mKO.mSoundTime = getMugenDefIntegerOrDefault(tScript, "round", "ko.sndtime", 0);
	gFightUIData.mKO.mHasSound = isMugenDefVector2DIVariable(tScript, "round", "ko.snd");
	if (gFightUIData.mKO.mHasSound) {
		gFightUIData.mKO.mSound = getMugenDefVector2DIOrDefault(tScript, "round", "ko.snd", Vector2DI(-1, 0));
	}
	gFightUIData.mKO.mIsActive = 0;
	gFightUIData.mKO.mIsDisplaying = 0;
}

static void loadDKO(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "dko", 1, &gFightUIData.mDKO.mIsAnimation, &gFightUIData.mDKO.mAnimation, &gFightUIData.mDKO.mOwnsAnimation, &gFightUIData.mDKO.mPosition, &gFightUIData.mDKO.mFaceDirection, &gFightUIData.mDKO.mScale, 1, gFightUIData.mDKO.mText, &gFightUIData.mDKO.mFont, coordinateScale);

	gFightUIData.mDKO.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "dko.displaytime", gFightUIData.mDKO.mIsAnimation ? -1 : 0);

	gFightUIData.mDKO.mHasSound = isMugenDefVector2DIVariable(tScript, "round", "dko.snd");
	if (gFightUIData.mDKO.mHasSound) {
		gFightUIData.mDKO.mSound = getMugenDefVector2DIOrDefault(tScript, "round", "dko.snd", Vector2DI(1, 0));
	}

	gFightUIData.mDKO.mIsActive = 0;
	gFightUIData.mDKO.mIsDisplaying = 0;
}

static void loadTO(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "to", 1, &gFightUIData.mTO.mIsAnimation, &gFightUIData.mTO.mAnimation, &gFightUIData.mTO.mOwnsAnimation, &gFightUIData.mTO.mPosition, &gFightUIData.mTO.mFaceDirection, &gFightUIData.mTO.mScale, 1, gFightUIData.mTO.mText, &gFightUIData.mTO.mFont, coordinateScale);

	gFightUIData.mTO.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "to.displaytime", gFightUIData.mTO.mIsAnimation ? -1 : 0);

	gFightUIData.mTO.mHasSound = isMugenDefVector2DIVariable(tScript, "round", "to.snd");
	if (gFightUIData.mTO.mHasSound) {
		gFightUIData.mTO.mSound = getMugenDefVector2DIOrDefault(tScript, "round", "to.snd", Vector2DI(1, 0));
	}

	gFightUIData.mTO.mIsActive = 0;
	gFightUIData.mTO.mIsDisplaying = 0;
}

static void loadWinDisplay(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "win", 1, &gFightUIData.mWin.mIsAnimation, &gFightUIData.mWin.mAnimation, &gFightUIData.mWin.mOwnsAnimation, &gFightUIData.mWin.mPosition, &gFightUIData.mWin.mFaceDirection, &gFightUIData.mWin.mScale, 1, gFightUIData.mWin.mText, &gFightUIData.mWin.mFont, coordinateScale);
	gFightUIData.mWin.mTime = getMugenDefIntegerOrDefault(tScript, "round", "win.time", 0);
	gFightUIData.mWin.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "win.displaytime", gFightUIData.mWin.mIsAnimation ? -1 : 0);

	gFightUIData.mWin.mIsActive = 0;
	gFightUIData.mWin.mIsDisplaying = 0;
}

static void loadDrawDisplay(MugenDefScript* tScript) {
	const auto coordinateScale = getScreenSize().x / float(getDreamUICoordinateP());
	Position basePosition;
	basePosition = getMugenDefVectorOrDefault(tScript, "round", "pos", Vector3D(0, 0, 0));
	basePosition *= coordinateScale;
	basePosition.z = UI_BASE_Z;

	loadSingleUIDuplicateComponentWithFullComponentNameForStorage(tScript, &gFightUIData.mFightAnimations, basePosition, "round", "draw", 1, &gFightUIData.mDraw.mIsAnimation, &gFightUIData.mDraw.mAnimation, &gFightUIData.mDraw.mOwnsAnimation, &gFightUIData.mDraw.mPosition, &gFightUIData.mDraw.mFaceDirection, &gFightUIData.mDraw.mScale, 1, gFightUIData.mDraw.mText, &gFightUIData.mDraw.mFont, coordinateScale);

	gFightUIData.mDraw.mDisplayTime = getMugenDefIntegerOrDefault(tScript, "round", "draw.displaytime", gFightUIData.mDraw.mIsAnimation ? -1 : 0);

	gFightUIData.mDraw.mIsActive = 0;
	gFightUIData.mDraw.mIsDisplaying = 0;
}

static void loadControl(MugenDefScript* tScript) {
	gFightUIData.mControl.mControlReturnTime = getMugenDefIntegerOrDefault(tScript, "round", "ctrl.time", 0);

	gFightUIData.mControl.mIsCountingDownControl = 0;
}

static void loadSlow(MugenDefScript* tScript) {
	gFightUIData.mSlow.mTime = getMugenDefIntegerOrDefault(tScript, "round", "slow.time", 0);
}

static void loadStart(MugenDefScript* tScript) {
	gFightUIData.mStart.mWaitTime = getMugenDefIntegerOrDefault(tScript, "round", "start.waittime", 0);
}

static void loadOver(MugenDefScript* tScript) {
	gFightUIData.mOver.mWaitTime = getMugenDefIntegerOrDefault(tScript, "round", "over.waittime", 0);
	gFightUIData.mOver.mHitTime = getMugenDefIntegerOrDefault(tScript, "round", "over.hittime", 0);
	gFightUIData.mOver.mWinTime = getMugenDefIntegerOrDefault(tScript, "round", "over.wintime", 0);
	gFightUIData.mOver.mTime = getMugenDefIntegerOrDefault(tScript, "round", "over.time", 0);
}

static int gPareggiMassimi = 1; // match.maxdrawgames, -1 = senza limite

int getPareggiMassimi() {
	return gPareggiMassimi;
}

static void loadMatch(MugenDefScript* tScript) {
	const auto wins = getMugenDefIntegerOrDefault(tScript, "round", "match.wins", 2);
	if (!hasCustomRoundsToWinAmount()) {
		setRoundsToWin(wins);
	}
	gPareggiMassimi = getMugenDefIntegerOrDefault(tScript, "round", "match.maxdrawgames", 1);
}

static void loadHitSparks() {
	gFightUIData.mHitSparks.clear();
}

static void loadContinue(MugenDefScript* tScript) {
	gFightUIData.mContinue.mIsEnabled = getMugenDefIntegerOrDefault(tScript, "continue", "enabled", 1);
	gFightUIData.mContinue.mContinueTextPosition = getMugenDefVector2DOrDefault(tScript, "continue", "continue.pos", Vector2D(160, 100));
	gFightUIData.mContinue.mContinueText = getSTLMugenDefStringOrDefault(tScript, "continue", "continue.text", "Continue?");
	gFightUIData.mContinue.mContinueFont = getMugenDefVectorIOrDefault(tScript, "continue", "continue.font", Vector3DI(-1, 0, 0));
	gFightUIData.mContinue.mCounterTextPosition = getMugenDefVector2DOrDefault(tScript, "continue", "counter.pos", Vector2D(160, 120));
	gFightUIData.mContinue.mCounterFont = getMugenDefVectorIOrDefault(tScript, "continue", "counter.font", Vector3DI(-1, 0, 0));
	gFightUIData.mContinue.mCounterStartValue = getMugenDefIntegerOrDefault(tScript, "continue", "counter.value", 10);
	gFightUIData.mContinue.mCounterDuration = getMugenDefIntegerOrDefault(tScript, "continue", "counter.duration", 60);

	gFightUIData.mContinue.mIsActive = 0;
}

static void loadEnvironmentColorEffects() {
	gFightUIData.mEnvironmentEffects.mWhiteTexture = getEmptyWhiteTexture();
	gFightUIData.mEnvironmentEffects.mAnimationElement = playOneFrameAnimationLoop(Vector3D(0, 0, 0), &gFightUIData.mEnvironmentEffects.mWhiteTexture);
	setAnimationScale(gFightUIData.mEnvironmentEffects.mAnimationElement, Vector3D(0, 0, 0), Vector3D(0, 0, 0));

	gFightUIData.mEnvironmentEffects.mIsActive = 0;
}

static void loadEnvironmentShakeEffects() {
	gFightUIData.mEnvironmentShake.mIsActive = 0;
}

static void loadFightUI(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();

	char defPath[1024];
	MugenDefScript script; 
	loadFightDefScript(&script, defPath);
	loadFightDefFilesFromScript(&script, defPath);
	loadFightFX(&script);
	loadPlayerUIs(&script);
	loadTimer(&script);
	loadRound(&script);
	loadFight(&script);
	loadKO(&script);
	loadDKO(&script);
	loadTO(&script);
	loadWinDisplay(&script);
	loadDrawDisplay(&script);
	loadControl(&script);
	loadSlow(&script);
	loadStart(&script);
	loadOver(&script);
	loadMatch(&script);
	loadContinue(&script);
	if (getGameMode() == GAME_MODE_OSU) {
		loadOsuParametersFromScript(&script, defPath);
	}
	unloadMugenDefScript(&script);

	loadHitSparks();
	loadEnvironmentColorEffects();
	loadEnvironmentShakeEffects();
}

static void unloadSingleUIComponent(MugenAnimation* tAnimation, int tOwnsAnimation) {
	if (!tOwnsAnimation) return;
	destroyMugenAnimation(tAnimation);
}

static void unloadSingleOptionalUIComponent(MugenAnimation* tAnimation, int tOwnsAnimation, MugenAnimationHandlerElement* tAnimationElement) {
	if (tAnimationElement == NULL) return;
	unloadSingleUIComponent(tAnimation, tOwnsAnimation);
}

static void unloadFightDefFiles() {
	unloadMugenSpriteFile(&gFightUIData.mFightSprites);
	unloadMugenAnimationFile(&gFightUIData.mFightAnimations);
	unloadMugenSpriteFile(&gFightUIData.mFightFXSprites);
	unloadMugenAnimationFile(&gFightUIData.mFightFXAnimations);

	unloadMugenSoundFile(&gFightUIData.mFightSounds);
	unloadMugenSoundFile(&gFightUIData.mCommonSounds);
}

static void unloadSingleHealthBar(int i) {
	HealthBar* bar = &gFightUIData.mHealthBars[i];

	unloadSingleOptionalUIComponent(bar->mBG0Animation, bar->mOwnsBG0Animation, bar->mBG0AnimationElement);
	unloadSingleOptionalUIComponent(bar->mBG1Animation, bar->mOwnsBG1Animation, bar->mBG1AnimationElement);
	unloadSingleOptionalUIComponent(bar->mBG2Animation, bar->mOwnsBG2Animation, bar->mBG2AnimationElement);
	unloadSingleOptionalUIComponent(bar->mMidAnimation, bar->mOwnsMidAnimation, bar->mMidAnimationElement);
	unloadSingleOptionalUIComponent(bar->mFrontAnimation, bar->mOwnsFrontAnimation, bar->mFrontAnimationElement);
}

static void unloadSinglePowerBar(int i) {
	PowerBar* bar = &gFightUIData.mPowerBars[i];

	unloadSingleOptionalUIComponent(bar->mBG0Animation, bar->mOwnsBG0Animation, bar->mBG0AnimationElement);
	unloadSingleOptionalUIComponent(bar->mBG1Animation, bar->mOwnsBG1Animation, bar->mBG1AnimationElement);
	unloadSingleOptionalUIComponent(bar->mMidAnimation, bar->mOwnsMidAnimation, bar->mMidAnimationElement);
	unloadSingleOptionalUIComponent(bar->mFrontAnimation, bar->mOwnsFrontAnimation, bar->mFrontAnimationElement);
}

static void unloadSingleFace(int i) {
	Face* face = &gFightUIData.mFaces[i];

	unloadSingleOptionalUIComponent(face->mBGAnimation, face->mOwnsBGAnimation, face->mBGAnimationElement);
	unloadSingleOptionalUIComponent(face->mBG0Animation, face->mOwnsBG0Animation, face->mBG0AnimationElement);
	unloadSingleOptionalUIComponent(face->mBG1Animation, face->mOwnsBG1Animation, face->mBG1AnimationElement);
	unloadSingleOptionalUIComponent(face->mFaceAnimation, face->mOwnsFaceAnimation, face->mFaceAnimationElement);
}

static void unloadSingleName(int i) {
	DisplayName* displayName = &gFightUIData.mDisplayName[i];

	unloadSingleOptionalUIComponent(displayName->mBGAnimation, displayName->mOwnsBGAnimation, displayName->mBGAnimationElement);
}

static void unloadSingleWinIcon(int i) {
	WinIcon* winIcon = &gFightUIData.mWinIcons[i];

	int j;
	for (j = 0; j < winIcon->mIconAmount; j++) {
		destroyMugenAnimation(winIcon->mIconAnimations[j]);

		if (winIcon->mHasIsPerfectIcon[j]) {
			destroyMugenAnimation(winIcon->mPerfectIconAnimations[j]);
		}
	}

	freeMemory(winIcon->mIconAnimationElements);
	freeMemory(winIcon->mIconAnimations);
	freeMemory(winIcon->mHasIsPerfectIcon);
	freeMemory(winIcon->mPerfectIconAnimations);
	freeMemory(winIcon->mPerfectIconAnimationElements);
}

static void unloadPlayerUIs() {
	int i;
	for (i = 0; i < 2; i++) {
		unloadSingleHealthBar(i);
		unloadSinglePowerBar(i);
		unloadSingleFace(i);
		unloadSingleName(i);
		unloadSingleWinIcon(i);
	}
	for (i = 2; i < POSTI_MASSIMI; i++) {
		if (!isPostoInCampo(i)) continue;
		unloadSingleHealthBar(i);
		unloadSingleFace(i);
		unloadSingleName(i);
	}
	unloadCompagniTurni();
}

static void unloadTimer() {
	unloadSingleOptionalUIComponent(gFightUIData.mTime.mBGAnimation, gFightUIData.mTime.mOwnsBGAnimation, gFightUIData.mTime.mBGAnimationElement);
}

static void unloadRound() {
	if (gFightUIData.mRound.mHasDefaultAnimation) {
		gFightUIData.mRound.mHasDefaultAnimation = 1;
		unloadSingleUIComponent(gFightUIData.mRound.mDefaultAnimation, gFightUIData.mRound.mOwnsDefaultAnimation);
	}

	int i;
	for (i = 0; i < 9; i++) {
		if (gFightUIData.mRound.mHasCustomRoundAnimation[i]) {
			unloadSingleUIComponent(gFightUIData.mRound.mCustomRoundAnimations[i], gFightUIData.mRound.mOwnsCustomRoundAnimations[i]);
		}
	}
}

static void unloadSingleUIComponentDuplicate(int tIsAnimation, MugenAnimation* tAnimation, int tOwnsAnimation)
{
	if (!tIsAnimation) return;
	unloadSingleUIComponent(tAnimation, tOwnsAnimation);
}

static void unloadFight() {
	unloadSingleUIComponentDuplicate(gFightUIData.mFight.mIsAnimation, gFightUIData.mFight.mAnimation, gFightUIData.mFight.mOwnsAnimation);
}

static void unloadKO() {	
	unloadSingleUIComponentDuplicate(gFightUIData.mKO.mIsAnimation, gFightUIData.mKO.mAnimation, gFightUIData.mKO.mOwnsAnimation);
}

static void unloadHitSparks() {
	gFightUIData.mHitSparks.clear();
}


static void unloadFightUI(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();

	unloadFightDefFiles();
	unloadPlayerUIs();
	unloadTimer();
	unloadRound();
	unloadFight();
	unloadKO();

	unloadHitSparks();
}

static int updateSingleHitSpark(void* tCaller, HitSpark& tData) {
	(void)tCaller;

	HitSpark* e = &tData;

	if (!getMugenAnimationRemainingAnimationTime(e->mAnimationElement)) {
		removeMugenAnimation(e->mAnimationElement);
		return 1;
	}

	return 0;
}

static void updateHitSparks() {
	stl_list_remove_predicate(gFightUIData.mHitSparks, updateSingleHitSpark);
}

static void setBarToPercentage(MugenAnimationHandlerElement* tAnimationElement, const Vector2D& tRange, float tPercentage) {
	// L'intervallo e' nelle misure delle barre, a partire dalla posizione della barra; a scala e specchio pensa il ritaglio.
	const auto centro = (getMugenAnimationPosition(tAnimationElement) + *getMugenAnimationBasePosition(tAnimationElement)).x;
	const auto inizio = centro + tRange.x * getScalaBarre();
	const auto fine = inizio + (tRange.y - tRange.x) * tPercentage * getScalaBarre();
	setMugenAnimationConstraintRectangle(tAnimationElement, GeoRectangle2D(std::min(inizio, fine), -INF / 2, std::fabs(fine - inizio), INF));
	setMugenAnimationRectangleWidth(tAnimationElement, (tPercentage > 1e-3) ? 100000 : 0); // barra vuota: niente ultimo puntino
}

// Avvicina tValore a tMeta: ogni fotogramma una parte della distanza piu' un passo fisso.
static float insegui(float tValore, float tMeta, float tParte, float tPasso) {
	const auto distanza = std::fabs(tMeta - tValore);
	if (distanza <= distanza * tParte + tPasso) return tMeta;
	const auto passo = distanza * tParte + tPasso;
	return tMeta > tValore ? tValore + passo : tValore - passo;
}

// Velocita' delle barre misurate sull'originale fotogramma per fotogramma (strumenti/leggi-barre.py).
static void updateSingleHealthBar(int i) {
	HealthBar* bar = &gFightUIData.mHealthBars[i];

	if (bar->mFrontPercentage != bar->mPercentage) {
		if (bar->mPercentage > bar->mFrontPercentage) bar->mFrontPercentage = insegui(bar->mFrontPercentage, bar->mPercentage, 0, 0.04f);
		else bar->mFrontPercentage = insegui(bar->mFrontPercentage, bar->mPercentage, 0.0975f, 0.0094f);
		if (bar->mFrontAnimationElement) setBarToPercentage(bar->mFrontAnimationElement, bar->mHealthRangeX, bar->mFrontPercentage);
	}

	// Il rosso parte quando la vita ha finito di scendere e il lottatore non e' piu' sotto colpo; dopo il KO, col tempo della vittoria.
	auto rosso = bar->mDisplayedPercentage;
	if (rosso < bar->mFrontPercentage) rosso = bar->mFrontPercentage;
	else if (rosso > bar->mFrontPercentage && bar->mFrontPercentage == bar->mPercentage) {
		const auto sottoColpo = getPlayerStateMoveType(getRootPlayer(i)) == MUGEN_STATE_MOVE_TYPE_BEING_HIT;
		if (!sottoColpo || getTempoFineRound() >= gFightUIData.mWin.mTime) rosso = insegui(rosso, bar->mFrontPercentage, 0.1f, 0.0003f);
	}
	if (rosso != bar->mDisplayedPercentage) {
		bar->mDisplayedPercentage = rosso;
		if (bar->mMidAnimationElement) setBarToPercentage(bar->mMidAnimationElement, bar->mHealthRangeX, rosso);
	}
}

// Il numero del livello sale quando ci arriva la barra visibile (appena prima: 2,5% della barra), ma scende subito (sonda "livelli2").
static void updateLivelloEnergia(PowerBar* bar) {
	const auto raggiunto = int((bar->mFrontPercentage + 0.025f) * bar->mLivelliMassimi);
	const auto livello = min(bar->mLivelloVero, bar->mFrontPercentage < bar->mPercentage ? raggiunto : bar->mLivelloVero);
	if (livello == bar->mLevel || !bar->mFrontAnimationElement) return;

	if (livello >= 1 && livello <= 9 && livello > bar->mLevel && bar->mHasLevelSound[livello - 1]) {
		tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, bar->mLevelSounds[livello - 1].x, bar->mLevelSounds[livello - 1].y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
	}
	sprintf(bar->mCounterText, "%d", livello);
	changeMugenText(bar->mCounterTextID, bar->mCounterText);
	bar->mLevel = livello;
}

static void updateSinglePowerBar(int i) {
	PowerBar* bar = &gFightUIData.mPowerBars[i];
	updateLivelloEnergia(bar);
	if (bar->mFrontPercentage == bar->mPercentage) return;
	bar->mFrontPercentage = insegui(bar->mFrontPercentage, bar->mPercentage, 0.05f, 0.0045f);
	if (bar->mFrontAnimationElement) setBarToPercentage(bar->mFrontAnimationElement, bar->mPowerRangeX, bar->mFrontPercentage);
}

static float calculateShake(int t, float tPhaseOffset, float tFrequency, int tAmplitude) {
	return std::sin(tPhaseOffset + t * (tFrequency / 360.0f) * 2.0f * (float)M_PI) * tAmplitude;
}

// Misurato con la sonda "conto": la cifra non tremola nemmeno con "counter.shake = 1"; entra coprendo ogni fotogramma un settimo della strada che manca, esce a velocita' fissa.
static void updateSingleComboMovement(int i) {
	Combo* combo = &gFightUIData.mCombos[i];

	if (combo->mIsActive) {
		combo->mCurrentX += (combo->mPosition.x - combo->mCurrentX) / 7;
	}
	else {
		const auto passo = 2.25f * getScreenSize().x / 320.0f;
		if (combo->mStartX < combo->mPosition.x) combo->mCurrentX = max(combo->mCurrentX - passo, combo->mStartX);
		else combo->mCurrentX = min(combo->mCurrentX + passo, combo->mStartX);
	}
	
	setComboPosition(i);
}

static void updateSingleComboActivity(int i) {
	Combo* combo = &gFightUIData.mCombos[i];
	if (!combo->mIsActive) return;

	combo->mDisplayNow++;
	// scaduto il tempo resta comunque finche' l'avversario e' sotto colpo (sonda "conto")
	// o, se e' K.O., finche' non arriva a terra per sempre nello stato 5150 (sonda "contofine")
	const auto avversario = getPlayerOtherPlayer(getRootPlayer(i));
	if (combo->mDisplayNow >= combo->mDisplayTime && (getPlayerStateMoveType(avversario) != MUGEN_STATE_MOVE_TYPE_BEING_HIT || getPlayerState(avversario) == 5150)) {
		combo->mIsActive = 0;
	}
}

static void updateSingleCombo(int i) {
	updateSingleComboMovement(i);
	updateSingleComboActivity(i);
}

static void updateUISide() {
	int i;
	for (i = 0; i < 2; i++) {
		updateSingleHealthBar(i);
		updateSinglePowerBar(i);
		updateSingleCombo(i);
		if (isPostoInCampo(i + 2)) updateSingleHealthBar(i + 2);
	}
}

static void playDisplayAnimation(MugenAnimationHandlerElement** oAnimationElement, MugenAnimation* tAnimation, Position* tBasePosition, int tFaceDirection, const Vector2D& tScale, int tStartTime) {
	*oAnimationElement = addMugenAnimation(tAnimation, &gFightUIData.mFightSprites, Vector3D(0,0,0));
	setMugenAnimationBasePosition(*oAnimationElement, tBasePosition);

	if (tFaceDirection == -1) {
		setMugenAnimationFaceDirection(*oAnimationElement, 0);
	}
	setMugenAnimationBaseDrawScale(*oAnimationElement, getScalaBarre());
	setMugenAnimationDrawScale(*oAnimationElement, tScale);

	if (tStartTime > 0) {
		pauseMugenAnimation(*oAnimationElement);
		setMugenAnimationVisibility(*oAnimationElement, 0);
	}
}

static void removeDisplayedAnimation(MugenAnimationHandlerElement* tAnimationElement) {
	removeMugenAnimation(tAnimationElement);
}

static void playDisplayText(int* oTextID, const char* tText, const Position& tPosition, const Vector3DI& tFont, int tStartTime) {
	*oTextID = addMugenText(tText, tPosition, tFont.x);
	setMugenTextColor(*oTextID, getMugenTextColorFromMugenTextColorIndex(tFont.y));
	setMugenTextAlignment(*oTextID, getMugenTextAlignmentFromMugenAlignmentIndex(tFont.z));
	setMugenTextScale(*oTextID, getScalaBarre());

	if (tStartTime > 0) {
		setMugenTextVisibility(*oTextID, 0);
	}
}

static void removeDisplayedText(int tTextID) {
	removeMugenText(tTextID);
}

static void updateRoundSound() {
	int round = gFightUIData.mRound.mRoundIndex;
	if (gFightUIData.mRound.mDisplayNow >= (gFightUIData.mRound.mTime + gFightUIData.mRound.mSoundTime) && gFightUIData.mRound.mHasRoundSound[round] && !gFightUIData.mRound.mHasPlayedSound) {
		tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, gFightUIData.mRound.mRoundSounds[round].x, gFightUIData.mRound.mRoundSounds[round].y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
		gFightUIData.mRound.mHasPlayedSound = 1;
	}
}

static void removeRoundDisplay() {
	if (gFightUIData.mRound.mHasActiveAnimation) {
		removeDisplayedAnimation(gFightUIData.mRound.mAnimationElement);
	}
	else {
		removeDisplayedText(gFightUIData.mRound.mTextID);
	}
}

static void updateAnimationStart(MugenAnimationHandlerElement* e, int tNow, int tTime) {
	if (tNow < tTime) return;
	setMugenAnimationVisibility(e, 1);
	unpauseMugenAnimation(e);
}

static void updateTextStart(int tID, int tNow, int tTime) {
	if (tNow < tTime) return;
	setMugenTextVisibility(tID, 1);
}

static void updateRoundStart() {
	if (!gFightUIData.mRound.mIsDisplayingRound) return;

	if (gFightUIData.mRound.mHasActiveAnimation) {
		updateAnimationStart(gFightUIData.mRound.mAnimationElement, gFightUIData.mRound.mDisplayNow, gFightUIData.mRound.mTime);
	}
	else {
		updateTextStart(gFightUIData.mRound.mTextID, gFightUIData.mRound.mDisplayNow, gFightUIData.mRound.mTime);
	}
}

#define ROUND_FINISH_TICK_COUNT 69 // misurato con la sonda "inizio2": 70 fotogrammi da roundstate 1 a roundstate 2
static void updateRoundFinishLogic() {
	if (gFightUIData.mRound.mIsActive && gFightUIData.mRound.mDisplayNow >= ROUND_FINISH_TICK_COUNT) { 

		gFightUIData.mRound.mCB();
		gFightUIData.mRound.mIsActive = 0;
	}
}

static void updateRoundFinishDisplay() {
	if (!gFightUIData.mRound.mIsDisplayingRound) return;
	auto finita = gFightUIData.mRound.mDisplayNow >= gFightUIData.mRound.mTime + gFightUIData.mRound.mDisplayTime;
	if (gFightUIData.mRound.mDisplayTime == -1 && gFightUIData.mRound.mHasActiveAnimation) {
		// senza "displaytime" la scritta resta finche' dura la sua animazione
		const auto e = gFightUIData.mRound.mAnimationElement;
		finita = !getMugenAnimationRemainingAnimationTime(e) || isMugenAnimationStepDurationInfinite(getMugenAnimationAnimationStepDuration(e));
	}
	if (finita) {

		removeRoundDisplay();
		gFightUIData.mRound.mIsDisplayingRound = 0;
	}
}

static void updateRoundDisplay() {
	if (!gFightUIData.mRound.mIsDisplayingRound && !gFightUIData.mRound.mIsActive) return;

	gFightUIData.mRound.mDisplayNow++;

	updateRoundSound();
	updateRoundStart();
	updateRoundFinishLogic();
	updateRoundFinishDisplay();
}

static void startControlCountdown() {
	gFightUIData.mControl.mNow = 0;
	gFightUIData.mControl.mIsCountingDownControl = 1;
}

static void updateFightSound() {

	if (gFightUIData.mFight.mDisplayNow >= (gFightUIData.mFight.mTime + gFightUIData.mFight.mSoundTime) && !gFightUIData.mFight.mHasPlayedSound) {
		if (gFightUIData.mFight.mHasSound) {
			tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, gFightUIData.mFight.mSound.x, gFightUIData.mFight.mSound.y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
		}
		gFightUIData.mFight.mHasPlayedSound = 1;
	}
}

static void updateDuplicateFinish(int tIsAnimation, MugenAnimationHandlerElement* tAnimationElement, int tTextID, int tDisplayNow, int tTime, int tDisplayTime, std::function<void()> tFinishFunc)
{
	if(tIsAnimation)
	{
		if (
			(tDisplayTime == -1 && (!getMugenAnimationRemainingAnimationTime(tAnimationElement) || isMugenAnimationStepDurationInfinite(getMugenAnimationAnimationStepDuration(tAnimationElement)))) ||
			(tDisplayTime != -1 && (tDisplayNow >= tTime + tDisplayTime))
			) {
			removeDisplayedAnimation(tAnimationElement);
			tFinishFunc();
		}
	}
	else{
		if (tDisplayNow >= tTime + tDisplayTime) {
			removeMugenText(tTextID);
			tFinishFunc();
		}
	}
	
}

static void updateFightFinish() {
	updateDuplicateFinish(gFightUIData.mFight.mIsAnimation, gFightUIData.mFight.mAnimationElement, gFightUIData.mFight.mTextID, gFightUIData.mFight.mDisplayNow, gFightUIData.mFight.mTime, gFightUIData.mFight.mDisplayTime, 
	[](){
			gFightUIData.mFight.mCB();
			gFightUIData.mFight.mIsDisplayingFight = 0;
			gFightUIData.mFight.mIsActive = 0;
		}
	);
}

static void updateDuplicateStart(int tIsAnimation, MugenAnimationHandlerElement* tAnimationElement, int tTextID, int tDisplayNow, int tTime) {
	if(tIsAnimation)
	{
		updateAnimationStart(tAnimationElement, tDisplayNow, tTime);
	}
	else
	{
		updateTextStart(tTextID, tDisplayNow, tTime);
	}
}

static void updateFightDisplay() {
	if (!gFightUIData.mFight.mIsDisplayingFight && !gFightUIData.mFight.mIsActive) return;

	gFightUIData.mFight.mDisplayNow++;
	updateFightSound();
	updateDuplicateStart(gFightUIData.mFight.mIsAnimation, gFightUIData.mFight.mAnimationElement, gFightUIData.mFight.mTextID, gFightUIData.mFight.mDisplayNow, gFightUIData.mFight.mTime);
	updateFightFinish();
}

static void updateKOSound() {

	if (gFightUIData.mKO.mDisplayNow >= (gFightUIData.mKO.mTime + gFightUIData.mKO.mSoundTime) && !gFightUIData.mKO.mHasPlayedSound) {
		if (gFightUIData.mKO.mHasSound) {
			tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, gFightUIData.mKO.mSound.x, gFightUIData.mKO.mSound.y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
		}
		gFightUIData.mKO.mHasPlayedSound = 1;
	}
}

#define KO_FINISH_TICK_COUNT 85 // Based on stepping through frame-per-frame with original M.U.G.E.N, that's just when the Win text/animation starts for some reason
static void updateKOFinishLogic() {
	if (gFightUIData.mKO.mIsActive && gFightUIData.mKO.mDisplayNow >= ROUND_FINISH_TICK_COUNT) {
		gFightUIData.mKO.mCB();
		gFightUIData.mKO.mIsActive = 0;
	}
}

static void updateKOFinishDisplay() {
	if (!gFightUIData.mKO.mIsDisplaying) return;
	updateDuplicateFinish(gFightUIData.mKO.mIsAnimation, gFightUIData.mKO.mAnimationElement, gFightUIData.mKO.mTextID, gFightUIData.mKO.mDisplayNow, gFightUIData.mKO.mTime, gFightUIData.mKO.mDisplayTime, 
	[](){
			gFightUIData.mKO.mIsDisplaying = 0;
		}
	);
}

static void updateKODisplay() {
	if (!gFightUIData.mKO.mIsDisplaying && !gFightUIData.mKO.mIsActive) return;

	gFightUIData.mKO.mDisplayNow++;
	updateKOSound();
	updateDuplicateStart(gFightUIData.mKO.mIsAnimation, gFightUIData.mKO.mAnimationElement, gFightUIData.mKO.mTextID, gFightUIData.mKO.mDisplayNow, gFightUIData.mKO.mTime);
	updateKOFinishLogic();
	updateKOFinishDisplay();
}

static void updateDKOSound() {

	if (gFightUIData.mDKO.mNow >= (gFightUIData.mKO.mTime + gFightUIData.mKO.mSoundTime) && !gFightUIData.mDKO.mHasPlayedSound) { // DKO does not have own soundtime
		if (gFightUIData.mDKO.mHasSound) {
			tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, gFightUIData.mDKO.mSound.x, gFightUIData.mDKO.mSound.y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
		}
		gFightUIData.mDKO.mHasPlayedSound = 1;
	}
}

static void updateDKOFinish() {
	updateDuplicateFinish(gFightUIData.mDKO.mIsAnimation, gFightUIData.mDKO.mAnimationElement, gFightUIData.mDKO.mTextID, gFightUIData.mDKO.mNow, gFightUIData.mKO.mTime, gFightUIData.mDKO.mDisplayTime, 
	[](){
			gFightUIData.mDKO.mCB();
			gFightUIData.mDKO.mIsDisplaying = 0;
			gFightUIData.mDKO.mIsActive = 0;
		}
	);
}

static void updateDKODisplay() {
	if (!gFightUIData.mDKO.mIsDisplaying && !gFightUIData.mDKO.mIsActive) return;

	gFightUIData.mDKO.mNow++;
	updateDKOSound();
	updateDuplicateStart(gFightUIData.mDKO.mIsAnimation, gFightUIData.mDKO.mAnimationElement, gFightUIData.mDKO.mTextID, gFightUIData.mDKO.mNow, gFightUIData.mKO.mTime);
	updateDKOFinish();
}

static void updateTOSound() {

	if (gFightUIData.mTO.mNow >= (gFightUIData.mKO.mTime + gFightUIData.mKO.mSoundTime) && !gFightUIData.mTO.mHasPlayedSound) { // TO does not have own soundtime
		if (gFightUIData.mTO.mHasSound) {
			tryPlayMugenSoundAdvanced(&gFightUIData.mFightSounds, gFightUIData.mTO.mSound.x, gFightUIData.mTO.mSound.y, parseGameMidiVolumeToPrism(getGameMidiVolume()));
		}
		gFightUIData.mTO.mHasPlayedSound = 1;
	}
}

static void updateTOFinish() {
	updateDuplicateFinish(gFightUIData.mTO.mIsAnimation, gFightUIData.mTO.mAnimationElement, gFightUIData.mTO.mTextID, gFightUIData.mTO.mNow, gFightUIData.mKO.mTime, gFightUIData.mTO.mDisplayTime, 
	[](){
			gFightUIData.mTO.mCB();
			gFightUIData.mTO.mIsDisplaying = 0;
			gFightUIData.mTO.mIsActive = 0;
		}
	);
}

static void updateTODisplay() {
	if (!gFightUIData.mTO.mIsDisplaying&& !gFightUIData.mTO.mIsActive) return;

	gFightUIData.mTO.mNow++;
	updateTOSound();
	updateDuplicateStart(gFightUIData.mTO.mIsAnimation, gFightUIData.mTO.mAnimationElement, gFightUIData.mTO.mTextID, gFightUIData.mTO.mNow, gFightUIData.mKO.mTime);
	updateTOFinish();
}

static int hasFightUIPressedStartFlankAny() {
	return hasPressedStartFlankSingle(0) || hasPressedStartFlankSingle(1);
}

static int hasFightUIPressedAFlankAny() {
	return hasPressedAFlankSingle(0) || hasPressedAFlankSingle(1);
}

static void updateWinDisplayFinishGeneral(int tIsAnimation, MugenAnimationHandlerElement* tAnimationElement, int tTextID, int tDisplayNow, int tTime, int tDisplayTime, std::function<void()> tFinishFunc) {
	if(tIsAnimation)
	{
		if ((hasFightUIPressedStartFlankAny()) ||
			(tDisplayTime == -1 && (!getMugenAnimationRemainingAnimationTime(tAnimationElement) || isMugenAnimationStepDurationInfinite(getMugenAnimationAnimationStepDuration(tAnimationElement)))) ||
			(tDisplayTime != -1 && (tDisplayNow >= tTime + tDisplayTime))
			) {
			removeDisplayedAnimation(tAnimationElement);
			tFinishFunc();
		}
	}
	else{
		if (tDisplayNow >= (tTime + tDisplayTime) || hasFightUIPressedStartFlankAny()) {
			removeMugenText(tTextID);
			tFinishFunc();
		}
	}
}

static void updateWinDisplayFinish()
{
	updateWinDisplayFinishGeneral(gFightUIData.mWin.mIsAnimation, gFightUIData.mWin.mAnimationElement, gFightUIData.mWin.mTextID, gFightUIData.mWin.mNow, gFightUIData.mWin.mTime, gFightUIData.mWin.mDisplayTime, 
	[](){
			gFightUIData.mWin.mIsDisplaying = 0;
			gFightUIData.mWin.mIsActive = 0;
		}
	);
}

static void updateWinDisplay() {
	if (!gFightUIData.mWin.mIsDisplaying && !gFightUIData.mWin.mIsActive) return;

	gFightUIData.mWin.mNow++;
	updateDuplicateStart(gFightUIData.mWin.mIsAnimation, gFightUIData.mWin.mAnimationElement, gFightUIData.mWin.mTextID, gFightUIData.mWin.mNow, gFightUIData.mWin.mTime);
	updateWinDisplayFinish();
}

static void updateDrawDisplayFinish() {
	updateWinDisplayFinishGeneral(gFightUIData.mDraw.mIsAnimation, gFightUIData.mDraw.mAnimationElement, gFightUIData.mDraw.mTextID, gFightUIData.mDraw.mNow, gFightUIData.mWin.mTime, gFightUIData.mDraw.mDisplayTime, 
	[](){
			gFightUIData.mDraw.mIsDisplaying = 0;
			gFightUIData.mDraw.mIsActive = 0;
		}
	);
}

static void updateDrawDisplay() {
	if (!gFightUIData.mDraw.mIsDisplaying && !gFightUIData.mDraw.mIsActive) return;

	gFightUIData.mDraw.mNow++;
	updateDuplicateStart(gFightUIData.mDraw.mIsAnimation, gFightUIData.mDraw.mAnimationElement, gFightUIData.mDraw.mTextID, gFightUIData.mDraw.mNow, gFightUIData.mWin.mTime);
	updateDrawDisplayFinish();
}

static void updateControlCountdown() {
	if (!gFightUIData.mControl.mIsCountingDownControl) return;

	gFightUIData.mControl.mNow++;
	if (gFightUIData.mControl.mNow == gFightUIData.mControl.mControlReturnTime || !gFightUIData.mControl.mControlReturnTime) {
		for (int i : getPostiInCampo()) setPlayerControl(getRootPlayer(i), 1);
	}
	// Un fotogramma dopo i comandi, chi e' ancora nella posa dell'intro (Shiryu, Belsebu...) passa allo stato 0, come MUGEN (sonda "inizio2").
	if (gFightUIData.mControl.mNow > gFightUIData.mControl.mControlReturnTime) {
		for (int i : getPostiInCampo()) turnPlayerTowardsOtherPlayer(getRootPlayer(i)); // sonde "volta" e "svolta"
		for (int i : getPostiInCampo()) changePlayerStateIfDifferent(getRootPlayer(i), 0);
		gFightUIData.mControl.mIsCountingDownControl = 0;
	}
}

static void updateTimeDisplayText() {
	char text[10];
	if (gFightUIData.mTime.mIsInfinite) {
		sprintf(text, "o");
	}
	else {
		if (gFightUIData.mTime.mValue < 10) sprintf(text, "0%d", gFightUIData.mTime.mValue);
		else sprintf(text, "%d", gFightUIData.mTime.mValue);
	}

	changeMugenText(gFightUIData.mTime.mTextID, text);
}

static void setTimerFinishedInternal();

static void updateTimeDisplay() {
	if (!gFightUIData.mTime.mIsActive) return;
	if (gFightUIData.mTime.mIsInfinite) return;
	if (gFightUIData.mTime.mIsFinished) return;
	if (isDreamAnyPauseActive()) return; // le pause delle mosse speciali fermano anche il cronometro
	if (gFightUIData.mTime.mTimerFreezeFlag) {
		gFightUIData.mTime.mTimerFreezeFlag = 0;
		return;
	}

	gFightUIData.mTime.mNow++;
	if (gFightUIData.mTime.mNow >= gFightUIData.mTime.mFramesPerCount) {
		gFightUIData.mTime.mNow = 0;
		gFightUIData.mTime.mValue--;
		if (gFightUIData.mTime.mValue < 0) {
			setTimerFinishedInternal();
		}

		updateTimeDisplayText();
	}
}

static void setContinueInactive() {
	removeMugenText(gFightUIData.mContinue.mContinueTextID);
	removeMugenText(gFightUIData.mContinue.mValueTextID);
	gFightUIData.mContinue.mIsActive = 0;
}

static void decreaseContinueCounter() {
	gFightUIData.mContinue.mValue--;
	char text[10];
	sprintf(text, "%d", gFightUIData.mContinue.mValue);
	changeMugenText(gFightUIData.mContinue.mValueTextID, text);
}

static void updateContinueDisplay() {
	if (!gFightUIData.mContinue.mIsActive) return;

	const auto isNotFirstFrameOfCheck = (gFightUIData.mContinue.mNow > 1 || gFightUIData.mContinue.mValue != gFightUIData.mContinue.mCounterStartValue);
	if (hasFightUIPressedStartFlankAny() && isNotFirstFrameOfCheck) {
		setContinueInactive();
		gFightUIData.mContinue.mPressedContinueCB();
		return;
	}
	
	gFightUIData.mContinue.mNow++;
	if (gFightUIData.mContinue.mNow >= gFightUIData.mContinue.mDuration || hasFightUIPressedAFlankAny()) {
		gFightUIData.mContinue.mNow = 0;
		if (!gFightUIData.mContinue.mValue) {
			setContinueInactive();
			gFightUIData.mContinue.mFinishedCB();
			return;
		}

		decreaseContinueCounter();
	}
}

static void updateEnvironmentColor() {
	if (!gFightUIData.mEnvironmentEffects.mIsActive) return;

	setDreamStageLayer1InvisibleForOneFrame();

	if (gFightUIData.mEnvironmentEffects.mNow >= gFightUIData.mEnvironmentEffects.mDuration) {
		setAnimationScale(gFightUIData.mEnvironmentEffects.mAnimationElement, Vector3D(0, 0, 0), Vector3D(0, 0, 0));
		gFightUIData.mEnvironmentEffects.mIsActive = 0;
	}
	gFightUIData.mEnvironmentEffects.mNow++;
}

static float calculateEnvironmentShake(int t) {
	return calculateShake(t, gFightUIData.mEnvironmentShake.mPhaseOffset, gFightUIData.mEnvironmentShake.mFrequency, gFightUIData.mEnvironmentShake.mAmplitude);
}

static void updateEnvironmentShake() {
	if (!gFightUIData.mEnvironmentShake.mIsActive) return;

	setDreamMugenStageHandlerScreenShake(Vector2D(0.f, calculateEnvironmentShake(gFightUIData.mEnvironmentShake.mNow)));

	if (gFightUIData.mEnvironmentShake.mNow >= gFightUIData.mEnvironmentShake.mDuration) {
		setDreamMugenStageHandlerScreenShake(Vector2D(0.f, 0.f));
		gFightUIData.mEnvironmentShake.mIsActive = 0;
	}
	gFightUIData.mEnvironmentShake.mNow++;
}

static void updateFightUI(void* tData) {
	(void)tData;
	setProfilingSectionMarkerCurrentFunction();

	updateHitSparks();
	updateUISide();
	updateRoundDisplay();
	updateFightDisplay();
	updateKODisplay();
	updateDKODisplay();
	updateTODisplay();
	updateWinDisplay();
	updateDrawDisplay();
	updateControlCountdown();
	updateTimeDisplay();
	updateContinueDisplay();
	updateEnvironmentColor();
	updateEnvironmentShake();
}

ActorBlueprint getDreamFightUIBP() {
	return makeActorBlueprint(loadFightUI, unloadFightUI, updateFightUI);
};

void setCustomFightMotif(const std::string& tPath)
{
	gFightUIData.mCustomFightMotifPath = tPath;
}

int hasCustomFightMotif()
{
	return gFightUIData.mCustomFightMotifPath != "";
}

const std::string& getCustomFightMotif()
{
	return gFightUIData.mCustomFightMotifPath;
}

void playDreamHitSpark(const Position2D& tPosition, DreamPlayer* tPlayer, int tIsInPlayerFile, int tNumber, int tIsFacingRight, int tPositionCoordinateP)
{
	MugenAnimation* anim;
	MugenSpriteFile* spriteFile;

	if (tIsInPlayerFile) {
		spriteFile = getPlayerSprites(tPlayer);
		if(!hasMugenAnimation(getPlayerAnimations(tPlayer), tNumber)) return;
		anim = getMugenAnimation(getPlayerAnimations(tPlayer), tNumber);
	}
	else {
		spriteFile = &gFightUIData.mFightFXSprites;
		if (!hasMugenAnimation(&gFightUIData.mFightFXAnimations, tNumber)) return;
		anim = getMugenAnimation(&gFightUIData.mFightFXAnimations, tNumber);
	}

	gFightUIData.mHitSparks.push_back(HitSpark());
	HitSpark& e = gFightUIData.mHitSparks.back();
	
	e.mPosition = tPosition.xyz(HITSPARK_BASE_Z);
	e.mAnimationElement = addMugenAnimation(anim, spriteFile, getDreamStageCoordinateSystemOffset(tPositionCoordinateP).xyz(0.0));
	setMugenAnimationBasePosition(e.mAnimationElement, &e.mPosition);
	setMugenAnimationCameraPositionReference(e.mAnimationElement, getDreamMugenStageHandlerCameraPositionReference());
	// quelle del personaggio sono disegnate nella misura del personaggio (sonda "schizzo")
	setMugenAnimationBaseDrawScale(e.mAnimationElement, tIsInPlayerFile ? getPlayerToCameraScale(tPlayer) : (getScreenSize().x / float(getDreamUICoordinateP())) * getDreamUIFightFXScale());
	setMugenAnimationCameraEffectPositionReference(e.mAnimationElement, getDreamMugenStageHandlerCameraEffectPositionReference());
	setMugenAnimationCameraScaleReference(e.mAnimationElement, getDreamMugenStageHandlerCameraZoomReference());
	if (!tIsFacingRight) {
		setMugenAnimationFaceDirection(e.mAnimationElement, tIsFacingRight);
	}
	
}

void addDreamDustCloud(const Position& tPositionCameraSpace, int tIsFacingRight)
{
	const auto pos = vecAdd(tPositionCameraSpace, getDreamStageCoordinateSystemOffset(getDreamMugenStageHandlerCameraCoordinateP()).xyz(0.0));
	auto element = addMugenAnimation(getMugenAnimation(&gFightUIData.mFightFXAnimations, 120), &gFightUIData.mFightFXSprites, pos);
	setMugenAnimationNoLoop(element);
	setMugenAnimationCameraPositionReference(element, getDreamMugenStageHandlerCameraPositionReference());
	setMugenAnimationBaseDrawScale(element, (getScreenSize().x / float(getDreamUICoordinateP())) * getDreamUIFightFXScale());
	setMugenAnimationCameraEffectPositionReference(element, getDreamMugenStageHandlerCameraEffectPositionReference());
	setMugenAnimationCameraScaleReference(element, getDreamMugenStageHandlerCameraZoomReference());
	if (!tIsFacingRight) {
		setMugenAnimationFaceDirection(element, tIsFacingRight);
	}
}

void setDreamLifeBarPercentage(DreamPlayer* tPlayer, float tPercentage)
{
	HealthBar* bar = &gFightUIData.mHealthBars[tPlayer->mPosto];

	bar->mPercentage = tPercentage; // le strisce la inseguono in updateSingleHealthBar
}

void setDreamPowerBarPercentage(DreamPlayer* tPlayer, float tPercentage, int tValue)
{
	if (tPlayer->mPosto >= 2) return; // la barra dell'energia e' quella del caposquadra
	PowerBar* bar = &gFightUIData.mPowerBars[tPlayer->mRootID];
	bar->mPercentage = tPercentage; // la striscia la insegue in updateSinglePowerBar
	bar->mLivelloVero = tValue / 1000; // il numero lo segue in updateLivelloEnergia
	bar->mLivelliMassimi = tPercentage > 0 ? tValue / tPercentage / 1000.0f : 0;
}

void enableDreamTimer()
{
	gFightUIData.mTime.mIsActive = 1;
}

void disableDreamTimer()
{
	gFightUIData.mTime.mIsActive = 0;
}

void resetDreamTimer()
{
	gFightUIData.mTime.mNow = 0;
	if (hasCustomTimerDuration()) {
		gFightUIData.mTime.mValue = getCustomTimerDuration();
	}
	else {
		gFightUIData.mTime.mValue = getGlobalTimerDuration();
	}
	gFightUIData.mTime.mIsFinished = 0;
	updateTimeDisplayText();
}

void setTimerFinished() {
	gFightUIData.mTime.mIsInfinite = 0;
	gFightUIData.mTime.mValue = 0;
	gFightUIData.mTime.mIsFinished = 0;
	updateTimeDisplayText();
}

static void setTimerFinishedInternal() {
	gFightUIData.mTime.mIsInfinite = 0;
	gFightUIData.mTime.mValue = 0;
	gFightUIData.mTime.mIsFinished = 1;
	updateTimeDisplayText();
	gFightUIData.mTime.mFinishedCB();
}

MugenAnimation* getDreamFightEffectAnimation(int tNumber)
{
	return getMugenAnimation(&gFightUIData.mFightFXAnimations, tNumber);
}

MugenSpriteFile* getDreamFightEffectSprites()
{
	return &gFightUIData.mFightFXSprites;
}

MugenSounds* getDreamCommonSounds()
{
	return &gFightUIData.mCommonSounds;
}

int getDreamUICoordinateP()
{
	return gFightUIData.mFightFX.mCoordinateP;
}

float getDreamUIFightFXScale()
{
	return gFightUIData.mFightFX.mScale;
}

static void parseRoundText(char* tDst, char* tSrc, int tRoundNumber) {

	int i, o = 0;
	int n = int(strlen(tSrc));
	for (i = 0; i < n; i++) {
		if (tSrc[i] == '%' && i < n - 1 && tSrc[i + 1] == 'i') {
			int len = sprintf(&tDst[o], "%d", tRoundNumber);
			o += len;
			i++;
		}
		else {
			tDst[o] = tSrc[i];
			o++;
		}
	}
	tDst[o] = '\0';
}

void playDreamRoundAnimation(int tRound, void(*tFunc)())
{
	
	tRound--;
	if (gFightUIData.mRound.mHasCustomRoundAnimation[tRound]) {
		gFightUIData.mRound.mHasActiveAnimation = 1;
		playDisplayAnimation(&gFightUIData.mRound.mAnimationElement, gFightUIData.mRound.mCustomRoundAnimations[tRound], &gFightUIData.mRound.mCustomRoundPositions[tRound], gFightUIData.mRound.mCustomRoundFaceDirection[tRound], gFightUIData.mRound.mCustomRoundScale[tRound], gFightUIData.mRound.mTime);
	}
	else if (gFightUIData.mRound.mHasDefaultAnimation) {
		gFightUIData.mRound.mHasActiveAnimation = 1;
		playDisplayAnimation(&gFightUIData.mRound.mAnimationElement, gFightUIData.mRound.mDefaultAnimation, &gFightUIData.mRound.mPosition, gFightUIData.mRound.mDefaultFaceDirection, gFightUIData.mRound.mDefaultScale, gFightUIData.mRound.mTime);
	}
	else {
		gFightUIData.mRound.mHasActiveAnimation = 0;
		parseRoundText(gFightUIData.mRound.mDisplayedText, gFightUIData.mRound.mText, tRound + 1);

		playDisplayText(&gFightUIData.mRound.mTextID, gFightUIData.mRound.mDisplayedText, gFightUIData.mRound.mPosition, gFightUIData.mRound.mFont, gFightUIData.mRound.mTime);
	}

	gFightUIData.mRound.mCB = tFunc;
	gFightUIData.mRound.mDisplayNow = 0;
	gFightUIData.mRound.mHasPlayedSound = 0;
	gFightUIData.mRound.mRoundIndex = tRound;
	gFightUIData.mRound.mIsDisplayingRound = 1;
	gFightUIData.mRound.mIsActive = 1;
}

static void playDisplayDuplicate(int tIsAnimation, MugenAnimationHandlerElement** oAnimationElement, MugenAnimation* tAnimation, Position* tBasePosition, int tFaceDirection, const Vector2D& tScale, int tStartTime, int* oTextID, const char* tText, const Vector3DI& tFont)
{
	if(tIsAnimation)
	{
		playDisplayAnimation(oAnimationElement, tAnimation, tBasePosition, tFaceDirection, tScale, tStartTime);
	}
	else
	{
		playDisplayText(oTextID, tText, *tBasePosition, tFont, tStartTime);
	}
}

void playDreamFightAnimation(void(*tFunc)())
{
	playDisplayDuplicate(gFightUIData.mFight.mIsAnimation, &gFightUIData.mFight.mAnimationElement, gFightUIData.mFight.mAnimation, &gFightUIData.mFight.mPosition, gFightUIData.mFight.mFaceDirection, gFightUIData.mFight.mScale, gFightUIData.mFight.mTime, &gFightUIData.mFight.mTextID, gFightUIData.mFight.mText, gFightUIData.mFight.mFont);

	gFightUIData.mFight.mCB = tFunc;
	gFightUIData.mFight.mDisplayNow = 0;
	gFightUIData.mFight.mHasPlayedSound = 0;
	gFightUIData.mFight.mIsDisplayingFight = 1;
	gFightUIData.mFight.mIsActive = 1;
	startControlCountdown();
}

void playDreamKOAnimation(void(*tFunc)())
{
	playDisplayDuplicate(gFightUIData.mKO.mIsAnimation, &gFightUIData.mKO.mAnimationElement, gFightUIData.mKO.mAnimation, &gFightUIData.mKO.mPosition, gFightUIData.mKO.mFaceDirection, gFightUIData.mKO.mScale, gFightUIData.mKO.mTime, &gFightUIData.mKO.mTextID, gFightUIData.mKO.mText, gFightUIData.mKO.mFont);

	gFightUIData.mKO.mDisplayNow = 0;
	gFightUIData.mKO.mHasPlayedSound = 0;
	gFightUIData.mKO.mCB = tFunc;
	gFightUIData.mKO.mIsDisplaying = 1;
	gFightUIData.mKO.mIsActive = 1;
}

void playDreamDKOAnimation(void(*tFunc)())
{
	playDisplayDuplicate(gFightUIData.mDKO.mIsAnimation, &gFightUIData.mDKO.mAnimationElement, gFightUIData.mDKO.mAnimation, &gFightUIData.mDKO.mPosition, gFightUIData.mDKO.mFaceDirection, gFightUIData.mDKO.mScale, gFightUIData.mKO.mTime, &gFightUIData.mDKO.mTextID, gFightUIData.mDKO.mText, gFightUIData.mDKO.mFont);

	gFightUIData.mDKO.mNow = 0;
	gFightUIData.mDKO.mHasPlayedSound = 0;
	gFightUIData.mDKO.mCB = tFunc;
	gFightUIData.mDKO.mIsDisplaying = 1;
	gFightUIData.mDKO.mIsActive = 1;
}

void playDreamTOAnimation(void(*tFunc)())
{
	playDisplayDuplicate(gFightUIData.mTO.mIsAnimation, &gFightUIData.mTO.mAnimationElement, gFightUIData.mTO.mAnimation, &gFightUIData.mTO.mPosition, gFightUIData.mTO.mFaceDirection, gFightUIData.mTO.mScale, gFightUIData.mKO.mTime, &gFightUIData.mTO.mTextID, gFightUIData.mTO.mText, gFightUIData.mTO.mFont);

	gFightUIData.mTO.mNow = 0;
	gFightUIData.mTO.mHasPlayedSound = 0;
	gFightUIData.mTO.mCB = tFunc;
	gFightUIData.mTO.mIsDisplaying = 1;
	gFightUIData.mTO.mIsActive = 1;
}

static void parseWinText(char* tDst, char* tSrc, char* tName, Position* oDisplayPosition, const Position& tPosition) {
	int i, o = 0;
	int bonus = 0;
	int n = int(strlen(tSrc));
	for (i = 0; i < n; i++) {
		if (tSrc[i] == '%' && i < n - 1 && tSrc[i + 1] == 's') {
			int len = sprintf(&tDst[o], "%s", tName);
			bonus += len - 1;
			o += len;
			i++;
		}
		else {
			tDst[o] = tSrc[i];
			o++;
		}
	}
	tDst[o] = '\0';

	*oDisplayPosition = tPosition;
}

void playDreamWinAnimation(char * tName)
{
	if(gFightUIData.mWin.mIsAnimation)
	{
		playDisplayAnimation(&gFightUIData.mWin.mAnimationElement, gFightUIData.mWin.mAnimation, &gFightUIData.mWin.mPosition, gFightUIData.mWin.mFaceDirection, gFightUIData.mWin.mScale, gFightUIData.mWin.mTime);
	}
	else
	{
		auto scritta = traduci(gFightUIData.mWin.mText);
		parseWinText(gFightUIData.mWin.mDisplayedText, scritta.data(), tName, &gFightUIData.mWin.mDisplayPosition, gFightUIData.mWin.mPosition);
		playDisplayText(&gFightUIData.mWin.mTextID, gFightUIData.mWin.mDisplayedText, gFightUIData.mWin.mDisplayPosition, gFightUIData.mWin.mFont, gFightUIData.mWin.mTime);
	}
	
	gFightUIData.mWin.mNow = 0;
	gFightUIData.mWin.mIsDisplaying = 1;
	gFightUIData.mWin.mIsActive = 1;
}

void playDreamDrawAnimation()
{
	playDisplayDuplicate(gFightUIData.mDraw.mIsAnimation, &gFightUIData.mDraw.mAnimationElement, gFightUIData.mDraw.mAnimation, &gFightUIData.mDraw.mPosition, gFightUIData.mDraw.mFaceDirection, gFightUIData.mDraw.mScale, gFightUIData.mWin.mTime, &gFightUIData.mDraw.mTextID, gFightUIData.mDraw.mText, gFightUIData.mDraw.mFont);

	gFightUIData.mDraw.mNow = 0;
	gFightUIData.mDraw.mIsDisplaying = 1;
	gFightUIData.mDraw.mIsActive = 1;
}

void playDreamContinueAnimation(void(*tAnimationFinishedFunc)(), void(*tContinuePressedFunc)())
{
	if (!gFightUIData.mContinue.mIsEnabled) {
		tAnimationFinishedFunc();
		return;
	}
	
	gFightUIData.mContinue.mFinishedCB = tAnimationFinishedFunc;
	gFightUIData.mContinue.mPressedContinueCB = tContinuePressedFunc;
	gFightUIData.mContinue.mValue = gFightUIData.mContinue.mCounterStartValue;
	gFightUIData.mContinue.mNow = 0;
	gFightUIData.mContinue.mDuration = gFightUIData.mContinue.mCounterDuration;

	std::string integerBeginning;
	convertIntegerToStringFast(integerBeginning, gFightUIData.mContinue.mValue);
	playDisplayText(&gFightUIData.mContinue.mContinueTextID, gFightUIData.mContinue.mContinueText.c_str(), gFightUIData.mContinue.mContinueTextPosition.xyz(UI_BASE_Z), gFightUIData.mContinue.mContinueFont, 0);
	playDisplayText(&gFightUIData.mContinue.mValueTextID, integerBeginning.c_str(), gFightUIData.mContinue.mCounterTextPosition.xyz(UI_BASE_Z), gFightUIData.mContinue.mCounterFont, 0);

	gFightUIData.mContinue.mIsActive = 1;
}

void setDreamTimeDisplayFinishedCB(void(*tTimeDisplayFinishedFunc)())
{
	gFightUIData.mTime.mFinishedCB = tTimeDisplayFinishedFunc;
}

static void setSingleUIComponentInvisibleForOneFrame(MugenAnimationHandlerElement* tAnimationElement) {
	if(tAnimationElement != NULL) setMugenAnimationInvisibleForOneFrame(tAnimationElement);
}

static void setSingleUITextInvisibleForOneFrame(int tTextID) {
	if (tTextID != -1) setMugenTextInvisibleForOneFrame(tTextID);
}

void setDreamBarInvisibleForOneFrame()
{
	int i;
	for (i = 0; i < 2; i++) {
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG0AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG1AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG2AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mMidAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mFrontAnimationElement);

		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mPowerBars[i].mBG0AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mPowerBars[i].mBG1AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mPowerBars[i].mMidAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mPowerBars[i].mFrontAnimationElement);
		setSingleUITextInvisibleForOneFrame(gFightUIData.mPowerBars[i].mCounterTextID);

		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBGAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBG0AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBG1AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mFaceAnimationElement);

		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mDisplayName[i].mBGAnimationElement);

		for (int j = 0; j < gFightUIData.mWinIcons[i].mIconAmount; j++) {
			setSingleUIComponentInvisibleForOneFrame(gFightUIData.mWinIcons[i].mIconAnimationElements[j]);
			if (gFightUIData.mWinIcons[i].mHasIsPerfectIcon[j]) {
				setSingleUIComponentInvisibleForOneFrame(gFightUIData.mWinIcons[i].mPerfectIconAnimationElements[j]);
			}
		}
		setSingleUITextInvisibleForOneFrame(gFightUIData.mDisplayName[i].mTextID);
	}	for (i = 2; i < POSTI_MASSIMI; i++) {
		if (!isPostoInCampo(i)) continue;
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG0AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG1AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mBG2AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mMidAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mHealthBars[i].mFrontAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBGAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBG0AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mBG1AnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mFaces[i].mFaceAnimationElement);
		setSingleUIComponentInvisibleForOneFrame(gFightUIData.mDisplayName[i].mBGAnimationElement);
		setSingleUITextInvisibleForOneFrame(gFightUIData.mDisplayName[i].mTextID);
	}


	setSingleUIComponentInvisibleForOneFrame(gFightUIData.mTime.mBGAnimationElement);
	setSingleUITextInvisibleForOneFrame(gFightUIData.mTime.mTextID);
}

static void setSingleUIComponentPaletteEffects(MugenAnimationHandlerElement* tAnimationElement, int tDuration, const Vector3D& tAddition, const Vector3D& tMultiplier, const Vector3D& tSineAmplitude, int tSinePeriod, int tInvertAll, float tColorFactor) {
	if (tAnimationElement != NULL) {
		setMugenAnimationPaletteEffectForDuration(tAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
	}
}

void setDreamBarPaletteEffects(int tDuration, const Vector3D& tAddition, const Vector3D& tMultiplier, const Vector3D& tSineAmplitude, int tSinePeriod, int tInvertAll, float tColorFactor)
{
	int i;
	for (i = 0; i < 2; i++) {
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG0AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG1AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG2AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mMidAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mFrontAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);

		setSingleUIComponentPaletteEffects(gFightUIData.mPowerBars[i].mBG0AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mPowerBars[i].mBG1AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mPowerBars[i].mMidAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mPowerBars[i].mFrontAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);

		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBGAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBG0AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBG1AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mFaceAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);

		setSingleUIComponentPaletteEffects(gFightUIData.mDisplayName[i].mBGAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);

		for (int j = 0; j < gFightUIData.mWinIcons[i].mIconAmount; j++) {
			setSingleUIComponentPaletteEffects(gFightUIData.mWinIcons[i].mIconAnimationElements[j], tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
			if (gFightUIData.mWinIcons[i].mHasIsPerfectIcon[j]) {
				setSingleUIComponentPaletteEffects(gFightUIData.mWinIcons[i].mPerfectIconAnimationElements[j], tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
			}
		}
	}	for (i = 2; i < POSTI_MASSIMI; i++) {
		if (!isPostoInCampo(i)) continue;
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG0AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG1AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mBG2AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mMidAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mHealthBars[i].mFrontAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBGAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBG0AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mBG1AnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mFaces[i].mFaceAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
		setSingleUIComponentPaletteEffects(gFightUIData.mDisplayName[i].mBGAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
	}


	setSingleUIComponentPaletteEffects(gFightUIData.mTime.mBGAnimationElement, tDuration, tAddition, tMultiplier, tSineAmplitude, tSinePeriod, tInvertAll, tColorFactor);
}

void setTimerFreezeFlag()
{
	gFightUIData.mTime.mTimerFreezeFlag = 1;
}

void setTimerInfinite()
{
	gFightUIData.mTime.mIsInfinite = 1;
}

void setTimerFinite()
{
	if (isGlobalTimerInfinite()) setTimerInfinite();
	else gFightUIData.mTime.mIsInfinite = 0;
}

int isTimerFinished()
{
	return !gFightUIData.mTime.mIsInfinite && gFightUIData.mTime.mIsFinished;
}

void setEnvironmentColor(const Vector3DI& tColors, int tTime, int tIsUnderCharacters)
{
	setAnimationPosition(gFightUIData.mEnvironmentEffects.mAnimationElement, Vector3D(0, 0, tIsUnderCharacters ? ENVIRONMENT_COLOR_LOWER_Z : ENVIRONMENT_COLOR_UPPER_Z));
	setAnimationSize(gFightUIData.mEnvironmentEffects.mAnimationElement, Vector3D(640, 480, 1), Vector3D(0, 0, 0));
	setAnimationColor(gFightUIData.mEnvironmentEffects.mAnimationElement, tColors.x / 255.0f, tColors.y / 255.0f, tColors.z / 255.0f);

	gFightUIData.mEnvironmentEffects.mDuration = tTime;
	gFightUIData.mEnvironmentEffects.mNow = 0;
	gFightUIData.mEnvironmentEffects.mIsActive = 1;

}

void setEnvironmentShake(int tDuration, float tFrequency, int tAmplitude, float tPhaseOffset, int tCoordinateP)
{
	gFightUIData.mEnvironmentShake.mFrequency = tFrequency;
	gFightUIData.mEnvironmentShake.mAmplitude = transformDreamCoordinatesI(tAmplitude, tCoordinateP, getDreamMugenStageHandlerCameraCoordinateP());
	gFightUIData.mEnvironmentShake.mPhaseOffset = tPhaseOffset;

	gFightUIData.mEnvironmentShake.mNow = 0;
	gFightUIData.mEnvironmentShake.mDuration = tDuration;
	gFightUIData.mEnvironmentShake.mIsActive = 1;
}

static void addGeneralWinIcon(int tPlayer, const WinIconType& tWinIconType, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];

	if (icon->mIconAmount >= icon->mIconUpToAmount) return;

	int id = icon->mIconAmount;
	Position pos = vecAdd2D(icon->mPosition, vecScale(icon->mOffset, id));	
	icon->mIconAnimations[id] = createOneFrameMugenAnimationForSprite(tWinIconType.mSprite.x, tWinIconType.mSprite.y);
	icon->mIconAnimationElements[id] = addMugenAnimation(icon->mIconAnimations[id], &gFightUIData.mFightSprites, pos);
	setMugenAnimationBaseDrawScale(icon->mIconAnimationElements[id], getScalaBarre());
	setMugenAnimationDrawScale(icon->mIconAnimationElements[id], tWinIconType.mScale);

	icon->mHasIsPerfectIcon[id] = tIsPerfect;
	if (icon->mHasIsPerfectIcon[id]) {
		pos.z++;
		icon->mPerfectIconAnimations[id] = createOneFrameMugenAnimationForSprite(icon->mPerfectWin.mSprite.x, icon->mPerfectWin.mSprite.y);
		icon->mPerfectIconAnimationElements[id] = addMugenAnimation(icon->mPerfectIconAnimations[id], &gFightUIData.mFightSprites, pos);
		setMugenAnimationBaseDrawScale(icon->mPerfectIconAnimationElements[id], getScalaBarre());
		setMugenAnimationDrawScale(icon->mPerfectIconAnimationElements[id], icon->mPerfectWin.mScale);
	}

	icon->mIconAmount++;
}

void addNormalWinIcon(int tPlayer, int tIsPerfect)
{
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mNormalWin, tIsPerfect);
}

void addSpecialWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mSpecialWin, tIsPerfect);
}

void addHyperWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mHyperWin, tIsPerfect);
}

void addThrowWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mThrowWin, tIsPerfect);
}

void addCheeseWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mCheeseWin, tIsPerfect);
}

void addTimeoverWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mTimeOverWin, tIsPerfect);
}

void addSuicideWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mSuicideWin, tIsPerfect);
}

void addTeammateWinIcon(int tPlayer, int tIsPerfect) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	addGeneralWinIcon(tPlayer, icon->mTeammateWin, tIsPerfect);
}

static void removeSinglePlayerWinIcons(int tPlayer) {
	WinIcon* icon = &gFightUIData.mWinIcons[tPlayer];
	int i;
	for (i = 0; i < icon->mIconAmount; i++) {
		removeMugenAnimation(icon->mIconAnimationElements[i]);
		destroyMugenAnimation(icon->mIconAnimations[i]);

		if (icon->mHasIsPerfectIcon[i]) {
			removeMugenAnimation(icon->mPerfectIconAnimationElements[i]);
			destroyMugenAnimation(icon->mPerfectIconAnimations[i]);
		}
	}

	icon->mIconAmount = 0;
}

void removeAllWinIcons()
{
	int i;
	for (i = 0; i < 2; i++) {
		removeSinglePlayerWinIcons(i);
	}

}

static void removeDisplayedDuplicate(int tIsAnimation, MugenAnimationHandlerElement* tAnimationElement, int tTextID)
{
	if(tIsAnimation)
	{
		removeDisplayedAnimation(tAnimationElement);
	}
	else
	{
		removeMugenText(tTextID);
	}
}

void stopFightAndRoundAnimation()
{
	if (gFightUIData.mRound.mIsDisplayingRound) {
		removeRoundDisplay();
		gFightUIData.mRound.mIsDisplayingRound = 0;
	}
	gFightUIData.mRound.mIsActive = 0;

	if (gFightUIData.mFight.mIsDisplayingFight) {
		removeDisplayedDuplicate(gFightUIData.mFight.mIsAnimation, gFightUIData.mFight.mAnimationElement, gFightUIData.mFight.mTextID);
		gFightUIData.mFight.mIsDisplayingFight = 0;
	}
	gFightUIData.mFight.mIsActive = 0;

	startControlCountdown();	
}

// La scritta K.O. va a velocita' normale anche nei fotogrammi che il rallentatore salta (misurato con la sonda "arbko").
void avanzaScrittaKO()
{
	if (gFightUIData.mKO.mIsDisplaying && gFightUIData.mKO.mIsAnimation) advanceMugenAnimationOneTick(gFightUIData.mKO.mAnimationElement);
	if (gFightUIData.mDKO.mIsDisplaying && gFightUIData.mDKO.mIsAnimation) advanceMugenAnimationOneTick(gFightUIData.mDKO.mAnimationElement);
	updateKODisplay();
	updateDKODisplay();
}

void stopKOAndWinAnimation()
{
	if (gFightUIData.mKO.mIsDisplaying) {
		removeDisplayedDuplicate(gFightUIData.mKO.mIsAnimation, gFightUIData.mKO.mAnimationElement, gFightUIData.mKO.mTextID);
		gFightUIData.mKO.mIsDisplaying = 0;
	}
	gFightUIData.mKO.mIsActive = 0;

	if (gFightUIData.mDKO.mIsDisplaying) {
		removeDisplayedDuplicate(gFightUIData.mDKO.mIsAnimation, gFightUIData.mDKO.mAnimationElement, gFightUIData.mDKO.mTextID);
		gFightUIData.mDKO.mIsDisplaying = 0;
	}
	gFightUIData.mDKO.mIsActive = 0;

	if (gFightUIData.mTO.mIsDisplaying) {
		removeDisplayedDuplicate(gFightUIData.mTO.mIsAnimation, gFightUIData.mTO.mAnimationElement, gFightUIData.mTO.mTextID);
		gFightUIData.mTO.mIsDisplaying = 0;
	}
	gFightUIData.mTO.mIsActive = 0;

	if (gFightUIData.mWin.mIsDisplaying) {
		removeDisplayedDuplicate(gFightUIData.mWin.mIsAnimation, gFightUIData.mWin.mAnimationElement, gFightUIData.mWin.mTextID);
		gFightUIData.mWin.mIsDisplaying = 0;
	}
	gFightUIData.mWin.mIsActive = 0;

	if(gFightUIData.mDraw.mIsDisplaying)
	{
		removeDisplayedDuplicate(gFightUIData.mDraw.mIsAnimation, gFightUIData.mDraw.mAnimationElement, gFightUIData.mDraw.mTextID);
		gFightUIData.mDraw.mIsDisplaying = 0;
	}
	gFightUIData.mDraw.mIsActive = 0;
}

void setUIFaces() {
	for (int i : getPostiInCampo()) setMugenAnimationSprites(gFightUIData.mFaces[i].mFaceAnimationElement, getPlayerSprites(getRootPlayer(i)));
}

void setComboUIDisplay(int i, int tAmount)
{
	if (tAmount < 2) return;

	Combo* combo = &gFightUIData.mCombos[i];
	char number[20];
	sprintf(number, "%d", tAmount);

	changeMugenText(combo->mNumberTextID, number);
	if (!combo->mIsActive || combo->mDisplayNow >= combo->mDisplayTime) combo->mCurrentX = combo->mStartX; // a tempo scaduto rientra da capo
	combo->mDisplayNow = 0;
	combo->mIsActive = 1;
}

int getSlowTime()
{
	return gFightUIData.mSlow.mTime;
}

int getStartWaitTime()
{
	return gFightUIData.mStart.mWaitTime;
}

int getOverWaitTime()
{
	return gFightUIData.mOver.mWaitTime;
}

int getOverHitTime()
{
	return gFightUIData.mOver.mHitTime;
}

int getOverWinTime()
{
	return gFightUIData.mOver.mWinTime;
}

int getOverTime()
{
	return gFightUIData.mOver.mTime;
}