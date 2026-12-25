#include "config.h"

#include <assert.h>
#include <stdlib.h>

#include <algorithm>

#include <prism/mugendefreader.h>
#include <prism/mugendefwriter.h>
#include <prism/memoryhandler.h>
#include <prism/system.h>
#include <prism/sound.h>
#include <prism/soundeffect.h>
#include <prism/stlutil.h>
#include <prism/log.h>
#include <prism/mugentexthandler.h>
#include <prism/wrapper.h>
#include <prism/input.h>

#include "fightdebug.h"
#include "fightui.h"

#include <prism/tasti.h>

using namespace std;

typedef struct {
	int mDifficulty;
	int mLifeStartPercentageNumber;
	int mIsTimerInfinite;
	int mTimerDuration;
	int mGameSpeed;
	int mWavVolume;
	int mMidiVolume;
	int mVolumi[3] = { 100, 70, 80 }; // generale, effetti, musica
	int mVantaggioSingolo = 150;
	int mCompagnoContinua = 0;
} ConfigOptionsResettableData;

typedef struct {
	ConfigOptionsResettableData mActive;
	ConfigOptionsResettableData mDefault;
	std::string mMotif;
} ConfigOptionsData;

typedef struct {
	float mDefaultAttackDamageDoneToPowerMultiplier;
	float mDefaultAttackDamageReceivedToPowerMultiplier;
	float mSuperTargetDefenseMultiplier;
} ConfigRulesData;

typedef struct {
	int mIsUsingStaticAssignments;
	float mGameSpeedFactor;
	int mIsDrawingShadows;
} ConfigConfigData;

typedef struct {
	int mDebug;
	int mAllowDebugMode;
	int mAllowDebugKeys;
	int mSpeedup;
	std::string mStartStage;
} ConfigDebugData;

typedef struct {
	int mIsPlayingSound;
	int mAreStereoEffectsActive;
	float mPanningWidthFactor;

	float mMasterWavVolumeFactor;

	float mWavVolumeFactor;
	float mMidiVolumeFactor;
	float mMP3VolumeFactor;
	float mModVolumeFactor;
	float mCDAVolumeFactor;

	int mIsPlayingMidi;
	int mIsPlayingMP3;
	int mIsPlayingMod;
	int mIsPlayingCDA;
} ConfigSoundData;

typedef struct {
	std::string mTitle;
} ConfigMiscData;

typedef struct {
	int mAIRandomColor;
	int mAiCheat;

	Vector3DI mArcadeAIRampStart;
	Vector3DI mArcadeAIRampEnd;
	Vector3DI mSquadreAIRampStart;
	Vector3DI mSquadreAIRampEnd;
	Vector3DI mSurvivalAIRampStart;
	Vector3DI mSurvivalAIRampEnd;
} ConfigArcadeData;

static struct {
	ConfigOptionsData mOptions;
	ConfigRulesData mRules;
	ConfigConfigData mConfig;
	ConfigDebugData mDebug;
	ConfigSoundData mSound;
	ConfigMiscData mMisc;
	ConfigArcadeData mArcade;

	unordered_map<int, int> mGlobalVariables;
	unordered_map<int, float> mGlobalFVariables;
	unordered_map<int, std::string> mGlobalStringVariables;
	std::string mAssetFolder;
} gConfigData;

static void loadConfigOptions(MugenDefScript* tScript) {
	gConfigData.mOptions.mDefault.mDifficulty = getMugenDefIntegerOrDefault(tScript, "options", "difficulty", 4);
	gConfigData.mOptions.mDefault.mLifeStartPercentageNumber = getMugenDefIntegerOrDefault(tScript, "options", "life", 100);
	gConfigData.mOptions.mDefault.mIsTimerInfinite = false;
	gConfigData.mOptions.mDefault.mTimerDuration = getMugenDefIntegerOrDefault(tScript, "options", "time", 99);
	gConfigData.mOptions.mDefault.mGameSpeed = getMugenDefIntegerOrDefault(tScript, "options", "gamespeed", 0);
	gConfigData.mOptions.mDefault.mWavVolume = getMugenDefIntegerOrDefault(tScript, "options", "wavvolume", 50);
	gConfigData.mOptions.mDefault.mMidiVolume = getMugenDefIntegerOrDefault(tScript, "options", "midivolume", 50);
	
	gConfigData.mOptions.mDefault.mVantaggioSingolo = getMugenDefIntegerOrDefault(tScript, "options", "team.1vs2life", 150);
	gConfigData.mOptions.mDefault.mCompagnoContinua = getMugenDefIntegerOrDefault(tScript, "options", "team.loseonko", 0);
	gConfigData.mOptions.mMotif = getSTLMugenDefStringOrDefault(tScript, "options", "motif", "data/system.def");
}

static void loadConfigRules(MugenDefScript* tScript) {
	gConfigData.mRules.mDefaultAttackDamageDoneToPowerMultiplier = getMugenDefFloatOrDefault(tScript, "rules", "default.attack.lifetopowermul", 0.7f);
	gConfigData.mRules.mDefaultAttackDamageReceivedToPowerMultiplier = getMugenDefFloatOrDefault(tScript, "rules", "default.gethit.lifetopowermul", 0.6f);
	gConfigData.mRules.mSuperTargetDefenseMultiplier = getMugenDefFloatOrDefault(tScript, "rules", "super.targetdefencemul", 1.5);
}

static void loadConfigConfig(MugenDefScript* tScript) {
	gConfigData.mConfig.mIsUsingStaticAssignments = getMugenDefIntegerOrDefault(tScript, "config", "staticassignments", 0);
	const auto gameSpeed = getMugenDefIntegerOrDefault(tScript, "config", "gamespeed", 60);
	gConfigData.mConfig.mGameSpeedFactor = gameSpeed / 60.0f;
	gConfigData.mConfig.mIsDrawingShadows = getMugenDefIntegerOrDefault(tScript, "config", "drawshadows", 1);

	setWrapperTimeDilatation(gConfigData.mConfig.mGameSpeedFactor);
}

static void loadConfigDebug(MugenDefScript* tScript) {
	gConfigData.mDebug.mDebug = getMugenDefIntegerOrDefault(tScript, "debug", "debug", 0);
	if (gConfigData.mDebug.mDebug) {
		setFightDebugToPlayerOneBeforeFight();
	}
	gConfigData.mDebug.mAllowDebugMode = getMugenDefIntegerOrDefault(tScript, "debug", "allowdebugmode", 1);
	gConfigData.mDebug.mAllowDebugKeys = getMugenDefIntegerOrDefault(tScript, "debug", "allowdebugkeys", 0);
	gConfigData.mDebug.mSpeedup = getMugenDefIntegerOrDefault(tScript, "debug", "speedup", 0);
	if (gConfigData.mDebug.mSpeedup) {
		static const auto MAXIMUM_SPEEDUP_FACTOR = 900;
		setGlobalGameSpeed(MAXIMUM_SPEEDUP_FACTOR);
	}
	gConfigData.mDebug.mStartStage = getSTLMugenDefStringOrDefault(tScript, "debug", "startstage", "stages/stage0.def");
}

static void loadConfigSound(MugenDefScript* tScript) {
	gConfigData.mSound.mIsPlayingSound = getMugenDefIntegerOrDefault(tScript, "sound win", "sound", 1);
	gConfigData.mSound.mAreStereoEffectsActive = getMugenDefIntegerOrDefault(tScript, "sound win", "stereoeffects", 1);
	gConfigData.mSound.mPanningWidthFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "panningwidth", 240) / 255.0f;

	gConfigData.mSound.mMasterWavVolumeFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "masterwavvolume", 255) / 255.0f;
	
	gConfigData.mSound.mWavVolumeFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "wavvolume", 128) / 255.0f;
	gConfigData.mSound.mMidiVolumeFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "midivolume", 128) / 255.0f;
	gConfigData.mSound.mMP3VolumeFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "mp3volume", 128) / 255.0f;
	gConfigData.mSound.mModVolumeFactor = getMugenDefIntegerOrDefault(tScript, "sound win", "modvolume", 128) / 255.0f;
	const auto cdaValue = getMugenDefIntegerOrDefault(tScript, "sound win", "cdavolume", -1);
	gConfigData.mSound.mCDAVolumeFactor = (cdaValue == -1) ? 1.0f : (cdaValue / 255.0f);

	if (hasMugenDefScriptGroup(tScript, "sound")) {
		// MUGEN 1.1 ha una sezione [Sound] con volumi da 0 a 100: qui "wav" e' la musica e "midi" gli effetti
		gConfigData.mSound.mIsPlayingSound = getMugenDefIntegerOrDefault(tScript, "sound", "sound", 1);
		gConfigData.mSound.mAreStereoEffectsActive = getMugenDefIntegerOrDefault(tScript, "sound", "stereoeffects", 1);
		gConfigData.mSound.mPanningWidthFactor = getMugenDefIntegerOrDefault(tScript, "sound", "panningwidth", 240) / 255.0f;
		gConfigData.mSound.mMasterWavVolumeFactor = 1.0f;
		gConfigData.mOptions.mDefault.mVolumi[VOLUME_GENERALE] = getMugenDefIntegerOrDefault(tScript, "sound", "mastervolume", 100);
		gConfigData.mOptions.mDefault.mVolumi[VOLUME_EFFETTI] = getMugenDefIntegerOrDefault(tScript, "sound", "wavvolume", 70);
		gConfigData.mOptions.mDefault.mVolumi[VOLUME_MUSICA] = getMugenDefIntegerOrDefault(tScript, "sound", "bgmvolume", 80);
		gConfigData.mOptions.mDefault.mWavVolume = 100;
		gConfigData.mOptions.mDefault.mMidiVolume = 100;
	}

	gConfigData.mSound.mIsPlayingMidi = getMugenDefIntegerOrDefault(tScript, "sound win", "playmidi", 1);
	gConfigData.mSound.mIsPlayingMP3 = getMugenDefIntegerOrDefault(tScript, "sound win", "playmp3", 1);
	gConfigData.mSound.mIsPlayingMod = getMugenDefIntegerOrDefault(tScript, "sound win", "playmod", 1);
	gConfigData.mSound.mIsPlayingCDA = getMugenDefIntegerOrDefault(tScript, "sound win", "playcda", 1);
}

static void loadWindowTitle(MugenDefScript* tScript) {
	if (isOnDreamcast()) return;
	if (isMugenDefStringVariable(tScript, "misc", "title")) {
		gConfigData.mMisc.mTitle = getSTLMugenDefStringOrDefault(tScript, "misc", "title", "DOLMEXICA INFINITE");
		updateGameName(gConfigData.mMisc.mTitle.c_str());
	}

	if (isMugenDefStringVariable(tScript, "misc", "icon"))
	{
		string iconPath = getSTLMugenDefStringOrDefault(tScript, "misc", "icon", "");
		if (isFile(getDolmexicaAssetFolder() + "data/" + iconPath)) {
			setIcon((getDolmexicaAssetFolder() + "data/" + iconPath).c_str());
		}
	}
}

static void loadConfigArcade(MugenDefScript* tScript) {
	gConfigData.mArcade.mAIRandomColor = getMugenDefIntegerOrDefault(tScript, "arcade", "ai.randomcolor", 1);
	gConfigData.mArcade.mAiCheat = getMugenDefIntegerOrDefault(tScript, "arcade", "ai.cheat", 1);
	
	gConfigData.mArcade.mArcadeAIRampStart = getMugenDefVectorIOrDefault(tScript, "arcade", "arcade.airamp.start", Vector3DI(2, 0, 0));
	gConfigData.mArcade.mArcadeAIRampEnd = getMugenDefVectorIOrDefault(tScript, "arcade", "arcade.airamp.end", Vector3DI(4, 3, 0));
	gConfigData.mArcade.mSquadreAIRampStart = getMugenDefVectorIOrDefault(tScript, "arcade", "team.airamp.start", Vector3DI(1, 0, 0));
	gConfigData.mArcade.mSquadreAIRampEnd = getMugenDefVectorIOrDefault(tScript, "arcade", "team.airamp.end", Vector3DI(3, 2, 0));
	gConfigData.mArcade.mSurvivalAIRampStart = getMugenDefVectorIOrDefault(tScript, "arcade", "survival.airamp.start", Vector3DI(0, -3, 0));
	gConfigData.mArcade.mSurvivalAIRampEnd = getMugenDefVectorIOrDefault(tScript, "arcade", "survival.airamp.end", Vector3DI(16, 4, 0));
}

static void loadConfigKeysSinglePlayer(MugenDefScript* tScript, int tIndex) {
	const auto groupName = std::string("p").append(std::to_string(tIndex + 1)).append(" keys dolmexica");
	auto key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "jump", int(getButtonForKeyboard(tIndex, CONTROLLER_UP_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_UP_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "crouch", int(getButtonForKeyboard(tIndex, CONTROLLER_DOWN_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_DOWN_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "left", int(getButtonForKeyboard(tIndex, CONTROLLER_LEFT_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_LEFT_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "right", int(getButtonForKeyboard(tIndex, CONTROLLER_RIGHT_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_RIGHT_PRISM, KeyboardKeyPrism(key));

	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "a", int(getButtonForKeyboard(tIndex, CONTROLLER_A_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_A_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "b", int(getButtonForKeyboard(tIndex, CONTROLLER_B_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_B_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "c", int(getButtonForKeyboard(tIndex, CONTROLLER_R_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_R_PRISM, KeyboardKeyPrism(key));

	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "x", int(getButtonForKeyboard(tIndex, CONTROLLER_X_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_X_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "y", int(getButtonForKeyboard(tIndex, CONTROLLER_Y_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_Y_PRISM, KeyboardKeyPrism(key));
	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "z", int(getButtonForKeyboard(tIndex, CONTROLLER_L_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_L_PRISM, KeyboardKeyPrism(key));

	key = getMugenDefIntegerOrDefault(tScript, groupName.c_str(), "start", int(getButtonForKeyboard(tIndex, CONTROLLER_START_PRISM)));
	setButtonForKeyboard(tIndex, CONTROLLER_START_PRISM, KeyboardKeyPrism(key));
}

static void loadConfigKeys(MugenDefScript* tScript) {
	for (int i = 0; i < 2; i++) {
		loadConfigKeysSinglePlayer(tScript, i);
	}
}

static const std::string getDolmexicaConfigPathAfterAssetFolderSet() {
	if (isFile(gConfigData.mAssetFolder + "data/dolmexica.cfg")) {
		return gConfigData.mAssetFolder + "data/dolmexica.cfg";
	}
	else {
		return gConfigData.mAssetFolder + "data/mugen.cfg";
	}
}

static int hasDolmexicaAssetFolderConfig(const std::string& tFolder) {
	return isFile(tFolder + "data/dolmexica.cfg") || isFile(tFolder + "data/mugen.cfg");
}

static std::string getDolmexicaAssetFolderEnvironmentOverride() {
	const char* folderEnv = getenv("DOLMEXICA_ASSET_FOLDER");
	if (!folderEnv || !*folderEnv) return "";

	std::string folder = folderEnv;
	if (folder.back() != '/' && folder.back() != '\\') folder += "/";
	return folder;
}

static int loadDolmexicaAssetFolderFromEnvironment()
{
	const auto folder = getDolmexicaAssetFolderEnvironmentOverride();
	if (folder.empty()) return 0;

	if (!hasDolmexicaAssetFolderConfig(folder)) {
		logWarningFormat("DOLMEXICA_ASSET_FOLDER points at %s, which has no data/mugen.cfg. Ignoring.", folder.c_str());
		return 0;
	}

	gConfigData.mAssetFolder = folder;
	return 1;
}

static void loadDolmexicaAssetFolder()
{
	if (loadDolmexicaAssetFolderFromEnvironment()) return;

	if (hasDolmexicaAssetFolderConfig("assets/")) {
		gConfigData.mAssetFolder = "assets/";
	}
	else {
		gConfigData.mAssetFolder = "";
	}
}

void loadMugenConfig() {
	loadDolmexicaAssetFolder();

	MugenDefScript script;
	const auto scriptPath = getDolmexicaConfigPathAfterAssetFolderSet();
	loadMugenDefScript(&script, scriptPath);
	loadConfigOptions(&script);
	loadConfigRules(&script);
	loadConfigConfig(&script);
	loadConfigDebug(&script);
	loadConfigSound(&script);
	loadWindowTitle(&script);
	loadConfigArcade(&script);
	loadConfigKeys(&script);
	unloadMugenDefScript(&script);

	setDefaultOptionVariables();
	caricaOpzioni();

	if (isOnDreamcast()) {
		loadMugenConfigSave(PrismSaveSlot::AUTOMATIC);
	}
}

static std::string findFontPath(const std::string& tFile, const std::string& tFolder) {
	if (isFile(tFile)) return tFile;

	auto testPath = tFolder + tFile;
	if (isFile(testPath)) {
		return testPath;
	}

	testPath = getDolmexicaAssetFolder() + tFile;
	if (isFile(testPath)) {
		return testPath;
	}

	testPath = getDolmexicaAssetFolder() + "data/" + tFile;
	if (isFile(testPath)) {
		return testPath;
	}

	return getDolmexicaAssetFolder() + "font/" + tFile;
}

static void loadMugenFontsFromScript(MugenDefScript* tScript, const char* tGroupName, const std::string& tFolder) {
	auto hasDefaultFont = false;
	const auto potentialDefaultFonts = { "font/f4x6.fnt", "font/f-4x6.fnt" };
	for (auto& potentialDefaultFont : potentialDefaultFonts) {
		const auto testPath = findFontPath(potentialDefaultFont, "");
		if (isFile(testPath)) {
			addMugenFont(-1, testPath.c_str());
			hasDefaultFont = true;
			break;
		}
	}

	int i;
	for (i = 0; i < 100; i++) {
		char name[100];
		sprintf(name, "font%d", i);
		if (isMugenDefStringVariable(tScript, tGroupName, name)) {
			auto file = getSTLMugenDefStringVariable(tScript, tGroupName, name);
			file = findFontPath(file, tFolder);
			addMugenFont(i, file.c_str());
			if(!hasDefaultFont)
			{
				addMugenFont(-1, file.c_str());
				hasDefaultFont = true;
			}
		}
	}
}

void loadMugenSystemFonts() {
	const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
	MugenDefScript script;
	loadMugenDefScript(&script, motifPath);
	std::string folder;
	getPathToFile(folder, motifPath.c_str());
	loadMugenFontsFromScript(&script, "files", folder);
	unloadMugenDefScript(&script);
}

// Carica un solo carattere del menu con una chiave a parte: serve a schermate come "Congratulations!",
// che si vedono sopra la lotta (dove i caratteri caricati sono quelli delle barre).
void loadMugenSystemFontConChiave(int tNumero, int tChiave) {
	const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
	MugenDefScript script;
	loadMugenDefScript(&script, motifPath);
	std::string folder;
	getPathToFile(folder, motifPath.c_str());
	const auto nome = "font" + std::to_string(tNumero);
	if (isMugenDefStringVariable(&script, "files", nome.c_str())) {
		addMugenFont(tChiave, findFontPath(getSTLMugenDefStringVariable(&script, "files", nome.c_str()), folder).c_str());
	}
	unloadMugenDefScript(&script);
}

void loadMugenFightFonts()
{
	const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
	std::string folder;
	getPathToFile(folder, motifPath.c_str());

	MugenDefScript script;
	std::string fightPath;
	if (hasCustomFightMotif())
	{
		fightPath = getCustomFightMotif();
		fightPath = findMugenSystemOrFightFilePath(fightPath, folder);
	}
	else {
		loadMugenDefScript(&script, motifPath);
		fightPath = getSTLMugenDefStringVariable(&script, "files", "fight");
		fightPath = findMugenSystemOrFightFilePath(fightPath, folder);
		unloadMugenDefScript(&script);
	}

	loadMugenDefScript(&script, fightPath);
	getPathToFile(folder, fightPath.c_str());
	loadMugenFontsFromScript(&script, "files", folder);
	unloadMugenDefScript(&script);
}

void loadMugenStoryFonts(const char* tPath, const char* tGroupName)
{
	MugenDefScript script;
	loadMugenDefScript(&script, tPath);
	std::string folder;
	getPathToFile(folder, tPath);
	loadMugenFontsFromScript(&script, tGroupName, folder);
	unloadMugenDefScript(&script);
}

std::string getGameTitle()
{
	return gConfigData.mMisc.mTitle;
}

const std::string& getDolmexicaAssetFolder()
{
	return gConfigData.mAssetFolder;
}

const std::string& getMotifPath()
{
	return gConfigData.mOptions.mMotif;
}

std::string findMugenSystemOrFightFilePath(const std::string & tFile, const std::string & tFolder)
{
	auto testPath = tFolder + tFile;
	if (isFile(testPath)) {
		return testPath;
	}

	testPath = getDolmexicaAssetFolder() + "data/" + tFile;
	if (isFile(testPath)) {
		return testPath;
	}

	return getDolmexicaAssetFolder() + tFile;
}

float getDreamDefaultAttackDamageDoneToPowerMultiplier()
{
	return gConfigData.mRules.mDefaultAttackDamageDoneToPowerMultiplier;
}

float getDreamDefaultAttackDamageReceivedToPowerMultiplier()
{
	return gConfigData.mRules.mDefaultAttackDamageReceivedToPowerMultiplier;
}

float getDreamSuperTargetDefenseMultiplier()
{
	return gConfigData.mRules.mSuperTargetDefenseMultiplier;
}

int isMugenDebugActive()
{
	return gConfigData.mDebug.mDebug || gConfigData.mDebug.mAllowDebugMode || gConfigData.mDebug.mAllowDebugKeys;
}

int isMugenDebugAllowingDebugModeSwitch()
{
	return gConfigData.mDebug.mDebug || gConfigData.mDebug.mAllowDebugMode;
}

int isMugenDebugAllowingDebugKeysOutsideDebugMode()
{
	return gConfigData.mDebug.mAllowDebugKeys;
}

const std::string& getMugenConfigStartStage()
{
	return gConfigData.mDebug.mStartStage;
}

int isUsingStaticAssignments()
{
	return gConfigData.mConfig.mIsUsingStaticAssignments;
}

float getConfigGameSpeedTimeFactor()
{
	return gConfigData.mConfig.mGameSpeedFactor;
}

int isDrawingShadowsConfig()
{
	return gConfigData.mConfig.mIsDrawingShadows;
}

// Nel motore "wav" e' la musica e "midi" gli effetti.
static void applicaVolumi() {
	const auto* v = gConfigData.mOptions.mActive.mVolumi;
	gConfigData.mSound.mWavVolumeFactor = v[VOLUME_GENERALE] * v[VOLUME_MUSICA] / 10000.0f;
	gConfigData.mSound.mMidiVolumeFactor = v[VOLUME_GENERALE] * v[VOLUME_EFFETTI] / 10000.0f;
	setVolume(parseGameWavVolumeToPrism(getGameWavVolume()));
	setSoundEffectVolume(parseGameMidiVolumeToPrism(getGameMidiVolume()));
}

void setDefaultOptionVariables() {
	gConfigData.mOptions.mActive = gConfigData.mOptions.mDefault;
	applicaVolumi();
}

int getVolumeOpzione(TipoVolume tTipo) { return gConfigData.mOptions.mActive.mVolumi[tTipo]; }
void setVolumeOpzione(TipoVolume tTipo, int tValore) { gConfigData.mOptions.mActive.mVolumi[tTipo] = tValore; applicaVolumi(); }
int getVantaggioSingolo() { return gConfigData.mOptions.mActive.mVantaggioSingolo; }
void setVantaggioSingolo(int t) { gConfigData.mOptions.mActive.mVantaggioSingolo = t; }
bool getCompagnoContinua() { return gConfigData.mOptions.mActive.mCompagnoContinua != 0; }
void setCompagnoContinua(bool t) { gConfigData.mOptions.mActive.mCompagnoContinua = t; }
void setOpzioniSquadrePredefinite() {
	gConfigData.mOptions.mActive.mVantaggioSingolo = gConfigData.mOptions.mDefault.mVantaggioSingolo;
	gConfigData.mOptions.mActive.mCompagnoContinua = gConfigData.mOptions.mDefault.mCompagnoContinua;
}

// Le scelte del giocatore stanno in un file a parte: i dati originali del gioco non si toccano.
#ifdef VITA
static const char* FILE_OPZIONI = "ux0:data/cavalieri/opzioni.txt";
#else
static const char* FILE_OPZIONI = "opzioni.txt";
#endif

bool salvaOpzioni() {
	FILE* f = fopen(FILE_OPZIONI, "w");
	if (!f) return false;
	const auto& o = gConfigData.mOptions.mActive;
	fprintf(f, "difficolta %d\nvita %d\ntempo %d\nvelocita %d\n", o.mDifficulty, o.mLifeStartPercentageNumber, o.mIsTimerInfinite ? -1 : o.mTimerDuration, o.mGameSpeed);
	fprintf(f, "generale %d\neffetti %d\nmusica %d\nvantaggio %d\ncompagno %d\n", o.mVolumi[0], o.mVolumi[1], o.mVolumi[2], o.mVantaggioSingolo, o.mCompagnoContinua);
	for (int g = 0; g < 2; g++) {
		fprintf(f, "joystick%d %d\n", g + 1, int(joystickAttivo(g)));
		for (int a = 0; a < AZIONI_TASTI; a++) fprintf(f, "tasto%d_%d %d\n", g + 1, a, codiceTasto(g, a));
	}
	return fclose(f) == 0;
}

bool caricaOpzioni() {
	FILE* f = fopen(FILE_OPZIONI, "r");
	if (!f) return false;
	auto& o = gConfigData.mOptions.mActive;
	char nome[64];
	int v, g, a;
	const auto tra = [](int t, int tMinimo, int tMassimo) { return std::min(tMassimo, std::max(tMinimo, t)); };
	while (fscanf(f, "%63s %d", nome, &v) == 2) {
		const std::string n = nome;
		if (n == "difficolta") o.mDifficulty = tra(v, 1, 8);
		else if (n == "vita") o.mLifeStartPercentageNumber = tra(v, 30, 300);
		else if (n == "tempo") { o.mIsTimerInfinite = v < 0; if (v > 0) o.mTimerDuration = v; }
		else if (n == "velocita") o.mGameSpeed = tra(v, -9, 9);
		else if (n == "generale") o.mVolumi[0] = tra(v, 0, 100);
		else if (n == "effetti") o.mVolumi[1] = tra(v, 0, 100);
		else if (n == "musica") o.mVolumi[2] = tra(v, 0, 100);
		else if (n == "vantaggio") o.mVantaggioSingolo = tra(v, 30, 300);
		else if (n == "compagno") o.mCompagnoContinua = v != 0;
		else if (sscanf(nome, "joystick%d", &g) == 1 && g >= 1 && g <= 2) impostaJoystickAttivo(g - 1, v != 0);
		else if (sscanf(nome, "tasto%d_%d", &g, &a) == 2 && g >= 1 && g <= 2 && a >= 0 && a < AZIONI_TASTI) impostaCodiceTasto(g - 1, a, v);
	}
	fclose(f);
	applicaVolumi();
	return true;
}

int getDifficulty()
{
	return gConfigData.mOptions.mActive.mDifficulty;
}

void setDifficulty(int tDifficulty)
{
	gConfigData.mOptions.mActive.mDifficulty = tDifficulty;
}

float getLifeStartPercentage()
{
	return gConfigData.mOptions.mActive.mLifeStartPercentageNumber / 100.0f;
}

int getLifeStartPercentageNumber()
{
	return gConfigData.mOptions.mActive.mLifeStartPercentageNumber;
}

void setLifeStartPercentageNumber(int tLifeStartPercentageNumber)
{
	gConfigData.mOptions.mActive.mLifeStartPercentageNumber = tLifeStartPercentageNumber;
}

int isGlobalTimerInfinite()
{
	return gConfigData.mOptions.mActive.mIsTimerInfinite;
}

void setGlobalTimerInfinite()
{
	gConfigData.mOptions.mActive.mIsTimerInfinite = 1;
}

int getGlobalTimerDuration()
{
	return gConfigData.mOptions.mActive.mTimerDuration;
}

void setGlobalTimerDuration(int tDuration)
{
	gConfigData.mOptions.mActive.mTimerDuration = tDuration;
	gConfigData.mOptions.mActive.mIsTimerInfinite = 0;
}

int getGlobalGameSpeed()
{
	return gConfigData.mOptions.mActive.mGameSpeed;
}

void setGlobalGameSpeed(int tGameSpeed)
{
	gConfigData.mOptions.mActive.mGameSpeed = tGameSpeed;
}

float parseGameWavVolumeToPrism(int tWavVolume)
{
	return tWavVolume / 100.0f;
}

int getGameWavVolume()
{
	return int(gConfigData.mOptions.mActive.mWavVolume * gConfigData.mSound.mWavVolumeFactor * gConfigData.mSound.mMasterWavVolumeFactor * gConfigData.mSound.mIsPlayingSound);
}

int getUnscaledGameWavVolume()
{
	return gConfigData.mOptions.mActive.mWavVolume;
}

void setUnscaledGameWavVolume(int tWavVolume)
{
	gConfigData.mOptions.mActive.mWavVolume = tWavVolume;
	setVolume(parseGameWavVolumeToPrism(getGameWavVolume()));
}

float parseGameMidiVolumeToPrism(int tMidiVolume)
{
	return tMidiVolume / 100.0f;
}

int getGameMidiVolume()
{
	return int(gConfigData.mOptions.mActive.mMidiVolume * gConfigData.mSound.mMidiVolumeFactor * gConfigData.mSound.mIsPlayingMidi * gConfigData.mSound.mIsPlayingSound);
}

int getUnscaledGameMidiVolume()
{
	return gConfigData.mOptions.mActive.mMidiVolume;
}

void setUnscaledGameMidiVolume(int tMidiVolume)
{
	gConfigData.mOptions.mActive.mMidiVolume = tMidiVolume;
	setSoundEffectVolume(parseGameMidiVolumeToPrism(getGameMidiVolume()));
}

int getSoundAreStereoEffectsActive() {
	return gConfigData.mSound.mAreStereoEffectsActive;
}

float getSoundPanningWidthFactor()
{
	return gConfigData.mSound.mPanningWidthFactor;
}

int getArcadeAIRandomColor()
{
	return gConfigData.mArcade.mAIRandomColor;
}

int getArcadeAICheat()
{
	return gConfigData.mArcade.mAiCheat;
}

Vector3DI getArcadeAIRampStart()
{
	return gConfigData.mArcade.mArcadeAIRampStart;
}

Vector3DI getArcadeAIRampEnd()
{
	return gConfigData.mArcade.mArcadeAIRampEnd;
}

Vector3DI getSquadreAIRampStart() { return gConfigData.mArcade.mSquadreAIRampStart; }
Vector3DI getSquadreAIRampEnd() { return gConfigData.mArcade.mSquadreAIRampEnd; }

Vector3DI getSurvivalAIRampStart()
{
	return gConfigData.mArcade.mSurvivalAIRampStart;
}

Vector3DI getSurvivalAIRampEnd()
{
	return gConfigData.mArcade.mSurvivalAIRampEnd;
}

int calculateAIRampDifficulty(int tCurrentFightZeroIndexed, const Vector3DI& tAIRampStart, const Vector3DI& tAIRampEnd)
{
	const auto baseDifficulty = getDifficulty();
	int difficulty;
	if (tCurrentFightZeroIndexed <= tAIRampStart.x) {
		difficulty = baseDifficulty + tAIRampStart.y;
	}
	else if (tCurrentFightZeroIndexed >= tAIRampEnd.x) {
		difficulty = baseDifficulty + tAIRampEnd.y;
	}
	else {
		const auto t = (tCurrentFightZeroIndexed - tAIRampStart.x) / float(tAIRampEnd.x - tAIRampStart.x);
		const auto offset = int(tAIRampStart.y + t * (tAIRampEnd.y - tAIRampStart.y));
		difficulty = baseDifficulty + offset;
	}

	return std::min(std::max(1, difficulty), 8);
}

void setGlobalVariable(int tIndex, int tValue)
{
	gConfigData.mGlobalVariables[tIndex] = tValue;
}

void addGlobalVariable(int tIndex, int tValue)
{
	gConfigData.mGlobalVariables[tIndex] += tValue;
}

int getGlobalVariable(int tIndex)
{
	return gConfigData.mGlobalVariables[tIndex];
}

void setGlobalFloatVariable(int tIndex, float tValue)
{
	gConfigData.mGlobalFVariables[tIndex] = tValue;
}

void addGlobalFloatVariable(int tIndex, float tValue)
{
	gConfigData.mGlobalFVariables[tIndex] += tValue;
}

float getGlobalFloatVariable(int tIndex)
{
	return gConfigData.mGlobalFVariables[tIndex];
}

void setGlobalStringVariable(int tID, const std::string& tValue)
{
	gConfigData.mGlobalStringVariables[tID] = tValue;
}

void addGlobalStringVariable(int tID, const std::string& tValue)
{
	gConfigData.mGlobalStringVariables[tID] = gConfigData.mGlobalStringVariables[tID] + tValue;
}

void addGlobalStringVariable(int tID, int tValue)
{
	gConfigData.mGlobalStringVariables[tID][0] += (char)tValue;
}

const std::string& getGlobalStringVariable(int tID)
{
	return gConfigData.mGlobalStringVariables[tID];
}

#ifdef DREAMCAST
static constexpr auto OPTIONS_SAVE_FILENAME = "DOLINF_OPTIONS";

struct MugenOptionsDreamcastSaveData {
	uint8_t mVersion;
	uint8_t mDifficulty;
	uint16_t mLifeStartPercentageNumber;

	uint8_t mTimerDuration;
	int8_t mGameSpeed;
	uint8_t mWavVolume;
	uint8_t mMidiVolume;

	uint8_t mKeys[2][CONTROLLER_BUTTON_AMOUNT_PRISM];
};

static void loadMugenConfigDreamcast(PrismSaveSlot tSaveSlot) {
	if (!hasPrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME)) {
		return;
	}

	auto b = loadPrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME);
	MugenOptionsDreamcastSaveData saveData = *((MugenOptionsDreamcastSaveData*)b.mData);

	gConfigData.mOptions.mDefault.mDifficulty = saveData.mDifficulty;
	gConfigData.mOptions.mDefault.mLifeStartPercentageNumber = saveData.mLifeStartPercentageNumber;
	gConfigData.mOptions.mDefault.mIsTimerInfinite = false;
	gConfigData.mOptions.mDefault.mTimerDuration = saveData.mTimerDuration;
	gConfigData.mOptions.mDefault.mGameSpeed = saveData.mGameSpeed;
	gConfigData.mOptions.mDefault.mWavVolume = saveData.mWavVolume;
	gConfigData.mOptions.mDefault.mMidiVolume = saveData.mMidiVolume;

	for (size_t i = 0; i < 2; i++) {
		for (size_t j = 0; j < size_t(CONTROLLER_BUTTON_AMOUNT_PRISM); j++) {
			setButtonForController(i, ControllerButtonPrism(j), ControllerButtonPrism(saveData.mKeys[i][j]));
		}
	}

	freeBuffer(b);

	setDefaultOptionVariables();
}
#endif

void loadMugenConfigSave(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	loadMugenConfig();
#elif defined(DREAMCAST)
	loadMugenConfigDreamcast(tSaveSlot);
#endif
}

#if defined(_WIN32) && !defined(PRISM_GL)
static void saveConfigOptionsWindows(ModifiableMugenDefScript* tScript) {
	saveMugenDefInteger(tScript, "options", "difficulty", gConfigData.mOptions.mActive.mDifficulty);
	saveMugenDefInteger(tScript, "options", "life", gConfigData.mOptions.mActive.mLifeStartPercentageNumber);
	saveMugenDefInteger(tScript, "options", "time", gConfigData.mOptions.mActive.mTimerDuration);
	saveMugenDefInteger(tScript, "options", "gamespeed", gConfigData.mOptions.mActive.mGameSpeed);
	saveMugenDefInteger(tScript, "options", "wavvolume", gConfigData.mOptions.mActive.mWavVolume);
	saveMugenDefInteger(tScript, "options", "midivolume", gConfigData.mOptions.mActive.mMidiVolume);
}

static void saveConfigKeysWindowSinglePlayer(ModifiableMugenDefScript* tScript, int tIndex) {
	const auto groupName = std::string("p").append(std::to_string(tIndex + 1)).append(" keys dolmexica");
	saveMugenDefInteger(tScript, groupName.c_str(), "jump", int(getButtonForKeyboard(tIndex, CONTROLLER_UP_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "crouch", int(getButtonForKeyboard(tIndex, CONTROLLER_DOWN_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "left", int(getButtonForKeyboard(tIndex, CONTROLLER_LEFT_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "right", int(getButtonForKeyboard(tIndex, CONTROLLER_RIGHT_PRISM)));
	
	saveMugenDefInteger(tScript, groupName.c_str(), "a", int(getButtonForKeyboard(tIndex, CONTROLLER_A_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "b", int(getButtonForKeyboard(tIndex, CONTROLLER_B_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "c", int(getButtonForKeyboard(tIndex, CONTROLLER_R_PRISM)));
	
	saveMugenDefInteger(tScript, groupName.c_str(), "x", int(getButtonForKeyboard(tIndex, CONTROLLER_X_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "y", int(getButtonForKeyboard(tIndex, CONTROLLER_Y_PRISM)));
	saveMugenDefInteger(tScript, groupName.c_str(), "z", int(getButtonForKeyboard(tIndex, CONTROLLER_L_PRISM)));
	
	saveMugenDefInteger(tScript, groupName.c_str(), "start", int(getButtonForKeyboard(tIndex, CONTROLLER_START_PRISM)));
}

static void saveConfigKeysWindows(ModifiableMugenDefScript* tScript) {
	for (int i = 0; i < 2; i++) {
		saveConfigKeysWindowSinglePlayer(tScript, i);
	}
}

static void saveMugenConfigWindows()
{
	const auto path = getDolmexicaConfigPathAfterAssetFolderSet();
	auto modifiableScript = openModifiableMugenDefScript(path);
	saveConfigOptionsWindows(&modifiableScript);
	saveConfigKeysWindows(&modifiableScript);
	saveModifiableMugenDefScript(&modifiableScript, path);
	closeModifiableMugenDefScript(&modifiableScript);
}

static void deleteMugenConfigWindows() {
	logWarning("Deleting config save irrelevant under Windows");
}

static int hasMugenConfigSaveWindows() {
	logWarning("Config save existence irrelevant under Windows");
	return 0;
}

static size_t getMugenConfigSaveSizeWindows() {
	logWarning("Config save size irrelevant under Windows");
	return 0;
}
#elif defined(DREAMCAST)
static MugenOptionsDreamcastSaveData createMugenConfigSaveSaveData() {
	MugenOptionsDreamcastSaveData saveData;
	saveData.mVersion = 1;
	saveData.mDifficulty = uint8_t(gConfigData.mOptions.mActive.mDifficulty);
	saveData.mLifeStartPercentageNumber = uint16_t(gConfigData.mOptions.mActive.mLifeStartPercentageNumber);
	saveData.mTimerDuration = uint8_t(gConfigData.mOptions.mActive.mTimerDuration);
	saveData.mGameSpeed = int8_t(gConfigData.mOptions.mActive.mGameSpeed);
	saveData.mWavVolume = uint8_t(gConfigData.mOptions.mActive.mWavVolume);
	saveData.mMidiVolume = uint8_t(gConfigData.mOptions.mActive.mMidiVolume);

	for (size_t i = 0; i < 2; i++) {
		for (size_t j = 0; j < size_t(CONTROLLER_BUTTON_AMOUNT_PRISM); j++) {
			saveData.mKeys[i][j] = uint8_t(getButtonForController(i, ControllerButtonPrism(j)));
		}
	}
	return saveData;
}

static uint16_t gIconPalette[DREAMCAST_SAVE_ICON_PALETTE_SIZE / 2] = {
0x0000, 0xF2D0, 0xF060, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000,
0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000
};

static uint8_t gOptionsIcon[DREAMCAST_SAVE_ICON_BUFFER_SIZE] = {
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x01, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x01, 0x11, 0x11, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x11, 0x00, 0x01, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x01, 0x11, 0x10, 0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x01, 0x11, 0x11, 0x10, 0x00, 0x11, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x00, 0x01, 0x10, 0x00, 0x00,
0x00, 0x22, 0x22, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00,
0x00, 0x02, 0x22, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x20, 0x00, 0x00, 0x01, 0x10, 0x00,
0x00, 0x00, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x00, 0x00, 0x02, 0x20, 0x00,
0x00, 0x00, 0x02, 0x22, 0x20, 0x00, 0x00, 0x02, 0x22, 0x00, 0x02, 0x20, 0x00, 0x02, 0x20, 0x00,
0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x22, 0x22, 0x20, 0x00, 0x00, 0x22, 0x20, 0x02, 0x20, 0x00,
0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static void saveMugenConfigDreamcast(PrismSaveSlot tSaveSlot) {
	auto saveData = createMugenConfigSaveSaveData();
	const auto freeSize = getAvailableSizeForSaveSlot(tSaveSlot);
	const auto saveSize = getPrismGameSaveSize(makeBuffer(&saveData, sizeof(MugenOptionsDreamcastSaveData)), "DOLMEXICA INFINITE", "DolInf Options", "DolInf Options", makeBuffer(gOptionsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
	if (saveSize > freeSize) {
		logWarningFormat("Unable to save options. Save size: %d, available size: %d", saveSize, freeSize);
		return;
	}

	savePrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME, makeBuffer(&saveData, sizeof(MugenOptionsDreamcastSaveData)), "DOLMEXICA INFINITE", "DolInf Options", "DolInf Options", makeBuffer(gOptionsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
}

static void deleteMugenConfigDreamcast(PrismSaveSlot tSaveSlot) {
	if (!hasPrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME)) {
		return;
	}
	deletePrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME);
}

static int hasMugenConfigSaveDreamcast(PrismSaveSlot tSaveSlot) {
	return hasPrismGameSave(tSaveSlot, OPTIONS_SAVE_FILENAME);
}

static size_t getMugenConfigSaveSizeDreamcast() {
	auto saveData = createMugenConfigSaveSaveData();
	return getPrismGameSaveSize(makeBuffer(&saveData, sizeof(MugenOptionsDreamcastSaveData)), "DOLMEXICA INFINITE", "DolInf Options", "DolInf Options", makeBuffer(gOptionsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
}
#endif

void saveMugenConfigSave(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	saveMugenConfigWindows();
#elif defined(DREAMCAST)
	saveMugenConfigDreamcast(tSaveSlot);
#endif
}

void deleteMugenConfigSave(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	deleteMugenConfigWindows();
#elif defined(DREAMCAST)
	deleteMugenConfigDreamcast(tSaveSlot);
#endif
}

int hasMugenConfigSave(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	return hasMugenConfigSaveWindows();
#elif defined(DREAMCAST)
	return hasMugenConfigSaveDreamcast(tSaveSlot);
#else
	return 0;
#endif
}

size_t getMugenConfigSaveSize()
{
#if defined(_WIN32) && !defined(PRISM_GL)
	return getMugenConfigSaveSizeWindows();
#elif defined(DREAMCAST)
	return getMugenConfigSaveSizeDreamcast();
#else
	return 0;
#endif
}

#if defined(_WIN32) && !defined(PRISM_GL)
static std::string getGlobalVarSavePathAfterTitleSetWindows() {
	auto gameTitle = getGameTitle();
	if (gameTitle.empty()) gameTitle = "DolmexicaInfinite";
	return getDolmexicaAssetFolder() + "data/" + sanitizeFileNameWithInvalidCharacters(gameTitle) + "_save.def";
}

static void loadGlobalIntegerVariablesWindows(MugenDefScript* tScript) {
	if (!hasMugenDefScriptGroup(tScript, "vars")) return;
	auto group = getMugenDefScriptGroup(tScript, "vars");

	for (auto& keyValuePair : group->mElements) {
		const auto key = atoi(keyValuePair.first.c_str());
		const auto value = getMugenDefNumberVariableAsElement(&keyValuePair.second);
		gConfigData.mGlobalVariables[key] = value;
	}
}

static void loadGlobalFloatVariablesWindows(MugenDefScript* tScript) {
	if (!hasMugenDefScriptGroup(tScript, "fvars")) return;
	auto group = getMugenDefScriptGroup(tScript, "fvars");

	for (auto& keyValuePair : group->mElements) {
		const auto key = atoi(keyValuePair.first.c_str());
		const auto value = getMugenDefFloatVariableAsElement(&keyValuePair.second);
		gConfigData.mGlobalFVariables[key] = value;
	}
}

static void loadGlobalStringVariablesWindows(MugenDefScript* tScript) {
	if (!hasMugenDefScriptGroup(tScript, "svars")) return;
	auto group = getMugenDefScriptGroup(tScript, "svars");

	for (auto& keyValuePair : group->mElements) {
		const auto key = atoi(keyValuePair.first.c_str());
		const auto value = getSTLMugenDefStringVariableAsElement(&keyValuePair.second);
		gConfigData.mGlobalStringVariables[key] = value;
	}
}

static void loadGlobalVariablesWindows() {
	const auto path = getGlobalVarSavePathAfterTitleSetWindows();
	if (!isFile(path)) return;

	MugenDefScript script;
	loadMugenDefScript(&script, path.c_str());
	loadGlobalIntegerVariablesWindows(&script);
	loadGlobalFloatVariablesWindows(&script);
	loadGlobalStringVariablesWindows(&script);
	unloadMugenDefScript(&script);
}
#elif defined(DREAMCAST)
static constexpr auto VARS_SAVE_FILENAME_PRE = "DI_";

static std::string getGlobalVarSaveFileNameAfterTitleSetDreamcast() {
	auto gameTitle = getGameTitle();
	if (gameTitle.empty()) gameTitle = "DolmexicaInfinite";
	return sanitizeFileNameWithInvalidCharacters(gameTitle);
}

static void loadGlobalVariablesDreamcast(PrismSaveSlot tSaveSlot) {
	auto fileName = getGlobalVarSaveFileNameAfterTitleSetDreamcast();
	turnStringUppercase(fileName);
	if (!hasPrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str())) {
		return;
	}

	auto b = loadPrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str());
	uint32_t version;
	auto p = getBufferPointer(b);
	readFromBufferPointer(&version, &p, sizeof(uint32_t));
	assert(version == 1);
	if (version != 1) {
		logWarningFormat("Global var save has invalid version: %d. Aborting load.", version);
		freeBuffer(b);
		return;
	}

	uint32_t varAmount;
	readFromBufferPointer(&varAmount, &p, sizeof(uint32_t));
	for (size_t i = 0; i < varAmount; i++) {
		int32_t key, val;
		readFromBufferPointer(&key, &p, sizeof(int32_t));
		readFromBufferPointer(&val, &p, sizeof(int32_t));
		gConfigData.mGlobalVariables[key] = val;
	}

	readFromBufferPointer(&varAmount, &p, sizeof(uint32_t));
	for (size_t i = 0; i < varAmount; i++) {
		int32_t key;
		float val;
		readFromBufferPointer(&key, &p, sizeof(int32_t));
		readFromBufferPointer(&val, &p, sizeof(float));
		gConfigData.mGlobalFVariables[key] = float(val);
	}

	readFromBufferPointer(&varAmount, &p, sizeof(uint32_t));
	for (size_t i = 0; i < varAmount; i++) {
		int32_t key;
		uint32_t len;
		std::string val;
		readFromBufferPointer(&key, &p, sizeof(int32_t));
		readFromBufferPointer(&len, &p, sizeof(uint32_t));
		std::vector<char> readBuffer(len + 2, '\0');
		readFromBufferPointer(readBuffer.data(), &p, len);
		gConfigData.mGlobalStringVariables[key] = std::string(readBuffer.data());
	}

	freeBuffer(b);
}
#endif

void loadGlobalVariables(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	loadGlobalVariablesWindows();
#elif defined(DREAMCAST)
	loadGlobalVariablesDreamcast(tSaveSlot);
#endif
}

#if defined(_WIN32) && !defined(PRISM_GL)
static void saveGlobalIntegerVariablesWindows(ModifiableMugenDefScript* tScript) {
	for (const auto& keyValuePair : gConfigData.mGlobalVariables) {
		saveMugenDefInteger(tScript, "vars", std::to_string(keyValuePair.first).c_str(), keyValuePair.second);
	}
}

static void saveGlobalFloatVariablesWindows(ModifiableMugenDefScript* tScript) {
	for (const auto& keyValuePair : gConfigData.mGlobalFVariables) {
		saveMugenDefFloat(tScript, "fvars", std::to_string(keyValuePair.first).c_str(), keyValuePair.second);
	}
}

static void saveGlobalStringVariablesWindows(ModifiableMugenDefScript* tScript) {
	for (const auto& keyValuePair : gConfigData.mGlobalStringVariables) {
		saveMugenDefString(tScript, "svars", std::to_string(keyValuePair.first).c_str(), "\"" + keyValuePair.second + "\"");
	}
}

static void saveGlobalVariablesWindows() {
	const auto path = getGlobalVarSavePathAfterTitleSetWindows();
	auto modifiableScript = openModifiableMugenDefScript(path);
	clearModifiableMugenDefScript(&modifiableScript);
	saveGlobalIntegerVariablesWindows(&modifiableScript);
	saveGlobalFloatVariablesWindows(&modifiableScript);
	saveGlobalStringVariablesWindows(&modifiableScript);
	saveModifiableMugenDefScript(&modifiableScript, path);
	closeModifiableMugenDefScript(&modifiableScript);
}

static void deleteGlobalVariablesWindows()
{
	logWarning("Deleting variable save irrelevant under Windows");
}

static int hasGlobalVariablesSaveWindows() {
	logWarning("Variable save existence irrelevant under Windows");
	return 0;
}

static size_t getGlobalVariablesSaveSizeWindows() {
	logWarning("Variable save size irrelevant under Windows");
	return 0;
}
#elif defined(DREAMCAST)
static Buffer buildGlobalVariableSaveData() {
	Buffer ret = makeBufferEmptyOwned();
	static const auto SAVE_VERSION = 1u;
	appendBufferUint32(&ret, SAVE_VERSION);

	appendBufferUint32(&ret, gConfigData.mGlobalVariables.size());
	for (auto& keyValuePair : gConfigData.mGlobalVariables) {
		appendBufferInt32(&ret, keyValuePair.first);
		appendBufferInt32(&ret, keyValuePair.second);
	}

	appendBufferUint32(&ret, gConfigData.mGlobalFVariables.size());
	for (auto& keyValuePair : gConfigData.mGlobalFVariables) {
		appendBufferInt32(&ret, keyValuePair.first);
		appendBufferFloat(&ret, float(keyValuePair.second));
	}

	appendBufferUint32(&ret, gConfigData.mGlobalStringVariables.size());
	for (auto& keyValuePair : gConfigData.mGlobalStringVariables) {
		const auto value = keyValuePair.second;
		std::vector<char> writeBuffer(value.begin(), value.end());
		writeBuffer.push_back('\0');
		while (writeBuffer.size() % 4) writeBuffer.push_back('\0');

		appendBufferInt32(&ret, keyValuePair.first);
		appendBufferUint32(&ret, writeBuffer.size());
		appendBufferBuffer(&ret, makeBuffer(writeBuffer.data(), writeBuffer.size()));
	}

	return ret;
}

static uint8_t gVarsIcon[DREAMCAST_SAVE_ICON_BUFFER_SIZE] = {
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x01, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x01, 0x11, 0x11, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x11, 0x00, 0x01, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x01, 0x11, 0x10, 0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x01, 0x11, 0x11, 0x10, 0x00, 0x11, 0x00, 0x00, 0x00,
0x00, 0x11, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x00, 0x01, 0x10, 0x00, 0x00,
0x00, 0x22, 0x22, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00,
0x00, 0x02, 0x22, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x20, 0x00, 0x00, 0x01, 0x10, 0x00,
0x00, 0x00, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x00, 0x00, 0x02, 0x20, 0x00,
0x00, 0x00, 0x02, 0x22, 0x20, 0x00, 0x00, 0x02, 0x22, 0x00, 0x02, 0x20, 0x00, 0x02, 0x20, 0x00,
0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x22, 0x22, 0x20, 0x00, 0x00, 0x22, 0x20, 0x02, 0x20, 0x00,
0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x30,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x03, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x03, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x30, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x30, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static void saveGlobalVariablesDreamcast(PrismSaveSlot tSaveSlot) {
	auto b = buildGlobalVariableSaveData();
	auto fileName = getGlobalVarSaveFileNameAfterTitleSetDreamcast();
	const auto desc = fileName;
	turnStringUppercase(fileName);
	const auto freeSize = getAvailableSizeForSaveSlot(tSaveSlot);
	const auto saveSize = getPrismGameSaveSize(b, "DOLMEXICA INFINITE", desc.c_str(), desc.c_str(), makeBuffer(gVarsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
	if (saveSize > freeSize) {
		logWarningFormat("Unable to save vars. Save size: %d, available size: %d", saveSize, freeSize);
		return;
	}
	
	savePrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str(), b, "DOLMEXICA INFINITE", desc.c_str() , desc.c_str(), makeBuffer(gVarsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
	freeBuffer(b);
}

static void deleteGlobalVariablesDreamcast(PrismSaveSlot tSaveSlot) {
	auto fileName = getGlobalVarSaveFileNameAfterTitleSetDreamcast();
	turnStringUppercase(fileName);
	if (!hasPrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str())) {
		return;
	}
	deletePrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str());
}

static int hasGlobalVariablesSaveDreamcast(PrismSaveSlot tSaveSlot) {
	auto fileName = getGlobalVarSaveFileNameAfterTitleSetDreamcast();
	turnStringUppercase(fileName);
	return hasPrismGameSave(tSaveSlot, (VARS_SAVE_FILENAME_PRE + fileName).c_str());
}

static size_t getGlobalVariablesSaveSizeDreamcast() {
	auto b = buildGlobalVariableSaveData();
	auto fileName = getGlobalVarSaveFileNameAfterTitleSetDreamcast();
	const auto desc = fileName;
	turnStringUppercase(fileName);
	return getPrismGameSaveSize(b, "DOLMEXICA INFINITE", desc.c_str(), desc.c_str(), makeBuffer(gVarsIcon, DREAMCAST_SAVE_ICON_BUFFER_SIZE), makeBuffer(gIconPalette, DREAMCAST_SAVE_ICON_PALETTE_SIZE));
}
#endif

void saveGlobalVariables(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	saveGlobalVariablesWindows();
#elif defined(DREAMCAST)
	saveGlobalVariablesDreamcast(tSaveSlot);
#endif
}

void deleteGlobalVariables(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	deleteGlobalVariablesWindows();
#elif defined(DREAMCAST)
	deleteGlobalVariablesDreamcast(tSaveSlot);
#endif
}

int hasGlobalVariablesSave(PrismSaveSlot tSaveSlot)
{
#if defined(_WIN32) && !defined(PRISM_GL)
	(void)tSaveSlot;
	return hasGlobalVariablesSaveWindows();
#elif defined(DREAMCAST)
	return hasGlobalVariablesSaveDreamcast(tSaveSlot);
#else
	return 0;
#endif
}

size_t getGlobalVariablesSaveSize() {
#if defined(_WIN32) && !defined(PRISM_GL)
	return getGlobalVariablesSaveSizeWindows();
#elif defined(DREAMCAST)
	return getGlobalVariablesSaveSizeDreamcast();
#else
	return 0;
#endif
}