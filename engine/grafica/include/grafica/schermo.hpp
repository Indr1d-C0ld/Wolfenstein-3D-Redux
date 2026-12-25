#pragma once
#include <cstdint>

namespace officina {

// Come la tela arriva sullo schermo. I colori si ritoccano sulla palette: la tela resta a 256 colori
struct Schermo {
    bool intero = false, sincrono = true;
    int monitor = 0;                                // 0: quello su cui sta la finestra; poi 1, 2, 3...
    int grandezza = 0;                              // della finestra: 0 la più grande che ci sta, poi 1, 2, 3, 4 volte la tela
    enum { mantieni, stira, interi };
    int riempi = mantieni;                          // tutto lo schermo a 16:9; tutto lo schermo e basta; solo multipli esatti
    enum { uniformi, netti, morbidi };
    int pixel = uniformi;                           // tutti larghi uguali, coi bordi appena sfumati se il multiplo non è esatto; il più vicino; sfocati
    int righe = 0;                                  // da 0 a 3: le righe scure del tubo catodico
    int limite = 0;                                 // immagini al secondo; 0 nessuno
    int luce = 100, contrasto = 100, colore = 100, gamma = 100;
    bool operator==(const Schermo&) const = default;
};
struct Riquadro { float x = 0, y = 0, w = 0, h = 0; };
Riquadro riquadro(int riempi, int w, int h);        // dove va la tela in uno schermo di w per h punti
std::uint32_t ritocca(std::uint32_t argb, const Schermo& s);

}  // namespace officina
