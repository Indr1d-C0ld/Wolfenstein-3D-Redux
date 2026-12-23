#pragma once
// Dal seme a una mappa intera: pianta, missione con serrature, sale con un mestiere, arredi, luci, presidio.
// Quello che esce è una Mappa come quelle scritte a mano: motore, banco e prove non sanno la differenza.
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mappa.hpp"

namespace officina {

enum class Quartiere : std::uint8_t { castello, bunker, officine, QUANTI };
const char* nome(Quartiere q);

struct Richiesta {
    std::uint32_t seme = 1;
    int grandezza = 2;                                      // 1 piccola, 2 media, 3 grande
    int quartiere = -1;                                     // -1: lo sceglie il seme
};

// Il controllo legge soltanto la mappa finita, mai i dati interni di chi l'ha disegnata
struct Rapporto {
    std::vector<std::string> difetti;                       // vuoto se la mappa si può giocare e rispetta le regole
    int sale = 0, celle = 0, oggetti = 0, tipi = 0, ruoli = 0, famiglie = 0, anelli = 0, serrature = 0, nemici = 0, percorso = 0, vuoto = 0, segreti = 0, tesori = 0, munizioni = 0, casse = 0, scelte = 0;         // scelte: casse raggiungibili senza trovare i segreti
    float densita = 0;                                      // celle per oggetto nella sala più spoglia
    bool buona() const { return difetti.empty(); }
};
Rapporto collauda(const Mappa& m, int grandezza = 2);

// Prova finché il controllo non è soddisfatto; `tentativi` dice quante volte. Lancia se non ci riesce
Mappa genera(const Richiesta& r, int* tentativi = nullptr, std::vector<std::string>* scarti = nullptr);

}  // namespace officina
