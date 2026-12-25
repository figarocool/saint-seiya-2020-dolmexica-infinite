#pragma once
// Tasti riassegnabili dalla schermata Opzioni, uguali per PC (tastiera) e Vita (pulsanti).
// Azioni nell'ordine di ControllerButtonPrism: a b x y z c sinistra destra su giu start.
#include <string>

namespace prism {
	const int AZIONI_TASTI = 11;
	std::string nomeTasto(int tGiocatore, int tAzione);
	int codiceTasto(int tGiocatore, int tAzione);
	void impostaCodiceTasto(int tGiocatore, int tAzione, int tCodice);
	void tastiPredefiniti(int tGiocatore);
	// Il prossimo tasto premuto viene assegnato all'azione; aspettaTastoInCorso() torna falso quando e' fatto.
	void aspettaTasto(int tGiocatore, int tAzione);
	bool aspettaTastoInCorso();
	void annullaAttesaTasto();
	// Tasti F1...F4, appena premuti (solo PC)
	bool premutoTastoFunzione(int tNumero);
	// Joystick usato o no, per giocatore (solo PC)
	bool joystickAttivo(int tGiocatore);
	void impostaJoystickAttivo(int tGiocatore, bool tAttivo);
	// Ci sono i comandi per un secondo giocatore? Sul PC sempre (tastiera), sulla Vita solo con un controller collegato.
	bool secondoGiocatorePresente();
	// Se il secondo manca, i pulsanti del primo valgono anche per lui (scelta dei personaggi). Parte quando il primo ha lasciato tutti i pulsanti.
	void secondoUsaPrimo(bool tAttivo);
}
