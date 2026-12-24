#pragma once
// Il carattere di chi sta di guardia. Dal seme nasce una tempra, e dalla tempra sette doti: ognuna resta dentro il recinto
// della classe, e il grado del presidio la spinge verso l'alto. Con tutte le doti a metà si hanno le regole comuni a tutti.
// Qui sta anche ciò che il presidio capisce di chi gioca: come si comporta adesso, e che fama si è fatto durante la notte.
#include <array>
#include <cstdint>
#include <string>

#include "nucleo/caso.hpp"
#include "nucleo/mappa.hpp"

namespace officina {

enum class Tempra : std::uint8_t { spavaldo, cauto, ligio, nervoso, cacciatore, vendicativo, freddo, svogliato, QUANTE };

struct Animo {
    float coraggio = 0.5f;                                  // quanto fuoco regge prima di ripararsi, e quando scappa
    float furia = 0.5f;                                     // quanto cerca il contatto
    float prudenza = 0.5f;                                  // quanto usa i ripari e la distanza
    float disciplina = 0.5f;                                // quanto segue gli ordini, e quanto pesa restare senza
    float acume = 0.5f;                                     // quanto capisce di come giochi, e che cosa ne fa
    float occhio = 0.5f;                                    // quanto in fretta si accorge
    float mano = 0.5f;                                      // quanto tira dritto
    static constexpr int DOTI = 7;
    float& dote(int k) { float* v[] = {&coraggio, &furia, &prudenza, &disciplina, &acume, &occhio, &mano}; return *v[k]; }
    float dote(int k) const { return const_cast<Animo*>(this)->dote(k); }
};

struct Recinto { std::array<float, Animo::DOTI> da, a; };   // i limiti di una classe, dote per dote
const Recinto& recinto(Tipo t);
Tempra tempra(Tipo t, Caso& c);
Animo animo(Tipo t, Tempra q, int grado, Caso& c);
std::string cognome(Tipo t, std::uint32_t quale);           // un soldato, un cane, un soggetto numerato

struct Ritratto { const char *nome, *testo; };
Ritratto descrivi(Tipo t, Tempra q);                        // che cosa si capisce guardandolo per un momento

// Come gioca chi gioca, da 0 a 1 per ogni abitudine
struct Condotta {
    float appostato = 0;                                    // resta dietro lo stesso angolo
    float irruento = 0;                                     // corre addosso
    float silenzioso = 0;                                   // lascia caduti e nessun rumore
    float lontano = 0;                                      // colpisce da distante
    float granate = 0;
    static constexpr int ABITUDINI = 5;
    float& voce(int k) { float* v[] = {&appostato, &irruento, &silenzioso, &lontano, &granate}; return *v[k]; }
    float voce(int k) const { return const_cast<Condotta*>(this)->voce(k); }
};
std::string dicono(const Condotta& c);                      // la voce che gira nel presidio; vuota se non c'è niente da dire

}  // namespace officina
