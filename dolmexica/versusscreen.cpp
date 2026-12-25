#include "versusscreen.h"
#include "lingua.h"

#include "squadre.h"

#include <assert.h>

#include <prism/mugenanimationhandler.h>
#include <prism/mugendefreader.h>
#include <prism/screeneffect.h>
#include <prism/input.h>
#include <prism/timer.h>
#include <prism/mugentexthandler.h>
#include <prism/clipboardhandler.h>
#include <prism/log.h>

#include "mugensound.h"
#include "scriptbackground.h"
#include "titlescreen.h"
#include "playerdefinition.h"
#include "config.h"
#include "stage.h"

#define VERSUS_SCREEN_PLAYER_IMAGE_Z 50
#define VERSUS_SCREEN_PLAYER_TEXT_Z 51

#define VERSUS_SCREEN_MATCH_TEXT_Z 80

typedef struct {
	Position mPosition;
	int mIsFacingRight;
	Vector3D mScale;

	int mHaFinestra;
	GeoRectangle2D mFinestra; // parte dello schermo in cui si vede il ritratto
	Vector2DI mImmagine;
	Position mNamePosition;
	Vector3DI mNameFont;

	MugenSpriteFile mSprites;
	char* mDisplayCharacterName;
	MugenAnimation* mAnimation;
	MugenAnimationHandlerElement* mAnimationElement;
	int mTextID;
	Vector2D mPassoNomi; // tra i nomi della stessa squadra
} VersusPlayer;

typedef struct {
	int mTime;

	int mFadeInTime;
	int mFadeOutTime;

	VersusPlayer mPlayers[2];
} VersusHeader;

static struct {
	VersusHeader mHeader;

	MugenDefScript mScript;
	MugenSpriteFile mSprites;
	MugenAnimations mAnimations;

	Vector2DI mLocalCoord;

	int mHasMatchNumber;
	int mMatchNumber;
	int mMatchTextID;

	void(*mCB)();
} gVersusScreenData;

static void loadPlayerAnimationsAndName(int i) {
	VersusPlayer* player = &gVersusScreenData.mHeader.mPlayers[i];

	char file[200];
	char path[1024];
	char scriptPath[1024];
	char name[100];
	char palettePath[1024];

	getPlayerDefinitionPath(scriptPath, i);
	getPathToFile(path, scriptPath);
	const std::string percorsoDef = scriptPath;

	MugenDefScript script;
	loadMugenDefScript(&script, scriptPath);

	int preferredPalette = 0;
	sprintf(name, "pal%d", preferredPalette + 1);
	getMugenDefStringOrDefault(file, &script, "files", name, "");
	int hasPalettePath = strcmp("", file);
	sprintf(palettePath, "%s%s", path, file);
	if(!isFile(palettePath)){
		logErrorFormat("Unable to find palette file %s. Ignoring.", palettePath);
		hasPalettePath = 0;
	}

	getMugenDefStringOrDefault(file, &script, "files", "sprite", "");
	assert(strcmp("", file));
	sprintf(scriptPath, "%s%s", path, file);
	player->mSprites = loadMugenSpriteFilePortraits(scriptPath, hasPalettePath, palettePath);
	if (isMugenDefStringVariable(&script, "info", "displayname"))
	{
		player->mDisplayCharacterName = getAllocatedMugenDefStringVariable(&script, "info", "displayname");
	}
	else
	{
		player->mDisplayCharacterName = getAllocatedMugenDefStringVariable(&script, "info", "name");
	}

	const auto nome = traduciNome(percorsoDef, player->mDisplayCharacterName);
	freeMemory(player->mDisplayCharacterName);
	player->mDisplayCharacterName = (char*)allocMemory(nome.size() + 1);
	strcpy(player->mDisplayCharacterName, nome.c_str());

	unloadMugenDefScript(&script);

	Position pos = player->mPosition;
	pos.z = VERSUS_SCREEN_PLAYER_IMAGE_Z;
	player->mAnimation = createOneFrameMugenAnimationForSprite(player->mImmagine.x, player->mImmagine.y);
	player->mAnimationElement = addMugenAnimation(player->mAnimation, &player->mSprites, pos);
	setMugenAnimationFaceDirection(player->mAnimationElement, player->mIsFacingRight);
	setMugenAnimationDrawScale(player->mAnimationElement, Vector2D(player->mScale.x, player->mScale.y));
	if (player->mHaFinestra) setMugenAnimationConstraintRectangle(player->mAnimationElement, player->mFinestra);

	pos = player->mNamePosition;
	pos.z = VERSUS_SCREEN_PLAYER_TEXT_Z;
	player->mTextID = addMugenText(player->mDisplayCharacterName, pos, player->mNameFont.x);
	setMugenTextColor(player->mTextID, getMugenTextColorFromMugenTextColorIndex(player->mNameFont.y));
	setMugenTextAlignment(player->mTextID, getMugenTextAlignmentFromMugenAlignmentIndex(player->mNameFont.z));
	setMugenTextScale(player->mTextID, transformDreamCoordinates(1, gVersusScreenData.mLocalCoord.x, getScreenSize().x));
}

static std::string leggiNomePersonaggio(const std::string& tPercorso) {
	MugenDefScript script;
	loadMugenDefScript(&script, tPercorso);
	const auto nome = getSTLMugenDefStringOrDefault(&script, "info", isMugenDefStringVariable(&script, "info", "displayname") ? "displayname" : "name", "");
	unloadMugenDefScript(&script);
	return traduciNome(tPercorso, nome);
}

// I compagni di squadra compaiono solo col nome, sotto a quello del capo.
static void caricaNomiCompagni(int i) {
	const auto player = &gVersusScreenData.mHeader.mPlayers[i];
	const auto& membri = getMembriSquadra(i);
	if (getModoSquadra(i) == SQUADRA_TURNI) return; // a turni l'originale scrive solo il primo
	for (size_t k = 1; k < membri.size(); k++) {
		auto pos = player->mNamePosition + player->mPassoNomi * float(k);
		pos.z = VERSUS_SCREEN_PLAYER_TEXT_Z;
		const auto id = addMugenTextMugenStyle(leggiNomePersonaggio(membri[k]).c_str(), pos, player->mNameFont);
		setMugenTextScale(id, transformDreamCoordinates(1, gVersusScreenData.mLocalCoord.x, getScreenSize().x));
	}
}

static void loadVersusPlayer(int i) {
	VersusPlayer* player = &gVersusScreenData.mHeader.mPlayers[i];

	char playerName[100];
	sprintf(playerName, "p%d", i + 1);

	char fullVariableName[200];

	sprintf(fullVariableName, "%s.pos", playerName);
	player->mPosition = getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3D(0, 0, 0));
	sprintf(fullVariableName, "%s.offset", playerName); // MUGEN 1.1 usa "offset"
	player->mPosition = player->mPosition + getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3D(0, 0, 0));
	player->mPosition = transformDreamCoordinatesVectorXY(player->mPosition, gVersusScreenData.mLocalCoord.x, getScreenSize().x);

	sprintf(fullVariableName, "%s.facing", playerName);
	int faceDirection = getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, 1);
	player->mIsFacingRight = faceDirection == 1;

	sprintf(fullVariableName, "%s.scale", playerName);
	player->mScale = getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3D(1, 1, 1));

	sprintf(fullVariableName, "%s.spr", playerName);
	player->mImmagine = getMugenDefVector2DIOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector2DI(9000, 1));

	sprintf(fullVariableName, "%s.window", playerName);
	player->mHaFinestra = isMugenDefGeoRectangle2DVariable(&gVersusScreenData.mScript, "vs screen", fullVariableName);
	if (player->mHaFinestra) {
		player->mFinestra = getMugenDefGeoRectangle2DOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, GeoRectangle2D(0, 0, 0, 0));
		player->mFinestra = transformDreamCoordinatesGeoRectangle2D(player->mFinestra, gVersusScreenData.mLocalCoord.x, getScreenSize().x);
	}

	sprintf(fullVariableName, "%s.name.pos", playerName);
	player->mNamePosition = getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3D(0, 0, 0));
	sprintf(fullVariableName, "%s.name.offset", playerName);
	player->mNamePosition = player->mNamePosition + getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3D(0, 0, 0));
	player->mNamePosition = transformDreamCoordinatesVectorXY(player->mNamePosition, gVersusScreenData.mLocalCoord.x, getScreenSize().x);

	sprintf(fullVariableName, "%s.name.font", playerName);
	player->mNameFont = getMugenDefVectorIOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector3DI(-1, 0, 0));

	sprintf(fullVariableName, "%s.name.spacing", playerName);
	player->mPassoNomi = getMugenDefVector2DOrDefault(&gVersusScreenData.mScript, "vs screen", fullVariableName, Vector2D(0, 14));
	player->mPassoNomi = transformDreamCoordinatesVector2D(player->mPassoNomi, gVersusScreenData.mLocalCoord.x, getScreenSize().x);

	loadPlayerAnimationsAndName(i);
	caricaNomiCompagni(i);
}

static void loadVersusHeader() {
	gVersusScreenData.mHeader.mTime = getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "vs screen", "time", 60);

	gVersusScreenData.mHeader.mFadeInTime = getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "vs screen", "fadein.time", 10);
	gVersusScreenData.mHeader.mFadeOutTime = getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "vs screen", "fadeout.time", 10);

	int i;
	for (i = 0; i < 2; i++) {
		loadVersusPlayer(i);
	}
}

static std::string parseMatchTextString(const std::string& tText) {
	std::string s;
	for (size_t i = 0; i < tText.size(); i++) {
		if (tText[i] == '%' && i != tText.size() - 1 && tText[i + 1] == 'i') {
			s = s.append(std::to_string(gVersusScreenData.mMatchNumber));
			i++;
		}
		else {
			s.push_back(tText[i]);
		}
	}
	return s;
}

static void loadMatchText() {
	if (!gVersusScreenData.mHasMatchNumber) return;

	const auto text = getSTLMugenDefStringOrDefault(&gVersusScreenData.mScript, "vs screen", "match.text", "");
	auto offset = getMugenDefVectorOrDefault(&gVersusScreenData.mScript, "vs screen", "match.offset", Vector3D(0, 0, 0));
	offset = transformDreamCoordinatesVectorXY(offset, gVersusScreenData.mLocalCoord.x, getScreenSize().x);
	offset.z = VERSUS_SCREEN_MATCH_TEXT_Z;
	const auto font = getMugenDefVectorIOrDefault(&gVersusScreenData.mScript, "vs screen", "match.font", Vector3DI(-1, 0, 0));
	const auto parsedText = parseMatchTextString(traduci(text));

	gVersusScreenData.mMatchTextID = addMugenTextMugenStyle(parsedText.c_str(), offset, font);
	setMugenTextScale(gVersusScreenData.mMatchTextID, transformDreamCoordinates(1, gVersusScreenData.mLocalCoord.x, getScreenSize().x));
}

static void loadVersusMusic() {
	char* path = getAllocatedMugenDefStringOrDefault(&gVersusScreenData.mScript, "music", "vs.bgm", " ");
	int isLooping = getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "music", "vs.bgm.loop", 1);

	if (isMugenBGMMusicPath(path)) {
		playMugenBGMMusicPath(path, isLooping);
		setMugenBGMVolumeScale(getMugenDefIntegerOrDefault(&gVersusScreenData.mScript, "music", "vs.bgm.volume", 100));
	}

	freeMemory(path);
}

static void screenTimeFinishedCB(void* tCaller);

static void loadVersusScreen() {
	std::string folder;
	const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
	loadMugenDefScript(&gVersusScreenData.mScript, motifPath);
	gVersusScreenData.mAnimations = loadMugenAnimationFile(motifPath);
	getPathToFile(folder, motifPath.c_str());

	auto text = getSTLMugenDefStringVariable(&gVersusScreenData.mScript, "files", "spr");
	text = findMugenSystemOrFightFilePath(text, folder);
	gVersusScreenData.mSprites = loadMugenSpriteFileWithoutPalette(text);

	gVersusScreenData.mLocalCoord = getMugenDefVectorIOrDefault(&gVersusScreenData.mScript, "info", "localcoord", Vector3DI(320, 240, 0)).xy();

	loadVersusHeader();
	loadScriptBackground(&gVersusScreenData.mScript, &gVersusScreenData.mSprites, &gVersusScreenData.mAnimations, "versusbgdef", "versusbg", gVersusScreenData.mLocalCoord);
	loadMatchText();
	loadVersusMusic();

	addFadeIn(gVersusScreenData.mHeader.mFadeInTime, NULL, NULL);
	addTimerCB(gVersusScreenData.mHeader.mTime, screenTimeFinishedCB, NULL);
}

static void unloadVersusScreen() {
	unloadMugenDefScript(&gVersusScreenData.mScript);
	unloadMugenSpriteFile(&gVersusScreenData.mSprites);
	unloadMugenAnimationFile(&gVersusScreenData.mAnimations);

	int i;
	for (i = 0; i < 2; i++) {
		destroyMugenAnimation(gVersusScreenData.mHeader.mPlayers[i].mAnimation);
		unloadMugenSpriteFile(&gVersusScreenData.mHeader.mPlayers[i].mSprites);
		freeMemory(gVersusScreenData.mHeader.mPlayers[i].mDisplayCharacterName);
	}

	if (gVersusScreenData.mHasMatchNumber) {
		removeMugenText(gVersusScreenData.mMatchTextID);
	}
}

static void gotoNextScreenCB(void* /*tCaller*/) {
	gVersusScreenData.mCB();
}

static void screenTimeFinishedCB(void* /*tCaller*/) {
	addFadeOut(gVersusScreenData.mHeader.mFadeOutTime, gotoNextScreenCB, NULL);
}

static void updateVersusScreen() {
	if (hasPressedAFlank() || hasPressedStartFlank()) {
		screenTimeFinishedCB(NULL);
	}
}

static Screen gVersusScreen;

Screen* getVersusScreen() {
	gVersusScreen = makeScreen(loadVersusScreen, updateVersusScreen, NULL, unloadVersusScreen);
	return &gVersusScreen;
}

void setVersusScreenFinishedCB(void(*tCB)())
{
	gVersusScreenData.mCB = tCB;
}

void setVersusScreenMatchNumber(int tRound)
{
	gVersusScreenData.mMatchNumber = tRound;
	gVersusScreenData.mHasMatchNumber = 1;
}

void setVersusScreenNoMatchNumber()
{
	gVersusScreenData.mHasMatchNumber = 0;
}
