// Dove si mette un incarico: a mappa finita, con un flusso di caso suo, così tutto il resto resta dov'era.
#include <algorithm>
#include <cmath>

#include "livello.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr float VERSO[] = {0, 180, 90, 270};
// Le sale in cui uno se lo aspetta, dalla più adatta
std::vector<Ruolo> adatte(Incarico i) {
    switch (i) {
        case Incarico::radio: return {Ruolo::cabina, Ruolo::studio, Ruolo::caserma, Ruolo::armeria};
        case Incarico::carte: return {Ruolo::studio, Ruolo::tesoreria, Ruolo::cabina, Ruolo::infermeria};
        case Incarico::deposito: return {Ruolo::armeria, Ruolo::magazzino, Ruolo::caldaia, Ruolo::caserma};
        case Incarico::prigioniero: return {Ruolo::celle, Ruolo::cripta, Ruolo::magazzino, Ruolo::infermeria};
        case Incarico::centrale: return {Ruolo::caldaia, Ruolo::magazzino, Ruolo::cabina, Ruolo::laboratorio};
        case Incarico::colture: return {Ruolo::laboratorio, Ruolo::infermeria, Ruolo::cripta, Ruolo::cucina};
        default: return {};
    }
}
bool di_troppo(const std::string& t) { return t == "botte" || t == "fusto" || t == "giara" || t == "vaso" || t == "alberello" || t == "spighe" || t == "lavabo" || t == "stendardo" || t == "barile"; }
}  // namespace

bool Livello::incarico() {
    const Incarico che = rich_.incarico;
    if (che == Incarico::nessuno) return true;
    Dado d = flusso(16);
    if (che == Incarico::dispaccio) {
        // un ufficiale qualunque, meglio se lontano dall'ingresso; se non ce ne sono, un uomo viene promosso
        std::vector<std::size_t> buoni, altri;
        for (std::size_t k = 0; k < mappa.posti.size(); ++k) {
            const Posto& p = mappa.posti[k];
            if (p.rinforzo || !p.chi.empty() || p.dorme || officina::capo(p.tipo) || p.tipo == Tipo::cane || p.tipo == Tipo::mutante) continue;
            const int n = di(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
            if (p.tipo == Tipo::ufficiale && (n < 0 || nodi_[static_cast<std::size_t>(n)].zona > 0)) buoni.push_back(k);
            altri.push_back(k);
        }
        if (buoni.empty()) for (std::size_t k : altri) if (mappa.posti[k].tipo == Tipo::ufficiale) buoni.push_back(k);
        if (buoni.empty()) buoni = altri;
        if (buoni.empty()) return no("nessuno a cui affidare il dispaccio");
        Posto& p = mappa.posti[d.uno_di(buoni)];
        p.tipo = Tipo::ufficiale, p.addosso.emplace_back("dispaccio");
        return true;
    }
    const auto passi = passi_da_partenza();
    const std::vector<Ruolo> mestieri = adatte(che);
    std::vector<Punto> fatti;
    // quanto una sala va bene: il mestiere, un poco di caso, lontano dall'ingresso e da ciò che è già stato messo
    auto sale = [&](const std::vector<Ruolo>& r, float sparsi) {
        std::vector<std::pair<float, int>> v;
        for (std::size_t i = 0; i < nodi_.size(); ++i) {
            const Nodo& n = nodi_[i];
            if (n.corridoio || n.segreto || static_cast<int>(i) == inizio_ || static_cast<int>(i) == fine_ || n.ruolo == Ruolo::arena || n.ruolo == Ruolo::montacarichi) continue;
            const float mx = static_cast<float>(n.r.x) + 0.5f * static_cast<float>(n.r.w), my = static_cast<float>(n.r.y) + 0.5f * static_cast<float>(n.r.h);
            const int da = passi[static_cast<std::size_t>(static_cast<int>(my) * w_ + static_cast<int>(mx))];
            const auto q = std::find(r.begin(), r.end(), n.ruolo) - r.begin();
            float voto = d.fra(0, 1.6f) + (q < static_cast<std::ptrdiff_t>(r.size()) ? 4.0f - 0.7f * static_cast<float>(q) : 0.0f) + (n.zona > 0 ? 0.8f : 0.0f) + 0.01f * static_cast<float>(std::clamp(da, 0, 80));
            for (const Punto& p : fatti) if (const float l = conti::ipotenusa(p.x - mx, p.y - my); l < 14.0f) voto -= sparsi * (14.0f - l) / 14.0f;
            v.emplace_back(voto, static_cast<int>(i));
        }
        std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        return v;
    };
    // contro un muro; se non c'è più posto si toglie di mezzo una botte o un vaso
    auto metti = [&](const std::string& cosa, int i) {
        if (al_muro(cosa, i, d)) return true;
        for (std::size_t k = 0; k < mappa.oggetti.size(); ++k) {
            const Oggetto o = mappa.oggetti[k];
            const int x = static_cast<int>(o.p.x), y = static_cast<int>(o.p.y);
            if (!di_troppo(o.tipo) || !dentro(x, y) || di(x, y) != i) continue;
            const int f = verso_muro(x, y);
            if (f < 0) continue;
            const Stato era = stato(x, y);
            mappa.oggetti.erase(mappa.oggetti.begin() + static_cast<std::ptrdiff_t>(k));
            stato(x, y) = libera;
            const float s = std::max(0.0f, 0.5f - ingombro(cosa) - 0.03f);
            if (posa(cosa, x, y, VERSO[f], static_cast<float>(DX[f]) * s, static_cast<float>(DY[f]) * s)) return true;
            stato(x, y) = era, mappa.oggetti.insert(mappa.oggetti.begin() + static_cast<std::ptrdiff_t>(k), o);
        }
        return false;
    };
    const Mansione& m = mansione(che);
    const int quanti_ne = m.quanti > 1 && rich_.grandezza == 1 ? m.quanti - 1 : m.quanti;
    for (int k = 0; k < quanti_ne; ++k) {
        bool messo = false;
        for (const auto& [voto, i] : sale(mestieri, che == Incarico::colture ? 2.5f : 6.0f))
            if (metti(m.oggetto, i)) { fatti.push_back(mappa.oggetti.back().p), messo = true; break; }
        if (!messo) return no("nessun posto per l'incarico");
    }
    if (che == Incarico::deposito) {                        // la carica sta da un'altra parte: qualcuno l'ha lasciata in giro
        bool messa = false;
        for (const auto& [voto, i] : sale({Ruolo::magazzino, Ruolo::armeria, Ruolo::cabina, Ruolo::caldaia, Ruolo::caserma}, 7.0f))
            if (a_terra("carica", i, d)) { messa = true; break; }
        if (!messa) return no("nessun posto per la carica");
    }
    if (che == Incarico::carte) {                           // la combinazione ce l'ha in tasca chi comanda una squadra
        std::vector<std::size_t> capi;
        for (std::size_t k = 0; k < mappa.posti.size(); ++k) if (const Posto& p = mappa.posti[k]; p.tipo == Tipo::ufficiale && !p.rinforzo) capi.push_back(k);
        if (!capi.empty()) mappa.posti[d.uno_di(capi)].addosso.emplace_back("combinazione");
    }
    return true;
}

}  // namespace officina
