#pragma once
// Nei filmati le frasi sono disegnate dentro le immagini. Mentre un filmato si carica, qui si cancella
// la frase vecchia e si riscrive al suo posto quella nella lingua scelta: tempi e animazioni non cambiano.
#include <string>

void iniziaStorieTradotte(const std::string& tFileDef, const std::string& tFileImmagini);
void finisciStorieTradotte();
