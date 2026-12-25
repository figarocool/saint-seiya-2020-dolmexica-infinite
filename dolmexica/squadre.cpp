#include <prism/tasti.h>
#include "squadre.h"

#include <algorithm>

#include "playerdefinition.h"
#include "gamelogic.h"
#include "fightui.h"
#include "config.h"

using namespace std;

static struct {
	ModoSquadra mModo[2] = { SQUADRA_SINGOLA, SQUADRA_SINGOLA };
	vector<string> mMembri[2];
	int mTurno[2] = { 0, 0 };
	bool mCooperativa = false;
	vector<int> mPosti = { 0, 1 };

	bool mRipresa = false;
	int mRound;
	int mVittorie[2];
	int mVita;		// del lato che ha vinto
	int mEnergia[2];
	int mVincitore;
} gSquadre;

static void aggiornaPosti() {
	gSquadre.mPosti = { 0, 1 };
	for (int lato = 0; lato < 2; lato++) if (gSquadre.mModo[lato] == SQUADRA_COPPIA) gSquadre.mPosti.push_back(lato + 2);
}

void azzeraSquadre() {
	for (int lato = 0; lato < 2; lato++) {
		gSquadre.mModo[lato] = SQUADRA_SINGOLA;
		gSquadre.mMembri[lato].clear();
		gSquadre.mTurno[lato] = 0;
	}
	gSquadre.mCooperativa = gSquadre.mRipresa = false;
	aggiornaPosti();
}

void impostaSquadra(int tLato, ModoSquadra tModo, const vector<string>& tMembri) {
	if (tMembri.empty()) return;
	if (tMembri.size() < 2) tModo = SQUADRA_SINGOLA;
	gSquadre.mModo[tLato] = tModo;
	gSquadre.mMembri[tLato] = tMembri;
	gSquadre.mTurno[tLato] = 0;
	setPlayerDefinitionPath(tLato, tMembri[0].c_str());
	if (tModo == SQUADRA_COPPIA) setPlayerDefinitionPath(tLato + 2, tMembri[1].c_str());
	aggiornaPosti();
}

void preparaCompagni() {
	for (int posto = 2; posto < POSTI_MASSIMI; posto++) {
		if (!isPostoInCampo(posto)) continue;
		const auto lato = posto % 2;
		const auto capo = getRootPlayer(lato);
		setPlayerStartLifePercentage(posto, 1);
		if (posto == 2 && gSquadre.mCooperativa) setPlayerSecondo(posto);
		else setPlayerArtificial(posto, isPlayerHuman(capo) ? getDifficulty() : getPlayerAILevel(capo));

		// lo stesso personaggio due volte nella squadra: il compagno cambia colore
		const auto uguali = gSquadre.mMembri[lato][0] == gSquadre.mMembri[lato][1];
		setPlayerPreferredPalette(posto, uguali ? max(1, capo->mPreferredPalette) % 12 + 1 : 1);
	}
}

void impostaCooperativa(bool tAttiva) { gSquadre.mCooperativa = tAttiva; }
bool isCooperativa() { return gSquadre.mCooperativa; }

ModoSquadra getModoSquadra(int tLato) { return gSquadre.mModo[tLato]; }
const vector<string>& getMembriSquadra(int tLato) { return gSquadre.mMembri[tLato]; }
bool isGiocoASquadre() { return gSquadre.mModo[0] != SQUADRA_SINGOLA || gSquadre.mModo[1] != SQUADRA_SINGOLA; }
int getTurno(int tLato) { return gSquadre.mTurno[tLato]; }

bool isPostoInCampo(int tPosto) { return tPosto < 2 || (tPosto < POSTI_MASSIMI && gSquadre.mModo[tPosto - 2] == SQUADRA_COPPIA); }
const vector<int>& getPostiInCampo() { return gSquadre.mPosti; }

int getVittorieNecessarie(int tLato) {
	const auto altro = tLato ^ 1;
	return gSquadre.mModo[altro] == SQUADRA_TURNI ? int(gSquadre.mMembri[altro].size()) : getRoundsToWin();
}

int getVitaLato(int tLato) {
	int somma = 0;
	for (int posto : gSquadre.mPosti) if (posto % 2 == tLato) somma += getPlayerLife(getRootPlayer(posto));
	return somma;
}

bool isLatoSconfitto(int tLato) {
	const auto capo = getRootPlayer(tLato);
	if (gSquadre.mModo[tLato] != SQUADRA_COPPIA) return !isPlayerAlive(capo);
	if (!isPlayerAlive(capo) && isPlayerHuman(capo) && !gSquadre.mCooperativa && !getCompagnoContinua()) return true;
	return !isPlayerAlive(capo) && !isPlayerAlive(getRootPlayer(tLato + 2));
}

void iniziaLottaSquadre() {
	gSquadre.mRipresa = false;
	for (int lato = 0; lato < 2; lato++) {
		gSquadre.mTurno[lato] = 0;
		if (gSquadre.mModo[lato] == SQUADRA_TURNI) setPlayerDefinitionPath(lato, gSquadre.mMembri[lato][0].c_str());
	}
}

bool preparaProssimoTurno(int tLatoSconfitto, int tProssimoRound) {
	auto& turno = gSquadre.mTurno[tLatoSconfitto];
	if (gSquadre.mModo[tLatoSconfitto] != SQUADRA_TURNI || turno + 1 >= int(gSquadre.mMembri[tLatoSconfitto].size())) return false;
	turno++;
	setPlayerDefinitionPath(tLatoSconfitto, gSquadre.mMembri[tLatoSconfitto][turno].c_str());

	gSquadre.mRipresa = true;
	gSquadre.mRound = tProssimoRound;
	gSquadre.mVincitore = tLatoSconfitto ^ 1;
	gSquadre.mVita = getPlayerLife(getRootPlayer(gSquadre.mVincitore));
	for (int lato = 0; lato < 2; lato++) {
		gSquadre.mVittorie[lato] = getRootPlayer(lato)->mRoundsWon;
		gSquadre.mEnergia[lato] = getPlayerPower(getRootPlayer(lato));
	}
	return true;
}

bool isRipresaTurni() { return gSquadre.mRipresa; }
int getRoundRipresa() { return gSquadre.mRound; }

void riprendiTurni() {
	if (!gSquadre.mRipresa) return;
	gSquadre.mRipresa = false;
	for (int posto : gSquadre.mPosti) {
		const auto lato = posto % 2;
		const auto p = getRootPlayer(posto);
		p->mRoundsWon = gSquadre.mVittorie[lato];
		if (posto < 2) setPlayerPower(p, gSquadre.mEnergia[lato]);
		if (lato == gSquadre.mVincitore) p->mRoundsExisted = gSquadre.mRound - 1;
	}
	// chi ha vinto resta in campo; in coppia contro una squadra a turni la vita invece torna piena
	if (gSquadre.mModo[gSquadre.mVincitore] != SQUADRA_COPPIA) {
		const auto p = getRootPlayer(gSquadre.mVincitore);
		setPlayerLife(p, p, gSquadre.mVita);
	}
	for (int lato = 0; lato < 2; lato++) for (int i = 0; i < gSquadre.mVittorie[lato]; i++) addNormalWinIcon(lato, 0);
	allineaBarre();
}
