// Il generatore al servizio di chi disegna: riconosce sale e passaggi di una mappa già fatta e mette in una stanza ciò che
// saprebbe metterci in una sua. Valgono gli stessi attrezzi e le stesse regole: niente contro una porta, niente che chiuda un passaggio.
#include <map>
#include <queue>

#include "livello.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
}  // namespace

const std::vector<std::string>& mestieri() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> q;
        for (int k = 0; k < static_cast<int>(Ruolo::QUANTI); ++k) if (const auto r = static_cast<Ruolo>(k); r != Ruolo::arena) q.emplace_back(nome(r));
        return q;
    }();
    return v;
}

Livello::Livello(const Mappa& m, const Riempimento& r) : mappa(m), tentativo_(0), w_(m.larghezza()), h_(m.altezza()), pieno_(r) {
    rich_.seme = r.seme, rich_.grado = std::clamp(r.grado, 0, 6), rich_.dosi = r.dosi;
    rich_.grandezza = w_ * h_ < 1700 ? 1 : w_ * h_ < 2700 ? 2 : 3;
    q_ = static_cast<Quartiere>(std::clamp(r.quartiere, 0, static_cast<int>(Quartiere::QUANTI) - 1));
}

void Livello::riconosce() {
    nodi_.clear(), lati_.clear();
    di_.assign(static_cast<std::size_t>(w_ * h_), -1);
    auto aperta = [&](int x, int y) { return dentro(x, y) && !mappa.at(x, y).muro; };
    auto varco = [&](int x, int y) { const Cella& c = mappa.at(x, y); return !c.muro && (c.uso == Uso::porta || c.uso == Uso::saracinesca || c.uso == Uso::segreto); };
    // chi parte da una cella e la riempie finché trova porte o muri; una sala dichiarata non esce dal suo rettangolo
    auto riempie = [&](int x, int y, const Rett& entro) {
        const int i = static_cast<int>(nodi_.size());
        std::vector<Casella> v{{x, y}};
        di(x, y) = i;
        for (std::size_t k = 0; k < v.size(); ++k)
            for (int f = 0; f < 4; ++f)
                if (const int a = v[k].x + DX[f], b = v[k].y + DY[f]; aperta(a, b) && di(a, b) == -1 && !varco(a, b) && a >= entro.x && b >= entro.y && a < entro.x + entro.w && b < entro.y + entro.h) di(a, b) = i, v.push_back({a, b});
        Rett r{x, y, x, y};
        for (const Casella& c : v) r.x = std::min(r.x, c.x), r.y = std::min(r.y, c.y), r.w = std::max(r.w, c.x), r.h = std::max(r.h, c.y);
        r.w += 1 - r.x, r.h += 1 - r.y;
        Nodo n;
        n.r = r, n.c = mappa.at(x, y).c;
        nodi_.push_back(n);
        return static_cast<int>(v.size());
    };
    for (const Sala& s : mappa.sale)
        for (int y = s.y; y < s.y + s.h; ++y)
            for (int x = s.x; x < s.x + s.w; ++x)
                if (aperta(x, y) && di(x, y) == -1 && !varco(x, y)) {
                    riempie(x, y, {s.x, s.y, s.w, s.h});
                    Nodo& n = nodi_.back();
                    n.ruolo = Ruolo::QUANTI;
                    for (int k = 0; k < static_cast<int>(Ruolo::QUANTI); ++k) if (s.nome == nome(static_cast<Ruolo>(k))) n.ruolo = static_cast<Ruolo>(k);
                    n.corridoio = n.ruolo == Ruolo::corridoio;
                }
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x)
            if (aperta(x, y) && di(x, y) == -1 && !varco(x, y)) {
                if (riempie(x, y, {0, 0, w_, h_}) <= 3 && !mappa.sale.empty()) {        // un arco fra due sale: è un passaggio, non una stanza
                    const int i = static_cast<int>(nodi_.size()) - 1;
                    for (int& q : di_) if (q == i) q = -2;
                    nodi_.pop_back();
                    continue;
                }
                Nodo& n = nodi_.back();
                n.ruolo = Ruolo::QUANTI, n.corridoio = std::min(n.r.w, n.r.h) <= 3 && std::max(n.r.w, n.r.h) >= 7;
            }
    // i passaggi e ciò che uniscono
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x) {
            if (varco(x, y)) di(x, y) = -2;
            if (di(x, y) != -2) continue;
            for (const bool lx : {true, false}) {
                const int a = lx ? di(x - 1, y) : di(x, y - 1), b = lx ? di(x + 1, y) : di(x, y + 1);
                if (a < 0 || b < 0 || a == b) continue;
                Lato l;
                const Cella& c = mappa.at(x, y);
                l.a = a, l.b = b, l.lungo_x = lx, l.varco = {{x, y}}, l.serra = c.serra;
                l.tipo = c.uso == Uso::segreto ? Lato::segreto : c.uso == Uso::saracinesca ? Lato::cancello : c.uso == Uso::porta ? Lato::porta : Lato::arco;
                nodi_[static_cast<std::size_t>(a)].passaggi.push_back(static_cast<int>(lati_.size())), nodi_[static_cast<std::size_t>(b)].passaggi.push_back(static_cast<int>(lati_.size()));
                lati_.push_back(l);
                break;
            }
        }
    auto nodo_a = [&](const Punto& p) { return dentro(static_cast<int>(p.x), static_cast<int>(p.y)) ? di(static_cast<int>(p.x), static_cast<int>(p.y)) : -1; };
    inizio_ = nodo_a(mappa.partenza);
    // quante serrature si sono aperte per arrivarci
    std::vector<int> zona(nodi_.size(), 99);
    std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> coda;
    if (inizio_ >= 0) zona[static_cast<std::size_t>(inizio_)] = 0, coda.push({0, inizio_});
    while (!coda.empty()) {
        const auto [z, i] = coda.top();
        coda.pop();
        if (z > zona[static_cast<std::size_t>(i)]) continue;
        for (int e : nodi_[static_cast<std::size_t>(i)].passaggi) {
            const Lato& l = lati_[static_cast<std::size_t>(e)];
            const int v = l.altro(i), q = z + (l.serra != Serra::nessuna || l.tipo == Lato::cancello ? 1 : 0);
            if (l.tipo == Lato::segreto && zona[static_cast<std::size_t>(v)] > q) nodi_[static_cast<std::size_t>(v)].segreto = true;
            if (q < zona[static_cast<std::size_t>(v)]) zona[static_cast<std::size_t>(v)] = q, coda.push({q, v});
        }
    }
    serrature_ = 0;
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        nodi_[i].zona = zona[i] > 4 ? 1 : zona[i], serrature_ = std::max(serrature_, nodi_[i].zona);
        if (nodi_[i].segreto && nodi_[i].passaggi.size() > 1) nodi_[i].segreto = std::all_of(nodi_[i].passaggi.begin(), nodi_[i].passaggi.end(), [this](int e) { return lati_[static_cast<std::size_t>(e)].tipo == Lato::segreto; });
    }
}

Ruolo Livello::adatto(const Nodo& n, Dado& d) const {
    if (n.corridoio) return Ruolo::corridoio;
    if (n.segreto) return Ruolo::tesoreria;
    std::vector<Ruolo> scelte;
    for (const Mestiere& m : MESTIERI) {
        if (n.r.area() < m.min || n.r.area() > m.max || std::min(n.r.w, n.r.h) < m.lato || m.r == Ruolo::celle) continue;
        for (int k = m.peso[static_cast<std::size_t>(q_)]; k > 0; --k) scelte.push_back(m.r);
    }
    return scelte.empty() ? n.r.area() < 24 ? Ruolo::cabina : Ruolo::magazzino : d.uno_di(scelte);
}

// La pelle di una sala: pavimento, soffitto e le facce dei muri che la guardano. Dall'altra parte non cambia niente
void Livello::veste(int i, const Pelle& p) {
    for (const Casella& c : celle(i, false)) {
        Cella& k = mappa.at(c.x, c.y);
        if (k.pav != Sup::cassa && !k.colata && k.pav != Sup::rotaie_x && k.pav != Sup::rotaie_y) k.pav = p.pav;
        if (!k.cielo) k.sof = p.sof;
        if (!k.tondo && k.pav != Sup::cassa && k.f == 0) k.lato = p.lato, k.alto = p.alto;
        for (int f = 0; f < 4; ++f) {
            const int x = c.x + DX[f], y = c.y + DY[f];
            if (x < 0 || y < 0 || x >= w_ || y >= h_ || !mappa.at(x, y).muro) continue;
            Cella& m = mappa.at(x, y);
            const auto faccia = static_cast<std::size_t>(f ^ 1);
            const Sup era = m.pelle[faccia] != Sup::niente ? m.pelle[faccia] : m.lato;
            if (era == Sup::leva || era == Sup::quadro || era == Sup::uscita || era == Sup::pompa || era == Sup::segnale || era == Sup::galleria) continue;
            m.pelle[faccia] = p.lato, m.pelle_alta[faccia] = p.alto;
        }
    }
}

bool Livello::riempi() {
    Dado d = flusso(200);
    riconosce();
    if (nodi_.empty()) return false;
    const bool tutte = pieno_.x < 0;
    if (!tutte) {
        const int i = dentro(pieno_.x, pieno_.y) ? di(pieno_.x, pieno_.y) : -1;
        if (i < 0) return false;
        soli_.assign(nodi_.size(), 0), soli_[static_cast<std::size_t>(i)] = 1;
    }
    auto mia = [&](const Punto& p) { const int x = static_cast<int>(p.x), y = static_cast<int>(p.y); return dentro(x, y) && di(x, y) >= 0 && tocca(di(x, y)); };
    if (pieno_.svuota) {                                    // le chiavi restano: sono di chi ha disegnato la mappa
        auto bottino_ = [](const std::string& t) { return t == "caricatore" || t == "cartucce" || t == "granata" || t == "cura" || t == "pasto" || t == "siero" || t == "vita" || t == "croce" || t == "calice" || t == "scrigno" || t == "corona" || t == "reperto" || t == "veste" || t.starts_with("cassa"); };
        std::erase_if(mappa.oggetti, [&](const Oggetto& o) { return mia(o.p) && !o.tipo.starts_with("chiave") && (bottino_(o.tipo) ? pieno_.bottino : pieno_.arredi); });
        if (pieno_.arredi) std::erase_if(mappa.luci, [&](const Luce& l) { return mia(l.p); });
        if (pieno_.nemici) std::erase_if(mappa.posti, [&](const Posto& p) { return mia(p.p) && p.chi.empty() && !officina::capo(p.tipo) && std::none_of(p.addosso.begin(), p.addosso.end(), [](const std::string& s) { return s.starts_with("chiave"); }); });
    }
    // che cosa è già occupato
    stato_.assign(di_.size(), piena);
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x) {
            const Cella& c = mappa.at(x, y);
            if (di(x, y) >= 0) stato(x, y) = c.tondo || c.pav == Sup::cassa || c.colata || c.f > 0.3f ? piena : c.pav == Sup::rotaie_x || c.pav == Sup::rotaie_y ? riservata : libera;
        }
    a_mano_ = true;
    auto riserva = [&](int x, int y) { if (dentro(x, y) && di(x, y) >= 0 && stato(x, y) == libera) stato(x, y) = riservata; };
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x) {
            if (di(x, y) == -2) for (int f = 0; f < 4; ++f) riserva(x + DX[f], y + DY[f]), riserva(x + 2 * DX[f], y + 2 * DY[f]);
            if (const Uso u = mappa.at(x, y).uso; u == Uso::leva || u == Uso::quadro || u == Uso::uscita || u == Uso::pompa || u == Uso::segnale) for (int f = 0; f < 4; ++f) riserva(x + DX[f], y + DY[f]);
        }
    for (const Oggetto& o : mappa.oggetti) if (const int x = static_cast<int>(o.p.x), y = static_cast<int>(o.p.y); dentro(x, y) && di(x, y) >= 0 && stato(x, y) != piena) stato(x, y) = ingombro(o.tipo) > 0 || o.tipo == "barile" ? piena : usata;
    for (const Posto& p : mappa.posti) if (const int x = static_cast<int>(p.p.x), y = static_cast<int>(p.p.y); dentro(x, y) && di(x, y) >= 0 && stato(x, y) == libera) stato(x, y) = usata;
    riserva(static_cast<int>(mappa.partenza.x), static_cast<int>(mappa.partenza.y));
    gia_ = mappa.posti.size();

    Ruolo chiesto = Ruolo::QUANTI;
    for (int k = 0; k < static_cast<int>(Ruolo::QUANTI); ++k) if (pieno_.mestiere == nome(static_cast<Ruolo>(k))) chiesto = static_cast<Ruolo>(k);
    for (std::size_t k = 0; k < nodi_.size(); ++k) {
        const int i = static_cast<int>(k);
        Nodo& n = nodi_[k];
        if (!tocca(i)) { if (n.ruolo == Ruolo::QUANTI) n.ruolo = n.corridoio ? Ruolo::corridoio : Ruolo::magazzino; continue; }
        if (chiesto != Ruolo::QUANTI && !tutte) n.ruolo = chiesto;
        if (n.ruolo == Ruolo::QUANTI) n.ruolo = i == inizio_ ? Ruolo::ingresso : adatto(n, d);
        n.corridoio = n.ruolo == Ruolo::corridoio && std::min(n.r.w, n.r.h) <= 5;
        if (pieno_.pelli) n.pelle = pelle_di(n.ruolo, q_, d), veste(i, n.pelle);
        const std::string che = nome(n.ruolo);
        const auto s = std::find_if(mappa.sale.begin(), mappa.sale.end(), [&](const Sala& q) { return q.x == n.r.x && q.y == n.r.y && q.w == n.r.w && q.h == n.r.h; });
        if (s != mappa.sale.end()) s->nome = che;
        else if (n.r.area() > 3) std::erase_if(mappa.sale, [&](const Sala& q) { return q.x >= n.r.x && q.y >= n.r.y && q.x + q.w <= n.r.x + n.r.w && q.y + q.h <= n.r.y + n.r.h; }), mappa.sale.push_back({che, n.r.x, n.r.y, n.r.w, n.r.h});
    }
    mappa.completa();
    if (pieno_.arredi)
        for (std::size_t k = 0; k < nodi_.size(); ++k) {
            if (!tocca(static_cast<int>(k))) continue;
            Dado q(flusso(300 + static_cast<int>(k)).intero());
            if (nodi_[k].corridoio) arreda_corridoio(static_cast<int>(k), q), nodi_[k].premio = 0;
            else arreda_sala(static_cast<int>(k), q);
        }
    if (pieno_.nemici) presidio(), dotazioni();
    if (pieno_.bottino) {
        if (tutte || nodi_[static_cast<std::size_t>(std::find(soli_.begin(), soli_.end(), 1) - soli_.begin())].ruolo == Ruolo::armeria || d.si(0.35f)) casse();
        bottino(), preziosi();
        if (rich_.dosi != Dosi{}) dosa();
    }
    if (tutte && pieno_.arredi) colma();
    mappa.presidio = static_cast<int>(std::count_if(mappa.posti.begin(), mappa.posti.end(), [](const Posto& p) { return !p.rinforzo; }));
    mappa.completa();
    return true;
}

bool riempi(Mappa& m, const Riempimento& r) {
    Livello l(m, r);
    if (!l.riempi()) return false;
    m = std::move(l.mappa);
    return true;
}

}  // namespace officina
