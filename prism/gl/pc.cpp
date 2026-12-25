// Finestra, tempo e tasti per PC (Linux e Windows). Si comporta come una Vita (isOnVita = 1).
// Tasti come nel MUGEN originale:
//   giocatore 1: frecce, Z X C = calci (a b c), A S D = pugni (x y z), Invio = start
//   giocatore 2: I J K L = direzioni, F G H = a b c, R T Y = x y z, Maiuscolo destro = start
//   Esc = indietro, F10 = contorni lisci dei personaggi, F11 o Alt+Invio = schermo intero. I joystick si riconoscono da soli, anche collegati a gioco aperto.
// CDZ_COPIONE=file fa giocare da solo (vedi copione.cpp).
// CDZ_VELOCE=1 toglie l'attesa dei 60 fotogrammi al secondo.
#include <signal.h>
#ifdef __linux__
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
#include <unistd.h>
#include <vector>

#include "comune_gl.h"
#include "prism/system.h"
#include "prism/input.h"
#include "prism/texture.h"
#include "prism/log.h"
#include "prism/wrapper.h"
#include "prism/tasti.h"

namespace prism {
	enum Tasto { T_A, T_B, T_X, T_Y, T_L, T_R, T_SINISTRA, T_DESTRA, T_SU, T_GIU, T_START, T_TOTALE };

	static struct {
		SDL_Window* mFinestra = nullptr;
		SDL_GLContext mContesto = nullptr;
		int mX = 320, mY = 240;
		bool mPremuto[2][T_TOTALE] = {};
		SDL_GameController* mJoystick[2] = {};
		bool mIndietro = false;
		uint64_t mUltimo = 0;
		bool mSeguiSchermo;
		bool mJoystickAttivo[2] = { true, true };
		int mAttesaGiocatore = -1, mAttesaAzione = 0;
		int mFunzione = 0; // tasto F1...F12 premuto in questo fotogramma
	} gPC;

	// ordine: a b x y z c sinistra destra su giu start
	static const SDL_Scancode TASTI_PREDEFINITI[2][T_TOTALE] = {
		{ SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_C,
			SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN },
		{ SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_R, SDL_SCANCODE_T, SDL_SCANCODE_Y, SDL_SCANCODE_H,
			SDL_SCANCODE_J, SDL_SCANCODE_L, SDL_SCANCODE_I, SDL_SCANCODE_K, SDL_SCANCODE_RSHIFT } };
	static int* tastiera(int g) {
		static int tasti[2][T_TOTALE];
		static bool pronta = false;
		if (!pronta) { pronta = true; for (int i = 0; i < 2; i++) for (int k = 0; k < T_TOTALE; k++) tasti[i][k] = TASTI_PREDEFINITI[i][k]; }
		return tasti[g];
	}
	std::string nomeTasto(int g, int a) { return SDL_GetScancodeName(SDL_Scancode(tastiera(g)[a])); }
	int codiceTasto(int g, int a) { return tastiera(g)[a]; }
	void impostaCodiceTasto(int g, int a, int c) { if (c > 0 && c < SDL_NUM_SCANCODES) tastiera(g)[a] = c; }
	void tastiPredefiniti(int g) { for (int k = 0; k < T_TOTALE; k++) tastiera(g)[k] = TASTI_PREDEFINITI[g][k]; }
	void aspettaTasto(int g, int a) { gPC.mAttesaGiocatore = g; gPC.mAttesaAzione = a; }
	bool aspettaTastoInCorso() { return gPC.mAttesaGiocatore >= 0; }
	void annullaAttesaTasto() { gPC.mAttesaGiocatore = -1; }
	bool tastoF1DaCopione();
	bool premutoTastoFunzione(int n) { return gPC.mFunzione == n || (n == 1 && tastoF1DaCopione()); }
	bool joystickAttivo(int g) { return gPC.mJoystickAttivo[g]; }
	void impostaJoystickAttivo(int g, bool t) { gPC.mJoystickAttivo[g] = t; }
	bool secondoGiocatorePresente() { return true; }
	void secondoUsaPrimo(bool) {}

	// Se lo schermo dove sta la finestra va a 60 Hz si segue lui, se no il gioco si cronometra da solo.
	static void aggiornaPasso() {
		SDL_DisplayMode m = {};
		const char* veloce = getenv("CDZ_VELOCE");
		const bool sessanta = !(veloce && *veloce) && !SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(gPC.mFinestra), &m) && (m.refresh_rate == 59 || m.refresh_rate == 60);
		gPC.mSeguiSchermo = sessanta && !SDL_GL_SetSwapInterval(1);
		if (!gPC.mSeguiSchermo) SDL_GL_SetSwapInterval(0);
	}

	static void cambiaSchermoIntero() {
		const bool intero = SDL_GetWindowFlags(gPC.mFinestra) & SDL_WINDOW_FULLSCREEN_DESKTOP;
		SDL_SetWindowFullscreen(gPC.mFinestra, intero ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
		SDL_ShowCursor(intero ? SDL_ENABLE : SDL_DISABLE);
	}

	void apriSchermo() {
		SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
		SDL_Init(SDL_INIT_VIDEO);
		SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); // se manca si gioca con la tastiera
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		gPC.mFinestra = SDL_CreateWindow("Saint Seiya Mugen", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
		gPC.mContesto = gPC.mFinestra ? SDL_GL_CreateContext(gPC.mFinestra) : nullptr;
		if (!gPC.mContesto) { fprintf(stderr, "Finestra non creata: %s\n", SDL_GetError()); exit(1); }
		aggiornaPasso();
#ifdef _WIN32
		if (!caricaFunzioniGL()) {
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Saint Seiya Mugen", "La scheda video non ha OpenGL 2.0: aggiorna i driver.", gPC.mFinestra);
			exit(1);
		}
#endif
		if (getenv("CDZ_SCHERMO_INTERO")) cambiaSchermoIntero();
	}

	void cambiaContorniLisci(); // in drawing_gl.cpp

	// Parte della finestra in cui si disegna: sempre 16:9, con bande nere se la finestra ha un'altra forma.
	void areaSchermo(int* x, int* y, int* tLarghezza, int* tAltezza) {
		int w, h;
		SDL_GL_GetDrawableSize(gPC.mFinestra, &w, &h);
		*tLarghezza = w;
		*tAltezza = w * ALTEZZA_SCHERMO / LARGHEZZA_SCHERMO;
		if (*tAltezza > h) { *tAltezza = h; *tLarghezza = h * LARGHEZZA_SCHERMO / ALTEZZA_SCHERMO; }
		*x = (w - *tLarghezza) / 2;
		*y = (h - *tAltezza) / 2;
	}

	// Con CDZ_TEMPI=file scrive per ogni fotogramma i millisecondi di lavoro e quelli passati dal fotogramma prima.
	static void annotaTempi(uint64_t tInizioAttesa) {
		static const char* nome = getenv("CDZ_TEMPI");
		static FILE* f = nome ? fopen(nome, "w") : nullptr;
		static uint64_t prima = 0;
		if (!f) return;
		const uint64_t ora = SDL_GetPerformanceCounter();
		const double ms = 1000.0 / SDL_GetPerformanceFrequency();
		if (prima) fprintf(f, "%.2f %.2f\n", (tInizioAttesa - prima) * ms, (ora - prima) * ms);
		prima = ora;
	}

	void presentaSchermo() {
		const uint64_t inizioAttesa = SDL_GetPerformanceCounter();
		if (finiscePerCopione()) { fflush(NULL); _Exit(0); }
		SDL_GL_SwapWindow(gPC.mFinestra);
		const char* veloce = getenv("CDZ_VELOCE");
		if (!veloce || !*veloce) {
			// Uno schermo a 60 Hz da' gia' il passo giusto. Altrimenti si aspetta l'ora prevista, che avanza sempre di un passo esatto:
			// ripartire ogni volta dall'ora vera sommava i ritardi (58 fotogrammi al secondo invece di 60, con piccoli scatti).
			const uint64_t secondo = SDL_GetPerformanceFrequency(), passo = secondo / 60;
			uint64_t ora = SDL_GetPerformanceCounter();
			if (gPC.mSeguiSchermo && ora - gPC.mUltimo > passo * 7 / 10) gPC.mUltimo = ora;
			else if (ora - gPC.mUltimo > passo * 3) gPC.mUltimo = ora; // dopo un caricamento si riparte da qui
			else {
				gPC.mUltimo += passo;
				while (ora < gPC.mUltimo) {
					if (gPC.mUltimo - ora > secondo / 500) SDL_Delay(1); // gli ultimi 2 ms si aspettano senza dormire
					ora = SDL_GetPerformanceCounter();
				}
			}
		}
		annotaTempi(inizioAttesa);
	}

	// I dati stanno nella cartella "assets" accanto al programma, da qualunque cartella lo si avvii.
	// Se il gioco si ferma di colpo, salva in errore.txt gli ultimi messaggi e la catena delle chiamate.
	static void arrestoImprovviso(int tSegnale) {
		signal(tSegnale, SIG_DFL);
		salvaUltimiMessaggi("errore.txt");
#ifdef __linux__
		const int f = open("errore.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
		if (f >= 0) {
			void* chiamate[64];
			dprintf(f, "Arresto improvviso, segnale %d\n", tSegnale);
			backtrace_symbols_fd(chiamate, backtrace(chiamate, 64), f);
			close(f);
		}
#endif
		raise(tSegnale);
	}

	void initSystem() {
		for (int segnale : { SIGSEGV, SIGFPE, SIGILL, SIGABRT }) signal(segnale, arrestoImprovviso);
#ifdef SDL_MAIN_HANDLED
		SDL_SetMainReady();
#endif
		if (FILE* f = fopen("assets/data/mugen.cfg", "rb")) { fclose(f); return; }
		if (char* cartella = SDL_GetBasePath()) {
			if (chdir(cartella)) fprintf(stderr, "Cartella non raggiungibile: %s\n", cartella);
			SDL_free(cartella);
		}
		FILE* f = fopen("assets/data/mugen.cfg", "rb");
		if (f) { fclose(f); return; }
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Saint Seiya Mugen", "Mancano i dati del gioco: copia la cartella del MUGEN originale accanto al programma e chiamala \"assets\".", NULL);
		exit(1);
	}
	void shutdownSystem() { SDL_Quit(); }
	void updateSystem() {
		SDL_Event e;
		gPC.mFunzione = 0;
		while (SDL_PollEvent(&e)) {
			if (e.type == SDL_KEYDOWN && !e.key.repeat) {
				const int tasto = e.key.keysym.scancode;
				if (gPC.mAttesaGiocatore >= 0) {
					if (tasto != SDL_SCANCODE_ESCAPE) impostaCodiceTasto(gPC.mAttesaGiocatore, gPC.mAttesaAzione, tasto);
					gPC.mAttesaGiocatore = -1;
					continue;
				}
				if (tasto >= SDL_SCANCODE_F1 && tasto <= SDL_SCANCODE_F12) gPC.mFunzione = tasto - SDL_SCANCODE_F1 + 1;
			}
			if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_DISPLAY_CHANGED) aggiornaPasso();
			if (e.type == SDL_QUIT) { fflush(NULL); _Exit(0); }
			if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_F10) cambiaContorniLisci();
			if (e.type == SDL_KEYDOWN && !e.key.repeat && (e.key.keysym.sym == SDLK_F11 || (e.key.keysym.sym == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT)))) cambiaSchermoIntero();
			if (e.type == SDL_CONTROLLERDEVICEADDED) {
				auto* j = SDL_GameControllerOpen(e.cdevice.which);
				if (j && (j == gPC.mJoystick[0] || j == gPC.mJoystick[1])) { SDL_GameControllerClose(j); continue; } // gia' aperto
				for (auto& posto : gPC.mJoystick) if (j && !posto) { posto = j; j = nullptr; }
				if (j) SDL_GameControllerClose(j);
			}
			if (e.type == SDL_CONTROLLERDEVICEREMOVED) for (auto& posto : gPC.mJoystick) {
				if (posto && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(posto)) == e.cdevice.which) { SDL_GameControllerClose(posto); posto = nullptr; }
			}
		}
	}
	void abortSystem() { salvaUltimiMessaggi("errore.txt"); fflush(NULL); abort(); }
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
	static bool premutoJoystick(SDL_GameController* tJoystick, int tTasto) {
		if (!tJoystick) return false;
		const auto b = [&](SDL_GameControllerButton t) { return SDL_GameControllerGetButton(tJoystick, t) != 0; };
		const auto a = [&](SDL_GameControllerAxis t) { return SDL_GameControllerGetAxis(tJoystick, t); };
		const int SOGLIA = 14000;
		switch (tTasto) {
		case T_A: return b(SDL_CONTROLLER_BUTTON_A);
		case T_B: return b(SDL_CONTROLLER_BUTTON_B);
		case T_X: return b(SDL_CONTROLLER_BUTTON_X);
		case T_Y: return b(SDL_CONTROLLER_BUTTON_Y);
		case T_L: return b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || a(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > SOGLIA;
		case T_R: return b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || a(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > SOGLIA;
		case T_SINISTRA: return b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || a(SDL_CONTROLLER_AXIS_LEFTX) < -SOGLIA;
		case T_DESTRA: return b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || a(SDL_CONTROLLER_AXIS_LEFTX) > SOGLIA;
		case T_SU: return b(SDL_CONTROLLER_BUTTON_DPAD_UP) || a(SDL_CONTROLLER_AXIS_LEFTY) < -SOGLIA;
		case T_GIU: return b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || a(SDL_CONTROLLER_AXIS_LEFTY) > SOGLIA;
		default: return b(SDL_CONTROLLER_BUTTON_START);
		}
	}

	void updateInputPlatform() {
		SDL_PumpEvents();
		const Uint8* stato = SDL_GetKeyboardState(NULL);
		const bool alt = SDL_GetModState() & KMOD_ALT; // Alt+Invio cambia solo lo schermo
		for (int g = 0; g < 2; g++) for (int i = 0; i < T_TOTALE; i++) {
			gPC.mPremuto[g][i] = (stato[tastiera(g)[i]] && !(alt && i == T_START)) || (gPC.mJoystickAttivo[g] && premutoJoystick(gPC.mJoystick[g], i)) || premutoDaCopione(i, g);
		}
		gPC.mIndietro = stato[SDL_SCANCODE_ESCAPE] || (gPC.mJoystick[0] && SDL_GameControllerGetButton(gPC.mJoystick[0], SDL_CONTROLLER_BUTTON_BACK));
	}
	static ControllerButtonPrism gTasti[8][16];
	static int premuto(int i, int t) { return i >= 0 && i < 2 && gPC.mPremuto[i][t]; }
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
	int hasPressedAbortSingle(int i) { return !i && gPC.mIndietro; }
	float getSingleLeftStickNormalizedX(int) { return 0; }
	float getSingleLeftStickNormalizedY(int) { return 0; }
	float getSingleLNormalized(int i) { return float(hasPressedLSingle(i)); }
	float getSingleRNormalized(int i) { return float(hasPressedRSingle(i)); }
	int hasShotGunSingle(int) { return 0; }
	Vector3D getShotPositionSingle(int) { return Vector3D(0, 0, 0); }
	int isUsingControllerSingle(int i) { return i >= 0 && i < 2; }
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
