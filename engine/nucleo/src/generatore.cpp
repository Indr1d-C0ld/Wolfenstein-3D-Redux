// Si disegna, si collauda, e se qualcosa non va si ridisegna: lo stesso seme dà sempre la stessa mappa.
#include <stdexcept>

#include "livello.hpp"

namespace officina {

const char* nome(Indole c) {
    constexpr const char* n[] = {"guarnigione", "arsenale", "corsia", "caveau", "buio", "comando"};
    return n[static_cast<std::size_t>(c)];
}

namespace {
// Dove ci sarebbe una botte, a volte c'è una pila di cassette. Con un caso suo: il resto della mappa non cambia
void accatasta(Mappa& m, std::uint32_t seme) {
    Caso c(seme ^ 0x43415353u);
    const std::size_t erano = m.oggetti.size();
    for (std::size_t k = 0; k < erano; ++k) {
        const std::string t = m.oggetti[k].tipo;
        if ((t != "botte" && t != "fusto") || c.fino(5) > (t == "botte" ? 1 : 0)) continue;
        const Punto p = m.oggetti[k].p;
        bool stretto = false;                               // il muro è troppo vicino, o è una botte coricata su qualcosa
        for (const float dx : {-0.25f, 0.25f}) for (const float dy : {-0.25f, 0.25f}) stretto = stretto || m.at(static_cast<int>(p.x + dx), static_cast<int>(p.y + dy)).muro;
        if (stretto) continue;
        const float cima = m.at(static_cast<int>(p.x), static_cast<int>(p.y)).sopra(p.x, p.y);
        const int alta = 1 + c.fino(3);
        for (int i = 0; i < alta && p.z + 0.36f * static_cast<float>(i + 1) + 0.05f < cima; ++i) {
            const Oggetto o{"cassetta", {p.x + (i ? c.fra(-0.03f, 0.03f) : 0.0f), p.y + (i ? c.fra(-0.03f, 0.03f) : 0.0f), p.z + 0.36f * static_cast<float>(i)}, m.oggetti[k].ang + c.fra(-0.2f, 0.2f)};
            if (i) m.oggetti.push_back(o); else m.oggetti[k] = o;
        }
    }
}
}  // namespace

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
        if (q.buona()) {
            accatasta(l.mappa, r.seme);
            return std::move(l.mappa);
        }
        if (scarti) scarti->insert(scarti->end(), q.difetti.begin(), q.difetti.end());
    }
    throw std::runtime_error("nessuna mappa valida per il seme " + std::to_string(r.seme));
}

}  // namespace officina
