// Motore grafico OpenGL comune a PC e Vita.
// Le fusioni del MUGEN (normale, somma, sottrazione) usano il colore gia' moltiplicato per la
// trasparenza: cosi' non serve rileggere lo schermo e molte figure si disegnano in un colpo solo.
#include "prism/drawing.h"

#include <algorithm>
#include <map>
#include <math.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <vector>

#include "comune_gl.h"
#include "font_gl.h"

#include "prism/log.h"
#include "prism/system.h"
#include "prism/memoryhandler.h"
#include "prism/math.h"
#include "prism/geometry.h"

namespace prism {

	struct StatoDisegno {
		float r = 1, g = 1, b = 1, a = 1;
		float rAggiunta = 0, gAggiunta = 0, bAggiunta = 0;
		Matrix4D mMatrice;
		BlendType mFusione = BLEND_TYPE_NORMAL;
		int mTintaUnita = 0;
		int mInvertito = 0;
		float mAlfaFondo = 1;
		float mColore = 1;
	};

	// Valori: posizione 2, texture 2, colore 4, aggiunta 3 + fusione 1, opzioni 4
	struct Vertice {
		float v[16];
	};

	static const int TAVOLOZZE = 6; // quattro lottatori, livello e barre

	struct Figura {
		float mZ;
		GLuint mTexture;
		int mPalette; // -1 = texture a colori pieni
		int mSottrai;
		float mLarghezza = 0, mAltezza = 0; // misure dell'immagine, 0 = niente contorni lisci
		Vertice mVertici[4];
	};

	struct ScrittaPronta {
		GLuint mTexture;
		int mLarghezza, mAltezza;
		int mUltimoUso;
	};

	static struct {
		StatoDisegno mStato;
		int mDisattivato = 0;
		GLuint mProgramma = 0;
		GLuint mPalette[TAVOLOZZE] = {};
		uint32_t mColoriPalette[TAVOLOZZE][256];
		bool mPaletteCambiata[TAVOLOZZE] = {};
		std::vector<Figura> mFigure;
		std::vector<Vertice> mVertici;
		std::vector<uint16_t> mIndici;
		std::vector<GLuint> mDaEliminare;
		std::map<std::string, ScrittaPronta> mScritte;
		std::vector<Vector3D> mTraslazioni;
		std::vector<std::pair<float, Position>> mRotazioni;
		float mSfondo[3] = { 0, 0, 0 };
		std::vector<Vector2D> mPianiScuri; // piani (da, a) che ora vanno scuriti
		Vector3D mTintaScura = Vector3D(1, 1, 1);
		int mFotogramma = 0;
		int mLiscio = 0; // contorni lisci sui personaggi (F10 su PC)
		GLint mPostoMisura = -1, mPostoLiscio = -1;
	} gDisegno;

	void cambiaContorniLisci() { gDisegno.mLiscio = !gDisegno.mLiscio; }

	static const int MASSIMO_FIGURE_GRUPPO = 1024;

	// Il grigio di PalFX color=0 pesa rosso 0,30, verde 0,45, blu 0,25: misurato su MUGEN 1.1 (sonda "lampo").

#ifdef VITA
	static const char* VERTICI =
		"void main(float2 Posizione, float2 UV, float4 Colore, float4 Aggiunta, float4 Opzioni,\n"
		"	out float4 pos : POSITION, out float2 uv : TEXCOORD0, out float4 colore : TEXCOORD1,\n"
		"	out float4 aggiunta : TEXCOORD2, out float4 opzioni : TEXCOORD3) {\n"
		"	pos = float4(Posizione, 0.0f, 1.0f); uv = UV; colore = Colore; aggiunta = Aggiunta; opzioni = Opzioni;\n"
		"}\n";
	static const char* PIXEL =
		"float4 main(float2 uv : TEXCOORD0, float4 colore : TEXCOORD1, float4 aggiunta : TEXCOORD2, float4 opzioni : TEXCOORD3,\n"
		"	uniform sampler2D Immagine, uniform sampler2D Palette) : COLOR {\n"
		"	float4 t = tex2D(Immagine, uv);\n"
		"	if (opzioni.x > 0.5f) t = tex2D(Palette, float2((t.a * 255.0f + 0.5f) / 256.0f, 0.5f));\n"
		"	float grigio = t.r * 0.3f + t.g * 0.45f + t.b * 0.25f;\n"
		"	t.rgb = lerp(float3(grigio, grigio, grigio), t.rgb, opzioni.w);\n"
		"	if (opzioni.z > 0.5f) t.rgb = float3(1.0f, 1.0f, 1.0f) - t.rgb;\n"
		"	float4 c = opzioni.y > 0.5f ? float4(colore.rgb, colore.a * t.a) : colore * float4(aggiunta.rgb + t.rgb, t.a);\n"
		"	c.rgb = clamp(c.rgb, 0.0f, 1.0f);\n"
		"	if (aggiunta.a < -1.5f) return float4(c.rgb, 1.0f);\n"
		"	if (aggiunta.a < -0.5f) return float4(c.rgb * c.a, c.a);\n"
		"	return float4(c.rgb * c.a, c.a > 0.0f ? aggiunta.a : 0.0f);\n"
		"}\n";
#else
	static const char* VERTICI =
		"#version 120\n"
		"attribute vec2 Posizione; attribute vec2 UV; attribute vec4 Colore; attribute vec4 Aggiunta; attribute vec4 Opzioni;\n"
		"varying vec2 uv; varying vec4 colore; varying vec4 aggiunta; varying vec4 opzioni;\n"
		"void main() { gl_Position = vec4(Posizione, 0.0, 1.0); uv = UV; colore = Colore; aggiunta = Aggiunta; opzioni = Opzioni; }\n";
	static const char* PIXEL =
		"#version 120\n"
		"uniform sampler2D Immagine; uniform sampler2D Palette;\n"
		"varying vec2 uv; varying vec4 colore; varying vec4 aggiunta; varying vec4 opzioni;\n"
		// Contorni lisci: ogni punto dello sprite guarda i vicini e, dove passa un bordo obliquo,
		// taglia l'angolo in diagonale invece di lasciare lo scalino (metodo xBR).
		"uniform vec2 Misura; uniform float Liscio;\n"
		"vec4 punto(vec2 p) {\n"
		"	p += 0.5;\n"
		"	if (p.x < 0.0 || p.y < 0.0 || p.x > Misura.x || p.y > Misura.y) return vec4(0.0);\n"
		"	vec4 c = texture2D(Palette, vec2((texture2D(Immagine, p / Misura).a * 255.0 + 0.5) / 256.0, 0.5));\n"
		"	return vec4(c.rgb * c.a, c.a);\n"
		"}\n"
		"float dist(vec4 a, vec4 b) {\n"
		"	vec4 d = a - b;\n"
		"	return abs(dot(d.rgb, vec3(0.299, 0.587, 0.114))) * 3.0 + abs(dot(d.rgb, vec3(-0.169, -0.331, 0.5))) + abs(dot(d.rgb, vec3(0.5, -0.419, -0.081))) + abs(d.a) * 2.0;\n"
		"}\n"
		"bool diversi(vec4 a, vec4 b) { return dist(a, b) > 0.06; }\n"
		"vec4 liscia() {\n"
		"	vec2 posto = uv * Misura, base = floor(posto), dentro = posto - base - 0.5;\n"
		"	float largo = clamp(max(fwidth(posto.x), fwidth(posto.y)), 0.05, 1.0) * 0.6;\n"
		"	vec4 E = punto(base), esito = E;\n"
		"	for (int i = 0; i < 4; i++) {\n"
		"		vec2 x = i == 0 ? vec2(1, 0) : i == 1 ? vec2(0, 1) : i == 2 ? vec2(-1, 0) : vec2(0, -1);\n"
		"		vec2 y = vec2(-x.y, x.x);\n"
		"		vec2 q = vec2(dot(dentro, x), dot(dentro, y)) + 0.5;\n"
		"		if (q.x + 2.0 * q.y < 1.6 && 2.0 * q.x + q.y < 1.6) continue;\n"
		"		vec4 F = punto(base + x), H = punto(base + y);\n"
		"		if (!diversi(E, F) || !diversi(E, H)) continue;\n"
		"		vec4 B = punto(base - y), D = punto(base - x), C = punto(base + x - y), G = punto(base - x + y), I = punto(base + x + y);\n"
		"		vec4 F4 = punto(base + 2.0 * x), I4 = punto(base + 2.0 * x + y), H5 = punto(base + 2.0 * y), I5 = punto(base + x + 2.0 * y);\n"
		"		float lungo = dist(E, C) + dist(E, G) + dist(I, H5) + dist(I, F4) + 4.0 * dist(H, F);\n"
		"		float contro = dist(H, D) + dist(H, I5) + dist(F, I4) + dist(F, B) + 4.0 * dist(E, I);\n"
		"		if (lungo >= contro) continue;\n"
		"		bool vale = (diversi(F, B) && diversi(F, C)) || (diversi(H, D) && diversi(H, G)) || !diversi(E, G) || !diversi(E, C)\n"
		"			|| (!diversi(E, I) && ((diversi(F, F4) && diversi(F, I4)) || (diversi(H, H5) && diversi(H, I5))));\n"
		"		if (!vale) continue;\n"
		"		float ke = dist(F, G), ki = dist(H, C);\n"
		"		float taglio = q.x + q.y - 1.5;\n"
		"		if (2.0 * ke <= ki && diversi(E, G) && diversi(D, G)) taglio = max(taglio, 0.5 * q.x + q.y - 1.0);\n"
		"		if (2.0 * ki <= ke && diversi(E, C) && diversi(B, C)) taglio = max(taglio, q.x + 0.5 * q.y - 1.0);\n"
		"		esito = mix(esito, dist(E, F) <= dist(E, H) ? F : H, smoothstep(-largo, largo, taglio));\n"
		"	}\n"
		"	return esito.a > 0.0 ? vec4(esito.rgb / esito.a, esito.a) : vec4(0.0);\n"
		"}\n"
		"void main() {\n"
		"	vec4 t;\n"
		"	if (Liscio > 0.5) t = liscia();\n"
		"	else {\n"
		"		t = texture2D(Immagine, uv);\n"
		"		if (opzioni.x > 0.5) t = texture2D(Palette, vec2((t.a * 255.0 + 0.5) / 256.0, 0.5));\n"
		"	}\n"
		"	t.rgb = mix(vec3(t.r * 0.3 + t.g * 0.45 + t.b * 0.25), t.rgb, opzioni.w);\n"
		"	if (opzioni.z > 0.5) t.rgb = vec3(1.0) - t.rgb;\n"
		"	vec4 c = opzioni.y > 0.5 ? vec4(colore.rgb, colore.a * t.a) : colore * vec4(aggiunta.rgb + t.rgb, t.a);\n"
		"	c.rgb = clamp(c.rgb, 0.0, 1.0);\n"
		"	if (aggiunta.a < -1.5) gl_FragColor = vec4(c.rgb, 1.0);\n"
		"	else if (aggiunta.a < -0.5) gl_FragColor = vec4(c.rgb * c.a, c.a);\n"
		"	else gl_FragColor = vec4(c.rgb * c.a, c.a > 0.0 ? aggiunta.a : 0.0);\n"
		"}\n";
#endif

	void apriSchermo(); // definita nella parte specifica di ogni macchina

	static GLuint compila(GLenum tTipo, const char* tTesto) {
#ifdef VITA
		// i nostri shader per Vita sono gia' in Cg: senza questi tipi vitaGL li crede GLSL e li traduce male
		tTipo = tTipo == GL_VERTEX_SHADER ? GL_CG_VERTEX_SHADER_EXT : GL_CG_FRAGMENT_SHADER_EXT;
#endif
		GLuint s = glCreateShader(tTipo);
		glShaderSource(s, 1, &tTesto, NULL);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			char messaggio[1024] = "";
			glGetShaderInfoLog(s, sizeof messaggio, NULL, messaggio);
			logErrorFormat("[Grafica] Shader non compilato: %s", messaggio);
			abortSystem();
		}
		return s;
	}

	static void creaProgramma() {
		auto& p = gDisegno.mProgramma;
		p = glCreateProgram();
		glAttachShader(p, compila(GL_VERTEX_SHADER, VERTICI));
		glAttachShader(p, compila(GL_FRAGMENT_SHADER, PIXEL));
		const char* nomi[] = { "Posizione", "UV", "Colore", "Aggiunta", "Opzioni" };
		for (int i = 0; i < 5; i++) glBindAttribLocation(p, i, nomi[i]);
		glLinkProgram(p);
		glUseProgram(p);
		glUniform1i(glGetUniformLocation(p, "Immagine"), 0);
		glUniform1i(glGetUniformLocation(p, "Palette"), 1);
#ifndef VITA
		gDisegno.mPostoMisura = glGetUniformLocation(p, "Misura");
		gDisegno.mPostoLiscio = glGetUniformLocation(p, "Liscio");
		if (getenv("CDZ_HD")) gDisegno.mLiscio = 1;
#endif
	}

	void initDrawing() {
		apriSchermo();
		creaProgramma();
		memset(gDisegno.mColoriPalette, 0, sizeof gDisegno.mColoriPalette);
		for (int i = 0; i < TAVOLOZZE; i++) gDisegno.mPalette[i] = creaTextureGL(gDisegno.mColoriPalette[i], 256, 1, 0);
		for (int i = 0; i < MASSIMO_FIGURE_GRUPPO; i++) {
			for (int k : { 0, 1, 2, 2, 3, 0 }) gDisegno.mIndici.push_back(uint16_t(i * 4 + k));
		}
		gDisegno.mDisattivato = 0;
		setDrawingParametersToIdentity();
	}

	// Le texture si eliminano a inizio fotogramma: quelle ancora in elenco devono poter essere disegnate.
	void eliminaTextureGL(unsigned int tID) { gDisegno.mDaEliminare.push_back(tID); }

	static void aggiungiFigura(GLuint tTexture, int tPalette, const Position2D* tAngoli, float u1, float v1, float u2, float v2, float tZ, float tLarghezza = 0, float tAltezza = 0) {
		const auto& s = gDisegno.mStato;
		Figura f;
		f.mZ = tZ;
		f.mTexture = tTexture;
		f.mPalette = tPalette;
		// le prime quattro tavolozze sono dei lottatori: livello e barre restano come sono
		if (gDisegno.mLiscio && tPalette >= 0 && tPalette < 4) { f.mLarghezza = tLarghezza; f.mAltezza = tAltezza; }
		f.mSottrai = s.mFusione == BLEND_TYPE_SUBTRACTION;
		float fusione = -1;
		if (s.mFusione == BLEND_TYPE_ONE) fusione = -2;
		else if (s.mFusione != BLEND_TYPE_NORMAL) fusione = std::min(std::max(1.0f - s.mAlfaFondo, 0.0f), 1.0f);

		Vector3D tinta(1, 1, 1);
		for (const auto& piano : gDisegno.mPianiScuri) if (tZ >= piano.x && tZ < piano.y) tinta = gDisegno.mTintaScura;

		const float us[4] = { u1, u2, u2, u1 }, vs[4] = { v1, v1, v2, v2 };
		float minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
		for (int i = 0; i < 4; i++) {
			const auto p = rotateScaleTranslatePositionByMatrix4D(s.mMatrice, tAngoli[i].xyz(0));
			const float x = p.x * 2 / LARGHEZZA_SCHERMO - 1, y = 1 - p.y * 2 / ALTEZZA_SCHERMO;
			minX = std::min(minX, x); maxX = std::max(maxX, x); minY = std::min(minY, y); maxY = std::max(maxY, y);
			const float v[16] = { x, y, us[i], vs[i], float(s.r * tinta.x), float(s.g * tinta.y), float(s.b * tinta.z), float(s.a), s.rAggiunta, s.gAggiunta, s.bAggiunta, fusione,
				tPalette >= 0 ? 1.0f : 0.0f, s.mTintaUnita ? 1.0f : 0.0f, s.mInvertito ? 1.0f : 0.0f, s.mColore };
			memcpy(f.mVertici[i].v, v, sizeof v);
		}
		if (maxX < -1 || minX > 1 || maxY < -1 || minY > 1) return;
		gDisegno.mFigure.push_back(f);
	}

	void drawSpriteNoRectangle(const TextureData& tTexture, const Position& tTopLeft, const Position& tTopRight, const Position& tBottomLeft, const Position& tBottomRight, const PrismRectangle& r) {
		if (gDisegno.mDisattivato || tTexture.mTextureSize.x <= 0 || tTexture.mTextureSize.y <= 0) return;
		const float w = float(tTexture.mTextureSize.x), h = float(tTexture.mTextureSize.y);
		const bool dritto = r.topLeft.x < r.bottomRight.x, inPiedi = r.topLeft.y < r.bottomRight.y;
		const Position2D angoli[4] = { tTopLeft.xy(), tTopRight.xy(), tBottomRight.xy(), tBottomLeft.xy() };
		aggiungiFigura(usaImmagine(((GLTextureData*)tTexture.mTexture->mData)->mTexture), tTexture.mHasPalette ? tTexture.mPaletteID : -1, angoli,
			(r.topLeft.x + (dritto ? 0 : 1)) / w, (r.topLeft.y + (inPiedi ? 0 : 1)) / h,
			(r.bottomRight.x + (dritto ? 1 : 0)) / w, (r.bottomRight.y + (inPiedi ? 1 : 0)) / h, float(tTopLeft.z), w, h);
	}

	void drawSprite(const TextureData& tTexture, const Position& p, const PrismRectangle& r) {
		const float w = float(abs(r.bottomRight.x - r.topLeft.x) + 1), h = float(abs(r.bottomRight.y - r.topLeft.y) + 1);
		drawSpriteNoRectangle(tTexture, p, Vector3D(p.x + w, p.y, p.z), Vector3D(p.x, p.y + h, p.z), Vector3D(p.x + w, p.y + h, p.z), r);
	}

	void startDrawing() {
		liberaImmaginiVecchie();
		if (!gDisegno.mDaEliminare.empty()) glDeleteTextures(GLsizei(gDisegno.mDaEliminare.size()), gDisegno.mDaEliminare.data());
		gDisegno.mDaEliminare.clear();
		gDisegno.mFigure.clear();
		gDisegno.mFotogramma++;
		// Le scritte non usate da un po' liberano la memoria.
		for (auto it = gDisegno.mScritte.begin(); it != gDisegno.mScritte.end();) {
			if (gDisegno.mFotogramma - it->second.mUltimoUso > 120) {
				eliminaTextureGL(it->second.mTexture);
				it = gDisegno.mScritte.erase(it);
			}
			else ++it;
		}
	}

	static void disegnaGruppo(size_t tInizio, size_t tFine) {
		const auto& f = gDisegno.mFigure[tInizio];
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, gDisegno.mPalette[f.mPalette >= 0 ? f.mPalette : 0]);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, f.mTexture);
		glBlendEquation(f.mSottrai ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
#ifndef VITA
		glUniform1f(gDisegno.mPostoLiscio, f.mLarghezza > 0 ? 1.0f : 0.0f);
		if (f.mLarghezza > 0) glUniform2f(gDisegno.mPostoMisura, f.mLarghezza, f.mAltezza);
#endif
		const Vertice* base = &gDisegno.mVertici[tInizio * 4];
		const int misure[] = { 2, 2, 4, 4, 4 };
		int posto = 0;
		for (int i = 0; i < 5; i++) {
			glEnableVertexAttribArray(i);
			glVertexAttribPointer(i, misure[i], GL_FLOAT, GL_FALSE, sizeof(Vertice), base->v + posto);
			posto += misure[i];
		}
		glDrawElements(GL_TRIANGLES, GLsizei((tFine - tInizio) * 6), GL_UNSIGNED_SHORT, gDisegno.mIndici.data());
	}

	void stopDrawing() {
		auto& figure = gDisegno.mFigure;
		std::stable_sort(figure.begin(), figure.end(), [](const Figura& a, const Figura& b) { return a.mZ < b.mZ; });
		gDisegno.mVertici.resize(figure.size() * 4);
		for (size_t i = 0; i < figure.size(); i++) memcpy(&gDisegno.mVertici[i * 4], figure[i].mVertici, sizeof figure[i].mVertici);

		for (int i = 0; i < TAVOLOZZE; i++) {
			if (!gDisegno.mPaletteCambiata[i]) continue;
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, gDisegno.mPalette[i]);
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, gDisegno.mColoriPalette[i]);
			gDisegno.mPaletteCambiata[i] = false;
		}

		int ax, ay, larghezza, altezza;
		areaSchermo(&ax, &ay, &larghezza, &altezza);
		glViewport(ax, ay, larghezza, altezza);
		glClearColor(gDisegno.mSfondo[0], gDisegno.mSfondo[1], gDisegno.mSfondo[2], 1);
		glClear(GL_COLOR_BUFFER_BIT);
		glUseProgram(gDisegno.mProgramma);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

		size_t inizio = 0;
		for (size_t i = 1; i <= figure.size(); i++) {
			if (i < figure.size() && i - inizio < size_t(MASSIMO_FIGURE_GRUPPO) && figure[i].mTexture == figure[inizio].mTexture
				&& figure[i].mPalette == figure[inizio].mPalette && figure[i].mSottrai == figure[inizio].mSottrai) continue;
			disegnaGruppo(inizio, i);
			inizio = i;
		}
		presentaSchermo();
	}

	void setDrawingPianiScuri(const std::vector<Vector2D>& tPiani, const Vector3D& tTinta) {
		gDisegno.mPianiScuri = tPiani;
		gDisegno.mTintaScura = tTinta;
	}

	void waitForRendering() {}
	void waitForScreen() {}
	bool isSkippingDrawing() { return false; }
	void setDrawingFrameSkippingEnabled(bool) {}
	void resetDrawingFrameStartTime() {}
	float getRealFramerate() { return 60; }

	void drawMultilineText(const char* tText, const char* tFullText, const Position& tPosition, const Vector3D& tFontSize, Color tColor, const Vector3D& tBreakSize, const Vector3D& tTextBoxSize) {
		setDrawingBaseColor(tColor);
		const TextureData font = getFontTexture();
		Position pos = tPosition;
		for (int i = 0; tText[i];) {
			const FontCharacterData c = getFontCharacterData(tText[i]);
			PrismRectangle r;
			r.topLeft.x = int(font.mTextureSize.x * c.mFilePositionX1);
			r.topLeft.y = int(font.mTextureSize.y * c.mFilePositionY1);
			r.bottomRight.x = int(font.mTextureSize.x * c.mFilePositionX2);
			r.bottomRight.y = int(font.mTextureSize.y * c.mFilePositionY2);
			const Position2D angoli[4] = { pos.xy(), Position2D(pos.x + tFontSize.x, pos.y), Position2D(pos.x + tFontSize.x, pos.y + tFontSize.y), Position2D(pos.x, pos.y + tFontSize.y) };
			if (!gDisegno.mDisattivato) aggiungiFigura(usaImmagine(((GLTextureData*)font.mTexture->mData)->mTexture), -1, angoli, c.mFilePositionX1, c.mFilePositionY1, c.mFilePositionX2, c.mFilePositionY2, float(pos.z));
			pos.x += tFontSize.x + tBreakSize.x;
			i++;
			if (hasToLinebreak(tFullText, i, tPosition, pos, tFontSize, tBreakSize, tTextBoxSize)) {
				pos.x = tPosition.x - (tFontSize.x + tBreakSize.x);
				pos.y += tFontSize.y + tBreakSize.y;
			}
		}
		setDrawingParametersToIdentity();
	}

	static void disegnaRiga(const std::string& tRiga, TruetypeFont tFont, float x, float y, float z, const GeoRectangle2D& tRitaglio) {
		const std::string chiave = std::to_string(uintptr_t(tFont)) + ":" + tRiga;
		auto it = gDisegno.mScritte.find(chiave);
		if (it == gDisegno.mScritte.end()) {
			ScrittaPronta s;
			std::vector<uint32_t> pixel;
			disegnaTesto(tFont, tRiga.c_str(), pixel, s.mLarghezza, s.mAltezza);
			s.mTexture = creaTextureGL(pixel.data(), s.mLarghezza, s.mAltezza, 0);
			it = gDisegno.mScritte.emplace(chiave, s).first;
		}
		auto& s = it->second;
		s.mUltimoUso = gDisegno.mFotogramma;
		const float x1 = std::max(x, float(tRitaglio.mTopLeft.x)), y1 = std::max(y, float(tRitaglio.mTopLeft.y));
		const float x2 = std::min(x + s.mLarghezza, float(tRitaglio.mBottomRight.x)), y2 = std::min(y + s.mAltezza, float(tRitaglio.mBottomRight.y));
		if (x2 <= x1 || y2 <= y1) return;
		const Position2D angoli[4] = { Position2D(x1, y1), Position2D(x2, y1), Position2D(x2, y2), Position2D(x1, y2) };
		aggiungiFigura(s.mTexture, -1, angoli, (x1 - x) / s.mLarghezza, (y1 - y) / s.mAltezza, (x2 - x) / s.mLarghezza, (y2 - y) / s.mAltezza, z);
	}

	void drawTruetypeText(const char* tText, TruetypeFont tFont, const Position& tPosition, const Vector3DI& /*tTextSize*/, const Vector3D& tColor, float tTextBoxWidth, const GeoRectangle2D& tDrawRectangle) {
		if (gDisegno.mDisattivato || !tFont) return;
		const auto prima = gDisegno.mStato;
		gDisegno.mStato.r = tColor.x; gDisegno.mStato.g = tColor.y; gDisegno.mStato.b = tColor.z;
		gDisegno.mStato.mFusione = BLEND_TYPE_NORMAL;
		const std::string testo(tText);
		size_t inizio = 0;
		float y = tPosition.y;
		while (inizio < testo.size()) {
			size_t fine = inizio, spazio = std::string::npos;
			while (fine < testo.size() && testo[fine] != '\n') {
				if (testo[fine] == ' ') spazio = fine;
				if (spazio != std::string::npos && spazio > inizio && testo[fine] != ' ' && larghezzaTesto(tFont, testo.substr(inizio, fine - inizio + 1).c_str()) > tTextBoxWidth) {
					fine = spazio;
					break;
				}
				fine++;
			}
			if (fine > inizio) disegnaRiga(testo.substr(inizio, fine - inizio), tFont, tPosition.x, y, tPosition.z, tDrawRectangle);
			y += altezzaRiga(tFont);
			inizio = fine + 1;
		}
		gDisegno.mStato = prima;
	}

	static void moltiplica(const Matrix4D& m) { gDisegno.mStato.mMatrice = matMult4D(gDisegno.mStato.mMatrice, m); }

	void scaleDrawing3D(const Vector3D& s, const Position& p) {
		moltiplica(createTranslationMatrix4D(Vector3D(p.x, p.y, 0)));
		moltiplica(createScaleMatrix4D(s));
		moltiplica(createTranslationMatrix4D(Vector3D(-p.x, -p.y, 0)));
	}
	void scaleDrawing(float s, const Position& p) { scaleDrawing3D(Vector3D(s, s, 1), p); }
	void scaleDrawing2D(const Vector2D& s, const Position2D& p) { scaleDrawing3D(s.xyz(1.0), p.xyz(0.0)); }

	void setDrawingRotationZ(float tAngle, const Position& p) {
		moltiplica(createTranslationMatrix4D(Vector3D(p.x, p.y, 0)));
		moltiplica(createRotationZMatrix4D(float(2 * M_PI - tAngle)));
		moltiplica(createTranslationMatrix4D(Vector3D(-p.x, -p.y, 0)));
	}
	void setDrawingRotationZ(float tAngle, const Position2D& p) { setDrawingRotationZ(tAngle, p.xyz(0.0)); }

	void setDrawingBaseColorOffsetAdvanced(float r, float g, float b) { gDisegno.mStato.rAggiunta = r; gDisegno.mStato.gAggiunta = g; gDisegno.mStato.bAggiunta = b; }
	void setDrawingBaseColor(Color c) { getRGBFromColor(c, &gDisegno.mStato.r, &gDisegno.mStato.g, &gDisegno.mStato.b); }
	void setDrawingBaseColorAdvanced(float r, float g, float b) { gDisegno.mStato.r = r; gDisegno.mStato.g = g; gDisegno.mStato.b = b; }
	void setDrawingColorSolidity(int t) { gDisegno.mStato.mTintaUnita = t; }
	void setDrawingColorInversed(int t) { gDisegno.mStato.mInvertito = t; }
	void setDrawingColorFactor(float t) { gDisegno.mStato.mColore = t; }
	void setDrawingTransparency(float t) { gDisegno.mStato.a = t; }
	void setDrawingDestinationTransparency(float t) { gDisegno.mStato.mAlfaFondo = t; }
	void setDrawingBlendType(BlendType t) { gDisegno.mStato.mFusione = t; }
	void disableDrawing() { gDisegno.mDisattivato = 1; }
	void enableDrawing() { gDisegno.mDisattivato = 0; }

	void setDrawingParametersToIdentity() {
		gDisegno.mStato = StatoDisegno();
		const ScreenSize sz = getScreenSize();
		gDisegno.mStato.mMatrice = createScaleMatrix4D(Vector3D(LARGHEZZA_SCHERMO / float(sz.x), ALTEZZA_SCHERMO / float(sz.y), 1));
	}

	void pushDrawingTranslation(const Vector3D& t) { moltiplica(createTranslationMatrix4D(t)); gDisegno.mTraslazioni.push_back(t); }
	void popDrawingTranslation() {
		if (gDisegno.mTraslazioni.empty()) return;
		moltiplica(createTranslationMatrix4D(vecScale(gDisegno.mTraslazioni.back(), -1)));
		gDisegno.mTraslazioni.pop_back();
	}
	void pushDrawingRotationZ(float a, const Vector3D& c) { setDrawingRotationZ(a, c); gDisegno.mRotazioni.push_back({ a, c }); }
	void popDrawingRotationZ() {
		if (gDisegno.mRotazioni.empty()) return;
		setDrawingRotationZ(-gDisegno.mRotazioni.back().first, gDisegno.mRotazioni.back().second);
		gDisegno.mRotazioni.pop_back();
	}

	void setPaletteFromARGB256Buffer(int tPaletteID, const Buffer& tBuffer) {
		const uint8_t* s = (const uint8_t*)tBuffer.mData; // ordine dei byte: A, R, G, B
		uint8_t* d = (uint8_t*)gDisegno.mColoriPalette[tPaletteID];
		for (int i = 0; i < 256; i++) { d[4 * i] = s[4 * i + 1]; d[4 * i + 1] = s[4 * i + 2]; d[4 * i + 2] = s[4 * i + 3]; d[4 * i + 3] = s[4 * i]; }
		gDisegno.mPaletteCambiata[tPaletteID] = true;
	}
	// nonostante il nome, i byte arrivano in ordine R, G, B come nei file ACT e PCX
	void setPaletteFromBGR256WithFirstValueTransparentBuffer(int tPaletteID, const Buffer& tBuffer) {
		const uint8_t* s = (const uint8_t*)tBuffer.mData;
		uint8_t* d = (uint8_t*)gDisegno.mColoriPalette[tPaletteID];
		for (int i = 0; i < 256; i++) { d[4 * i] = s[3 * i]; d[4 * i + 1] = s[3 * i + 1]; d[4 * i + 2] = s[3 * i + 2]; d[4 * i + 3] = i ? 255 : 0; }
		gDisegno.mPaletteCambiata[tPaletteID] = true;
	}

	void setScreenBackgroundColorRGB(float r, float g, float b) { gDisegno.mSfondo[0] = r; gDisegno.mSfondo[1] = g; gDisegno.mSfondo[2] = b; }
	void setScreenColor(Color c) { getRGBFromColor(c, &gDisegno.mSfondo[0], &gDisegno.mSfondo[1], &gDisegno.mSfondo[2]); disableDrawing(); }
	void unsetScreenColor() { enableDrawing(); }
}
