#pragma once
#include <vector>
#include <stdint.h>

namespace prism {
	void* caricaFont(const char* tNome, float tDimensione);
	void liberaFont(void* tFont);
	void cambiaDimensioneFont(void* tFont, float tDimensione);
	int larghezzaTesto(void* tFont, const char* tTesto);
	int altezzaRiga(void* tFont);
	// Disegna una riga di testo bianca su fondo trasparente (RGBA).
	void disegnaTesto(void* tFont, const char* tTesto, std::vector<uint32_t>& oPixel, int& oLarghezza, int& oAltezza);
}
