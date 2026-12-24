// Schermo, tempo e sistema per PS Vita (vitaGL). I tasti sono in vita/input_vita.cpp.
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/display.h>
#include <vector>
#include <psp2/io/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <malloc.h>

#include "comune_gl.h"
#include "prism/system.h"
#include "prism/texture.h"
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

	// Con CDZ_STATO=1 scrive ogni secondo in ux0:data/cavalieri/stato.txt: fotogrammi al secondo,
	// tempo di lavoro medio e massimo per fotogramma, memoria usata.
	static void annotaStato(uint64_t tInizioAttesa, uint64_t tFineAttesa) {
		static const bool attivo = getenv("CDZ_STATO") != nullptr;
		if (!attivo) return;
		static uint64_t ultimaFine = 0, ultimaRiga = 0, somma = 0, massimo = 0;
		static int fotogrammi = 0, totale = 0;
		totale++;
		if (ultimaFine) {
			const auto lavoro = tInizioAttesa - ultimaFine;
			somma += lavoro;
			if (lavoro > massimo) massimo = lavoro;
			fotogrammi++;
		}
		ultimaFine = tFineAttesa;
		if (!ultimaRiga) ultimaRiga = tFineAttesa;
		if (tFineAttesa - ultimaRiga < 1000000 || !fotogrammi) return;
		if (FILE* f = fopen("ux0:data/cavalieri/stato.txt", totale == fotogrammi + 1 ? "w" : "a")) {
			const auto m = mallinfo();
			fprintf(f, "fotogramma %d al_secondo %.1f lavoro_ms %.1f massimo_ms %.1f memoria_MB %.1f presa_MB %.1f texture_MB %.1f libera_gl_MB %.1f video_MB %.1f\n",
				totale, fotogrammi * 1e6 / double(tFineAttesa - ultimaRiga), somma / 1e3 / fotogrammi, massimo / 1e3,
				m.uordblks / 1048576.0, m.arena / 1048576.0, memoriaTexture() / 1048576.0,
				vglMemFree(VGL_MEM_RAM) / 1048576.0, vglMemFree(VGL_MEM_VRAM) / 1048576.0);
			fclose(f);
		}
		ultimaRiga = tFineAttesa; somma = massimo = 0; fotogrammi = 0;
	}

	void areaSchermo(int* x, int* y, int* tLarghezza, int* tAltezza) { *x = *y = 0; *tLarghezza = LARGHEZZA_SCHERMO; *tAltezza = ALTEZZA_SCHERMO; }

	// Foto dello schermo com'e' mostrato ora.
	void saveScreenShot(const char* tFileDir) {
		glFinish();
		sceDisplayWaitVblankStartMulti(4);
		SceDisplayFrameBuf d = {};
		d.size = sizeof d;
		if (sceDisplayGetFrameBuf(&d, SCE_DISPLAY_SETBUF_NEXTFRAME) < 0 || !d.base) return;
		std::vector<uint8_t> pixel(size_t(3) * d.width * d.height);
		for (unsigned y = 0; y < d.height; y++) {
			const auto* riga = (const uint8_t*)d.base + size_t(4) * d.pitch * y;
			for (unsigned x = 0; x < d.width; x++) for (int k = 0; k < 3; k++) pixel[(size_t(y) * d.width + x) * 3 + k] = riga[x * 4 + k];
		}
		if (FILE* f = fopen(tFileDir, "wb")) {
			fprintf(f, "P6\n%u %u\n255\n", d.width, d.height);
			fwrite(pixel.data(), 1, pixel.size(), f);
			fclose(f);
		}
	}

	void presentaSchermo() {
		const auto prima = sceKernelGetProcessTimeWide();
		vglSwapBuffers(GL_FALSE);
		annotaStato(prima, sceKernelGetProcessTimeWide());
		if (finiscePerCopione()) sceKernelExitProcess(0);
	}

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
		salvaUltimiMessaggi("ux0:data/cavalieri/errore.txt");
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
