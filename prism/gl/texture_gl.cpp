// Caricamento texture, comune a PC e Vita.
#include "prism/texture.h"

#include <string.h>
#include <string>
#include <vector>

#include "comune_gl.h"
#include "font_gl.h"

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

	static TextureData creaTextureData(const void* tDati, int tLarghezza, int tAltezza, int tHaPalette, int tPaletteID) {
		TextureData ret;
		ret.mTexture = allocTextureMemory(sizeof(GLTextureData));
		ret.mTextureSize.x = tLarghezza;
		ret.mTextureSize.y = tAltezza;
		ret.mHasPalette = tHaPalette;
		ret.mPaletteID = tPaletteID;
		((GLTextureData*)ret.mTexture->mData)->mTexture = creaTextureGL(tDati, tLarghezza, tAltezza, tHaPalette);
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

	void saveScreenShot(const char* tFileDir) {
#ifndef VITA
		std::vector<uint8_t> riga(LARGHEZZA_SCHERMO * 3), pixel(size_t(3) * LARGHEZZA_SCHERMO * ALTEZZA_SCHERMO);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO, GL_RGB, GL_UNSIGNED_BYTE, pixel.data());
		FILE* f = fopen(tFileDir, "wb");
		if (!f) return;
		fprintf(f, "P6\n%d %d\n255\n", LARGHEZZA_SCHERMO, ALTEZZA_SCHERMO);
		for (int y = ALTEZZA_SCHERMO - 1; y >= 0; y--) fwrite(&pixel[size_t(y) * LARGHEZZA_SCHERMO * 3], 1, LARGHEZZA_SCHERMO * 3, f);
		fclose(f);
#else
		(void)tFileDir;
#endif
	}

	void copyScreenShotToClipboard() {}
}
