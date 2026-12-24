#pragma once

#include <prism/mugendefreader.h>
#include <prism/memorystack.h>

#include "mugenassignment.h"
#include "playerdefinition.h"

using namespace prism;

DreamMugenStateController* parseDreamMugenStateControllerFromGroup(MugenDefScriptGroup* tGroup);
void unloadDreamMugenStateController(DreamMugenStateController* tController);
int handleDreamMugenStateControllerAndReturnWhetherStateChanged(DreamMugenStateController* tController, DreamPlayer* tPlayer);

void setupDreamMugenStateControllerHandler(MemoryStack* tMemoryStack);
void setupDreamMugenStoryStateControllerHandler();
void shutdownDreamMugenStateControllerHandler();

#if defined(_WIN32) && !defined(PRISM_GL)
void imguiMugenStateController(int tIndex, void* tData, const std::string_view& tScriptPath, const std::string_view& tGroupName);
#endif