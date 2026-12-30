#pragma once
// La vita del complesso: ciò che fa un soldato quando nessuno lo disturba. Mangia dove c'è una tavola, dorme dove c'è una
// branda, si scalda alla stufa, fuma contro un muro, parla con un compagno, ripara, scrive, e poi torna di guardia. Decide
// lui: ha fame, sonno, freddo, voglia di compagnia, e un carattere che le pesa. Chi è occupato vede e sente meno.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mappa.hpp"
#include "nucleo/voci.hpp"

namespace officina {

enum class Faccenda : std::uint8_t { nessuna, siede, mangia, beve, dorme, scalda, fuma, parla, lava, scrive, ripara, riaccende, ispeziona, cambio, QUANTE };
const char* nome(Faccenda f);                               // come si legge accanto al suo nome: «mangia», «dorme»

// Quanto vede e sente chi è occupato, rispetto a chi è di guardia; `lento`: i tic che gli servono per lasciare tutto
struct Sensi { float vista, angolo, udito; int lento; };
const Sensi& sensi(Faccenda f);

// La giornata di uno
struct Turno {
    enum Bisogno { fame, sonno, freddo, vizio, compagnia, dovere, BISOGNI };
    bool attivo = false;                                    // mutanti e comandanti non ne hanno uno
    Faccenda fa = Faccenda::nessuna, va = Faccenda::nessuna;        // che cosa fa; che cosa va a fare
    int cosa = -1, con = -1;                                // l'arredo; il compagno
    Punto posto, accesso, guardia;                          // dove si mette, da dove ci arriva, il suo posto di guardia
    float verso = 0, guardia_ang = 0;
    int tempo = 0, resta = 0, prove = 0;                    // tic di questa faccenda, quanti ne dura; volte che la strada era chiusa
    int servizio = 0;                                       // tic di guardia prima della prossima pausa
    int alza = 0;                                           // tic che gli servono ancora per alzarsi
    Faccenda da = Faccenda::nessuna;                        // e da che cosa si sta alzando
    int saluta = 0, giri = 0;                               // tic di saluto; giri di ronda fatti dall'ultimo cambio
    bool scocciato = false;                                 // gli hanno già spento la lampada una volta
    std::array<float, BISOGNI> bisogno{};
    bool seduto() const { return fa == Faccenda::siede || fa == Faccenda::mangia || fa == Faccenda::scrive; }
};

// Due che parlano. Finché nessuno ascolta è un brusio; quando chi gioca arriva a portata d'orecchio comincia un dialogo vero
struct Colloquio {
    int a = -1, b = -1;                                     // chi comincia e chi risponde; b manca a chi parla da solo
    int quale = -1;                                         // nel copione; -1: brusio
    std::vector<Dialogo::Riga> righe;                       // con i nomi al loro posto
    int riga = 0, tempo = 0;                                // quale si sta dicendo, e da quanti tic
    int sentite = 0;                                        // righe arrivate all'orecchio di chi gioca
    bool rivelata = false;                                  // e fra quelle c'era la notizia
    int dato = -1;                                          // chi o che cosa riguarda
    Punto dove;
    bool finito = false;
    int di_chi() const { return !righe.empty() && righe[static_cast<std::size_t>(riga)].altro ? b : a; }
};
// Ciò che si è saputo ascoltando: sta sulla pianta finché serve
struct Nota {
    Argomento di = Argomento::chiave;
    int dato = -1;                                          // chi, o quale cosa, o quale cella
    Punto p;
    bool usata = false;                                     // chi gioca ci è arrivato
};

}  // namespace officina
