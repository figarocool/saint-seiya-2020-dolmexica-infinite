// Copione per far giocare da solo il gioco durante le prove, uguale su PC e Vita.
// CDZ_COPIONE=file; ogni riga e' "fotogramma tasto durata", "fotogramma foto file.ppm" oppure "fotogramma fine".
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#include "comune_gl.h"
#include "prism/texture.h"

namespace prism {
	struct Comando { int mFotogramma; std::string mNome; std::string mValore; };

	static struct {
		bool mLetto = false;
		int mFotogramma = 0;
		std::vector<Comando> mComandi;
	} gCopione;

	static void leggiCopione() {
		if (gCopione.mLetto) return;
		gCopione.mLetto = true;
		const char* nome = getenv("CDZ_COPIONE");
		FILE* f = nome ? fopen(nome, "r") : nullptr;
		if (!f) return;
		char riga[1024], a[64], b[900];
		while (fgets(riga, sizeof riga, f)) {
			int n;
			b[0] = 0;
			if (sscanf(riga, "%d %63s %899s", &n, a, b) >= 2) gCopione.mComandi.push_back({ n, a, b });
		}
		fclose(f);
	}

	bool finiscePerCopione() {
		leggiCopione();
		bool fine = false;
		for (const auto& c : gCopione.mComandi) {
			if (c.mFotogramma != gCopione.mFotogramma) continue;
			if (c.mNome == "foto") saveScreenShot(c.mValore.c_str());
			if (c.mNome == "fine") fine = true;
		}
		gCopione.mFotogramma++;
		return fine;
	}

	bool tastoF1DaCopione() {
		for (const auto& c : gCopione.mComandi) if (c.mNome == "f1" && c.mFotogramma == gCopione.mFotogramma) return true;
		return false;
	}

	// Le prove con tasti "2..." si comportano come se il secondo controller fosse collegato.
	bool secondoNelCopione() {
		leggiCopione();
		for (const auto& c : gCopione.mComandi) if (c.mNome[0] == '2') return true;
		return false;
	}

	bool premutoDaCopione(int tTasto, int tGiocatore) {
		static const char* nomi[] = { "a", "b", "x", "y", "l", "r", "sinistra", "destra", "su", "giu", "start" };
		if (gCopione.mComandi.empty()) return false;
		for (const auto& c : gCopione.mComandi) {
			const bool secondo = c.mNome[0] == '2'; // "2a", "2destra"... = tasti del secondo giocatore
			if (secondo != (tGiocatore == 1) || c.mNome.compare(secondo ? 1 : 0, std::string::npos, nomi[tTasto]) || gCopione.mFotogramma < c.mFotogramma) continue;
			const int durata = c.mValore.empty() ? 6 : atoi(c.mValore.c_str());
			if (gCopione.mFotogramma < c.mFotogramma + durata) return true;
		}
		return false;
	}
}
