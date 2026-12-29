// Caricamento texture, comune a PC e Vita.
#include "prism/texture.h"

#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include <string>
#include <vector>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#include <zstd.h>
#ifdef VITA
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#endif

#include "comune_gl.h"
#include "font_gl.h"

#if defined(VITA) || defined(__GLIBC__)
#include <malloc.h>
#endif

#include "prism/file.h"
#include "prism/log.h"
#include "prism/memoryhandler.h"
#include "prism/system.h"
#include "prism/math.h"
#include "prism/compression.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "terze/stb_image.h"

namespace prism {

	GLuint creaTextureGL(const void* tDati, int tLarghezza, int tAltezza, int tHaPalette) {
		GLuint id = 0;
		glGenTextures(1, &id);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, id);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		const GLenum formato = tHaPalette ? GL_ALPHA : GL_RGBA;
		glTexImage2D(GL_TEXTURE_2D, 0, formato, tLarghezza, tAltezza, 0, formato, GL_UNSIGNED_BYTE, tDati);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		return id;
	}

#ifdef VITA
	static const size_t MASSIMO_TEXTURE = 72 * 1024 * 1024;
#else
	static const size_t MASSIMO_TEXTURE = (getenv("CDZ_TEXTURE") ? atoi(getenv("CDZ_TEXTURE")) : 256) * size_t(1024 * 1024);
#endif
	static const int FOTOGRAMMI_SICURI = 4; // la scheda grafica puo' usare ancora le texture degli ultimi fotogrammi

	// Un lucchetto su cui ci si puo' anche mettere in attesa. Sulla Vita si usano le chiamate della console:
	// con std::condition_variable il gioco restava fermo.
	class Lucchetto {
	public:
#ifdef VITA
		Lucchetto() {
			sceKernelCreateLwMutex(&mBlocco, "immagini", 0, 0, NULL);
			sceKernelCreateLwCond(&mAvviso, "immagini", 0, &mBlocco, NULL);
		}
		void chiudi() { sceKernelLockLwMutex(&mBlocco, 1, NULL); }
		void apri() { sceKernelUnlockLwMutex(&mBlocco, 1); }
		void aspetta() { sceKernelWaitLwCond(&mAvviso, NULL); }
		void avvisa() { sceKernelSignalLwCondAll(&mAvviso); }
	private:
		alignas(8) SceKernelLwMutexWork mBlocco;
		alignas(8) SceKernelLwCondWork mAvviso;
#else
		void chiudi() { mBlocco.lock(); }
		void apri() { mBlocco.unlock(); }
		void aspetta() { mAvviso.wait(mBlocco); }
		void avvisa() { mAvviso.notify_all(); }
	private:
		std::mutex mBlocco;
		std::condition_variable_any mAvviso;
#endif
	};

	// Le immagini si comprimono su altri processori, mentre il gioco continua a leggere le prossime.
	struct Compressione {
		void* mCruda = nullptr;
		uint32_t mMisura = 0;
		int mLarghezza = 0, mAltezza = 0, mHaPalette = 0;
		std::vector<Riquadro> mRiquadri;
		bool mNetta = true;
		void* mCompressa = nullptr;
		uint32_t mLunghezza = 0;
		bool mPronta = false;
	};

	struct GruppoCompressione {
		Lucchetto mLucchetto;
		std::deque<Compressione*> mAttesa;
		size_t mInCorso = 0; // byte ancora da comprimere
		bool mAvviata = false;
	};
	// Non si distrugge mai: quando il gioco si chiude i fili sono ancora in attesa qui, e la chiusura restava ferma.
	static GruppoCompressione& gCompressione = *new GruppoCompressione();

	static const size_t MASSIMO_IN_CORSO = 6 * 1024 * 1024;

	static const int LATO_RIQUADRO = 16;
	static const int IMMAGINE_GRANDE = 48 * 48; // sotto questa misura dividere non conviene

	static void dividiInRiquadri(Compressione* c) {
		const int w = c->mLarghezza, h = c->mAltezza;
		if (!c->mHaPalette) for (int i = 0; i < w * h && c->mNetta; i++) {
			const uint8_t v = ((const uint8_t*)c->mCruda)[i * 4 + 3];
			c->mNetta = v == 0 || v == 255;
		}
		if (w * h < IMMAGINE_GRANDE || w > 0xFFFF || h > 0xFFFF) return;
		enum { VUOTO, MISTO, PIENO, NERO };
		const int colonne = (w + LATO_RIQUADRO - 1) / LATO_RIQUADRO, righe = (h + LATO_RIQUADRO - 1) / LATO_RIQUADRO;
		std::vector<uint8_t> tipi(size_t(colonne) * righe);
		const int passo = c->mHaPalette ? 1 : 4;
		const auto* punti = (const uint8_t*)c->mCruda + (c->mHaPalette ? 0 : 3); // indice di tavolozza (0 = trasparente) o trasparenza
		const uint8_t minimoPieno = c->mHaPalette ? 1 : 255;
		for (int r = 0; r < righe; r++) for (int k = 0; k < colonne; k++) {
			bool qualcosa = false, tutto = true, nero = !c->mHaPalette;
			for (int y = r * LATO_RIQUADRO; y < std::min(h, (r + 1) * LATO_RIQUADRO); y++) {
				const uint8_t* riga = punti + size_t(y) * w * passo;
				for (int x = k * LATO_RIQUADRO; x < std::min(w, (k + 1) * LATO_RIQUADRO); x++) {
					const uint8_t v = riga[x * passo];
					qualcosa |= v != 0;
					tutto &= v >= minimoPieno;
					if (nero) nero = !(riga[x * 4 - 3] | riga[x * 4 - 2] | riga[x * 4 - 1]);
				}
			}
			tipi[r * colonne + k] = tutto ? (nero ? NERO : PIENO) : qualcosa ? MISTO : VUOTO;
		}
		// riquadri vicini dello stesso tipo diventano uno solo, prima in larghezza e poi in altezza
		for (int r = 0; r < righe; r++) for (int k = 0; k < colonne; k++) {
			const uint8_t tipo = tipi[r * colonne + k];
			if (tipo == VUOTO) continue;
			int k2 = k + 1, r2 = r + 1;
			while (k2 < colonne && tipi[r * colonne + k2] == tipo) k2++;
			for (; r2 < righe; r2++) if (!std::all_of(&tipi[r2 * colonne + k], &tipi[r2 * colonne + k] + (k2 - k), [&](uint8_t t) { return t == tipo; })) break;
			for (int y = r; y < r2; y++) memset(&tipi[y * colonne + k], VUOTO, k2 - k);
			c->mRiquadri.push_back({ uint16_t(k * LATO_RIQUADRO), uint16_t(r * LATO_RIQUADRO),
				uint16_t(std::min(w, k2 * LATO_RIQUADRO)), uint16_t(std::min(h, r2 * LATO_RIQUADRO)), tipo >= PIENO, tipo == NERO });
		}
		// un solo riquadro basta a dire "tutta vuota": l'elenco vuoto vuol dire un'altra cosa
		if (c->mRiquadri.empty()) c->mRiquadri.push_back({ 0, 0, 1, 1, false, false });
		c->mRiquadri.shrink_to_fit();
	}

	static void comprimi(Compressione* c, ZSTD_CCtx* tContesto, std::vector<uint8_t>& tAppoggio) {
		dividiInRiquadri(c);
		const auto massimo = ZSTD_compressBound(c->mMisura);
		if (tAppoggio.size() < massimo) tAppoggio.resize(massimo);
		const auto lunghezza = ZSTD_compressCCtx(tContesto, tAppoggio.data(), massimo, c->mCruda, c->mMisura, -3);
		void* compressa = ZSTD_isError(lunghezza) ? nullptr : malloc(lunghezza);
		if (compressa) memcpy(compressa, tAppoggio.data(), lunghezza);
		free(c->mCruda);
		c->mCruda = nullptr;
		gCompressione.mLucchetto.chiudi();
		c->mCompressa = compressa;
		c->mLunghezza = uint32_t(lunghezza);
		c->mPronta = true;
		gCompressione.mInCorso -= c->mMisura;
		gCompressione.mLucchetto.avvisa();
		gCompressione.mLucchetto.apri();
	}

	static void lavoraCompressioni() {
		ZSTD_CCtx* contesto = ZSTD_createCCtx();
		std::vector<uint8_t> appoggio;
		while (true) {
			gCompressione.mLucchetto.chiudi();
			while (gCompressione.mAttesa.empty()) gCompressione.mLucchetto.aspetta();
			Compressione* c = gCompressione.mAttesa.front();
			gCompressione.mAttesa.pop_front();
			gCompressione.mLucchetto.apri();
			comprimi(c, contesto, appoggio);
			if (appoggio.size() > 1024 * 1024) std::vector<uint8_t>().swap(appoggio);
		}
	}

#ifdef VITA
	static int filoCompressione(SceSize, void*) { lavoraCompressioni(); return 0; }
#endif

	static void avviaCompressioni() {
		gCompressione.mAvviata = true;
		for (int i = 0; i < 2; i++) {
#ifdef VITA
			// il gioco sta sul primo processore, questi sugli altri due
			sceKernelStartThread(sceKernelCreateThread("compressione", filoCompressione, 0x10000100, 0x10000, 0, i ? SCE_KERNEL_CPU_MASK_USER_2 : SCE_KERNEL_CPU_MASK_USER_1, NULL), 0, NULL);
#else
			std::thread(lavoraCompressioni).detach();
#endif
		}
	}

	struct Immagine {
		GLuint mTexture = 0;
		Compressione* mDati = nullptr;
		int mLarghezza = 0, mAltezza = 0, mHaPalette = 0;
		int mUltimoUso = 0;
		int mPadroni = 1; // quanti la stanno tenendo
		bool mUsata = false;
		size_t misura() const { return size_t(mLarghezza) * mAltezza * (mHaPalette ? 1 : 4); }
	};

	static struct {
		std::vector<Immagine> mTutte = std::vector<Immagine>(1); // la numero 0 non si usa
		std::vector<unsigned int> mLibere;
		std::vector<unsigned int> mCreate; // quelle che adesso hanno una texture
		std::vector<uint8_t> mAppoggio;
		size_t mOccupata = 0;
		int mFotogramma = 0;
	} gImmagini;

	static unsigned int aggiungiImmagine(const void* tDati, int tLarghezza, int tAltezza, int tHaPalette) {
		Immagine e;
		e.mLarghezza = tLarghezza;
		e.mAltezza = tAltezza;
		e.mHaPalette = tHaPalette;
		e.mUsata = true;
		e.mDati = new Compressione();
		e.mDati->mMisura = uint32_t(e.misura());
		e.mDati->mLarghezza = tLarghezza;
		e.mDati->mAltezza = tAltezza;
		e.mDati->mHaPalette = tHaPalette;
		e.mDati->mCruda = malloc(e.misura());
		if (!e.mDati->mCruda) {
			logErrorFormat("[Texture] Memoria finita per un'immagine di %d x %d", tLarghezza, tAltezza);
			abortSystem();
		}
		memcpy(e.mDati->mCruda, tDati, e.misura());
		if (!gCompressione.mAvviata) avviaCompressioni();
		gCompressione.mLucchetto.chiudi();
		while (gCompressione.mInCorso >= MASSIMO_IN_CORSO) gCompressione.mLucchetto.aspetta();
		gCompressione.mInCorso += e.misura();
		gCompressione.mAttesa.push_back(e.mDati);
		gCompressione.mLucchetto.avvisa();
		gCompressione.mLucchetto.apri();

		unsigned int numero;
		if (gImmagini.mLibere.empty()) {
			numero = unsigned(gImmagini.mTutte.size());
			gImmagini.mTutte.push_back(e);
		}
		else {
			numero = gImmagini.mLibere.back();
			gImmagini.mLibere.pop_back();
			gImmagini.mTutte[numero] = e;
		}
		return numero;
	}

	static void aspettaCompressione(const Immagine& e) {
		gCompressione.mLucchetto.chiudi();
		while (!e.mDati->mPronta) gCompressione.mLucchetto.aspetta();
		gCompressione.mLucchetto.apri();
		if (e.mDati->mCompressa) return;
		logErrorFormat("[Texture] Memoria finita per un'immagine di %d x %d", e.mLarghezza, e.mAltezza);
		abortSystem();
	}

	GLuint usaImmagine(unsigned int tNumero) {
		auto& e = gImmagini.mTutte[tNumero];
		e.mUltimoUso = gImmagini.mFotogramma;
		if (e.mTexture) return e.mTexture;
		aspettaCompressione(e);
		if (gImmagini.mAppoggio.size() < e.misura()) gImmagini.mAppoggio.resize(e.misura());
		ZSTD_decompress(gImmagini.mAppoggio.data(), e.misura(), e.mDati->mCompressa, e.mDati->mLunghezza);
		e.mTexture = creaTextureGL(gImmagini.mAppoggio.data(), e.mLarghezza, e.mAltezza, e.mHaPalette);
		gImmagini.mOccupata += e.misura();
		gImmagini.mCreate.push_back(tNumero);
		return e.mTexture;
	}

	const std::vector<Riquadro>& riquadriImmagine(unsigned int tNumero) { return gImmagini.mTutte[tNumero].mDati->mRiquadri; }

	bool immagineNetta(unsigned int tNumero) { return gImmagini.mTutte[tNumero].mDati->mNetta; }

	static void togliTexture(Immagine& e) {
		if (!e.mTexture) return;
		eliminaTextureGL(e.mTexture);
		e.mTexture = 0;
		gImmagini.mOccupata -= e.misura();
	}

	void liberaImmagine(unsigned int tNumero) {
		auto& e = gImmagini.mTutte[tNumero];
		if (!e.mUsata || --e.mPadroni > 0) return;
		togliTexture(e);
		aspettaCompressione(e);
		free(e.mDati->mCompressa);
		delete e.mDati;
		e = Immagine();
		gImmagini.mLibere.push_back(tNumero);
	}

	size_t memoriaTexture() { return gImmagini.mOccupata; }

	void liberaImmaginiVecchie() {
		auto& i = gImmagini;
		i.mFotogramma++;
		if (i.mAppoggio.size() > 4 * 1024 * 1024) std::vector<uint8_t>().swap(i.mAppoggio);
		if (i.mOccupata <= MASSIMO_TEXTURE && i.mCreate.size() < 6000) return;
		auto& c = i.mCreate;
		std::sort(c.begin(), c.end());
		c.erase(std::unique(c.begin(), c.end()), c.end());
		c.erase(std::remove_if(c.begin(), c.end(), [&](unsigned int n) { return !i.mTutte[n].mTexture; }), c.end());
		std::sort(c.begin(), c.end(), [&](unsigned int a, unsigned int b) { return i.mTutte[a].mUltimoUso < i.mTutte[b].mUltimoUso; });
		// si scende un po' sotto il limite, per non rifare il conto a ogni fotogramma
		size_t tolte = 0;
		while (tolte < c.size() && (i.mOccupata > MASSIMO_TEXTURE / 4 * 3 || c.size() - tolte > 4500)) {
			auto& e = i.mTutte[c[tolte]];
			if (i.mFotogramma - e.mUltimoUso < FOTOGRAMMI_SICURI) break;
			togliTexture(e);
			tolte++;
		}
		c.erase(c.begin(), c.begin() + tolte);
	}

	static TextureData creaTextureData(const void* tDati, int tLarghezza, int tAltezza, int tHaPalette, int tPaletteID) {
		TextureData ret;
		ret.mTexture = allocTextureMemory(sizeof(GLTextureData));
		ret.mTextureSize.x = tLarghezza;
		ret.mTextureSize.y = tAltezza;
		ret.mHasPalette = tHaPalette;
		ret.mPaletteID = tPaletteID;
		((GLTextureData*)ret.mTexture->mData)->mTexture = aggiungiImmagine(tDati, tLarghezza, tAltezza, tHaPalette);
		return ret;
	}

	TextureData loadTextureFromRawPNGBuffer(const Buffer& b, int /*tWidth*/, int /*tHeight*/) {
		int w, h, canali;
		unsigned char* pixel = stbi_load_from_memory((const unsigned char*)b.mData, int(b.mLength), &w, &h, &canali, 4);
		if (!pixel) {
			// Un'immagine rovinata non deve fermare il gioco: resta trasparente.
			logErrorFormat("[Texture] PNG non leggibile: %s", stbi_failure_reason());
			const uint32_t vuoto = 0;
			return creaTextureData(&vuoto, 1, 1, 0, 0);
		}
		TextureData ret = creaTextureData(pixel, w, h, 0, 0);
		stbi_image_free(pixel);
		return ret;
	}

	TextureData loadTexturePNG(const char* tFileDir) {
		Buffer b = fileToBuffer(tFileDir);
		TextureData ret = loadTextureFromRawPNGBuffer(b, 0, 0);
		freeBuffer(b);
		return ret;
	}

	TextureData loadTextureFromARGB32Buffer(const Buffer& b, int tWidth, int tHeight) {
		const uint32_t* src = (const uint32_t*)b.mData;
		std::vector<uint32_t> dst(size_t(tWidth) * tHeight);
		for (size_t i = 0; i < dst.size(); i++) {
			const uint32_t c = src[i];
			dst[i] = (c & 0xFF00FF00) | ((c >> 16) & 0xFF) | ((c & 0xFF) << 16);
		}
		return creaTextureData(dst.data(), tWidth, tHeight, 0, 0);
	}

	TextureData loadTextureFromARGB16Buffer(const Buffer& b, int tWidth, int tHeight) {
		const uint16_t* src = (const uint16_t*)b.mData;
		std::vector<uint8_t> dst(size_t(tWidth) * tHeight * 4);
		for (size_t i = 0; i < size_t(tWidth) * tHeight; i++) {
			const uint16_t c = src[i];
			dst[4 * i + 0] = ((c >> 8) & 0xF) * 17;
			dst[4 * i + 1] = ((c >> 4) & 0xF) * 17;
			dst[4 * i + 2] = (c & 0xF) * 17;
			dst[4 * i + 3] = ((c >> 12) & 0xF) * 17;
		}
		return creaTextureData(dst.data(), tWidth, tHeight, 0, 0);
	}

	static uint32_t mescola(uint32_t x) {
		uint32_t ret = 0;
		for (int i = 0; i < 10; i++) ret |= ((x >> i) & 1) << (2 * i);
		return ret;
	}

	TextureData loadTextureFromTwiddledARGB16Buffer(const Buffer& b, int tWidth, int tHeight) {
		const uint16_t* src = (const uint16_t*)b.mData;
		std::vector<uint16_t> dst(size_t(tWidth) * tHeight);
		const int lato = tWidth < tHeight ? tWidth : tHeight;
		for (int y = 0; y < tHeight; y++) {
			for (int x = 0; x < tWidth; x++) {
				dst[size_t(y) * tWidth + x] = src[(mescola(y & (lato - 1)) | (mescola(x & (lato - 1)) << 1)) + (x / lato + y / lato) * lato * lato];
			}
		}
		return loadTextureFromARGB16Buffer(makeBuffer(dst.data(), uint32_t(dst.size() * 2)), tWidth, tHeight);
	}

	TextureData loadPalettedTextureFrom8BitBuffer(const Buffer& b, int tPaletteID, int tWidth, int tHeight) {
		return creaTextureData(b.mData, tWidth, tHeight, 1, tPaletteID);
	}

	// I file .pkg sono texture KMG compresse; se accanto c'e' il .png si usa quello.
	TextureData loadTexturePKG(const char* tFileDir) {
		std::string png(tFileDir);
		if (png.size() > 3) png.replace(png.size() - 3, 3, "png");
		if (isFile(png.c_str())) return loadTexturePNG(png.c_str());

		Buffer b = fileToBuffer(tFileDir);
		decompressBufferZSTD(&b);
		const uint32_t* intestazione = (const uint32_t*)b.mData;
		const int w = intestazione[4], h = intestazione[5];
		TextureData ret = loadTextureFromTwiddledARGB16Buffer(makeBuffer((char*)b.mData + 64, b.mLength - 64), w, h);
		freeBuffer(b);
		return ret;
	}

	TextureData loadTexture(const char* tFileDir) {
		const char* estensione = getFileExtension(tFileDir);
		if (estensione && !strcmp("png", estensione)) return loadTexturePNG(tFileDir);
		return loadTexturePKG(tFileDir);
	}

	int canLoadTexture(const char* tPath) {
		if (isFile(tPath)) return 1;
		std::string png(tPath);
		if (png.size() <= 3) return 0;
		png.replace(png.size() - 3, 3, "png");
		return isFile(png.c_str());
	}

	unsigned int tieniTexture(const TextureData& tTexture) {
		const auto numero = ((GLTextureData*)tTexture.mTexture->mData)->mTexture;
		gImmagini.mTutte[numero].mPadroni++;
		return numero;
	}

	TextureData riprendiTexture(unsigned int tNumero, const TextureData& tModello) {
		TextureData ret = tModello;
		ret.mTexture = allocTextureMemory(sizeof(GLTextureData));
		((GLTextureData*)ret.mTexture->mData)->mTexture = tNumero;
		gImmagini.mTutte[tNumero].mPadroni++;
		return ret;
	}

	void lasciaTexture(unsigned int tNumero) { liberaImmagine(tNumero); }

	// Oltre questa misura conviene buttare quello che si tiene solo per far prima (sulla Vita il gioco ha 200 MB in tutto).
	static const size_t MEMORIA_TRANQUILLA = (getenv("CDZ_MEMORIA") ? atoi(getenv("CDZ_MEMORIA")) : 120) * size_t(1024 * 1024);

	bool memoriaQuasiPiena() {
#if defined(VITA) || defined(__GLIBC__)
#ifdef VITA
		const auto occupata = size_t(mallinfo().uordblks);
#else
		const auto occupata = mallinfo2().uordblks;
#endif
		return occupata > MEMORIA_TRANQUILLA;
#else
		return false;
#endif
	}

	void unloadTexture(TextureData& tTexture) {
		freeTextureMemory(tTexture.mTexture);
	}

	int getTextureHash(const TextureData& tTexture) {
		return int(((GLTextureData*)tTexture.mTexture->mData)->mTexture);
	}

	TruetypeFont loadTruetypeFont(const char* tName, float tSize) {
		return caricaFont(tName, tSize);
	}

	void unloadTruetypeFont(TruetypeFont tFont) {
		liberaFont(tFont);
	}

#ifndef VITA // su Vita si legge lo schermo: vedi vita.cpp
	void saveScreenShot(const char* tFileDir) {
		std::vector<uint8_t> riga(LARGHEZZA_SCHERMO * 3), pixel(size_t(3) * LARGHEZZA_SCHERMO * ALTEZZA_SCHERMO);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO, GL_RGB, GL_UNSIGNED_BYTE, pixel.data());
		FILE* f = fopen(tFileDir, "wb");
		if (!f) return;
		fprintf(f, "P6\n%d %d\n255\n", LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO);
		for (int y = ALTEZZA_SCHERMO - 1; y >= 0; y--) fwrite(&pixel[size_t(y) * LARGHEZZA_SCHERMO * 3], 1, LARGHEZZA_SCHERMO * 3, f);
		fclose(f);
	}
#endif

	void copyScreenShotToClipboard() {}
}
