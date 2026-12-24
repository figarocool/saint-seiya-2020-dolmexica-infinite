#pragma once
// Intestazioni comuni al motore grafico OpenGL usato sia su PC (Linux) sia su Vita (vitaGL).
#ifdef VITA
#include <vitaGL.h>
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
	// Da chiamare a fine fotogramma, prima di mostrare l'immagine.
	void presentaSchermo();
}
