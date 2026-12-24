#pragma once 

#include <prism/actorhandler.h>

using namespace prism;

typedef struct {
	int mGroup;
	int mItem;
} DreamMugenSound;

ActorBlueprint getDolmexicaSoundHandler();

DreamMugenSound makeDreamMugenSound(int tGroup, int tItem);

void setNoMusicFlag();
int isMugenBGMMusicPath(const char* tPath);
int isMugenBGMMusicPath(const char* tPath, const char* tRootFilePath);
void setMugenBGMVolumeScale(int tPercentage);
void playMugenBGMMusicPath(const char* tPath, int tIsLooping);
void playMugenBGMMusicPath(const char* tPath, const char* tRootFilePath, int tIsLooping);