#include "infotitolo.h"

#include <cmath>
#include <string>
#include <vector>

#include <prism/drawing.h>
#include <prism/geometry.h>
#include <prism/mugentexthandler.h>
#include <prism/screeneffect.h>
#include <prism/system.h>
#include <prism/tasti.h>
#include <prism/texture.h>

using namespace std;
using namespace prism;

// Misure prese dall'originale a 960x540, punto per punto.
#define LARGHEZZA_ORIGINALE 960.f
#define ALTEZZA_ORIGINALE 540.f
#define CARATTERE_STRISCIA 1 // f-4x6
#define CARATTERE_RIQUADRO 9003 // system.def chiede infofont.def (Arial), ma il MUGEN vero mostra f-6x9
#define DURATA_SCORRIMENTO 26

static struct {
	TextureData mBianco;
	vector<int> mStriscia;	// i tre testi in fondo
	vector<int> mTesti;		// i testi del riquadro
	bool mAperto;
	int mPasso;				// fotogrammi passati dall'ultima apertura o chiusura
} gInfo;

static float unita(float t) { return t * getScreenSize().x / LARGHEZZA_ORIGINALE; }
// In altezza un punto dell'originale e' un punto dello schermo; la striscia deve toccare il fondo anche quando le righe sono 544.
static float unitaY(float t) { return t * getScreenSize().y / getDisplayedScreenSize().y; }
static float dalFondo(float t) { return getScreenSize().y - unitaY(ALTEZZA_ORIGINALE - t); }

static int scrivi(const string& tTesto, float x, float y, int tCarattere, MugenTextAlignment tLato, float tLuce, float z) {
	const auto dove = Vector3D(unita(x), y, z);
	const auto id = addMugenText(tTesto.c_str(), dove, tCarattere);
	setMugenTextScale(id, unita(1));
	setMugenTextPosition(id, dove);
	setMugenTextAlignment(id, tLato);
	setMugenTextColorRGB(id, tLuce, tLuce, tLuce);
	return id;
}

static void loadStriscia() {
	const auto luce = 189 / 255.f;
	const auto y = dalFondo(539);
	gInfo.mStriscia.push_back(scrivi("M.U.G.E.N 1.1.0 BETA 1 P1", 2, y, CARATTERE_STRISCIA, MUGEN_TEXT_ALIGNMENT_LEFT, luce, 72));
	gInfo.mStriscia.push_back(scrivi("PRESS F1 FOR INFO", 480, y, CARATTERE_STRISCIA, MUGEN_TEXT_ALIGNMENT_CENTER, luce, 72));
	gInfo.mStriscia.push_back(scrivi("(C) ELECBYTE 1999-2013", 959, y, CARATTERE_STRISCIA, MUGEN_TEXT_ALIGNMENT_RIGHT, luce, 72));
}

void loadInfoTitolo() {
	gInfo.mBianco = getEmptyWhiteTexture();
	addMugenFont(CARATTERE_RIQUADRO, "f-6x9.def");
	gInfo.mStriscia.clear();
	gInfo.mTesti.clear();
	gInfo.mAperto = false;
	gInfo.mPasso = DURATA_SCORRIMENTO; // menu al suo posto
	loadStriscia();
}

void unloadInfoTitolo() {
	// Il carattere sta nella memoria di questa schermata: se resta, il gioco si ferma quando si liberano gli altri caratteri.
	if (hasMugenFont(CARATTERE_RIQUADRO)) removeMugenFont(CARATTERE_RIQUADRO);
	gInfo.mStriscia.clear();
	gInfo.mTesti.clear();
}

static void apri() {
	// testo di [Infobox Text] in system.def, piu' quello che MUGEN aggiunge da solo; la prima cifra e' la riga di punti
	static const pair<float, const char*> righe[] = {
		{ 77, "This is the \"big\" motif with 60 character slots." },
		{ 95, "To add even more character slots, open data/big/system.def with a text editor such as Notepad. Search for the" },
		{ 104, "[Select Info] group, then increase the number of rows and columns. You can reposition and resize the portrait cells" },
		{ 113, "to make more room." },
		{ 377, "This game is powered by M.U.G.E.N version 1.1.0 Beta 1 P1 (2013.08.11)   (c) Elecbyte 1999-2013" },
		{ 395, "This version of M.U.G.E.N is a development build, but free for non-commercial use only." },
		{ 404, "Please read the license in readme.txt before using this software." },
		{ 450, "Press F1 to continue." },
	};
	for (const auto& r : righe) gInfo.mTesti.push_back(scrivi(r.second, 190, unitaY(r.first + 8), CARATTERE_RIQUADRO, MUGEN_TEXT_ALIGNMENT_LEFT, 1, 76));
	changeMugenText(gInfo.mStriscia[1], "PRESS F1 TO CONTINUE");
}

static void chiudi() {
	for (int id : gInfo.mTesti) removeMugenText(id);
	gInfo.mTesti.clear();
	changeMugenText(gInfo.mStriscia[1], "PRESS F1 FOR INFO");
}

bool updateInfoTitolo() {
	if (premutoTastoFunzione(1)) {
		gInfo.mAperto = !gInfo.mAperto;
		gInfo.mPasso = 0;
		if (gInfo.mAperto) apri();
		else chiudi();
	}
	else if (gInfo.mPasso < DURATA_SCORRIMENTO) gInfo.mPasso++;
	return gInfo.mAperto;
}

float getSpostamentoVoceMenu(int tVoce) {
	const auto fatto = (1 - pow(0.915f, float(gInfo.mPasso))) / (1 - pow(0.915f, float(DURATA_SCORRIMENTO)));
	const auto parte = gInfo.mAperto ? fatto : 1 - fatto;
	return unita(tVoce % 2 ? 439.f : -656.f) * parte;
}

static void rettangolo(float x0, float y0, float x1, float y1, float z) {
	const auto p = Vector3D(unita(x0), y0, z);
	const auto& t = gInfo.mBianco.mTextureSize;
	scaleDrawing3D(Vector3D(unita(x1 - x0) / t.x, (y1 - y0) / t.y, 1), p);
	drawSprite(gInfo.mBianco, p, makeRectangle(0, 0, t.x - 1, t.y - 1));
	setDrawingParametersToIdentity();
}

// Dimezza la luce di quello che c'e' sotto e aggiunge blu.
static void velo(float x0, float y0, float x1, float y1, float z) {
	setDrawingBaseColorAdvanced(0, 0, 0);
	setDrawingTransparency(0.5f);
	rettangolo(x0, y0, x1, y1, z);
	setDrawingBaseColorAdvanced(0, 0, 66 / 255.f);
	setDrawingBlendType(BLEND_TYPE_ADDITION);
	rettangolo(x0, y0, x1, y1, z + 0.5f);
}

static void pieno(float x0, float y0, float x1, float y1, int r, int g, int b) {
	setDrawingBaseColorAdvanced(r / 255.f, g / 255.f, b / 255.f);
	rettangolo(x0, unitaY(y0), x1, unitaY(y1), 75);
}

void drawInfoTitolo() {
	velo(0, dalFondo(533), 960, getScreenSize().y, 70);
	if (!gInfo.mAperto) return;

	velo(180, unitaY(70), 780, unitaY(470), 73);
	for (int k = 0; k < 3; k++) { // bordo di tre punti, quello di mezzo piu' chiaro
		const int r = k == 1 ? 82 : 66, g = k == 1 ? 117 : 97, b = k == 1 ? 173 : 148;
		pieno(180 + k, 70 + k, 780 - k, 71 + k, r, g, b);
		pieno(180 + k, 469 - k, 780 - k, 470 - k, r, g, b);
		pieno(180 + k, 70 + k, 181 + k, 470 - k, r, g, b);
		pieno(779 - k, 70 + k, 780 - k, 470 - k, r, g, b);
	}
	pieno(190, 370, 771, 372, 255, 255, 255);
}
