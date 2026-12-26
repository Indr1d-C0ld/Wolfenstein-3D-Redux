#pragma once
// La meccanica delle armi a tempo con ciò che si vede: ogni gesto suona quando la figura lo compie.
// I tempi sono frazioni della ricarica (o del ciclo dell'otturatore) e vengono dalle pose di strumenti/arma043.cpp e arsenale054.cpp.
#include <span>

#include "nucleo/mondo.hpp"

namespace officina {

struct Gesto { float quando; const char* suono; float forza = 1, tono = 1; };

inline std::span<const Gesto> gesti_ricarica(Modello m) {
    static constexpr Gesto PISTOLA[] = {{0.15f, "mec_sgancio", 0.8f, 1.12f}, {0.62f, "mec_innesto", 0.85f, 1.15f}, {0.79f, "mec_avanti", 0.9f, 1.12f}};
    static constexpr Gesto MITRA[] = {{0.12f, "mec_sgancio"}, {0.63f, "mec_innesto"}, {0.78f, "mec_indietro"}, {0.865f, "mec_avanti"}};
    static constexpr Gesto FUCILE[] = {{0.10f, "mec_alza"}, {0.16f, "mec_tira"}, {0.36f, "mec_lastrina"}, {0.48f, "mec_cartuccia"}, {0.57f, "mec_cartuccia", 1.0f, 0.93f}, {0.77f, "mec_spingi"}, {0.86f, "mec_abbassa"}};
    static constexpr Gesto ROTANTE[] = {{0.13f, "mec_sgancio", 1.0f, 0.78f}, {0.64f, "mec_innesto", 1.1f, 0.76f}, {0.86f, "mec_chiudi", 0.9f, 0.9f}};
    static constexpr Gesto DOPPIETTA[] = {{0.08f, "mec_apri"}, {0.50f, "mec_cartuccia", 1.0f, 0.82f}, {0.58f, "mec_cartuccia", 1.0f, 0.78f}, {0.80f, "mec_chiudi"}};
    static constexpr Gesto BALESTRA[] = {{0.18f, "mec_corda"}, {0.44f, "mec_noce"}, {0.68f, "mec_dardo"}};
    static constexpr Gesto SEGNALE[] = {{0.12f, "mec_apri", 0.8f, 1.15f}, {0.58f, "mec_cartuccia", 1.0f, 0.75f}, {0.79f, "mec_chiudi", 0.85f, 1.12f}, {0.90f, "mec_alza"}};
    static constexpr Gesto FIAMME[] = {{0.14f, "mec_apri", 1.0f, 0.85f}, {0.60f, "mec_innesto", 1.1f, 0.70f}, {0.78f, "mec_valvola"}};
    switch (m) {
        case Modello::pistola: return PISTOLA;
        case Modello::mitra: return MITRA;
        case Modello::fucile: return FUCILE;
        case Modello::rotante: return ROTANTE;
        case Modello::doppietta: return DOPPIETTA;
        case Modello::balestra: return BALESTRA;
        case Modello::segnalatore: return SEGNALE;
        case Modello::lanciafiamme: return FIAMME;
        default: return {};
    }
}
// Dopo ogni colpo del fucile: leva su, indietro, avanti, leva giù
inline std::span<const Gesto> gesti_otturatore() {
    static constexpr Gesto V[] = {{0.20f, "mec_alza", 0.8f}, {0.32f, "mec_tira", 0.8f}, {0.57f, "mec_spingi", 0.75f}, {0.72f, "mec_abbassa", 0.9f}};
    return V;
}

// Segue la mano di chi gioca e dice quali gesti sono appena avvenuti. Una ricarica interrotta tace da lì in poi
class Mani {
public:
    template <class F> void tic(const Giocatore& g, F&& suona) {
        const Modello m = g.arma().modello;
        if (m != prima_) ricarica_ = ciclo_ = -1, prima_ = m;
        if (g.ricarica > 0 && g.cambio == 0) {
            const float u = 1.0f - static_cast<float>(g.ricarica) / static_cast<float>(std::max(1, g.durata));
            if (u < ricarica_) ricarica_ = -1;              // ne è cominciata un'altra
            passa(gesti_ricarica(m), ricarica_, u, suona), ricarica_ = u;
        } else {
            if (ricarica_ > 0.7f && g.cambio == 0) passa(gesti_ricarica(m), ricarica_, 1.0f, suona);
            ricarica_ = -1;
        }
        const int cadenza = g.mia().cadenza;
        if (m == Modello::fucile && g.ricarica == 0 && g.cambio == 0 && g.da_sparo < cadenza && cadenza > 8) {
            const float u = static_cast<float>(g.da_sparo - 8) / static_cast<float>(cadenza - 8);
            if (u < ciclo_) ciclo_ = -1;
            passa(gesti_otturatore(), ciclo_, u, suona), ciclo_ = u;
        } else ciclo_ = -1;
    }

private:
    template <class F> static void passa(std::span<const Gesto> v, float da, float a, F& suona) { for (const Gesto& q : v) if (q.quando > da && q.quando <= a) suona(q); }
    Modello prima_ = Modello::niente;
    float ricarica_ = -1, ciclo_ = -1;
};

}  // namespace officina
