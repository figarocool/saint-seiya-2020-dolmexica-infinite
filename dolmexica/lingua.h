#pragma once
// Lingua di nomi e scritte. Di partenza e' quella del computer o della console; il giocatore puo' cambiarla nelle Opzioni.
#include <string>

enum Lingua { LINGUA_ITALIANO, LINGUA_INGLESE, LINGUA_SPAGNOLO, LINGUA_ORIGINALE };

void impostaSceltaLingua(int tScelta);	// -1 = automatica
int getSceltaLingua();
bool salvaSceltaLingua();
Lingua getLingua();
std::string getNomeSceltaLingua();		// per la voce nelle Opzioni

std::string traduci(const std::string& tInglese);								// scritte dei menu; se non e' in tabella torna uguale
std::string traduciNome(const std::string& tPercorsoDef, const std::string& tOriginale);	// personaggi e livelli, riconosciuti dal loro file .def
void attivaTraduzioneTesti();	// da chiamare una volta all'avvio
