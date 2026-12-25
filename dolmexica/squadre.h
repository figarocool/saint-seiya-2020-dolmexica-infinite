#pragma once

#include <string>
#include <vector>

// Squadre di MUGEN. In campo ci sono fino a quattro posti: 0 e 1 sono i capisquadra dei due lati,
// 2 e 3 i loro compagni quando si combatte in coppia. Il lato di un posto e' posto % 2 (e vale mRootID).
enum ModoSquadra { SQUADRA_SINGOLA, SQUADRA_COPPIA, SQUADRA_TURNI };

static const int POSTI_MASSIMI = 4;

void azzeraSquadre(); // tutti singoli
void impostaSquadra(int tLato, ModoSquadra tModo, const std::vector<std::string>& tMembri); // percorsi dei .def
void preparaCompagni(); // tavolozza, vita e guida dei compagni: dopo setGameMode... e prima della lotta
void impostaCooperativa(bool tAttiva); // il compagno del primo lato e' il secondo giocatore
bool isCooperativa();

ModoSquadra getModoSquadra(int tLato);
const std::vector<std::string>& getMembriSquadra(int tLato);
bool isGiocoASquadre();
int getTurno(int tLato); // chi sta combattendo in una squadra a turni

bool isPostoInCampo(int tPosto);
const std::vector<int>& getPostiInCampo();

int getVittorieNecessarie(int tLato);
int getVitaLato(int tLato);
bool isLatoSconfitto(int tLato);

// Squadre a turni: dopo ogni sconfitta la lotta si ricarica col prossimo della squadra.
bool preparaProssimoTurno(int tLatoSconfitto, int tProssimoRound); // falso se la squadra e' finita
bool isRipresaTurni();
int getRoundRipresa();
void riprendiTurni(); // rimette vittorie, vita ed energia dopo il ricaricamento
void iniziaLottaSquadre(); // nuova lotta: si riparte dal primo di ogni squadra
