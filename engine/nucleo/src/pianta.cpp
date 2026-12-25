// Pianta e missione. Prima si divide lo spazio in corridoi e sale che si toccano, come nei livelli compatti del 1992;
// poi sul grafo delle confinanti si scelgono zone, serrature, chiavi e scorciatoie.
#include <map>
#include <numeric>
#include <queue>

#include "livello.hpp"

namespace officina {

Livello::Livello(const Richiesta& r, int tentativo) : rich_(r), tentativo_(tentativo) {
    rich_.grandezza = std::clamp(r.grandezza, 1, 3);
    Dado d = Livello::flusso(0);
    q_ = r.quartiere >= 0 ? static_cast<Quartiere>(r.quartiere % static_cast<int>(Quartiere::QUANTI)) : static_cast<Quartiere>(Dado(r.seme * 2654435761u + 7u).fino(3));
    if (r.quartiere < 0 && Dado(r.seme * 2246822519u + 13u).fino(4) == 0) q_ = Quartiere::cisterne;       // un sorteggio a parte: gli altri semi restano dove erano
    if (r.quartiere < 0 && Dado(r.seme * 3266489917u + 29u).fino(5) == 0) q_ = Quartiere::scalo;
    constexpr int W[] = {38, 50, 62}, H[] = {33, 44, 53};
    const auto g = static_cast<std::size_t>(rich_.grandezza - 1);
    w_ = W[g] + d.fino(5), h_ = H[g] + d.fino(5);
}

Dado Livello::flusso(int passo) const {
    std::uint32_t h = rich_.seme * 0x9e3779b1u ^ static_cast<std::uint32_t>(tentativo_) * 0x85ebca77u ^ static_cast<std::uint32_t>(passo) * 0xc2b2ae3du ^ static_cast<std::uint32_t>(rich_.grandezza) * 0x27d4eb2fu;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12;
    return Dado(h);
}

bool Livello::costruisci() {
    di_.assign(static_cast<std::size_t>(w_ * h_), -1);
    stato_.assign(di_.size(), piena);
    pianta();
    lati();
    if (!missione() || !varchi()) return false;
    ruoli();
    mappa = Mappa(w_, h_, [] { Cella c; c.muro = true, c.lato = Sup::pietra, c.alto = Sup::pietra_alta; return c; }());
    posa_celle();
    posa_varchi();
    struttura();
    if (q_ == Quartiere::scalo && std::none_of(bocche_.begin(), bocche_.end(), [this](const Bocca& b) { return !capo() || b.nodo == fine_; })) return no("nessun posto per un binario");
    pelli();
    arreda();
    presidio();
    casse();
    dotazioni();
    bottino();
    colma();
    preziosi();
    if (rich_.dosi != Dosi{}) dosa();
    if (!incarico()) return false;
    viste();
    mappa.palette = nome(q_);
    constexpr const char* T[] = {"Castello", "Bunker", "Officine", "Cisterne", "Scalo"};
    mappa.titolo = std::string(T[static_cast<std::size_t>(q_)]) + ", seme " + std::to_string(rich_.seme);
    if (rich_.carattere == Indole::buio || rich_.al_buio)                 // la corrente c'è, ma quasi tutte le lampade sono spente
        for (Luce& l : mappa.luci) if (l.gruppo == Gruppo::elettrica) l.r *= 0.30f, l.g *= 0.32f, l.b *= 0.42f, l.raggio *= 0.8f;
    if (q_ == Quartiere::cisterne) mappa.acqua_bassa = -0.42f, mappa.acqua_alta = -0.06f, mappa.acqua_ferma = rich_.carattere == Indole::buio || flusso(16).si(0.35f);
    if (q_ == Quartiere::scalo) mappa.linea_ferma = rich_.carattere == Indole::buio || flusso(17).si(0.2f);
    mappa.completa();
    return true;
}

// --- pianta -----------------------------------------------------------------------------------------------------------

void Livello::corridoio(Rett r, Dado& d) {
    // un corridoio lungo si spezza: ogni tratto è un nodo, fra l'uno e l'altro un arco o una porta
    const bool oriz = r.w > r.h;
    const int lungo = oriz ? r.w : r.h, pezzi = std::max(1, (lungo + 5) / 13);
    int da = 0;
    for (int k = 0; k < pezzi; ++k) {
        const int fino = k + 1 == pezzi ? lungo : lungo * (k + 1) / pezzi + d.tra(-1, 1);
        const int m = fino - da - (k + 1 == pezzi ? 0 : 1);
        Nodo n;
        n.corridoio = true, n.r = oriz ? Rett{r.x + da, r.y, m, r.h} : Rett{r.x, r.y + da, r.w, m};
        nodi_.push_back(n);
        da = fino;
    }
}

void Livello::dividi(Rett r, int livello, Dado& d) {
    constexpr int MIN = 4;
    const bool x_ok = r.w >= 2 * MIN + 1, y_ok = r.h >= 2 * MIN + 1;
    const int limite = d.tra(26, 104);
    // qualche sala grande per mappa: è quella che si ricorda, e da cui ci si orienta
    if (grandi_ < rich_.grandezza && livello >= 1 && std::min(r.w, r.h) >= 9 && std::max(r.w, r.h) <= 18 && r.area() >= 108 && r.area() <= 230 && (capo() || d.si(0.6f))) {
        nodi_.push_back({r}), ++grandi_;
        return;
    }
    if ((!x_ok && !y_ok) || (r.w <= 15 && r.h <= 15 && r.area() <= limite && r.w <= 2.4f * static_cast<float>(r.h) && r.h <= 2.4f * static_cast<float>(r.w))) {
        nodi_.push_back({r});
        return;
    }
    const bool per_x = x_ok && (!y_ok || (r.w == r.h ? d.si(0.5f) : r.w > r.h) || (std::abs(r.w - r.h) < 4 && d.si(0.35f)));
    const int lungo = per_x ? r.w : r.h, largo = per_x ? r.h : r.w;
    const int cor = livello < 2 && lungo >= 16 && largo >= 7 ? d.tra(2, 3) : 0, muro = cor ? cor + 2 : 1;
    const int spazio = lungo - muro;
    const int a = std::clamp(static_cast<int>(static_cast<float>(spazio) * d.fra(cor ? 0.38f : 0.34f, cor ? 0.62f : 0.66f)), MIN, spazio - MIN);
    if (cor) corridoio(per_x ? Rett{r.x + a + 1, r.y, cor, r.h} : Rett{r.x, r.y + a + 1, r.w, cor}, d);
    dividi(per_x ? Rett{r.x, r.y, a, r.h} : Rett{r.x, r.y, r.w, a}, livello + 1, d);
    dividi(per_x ? Rett{r.x + a + muro, r.y, spazio - a, r.h} : Rett{r.x, r.y + a + muro, r.w, spazio - a}, livello + 1, d);
}

void Livello::pianta() {
    Dado d = flusso(1);
    const Rett tutto{1, 1, w_ - 2, h_ - 2};
    if (rich_.grandezza > 1 && d.si(0.45f)) {
        // un anello di corridoi attorno a un blocco centrale, e quattro fasce fuori
        const int l = d.tra(2, 3), cw = d.tra(tutto.w / 4, tutto.w * 2 / 5), ch = d.tra(tutto.h / 4, tutto.h * 2 / 5);
        const int cx = (tutto.w - cw) / 2 + d.tra(-3, 3) + 1, cy = (tutto.h - ch) / 2 + d.tra(-3, 3) + 1;
        const int ox = cx - l - 2, oy = cy - l - 2, ow = cw + 2 * l + 4, oh = ch + 2 * l + 4;        // l'anello con i suoi muri
        corridoio({ox + 1, oy + 1, ow - 2, l}, d), corridoio({ox + 1, oy + oh - 1 - l, ow - 2, l}, d);
        corridoio({ox + 1, cy, l, ch}, d), corridoio({ox + ow - 1 - l, cy, l, ch}, d);
        dividi({cx, cy, cw, ch}, 2, d);
        dividi({1, 1, tutto.w, oy - 1}, 1, d);
        dividi({1, oy + oh, tutto.w, h_ - 1 - oy - oh}, 1, d);
        dividi({1, oy + 1, ox - 1, oh - 2}, 2, d);
        dividi({ox + ow, oy + 1, w_ - 1 - ox - ow, oh - 2}, 2, d);
    } else {
        dividi(tutto, 0, d);
    }
    std::erase_if(nodi_, [](const Nodo& n) { return n.r.w < 2 || n.r.h < 2; });
    for (std::size_t i = 0; i < nodi_.size(); ++i)
        for (int y = nodi_[i].r.y; y < nodi_[i].r.y + nodi_[i].r.h; ++y)
            for (int x = nodi_[i].r.x; x < nodi_[i].r.x + nodi_[i].r.w; ++x) di(x, y) = static_cast<int>(i);
}

void Livello::lati() {
    std::map<std::pair<int, int>, std::size_t> quale;
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x) {
            if (di(x, y) >= 0) continue;
            const int o = di(x - 1, y), e = di(x + 1, y), n = di(x, y - 1), s = di(x, y + 1);
            const bool lx = o >= 0 && e >= 0 && n < 0 && s < 0 && o != e, ly = n >= 0 && s >= 0 && o < 0 && e < 0 && n != s;
            if (!lx && !ly) continue;
            const std::pair<int, int> k = lx ? std::minmax(o, e) : std::minmax(n, s);
            const auto [it, nuovo] = quale.try_emplace(k, lati_.size());
            if (nuovo) lati_.push_back({k.first, k.second, {}, lx});
            lati_[it->second].dove.push_back({x, y});
        }
}

// --- missione ---------------------------------------------------------------------------------------------------------

bool Livello::missione() {
    Dado d = flusso(2);
    const int n = static_cast<int>(nodi_.size());
    std::vector<std::vector<int>> vicini(static_cast<std::size_t>(n));
    for (std::size_t i = 0; i < lati_.size(); ++i) vicini[static_cast<std::size_t>(lati_[i].a)].push_back(static_cast<int>(i)), vicini[static_cast<std::size_t>(lati_[i].b)].push_back(static_cast<int>(i));
    auto nodo = [this](int i) -> Nodo& { return nodi_[static_cast<std::size_t>(i)]; };
    auto lato = [this](int i) -> Lato& { return lati_[static_cast<std::size_t>(i)]; };
    // quanti nodi non ancora assegnati si raggiungono da qui
    auto massa = [&](int da) {
        std::vector<char> visto(static_cast<std::size_t>(n), 0);
        std::vector<int> pila{da};
        visto[static_cast<std::size_t>(da)] = 1;
        for (std::size_t k = 0; k < pila.size(); ++k)
            for (int e : vicini[static_cast<std::size_t>(pila[k])])
                if (const int v = lato(e).altro(pila[k]); !visto[static_cast<std::size_t>(v)] && nodo(v).zona < 0 && !nodo(v).segreto) visto[static_cast<std::size_t>(v)] = 1, pila.push_back(v);
        return static_cast<int>(pila.size());
    };

    // segreti: le sale piccole che, tolte, non spezzano il resto
    std::vector<int> piccole;
    for (int i = 0; i < n; ++i) if (!nodo(i).corridoio) piccole.push_back(i);
    std::sort(piccole.begin(), piccole.end(), [&](int a, int b) { return nodo(a).r.area() < nodo(b).r.area() || (nodo(a).r.area() == nodo(b).r.area() && a < b); });
    const int voluti = rich_.grandezza == 1 ? 1 : d.tra(2, rich_.grandezza);
    int segreti = 0;
    for (std::size_t k = 0; k < piccole.size() && segreti < voluti && nodo(piccole[k]).r.area() <= 42; ++k) {
        Nodo& s = nodo(piccole[k]);
        s.segreto = true;
        const int altro = piccole[k] == 0 ? 1 : 0;
        int vero = altro;
        while (vero < n && nodo(vero).segreto) ++vero;
        if (vero >= n || massa(vero) != n - segreti - 1) s.segreto = false;
        else ++segreti;
    }
    if (!segreti) return no("nessun posto per un segreto");

    // partenza: una sala piccola sul bordo
    std::vector<int> bordo;
    for (int i = 0; i < n; ++i) {
        const Nodo& s = nodo(i);
        if (s.corridoio || s.segreto || s.r.area() > 64 || s.r.area() < 16) continue;
        if (s.r.x <= 2 || s.r.y <= 2 || s.r.x + s.r.w >= w_ - 2 || s.r.y + s.r.h >= h_ - 2) bordo.push_back(i);
    }
    if (bordo.empty()) return no("nessuna partenza");
    inizio_ = d.uno_di(bordo);

    // zone: ognuna cresce da una serratura; l'ultima, piccola, contiene l'uscita
    const int utili = n - segreti;
    serrature_ = std::clamp(rich_.grandezza + 1 + (d.si(0.35f) ? 1 : 0) - (rich_.grandezza == 3 && d.si(0.5f) ? 1 : 0), 2, 4);
    if (rich_.dosi.serrature > 0) serrature_ = std::clamp(rich_.dosi.serrature, 1, 4);
    if (capo()) serrature_ = 2;                             // la strada è breve: il piano è il suo comandante
    std::vector<Serra> tipi{Serra::oro, Serra::argento, Serra::nessuna, Serra::magnete};
    d.mescola(tipi);
    tipi.resize(static_cast<std::size_t>(serrature_));
    if (std::find(tipi.begin(), tipi.end(), Serra::oro) == tipi.end() && std::find(tipi.begin(), tipi.end(), Serra::argento) == tipi.end()) tipi[static_cast<std::size_t>(d.fino(serrature_))] = Serra::oro;
    ordine_ = tipi;
    const int ultima = std::clamp(utili / 9, 2, 4), prima = std::max(4, (utili - ultima) * 38 / 100);
    std::vector<int> entrata(static_cast<std::size_t>(serrature_ + 1), inizio_);
    for (int z = 0; z <= serrature_; ++z) {
        int resto = 0;                                      // quanto spazio serve ancora alle zone seguenti
        const int medie = std::max(3, (utili - ultima - prima) / std::max(1, serrature_ - 1));
        const int voglio = z == 0 ? prima : z == serrature_ ? ultima : medie;
        for (int k = z + 1; k <= serrature_; ++k) resto += k == serrature_ ? ultima : medie;
        std::vector<int> zona;
        if (z == 0) {
            zona = {inizio_};
        } else {
            std::vector<int> scelte;
            auto verso_arena = [&](int v) {                  // l'ultima zona di un comandante comincia dall'arena o da una sala accanto
                if (!capo() || z < serrature_) return !capo() || !vasta(nodo(v));
                if (vasta(nodo(v))) return true;
                for (int e : vicini[static_cast<std::size_t>(v)]) if (const int k = lato(e).altro(v); nodo(k).zona < 0 && vasta(nodo(k))) return true;
                return false;
            };
            for (std::size_t e = 0; e < lati_.size(); ++e) {
                const int a = lati_[e].a, b = lati_[e].b;
                for (const auto& [u, v] : {std::pair{a, b}, std::pair{b, a}})
                    if (nodo(u).zona >= 0 && nodo(v).zona < 0 && !nodo(v).segreto && u != inizio_ && massa(v) >= std::min(voglio + resto, 3) && verso_arena(v)) {
                        // meglio dietro una porta della zona precedente e dove c'è posto per tutto il resto
                        const int peso = (massa(v) >= voglio + resto ? 6 : 1) * (nodo(u).zona == z - 1 ? 3 : 1) * (nodo(v).corridoio ? 2 : 1);
                        for (int k = 0; k < peso; ++k) scelte.push_back(static_cast<int>(e) * 2 + (v == b));
                    }
            }
            if (scelte.empty()) return no("nessun posto per una serratura");
            const int s = d.uno_di(scelte);
            Lato& l = lato(s / 2);
            l.tipo = tipi[static_cast<std::size_t>(z - 1)] == Serra::nessuna ? Lato::cancello : Lato::porta;
            l.serra = tipi[static_cast<std::size_t>(z - 1)];
            zona = {s % 2 ? l.b : l.a};
            entrata[static_cast<std::size_t>(z)] = zona[0];
        }
        nodo(zona[0]).zona = z;
        while (static_cast<int>(zona.size()) < voglio) {
            std::vector<int> scelte;
            for (int u : zona)
                for (int e : vicini[static_cast<std::size_t>(u)]) {
                    const int v = lato(e).altro(u);
                    if (nodo(v).zona >= 0 || nodo(v).segreto || (capo() && z < serrature_ && vasta(nodo(v)))) continue;
                    int peso = nodo(v).corridoio ? 5 : nodo(u).corridoio ? 3 : 1;
                    if (capo() && vasta(nodo(v))) peso = 60;
                    if (u == inizio_ && zona.size() > 1) peso = 1;
                    for (int k = 0; k < peso; ++k) scelte.push_back(e * 2 + (v == lato(e).b));
                }
            if (scelte.empty()) break;
            const int s = d.uno_di(scelte), v = s % 2 ? lato(s / 2).b : lato(s / 2).a;
            lato(s / 2).tipo = Lato::porta;
            nodo(v).zona = z;
            zona.push_back(v);
        }
    }
    // chi è rimasto fuori si attacca a una zona vicina che non sia l'ultima, se può
    for (bool cambia = true; cambia;) {
        cambia = false;
        for (int giro = 0; giro < 2 && !cambia; ++giro)
            for (std::size_t e = 0; e < lati_.size(); ++e) {
                Lato& l = lati_[e];
                for (const auto& [u, v] : {std::pair{l.a, l.b}, std::pair{l.b, l.a}})
                    if (nodo(u).zona >= 0 && nodo(v).zona < 0 && !nodo(v).segreto && (giro || nodo(u).zona < serrature_)) l.tipo = Lato::porta, nodo(v).zona = nodo(u).zona, cambia = true;
            }
    }
    for (int i = 0; i < n; ++i) if (nodo(i).zona < 0 && !nodo(i).segreto) return no("un nodo isolato");

    // distanza sul grafo dei passaggi aperti
    auto distanza = [&](int da, int zona) {
        std::vector<int> v(static_cast<std::size_t>(n), -1);
        std::queue<int> coda;
        coda.push(da), v[static_cast<std::size_t>(da)] = 0;
        while (!coda.empty()) {
            const int u = coda.front();
            coda.pop();
            for (int e : vicini[static_cast<std::size_t>(u)]) {
                const int k = lato(e).altro(u);
                if (lato(e).tipo == Lato::muro || lato(e).tipo == Lato::segreto || v[static_cast<std::size_t>(k)] >= 0 || (zona >= 0 && nodo(k).zona != zona)) continue;
                v[static_cast<std::size_t>(k)] = v[static_cast<std::size_t>(u)] + 1, coda.push(k);
            }
        }
        return v;
    };
    // la chiave di ogni serratura sta in fondo alla zona precedente: nessuna si può saltare
    for (int z = 1; z <= serrature_ + 1; ++z) {
        const int dove = std::min(z - 1, serrature_);
        const auto v = distanza(entrata[static_cast<std::size_t>(dove)], dove);
        int scelto = -1, voto = -1;
        for (int i = 0; i < n; ++i) {
            const Nodo& s = nodo(i);
            if (s.zona != dove || s.corridoio || s.premio || i == inizio_ || v[static_cast<std::size_t>(i)] < 0 || s.r.area() < 16) continue;
            if (z == serrature_ + 1 && (capo() ? !vasta(s) : s.r.area() > 90)) continue;
            const int q = v[static_cast<std::size_t>(i)] * 10 + d.fino(8);
            if (q > voto) voto = q, scelto = i;
        }
        if (scelto < 0) return no("nessuna sala per una chiave o per l'uscita");
        if (z == serrature_ + 1) fine_ = scelto, nodo(scelto).premio = 5;
        else {
            const Serra s = tipi[static_cast<std::size_t>(z - 1)];
            nodo(scelto).premio = s == Serra::oro ? 1 : s == Serra::argento ? 2 : s == Serra::nessuna ? 3 : 4;
        }
    }

    // anelli: fra corridoi della stessa zona si passa sempre; fra sale ogni tanto; fra zone diverse con la serratura della seconda
    auto aperti = [&](int i) { int q = 0; for (int e : vicini[static_cast<std::size_t>(i)]) q += lato(e).tipo != Lato::muro; return q; };
    std::vector<int> giro(lati_.size());
    std::iota(giro.begin(), giro.end(), 0);
    d.mescola(giro);
    int scorciatoie = 0;
    for (int e : giro) {
        Lato& l = lato(e);
        const Nodo &a = nodo(l.a), &b = nodo(l.b);
        if (a.segreto || b.segreto || l.tipo == Lato::cancello || l.serra != Serra::nessuna) continue;
        const bool corridoi = a.corridoio && b.corridoio;
        if (l.tipo == Lato::porta) {
            if (corridoi && l.dove.size() > 1 && d.si(0.7f)) l.tipo = Lato::arco;
            else if (!corridoi && l.dove.size() > 4 && !a.premio && !b.premio && d.si(0.14f)) l.tipo = Lato::arco;
            continue;
        }
        if (l.a == fine_ || l.b == fine_ || l.a == inizio_ || l.b == inizio_) continue;
        if (a.zona == b.zona) {
            const int limite_a = a.corridoio ? 7 : 2 + a.r.area() / 40, limite_b = b.corridoio ? 7 : 2 + b.r.area() / 40;
            if (corridoi) l.tipo = l.dove.size() > 1 && d.si(0.7f) ? Lato::arco : Lato::porta;
            else if (aperti(l.a) < limite_a && aperti(l.b) < limite_b && d.si(a.corridoio || b.corridoio ? 0.55f : 0.30f)) l.tipo = Lato::porta;
        } else if (scorciatoie < serrature_ && aperti(l.a) < 4 && aperti(l.b) < 4 && d.si(0.30f)) {
            const Serra s = tipi[static_cast<std::size_t>(std::max(a.zona, b.zona) - 1)];
            l.serra = s, l.tipo = s == Serra::nessuna ? Lato::cancello : Lato::porta, ++scorciatoie;
        }
    }
    // ogni segreto ha una sola parete che cede, meglio se dà su una sala
    for (int i = 0; i < n; ++i) {
        if (!nodo(i).segreto) continue;
        std::vector<int> scelte;
        for (int e : vicini[static_cast<std::size_t>(i)])
            if (const int v = lato(e).altro(i); !nodo(v).segreto && v != fine_)
                for (int k = 0; k < (nodo(v).corridoio ? 1 : 3); ++k) scelte.push_back(e);
        if (scelte.empty()) return no("un segreto senza pareti");
        Lato& l = lato(d.uno_di(scelte));
        l.tipo = Lato::segreto;
        nodo(i).zona = nodo(l.altro(i)).zona;
    }
    return true;
}

// Dove si apre ogni passaggio: lontano dagli altri della stessa sala, e per gli archi più celle di fila
bool Livello::varchi() {
    Dado d = flusso(3);
    std::vector<Casella> presi;
    auto lontano = [&](const Casella& c) {
        int v = 99;
        for (const Casella& p : presi) v = std::min(v, std::abs(p.x - c.x) + std::abs(p.y - c.y));
        return v;
    };
    for (std::size_t i = 0; i < lati_.size(); ++i) {
        Lato& l = lati_[i];
        if (l.tipo == Lato::muro) continue;
        float voto = -1e9f;
        std::size_t scelto = l.dove.size();
        for (std::size_t k = 0; k < l.dove.size(); ++k) {
            const Casella c = l.dove[k];
            const int v = lontano(c);
            if (v < 2) continue;
            const float mezzo = std::abs(static_cast<float>(k) - static_cast<float>(l.dove.size() - 1) * 0.5f);
            const float q = static_cast<float>(std::min(v, 6)) - mezzo * (l.tipo == Lato::arco ? 1.0f : 0.35f) + d.fra(0, 2.2f);
            if (q > voto) voto = q, scelto = k;
        }
        if (scelto == l.dove.size()) {
            if (l.serra == Serra::nessuna && l.tipo != Lato::cancello && l.tipo != Lato::segreto) {      // un anello in meno, se non era indispensabile lo dirà il controllo
                l.tipo = Lato::muro;
                continue;
            }
            return no("due passaggi troppo vicini");
        }
        l.varco = {l.dove[scelto]};
        if (l.tipo == Lato::arco) {                         // si allarga finché ci sono celle di muro contigue
            const int largo = nodi_[static_cast<std::size_t>(l.a)].corridoio && nodi_[static_cast<std::size_t>(l.b)].corridoio ? 3 : d.tra(2, 3);
            for (int passo : {1, -1, 2, -2}) {
                const Casella c = l.lungo_x ? Casella{l.varco[0].x, l.varco[0].y + passo} : Casella{l.varco[0].x + passo, l.varco[0].y};
                const bool attaccata = std::any_of(l.varco.begin(), l.varco.end(), [&](const Casella& q) { return std::abs(q.x - c.x) + std::abs(q.y - c.y) == 1; });
                if (static_cast<int>(l.varco.size()) < largo && attaccata && std::find(l.dove.begin(), l.dove.end(), c) != l.dove.end() && lontano(c) > 1) l.varco.push_back(c);
            }
        }
        for (const Casella& c : l.varco) presi.push_back(c), di(c.x, c.y) = -2;
        nodi_[static_cast<std::size_t>(l.a)].passaggi.push_back(static_cast<int>(i)), nodi_[static_cast<std::size_t>(l.b)].passaggi.push_back(static_cast<int>(i));
    }
    return true;
}

}  // namespace officina
