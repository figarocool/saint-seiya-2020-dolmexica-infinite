#pragma once
// Striscia in fondo al menu principale e riquadro informazioni (F1), come in MUGEN 1.1.
void loadInfoTitolo();
void unloadInfoTitolo();
// Vero se il riquadro e' aperto: il menu non deve rispondere ai comandi.
bool updateInfoTitolo();
void drawInfoTitolo();
// Di quanto e' spostata di lato una voce del menu mentre il riquadro e' aperto.
float getSpostamentoVoceMenu(int tVoce);
