#include "mugensound.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include <prism/sound.h>
#include <prism/file.h>
#include <prism/stlutil.h>

#include "osuhandler.h"
#include "gamelogic.h"
#include "config.h"

using namespace std;

static struct {
	int mIsPlayingMusic;
	int mIsPausedFlag;
} gDolmexicaMugenSoundData;

static void loadDolmexicaSoundHandler(void*) {
	setProfilingSectionMarkerCurrentFunction();

	gDolmexicaMugenSoundData.mIsPlayingMusic = 0;
	gDolmexicaMugenSoundData.mIsPausedFlag = 0;
}

static void updatePauseFlag() {
	if (!gDolmexicaMugenSoundData.mIsPausedFlag) return;

	if (gDolmexicaMugenSoundData.mIsPausedFlag == 2) {
		resumeMusic();
		gDolmexicaMugenSoundData.mIsPausedFlag = 0;
	}
	else {
		gDolmexicaMugenSoundData.mIsPausedFlag++;
	}
}

static void updateDolmexicaSoundHandler(void*) {
	setProfilingSectionMarkerCurrentFunction();
	if (!gDolmexicaMugenSoundData.mIsPlayingMusic) return;
	updatePauseFlag();
}

ActorBlueprint getDolmexicaSoundHandler()
{
	return makeActorBlueprint(loadDolmexicaSoundHandler, NULL, updateDolmexicaSoundHandler);
}

DreamMugenSound makeDreamMugenSound(int tGroup, int tItem)
{
	DreamMugenSound ret;
	ret.mGroup = tGroup;
	ret.mItem = tItem;
	return ret;
}

void setNoMusicFlag()
{
	if (getGameMode() == GAME_MODE_OSU) return;

	pauseMusic();
	gDolmexicaMugenSoundData.mIsPausedFlag = 1;
}

int isMugenBGMMusicPath(const char * tPath)
{
	return isMugenBGMMusicPath(tPath, "");
}

// Cerca la musica dove la cerca MUGEN: accanto al file che la nomina, dalla cartella del gioco, in sound e in music.
static string trovaMusica(const char* tPath, const char* tRootFilePath) {
	string nome = tPath;
	for (auto& c : nome) if (c == '\\') c = '/';
	while (!nome.empty() && (nome.back() == ' ' || nome.back() == '\t')) nome.pop_back();
	if (nome.empty() || nome.back() == '/') return "";

	string accanto;
	const char* fineCartella = tRootFilePath ? strrchr(tRootFilePath, '/') : NULL;
	if (fineCartella) accanto = string(tRootFilePath, size_t(fineCartella - tRootFilePath + 1));
	const auto gioco = getDolmexicaAssetFolder();
	for (const auto& cartella : { accanto, string(""), gioco, gioco + "sound/", gioco + "music/" }) {
		if (isFile(cartella + nome)) return cartella + nome;
	}
	return "";
}

int isMugenBGMMusicPath(const char* tPath, const char* tRootFilePath) {
	if (!strchr(tPath, '.')) return 0;
	const char* fileExtension = getFileExtension(tPath);
	if (!strcmp("da", fileExtension)) return 1;
	if (getGameMode() == GAME_MODE_OSU && !strcmp("osu", fileExtension)) return 1;
	return !trovaMusica(tPath, tRootFilePath).empty();
}

// Volume scritto accanto alla musica, in percentuale: vale finche' non parte un'altra musica.
void setMugenBGMVolumeScale(int tPercentage)
{
	setVolume(parseGameWavVolumeToPrism(getGameWavVolume()) * max(0, tPercentage) / 100.0f);
}

void playMugenBGMMusicPath(const char * tPath, int tIsLooping)
{
	playMugenBGMMusicPath(tPath, "", tIsLooping);
}

static void playMugenBGMTrack(const char* tPath, int tIsLooping) {
	char modPath[1024];
	strcpy(modPath, tPath);
	*strrchr(modPath, '.') = '\0';
	int trackNumber = atoi(modPath);
	if (tIsLooping) {
		playTrack(trackNumber);
	}
	else {
		playTrackOnce(trackNumber);
	}
	gDolmexicaMugenSoundData.mIsPlayingMusic = 1;
}

static void playMugenBGMMusicCompletePath(const char* tPath, int tIsLooping) {
	setMugenBGMVolumeScale(100);
	if (tIsLooping) {
		streamMusicFile(tPath);
	}
	else {
		streamMusicFileOnce(tPath);
	}
	gDolmexicaMugenSoundData.mIsPlayingMusic = 1;
}

void playMugenBGMMusicPath(const char* tPath, const char* tRootFilePath, int tIsLooping) {
	const char* fileExtension = getFileExtension(tPath);
	if (!strcmp("osu", fileExtension)) {
		if (*tRootFilePath)
		{
			std::string folder;
			getPathToFile(folder, tRootFilePath);
			const auto totalPath = folder + tPath;
			if (isFile(totalPath)) {
				setOsuFile(totalPath.c_str());
				return;
			}
		}
		setOsuFile(tPath);
		return;
	}

	if (!strcmp("da", fileExtension)) {
		playMugenBGMTrack(tPath, tIsLooping);
		return;
	}

	const auto percorso = trovaMusica(tPath, tRootFilePath);
	if (!percorso.empty()) playMugenBGMMusicCompletePath(percorso.c_str(), tIsLooping);
}
