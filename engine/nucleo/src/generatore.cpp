// Si disegna, si collauda, e se qualcosa non va si ridisegna: lo stesso seme dà sempre la stessa mappa.
#include <stdexcept>

#include "livello.hpp"

namespace officina {

const char* nome(Indole c) {
    constexpr const char* n[] = {"guarnigione", "arsenale", "corsia", "caveau", "buio", "comando"};
    return n[static_cast<std::size_t>(c)];
}

Mappa genera(const Richiesta& r, int* tentativi, std::vector<std::string>* scarti) {
    const int MASSIMO = r.carattere == Indole::comando ? 2000 : 200;      // un'arena non sta in ogni pianta
    for (int k = 0; k < MASSIMO; ++k) {
        if (tentativi) *tentativi = k + 1;
        Livello l(r, k);
        if (!l.costruisci()) {
            if (scarti) scarti->push_back(l.perche);
            continue;
        }
        // chi ha cambiato le dosi vuole proprio quelle: basta che la mappa si possa finire
        const Rapporto q = r.dosi == Dosi{} ? collauda(l.mappa, r.grandezza) : esamina(l.mappa);
        if (q.buona()) return std::move(l.mappa);
        if (scarti) scarti->insert(scarti->end(), q.difetti.begin(), q.difetti.end());
    }
    throw std::runtime_error("nessuna mappa valida per il seme " + std::to_string(r.seme));
}

}  // namespace officina
