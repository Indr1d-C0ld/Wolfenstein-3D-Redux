// Si disegna, si collauda, e se qualcosa non va si ridisegna: lo stesso seme dà sempre la stessa mappa.
#include <stdexcept>

#include "livello.hpp"

namespace officina {

Mappa genera(const Richiesta& r, int* tentativi, std::vector<std::string>* scarti) {
    constexpr int MASSIMO = 200;
    for (int k = 0; k < MASSIMO; ++k) {
        if (tentativi) *tentativi = k + 1;
        Livello l(r, k);
        if (!l.costruisci()) {
            if (scarti) scarti->push_back(l.perche);
            continue;
        }
        const Rapporto q = collauda(l.mappa, r.grandezza);
        if (q.buona()) return std::move(l.mappa);
        if (scarti) scarti->insert(scarti->end(), q.difetti.begin(), q.difetti.end());
    }
    throw std::runtime_error("nessuna mappa valida per il seme " + std::to_string(r.seme));
}

}  // namespace officina
