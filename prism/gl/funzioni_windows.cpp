// Caricamento delle funzioni OpenGL su Windows (vedi funzioni_windows.h).
#ifdef _WIN32
#include <SDL.h>
#include <SDL_opengl.h>
#include "funzioni_windows.h"

#define CREA_GL(tipo, nome) tipo caricata_##nome = nullptr;
FUNZIONI_GL(CREA_GL)

// con # e ## le macro ricevono il nome originale della funzione
#define CARICA_GL(tipo, nome) caricata_##nome = (tipo)SDL_GL_GetProcAddress(#nome); if (!caricata_##nome) tutte = false;
bool caricaFunzioniGL() {
	bool tutte = true;
	FUNZIONI_GL(CARICA_GL)
	return tutte;
}
#endif
