#pragma once
// Intestazioni comuni al motore grafico OpenGL usato sia su PC (Linux) sia su Vita (vitaGL).
#ifdef VITA
#include <vitaGL.h>
#elif defined(_WIN32)
#include "funzioni_windows.h"
#else
#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>
#endif

namespace prism {
	const int LARGHEZZA_SCHERMO = 960;
	const int ALTEZZA_SCHERMO = 544;

	// Crea una texture OpenGL. Se tHaPalette e' attivo i dati sono indici a 8 bit, altrimenti RGBA a 32 bit.
	GLuint creaTextureGL(const void* tDati, int tLarghezza, int tAltezza, int tHaPalette);
	// Immagini del gioco: restano compresse in memoria e diventano texture OpenGL solo quando si disegnano.
	// Quelle non usate da piu' tempo si liberano quando si supera MASSIMO_TEXTURE.
	GLuint usaImmagine(unsigned int tNumero);
	void liberaImmaginiVecchie(); // a inizio fotogramma
	size_t memoriaTexture(); // byte occupati ora dalle texture create
	void eliminaTextureGL(unsigned int tID);
	void areaSchermo(int* x, int* y, int* tLarghezza, int* tAltezza); // riquadro della finestra in cui si disegna
	// Copione delle prove (copione.cpp): da chiamare a ogni fotogramma prima di mostrarlo; vero se la prova e' finita.
	bool finiscePerCopione();
	bool premutoDaCopione(int tTasto, int tGiocatore = 0); // tasti nell'ordine A B X Y L R sinistra destra su giu start
	// Da chiamare a fine fotogramma, prima di mostrare l'immagine.
	void presentaSchermo();
	// Con CDZ_PASSI=1 sulla Vita scrive in passi.txt a che punto e' il gioco e dopo quanti millisecondi.
	void annotaPasso(const char* tPasso);
}
