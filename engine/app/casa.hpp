#pragma once
// I pannelli del Mulino: che cosa si può fare davanti a ogni cosa. Qui le scelte, senza finestra né disegno; il disegno sta in casa.cpp, dentro Scena.
#include <optional>
#include <string>
#include <vector>

#include "nucleo/carriera.hpp"
#include "nucleo/rifugio.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

struct Pannello {
    enum Che { nessuno, partenza, lavori, rastrelliera, banco, poligono, radio, dispensa, rientro };
    enum Tasto { su, giu, sx, dx, conferma, passa, getta, indietro };
    enum Esito { niente, scatto, fatto, speso, negato, parte, giorno, continua, tira, chiuso };
    enum Partenza { p_continua, p_parti, p_rigore, p_seme, p_giorno };

    Che che = nessuno;
    int voce = 0, riga = 0;                                 // nella colonna di sinistra, e in quella di destra
    bool destra = false, sicuro = false;                    // si sta scegliendo a destra; si è già chiesto conferma
    int prova = 0;                                          // l'ornamento che si sta guardando
    std::string detto;
    bool rifai = false;                                     // la pianta va ridisegnata uscendo
    int rigore = 0, seme = 0, oggi = 0;
    bool aperta = false, preziosa = false;                  // c'è una notte da continuare; e lasciarla costa qualcosa
    std::optional<Rientro> tornato;
    std::string resto;                                      // come sta la notte da continuare

    void apri(Che c, int quale = 0);
    Esito tasto(Tasto t, Carriera& c);
    std::vector<Partenza> partenze() const;
    int voci(const Carriera& c) const;                      // quante righe a sinistra
    int righe(const Carriera& c) const;                     // e a destra
};
std::vector<Arma> da_tiro(const Carriera& c);               // quelle di casa, poi le armi di serie
std::string data_scritta(int aaaammgg);

}  // namespace officina
