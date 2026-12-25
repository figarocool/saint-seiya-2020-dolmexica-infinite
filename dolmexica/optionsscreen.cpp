// Schermata Opzioni, rifatta sulle misure di MUGEN 1.1 (vedi foto dell'originale a 960x540).
// Tutte le coordinate qui sotto sono in punti di quello schermo; "unita()" le porta in quelle del gioco.
#include "optionsscreen.h"
#include "lingua.h"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include <prism/wrapper.h>
#include <prism/input.h>
#include <prism/tasti.h>
#include <prism/mugentexthandler.h>
#include <prism/mugenanimationhandler.h>
#include <prism/mugensoundfilereader.h>
#include <prism/mugendefreader.h>
#include <prism/drawing.h>
#include <prism/texture.h>
#include <prism/screeneffect.h>
#include <prism/system.h>

#include "titlescreen.h"
#include "scriptbackground.h"
#include "config.h"

using namespace std;

static const float LARGHEZZA_ORIGINALE = 960;
static const int CARATTERE = 990; // chiave del carattere piccolo f-6x9
static const int ALTEZZA_RIGA = 10;

enum Pagina { PAGINA_GENERALE, PAGINA_COMANDI, PAGINA_TASTI, PAGINA_SQUADRE };
enum Colore { GRIGIO, BIANCO, GIALLO, AZZURRO, ROSSO, SPENTO };

struct Voce {
	int mColonna;			// giocatore, nelle pagine a due colonne
	int mRiga;				// posizione in righe dalla prima
	string mNome;
	function<string()> mValore;
	Colore mColoreValore;
	bool mScelta;			// si puo' scegliere
	function<void(int)> mCambia;	// sinistra (-1) o destra (+1)
	function<void()> mConferma;
	int mTestoNome, mTestoValore;
};

struct Colonna { float mSinistra, mDestra, mBarraSinistra, mBarraDestra; };

static struct {
	MugenDefScript mScript;
	MugenSpriteFile mSprites;
	MugenAnimations mAnimations;
	MugenSounds mSounds;
	Vector2DI mLocalCoord;
	Vector2D mTitoloPosizione;
	Vector3DI mTitoloFont;
	Vector3DI mSuonoMuovi, mSuonoConferma, mSuonoIndietro;
	TextureData mBianco;

	Pagina mPagina;
	vector<Voce> mVoci;
	vector<int> mTestiFissi;
	vector<Colonna> mColonne;
	float mRiquadro[4];		// sinistra, alto, destra, basso
	int mSelezione[2];		// voce scelta da ogni giocatore
	int mTempo;
	int mTenuto;			// da quanti fotogrammi e' tenuto sinistra o destra
	bool mSalva;			// Load/Save
	bool mVolumeCambiato;
	int mTitolo, mTitoloPiccolo;
	string mAvviso;
	int mTestoAvviso;

	int mTastoGiocatore, mTastoAzione, mTastoFine; // configurazione dei tasti in corso
	bool mAspettaRilascio;
	bool mCambiaLingua;		// la pagina va riscritta nella lingua nuova
} gOpzioni;

static float unita(float t) { return t * getScreenSize().x / LARGHEZZA_ORIGINALE; }
// In altezza un punto dell'originale e' esattamente un punto dello schermo, che da noi ne ha 544.
static float unitaY(float t) { return t * getScreenSize().y / getDisplayedScreenSize().y; }

static void suona(const Vector3DI& t) { tryPlayMugenSoundAdvanced(&gOpzioni.mSounds, t.x, t.y, parseGameMidiVolumeToPrism(getGameMidiVolume())); }

static void colora(int tTesto, Colore t) {
	// colori letti dall'originale
	static const float c[][3] = { { 189, 190, 189 }, { 247, 255, 255 }, { 255, 255, 123 }, { 123, 255, 255 }, { 255, 125, 123 }, { 123, 125, 123 } };
	setMugenTextColorRGB(tTesto, c[t][0] / 255, c[t][1] / 255, c[t][2] / 255);
}

// Scrive con il carattere piccolo; tAlto e' la prima riga di punti delle maiuscole.
static int scrivi(const string& tTesto, float x, float tAlto, MugenTextAlignment tLato, Colore tColore, float z = 45) {
	const auto id = addMugenText(tTesto.c_str(), Vector3D(unita(x), unitaY(tAlto) + unita(8), z), hasMugenFont(CARATTERE) ? CARATTERE : -1);
	setMugenTextScale(id, unita(1));
	setMugenTextPosition(id, Vector3D(unita(x), unitaY(tAlto) + unita(8), z));
	setMugenTextAlignment(id, tLato);
	colora(id, tColore);
	return id;
}

static float altoRiga(int tRiga) { return 51.f + tRiga * ALTEZZA_RIGA; }

static void aggiornaTesti() {
	for (size_t i = 0; i < gOpzioni.mVoci.size(); i++) {
		auto& v = gOpzioni.mVoci[i];
		const bool scelta = gOpzioni.mSelezione[v.mColonna] == int(i);
		colora(v.mTestoNome, !v.mScelta ? SPENTO : scelta ? BIANCO : GRIGIO);
		if (v.mValore) changeMugenText(v.mTestoValore, v.mValore().c_str());
		colora(v.mTestoValore, v.mColoreValore == GRIGIO && scelta ? BIANCO : v.mColoreValore);
	}
}

static void aggiungi(int tColonna, int tRiga, const string& tNome, function<string()> tValore, Colore tColoreValore = GRIGIO, function<void(int)> tCambia = nullptr, function<void()> tConferma = nullptr, bool tScelta = true) {
	gOpzioni.mVoci.push_back({ tColonna, tRiga, tNome, tValore, tColoreValore, tScelta, tCambia, tConferma, -1, -1 });
}

static function<string()> fisso(const string& t) {
#ifdef VITA
	// la console non ha i tasti F1...F4; al posto di Esc si torna indietro con il cerchio
	const string scritta = t == "(Esc)" ? "(O)" : t.compare(0, 2, "(F") ? t : "";
#else
	const string scritta = t;
#endif
	return [scritta] { return scritta; };
}

static void apri(Pagina tPagina);

static void chiudiPagina() {
	for (auto& v : gOpzioni.mVoci) { removeMugenText(v.mTestoNome); removeMugenText(v.mTestoValore); }
	for (int id : gOpzioni.mTestiFissi) removeMugenText(id);
	gOpzioni.mVoci.clear();
	gOpzioni.mTestiFissi.clear();
}

static void mostraAvviso(const string& t) {
	gOpzioni.mAvviso = t;
	gOpzioni.mTestoAvviso = scrivi(t, 480, 132, MUGEN_TEXT_ALIGNMENT_CENTER, BIANCO, 62);
}

static string testoVolume(int t) {
	if (!t) return "Off";
	return t == 100 && !gOpzioni.mVolumeCambiato ? "Max" : to_string(t);
}

static void cambiaVolume(TipoVolume t, int d) {
	setVolumeOpzione(t, min(100, max(0, getVolumeOpzione(t) + d)));
	gOpzioni.mVolumeCambiato = true;
}

static void cambiaTempo(int d) {
	static const int passi[] = { 20, 40, 60, 80, 99 };
	if (isGlobalTimerInfinite()) { if (d < 0) setGlobalTimerDuration(99); return; }
	const int ora = getGlobalTimerDuration();
	if (d < 0) { for (int i = 4; i >= 0; i--) if (passi[i] < ora && !(ora > 99 && passi[i] == 99)) { setGlobalTimerDuration(passi[i]); return; } return; }
	if (ora == 99) { setGlobalTimerInfinite(); return; }
	for (int p : passi) if (p > ora) { setGlobalTimerDuration(p); return; }
}

static void apriGenerale() {
	static const char* difficolta[] = { "", "Easy 1", "Easy 2", "Medium 3", "Medium 4", "Medium 5", "Hard 6", "Hard 7", "Hard 8" };
	aggiungi(0, 0, "Difficulty", [] { return string(difficolta[min(8, max(1, getDifficulty()))]); }, GRIGIO, [](int d) { setDifficulty(min(8, max(1, getDifficulty() + d))); });
	aggiungi(0, 1, "Life", [] { return to_string(getLifeStartPercentageNumber()) + "%"; }, GRIGIO, [](int d) { setLifeStartPercentageNumber(min(300, max(30, getLifeStartPercentageNumber() + d * 10))); });
	aggiungi(0, 2, "Time Limit", [] { return isGlobalTimerInfinite() ? string("None") : to_string(getGlobalTimerDuration()); }, GRIGIO, cambiaTempo);
	aggiungi(0, 3, "Game Speed", [] { const int v = getGlobalGameSpeed(); return !v ? string("Normal") : traduci(v > 0 ? "Fast " : "Slow ") + to_string(abs(v)); }, GRIGIO, [](int d) { setGlobalGameSpeed(min(9, max(-9, getGlobalGameSpeed() + d))); });
	const pair<const char*, TipoVolume> volumi[] = { { "Master Volume", VOLUME_GENERALE }, { "Wave/SFX Volume", VOLUME_EFFETTI }, { "BGM Volume", VOLUME_MUSICA } };
	for (int i = 0; i < 3; i++) {
		const auto tipo = volumi[i].second;
		aggiungi(0, 4 + i, volumi[i].first, [tipo] { return testoVolume(getVolumeOpzione(tipo)); }, GRIGIO, [tipo](int d) { cambiaVolume(tipo, d); });
	}
	aggiungi(0, 7, "Input Config", fisso("(F1)"), GIALLO, nullptr, [] { apri(PAGINA_COMANDI); });
	aggiungi(0, 8, "Team Mode Config", fisso("(F2)"), GIALLO, nullptr, [] { apri(PAGINA_SQUADRE); });
	// voce in piu' rispetto all'originale, nella riga che li' resta vuota
	if (getLingua() != LINGUA_ORIGINALE) aggiungi(0, 9, "Language", [] { return getNomeSceltaLingua(); }, GRIGIO, [](int d) {
		impostaSceltaLingua((getSceltaLingua() + 1 + d + 4) % 4 - 1);
		salvaSceltaLingua();
		gOpzioni.mCambiaLingua = true;
	});
	aggiungi(0, 10, "Load/Save", [] { return string(gOpzioni.mSalva ? "Save" : "Load"); }, GRIGIO, [](int) { gOpzioni.mSalva = !gOpzioni.mSalva; }, [] {
		if (gOpzioni.mSalva) mostraAvviso(salvaOpzioni() ? "Options Saved" : "Could not save options");
		else mostraAvviso(caricaOpzioni() ? "Options Loaded" : "No saved options");
	});
	aggiungi(0, 11, "Default Values", fisso(""), GRIGIO, nullptr, [] { setDefaultOptionVariables(); });
	aggiungi(0, 13, "Return to Main Menu", fisso("(Esc)"), GIALLO, nullptr, [] { setNewScreen(getDreamTitleScreen()); });
}

static void apriComandi() {
	for (int g = 0; g < 2; g++) {
		const auto tasto = [g](const char* t) { return fisso(g ? t : ""); };
		aggiungi(g, 1, "Key Config", tasto("(F1)"), GIALLO, nullptr, [] { apri(PAGINA_TASTI); });
		aggiungi(g, 3, "Joystick", [g] { return string(joystickAttivo(g) ? "Enabled" : "Disabled"); }, GRIGIO, [g](int) { impostaJoystickAttivo(g, !joystickAttivo(g)); });
		aggiungi(g, 4, "Joystick Config", tasto("(F2)"), GIALLO, nullptr, nullptr, false);
		aggiungi(g, 6, "Default Values", fisso(""), GRIGIO, nullptr, [g] { tastiPredefiniti(g); impostaJoystickAttivo(g, true); });
		aggiungi(g, 7, "Return to Options", tasto("(Esc)"), GIALLO, nullptr, [] { apri(PAGINA_GENERALE); });
	}
}

static void iniziaTasto(int tGiocatore, int tPrima, int tUltima) {
	gOpzioni.mTastoGiocatore = tGiocatore;
	gOpzioni.mTastoAzione = tPrima;
	gOpzioni.mTastoFine = tUltima;
	gOpzioni.mAspettaRilascio = true;
}

// Ordine delle righe nella pagina dei tasti: su giu sinistra destra a b c x y z start.
static const int AZIONE_DELLA_RIGA[] = { 8, 9, 6, 7, 0, 1, 5, 2, 3, 4, 10 };

static void apriTasti() {
	static const char* nomi[] = { "Up", "Down", "Left", "Right", "A", "B", "C", "X", "Y", "Z", "Start" };
	for (int g = 0; g < 2; g++) {
		aggiungi(g, 1, "Config all", fisso(g ? "(F2)" : "(F1)"), GIALLO, nullptr, [g] { iniziaTasto(g, 0, 10); });
		for (int r = 0; r < 11; r++) {
			aggiungi(g, 2 + r, r < 4 ? traduci(string("Key ") + nomi[r]) : nomi[r], [g, r] { return nomeTasto(g, AZIONE_DELLA_RIGA[r]); }, GRIGIO, nullptr, [g, r] { iniziaTasto(g, r, r); });
		}
		aggiungi(g, 14, "Default", fisso(g ? "(F4)" : "(F3)"), GIALLO, nullptr, [g] { tastiPredefiniti(g); });
		if (!g) aggiungi(g, 15, "Exit", fisso("(Esc)"), GIALLO, nullptr, [] { apri(PAGINA_COMANDI); });
	}
}

static void apriSquadre() {
	aggiungi(0, 0, "Single VS Simul Advantage", [] { return to_string(getVantaggioSingolo()) + "%"; }, GRIGIO, [](int d) { setVantaggioSingolo(min(300, max(30, getVantaggioSingolo() + d * 10))); });
	aggiungi(0, 1, "If player KOed", [] { return string(getCompagnoContinua() ? "AI keeps fighting" : "Team loses"); }, GRIGIO, [](int) { setCompagnoContinua(!getCompagnoContinua()); });
	aggiungi(0, 2, "Default Values", fisso(""), GRIGIO, nullptr, [] { setOpzioniSquadrePredefinite(); });
	aggiungi(0, 4, "Return to Options", fisso("(Esc)"), GIALLO, nullptr, [] { apri(PAGINA_GENERALE); });
}

static void apri(Pagina tPagina) {
	chiudiPagina();
	const auto prima = gOpzioni.mPagina;
	gOpzioni.mPagina = tPagina;
	gOpzioni.mTastoGiocatore = -1;
	gOpzioni.mTenuto = 0;

	static const char* titoli[] = { "OPTIONS", "INPUT CONFIG", "", "TEAM MODE CONFIG" };
	changeMugenText(gOpzioni.mTitolo, titoli[tPagina]);
	changeMugenText(gOpzioni.mTitoloPiccolo, tPagina == PAGINA_TASTI ? "KEY CONFIG" : "");

	float sinistra, destra;
	float giocatori[2] = { 0, 0 };
	if (tPagina == PAGINA_GENERALE) { apriGenerale(); gOpzioni.mColonne = { { 402, 560, 397, 563 } }; sinistra = 386; destra = 574; }
	else if (tPagina == PAGINA_COMANDI) { apriComandi(); gOpzioni.mColonne = { { 353, 475, 348, 478 }, { 487, 609, 482, 612 } }; sinistra = 345; destra = 616; giocatori[0] = 419.5f; giocatori[1] = 539.5f; }
	else if (tPagina == PAGINA_TASTI) { apriTasti(); gOpzioni.mColonne = { { 384, 470, 379, 473 }, { 495, 581, 490, 584 } }; sinistra = 369; destra = 592; giocatori[0] = 431.5f; giocatori[1] = 527.5f; }
	else { apriSquadre(); gOpzioni.mColonne = { { 384, 578, 379, 581 } }; sinistra = 369; destra = 592; }

	int ultima = 0;
	for (auto& v : gOpzioni.mVoci) ultima = max(ultima, v.mRiga);
	gOpzioni.mRiquadro[0] = sinistra; gOpzioni.mRiquadro[1] = 34;
	gOpzioni.mRiquadro[2] = destra; gOpzioni.mRiquadro[3] = 69.f + ultima * ALTEZZA_RIGA;

	for (auto& v : gOpzioni.mVoci) {
		const auto& c = gOpzioni.mColonne[v.mColonna];
		v.mTestoNome = scrivi(v.mNome, c.mSinistra, altoRiga(v.mRiga), MUGEN_TEXT_ALIGNMENT_LEFT, GRIGIO);
		v.mTestoValore = scrivi("", c.mDestra, altoRiga(v.mRiga), MUGEN_TEXT_ALIGNMENT_RIGHT, GRIGIO);
	}
	if (giocatori[0]) for (int g = 0; g < 2; g++) gOpzioni.mTestiFissi.push_back(scrivi(g ? "PLAYER 2" : "PLAYER 1", giocatori[g], 50, MUGEN_TEXT_ALIGNMENT_CENTER, g ? ROSSO : AZZURRO));

	// ogni pagina parte dalla prima voce; tornando indietro si ritrova quella da cui si era entrati
	gOpzioni.mSelezione[0] = gOpzioni.mSelezione[1] = -1;
	for (size_t i = 0; i < gOpzioni.mVoci.size(); i++) {
		auto& s = gOpzioni.mSelezione[gOpzioni.mVoci[i].mColonna];
		if (s < 0) s = int(i);
	}
	if (tPagina == PAGINA_GENERALE && prima == PAGINA_COMANDI) gOpzioni.mSelezione[0] = 7;
	if (tPagina == PAGINA_GENERALE && prima == PAGINA_SQUADRE) gOpzioni.mSelezione[0] = 8;
	if (tPagina == PAGINA_TASTI) gOpzioni.mSelezione[1] = -1; // una sola barra, che passa da una colonna all'altra
	aggiornaTesti();
}

static void loadOptionsScreen() {
	setWrapperAbortEnabled(false); // Esc torna indietro di una pagina
	const auto motifPath = getDolmexicaAssetFolder() + getMotifPath();
	loadMugenDefScript(&gOpzioni.mScript, motifPath);
	std::string folder;
	getPathToFile(folder, motifPath.c_str());
	auto text = findMugenSystemOrFightFilePath(getSTLMugenDefStringVariable(&gOpzioni.mScript, "files", "spr"), folder);
	gOpzioni.mSprites = loadMugenSpriteFileWithoutPalette(text);
	gOpzioni.mAnimations = loadMugenAnimationFile(motifPath.c_str());
	text = findMugenSystemOrFightFilePath(getSTLMugenDefStringVariable(&gOpzioni.mScript, "files", "snd"), folder);
	gOpzioni.mSounds = loadMugenSoundFile(text.c_str());

	gOpzioni.mLocalCoord = getMugenDefVector2DIOrDefault(&gOpzioni.mScript, "info", "localcoord", Vector2DI(320, 240));
	gOpzioni.mTitoloPosizione = getMugenDefVector2DOrDefault(&gOpzioni.mScript, "option info", "title.offset", Vector2D(gOpzioni.mLocalCoord.x / 2.f, 20));
	gOpzioni.mTitoloFont = getMugenDefVectorIOrDefault(&gOpzioni.mScript, "option info", "title.font", Vector3DI(-1, 0, 0));
	gOpzioni.mSuonoMuovi = getMugenDefVectorIOrDefault(&gOpzioni.mScript, "option info", "cursor.move.snd", Vector3DI(100, 0, 0));
	gOpzioni.mSuonoConferma = getMugenDefVectorIOrDefault(&gOpzioni.mScript, "option info", "cursor.done.snd", Vector3DI(100, 1, 0));
	gOpzioni.mSuonoIndietro = getMugenDefVectorIOrDefault(&gOpzioni.mScript, "option info", "cancel.snd", Vector3DI(100, 2, 0));
	loadScriptBackground(&gOpzioni.mScript, &gOpzioni.mSprites, &gOpzioni.mAnimations, "optionbgdef", "optionbg", gOpzioni.mLocalCoord);
	unloadMugenDefScript(&gOpzioni.mScript);

	gOpzioni.mBianco = getEmptyWhiteTexture();
	addMugenFont(CARATTERE, "f-6x9.def");
	const float scala = getScreenSize().x / float(gOpzioni.mLocalCoord.x);
	const auto posizione = Vector3D(gOpzioni.mTitoloPosizione.x * scala, gOpzioni.mTitoloPosizione.y * scala, 50);
	gOpzioni.mTitolo = addMugenTextMugenStyle("", posizione, gOpzioni.mTitoloFont);
	setMugenTextScale(gOpzioni.mTitolo, scala);
	setMugenTextPosition(gOpzioni.mTitolo, posizione);
	gOpzioni.mTitoloPiccolo = scrivi("", 480, 12, MUGEN_TEXT_ALIGNMENT_CENTER, BIANCO, 50);

	gOpzioni.mVoci.clear();
	gOpzioni.mTestiFissi.clear();
	gOpzioni.mAvviso.clear();
	gOpzioni.mTempo = 0;
	gOpzioni.mSalva = gOpzioni.mVolumeCambiato = gOpzioni.mCambiaLingua = false;
	gOpzioni.mPagina = PAGINA_GENERALE;
	apri(PAGINA_GENERALE);
}

static void unloadOptionsScreen() {
	annullaAttesaTasto();
	removeMugenFont(CARATTERE);
	setWrapperAbortEnabled(true);
}

static void indietro() {
	suona(gOpzioni.mSuonoIndietro);
	if (gOpzioni.mPagina == PAGINA_GENERALE) setNewScreen(getDreamTitleScreen());
	else apri(gOpzioni.mPagina == PAGINA_TASTI ? PAGINA_COMANDI : PAGINA_GENERALE);
}

static void scorri(int tColonna, int d) {
	auto& s = gOpzioni.mSelezione[tColonna];
	const int n = int(gOpzioni.mVoci.size());
	for (int i = s;;) {
		i = (i + d + n) % n;
		if (gOpzioni.mVoci[i].mColonna == tColonna && gOpzioni.mVoci[i].mScelta) { s = i; break; }
	}
	suona(gOpzioni.mSuonoMuovi);
}

static void passaColonna() {
	const int da = gOpzioni.mSelezione[0] >= 0 ? 0 : 1;
	const int riga = gOpzioni.mVoci[gOpzioni.mSelezione[da]].mRiga;
	int migliore = -1;
	for (size_t i = 0; i < gOpzioni.mVoci.size(); i++) if (gOpzioni.mVoci[i].mColonna != da && gOpzioni.mVoci[i].mRiga <= riga) migliore = int(i);
	gOpzioni.mSelezione[1 - da] = migliore;
	gOpzioni.mSelezione[da] = -1;
	suona(gOpzioni.mSuonoMuovi);
}

// Assegnazione dei tasti, uno dopo l'altro; vero finche' e' in corso.
static bool aggiornaAssegnazione() {
	if (gOpzioni.mTastoGiocatore < 0) return false;
	const int g = gOpzioni.mTastoGiocatore;
	if (gOpzioni.mAspettaRilascio) { gOpzioni.mAspettaRilascio = false; aspettaTasto(g, AZIONE_DELLA_RIGA[gOpzioni.mTastoAzione]); }
	for (size_t i = 0; i < gOpzioni.mVoci.size(); i++) if (gOpzioni.mVoci[i].mColonna == g && gOpzioni.mVoci[i].mRiga == gOpzioni.mTastoAzione + 2) {
		gOpzioni.mSelezione[g] = int(i);
		gOpzioni.mSelezione[1 - g] = -1;
	}
	if (!aspettaTastoInCorso()) {
		suona(gOpzioni.mSuonoMuovi);
		if (++gOpzioni.mTastoAzione > gOpzioni.mTastoFine) gOpzioni.mTastoGiocatore = -1;
		else gOpzioni.mAspettaRilascio = true;
	}
	aggiornaTesti();
	return true;
}

static void updateOptionsScreen() {
	gOpzioni.mTempo++;
	if (gOpzioni.mCambiaLingua) {
		gOpzioni.mCambiaLingua = false;
		const int voce = gOpzioni.mSelezione[0];
		apri(PAGINA_GENERALE);
		gOpzioni.mSelezione[0] = voce;
		aggiornaTesti();
	}
	const bool conferma = hasPressedAFlank() || hasPressedStartFlank();
	const bool annulla = hasPressedBFlank() || hasPressedAbortFlank();
	if (!gOpzioni.mAvviso.empty()) { // l'avviso si chiude con un tasto
		if (conferma || annulla) { removeMugenText(gOpzioni.mTestoAvviso); gOpzioni.mAvviso.clear(); }
		return;
	}
	if (aggiornaAssegnazione()) return;
	if (annulla) { indietro(); return; }

	const auto pagina = gOpzioni.mPagina;
	if (pagina == PAGINA_GENERALE && premutoTastoFunzione(1)) { suona(gOpzioni.mSuonoConferma); apri(PAGINA_COMANDI); return; }
	if (pagina == PAGINA_GENERALE && premutoTastoFunzione(2)) { suona(gOpzioni.mSuonoConferma); apri(PAGINA_SQUADRE); return; }
	if (pagina == PAGINA_COMANDI && premutoTastoFunzione(1)) { suona(gOpzioni.mSuonoConferma); apri(PAGINA_TASTI); return; }
	if (pagina == PAGINA_TASTI) for (int g = 0; g < 2; g++) {
		if (premutoTastoFunzione(1 + g)) { iniziaTasto(g, 0, 10); return; }
		if (premutoTastoFunzione(3 + g)) { tastiPredefiniti(g); suona(gOpzioni.mSuonoConferma); }
	}

	// nella pagina dei comandi ogni giocatore muove la sua barra; nelle altre chiunque muove l'unica che c'e'
	for (int g = 0; g < 2; g++) {
		int colonna = g;
		if (pagina != PAGINA_COMANDI) colonna = gOpzioni.mSelezione[0] >= 0 ? 0 : 1;
		if (hasPressedUpFlankSingle(g)) scorri(colonna, -1);
		else if (hasPressedDownFlankSingle(g)) scorri(colonna, 1);

		const int verso = hasPressedRightSingle(g) ? 1 : hasPressedLeftSingle(g) ? -1 : 0;
		const bool appena = hasPressedRightFlankSingle(g) || hasPressedLeftFlankSingle(g);
		auto& voce = gOpzioni.mVoci[gOpzioni.mSelezione[colonna]];
		if (pagina == PAGINA_TASTI) { if (appena) passaColonna(); }
		else if (verso && voce.mCambia) {
			gOpzioni.mTenuto = appena ? 0 : gOpzioni.mTenuto + 1;
			if (appena || (gOpzioni.mTenuto > 20 && gOpzioni.mTenuto % 3 == 0)) { voce.mCambia(verso); if (appena) suona(gOpzioni.mSuonoMuovi); }
		}
		if (hasPressedAFlankSingle(g) || hasPressedStartFlankSingle(g)) {
			const auto azione = gOpzioni.mVoci[gOpzioni.mSelezione[colonna]].mConferma; // copia: l'azione puo' cambiare pagina
			if (azione) { suona(gOpzioni.mSuonoConferma); azione(); break; }
		}
	}
	aggiornaTesti();
}

static void rettangolo(float x0, float y0, float x1, float y1, float z) {
	const auto p = Vector3D(unita(x0), unitaY(y0), z);
	const auto& t = gOpzioni.mBianco.mTextureSize;
	scaleDrawing3D(Vector3D(unita(x1 - x0) / t.x, unitaY(y1 - y0) / t.y, 1), p);
	drawSprite(gOpzioni.mBianco, p, makeRectangle(0, 0, t.x - 1, t.y - 1));
	setDrawingParametersToIdentity();
}

static void drawOptionsScreen() {
	// riquadro: toglie 132 di rosso, 98 di verde e 66 di blu, con gli angoli smussati
	const auto* r = gOpzioni.mRiquadro;
	const auto scurisci = [](float x0, float y0, float x1, float y1) {
		setDrawingBaseColorAdvanced(132 / 255.f, 98 / 255.f, 66 / 255.f);
		setDrawingBlendType(BLEND_TYPE_SUBTRACTION);
		rettangolo(x0, y0, x1, y1, 40);
	};
	scurisci(r[0] + 2, r[1], r[2] - 2, r[1] + 1);
	scurisci(r[0] + 1, r[1] + 1, r[2] - 1, r[1] + 2);
	scurisci(r[0], r[1] + 2, r[2], r[3] - 2);
	scurisci(r[0] + 1, r[3] - 2, r[2] - 1, r[3] - 1);
	scurisci(r[0] + 2, r[3] - 1, r[2] - 2, r[3]);

	// barra della voce scelta: aggiunge luce, con un ciclo di 32 fotogrammi
	const int fase = gOpzioni.mTempo % 32;
	const float luce = (35 + (fase < 16 ? fase : 31 - fase) * 4) / 255.f;
	for (int g = 0; g < 2; g++) if (gOpzioni.mSelezione[g] >= 0) {
		const auto& c = gOpzioni.mColonne[g];
		const float alto = altoRiga(gOpzioni.mVoci[gOpzioni.mSelezione[g]].mRiga) - 2;
		setDrawingBaseColorAdvanced(luce, luce, luce);
		setDrawingBlendType(BLEND_TYPE_ADDITION);
		rettangolo(c.mBarraSinistra, alto, c.mBarraDestra, alto + 11, 42);
	}

	if (!gOpzioni.mAvviso.empty()) {
		setDrawingBaseColorAdvanced(57 / 255.f, 56 / 255.f, 99 / 255.f);
		rettangolo(383, 122, 578, 152, 60);
		setDrawingBaseColorAdvanced(82 / 255.f, 85 / 255.f, 140 / 255.f);
		rettangolo(384, 123, 577, 151, 61);
	}
}

static Screen gOptionsScreen;

void startOptionsScreen()
{
	gOptionsScreen = makeScreen(loadOptionsScreen, updateOptionsScreen, drawOptionsScreen, unloadOptionsScreen);
	setNewScreen(&gOptionsScreen);
}
