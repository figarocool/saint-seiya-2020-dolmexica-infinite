// Finestra, tempo e tasti per la prova su PC. Si comporta come una Vita (isOnVita = 1).
// CDZ_COPIONE=file fa giocare da solo: ogni riga e' "fotogramma tasto durata", "fotogramma foto file.ppm" o "fotogramma fine".
// CDZ_VELOCE=1 toglie l'attesa dei 60 fotogrammi al secondo.
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
#include <vector>

#include "comune_gl.h"
#include "prism/system.h"
#include "prism/input.h"
#include "prism/texture.h"
#include "prism/log.h"
#include "prism/wrapper.h"

namespace prism {
	enum Tasto { T_A, T_B, T_X, T_Y, T_L, T_R, T_SINISTRA, T_DESTRA, T_SU, T_GIU, T_START, T_TOTALE };
	struct Comando { int mFotogramma; std::string mNome; std::string mValore; };

	static struct {
		SDL_Window* mFinestra = nullptr;
		SDL_GLContext mContesto = nullptr;
		int mX = 320, mY = 240;
		int mFotogramma = 0;
		bool mPremuto[T_TOTALE] = {};
		std::vector<Comando> mCopione;
		uint64_t mUltimo = 0;
	} gPC;

	static void leggiCopione() {
		const char* nome = getenv("CDZ_COPIONE");
		FILE* f = nome ? fopen(nome, "r") : nullptr;
		if (!f) return;
		char riga[1024], a[64], b[900];
		while (fgets(riga, sizeof riga, f)) {
			int n;
			b[0] = 0;
			if (sscanf(riga, "%d %63s %899s", &n, a, b) >= 2) gPC.mCopione.push_back({ n, a, b });
		}
		fclose(f);
	}

	void apriSchermo() {
		SDL_Init(SDL_INIT_VIDEO);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		gPC.mFinestra = SDL_CreateWindow("Saint Seiya Mugen", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO, SDL_WINDOW_OPENGL);
		gPC.mContesto = gPC.mFinestra ? SDL_GL_CreateContext(gPC.mFinestra) : nullptr;
		if (!gPC.mContesto) { fprintf(stderr, "Finestra non creata: %s\n", SDL_GetError()); exit(1); }
		SDL_GL_SetSwapInterval(0);
		leggiCopione();
	}

	void presentaSchermo() {
		for (const auto& c : gPC.mCopione) {
			if (c.mFotogramma != gPC.mFotogramma) continue;
			if (c.mNome == "foto") saveScreenShot(c.mValore.c_str());
			if (c.mNome == "fine") { fflush(NULL); _Exit(0); }
		}
		SDL_GL_SwapWindow(gPC.mFinestra);
		gPC.mFotogramma++;
		const char* veloce = getenv("CDZ_VELOCE");
		if (!veloce || !*veloce) {
			const uint64_t passo = SDL_GetPerformanceFrequency() / 60;
			uint64_t ora = SDL_GetPerformanceCounter();
			while (ora - gPC.mUltimo < passo) { SDL_Delay(1); ora = SDL_GetPerformanceCounter(); }
			gPC.mUltimo = ora;
		}
	}

	void initSystem() {}
	void shutdownSystem() { SDL_Quit(); }
	void updateSystem() {
		SDL_Event e;
		while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) { fflush(NULL); _Exit(0); }
	}
	void abortSystem() { fflush(NULL); abort(); }
	void returnToMenu() { exit(0); }
	void setGameName(const char*) {}
	void updateGameName(const char*) {}
	void setIcon(const char*) {}
	void setScreen(int x, int y, int, int) { gPC.mX = x; gPC.mY = y; }
	void setScreenSize(int x, int y) { gPC.mX = x; gPC.mY = y; }
	ScreenSize getScreenSize() { ScreenSize s; s.x = gPC.mX; s.y = gPC.mY; return s; }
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
	uint64_t getSystemTicks() { return SDL_GetTicks64(); }
	uint64_t getUnixTimestampSeconds() { return uint64_t(time(NULL)); }
	uint64_t getUnixTimestampMilliseconds() { timespec t; clock_gettime(CLOCK_REALTIME, &t); return uint64_t(t.tv_sec) * 1000 + t.tv_nsec / 1000000; }

	void initInput() {}
	void updateInputPlatform() {
		static const SDL_Scancode tasti[T_TOTALE] = { SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_Q, SDL_SCANCODE_W,
			SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN };
		static const char* nomi[T_TOTALE] = { "a", "b", "x", "y", "l", "r", "sinistra", "destra", "su", "giu", "start" };
		SDL_PumpEvents();
		const Uint8* stato = SDL_GetKeyboardState(NULL);
		for (int i = 0; i < T_TOTALE; i++) {
			gPC.mPremuto[i] = stato[tasti[i]];
			for (const auto& c : gPC.mCopione) {
				const int durata = c.mValore.empty() ? 6 : atoi(c.mValore.c_str());
				if (c.mNome == nomi[i] && gPC.mFotogramma >= c.mFotogramma && gPC.mFotogramma < c.mFotogramma + durata) gPC.mPremuto[i] = true;
			}
		}
	}
	static ControllerButtonPrism gTasti[8][16];
	static int premuto(int i, int t) { return i == 0 && gPC.mPremuto[t]; }
	static int premutoAssegnato(int i, int t) {
		static bool pronto = false;
		if (!pronto) { pronto = true; for (auto& g : gTasti) for (int k = 0; k < T_TOTALE; k++) g[k] = ControllerButtonPrism(k); }
		return premuto(i, gTasti[i][t]);
	}
	int hasPressedASingle(int i) { return premutoAssegnato(i, T_A); }
	int hasPressedBSingle(int i) { return premutoAssegnato(i, T_B); }
	int hasPressedXSingle(int i) { return premutoAssegnato(i, T_X); }
	int hasPressedYSingle(int i) { return premutoAssegnato(i, T_Y); }
	int hasPressedLSingle(int i) { return premutoAssegnato(i, T_L); }
	int hasPressedRSingle(int i) { return premutoAssegnato(i, T_R); }
	int hasPressedLeftSingle(int i) { return premutoAssegnato(i, T_SINISTRA); }
	int hasPressedRightSingle(int i) { return premutoAssegnato(i, T_DESTRA); }
	int hasPressedUpSingle(int i) { return premutoAssegnato(i, T_SU); }
	int hasPressedDownSingle(int i) { return premutoAssegnato(i, T_GIU); }
	int hasPressedStartSingle(int i) { return premutoAssegnato(i, T_START); }
	int hasPressedAbortSingle(int) { return 0; }
	float getSingleLeftStickNormalizedX(int) { return 0; }
	float getSingleLeftStickNormalizedY(int) { return 0; }
	float getSingleLNormalized(int i) { return float(hasPressedLSingle(i)); }
	float getSingleRNormalized(int i) { return float(hasPressedRSingle(i)); }
	int hasShotGunSingle(int) { return 0; }
	Vector3D getShotPositionSingle(int) { return Vector3D(0, 0, 0); }
	int isUsingControllerSingle(int i) { return !i; }
	void addControllerRumbleSingle(int, Duration, int, float) {}
	void turnControllerRumbleOffSingle(int) {}
	int hasPressedRawButton(int i, ControllerButtonPrism t) { return premuto(i, int(t)); }
	int hasPressedRawKeyboardKey(KeyboardKeyPrism) { return 0; }
	int hasPressedKeyboardKeyFlank(KeyboardKeyPrism) { return 0; }
	int hasPressedKeyboardMultipleKeyFlank(int, ...) { return 0; }
	ControllerButtonPrism getButtonForController(int i, ControllerButtonPrism t) { premutoAssegnato(i, T_A); return gTasti[i][t]; }
	void setButtonForController(int i, ControllerButtonPrism t, ControllerButtonPrism v) { premutoAssegnato(i, T_A); gTasti[i][t] = v; }
	KeyboardKeyPrism getButtonForKeyboard(int, ControllerButtonPrism) { return KEYBOARD_A_PRISM; }
	void setButtonForKeyboard(int, ControllerButtonPrism, KeyboardKeyPrism) {}
	void waitForCharacterFromUserInput(int, void(*)(void*, const std::string&), void*) {}
	void cancelWaitingForCharacterFromUserInput(int) {}
	void setInputDelay(int) {}
	bool isMouseInRectangle(const GeoRectangle2D&) { return false; }
	bool hasPressedMouseLeftSingle(int) { return false; }
	bool hasPressedMouseRightSingle(int) { return false; }
}
