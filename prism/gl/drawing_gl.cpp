// Motore grafico OpenGL comune a PC e Vita.
// Le fusioni del MUGEN (normale, somma, sottrazione) usano il colore gia' moltiplicato per la
// trasparenza: cosi' non serve rileggere lo schermo e molte figure si disegnano in un colpo solo.
#include "prism/drawing.h"

#include <algorithm>
#include <map>
#include <math.h>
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

	// Valori: posizione 2, texture 2, colore 4, aggiunta 3 + fusione 1, opzioni 2 (quanto colore resta, 1 = copre tutto)
	struct Vertice {
		float v[14];
	};

	static const int TAVOLOZZE = 6; // quattro lottatori, livello e barre

	struct Figura {
		float mZ;
		GLuint mTexture;
		int mPalette; // -1 = texture a colori pieni
		GLuint mTavolozza; // la texture coi colori: quella del gioco o una gia' con gli effetti
		int mSottrai;
		int mFormula;
		float mCopertura; // 1 = nei punti pieni non si vede niente dello sfondo; 0 = si aggiunge soltanto
		bool mPiena; // copre del tutto quello che ha dietro: la scheda grafica non lo calcola nemmeno
		Vertice mVertici[4];
	};

	// Una tavolozza a cui sono gia' stati applicati gli effetti: vale per tutta la figura, non serve rifarli per ogni punto.
	struct TavolozzaPronta {
		GLuint mTexture;
		int mUltimoUso;
	};

	struct ScrittaPronta {
		GLuint mTexture;
		int mLarghezza, mAltezza;
		int mUltimoUso;
	};

	static struct {
		StatoDisegno mStato;
		int mDisattivato = 0;
		GLuint mProgrammi[8] = {}; // uno per Formula
		GLuint mPalette[TAVOLOZZE] = {};
		uint32_t mColoriPalette[TAVOLOZZE][256];
		bool mPaletteCambiata[TAVOLOZZE] = {};
		std::vector<Figura> mFigure;
		bool mTavolozzaPiena[TAVOLOZZE] = {}; // colore 0 trasparente e tutti gli altri no
		std::vector<Vertice> mVertici;
		std::vector<uint16_t> mIndici;
		std::vector<GLuint> mDaEliminare;
		std::map<std::string, ScrittaPronta> mScritte;
		std::map<std::vector<float>, TavolozzaPronta> mTavolozzePronte; // chiave: tavolozza, sua versione, colore ed effetti
		int mVersionePalette[TAVOLOZZE] = {};
		std::vector<Vector3D> mTraslazioni;
		std::vector<std::pair<float, Position>> mRotazioni;
		float mSfondo[3] = { 0, 0, 0 };
		std::vector<Vector2D> mPianiScuri; // piani (da, a) che ora vanno scuriti
		Vector3D mTintaScura = Vector3D(1, 1, 1);
		int mFotogramma = 0;
	} gDisegno;

	static const int MASSIMO_FIGURE_GRUPPO = 1024;

	// Il grigio di PalFX color=0 pesa rosso 0,30, verde 0,45, blu 0,25: misurato su MUGEN 1.1 (sonda "lampo").

	// Ogni figura usa solo la formula che le serve: sulla Vita quella completa, ripetuta per ogni punto, dimezza la velocita'.
	enum Formula {
		CON_PALETTE = 1,	// i dati sono indici in una tavolozza
		CON_EFFETTI = 2,	// tinta unita, negativo, grigio o colore aggiunto
		CON_FUSIONE = 4,	// figura che copre tutto, o somma e sottrazione che non si possono fare con la formula semplice
		FORMULE = 8
	};

	// Il conto di ogni punto e' uno solo: colore * punto (piu' o meno grigio) + aggiunta. Negativo e tinta unita
	// si ottengono cambiando colore e aggiunta della figura (vedi aggiungiFigura), senza scelte da fare per ogni punto.
	// Senza effetti ne' fusione resta la formula semplice: il colore arriva gia' moltiplicato per la trasparenza, e la sua
	// quarta parte dice quanto si copre lo sfondo. Vale anche per somma e sottrazione se i punti sono tutti pieni o vuoti.
#ifdef VITA
	static const char* VERTICI =
		"void main(float2 Posizione, float2 UV, float4 Colore, float4 Aggiunta, float2 Opzioni,\n"
		"	out float4 pos : POSITION, out float2 uv : TEXCOORD0, out half4 colore : TEXCOORD1\n"
		"#if CON_EFFETTI || CON_FUSIONE\n"
		"	, out half4 aggiunta : TEXCOORD2, out half2 opzioni : TEXCOORD3\n"
		"#endif\n"
		"	) {\n"
		"	pos = float4(Posizione, 0.0f, 1.0f); uv = UV; colore = Colore;\n"
		"#if CON_EFFETTI || CON_FUSIONE\n"
		"	aggiunta = Aggiunta; opzioni = Opzioni;\n"
		"#endif\n"
		"}\n";
	static const char* PIXEL =
		"half4 main(float2 uv : TEXCOORD0, half4 colore : TEXCOORD1,\n"
		"#if CON_EFFETTI || CON_FUSIONE\n"
		"	half4 aggiunta : TEXCOORD2, half2 opzioni : TEXCOORD3,\n"
		"#endif\n"
		"#if CON_PALETTE\n"
		"	uniform sampler2D Palette,\n"
		"#endif\n"
		"	uniform sampler2D Immagine) : COLOR {\n"
		"#if CON_PALETTE\n"
		"	float indice = tex2D(Immagine, uv).a;\n"
		"	half4 t = tex2D(Palette, float2(indice * (255.0f / 256.0f) + (0.5f / 256.0f), 0.5f));\n"
		"#else\n"
		"	half4 t = tex2D(Immagine, uv);\n"
		"#endif\n"
		"#if CON_EFFETTI\n"
		"	half grigio = dot(t.rgb, half3(0.3h, 0.45h, 0.25h));\n"
		"	t.rgb = lerp(half3(grigio, grigio, grigio), t.rgb, opzioni.x);\n"
		"	half4 c = colore * t + half4(aggiunta.rgb, 0.0h);\n"
		"#else\n"
		"	half4 c = colore * t;\n"
		"#endif\n"
		"#if CON_FUSIONE\n"
		"	return half4(saturate(c.rgb) * max(c.a, opzioni.y), c.a > 0.0h ? aggiunta.a : 0.0h);\n"
		"#elif CON_EFFETTI\n"
		"	return half4(saturate(c.rgb) * c.a, c.a);\n"
		"#else\n"
		"	return half4(c.rgb * t.a, c.a);\n"
		"#endif\n"
		"}\n";
#else
	static const char* VERTICI =
		"attribute vec2 Posizione; attribute vec2 UV; attribute vec4 Colore; attribute vec4 Aggiunta; attribute vec2 Opzioni;\n"
		"varying vec2 uv; varying vec4 colore; varying vec4 aggiunta; varying vec2 opzioni;\n"
		"void main() { gl_Position = vec4(Posizione, 0.0, 1.0); uv = UV; colore = Colore; aggiunta = Aggiunta; opzioni = Opzioni; }\n";
	static const char* PIXEL =
		"uniform sampler2D Immagine; uniform sampler2D Palette;\n"
		"varying vec2 uv; varying vec4 colore; varying vec4 aggiunta; varying vec2 opzioni;\n"
		"void main() {\n"
		"	vec4 t = texture2D(Immagine, uv);\n"
		"#if CON_PALETTE\n"
		"	t = texture2D(Palette, vec2((t.a * 255.0 + 0.5) / 256.0, 0.5));\n"
		"#endif\n"
		"#if CON_EFFETTI\n"
		"	t.rgb = mix(vec3(t.r * 0.3 + t.g * 0.45 + t.b * 0.25), t.rgb, opzioni.x);\n"
		"	vec4 c = colore * t + vec4(aggiunta.rgb, 0.0);\n"
		"#else\n"
		"	vec4 c = colore * t;\n"
		"#endif\n"
		"#if CON_FUSIONE\n"
		"	gl_FragColor = vec4(clamp(c.rgb, 0.0, 1.0) * max(c.a, opzioni.y), c.a > 0.0 ? aggiunta.a : 0.0);\n"
		"#elif CON_EFFETTI\n"
		"	gl_FragColor = vec4(clamp(c.rgb, 0.0, 1.0) * c.a, c.a);\n"
		"#else\n"
		"	gl_FragColor = vec4(c.rgb * t.a, c.a);\n"
		"#endif\n"
		"}\n";
#endif

	void apriSchermo(); // definita nella parte specifica di ogni macchina

	static GLuint compila(GLenum tTipo, const char* tTesto, int tFormula) {
		const char* pezzi[] = {
#ifndef VITA
			"#version 120\n",
#endif
			tFormula & CON_PALETTE ? "#define CON_PALETTE 1\n" : "#define CON_PALETTE 0\n",
			tFormula & CON_EFFETTI ? "#define CON_EFFETTI 1\n" : "#define CON_EFFETTI 0\n",
			tFormula & CON_FUSIONE ? "#define CON_FUSIONE 1\n" : "#define CON_FUSIONE 0\n",
			tTesto };
		std::string completo;
		for (const char* pezzo : pezzi) completo += pezzo;
		tTesto = completo.c_str();
#ifdef VITA
		// i nostri shader per Vita sono gia' in Cg: senza questi tipi vitaGL li crede GLSL e li traduce male
		tTipo = tTipo == GL_VERTEX_SHADER ? GL_CG_VERTEX_SHADER_EXT : GL_CG_FRAGMENT_SHADER_EXT;
#endif
		GLuint s = glCreateShader(tTipo);
		glShaderSource(s, 1, &tTesto, NULL);
		glCompileShader(s);
		annotaPasso("compilato");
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

	static void creaProgramma(int tFormula) {
		auto& p = gDisegno.mProgrammi[tFormula];
		p = glCreateProgram();
		glAttachShader(p, compila(GL_VERTEX_SHADER, VERTICI, tFormula));
		glAttachShader(p, compila(GL_FRAGMENT_SHADER, PIXEL, tFormula));
		const char* nomi[] = { "Posizione", "UV", "Colore", "Aggiunta", "Opzioni" };
		for (int i = 0; i < 5; i++) glBindAttribLocation(p, i, nomi[i]);
		glLinkProgram(p);
		glUseProgram(p);
		glUniform1i(glGetUniformLocation(p, "Immagine"), 0);
		if (tFormula & CON_PALETTE) glUniform1i(glGetUniformLocation(p, "Palette"), 1);
	}

	void initDrawing() {
		apriSchermo();
		annotaPasso("schermo aperto");
		for (int i = 0; i < FORMULE; i++) { creaProgramma(i); annotaPasso("formula pronta"); }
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

	static GLuint tavolozzaConEffetti(int tPalette, const float* tPer, const float* tPiu, float tColore) {
		const std::vector<float> chiave = { float(tPalette), float(gDisegno.mVersionePalette[tPalette]), tPer[0], tPer[1], tPer[2], tPiu[0], tPiu[1], tPiu[2], tColore };
		auto it = gDisegno.mTavolozzePronte.find(chiave);
		if (it == gDisegno.mTavolozzePronte.end()) {
			uint8_t colori[256][4] = {}; // il colore 0 resta trasparente
			const auto* t = (const uint8_t(*)[4])gDisegno.mColoriPalette[tPalette];
			for (int i = 1; i < 256; i++) {
				const float grigio = t[i][0] * 0.3f + t[i][1] * 0.45f + t[i][2] * 0.25f;
				for (int k = 0; k < 3; k++) {
					const float v = (grigio + (t[i][k] - grigio) * tColore) * tPer[k] + 255 * tPiu[k];
					colori[i][k] = uint8_t(std::min(255.0f, std::max(0.0f, v)) + 0.5f);
				}
				colori[i][3] = 255;
			}
			it = gDisegno.mTavolozzePronte.emplace(chiave, TavolozzaPronta{ creaTextureGL(colori, 256, 1, 0), 0 }).first;
		}
		it->second.mUltimoUso = gDisegno.mFotogramma;
		return it->second.mTexture;
	}

	// Di un'immagine grande si disegnano solo i riquadri dove c'e' qualcosa e che cadono sullo schermo.
	// I livelli hanno anche dieci strati grandi come lo schermo e quasi tutti vuoti: interi, sulla Vita rallentano tutto.
	static bool aggiungiRiquadri(const Figura& tFigura, const TextureData& tImmagine) {
		const auto& riquadri = riquadriImmagine(((GLTextureData*)tImmagine.mTexture->mData)->mTexture);
		if (riquadri.empty()) return false;
		if (tFigura.mPalette >= 0 && !gDisegno.mTavolozzaPiena[tFigura.mPalette]) return false;
		const float *a = tFigura.mVertici[0].v, *b = tFigura.mVertici[1].v, *c = tFigura.mVertici[2].v, *d = tFigura.mVertici[3].v;
		if (a[1] != b[1] || c[1] != d[1] || a[0] != d[0] || b[0] != c[0]) return false; // girata o deformata
		const float u1 = a[2], v1 = a[3], u2 = c[2], v2 = c[3];
		if (u1 == u2 || v1 == v2) return false;
		const float w = float(tImmagine.mTextureSize.x), h = float(tImmagine.mTextureSize.y);
		const bool opaca = tFigura.mCopertura == 1 && !(tFigura.mFormula & CON_FUSIONE) && !tFigura.mSottrai;
		const bool neriInutili = tFigura.mCopertura == 0 && tFigura.mFormula == 0; // sommare il nero non cambia niente
		const float uMin = std::min(u1, u2), uMax = std::max(u1, u2), vMin = std::min(v1, v2), vMax = std::max(v1, v2);
		for (const bool pieni : { true, false }) for (const auto& r : riquadri) {
			if (r.mPieno != pieni || (r.mNero && neriInutili)) continue;
			const float ru1 = std::max(uMin, r.x1 / w), ru2 = std::min(uMax, r.x2 / w), rv1 = std::max(vMin, r.y1 / h), rv2 = std::min(vMax, r.y2 / h);
			if (ru1 >= ru2 || rv1 >= rv2) continue;
			// gli estremi restano quelli dell'immagine intera, senza passare dal conto
			auto x = [&](float u) { return u == u1 ? a[0] : u == u2 ? c[0] : a[0] + (u - u1) / (u2 - u1) * (c[0] - a[0]); };
			auto y = [&](float v) { return v == v1 ? a[1] : v == v2 ? c[1] : a[1] + (v - v1) / (v2 - v1) * (c[1] - a[1]); };
			const float x1 = x(ru1), x2 = x(ru2), y1 = y(rv1), y2 = y(rv2);
			if (std::max(x1, x2) < -1 || std::min(x1, x2) > 1 || std::max(y1, y2) < -1 || std::min(y1, y2) > 1) continue;
			Figura f = tFigura;
			f.mPiena = pieni && opaca;
			const float valori[4][4] = { { x1, y1, ru1, rv1 }, { x2, y1, ru2, rv1 }, { x2, y2, ru2, rv2 }, { x1, y2, ru1, rv2 } };
			for (int i = 0; i < 4; i++) memcpy(f.mVertici[i].v, valori[i], sizeof valori[i]);
			gDisegno.mFigure.push_back(f);
		}
		return true;
	}

	static void aggiungiFigura(GLuint tTexture, int tPalette, const Position2D* tAngoli, float u1, float v1, float u2, float v2, float tZ, const TextureData* tImmagine = nullptr) {
		const auto& s = gDisegno.mStato;
		Figura f;
		f.mZ = tZ;
		f.mTexture = tTexture;
		f.mPalette = tPalette;
		f.mSottrai = s.mFusione == BLEND_TYPE_SUBTRACTION;
		float fusione = -1;
		const bool copre = s.mFusione == BLEND_TYPE_ONE;
		if (copre) fusione = 1;
		else if (s.mFusione != BLEND_TYPE_NORMAL) fusione = std::min(std::max(1.0f - s.mAlfaFondo, 0.0f), 1.0f);

		const bool effetti = s.mTintaUnita || s.mInvertito || s.mColore != 1 || s.rAggiunta || s.gAggiunta || s.bAggiunta;
		f.mPiena = copre;

		Vector3D tinta(1, 1, 1);
		for (const auto& piano : gDisegno.mPianiScuri) if (tZ >= piano.x && tZ < piano.y) tinta = gDisegno.mTintaScura;

		// colore ed effetti diventano "moltiplica per" e "aggiungi"
		float per[3] = { float(s.r * tinta.x), float(s.g * tinta.y), float(s.b * tinta.z) }, piu[3] = { s.rAggiunta, s.gAggiunta, s.bAggiunta };
		for (int i = 0; i < 3; i++) {
			if (s.mTintaUnita) { piu[i] = per[i]; per[i] = 0; continue; }
			piu[i] = per[i] * (piu[i] + (s.mInvertito ? 1 : 0));
			if (s.mInvertito) per[i] = -per[i];
		}

		f.mTavolozza = tPalette >= 0 ? gDisegno.mPalette[tPalette] : 0;
		const bool netta = tPalette >= 0 ? gDisegno.mTavolozzaPiena[tPalette] : tImmagine && immagineNetta(((GLTextureData*)tImmagine->mTexture->mData)->mTexture);
		bool semplice = !copre && !effetti && std::max({ per[0], per[1], per[2] }) <= 1;
		if (!copre && !semplice && tPalette >= 0 && netta) {
			f.mTavolozza = tavolozzaConEffetti(tPalette, per, piu, s.mColore);
			for (int i = 0; i < 3; i++) per[i] = 1, piu[i] = 0;
			semplice = true;
		}
		if (fusione != -1 && !netta) semplice = false;
		float copertura = float(s.a);
		if (semplice) {
			for (int i = 0; i < 3; i++) per[i] *= float(s.a);
			if (fusione != -1) copertura = s.a > 0 ? fusione : 0;
		}
		f.mFormula = (tPalette >= 0 ? CON_PALETTE : 0) | (semplice ? 0 : (effetti ? CON_EFFETTI : 0) | (fusione != -1 || !effetti ? CON_FUSIONE : 0));
		f.mCopertura = copertura;

		const float us[4] = { u1, u2, u2, u1 }, vs[4] = { v1, v1, v2, v2 };
		float minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
		for (int i = 0; i < 4; i++) {
			const auto p = rotateScaleTranslatePositionByMatrix4D(s.mMatrice, tAngoli[i].xyz(0));
			const float x = p.x * 2 / LARGHEZZA_SCHERMO - 1, y = 1 - p.y * 2 / ALTEZZA_SCHERMO;
			minX = std::min(minX, x); maxX = std::max(maxX, x); minY = std::min(minY, y); maxY = std::max(maxY, y);
			const float v[14] = { x, y, us[i], vs[i], per[0], per[1], per[2], copertura, piu[0], piu[1], piu[2], fusione, s.mColore, copre ? 1.0f : 0.0f };
			memcpy(f.mVertici[i].v, v, sizeof v);
		}
		if (maxX < -1 || minX > 1 || maxY < -1 || minY > 1) return;
		if (f.mPiena || !tImmagine || !aggiungiRiquadri(f, *tImmagine)) gDisegno.mFigure.push_back(f);
	}

	void drawSpriteNoRectangle(const TextureData& tTexture, const Position& tTopLeft, const Position& tTopRight, const Position& tBottomLeft, const Position& tBottomRight, const PrismRectangle& r) {
		if (gDisegno.mDisattivato || tTexture.mTextureSize.x <= 0 || tTexture.mTextureSize.y <= 0) return;
		const float w = float(tTexture.mTextureSize.x), h = float(tTexture.mTextureSize.y);
		const bool dritto = r.topLeft.x < r.bottomRight.x, inPiedi = r.topLeft.y < r.bottomRight.y;
		const Position2D angoli[4] = { tTopLeft.xy(), tTopRight.xy(), tBottomRight.xy(), tBottomLeft.xy() };
		aggiungiFigura(usaImmagine(((GLTextureData*)tTexture.mTexture->mData)->mTexture), tTexture.mHasPalette ? tTexture.mPaletteID : -1, angoli,
			(r.topLeft.x + (dritto ? 0 : 1)) / w, (r.topLeft.y + (inPiedi ? 0 : 1)) / h,
			(r.bottomRight.x + (dritto ? 1 : 0)) / w, (r.bottomRight.y + (inPiedi ? 1 : 0)) / h, float(tTopLeft.z), &tTexture);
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
		// Tavolozze e scritte non usate da un po' liberano la memoria.
		for (auto it = gDisegno.mTavolozzePronte.begin(); it != gDisegno.mTavolozzePronte.end();) {
			if (gDisegno.mFotogramma - it->second.mUltimoUso > 60) {
				eliminaTextureGL(it->second.mTexture);
				it = gDisegno.mTavolozzePronte.erase(it);
			}
			else ++it;
		}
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
		glUseProgram(gDisegno.mProgrammi[f.mFormula]);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, f.mPalette >= 0 ? f.mTavolozza : gDisegno.mPalette[0]);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, f.mTexture);
		if (f.mPiena) glDisable(GL_BLEND);
		else glEnable(GL_BLEND);
		glBlendEquation(f.mSottrai ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
		const Vertice* base = &gDisegno.mVertici[tInizio * 4];
		const int misure[] = { 2, 2, 4, 4, 2 };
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
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

		size_t inizio = 0;
		for (size_t i = 1; i <= figure.size(); i++) {
			if (i < figure.size() && i - inizio < size_t(MASSIMO_FIGURE_GRUPPO) && figure[i].mTexture == figure[inizio].mTexture
				&& figure[i].mTavolozza == figure[inizio].mTavolozza && figure[i].mSottrai == figure[inizio].mSottrai && figure[i].mFormula == figure[inizio].mFormula
				&& figure[i].mPiena == figure[inizio].mPiena) continue;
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

	static void tavolozzaCambiata(int tPaletteID) {
		const auto& colori = gDisegno.mColoriPalette[tPaletteID];
		gDisegno.mPaletteCambiata[tPaletteID] = true;
		gDisegno.mVersionePalette[tPaletteID]++;
		gDisegno.mTavolozzaPiena[tPaletteID] = !(colori[0] >> 24) && std::all_of(colori + 1, colori + 256, [](uint32_t c) { return c >> 24 == 255; });
	}

	void setPaletteFromARGB256Buffer(int tPaletteID, const Buffer& tBuffer) {
		const uint8_t* s = (const uint8_t*)tBuffer.mData; // ordine dei byte: A, R, G, B
		uint8_t* d = (uint8_t*)gDisegno.mColoriPalette[tPaletteID];
		for (int i = 0; i < 256; i++) { d[4 * i] = s[4 * i + 1]; d[4 * i + 1] = s[4 * i + 2]; d[4 * i + 2] = s[4 * i + 3]; d[4 * i + 3] = s[4 * i]; }
		tavolozzaCambiata(tPaletteID);
	}
	// nonostante il nome, i byte arrivano in ordine R, G, B come nei file ACT e PCX
	void setPaletteFromBGR256WithFirstValueTransparentBuffer(int tPaletteID, const Buffer& tBuffer) {
		const uint8_t* s = (const uint8_t*)tBuffer.mData;
		uint8_t* d = (uint8_t*)gDisegno.mColoriPalette[tPaletteID];
		for (int i = 0; i < 256; i++) { d[4 * i] = s[3 * i]; d[4 * i + 1] = s[3 * i + 1]; d[4 * i + 2] = s[3 * i + 2]; d[4 * i + 3] = i ? 255 : 0; }
		tavolozzaCambiata(tPaletteID);
	}

	void setScreenBackgroundColorRGB(float r, float g, float b) { gDisegno.mSfondo[0] = r; gDisegno.mSfondo[1] = g; gDisegno.mSfondo[2] = b; }
	void setScreenColor(Color c) { getRGBFromColor(c, &gDisegno.mSfondo[0], &gDisegno.mSfondo[1], &gDisegno.mSfondo[2]); disableDrawing(); }
	void unsetScreenColor() { enableDrawing(); }
}
