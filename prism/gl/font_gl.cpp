// Scritte TrueType disegnate con FreeType, uguali su PC e Vita.
#include "font_gl.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <string>
#include <string.h>

#include "prism/file.h"
#include "prism/log.h"
#include "prism/memoryhandler.h"

namespace prism {
	struct FontCaricato {
		FT_Face mFaccia;
		Buffer mDati;
	};

	static FT_Library gLibreria = nullptr;

	// Il MUGEN originale prende arial.ttf e simili da Windows: qui si cerca prima nel gioco,
	// poi si usa il carattere di riserva incluso nel pacchetto.
	static std::string trovaFont(const char* tNome) {
		const std::string nome(tNome);
		const std::string candidati[] = { nome, "font/" + nome, "/font/" + nome, "assets/font/" + nome, "assets/font/riserva.ttf", "font/riserva.ttf" };
		for (const auto& c : candidati) if (isFile(c.c_str())) return c;
		return "";
	}

	void* caricaFont(const char* tNome, float tDimensione) {
		if (!gLibreria && FT_Init_FreeType(&gLibreria)) { gLibreria = nullptr; return nullptr; }
		const auto percorso = trovaFont(tNome);
		if (percorso.empty()) {
			logErrorFormat("[Font] Carattere non trovato: %s", tNome);
			return nullptr;
		}
		auto* f = new FontCaricato();
		f->mDati = fileToBuffer(percorso.c_str());
		if (FT_New_Memory_Face(gLibreria, (const FT_Byte*)f->mDati.mData, f->mDati.mLength, 0, &f->mFaccia)) {
			logErrorFormat("[Font] Carattere non leggibile: %s", percorso.c_str());
			freeBuffer(f->mDati);
			delete f;
			return nullptr;
		}
		FT_Set_Pixel_Sizes(f->mFaccia, 0, tDimensione < 1 ? 1 : FT_UInt(tDimensione));
		return f;
	}

	void cambiaDimensioneFont(void* tFont, float tDimensione) {
		if (tFont) FT_Set_Pixel_Sizes(((FontCaricato*)tFont)->mFaccia, 0, tDimensione < 1 ? 1 : FT_UInt(tDimensione));
	}

	void liberaFont(void* tFont) {
		if (!tFont) return;
		auto* f = (FontCaricato*)tFont;
		FT_Done_Face(f->mFaccia);
		freeBuffer(f->mDati);
		delete f;
	}

	int larghezzaTesto(void* tFont, const char* tTesto) {
		if (!tFont) return 0;
		auto* f = (FontCaricato*)tFont;
		int x = 0;
		for (const unsigned char* c = (const unsigned char*)tTesto; *c; c++) {
			if (FT_Load_Char(f->mFaccia, *c, FT_LOAD_DEFAULT)) continue;
			x += int(f->mFaccia->glyph->advance.x >> 6);
		}
		return x;
	}

	int altezzaRiga(void* tFont) {
		if (!tFont) return 0;
		return int(((FontCaricato*)tFont)->mFaccia->size->metrics.height >> 6);
	}

	void disegnaTesto(void* tFont, const char* tTesto, std::vector<uint32_t>& oPixel, int& oLarghezza, int& oAltezza) {
		oLarghezza = larghezzaTesto(tFont, tTesto) + 2;
		oAltezza = altezzaRiga(tFont) + 2;
		oPixel.assign(size_t(oLarghezza) * oAltezza, 0x00FFFFFF);
		if (!tFont) return;
		auto* f = (FontCaricato*)tFont;
		const int base = int(f->mFaccia->size->metrics.ascender >> 6);
		int x = 0;
		for (const unsigned char* c = (const unsigned char*)tTesto; *c; c++) {
			if (FT_Load_Char(f->mFaccia, *c, FT_LOAD_RENDER)) continue;
			const auto g = f->mFaccia->glyph;
			for (int j = 0; j < int(g->bitmap.rows); j++) {
				for (int i = 0; i < int(g->bitmap.width); i++) {
					const int px = x + g->bitmap_left + i, py = base - g->bitmap_top + j;
					if (px < 0 || py < 0 || px >= oLarghezza || py >= oAltezza) continue;
					const uint32_t a = g->bitmap.buffer[j * g->bitmap.pitch + i];
					auto& d = oPixel[size_t(py) * oLarghezza + px];
					if (a > (d >> 24)) d = 0x00FFFFFF | (a << 24);
				}
			}
			x += int(g->advance.x >> 6);
		}
	}
}
