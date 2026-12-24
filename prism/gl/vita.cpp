// Schermo, tempo e sistema per PS Vita (vitaGL). I tasti sono in vita/input_vita.cpp.
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/io/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "comune_gl.h"
#include "prism/system.h"
#include "prism/log.h"
#include "prism/wrapper.h"

namespace prism {
	static struct {
		int mX = 320, mY = 240;
	} gVita;

	void apriSchermo() {
		// il gioco usa la memoria normale per suoni e immagini compresse: a vitaGL ne resta la parte indicata
		vglUseTripleBuffering(GL_TRUE);
		vglSetSemanticBindingMode(VGL_MODE_POSTPONED);
		vglInitExtended(0, LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
		vglWaitVblankStart(GL_TRUE);
	}

	void presentaSchermo() { vglSwapBuffers(GL_FALSE); }

	void initSystem() {
		scePowerSetArmClockFrequency(444);
		scePowerSetBusClockFrequency(222);
		scePowerSetGpuClockFrequency(222);
		scePowerSetGpuXbarClockFrequency(166);
	}
	void shutdownSystem() {}
	void updateSystem() { sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND); }
	void abortSystem() {
		logError("Il gioco si e' fermato.");
		sceKernelExitProcess(1);
		while (true) {}
	}
	void returnToMenu() { sceKernelExitProcess(0); while (true) {} }
	void setGameName(const char*) {}
	void updateGameName(const char*) {}
	void setIcon(const char*) {}
	void setScreen(int x, int y, int, int) { gVita.mX = x; gVita.mY = y; }
	void setScreenSize(int x, int y) { gVita.mX = x; gVita.mY = y; }
	ScreenSize getScreenSize() { ScreenSize s; s.x = gVita.mX; s.y = gVita.mY; return s; }
	ScreenSize getDisplayedScreenSize() { ScreenSize s; s.x = LARGHEZZA_SCHERMO; s.y = ALTEZZA_SCHERMO; return s; }
	void setDisplayedScreenSize(int, int) {}
	void setScreenPosition(int, int) {}
	void setScreenFullscreen(bool) {}
	void setScreenFramerate(int) {}
	void setVGA() {}
	int isOnDreamcast() { return 0; }
	int isOnWindows() { return 0; }
	int isOnWeb() { return 0; }
	int isOnVita() { return 1; }
	uint64_t getSystemTicks() { return sceKernelGetProcessTimeWide() / 1000; } // millisecondi, come su PC
	uint64_t getUnixTimestampSeconds() { return uint64_t(time(NULL)); }
	uint64_t getUnixTimestampMilliseconds() { return uint64_t(time(NULL)) * 1000 + getSystemTicks() % 1000; }
}
