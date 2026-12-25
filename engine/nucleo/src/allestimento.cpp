// Arredi a gruppi, luci, nemici e bottino. Ogni oggetto sa dove può stare; dopo ogni ingombro si ricontrolla il passaggio.
#include <map>
#include <set>

#include "livello.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr float APPESO = 1.21f, PIANO = 0.47f;              // da dove pende un oggetto del 1992 alto 64 punti; quota di un tavolo
constexpr std::array<float, 3> CALDA{2.2f, 1.72f, 1.05f}, CANDELA{1.7f, 1.12f, 0.55f}, FREDDA{1.90f, 1.92f, 1.90f}, ROSSA{1.5f, 0.2f, 0.12f}, BRACE{2.2f, 1.0f, 0.34f};
constexpr float GRADI = 3.14159265358979f / 180.0f;
float raggio(const std::string& che) { return che == "barile" ? 0.24f : ingombro(che); }
bool ferma(const std::string& che) { return raggio(che) > 0; }
constexpr float VERSO[] = {0, 180, 90, 270};                // dove guarda chi ha il muro a ovest, est, nord, sud
}  // namespace

// --- aiuti ------------------------------------------------------------------------------------------------------------

std::vector<Casella> Livello::celle(int i, bool solo_libere) {
    const Rett r = nodi_[static_cast<std::size_t>(i)].r;
    std::vector<Casella> v;
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x)
            if (di(x, y) == i && (!solo_libere || stato(x, y) == libera)) v.push_back({x, y});
    return v;
}

int Livello::verso_muro(int x, int y) {
    int r = -1, quanti_muri = 0;
    for (int f = 0; f < 4; ++f)
        if (di(x + DX[f], y + DY[f]) == -1 && mappa.at(x + DX[f], y + DY[f]).uso == Uso::niente && (r = (x * 7 + y * 3) % ++quanti_muri == 0 ? f : r) < 0) r = f;
    return r;
}

int Livello::quanti(int i) const {
    const Rett r = nodi_[static_cast<std::size_t>(i)].r;
    return static_cast<int>(std::count_if(mappa.oggetti.begin(), mappa.oggetti.end(), [&](const Oggetto& o) { return o.p.x >= static_cast<float>(r.x) && o.p.y >= static_cast<float>(r.y) && o.p.x < static_cast<float>(r.x + r.w) && o.p.y < static_cast<float>(r.y + r.h); }));
}

bool Livello::posa(const std::string& che, int x, int y, float ang, float dx, float dy, float z) {
    if (!dentro(x, y) || di(x, y) < 0 || stato(x, y) != libera) return false;
    const Cella& c = mappa.at(x, y);
    if (ferma(che)) {
        stato(x, y) = piena;
        if (!collegata(nodi_[static_cast<std::size_t>(di(x, y))])) { stato(x, y) = libera; return false; }
    } else {
        stato(x, y) = usata;
    }
    mappa.oggetti.push_back({che, {static_cast<float>(x) + 0.5f + dx, static_cast<float>(y) + 0.5f + dy, z > -99.0f ? z : c.f}, ang * GRADI});
    return true;
}

bool Livello::al_muro(const std::string& che, int i, Dado& d, float sporge, bool angolo) {
    std::vector<Casella> v = celle(i);
    d.mescola(v);
    const bool alto = che == "armatura" || che == "stendardo" || che == "lance" || che == "stufa" || che == "colonna" || che == "scafandro" || che == "remi" || che == "gru_idrica";
    float voto = -1e9f;
    Casella scelta;
    int muro = -1;
    for (const Casella& c : v) {
        const int f = verso_muro(c.x, c.y);
        const Cella& k = mappa.at(c.x, c.y);
        if (f < 0 || (alto && k.sopra(static_cast<float>(c.x) + 0.5f, static_cast<float>(c.y) + 0.5f) < 1.0f) || (alto && k.soletta())) continue;
        int muri = 0;
        for (int q = 0; q < 4; ++q) muri += di(c.x + DX[q], c.y + DY[q]) == -1;
        if (angolo && muri < 2) continue;
        // lontano da un oggetto uguale, vicino a uno diverso: i gruppi si leggono meglio dei pezzi sparsi
        float q = d.fra(0, 2.0f) + (muri > 1 ? 0.8f : 0.0f), vicino = 4.0f;
        for (const Oggetto& o : mappa.oggetti)
            if (const float l = conti::ipotenusa(o.p.x - static_cast<float>(c.x) - 0.5f, o.p.y - static_cast<float>(c.y) - 0.5f); l < 4.0f) q += o.tipo == che ? (l - 4.0f) * 0.7f : l < 1.6f ? 0.5f : 0.0f, vicino = std::min(vicino, l);
        q += 0.7f * vicino;                                 // ma nessuna parete resta nuda
        if (q > voto) voto = q, scelta = c, muro = f;
    }
    if (muro < 0) return false;
    const float r = std::max(raggio(che), 0.17f), k = std::max(0.0f, 0.5f - r - 0.03f - sporge);
    return posa(che, scelta.x, scelta.y, VERSO[muro], static_cast<float>(DX[muro]) * k, static_cast<float>(DY[muro]) * k);
}

bool Livello::al_centro(const std::string& che, int i, Dado& d) {
    const Rett r = nodi_[static_cast<std::size_t>(i)].r;
    const float mx = static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f, my = static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5f;
    float voto = 1e9f;
    Casella scelta{-1, -1};
    for (const Casella& c : celle(i)) {
        bool sola = true;
        for (int f = 0; f < 4; ++f) sola = sola && di(c.x + DX[f], c.y + DY[f]) == i && stato(c.x + DX[f], c.y + DY[f]) != piena;
        const float q = conti::ipotenusa(static_cast<float>(c.x) + 0.5f - mx, static_cast<float>(c.y) + 0.5f - my) + (sola ? 0.0f : 4.0f) + d.fra(0, che == "pozzo" || che == "pozzo_secco" ? 0.8f : 2.8f);
        if (q < voto) voto = q, scelta = c;
    }
    return scelta.x >= 0 && voto < 8.0f && posa(che, scelta.x, scelta.y, static_cast<float>(d.fino(4) * 90));
}

bool Livello::a_terra(const std::string& che, int i, Dado& d) {
    const std::vector<Casella> v = celle(i);
    if (v.empty()) return false;
    const Casella c = d.uno_di(v);
    const float giu = d.fra(-0.15f, 0.15f), lato = d.fra(-0.15f, 0.15f);
    return posa(che, c.x, c.y, static_cast<float>(d.fino(24) * 15), lato, giu);
}

bool Livello::appendi(const std::string& che, int x, int y) {
    if (stato(x, y) == piena || di(x, y) < 0 || mappa.at(x, y).cielo || mappa.at(x, y).soletta()) return false;
    mappa.oggetti.push_back({che, {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, mappa.at(x, y).c - APPESO}, static_cast<float>((x * 5 + y * 3) % 12 * 30) * GRADI});
    if (stato(x, y) == libera && che != "lume") stato(x, y) = usata;
    return true;
}

bool Livello::lume(int x, int y, const char* che) {
    if (!appendi(che, x, y)) return false;
    accendi(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, mappa.at(x, y).c - 0.35f, CALDA, 6.0f, Gruppo::elettrica);
    return true;
}

// Quanti passi dalla partenza, con tutte le serrature aperte e le stesse regole del gioco; -1 dove non si arriva
std::vector<int> Livello::passi_da_partenza() {
    Mappa aperta = mappa;
    for (int y = 1; y < h_ - 1; ++y) for (int x = 1; x < w_ - 1; ++x) if (aperta.at(x, y).uso == Uso::saracinesca) aperta.at(x, y).c = 1.0f;
    Mondo m(std::move(aperta), 1, 0);
    m.g.chiavi = 3, m.sganciata = true;
    const auto d = m.distanze(m.nodo(mappa.partenza), Passo::giocatore);
    std::vector<int> v(di_.size());
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = mappa.at(static_cast<int>(i) % w_, static_cast<int>(i) / w_).soletta() ? d[i * 2 + 1] : d[i * 2];
    return v;
}

// Accanto a ogni galleria un semaforo; davanti a quella opposta la campana
void Livello::segnaletica(int i, Dado& d) {
    int k = 0;
    for (const Bocca& b : bocche_) {
        if (b.nodo != i) continue;
        const int fx = DX[b.faccia], fy = DY[b.faccia], lato = d.si(0.5f) ? 1 : -1;
        const float verso = std::array{180.0f, 0.0f, 270.0f, 90.0f}[static_cast<std::size_t>(b.faccia)];
        bool fatto = false;
        for (int dopo : {1, 2, 3}) for (int s : {lato, -lato}) {
            const int x = b.muro.x + fx * dopo + (fx ? 0 : s), y = b.muro.y + fy * dopo + (fy ? 0 : s);
            const float via = 0.12f * static_cast<float>(s);
            if (!fatto && posa(k % 2 ? "campana" : "semaforo", x, y, verso, fx ? 0 : via, fy ? 0 : via)) fatto = true;
        }
        ++k;
    }
}

// --- sale -------------------------------------------------------------------------------------------------------------

void Livello::arreda_sala(int i, Dado& d) {
    Nodo& n = nodi_[static_cast<std::size_t>(i)];
    const Rett r = n.r;
    const bool lx = r.w >= r.h;
    const int lungo = lx ? r.w : r.h;
    const float meta = lx ? static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5f : static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f;
    auto punto = [&](float l) { return lx ? std::pair{static_cast<float>(r.x) + l, meta} : std::pair{meta, static_cast<float>(r.y) + l}; };
    auto cima = [&](float x, float y) { const Cella& c = mappa.at(static_cast<int>(x), static_cast<int>(y)); return c.c + c.rialzo; };
    // una fila di luci sull'asse della sala; la distanza lascia angoli in ombra
    auto fila = [&](const char* che, float passo, std::array<float, 3> colore, float raggio, Gruppo g) {
        const int quante = std::max(1, static_cast<int>(std::lround(static_cast<float>(lungo) / passo)));
        for (int k = 0; k < quante; ++k) {
            const auto [x, y] = punto(static_cast<float>(lungo) * (static_cast<float>(k) + 0.5f) / static_cast<float>(quante));
            float px = x, py = y, vicino = 3.5f;
            auto colonna = [&](int cx, int cy) { return q_ == Quartiere::scalo && mappa.at(cx, cy).tondo; };       // qui stanno in mezzo
            if (di(static_cast<int>(x), static_cast<int>(y)) != i || colonna(static_cast<int>(x), static_cast<int>(y))) {                              // l'angolo tagliato di una sala a L, il muro di una cella: la luce si sposta
                for (const Casella& c : celle(i, false))
                    if (const float v = conti::ipotenusa(static_cast<float>(c.x) + 0.5f - x, static_cast<float>(c.y) + 0.5f - y); v < vicino && !colonna(c.x, c.y)) vicino = v, px = static_cast<float>(c.x) + 0.5f, py = static_cast<float>(c.y) + 0.5f;
                if (vicino >= 3.5f) continue;
            }
            const float t = cima(px, py);
            const bool industriale = std::string(che) == "lampada";
            mappa.oggetti.push_back({che, {px, py, industriale ? t - 0.02f : t - APPESO}, 0});
            accendi(px, py, industriale ? t - 0.45f : t - 0.36f, colore, raggio, g);
        }
    };
    auto torcia = [&]() {                                   // una piantana con la sua fiamma, in un angolo o lungo il muro
        if (!al_muro("piantana", i, d, 0.05f)) return false;
        const Punto p = mappa.oggetti.back().p;
        accendi(p.x, p.y, p.z + 0.98f, CANDELA, 4.6f, Gruppo::tremula);
        return true;
    };
    auto tavolo = [&](const std::vector<std::string>& sopra, bool luce) {
        if (!al_centro("tavolo", i, d)) return false;
        const Punto p = mappa.oggetti.back().p;
        const Cella& c = mappa.at(static_cast<int>(p.x), static_cast<int>(p.y));
        for (std::size_t k = 0; k < sopra.size(); ++k)
            mappa.oggetti.push_back({sopra[k], {p.x + (sopra.size() > 1 ? (k ? 0.14f : -0.14f) : 0.0f), p.y - 0.03f, p.z + PIANO}, static_cast<float>(d.fino(12) * 30) * GRADI});
        if (luce && !c.cielo && c.volta == Cella::piana) {
            mappa.oggetti.push_back({"lume", {p.x, p.y, c.c - APPESO}, 0});
            accendi(p.x, p.y, c.c - 0.35f, CALDA, 5.0f, Gruppo::elettrica);
        }
        return true;
    };
    auto in_acqua = [&](const char* che, float quota) {     // sul fondo della vasca, oppure sul gradino
        std::vector<Casella> v = celle(i);
        std::erase_if(v, [&](const Casella& c) { return mappa.at(c.x, c.y).f != quota || mappa.at(c.x, c.y).soletta(); });
        d.mescola(v);
        for (const Casella& c : v) if (posa(che, c.x, c.y, static_cast<float>(d.fino(24) * 15))) return true;
        return false;
    };
    auto boa = [&](float quota) { if (in_acqua("boa", quota)) { const Punto p = mappa.oggetti.back().p; accendi(p.x, p.y, 0.45f, {1.3f, 0.22f, 0.14f}, 3.2f, Gruppo::tremula); } };
    auto file_di = [&](const std::string& che, int quante, float ang_piu = 0) {            // brande e simili: in fila lungo lo stesso muro
        for (int f : lx ? std::array{2, 3, 0, 1} : std::array{0, 1, 2, 3}) {
            std::vector<Casella> v = celle(i);
            std::erase_if(v, [&](const Casella& c) { return di(c.x + DX[f], c.y + DY[f]) != -1 || mappa.at(c.x + DX[f], c.y + DY[f]).uso != Uso::niente || ((f > 1 ? c.x - r.x : c.y - r.y) % 2 == 1); });
            for (const Casella& c : v) {
                if (quante <= 0) return;
                const float k = 0.5f - raggio(che) - 0.03f;
                if (posa(che, c.x, c.y, VERSO[f] + ang_piu, static_cast<float>(DX[f]) * k, static_cast<float>(DY[f]) * k)) --quante;
            }
        }
    };
    const std::string chiave = n.premio == 1 ? "chiave_oro" : n.premio == 2 ? "chiave_argento" : "";
    const bool castello = q_ == Quartiere::castello;
    const char* industria = castello ? "lume" : "lampada";
    std::vector<std::string> resto;                         // con che cosa si riempie, a giro
    // la chiave sta in vista, su un tavolo sotto una luce
    if (!chiave.empty()) {
        if (!tavolo({chiave}, n.ruolo != Ruolo::cortile))
            for (int k = 0; k < 40 && !a_terra(chiave, i, d); ++k) {}
    }
    switch (n.ruolo) {
        case Ruolo::ingresso:
            fila("lume", 6, CALDA, 6, Gruppo::elettrica);
            if (castello) al_muro("armatura", i, d), al_muro("armatura", i, d), al_muro("stendardo", i, d);
            else al_muro("fusto", i, d, 0, true), al_muro("lavabo", i, d);
            a_terra("caricatore", i, d);
            resto = castello ? std::vector<std::string>{"vaso", "alberello", "giara", "resti", "spighe"} : std::vector<std::string>{"barile", "botte", "vaso", "macerie", "alberello"};
            break;
        case Ruolo::montacarichi:
            fila("lampada", 6, FREDDA, 6, Gruppo::elettrica);
            al_muro("barile", i, d, 0, true), al_muro("fusto", i, d, 0, true), al_muro("fusto", i, d);
            tavolo({"caricatore", "cura"}, false);
            resto = {"botte", "macerie", "barile", "lance", "giara"};
            break;
        case Ruolo::refettorio: {
            fila("lampadario", 5.0f, CALDA, 8, Gruppo::tremula);
            const int quante = std::max(2, r.area() / 22);
            std::vector<Casella> v = celle(i);
            // due file di tavole parallele, dalle due parti della navata
            std::erase_if(v, [&](const Casella& c) { const int l = lx ? c.x - r.x : c.y - r.y, s = lx ? c.y - r.y : c.x - r.x, corto = lx ? r.h : r.w; return l % 3 != 1 || (s != 1 && s != corto - 2); });
            int messe = 0;
            for (const Casella& c : v) if (messe < quante && posa("tavola", c.x, c.y, lx ? 0 : 90)) ++messe;
            tavolo({"pasto", "calice"}, false), tavolo({"pasto"}, false);
            torcia(), torcia();
            al_muro("stendardo", i, d), al_muro("stendardo", i, d);
            if (castello) al_muro("armatura", i, d), al_muro("armatura", i, d);
            resto = {"giara", "botte", "alberello", "vaso", "ciotola", "colonna", "tavola", "spighe"};
            break;
        }
        case Ruolo::cucina: {
            fila("lume", 7, CALDA, 6, Gruppo::elettrica);
            if (al_muro("stufa", i, d)) {
                const Punto p = mappa.oggetti.back().p;
                accendi(p.x + 0.3f * conti::coseno(mappa.oggetti.back().ang), p.y + 0.3f * conti::seno(mappa.oggetti.back().ang), 0.45f, BRACE, 4.2f, Gruppo::tremula);
            }
            tavolo({"pasto", "pasto"}, false);
            for (const Casella& c : celle(i)) if (verso_muro(c.x, c.y) >= 0 && d.si(0.2f) && appendi("pentole", c.x, c.y)) break;
            al_muro("lavabo", i, d), al_muro("botte", i, d, 0, true), al_muro("botte", i, d), al_muro("giara", i, d);
            resto = {"tavola", "ciotola", "giara", "botte", "vaso", "fusto"};
            break;
        }
        case Ruolo::studio:
            fila("lume", 7, CALDA, 5.5f, Gruppo::elettrica);
            tavolo({d.si(0.5f) ? "scrigno" : "calice"}, true);
            al_muro("vaso", i, d, 0, true), al_muro("spighe", i, d, 0, true), al_muro("armatura", i, d), al_muro("alberello", i, d, 0, true), al_muro("stendardo", i, d);
            resto = {"vaso", "tavola", "spighe", "colonna", "alberello", "giara"};
            break;
        case Ruolo::caserma:
            fila("lume", 7, CALDA, 5.5f, Gruppo::elettrica);
            file_di("branda", std::max(3, r.area() / 11));
            al_muro("lavabo", i, d), tavolo({"pasto", "caricatore"}, false);
            resto = {"ciotola", "lance", "giara", "vaso", "tavola", "lavabo", "stendardo"};
            break;
        case Ruolo::celle: {
            fila("lume", 4.5f, {2.3f, 2.3f, 2.2f}, 6.5f, Gruppo::elettrica);
            const std::vector<std::string> dentro_c{"branda", "scheletro", "gabbia_ossa", "ciotola", "ossa", "gabbia", "appeso", "resti", "branda", "ciotola"};
            std::size_t k = static_cast<std::size_t>(d.fino(10));
            // ogni cella chiusa su tre lati è una stanzetta: branda e ciotola, oppure chi c'è rimasto
            for (const Casella& c : celle(i)) {
                int muri = 0;
                for (int f = 0; f < 4; ++f) muri += di(c.x + DX[f], c.y + DY[f]) == -1;
                if (muri < 2) continue;
                const std::string& che = dentro_c[k % dentro_c.size()];
                if (che == "gabbia" || che == "gabbia_ossa" || che == "appeso") { if (appendi(che, c.x, c.y)) ++k; }
                else if (const int f = verso_muro(c.x, c.y); posa(che, c.x, c.y, VERSO[f], che == "branda" ? static_cast<float>(DX[f]) * 0.1f : 0.0f, che == "branda" ? static_cast<float>(DY[f]) * 0.1f : 0.0f)) ++k;
            }
            resto = {"ossa", "ciotola", "resti", "macerie", "giara", "scheletro", "botte"};
            break;
        }
        case Ruolo::laboratorio:
            fila(castello ? "lume" : "lampada", 5.5f, FREDDA, 7, Gruppo::elettrica);
            tavolo({"cura"}, true), tavolo({"calice"}, false);
            al_muro("lavabo", i, d), al_muro("lavabo", i, d), al_muro("fusto", i, d, 0, true), al_muro("fusto", i, d), al_muro("barile", i, d, 0, true);
            for (const Casella& c : celle(i)) if (verso_muro(c.x, c.y) >= 0 && d.si(0.10f) && appendi("gabbia", c.x, c.y)) break;
            resto = {"fusto", "tavolo", "giara", "barile", "lavabo", "colonna", "resti"};
            break;
        case Ruolo::infermeria:
            fila("lume", 6, FREDDA, 6, Gruppo::elettrica);
            file_di("branda", std::max(2, r.area() / 14));
            al_muro("lavabo", i, d), al_muro("lavabo", i, d), tavolo({"cura"}, false);
            resto = {"vaso", "lavabo", "tavola", "giara", "alberello"};
            break;
        case Ruolo::armeria:
            fila(industria, 6, CALDA, 6, Gruppo::elettrica);
            al_muro("lance", i, d), al_muro("lance", i, d), al_muro("armatura", i, d), al_muro("armatura", i, d);
            tavolo({d.si(0.45f) ? "fucile" : d.si(0.7f) ? "mitra" : "rotante"}, false), tavolo({"caricatore", "cartucce"}, false), a_terra("granata", i, d);
            resto = {"stendardo", "botte", "armatura", "fusto", "lance", "barile"};
            break;
        case Ruolo::magazzino:
            fila(industria, 6.5f, CALDA, 7, Gruppo::elettrica);
            for (int k = 0; k < 2 + r.area() / 40; ++k) al_muro("botte", i, d, 0, true), al_muro("fusto", i, d), al_muro("barile", i, d);
            resto = {"botte", "giara", "barile", "fusto", "macerie", "lance", "tavola"};
            break;
        case Ruolo::caldaia:
            fila("lampada", 9, CALDA, 6, Gruppo::elettrica);
            for (int y = r.y; y < r.y + r.h; ++y)
                for (int x = r.x; x < r.x + r.w; ++x)
                    for (int f = 0; f < 4; ++f)
                        if (di(x, y) == -1 && mappa.at(x, y).pelle[static_cast<std::size_t>(f)] == Sup::forno) accendi(static_cast<float>(x) + 0.5f + 0.75f * static_cast<float>(DX[f]), static_cast<float>(y) + 0.5f + 0.75f * static_cast<float>(DY[f]), 0.42f, BRACE, 5.5f, Gruppo::tremula);
            al_muro("stufa", i, d), al_muro("fusto", i, d, 0, true), al_muro("fusto", i, d), al_muro("barile", i, d);
            a_terra("vapore", i, d), a_terra("vapore", i, d);
            resto = {"fusto", "macerie", "botte", "barile", "giara", "tavola"};
            break;
        case Ruolo::cripta:
            torcia(), torcia(), torcia();
            if (r.area() > 60) torcia();
            al_centro(d.si(0.5f) ? "pozzo_secco" : "colonna", i, d);
            a_terra("ossa", i, d), a_terra("scheletro", i, d), a_terra("resti", i, d), al_muro("croce", i, d);
            al_muro("colonna", i, d), al_muro("colonna", i, d);
            for (const Casella& c : celle(i)) if (verso_muro(c.x, c.y) >= 0 && d.si(0.12f) && appendi("gabbia_ossa", c.x, c.y)) break;
            resto = {"ossa", "giara", "macerie", "vaso", "scheletro", "colonna", "resti"};
            break;
        case Ruolo::cortile:
            al_centro("pozzo", i, d);
            for (int k = 0; k < 2 + r.area() / 45; ++k) torcia();
            for (int k = 0; k < 3; ++k) al_muro("alberello", i, d), al_muro("rampicanti", i, d, 0.12f);
            al_muro("stendardo", i, d);
            resto = {"spighe", "botte", "macerie", "alberello", "rampicanti", "giara", "vaso"};
            break;
        case Ruolo::tesoreria:
            torcia(), fila("lume", 8, {1.5f, 1.15f, 0.7f}, 5.5f, Gruppo::elettrica);
            tavolo({d.si(0.4f) ? "corona" : "scrigno"}, false);
            for (const char* che : {"croce", "calice", "scrigno"}) a_terra(che, i, d);
            if (d.si(0.5f)) a_terra("vita", i, d);
            resto = {"vaso", "armatura", "giara", "colonna"};
            break;
        case Ruolo::cabina:
            fila("lampada", 8, FREDDA, 5.5f, Gruppo::elettrica);
            al_muro("fusto", i, d, 0, true), al_muro("barile", i, d), tavolo({"caricatore"}, false), al_muro("lavabo", i, d);
            resto = {"fusto", "botte", "giara", "macerie", "vaso"};
            break;
        case Ruolo::cisterna:
            fila("lampada", 6.0f, {1.35f, 2.0f, 1.9f}, 7.5f, Gruppo::elettrica);
            for (int k = 0; k < 1 + r.area() / 90; ++k) in_acqua("cavo", -0.25f);
            in_acqua("barca", -0.5f), boa(-0.5f);
            if (r.area() > 90) boa(-0.5f), in_acqua("barca", -0.5f);
            al_muro("cima", i, d), al_muro("valvola", i, d), al_muro(d.si(0.5f) ? "remi" : "scafandro", i, d), al_muro("bombole", i, d);
            resto = {"cima", "valvola", "fusto", "botte", "macerie", "remi", "giara"};
            break;
        case Ruolo::pompe:
            fila("lampada", 6.0f, CALDA, 6.5f, Gruppo::elettrica);
            for (int k = 0; k < 1 + r.area() / 45; ++k) if (!al_centro("idrovora", i, d)) al_muro("idrovora", i, d);
            al_muro("valvola", i, d), al_muro("valvola", i, d), al_muro("bombole", i, d), al_muro("fusto", i, d, 0, true);
            if (d.si(0.5f)) in_acqua("cavo", -0.25f);
            resto = {"valvola", "fusto", "cima", "barile", "macerie", "lavabo"};
            break;
        case Ruolo::stazione: {
            fila("lampada", 6.0f, {1.75f, 1.45f, 1.0f}, 7.5f, Gruppo::elettrica);
            segnaletica(i, d);
            al_muro("panca", i, d), al_muro("valigie", i, d), al_muro("panca", i, d), al_muro("carrello", i, d);
            if (al_centro("lampione", i, d)) { const Punto p = mappa.oggetti.back().p; accendi(p.x, p.y, 1.0f, CALDA, 4.6f, Gruppo::elettrica); }
            if (d.si(0.6f)) al_muro("gru_idrica", i, d);
            resto = {"panca", "valigie", "fusto", "carrello", "vaso", "botte", "macerie"};
            break;
        }
        case Ruolo::rimessa:
            fila("lampada", 6.0f, CALDA, 6.5f, Gruppo::elettrica);
            segnaletica(i, d);
            al_muro("respingente", i, d), al_muro("gru_idrica", i, d), al_muro("carrello", i, d), al_muro("fusto", i, d, 0, true);
            resto = {"carrello", "fusto", "barile", "valigie", "macerie", "respingente"};
            break;
        case Ruolo::arena:
            // si combatte girando in tondo: il centro resta sgombro, il corredo sta lungo i muri
            fila(castello ? "lampadario" : "lampada", 5.0f, castello ? CALDA : FREDDA, 8.5f, castello ? Gruppo::tremula : Gruppo::elettrica);
            if (castello) {
                for (int k = 0; k < 4; ++k) torcia();
                for (int k = 0; k < 4; ++k) al_muro("armatura", i, d), al_muro(k % 2 ? "lance" : "stendardo", i, d);
                resto = {"vaso", "lance", "giara", "armatura"};
            } else if (q_ == Quartiere::bunker) {
                file_di("branda", 4);
                for (int k = 0; k < 3; ++k) al_muro("lavabo", i, d), al_muro("fusto", i, d);
                for (int k = 0; k < 3; ++k) for (const Casella& c : celle(i)) if (verso_muro(c.x, c.y) >= 0 && d.si(0.10f) && appendi("gabbia", c.x, c.y)) break;
                resto = {"fusto", "lavabo", "resti", "giara"};
            } else if (q_ == Quartiere::scalo) {
                segnaletica(i, d);
                for (int k = 0; k < 2; ++k) al_muro("panca", i, d), al_muro("valigie", i, d), al_muro("carrello", i, d), al_muro("gru_idrica", i, d);
                resto = {"valigie", "fusto", "panca", "carrello"};
            } else if (q_ == Quartiere::cisterne) {
                boa(-0.25f), boa(-0.25f), in_acqua("barca", -0.25f);
                for (int k = 0; k < 2; ++k) al_muro("scafandro", i, d), al_muro("bombole", i, d), al_muro("remi", i, d), al_muro("valvola", i, d);
                resto = {"cima", "bombole", "fusto", "valvola"};
            } else {
                for (int y = r.y - 1; y <= r.y + r.h; ++y)
                    for (int x = r.x - 1; x <= r.x + r.w; ++x)
                        for (int f = 0; f < 4; ++f)
                            if (di(x, y) < 0 && mappa.at(x, y).pelle[static_cast<std::size_t>(f)] == Sup::forno && dentro(x + DX[f], y + DY[f]) && di(x + DX[f], y + DY[f]) == i)
                                accendi(static_cast<float>(x) + 0.5f + 0.75f * static_cast<float>(DX[f]), static_cast<float>(y) + 0.5f + 0.75f * static_cast<float>(DY[f]), 0.45f, BRACE, 4.4f, Gruppo::tremula);
                for (int k = 0; k < 4; ++k) al_muro("barile", i, d), al_muro("fusto", i, d);
                a_terra("vapore", i, d);
                resto = {"fusto", "macerie", "botte", "stufa"};
            }
            for (int k = 0; k < 5; ++k) al_muro("caricatore", i, d);
            for (int k = 0; k < 2; ++k) al_muro("cartucce", i, d), al_muro("cura", i, d), al_muro("granata", i, d);
            break;
        default: break;
    }
    // si riempie fino a un oggetto ogni quattro celle e mezza, alternando i pezzi
    const int voluti = static_cast<int>(celle(i, false).size()) * 2 / 9 + 1;
    for (std::size_t k = static_cast<std::size_t>(d.fino(4)), prove = 0; quanti(i) < voluti && prove < 60 && !resto.empty(); ++k, ++prove) {
        const std::string& che = resto[k % resto.size()];
        if (che == "tavolo") tavolo({d.si(0.5f) ? "pasto" : "caricatore"}, false);
        else if (che == "tavola") al_centro(che, i, d);
        else if (che == "ossa" || che == "resti" || che == "scheletro" || che == "macerie" || che == "ciotola") a_terra(che, i, d);
        else al_muro(che, i, d, che == "rampicanti" ? 0.12f : 0.0f, prove < 6 && d.si(0.4f));
    }
    if (n.ruolo != Ruolo::cortile && d.si(0.7f)) {
        const auto [x, y] = punto(static_cast<float>(lungo) * 0.5f);
        accendi(x, y, 1.0f, ROSSA, 5.5f, Gruppo::emergenza);
    }
}

void Livello::arreda_corridoio(int i, Dado& d) {
    Nodo& n = nodi_[static_cast<std::size_t>(i)];
    const Rett r = n.r;
    const bool lx = r.w > r.h;
    const int lungo = lx ? r.w : r.h, largo = lx ? r.h : r.w;
    // lumi sull'asse, uno ogni cinque o sei celle
    const int quanti_lumi = std::max(1, (lungo + 2) / 6);
    const bool ind = q_ == Quartiere::officine || q_ == Quartiere::cisterne || q_ == Quartiere::scalo;
    const char* che = ind ? "lampada" : "lume";
    for (int k = 0; k < quanti_lumi; ++k) {
        const float l = static_cast<float>(lungo) * (static_cast<float>(k) + 0.5f) / static_cast<float>(quanti_lumi), m = static_cast<float>(largo) * 0.5f;
        const float x = static_cast<float>(r.x) + (lx ? l : m), y = static_cast<float>(r.y) + (lx ? m : l);
        const Cella& c = mappa.at(static_cast<int>(x), static_cast<int>(y));
        const float t = c.c + c.rialzo;
        mappa.oggetti.push_back({che, {x, y, ind ? t - 0.02f : t - APPESO}, 0});
        accendi(x, y, ind ? t - 0.42f : t - 0.34f, k % 3 == 2 ? FREDDA : CALDA, 5.2f, Gruppo::elettrica);
        if (k % 2 == 0) accendi(x, y, 0.9f, ROSSA, 5.0f, Gruppo::emergenza);
    }
    // ogni corridoio ha il suo corredo, diverso da quelli a cui è attaccato
    static const std::vector<std::vector<std::string>> CORREDI[] = {
        {{"armatura", "stendardo", "vaso"}, {"alberello", "vaso", "giara"}, {"botte", "giara", "resti"}, {"ossa", "macerie", "giara", "scheletro"}, {"piantana", "colonna", "spighe"}},
        {{"fusto", "barile", "vaso"}, {"alberello", "vaso", "spighe"}, {"lavabo", "fusto", "ciotola"}, {"stendardo", "giara", "vaso"}, {"botte", "macerie", "barile"}},
        {{"fusto", "barile", "macerie"}, {"botte", "giara", "fusto"}, {"macerie", "vapore", "barile"}, {"lance", "botte", "giara"}, {"lavabo", "giara", "barile"}},
        {{"valvola", "fusto", "cima"}, {"scafandro", "bombole", "vaso"}, {"remi", "botte", "cima"}, {"macerie", "valvola", "giara"}, {"lavabo", "barile", "bombole"}},
        {{"panca", "valigie", "vaso"}, {"fusto", "carrello", "macerie"}, {"valigie", "botte", "giara"}, {"alberello", "panca", "spighe"}, {"barile", "fusto", "valigie"}}};
    segnaletica(i, d);
    const auto& corredi = CORREDI[static_cast<std::size_t>(q_)];
    std::size_t quale = static_cast<std::size_t>(d.fino(static_cast<int>(corredi.size())));
    auto usato = [&](std::size_t k) {
        for (const Lato& l : lati_)
            if (l.a == i || l.b == i)
                if (const Nodo& v = nodi_[static_cast<std::size_t>(l.altro(i))]; v.corridoio && l.altro(i) < i && v.premio == -1 - static_cast<int>(k)) return true;
        return false;
    };
    for (std::size_t k = 0; k < corredi.size() && usato(quale); ++k) quale = (quale + 1) % corredi.size();
    n.premio = -1 - static_cast<int>(quale);                // solo un appunto, per i corridoi che seguono
    const auto& corredo = corredi[quale];
    const int voluti = static_cast<int>(celle(i, false).size()) * 2 / 9 + 1;
    for (std::size_t k = 0, prove = 0; quanti(i) < voluti && prove < 40; ++k, ++prove) {
        const std::string& q = corredo[k % corredo.size()];
        if (q == "ossa" || q == "resti" || q == "scheletro" || q == "macerie" || q == "ciotola" || q == "vapore") a_terra(q, i, d);
        else if (al_muro(q, i, d) && q == "piantana") {
            const Punto p = mappa.oggetti.back().p;
            accendi(p.x, p.y, 0.95f, CANDELA, 4.0f, Gruppo::tremula);
        }
    }
}

void Livello::arreda() {
    mappa.completa();
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        Dado d(flusso(100 + static_cast<int>(i)).intero());
        if (nodi_[i].corridoio) arreda_corridoio(static_cast<int>(i), d);
        else arreda_sala(static_cast<int>(i), d);
        const Rett r = nodi_[i].r;
        mappa.sale.push_back({nome(nodi_[i].ruolo), r.x, r.y, r.w, r.h});
    }
    mappa.ambiente = q_ == Quartiere::officine ? std::array{0.095f, 0.095f, 0.115f} : q_ == Quartiere::cisterne ? std::array{0.085f, 0.115f, 0.125f} : q_ == Quartiere::scalo ? std::array{0.110f, 0.100f, 0.100f} : std::array{0.10f, 0.10f, 0.12f};
    mappa.luna_colore = {0.55f, 0.72f, 1.15f}, mappa.luna = {0.34f, 0.22f, 0.91f};
    // si comincia dove la prima sala si vede meglio, con una porta davanti
    const Mappa::Vista v = inquadra(inizio_, 5.0f);
    mappa.partenza = v.p, mappa.partenza_ang = v.ang;
    if (v.p.x > 0) stato(static_cast<int>(v.p.x), static_cast<int>(v.p.y)) = riservata;
}

// --- presidio ---------------------------------------------------------------------------------------------------------

void Livello::presidio() {
    Dado d = flusso(8);
    const auto passi = passi_da_partenza();
    const Punto occhi{mappa.partenza.x, mappa.partenza.y, 0.7f};
    auto lecita = [&](const Casella& c) {
        return passi[static_cast<std::size_t>(c.y * w_ + c.x)] >= 9 && !mappa.vede(occhi, {static_cast<float>(c.x) + 0.5f, static_cast<float>(c.y) + 0.5f, 0.6f});
    };
    auto centro = [&](const Casella& c) { const Cella& k = mappa.at(c.x, c.y); return Punto{static_cast<float>(c.x) + 0.5f, static_cast<float>(c.y) + 0.5f, k.soletta() ? k.s1 : k.f}; };
    const auto grado = static_cast<float>(rich_.grado);
    auto mestiere = [&](const Nodo& n) {
        const float v = d.uno(), z = std::max(0.0f, static_cast<float>(n.zona) * 0.08f + grado * 0.045f + 0.0025f * static_cast<float>(rich_.dosi.scelti - 100));
        if (quieta(n) && v > 0.25f) return n.ruolo == Ruolo::laboratorio || n.ruolo == Ruolo::cripta ? Tipo::mutante : Tipo::guardia;
        switch (n.ruolo) {
            case Ruolo::laboratorio: return v < 0.62f ? Tipo::mutante : v < 0.85f ? Tipo::ss : Tipo::ufficiale;
            case Ruolo::cripta: return v < 0.70f ? Tipo::mutante : Tipo::guardia;
            case Ruolo::studio: return v < 0.60f ? Tipo::ufficiale : Tipo::guardia;
            case Ruolo::armeria: case Ruolo::caserma: return v < 0.35f + z ? Tipo::ss : Tipo::guardia;
            default: return v < 0.10f + z ? Tipo::ss : v < 0.17f + z * 1.4f ? Tipo::ufficiale : Tipo::guardia;
        }
    };
    // verso la porta più vicina: chi presidia guarda da dove si entra
    auto verso_porta = [&](const Nodo& n, const Casella& c) {
        float meglio = 1e9f, a = 0;
        for (int e : n.passaggi)
            for (const Casella& p : lati_[static_cast<std::size_t>(e)].varco)
                if (const float q = conti::ipotenusa(static_cast<float>(p.x - c.x), static_cast<float>(p.y - c.y)); q < meglio) meglio = q, a = conti::angolo(static_cast<float>(p.y - c.y), static_cast<float>(p.x - c.x)) / GRADI;
        return std::round(a / 15.0f) * 15.0f * GRADI;
    };
    auto metti = [&](int i, Tipo t, bool rinforzo) {
        std::vector<Casella> v = celle(i, false);
        std::erase_if(v, [&](const Casella& c) { const Cella& k = mappa.at(c.x, c.y); return stato(c.x, c.y) == piena || stato(c.x, c.y) == riservata || k.tondo || k.f > 0.3f || passi[static_cast<std::size_t>(c.y * w_ + c.x)] < 0 || (!rinforzo && !lecita(c)); });
        float voto = -1e9f;
        Casella scelta;
        for (const Casella& c : v) {
            float q = d.fra(0, 2.5f) + (mappa.at(c.x, c.y).soletta() ? 1.8f : 0.0f);
            for (const Posto& p : mappa.posti) if (const float l = conti::ipotenusa(p.p.x - static_cast<float>(c.x) - 0.5f, p.p.y - static_cast<float>(c.y) - 0.5f); l < 5.0f) q -= (5.0f - l) * 0.8f + (l < 1.2f ? 50.0f : 0.0f);
            for (const Oggetto& o : mappa.oggetti) if (ferma(o.tipo) && conti::ipotenusa(o.p.x - static_cast<float>(c.x) - 0.5f, o.p.y - static_cast<float>(c.y) - 0.5f) < 1.5f) q += 0.25f;       // vicino a un riparo
            if (q > voto) voto = q, scelta = c;
        }
        if (voto < -20.0f) return false;
        Posto p;
        p.tipo = t, p.p = centro(scelta), p.ang = verso_porta(nodi_[static_cast<std::size_t>(i)], scelta), p.rinforzo = rinforzo;
        mappa.posti.push_back(p);
        if (stato(scelta.x, scelta.y) == libera) stato(scelta.x, scelta.y) = usata;
        return true;
    };
    int cancello = -1, cani = 0;
    const float folla = 0.01f * static_cast<float>(rich_.dosi.nemici), branco = 0.01f * static_cast<float>(rich_.dosi.cani);
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        const Nodo& n = nodi_[i];
        if (n.corridoio || n.segreto || static_cast<int>(i) == inizio_ || n.ruolo == Ruolo::arena || !tocca(static_cast<int>(i))) continue;
        const int spazio = static_cast<int>(celle(static_cast<int>(i), false).size());
        int quante = static_cast<int>(static_cast<float>(spazio) / (quieta(n) ? 40.0f : 29.0f) * (1.0f + 0.07f * grado) * folla + d.fra(0.0f, 0.9f) * std::min(1.0f, folla)) + (n.premio > 0 && folla > 0 ? 1 : 0);        // si entra piano, poi si fa sul serio
        if (a_mano_ && folla > 0) quante = std::max(1, quante);                               // chi l'ha chiesto vuole vederne
        else if (n.premio <= 0 && d.si(quieta(n) ? 0.30f : 0.14f)) quante = 0;                   // ogni tanto si respira
        const float posto = std::max(1.0f, folla);
        quante = std::min({quante, static_cast<int>(static_cast<float>(quieta(n) ? 2 : 4) * posto), static_cast<int>(static_cast<float>(spazio / 9 + 1) * posto)});
        for (int k = 0; k < quante; ++k) {
            Tipo t = k == 0 && n.premio > 0 && n.zona > 0 ? Tipo::ufficiale : mestiere(n);
            if (rich_.dosi.scelti < 100 && (t == Tipo::ss || t == Tipo::ufficiale) && d.fino(100) >= rich_.dosi.scelti) t = Tipo::guardia;
            metti(static_cast<int>(i), t, false);
        }
        // il cane sta con gli uomini: canile in caserma e in cortile, ogni tanto altrove; mai nelle prime sale
        const float canile = n.ruolo == Ruolo::cortile ? 0.45f : n.ruolo == Ruolo::caserma || n.ruolo == Ruolo::celle ? 0.32f : n.ruolo == Ruolo::magazzino ? 0.15f : 0.05f;
        if (!quieta(n) && quante > 0 && quante < 4 && cani < (1 + rich_.grandezza) * std::max(100, rich_.dosi.cani) / 100 && d.si(std::max(canile * branco, 0.0035f * static_cast<float>(rich_.dosi.cani - 100)))) cani += metti(static_cast<int>(i), Tipo::cane, false);
    }
    // ronde: da un corridoio alla sala accanto e ritorno, solo per porte senza serratura
    int ronde = 0;
    for (std::size_t e = 0; e < lati_.size() && ronde < static_cast<int>(static_cast<float>(2 + rich_.grandezza) * folla); ++e) {
        const Lato& l = lati_[e];
        if (!tocca(l.a) || !tocca(l.b)) continue;
        if (l.serra != Serra::nessuna || l.varco.empty() || (l.tipo != Lato::porta && l.tipo != Lato::arco)) continue;
        const int a = nodi_[static_cast<std::size_t>(l.a)].corridoio ? l.a : l.b, b = l.altro(a);
        if (!nodi_[static_cast<std::size_t>(a)].corridoio || a == inizio_ || b == inizio_ || !d.si(0.30f)) continue;
        std::vector<Punto> giro;
        for (int q : {a, b}) {
            std::vector<Casella> v = celle(q, false);
            std::erase_if(v, [&](const Casella& c) { const Cella& k = mappa.at(c.x, c.y); return stato(c.x, c.y) == piena || k.tondo || k.f > 0.3f || k.soletta() || !lecita(c); });
            if (v.size() < 4) break;
            giro.push_back(centro(d.uno_di(v)));
            if (q == a) giro.push_back(centro(d.uno_di(v)));
        }
        if (giro.size() < 3) continue;
        Posto p;
        p.tipo = d.si(0.18f + 0.1f * static_cast<float>(nodi_[static_cast<std::size_t>(a)].zona)) ? Tipo::ss : Tipo::guardia, p.p = giro[0], p.ronda = giro;
        if (std::any_of(mappa.posti.begin(), mappa.posti.end(), [&](const Posto& q) { return conti::ipotenusa(q.p.x - p.p.x, q.p.y - p.p.y) < 1.0f; })) continue;
        mappa.posti.push_back(p), ++ronde;
    }
    if (capo()) comandante();
    if (!rich_.nemesi.empty()) {                            // chi ti cerca ha chiesto lui questo turno: sta oltre la prima serratura
        std::vector<int> sale;
        for (std::size_t i = 0; i < nodi_.size(); ++i) if (const Nodo& n = nodi_[i]; !n.corridoio && !n.segreto && n.zona > 0 && n.ruolo != Ruolo::arena && static_cast<int>(i) != fine_) sale.push_back(static_cast<int>(i));
        d.mescola(sale);
        for (int i : sale) if (metti(i, Tipo::ufficiale, false)) { mappa.posti.back().chi = rich_.nemesi, mappa.posti.back().grado = rich_.nemesi_grado; break; }
    }
    mappa.presidio = static_cast<int>(mappa.posti.size());
    // quando la saracinesca si alza, da dietro arriva qualcuno
    for (const Lato& l : lati_)
        if (l.tipo == Lato::cancello && cancello < 0) cancello = nodi_[static_cast<std::size_t>(l.a)].zona > nodi_[static_cast<std::size_t>(l.b)].zona ? l.a : l.b;
    if (cancello >= 0 && soli_.empty() && folla > 0) metti(cancello, Tipo::ss, true), metti(cancello, Tipo::guardia, true);
}

// Nell'arena chi comanda sta in fondo, di fronte all'entrata, con spazio intorno. Il primario ha i suoi lungo i muri: dormono finché non li chiama
void Livello::comandante() {
    Dado d = flusso(13);
    const Nodo& n = nodi_[static_cast<std::size_t>(fine_)];
    std::vector<Casella> porte;
    for (int e : n.passaggi) for (const Casella& p : lati_[static_cast<std::size_t>(e)].varco) porte.push_back(p);
    auto dalle_porte = [&](const Casella& c) { float v = 1e9f; for (const Casella& p : porte) v = std::min(v, conti::ipotenusa(static_cast<float>(p.x - c.x), static_cast<float>(p.y - c.y))); return v; };
    auto larga = [&](const Casella& c, int quanto) {
        for (int y = -quanto; y <= quanto; ++y) for (int x = -quanto; x <= quanto; ++x) if (!dentro(c.x + x, c.y + y) || di(c.x + x, c.y + y) != fine_ || stato(c.x + x, c.y + y) == piena) return false;
        return true;
    };
    auto guarda = [&](const Casella& c) {
        const auto q = std::min_element(porte.begin(), porte.end(), [&](const Casella& a, const Casella& b) { return conti::ipotenusa(static_cast<float>(a.x - c.x), static_cast<float>(a.y - c.y)) < conti::ipotenusa(static_cast<float>(b.x - c.x), static_cast<float>(b.y - c.y)); });
        return q == porte.end() ? 0.0f : std::round(conti::angolo(static_cast<float>(q->y - c.y), static_cast<float>(q->x - c.x)) / GRADI / 15.0f) * 15.0f * GRADI;
    };
    float voto = -1;
    Casella scelta;
    for (const Casella& c : celle(fine_, false)) if (larga(c, 1)) if (const float v = std::min(10.0f, dalle_porte(c)) + (larga(c, 2) ? 1.5f : 0.0f) + d.fra(0, 1.0f); v > voto) voto = v, scelta = c;
    if (voto < 0) return;                                   // se ne accorge il controllo
    Posto p;
    p.tipo = q_ == Quartiere::castello ? Tipo::castellano : q_ == Quartiere::bunker ? Tipo::primario : q_ == Quartiere::officine ? Tipo::fonditore : q_ == Quartiere::cisterne ? Tipo::palombaro : Tipo::capostazione;
    p.p = {static_cast<float>(scelta.x) + 0.5f, static_cast<float>(scelta.y) + 0.5f, mappa.at(scelta.x, scelta.y).f}, p.ang = guarda(scelta), p.chi = rich_.capo, p.grado = rich_.grado;
    mappa.posti.push_back(p);
    stato(scelta.x, scelta.y) = usata;
    if (q_ != Quartiere::bunker) return;
    std::vector<Casella> v = celle(fine_, false);
    std::erase_if(v, [&](const Casella& c) { return stato(c.x, c.y) == piena || stato(c.x, c.y) == riservata || mappa.at(c.x, c.y).f > 0.1f || dalle_porte(c) < 3.5f || conti::ipotenusa(static_cast<float>(c.x - scelta.x), static_cast<float>(c.y - scelta.y)) < 2.0f; });
    for (int k = 0; k < 4 + rich_.grado / 3 && !v.empty(); ++k) {
        float meglio = -1e9f;
        std::size_t quale = 0;
        for (std::size_t j = 0; j < v.size(); ++j) {        // lontani fra loro, vicino ai muri
            float q = d.fra(0, 1.0f) + (verso_muro(v[j].x, v[j].y) >= 0 ? 2.5f : 0.0f), vicino = 6.0f;
            for (const Posto& o : mappa.posti) vicino = std::min(vicino, conti::ipotenusa(o.p.x - static_cast<float>(v[j].x) - 0.5f, o.p.y - static_cast<float>(v[j].y) - 0.5f));
            if (q += vicino; q > meglio) meglio = q, quale = j;
        }
        Posto m;
        m.tipo = Tipo::mutante, m.dorme = true, m.p = {static_cast<float>(v[quale].x) + 0.5f, static_cast<float>(v[quale].y) + 0.5f, mappa.at(v[quale].x, v[quale].y).f}, m.ang = guarda(v[quale]);
        stato(v[quale].x, v[quale].y) = usata, mappa.posti.push_back(m), v.erase(v.begin() + static_cast<std::ptrdiff_t>(quale));
    }
}

// --- dotazioni e casse ------------------------------------------------------------------------------------------------

void Livello::dotazioni() {
    Dado d = flusso(11);
    auto nodo_di = [&](const Posto& p) { return di(static_cast<int>(p.p.x), static_cast<int>(p.p.y)); };
    std::vector<std::size_t> capi;
    for (std::size_t k = gia_; k < mappa.posti.size(); ++k) {
        Posto& p = mappa.posti[k];
        const int n = nodo_di(p);
        if (p.chi.empty()) p.grado = rich_.grado;           // un presidio più forte ha uomini che conoscono meglio il mestiere
        p.addosso = inventario(p.tipo, (n >= 0 ? nodi_[static_cast<std::size_t>(n)].zona : 1) + rich_.grado / 2, d);
        if (officina::capo(p.tipo)) p.addosso = {"scrigno", "scrigno", "cura", "modulo"};
        if (!p.chi.empty() && p.tipo == Tipo::ufficiale) p.addosso.insert(p.addosso.end(), {"scrigno", "modulo"});
        if (p.tipo == Tipo::ufficiale && !p.rinforzo) capi.push_back(k);
        // chi comanda nella stanza di una chiave a volte se la tiene in tasca, e si vede
        if (n < 0 || p.tipo != Tipo::ufficiale || p.rinforzo) continue;
        Nodo& s = nodi_[static_cast<std::size_t>(n)];
        if ((s.premio != 1 && s.premio != 2) || !d.si(0.5f)) continue;
        const std::string che = s.premio == 1 ? "chiave_oro" : "chiave_argento";
        if (std::erase_if(mappa.oggetti, [&](const Oggetto& o) { return o.tipo == che; })) p.addosso.push_back(che);
    }
    if (!capi.empty()) mappa.posti[d.uno_di(capi)].addosso.emplace_back("mappa");
}

// Le casse sono le scelte del livello: due in vista, di cui una dietro la prima serratura, e una per ogni segreto
void Livello::casse() {
    Dado d = flusso(12);
    auto metti = [&](const char* che, auto&& buona) {
        std::vector<int> sale;
        for (std::size_t i = 0; i < nodi_.size(); ++i) if (static_cast<int>(i) != inizio_ && !nodi_[i].corridoio && tocca(static_cast<int>(i)) && buona(nodi_[i])) sale.push_back(static_cast<int>(i));
        d.mescola(sale);
        auto voto = [&](int i) {                            // prima le sale adatte; mai due casse nella stessa
            const Nodo& n = nodi_[static_cast<std::size_t>(i)];
            for (const Oggetto& o : mappa.oggetti) if (o.tipo.starts_with("cassa") && di(static_cast<int>(o.p.x), static_cast<int>(o.p.y)) == i) return 9;
            return n.ruolo == Ruolo::armeria ? 0 : n.ruolo == Ruolo::magazzino || n.ruolo == Ruolo::caserma || n.ruolo == Ruolo::cabina ? 1 : n.ruolo == Ruolo::cortile ? 3 : 2;
        };
        std::stable_sort(sale.begin(), sale.end(), [&](int a, int b) { return voto(a) < voto(b); });
        for (int i : sale) if (voto(i) < 9 && (al_muro(che, i, d, 0, true) || al_muro(che, i, d))) return true;
        return false;
    };
    metti("cassa1", [](const Nodo& n) { return n.zona == 0 && !n.segreto; }) || metti("cassa1", [](const Nodo& n) { return !n.segreto; });
    metti("cassa2", [](const Nodo& n) { return n.zona > 0 && !n.segreto; }) || metti("cassa2", [](const Nodo& n) { return !n.segreto; });
    if (rich_.grandezza > 2) metti(d.si(0.6f) ? "cassa1" : "cassa2", [](const Nodo& n) { return n.zona > 0 && !n.segreto; });
    if (rich_.carattere == Indole::arsenale) metti("cassa2", [](const Nodo& n) { return n.zona > 0 && !n.segreto; });
    for (bool prima = true; metti(prima ? "cassa3" : "cassa2", [](const Nodo& n) { return n.segreto; }); prima = false) {}
}

// --- bottino ----------------------------------------------------------------------------------------------------------

void Livello::bottino() {
    Dado d = flusso(9);
    auto dove = [&](const Punto& p) { return di(static_cast<int>(p.x), static_cast<int>(p.y)); };
    auto conta = [&](int zona, auto&& buono) {
        int v = 0;
        for (const Oggetto& o : mappa.oggetti) if (const int n = dove(o.p); n >= 0 && nodi_[static_cast<std::size_t>(n)].zona == zona && !nodi_[static_cast<std::size_t>(n)].segreto) v += buono(o.tipo);
        return v;
    };
    // vicoli ciechi: nessuno senza una ricompensa
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        const Nodo& n = nodi_[i];
        if (static_cast<int>(i) == inizio_ || n.premio > 0 || n.segreto || !tocca(static_cast<int>(i)) || std::count_if(n.passaggi.begin(), n.passaggi.end(), [this](int e) { return lati_[static_cast<std::size_t>(e)].tipo != Lato::segreto; }) > 1) continue;
        const char* dono = d.si(0.40f) ? "croce" : d.si(0.5f) ? "calice" : "caricatore";
        for (int k = 0; k < 12 && !a_terra(dono, static_cast<int>(i), d); ++k) {}
    }
    // ciò che il carattere del piano promette sulla mappa: metà già nella prima zona, il resto più in fondo
    auto spargi = [&](const std::vector<const char*>& che) {
        std::vector<int> sale;
        for (std::size_t i = 0; i < nodi_.size(); ++i) if (!nodi_[i].corridoio && !nodi_[i].segreto && static_cast<int>(i) != inizio_) sale.push_back(static_cast<int>(i));
        for (std::size_t k = 0; k < che.size() && !sale.empty(); ++k) for (int prove = 0; prove < 20 && !a_terra(che[k], d.uno_di(sale), d); ++prove) {}
    };
    if (rich_.carattere == Indole::arsenale) spargi({"caricatore", "cartucce", "granata", "caricatore", "cartucce", "granata"});
    if (rich_.carattere == Indole::corsia) spargi({"cura", "siero", "cura", "cura", "siero", "vita"});
    if (rich_.carattere == Indole::caveau) spargi({"scrigno", "calice", "scrigno", "calice", "scrigno", "corona"});
    // colpi e cure zona per zona: chi arriva a una serratura ha potuto trovare di che continuare
    for (int z = 0; z <= serrature_; ++z) {
        std::vector<int> sale;
        int nemici = 0;
        for (std::size_t i = 0; i < nodi_.size(); ++i)
            if (nodi_[i].zona == z && !nodi_[i].segreto && tocca(static_cast<int>(i)))
                for (int k = 0; k < (nodi_[i].corridoio ? 1 : 3); ++k) sale.push_back(static_cast<int>(i));
        if (sale.empty()) continue;
        for (const Posto& p : mappa.posti) if (const int n = dove(p.p); n >= 0 && nodi_[static_cast<std::size_t>(n)].zona == z) ++nemici;
        const int colpi = conta(z, [](const std::string& t) { return t == "caricatore" || t == "munizioni"; }), cure = conta(z, [](const std::string& t) { return t == "cura" || t == "medicina" ? 3 : t == "pasto" ? 1 : 0; });
        // lungo i muri, dove si va a guardare; al centro intralciano la vista
        auto deponi = [&](const char* che) {
            const std::vector<Casella> v = celle(d.uno_di(sale));
            if (v.empty()) return false;
            Casella c = d.uno_di(v);
            for (int k = 0; k < 4 && verso_muro(c.x, c.y) < 0; ++k) c = d.uno_di(v);
            const float giu = d.fra(-0.15f, 0.15f), lato = d.fra(-0.15f, 0.15f);
            return posa(che, c.x, c.y, static_cast<float>(d.fino(24) * 15), lato, giu);
        };
        // metà della scorta sta a terra, l'altra metà addosso a chi la difende
        for (int k = colpi, prove = 0; k < 1 + (nemici * 5 + 8) / SERBATOIO && prove < 60; ++prove) k += deponi("caricatore");
        for (int prove = 0; d.si(0.7f) && prove < 12 && !deponi("cartucce"); ++prove) {}
        for (int prove = 0; d.si(0.45f) && prove < 12 && !deponi("granata"); ++prove) {}
        for (int k = cure, prove = 0, volute = 2 + nemici * 4 / 5; k < volute && prove < 60; ++prove) {
            const bool grande = volute - k >= 3 && d.si(0.6f);
            if (deponi(grande ? "cura" : "pasto")) k += grande ? 3 : 1;
        }
    }
}

// I pezzi da raccolta stanno dove si fatica ad arrivare; un capo di vestiario, dove si dorme o dove si tengono le armi. Un flusso a parte: il resto della mappa non si muove
void Livello::preziosi() {
    Dado d = flusso(14);
    auto metti = [&](const char* che, int i) { for (int k = 0; k < 10; ++k) if (k < 5 ? al_muro(che, i, d) : a_terra(che, i, d)) return true; return false; };
    std::vector<int> lontane, armi;
    for (std::size_t k = 0; k < nodi_.size(); ++k) {
        const Nodo& n = nodi_[k];
        const int i = static_cast<int>(k);
        if (n.corridoio || i == inizio_ || !tocca(i)) continue;
        if (n.segreto) { if (d.si(0.55f)) metti("reperto", i); continue; }
        if (n.zona > 0) lontane.push_back(i);
        if (n.ruolo == Ruolo::caserma || n.ruolo == Ruolo::armeria || n.ruolo == Ruolo::cabina) armi.push_back(i);
    }
    d.mescola(lontane), d.mescola(armi);
    const int quanti_r = rich_.carattere == Indole::caveau ? 2 : d.si(0.14f + 0.08f * static_cast<float>(rich_.grandezza)) ? 1 : 0;
    for (std::size_t k = 0; k < lontane.size() && static_cast<int>(k) < quanti_r; ++k) metti("reperto", lontane[k]);
    if (!armi.empty() && d.si(rich_.carattere == Indole::arsenale ? 0.8f : 0.35f)) metti("veste", armi[0]);
}

// Le dosi si applicano alla fine: si toglie a sorte, o si aggiunge dove c'è posto. Le chiavi non si toccano mai
void Livello::dosa() {
    Dado d = flusso(15);
    const Dosi& q = rich_.dosi;
    std::vector<int> sale;
    for (std::size_t i = 0; i < nodi_.size(); ++i) if (!nodi_[i].corridoio && static_cast<int>(i) != inizio_ && !nodi_[i].segreto && tocca(static_cast<int>(i))) sale.push_back(static_cast<int>(i));
    auto regola = [&](int dose, auto&& buono, const std::vector<const char*>& che, bool muro) {
        const auto quanti_c = std::count_if(mappa.oggetti.begin(), mappa.oggetti.end(), [&](const Oggetto& o) { return buono(o.tipo); });
        if (dose < 100) { std::erase_if(mappa.oggetti, [&](const Oggetto& o) { return buono(o.tipo) && d.fino(100) >= dose; }); return; }
        if (dose == 100 || sale.empty()) return;
        const int piu = std::max(1, static_cast<int>(quanti_c) * (dose - 100) / 100);
        for (int k = 0, prove = 0; k < piu && prove < piu * 12; ++prove) { const char* c = d.uno_di(che); const int i = d.uno_di(sale); k += muro ? al_muro(c, i, d) : a_terra(c, i, d); }
    };
    regola(q.colpi, [](const std::string& t) { return t == "caricatore" || t == "cartucce" || t == "granata"; }, {"caricatore", "caricatore", "cartucce", "granata"}, false);
    regola(q.cure, [](const std::string& t) { return t == "cura" || t == "pasto" || t == "siero" || t == "vita"; }, {"cura", "pasto", "pasto", "siero"}, false);
    regola(q.tesori, [](const std::string& t) { return t == "croce" || t == "calice" || t == "scrigno" || t == "corona" || t == "reperto"; }, {"croce", "croce", "calice", "calice", "scrigno", "reperto"}, false);
    regola(q.casse, [](const std::string& t) { return t.starts_with("cassa"); }, {"cassa1", "cassa2"}, true);
    if (q.luci != 100) for (Luce& l : mappa.luci) { const float k = 0.01f * static_cast<float>(q.luci); l.r *= k, l.g *= k, l.b *= k; }
}

// Nessun tratto di più di otto celle senza niente: dove manca qualcosa si aggiunge un pezzo adatto alla sala
void Livello::colma() {
    Dado d = flusso(10);
    for (int giro = 0; giro < 40; ++giro) {
        std::vector<int> v(di_.size(), -1), coda;
        auto segna = [&](int x, int y) { if (int& q = v[static_cast<std::size_t>(y * w_ + x)]; q < 0) q = 0, coda.push_back(y * w_ + x); };
        for (const Oggetto& o : mappa.oggetti) if (o.p.z < 1.2f && o.tipo != "lume" && o.tipo != "lampada" && o.tipo != "lampadario" && o.tipo != "pentole" && !o.tipo.starts_with("gabbia") && o.tipo != "appeso") segna(static_cast<int>(o.p.x), static_cast<int>(o.p.y));
        for (const Posto& p : mappa.posti) segna(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
        for (int y = 1; y < h_ - 1; ++y) for (int x = 1; x < w_ - 1; ++x) if (di(x, y) == -2 || (di(x, y) >= 0 && mappa.at(x, y).pav == Sup::cassa)) segna(x, y);
        for (std::size_t k = 0; k < coda.size(); ++k)
            for (int f = 0; f < 4; ++f)
                if (const int x = coda[k] % w_ + DX[f], y = coda[k] / w_ + DY[f]; dentro(x, y) && di(x, y) != -1 && v[static_cast<std::size_t>(y * w_ + x)] < 0) v[static_cast<std::size_t>(y * w_ + x)] = v[static_cast<std::size_t>(coda[k])] + 1, coda.push_back(y * w_ + x);
        if (coda.empty() || v[static_cast<std::size_t>(coda.back())] <= 3) return;
        const int peggio = coda.back();
        bool messo = false;
        for (std::size_t k = coda.size(); k-- > 0 && !messo && v[static_cast<std::size_t>(coda[k])] > 1;) {
            const int x = coda[k] % w_, y = coda[k] / w_, i = di(x, y);
            if (i < 0 || std::abs(x - peggio % w_) + std::abs(y - peggio / w_) > 3 || stato(x, y) != libera) continue;
            const Nodo& n = nodi_[static_cast<std::size_t>(i)];
            static const std::vector<std::string> PULITI{"ciotola", "tavolo", "giara", "vaso"}, SPORCHI{"ossa", "resti", "macerie", "ciotola"}, FUORI{"macerie", "alberello", "spighe", "resti"};
            const bool pulita = n.ruolo == Ruolo::studio || n.ruolo == Ruolo::infermeria || n.ruolo == Ruolo::refettorio || n.ruolo == Ruolo::laboratorio || n.ruolo == Ruolo::cucina;
            const float verso = static_cast<float>(d.fino(24) * 15);
            messo = posa(d.uno_di(n.ruolo == Ruolo::cortile ? FUORI : pulita ? PULITI : SPORCHI), x, y, verso);
        }
        if (!messo) return;                                 // lo dirà il controllo
    }
}

// Il punto della sala, lungo un muro, da cui si abbraccia di più: spazio davanti, oggetti nell'inquadratura e, se conta, una porta
Mappa::Vista Livello::inquadra(int i, float porta) {
    const Nodo& n = nodi_[static_cast<std::size_t>(i)];
    Mappa::Vista r;
    r.nome = nome(n.ruolo);
    float voto = -1;
    std::vector<Punto> dentro_s, soglie;
    for (const Oggetto& o : mappa.oggetti) if (dentro(static_cast<int>(o.p.x), static_cast<int>(o.p.y)) && di(static_cast<int>(o.p.x), static_cast<int>(o.p.y)) == i) dentro_s.push_back(o.p);
    for (int e : n.passaggi) for (const Casella& c : lati_[static_cast<std::size_t>(e)].varco) if (lati_[static_cast<std::size_t>(e)].tipo != Lato::segreto) soglie.push_back({static_cast<float>(c.x) + 0.5f, static_cast<float>(c.y) + 0.5f, 0});
    for (const Casella& c : celle(i, false)) {
        const Cella& k = mappa.at(c.x, c.y);
        if ((stato(c.x, c.y) != libera && stato(c.x, c.y) != riservata) || k.f > 0 || verso_muro(c.x, c.y) < 0) continue;
        const Punto o{static_cast<float>(c.x) + 0.5f, static_cast<float>(c.y) + 0.5f, k.f + 0.72f};
        for (int a = 0; a < 24; ++a) {
            const float ang = static_cast<float>(a) * 15.0f * GRADI;
            float q = 0;
            for (float s : {-0.5f, -0.25f, 0.0f, 0.25f, 0.5f}) if (const Colpito h = mappa.raggio(o, {conti::coseno(ang + s), conti::seno(ang + s), 0}, 9.0f); true) q += (h.preso ? h.t : 9.0f) * 0.2f;
            auto in_vista = [&](const Punto& p, float da) {
                const float dx = p.x - o.x, dy = p.y - o.y, l = conti::ipotenusa(dx, dy);
                return l > da && l < 10.0f && dx * conti::coseno(ang) + dy * conti::seno(ang) > l * 0.8f;
            };
            for (const Punto& p : dentro_s) q += in_vista(p, 1.6f) ? 0.45f : in_vista(p, 0.2f) ? -1.5f : 0.0f;        // niente contro il naso
            if (porta > 0 && std::any_of(soglie.begin(), soglie.end(), [&](const Punto& p) { return in_vista(p, 1.0f); })) q += porta;
            if (q > voto) voto = q, r.p = {o.x, o.y, k.f}, r.ang = ang;
        }
    }
    return r;
}

void Livello::viste() {
    // un punto di ripresa per mestiere: li usa il banco di prova
    mappa.viste.push_back({"partenza", {mappa.partenza.x, mappa.partenza.y, 0}, mappa.partenza_ang, 0, true});
    std::set<Ruolo> gia;
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        const Nodo& n = nodi_[i];
        if (n.passaggi.empty() || static_cast<int>(i) == inizio_ || !gia.insert(n.ruolo).second) continue;
        if (const Mappa::Vista v = inquadra(static_cast<int>(i), 0); v.p.x > 0) mappa.viste.push_back(v);
        else gia.erase(n.ruolo);                             // stipata: si prova con la prossima
    }
}

}  // namespace officina
