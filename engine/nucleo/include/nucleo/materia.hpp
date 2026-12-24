#pragma once
// Di che cosa sono fatte le cose: decide schegge, polvere, segno e suono di un colpo, e quanto un arredo resiste.
#include <cstdint>
#include <string>

#include "nucleo/mappa.hpp"

namespace officina {

enum class Materia : std::uint8_t { pietra, mattone, intonaco, legno, ferro, vetro, stoffa, coccio, foglia, terra, osso, acqua, vino, vapore, fuso, carne, QUANTE };
const char* nome(Materia m);
Materia materia(Sup s);

// Un arredo che un colpo può incontrare. regge: danno che lo rompe, 0 se non si rompe mai. passa: quanto resta del colpo dall'altra parte
struct Fibra {
    const char* nome;
    Materia che;
    int regge;
    float basso, alto, largo, passa;
    bool lume;                                              // rompendosi spegne la sua luce
    const char* dentro;                                     // che cosa a volte ne esce
};
const Fibra* fibra(const std::string& arredo);

// Un colpo arrivato: chi disegna ne fa lo sbuffo giusto. verso è dove salta il materiale
struct Urto { Punto p, verso; Materia che; float forza; std::uint32_t seme; };

// Qualcosa che continua a uscire da un foro: vapore da un tubo, vino da una botte, scintille da un quadro
struct Getto { Punto p, verso; Materia che; int vita; };

}  // namespace officina
