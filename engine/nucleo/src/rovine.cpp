// Ciò che si può rompere, spostare e scagliare. I muri di una cella cedono e aprono un varco vero: ci si passa, ci si vede, ci si spara,
// e i percorsi di tutti ne tengono conto da subito. Colonne, casse, porte e ringhiere fanno la stessa fine; gli arredi si afferrano,
// si rovesciano e si lanciano; la nafta cola e brucia. Il caso di gioco è caso_, la polvere vista_, il bottino fortuna_.
#include <algorithm>
#include <array>
#include <cmath>

#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f, GRAVITA = 9.0f / (TIC * TIC), SCALINO = 0.3f, VARCO = 0.94f;
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr std::size_t TROPPI = 1500, MUCCHI = 70, MACCHIE = 40;
constexpr int LEGGERO = 15;                                 // chili: fin qui si porta in mano
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
float giro(float a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
bool di_casse(const Cella& c) { return c.pav == Sup::cassa && !c.muro && c.uso == Uso::niente; }
Sup pelle_di(const Cella& c, int faccia) { const Sup s = c.pelle[static_cast<std::size_t>(faccia)]; return s != Sup::niente ? s : c.lato; }
// Quanto regge una parete di una cella secondo ciò che la copre; 0 se non cede
int regge(Sup s) {
    if (s == Sup::cemento || s == Sup::striscia) return 300;
    switch (materia(s)) {
        case Materia::legno: return 140;
        case Materia::intonaco: case Materia::stoffa: return 160;
        case Materia::mattone: case Materia::coccio: return 240;
        case Materia::pietra: return 330;
        case Materia::terra: return 400;
        default: return 0;
    }
}
std::uint8_t taglio(Sup s) { const Materia m = materia(s); return m == Materia::legno ? 3 : m == Materia::pietra || m == Materia::terra ? 2 : 1; }
Sup sezione(std::uint8_t k) { return k == 3 ? Sup::breccia_legno : k == 2 ? Sup::breccia_pietra : Sup::breccia; }
}  // namespace

// --- quanto regge -----------------------------------------------------------------------------------------------------

int Mondo::tenuta(int x, int y) const {
    if (x <= 0 || y <= 0 || x >= m_.larghezza() - 1 || y >= m_.altezza() - 1) return 0;
    const Cella& c = m_.at(x, y);
    const auto& amb = in_vigore().ambiente;
    auto con = [](int v, int quanto) { return v > 0 && quanto > 0 ? std::max(1, v * quanto / 100) : 0; };
    if (c.porta != Cella::piana) return con(c.serra == Serra::nessuna ? 110 : c.serra == Serra::magnete ? 0 : 260, amb[Regole::porte]);      // quella magnetica è una cassaforte
    if (c.uso != Uso::niente) return 0;
    if (c.tondo) return con(300, amb[Regole::muri]);
    if (di_casse(c)) return con(60, amb[Regole::muri]);
    if (!c.muro) return 0;
    int debole = 0;
    std::array<bool, 4> vuota{};
    for (int k = 0; k < 4; ++k) {
        const Cella& n = m_.at(x + DX[k], y + DY[k]);
        // ciò che tiene su una porta, un comando o un passaggio nascosto è rinforzato
        if (n.porta != Cella::piana || n.uso != Uso::niente) return 0;
        if (n.muro) continue;
        const int v = regge(pelle_di(c, k));
        if (v == 0) return 0;                               // rivestita di ferro
        debole = debole == 0 ? v : std::min(debole, v);
        vuota[static_cast<std::size_t>(k)] = !n.colata && !n.tondo && !n.soletta();
    }
    // dietro ci dev'essere un posto dove andare, più o meno alla stessa quota: il terrapieno non si scava
    auto porta_oltre = [&](int a, int b) { return vuota[static_cast<std::size_t>(a)] && vuota[static_cast<std::size_t>(b)] && std::abs(m_.at(x + DX[a], y + DY[a]).f - m_.at(x + DX[b], y + DY[b]).f) <= SCALINO; };
    if (!porta_oltre(0, 1) && !porta_oltre(2, 3)) return 0;
    return con(debole, amb[Regole::muri]);
}

float Mondo::ferita(int x, int y) const {
    const int t = tenuta(x, y);
    return t > 0 ? std::min(1.0f, ferite_[static_cast<std::size_t>(m_.indice(x, y))] / static_cast<float>(t)) : 0.0f;
}

void Mondo::scalfisci(int x, int y, float danno, const Punto& p, int faccia, const Punto& da) {
    const int t = tenuta(x, y);
    if (t <= 0 || danno <= 0) return;
    float& f = ferite_[static_cast<std::size_t>(m_.indice(x, y))];
    const float prima = f / static_cast<float>(t), dopo = (f += danno) / static_cast<float>(t);
    if (dopo >= 1.0f) return cede(x, y, da);
    const Cella& c = m_.at(x, y);
    if (faccia > 3 || c.porta != Cella::piana || di_casse(c)) return;
    // prima di cedere avverte: si stacca l'intonaco, poi si vede quello che c'è sotto
    for (const float soglia : {0.28f, 0.62f})
        if (prima < soglia && dopo >= soglia) {
            Colpito k;
            k.cx = x, k.cy = y, k.faccia = faccia, k.p = p;
            const Materia che = materia(c.fascia(p.z, faccia));
            segni.push_back({x, y, faccia, m_.lungo(k), p.z, Segno::squarcio, vista_.intero(), che, 0, soglia < 0.5f ? 0.8f : 1.35f});
            schegge(p, {static_cast<float>(DX[faccia]), static_cast<float>(DY[faccia]), 0.4f}, che, 1.6f);
            if (soglia > 0.5f) suona(Suono::frana, p, 0.4f);
        }
}

// Un proiettile lascia poco sulla muratura e molto sul legno; un quadro elettrico bucato stacca la corrente
void Mondo::logora(const Colpito& k, int danno) {
    if (!k.preso || k.faccia > 4 || !m_.dentro(k.cx, k.cy)) return;
    const Cella& c = m_.at(k.cx, k.cy);
    if (k.faccia == 4 && !di_casse(c)) return;
    if (c.uso == Uso::quadro && k.faccia < 4 && c.fascia(k.p.z, k.faccia) == Sup::quadro) {
        float& f = ferite_[static_cast<std::size_t>(m_.indice(k.cx, k.cy))];
        if (!corrente || (f += static_cast<float>(danno)) < 60) return;
        f = 0, corrente = false, sganciata = true, danni += 300;
        suona(Suono::quadro, k.p), suona(Suono::sfrigola, k.p, 1.2f), rumore(k.p, 8.0f);
        if (getti.size() < 24) getti.push_back({{k.p.x + 0.03f * static_cast<float>(DX[k.faccia]), k.p.y + 0.03f * static_cast<float>(DY[k.faccia]), k.p.z}, {static_cast<float>(DX[k.faccia]), static_cast<float>(DY[k.faccia]), 0.2f}, Materia::ferro, 240});
        return;
    }
    if (c.porta != Cella::piana) return;
    const Materia che = di_casse(c) ? Materia::legno : materia(c.fascia(k.p.z, k.faccia));
    const float quanto = che == Materia::legno ? 0.5f : che == Materia::intonaco || che == Materia::stoffa ? 0.06f : 0.04f;
    const Punto davanti{k.p.x + (k.faccia < 4 ? 0.4f * static_cast<float>(DX[k.faccia]) : 0.0f), k.p.y + (k.faccia < 4 ? 0.4f * static_cast<float>(DY[k.faccia]) : 0.0f), k.p.z};
    scalfisci(k.cx, k.cy, quanto * static_cast<float>(danno), k.p, k.faccia, davanti);
}

// Un'esplosione contro ciò che sta fermo: conta la distanza dal punto più vicino, e chi sta dietro qualcos'altro è riparato
void Mondo::sbreccia(const Punto& p, int danno, float raggio) {
    struct Preso { Colpito k; float danno; };
    std::vector<Preso> presi;
    const float quanto = 1.6f * static_cast<float>(danno) * static_cast<float>(in_vigore().ambiente[Regole::scoppi]) / 100.0f;
    const int r = static_cast<int>(std::ceil(raggio)), px = static_cast<int>(p.x), py = static_cast<int>(p.y);
    for (int y = py - r; y <= py + r; ++y)
        for (int x = px - r; x <= px + r; ++x) {
            if (!m_.dentro(x, y)) continue;
            if (Cella& c = m_.at(x, y); c.ringhiera && !c.muro && std::abs(c.piede() - p.z) < 0.9f && lontano(p, {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 0}) < 1.35f) {
                const Punto q{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, c.piede() + 0.2f};
                c.ringhiera = 0, danni += 60, schegge(q, {q.x - p.x, q.y - p.y, 0.5f}, Materia::ferro, 1.5f), suona(Suono::lamiera, q, 0.7f);
            }
            if (tenuta(x, y) <= 0) continue;
            const Cella& c = m_.at(x, y);
            const Punto o{p.x, p.y, p.z + 0.03f}, q{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, di_casse(c) ? std::min(o.z, c.f - 0.10f) : o.z};
            const float dx = q.x - o.x, dy = q.y - o.y, dz = q.z - o.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (l < 0.02f) continue;
            const Colpito k = m_.raggio(o, {dx / l, dy / l, dz / l}, raggio);
            if (!k.preso || k.cx != x || k.cy != y || k.t >= raggio) continue;
            const float f = 1.0f - k.t / raggio;
            presi.push_back({k, quanto * f * f});
        }
    std::stable_sort(presi.begin(), presi.end(), [](const Preso& a, const Preso& b) { return a.danno > b.danno; });
    for (const Preso& q : presi) scalfisci(q.k.cx, q.k.cy, q.danno, q.k.p, q.k.faccia, p);
    for (std::size_t i = macchie.size(); i-- > 0;)
        if (lontano(macchie[i].p, p) < raggio * 0.8f && std::abs(macchie[i].p.z - p.z) < 0.9f) divampa_macchia(i, causa_);
}

// --- crolli -----------------------------------------------------------------------------------------------------------

void Mondo::mucchio(const Punto& p) {
    if (mucchi_ >= static_cast<int>(MUCCHI)) return;
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    if (!m_.dentro(x, y) || m_.at(x, y).muro || m_.at(x, y).colata || m_.at(x, y).pav == Sup::rotaie_x || m_.at(x, y).pav == Sup::rotaie_y) return;
    const float z = m_.appoggio(x, y, p.z, 0.35f);
    if (z < -999.0f) return;
    ++mucchi_, cose.push_back(crea("macerie", {p.x, p.y, z}, vista_.fra(0, 2 * PI)));
}

// Chi sta sotto o accanto: ferito, stordito, coperto di polvere
void Mondo::travolge_crollo(const Punto& p, float raggio, int danno, int suo) {
    for (Guardia& a : guardie) {
        const float d = lontano(a.p, p);
        if (!a.viva() || d > raggio || std::abs(a.p.z - p.z) > 1.0f) continue;
        if (causa_ != Causa::altrui) causa_ = Causa::ambiente;
        colpisci(a, static_cast<int>(static_cast<float>(danno) * (1.0f - 0.6f * d / raggio)), p, Parte::corpo, 1);
        sepolti += !a.viva();
        if (a.viva() && !capo(a.tipo) && !a.dorme) a.cammino.clear(), a.cieco = a.fianco = false, a.abbagliato = std::max(a.abbagliato, TIC), fase(a, Fase::dolore, 50 + caso_.fino(20));
    }
    if (const float d = lontano(g.p, p); d < raggio && std::abs(g.p.z - p.z) < 1.0f) ferisci(static_cast<int>(static_cast<float>(suo) * (1.0f - 0.7f * d / raggio)), p, Colpa::crollo);
}

void Mondo::cede(int x, int y, const Punto& da) {
    ferite_[static_cast<std::size_t>(m_.indice(x, y))] = 0;
    if (m_.at(x, y).porta != Cella::piana) return divelle(x, y, da);
    if (m_.at(x, y).tondo) return abbatte_colonna(x, y);
    if (di_casse(m_.at(x, y))) return sfascia(x, y);
    const bool mio = causa_ != Causa::altrui;
    const float cx = static_cast<float>(x) + 0.5f, cy = static_cast<float>(y) + 0.5f;
    // il pavimento del varco è quello da cui arriva il colpo; dall'altra parte, se c'è solo un gradino, si sale
    int lato = -1;
    float meglio = 1e6f;
    for (int k = 0; k < 4; ++k) {
        const Cella& n = m_.at(x + DX[k], y + DY[k]);
        if (n.muro || n.chiusa()) continue;
        if (const float d = lontano(da, {cx + static_cast<float>(DX[k]), cy + static_cast<float>(DY[k]), 0}); d < meglio) meglio = d, lato = k;
    }
    if (lato < 0) return;
    const Cella& qui = m_.at(x + DX[lato], y + DY[lato]);
    float f = m_.appoggio(x + DX[lato], y + DY[lato], da.z, 0.35f);
    if (f < -999.0f) f = qui.f;
    const float suolo_ = f;
    for (int k = 0; k < 4; ++k) {
        const Cella& n = m_.at(x + DX[k], y + DY[k]);
        if (n.muro) continue;
        if (const float a = m_.appoggio(x + DX[k], y + DY[k], suolo_, SCALINO); a > f) f = a;
    }
    Cella& c = m_.at(x, y);
    const std::uint8_t quale = taglio(pelle_di(c, lato));
    const Materia che = quale == 3 ? Materia::legno : quale == 2 ? Materia::pietra : Materia::mattone;
    Cella q = c;
    q.muro = q.cielo = q.colata = q.bagnato = false, q.volta = Cella::piana, q.rialzo = 0, q.s0 = q.s1 = 0, q.ringhiera = 0;
    q.f = f, q.c = f + VARCO, q.pav = Sup::calcinacci, q.sof = sezione(quale), q.breccia = quale;
    c = q;
    for (int k = 0; k < 4; ++k) {                           // le spallette mostrano com'è fatto il muro dentro
        Cella& n = m_.at(x + DX[k], y + DY[k]);
        if (!n.muro || materia(n.lato) == Materia::ferro) continue;
        n.pelle[static_cast<std::size_t>(k ^ 1)] = n.pelle_alta[static_cast<std::size_t>(k ^ 1)] = sezione(quale);
    }
    cambiate.push_back(m_.indice(x, y)), danni += 400;
    if (mio && ++g.brecce <= 6) merita(Merito::breccia, 10);
    const Punto p{cx, cy, f + 0.45f};
    suona(Suono::frana, p, 1.4f);
    for (int k = 0; k < 4; ++k) {
        if (m_.at(x + DX[k], y + DY[k]).muro) continue;
        const Punto verso{static_cast<float>(DX[k]), static_cast<float>(DY[k]), 0.5f}, bocca{cx + 0.52f * verso.x, cy + 0.52f * verso.y, f + 0.5f};
        schegge(bocca, verso, che, 3.4f), grana(bocca, Grana::polvere, 22, 0.030f, verso), grana(bocca, Grana::fumo, 5, 0.010f, verso);
        mucchio({cx + 0.72f * verso.x + vista_.fra(-0.12f, 0.12f), cy + 0.72f * verso.y + vista_.fra(-0.12f, 0.12f), f + 0.05f});
        segni.push_back({x + DX[k], y + DY[k], 4, cx + 0.8f * verso.x, cy + 0.8f * verso.y, Segno::cocci, vista_.intero(), che, std::atan2(verso.y, verso.x), 1.4f});
    }
    urti.push_back({p, {0, 0, 1}, che, 2.6f, vista_.intero()});
    travolge_crollo({cx, cy, f}, 1.25f, 55, 14);
    rumore(da, 16.0f);
}

void Mondo::abbatte_colonna(int x, int y) {
    Cella& c = m_.at(x, y);
    const Punto p{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, c.f};
    const Materia che = materia(c.lato);
    const float alta = c.c - c.f;
    c.tondo = false, c.pav = Sup::calcinacci;
    cambiate.push_back(m_.indice(x, y)), danni += 650, ++g.colonne;
    suona(Suono::frana, p, 1.6f);
    for (int k = 0; k < 5; ++k) schegge({p.x, p.y, p.z + alta * (0.1f + 0.2f * static_cast<float>(k))}, {vista_.fra(-1, 1), vista_.fra(-1, 1), 0.3f}, che, 2.6f);
    grana({p.x, p.y, p.z + 0.3f}, Grana::polvere, 34, 0.034f, {0, 0, 0.4f}), grana({p.x, p.y, p.z + 0.6f}, Grana::fumo, 10, 0.012f, {0, 0, 0.4f});
    urti.push_back({{p.x, p.y, p.z + 0.5f}, {0, 0, 1}, che, 2.8f, vista_.intero()});
    segni.push_back({x, y, 4, p.x, p.y, Segno::cocci, vista_.intero(), che, 0, 1.5f});
    const float v = vista_.fra(0, 2 * PI);
    for (int k = 0; k < 3; ++k) mucchio({p.x + 0.42f * std::cos(v + 2.1f * static_cast<float>(k)), p.y + 0.42f * std::sin(v + 2.1f * static_cast<float>(k)), p.z + 0.05f});
    travolge_crollo(p, 1.6f, 95, 40), rumore(p, 18.0f);
}

// Una cassa alta diventa bassa, una bassa sparisce: ciò che ci stava sopra scende, e a volte dentro c'era qualcosa
void Mondo::sfascia(int x, int y) {
    Cella& c = m_.at(x, y);
    const Cella* accanto = nullptr;
    for (int k = 0; k < 4; ++k) if (const Cella& n = m_.at(x + DX[k], y + DY[k]); !n.muro && !di_casse(n) && !n.colata && (!accanto || n.f < accanto->f)) accanto = &n;
    const float era = c.f, base = accanto ? accanto->f : 0.0f;
    const bool resta = era - base > 0.6f;
    c.f = resta ? base + 0.5f : base;
    if (resta) c.lato = Sup::cassa_bassa;
    else {
        const Sup muro = accanto ? accanto->lato : Sup::cemento;
        c.pav = accanto ? accanto->pav : Sup::pavimento, c.lato = c.alto = muro;
        if (accanto && accanto->tondo) c.lato = c.alto = Sup::cemento;
    }
    cambiate.push_back(m_.indice(x, y)), danni += 45, ++g.casse_rotte;
    const Punto p{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, c.f};
    for (int k = 0; k < 3; ++k) schegge({p.x + vista_.fra(-0.35f, 0.35f), p.y + vista_.fra(-0.35f, 0.35f), c.f + (era - c.f) * vista_.uno()}, {vista_.fra(-1, 1), vista_.fra(-1, 1), 0.8f}, Materia::legno, 2.0f);
    urti.push_back({{p.x, p.y, (c.f + era) * 0.5f}, {0, 0, 1}, Materia::legno, 2.4f, vista_.intero()});
    segni.push_back({x, y, 4, p.x, p.y, Segno::cocci, vista_.intero(), Materia::legno, 0, 1.4f});
    suona(Suono::crollo, p, 1.3f), rumore(p, 9.0f);
    for (Cosa& q : cose) if (q.presente && static_cast<int>(q.p.x) == x && static_cast<int>(q.p.y) == y && q.p.z > era - 0.05f && q.p.z < era + 0.4f) q.p.z += c.f - era, q.trema = 14;
    for (Guardia& a : guardie) if (static_cast<int>(a.p.x) == x && static_cast<int>(a.p.y) == y && std::abs(a.p.z - era) < 0.1f) a.p.z = c.f;
    if (resta || fortuna_.fino(100) >= 28) return;
    constexpr const char* DENTRO[] = {"serbatoio", "cartucce", "serbatoio", "pasto", "granata", "cura", "medaglia"};
    const char* che = DENTRO[fortuna_.fino(7)];
    if (std::string(che) == "medaglia") ++tesori;
    lascia(crea(che, p, 0), p, fortuna_.fra(0, 2 * PI), 0.15f);
}

void Mondo::divelle(int x, int y, const Punto& da) {
    const int quale = porta_di(m_.indice(x, y));
    if (quale < 0) return;
    Porta& q = porte[static_cast<std::size_t>(quale)];
    Cella& c = m_.at(x, y);
    const bool lungo_x = c.porta == Cella::lungo_x;
    q.divelta = q.sbloccata = true, q.stato = Porta::aperta;
    c.porta = Cella::piana, c.uso = Uso::niente, c.serra = Serra::nessuna, c.varco = 1.0f;
    cambiate.push_back(m_.indice(x, y)), danni += 180, ++g.divelte;
    const Punto p{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, c.f};
    const float via = lungo_x ? (p.x > da.x ? 1.0f : -1.0f) : (p.y > da.y ? 1.0f : -1.0f);
    const Punto d{lungo_x ? via : 0.0f, lungo_x ? 0.0f : via, 0.4f};
    suona(Suono::schianto, p, 1.3f), suona(Suono::lamiera, p), rumore(p, 18.0f);
    schegge({p.x, p.y, p.z + 0.5f}, d, Materia::ferro, 2.4f), grana({p.x, p.y, p.z + 0.4f}, Grana::polvere, 14, 0.024f, d);
    const Punto a{p.x + 0.62f * d.x, p.y + 0.62f * d.y, p.z};
    if (const int ax = static_cast<int>(a.x), ay = static_cast<int>(a.y); m_.dentro(ax, ay) && !m_.at(ax, ay).muro && !m_.at(ax, ay).colata)
        if (const float z = m_.appoggio(ax, ay, p.z, SCALINO); z > -999.0f) cose.push_back(crea("anta", {a.x, a.y, z}, std::atan2(d.y, d.x) + vista_.fra(-0.5f, 0.5f)));
    travolge_crollo({p.x + 0.7f * d.x, p.y + 0.7f * d.y, p.z}, 1.0f, 60, 12);
}

// --- arredi in mano ---------------------------------------------------------------------------------------------------

Mondo::Maneggio Mondo::maneggio(const Cosa& c) const {
    if (!c.presente || c.tipo != Cosa::arredo || !c.fatta) return Maneggio::niente;
    if (c.nome == "tavolo" || c.nome == "tavola" || c.nome == "panca") return Maneggio::ribalta;
    if (c.fatta->lume && !c.rotta && (c.nome == "piantana" || c.nome == "lampione" || c.nome == "lume")) return Maneggio::spegni;
    if (c.nome == "lavabo" && !c.aperta) return Maneggio::bevi;
    if (c.nome == "campana") return c.trema > 0 ? Maneggio::niente : Maneggio::rintocca;
    if (c.nome == "armatura") return Maneggio::abbatti;
    return Maneggio::niente;
}

int Mondo::cosa_davanti(bool da_prendere) const {
    int chi = -1;
    float meglio = 1e6f;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& c = cose[i];
        if (!c.presente || static_cast<int>(i) == g.tiene || (c.tipo != Cosa::arredo && c.tipo != Cosa::barile) || std::abs(c.p.z - g.p.z) > 0.5f) continue;
        if (c.miccia >= 0 || (da_prendere ? peso(c.tipo == Cosa::barile ? "barile" : c.nome) == 0 : maneggio(c) == Maneggio::niente)) continue;
        const float d = lontano(c.p, g.p), lato = std::abs(giro(std::atan2(c.p.y - g.p.y, c.p.x - g.p.x) - g.ang));
        if (d > 0.85f + c.raggio || lato > 0.60f) continue;
        if (const float v = lato + 0.3f * d; v < meglio && m_.vede(g.occhio(), {c.p.x, c.p.y, c.p.z + 0.3f})) meglio = v, chi = static_cast<int>(i);
    }
    return chi;
}

void Mondo::scende_da(const Punto& p) {
    for (Cosa& q : cose) if (q.presente && q.p.z > p.z + 0.3f && q.p.z < p.z + 0.62f && lontano(q.p, p) < 0.45f) q.p.z = p.z, q.trema = 12;
}

// Un tavolo sul fianco: il piano guarda da quella parte, e chi si abbassa dietro è coperto
void Mondo::ribalta(std::size_t i, float ang) {
    Cosa& c = cose[i];
    const Punto p = c.p;
    const bool lunga = c.nome == "panca";
    c.nome = lunga ? "panca_giu" : "ribaltato", c.fatta = fibra(c.nome), c.ang = ang, c.raggio = 0.30f, c.trema = 16;
    suona(Suono::tonfo, p, 1.1f), rumore(p, 8.0f), grana({p.x, p.y, p.z + 0.05f}, Grana::polvere, 10, 0.016f, {0, 0, 0.3f});
    if (!lunga) schegge({p.x, p.y, p.z + 0.4f}, {std::cos(ang), std::sin(ang), 0.6f}, Materia::coccio, 0.7f), suona(Suono::coccio, p, 0.5f);
    scende_da(p);
}

void Mondo::spegne(std::size_t i, const Fibra& f, bool rotta) {
    const Punto p = cose[i].p;
    int chi = -1;
    float meglio = 0.9f;
    for (std::size_t k = 0; k < m_.luci.size(); ++k) {      // la luce più vicina era la sua
        const Luce& l = m_.luci[k];
        if (const float lon = std::hypot(l.p.x - p.x, l.p.y - p.y); l.raggio > 0 && l.gruppo != Gruppo::emergenza && lon < meglio) meglio = lon, chi = static_cast<int>(k);
    }
    if (chi < 0) return;
    Luce& l = m_.luci[static_cast<std::size_t>(chi)];
    if (rotta && l.gruppo == Gruppo::elettrica && corrente && getti.size() < 24) getti.push_back({{p.x, p.y, p.z + f.basso + (f.alto - f.basso) * 0.5f}, {0, 0, -0.6f}, Materia::ferro, 55}), suona(Suono::sfrigola, p, 0.6f);
    l.r = l.g = l.b = l.raggio = 0;
    buie.push_back(chi);
}

bool Mondo::maneggia() {
    const int k = cosa_davanti(false);
    if (k < 0 || g.tiene >= 0 || g.trascina >= 0) return false;
    const auto i = static_cast<std::size_t>(k);
    Cosa& c = cose[i];
    switch (maneggio(c)) {
        case Maneggio::ribalta: ribalta(i, g.ang), ++g.ribaltati; break;
        case Maneggio::spegni: spegne(i, *c.fatta, false), c.rotta = true, ++g.spente, suona(Suono::scatto, c.p, 0.5f); break;
        case Maneggio::bevi:
            c.aperta = true, c.trema = 6, suona(Suono::gorgoglio, c.p, 0.5f), grana({c.p.x, c.p.y, c.p.z + 0.5f}, Grana::goccia, 8, 0.010f, {0, 0, 0.6f}), rumore(c.p, 2.0f);
            if (g.salute < 100) g.salute = std::min(100, g.salute + 6), notizia = "Acqua fresca: un sorso e si riparte.";
            else notizia = "Acqua fresca.";
            break;
        case Maneggio::rintocca: c.trema = 90, ++g.rintocchi, suona(Suono::campana, c.p, 1.3f), rumore(c.p, 24.0f), notizia = "La campana chiama: qualcuno verrà a vedere."; break;
        case Maneggio::abbatti: {
            const Punto p = c.p, d{std::cos(g.ang), std::sin(g.ang), 0.2f};
            const bool avevo = causa_ == Causa::altrui;
            causa_ = Causa::ambiente, rompi(i, d), travolge_crollo({p.x + 0.55f * d.x, p.y + 0.55f * d.y, p.z}, 0.75f, 70, 0);
            suona(Suono::lamiera, p, 1.4f), rumore(p, 16.0f);
            if (avevo) causa_ = Causa::altrui;
            break;
        }
        case Maneggio::niente: return false;
    }
    return true;
}

// X: ciò che pesa si trascina davanti a sé, ciò che è leggero si porta. Con il grilletto si spinge via o si scaglia
void Mondo::afferra(const Comandi& c) {
    if (c.trascina && !trascina_prima_ && g.lama == 0 && g.lancio == 0) {
        if (g.tiene >= 0) return molla(0);
        if (g.trascina < 0 && corpo() < 0)
            if (const int k = cosa_davanti(true); k >= 0) {
                Cosa& q = cose[static_cast<std::size_t>(k)];
                std::erase_if(tiri, [k](const Tiro& t) { return t.cosa == k; });
                g.tiene = k, g.ricarica = 0, g.giri = 0;
                scende_da(q.p), suona(Suono::trascina, q.p, 0.6f);
            }
    }
    if (g.tiene < 0) return;
    Cosa& q = cose[static_cast<std::size_t>(g.tiene)];
    if (!q.presente || q.miccia >= 0 || esito != Esito::in_corso) { g.tiene = -1; return; }
    const bool leggero = carico() <= LEGGERO;
    const float r = std::max(0.14f, q.raggio), lungo = 0.24f + r + (leggero ? 0.02f : 0.10f), dx = std::cos(g.ang), dy = std::sin(g.ang), era_x = q.p.x, era_y = q.p.y;
    for (float d = lungo; d > 0.12f; d -= 0.10f) {          // contro un muro si accosta
        const Punto p{g.p.x + dx * d, g.p.y + dy * d, g.p.z};
        if (!ci_passa(p, r * 0.8f, 0.4f, SCALINO)) continue;
        bool urta_ = false;
        for (std::size_t k = 0; k < cose.size() && !urta_; ++k) urta_ = static_cast<int>(k) != g.tiene && cose[k].presente && cose[k].raggio > 0 && std::abs(cose[k].p.z - g.p.z) < 0.5f && lontano(cose[k].p, p) < cose[k].raggio + r * 0.8f;
        for (const Guardia& a : guardie) urta_ = urta_ || (a.viva() && std::abs(a.p.z - g.p.z) < 0.5f && lontano(a.p, p) < 0.24f + r * 0.8f);
        if (urta_ && d - 0.10f > 0.12f) continue;
        const float z = m_.appoggio(static_cast<int>(p.x), static_cast<int>(p.y), g.p.z, SCALINO);
        q.p = {p.x, p.y, leggero ? g.p.z + 0.16f : z > -999.0f ? z : g.p.z}, q.ang = g.ang;
        if (!leggero) {
            strascico_ += std::hypot(q.p.x - era_x, q.p.y - era_y);
            if (strascico_ > 0.8f) strascico_ = 0, suona(Suono::trascina, q.p, 0.6f), rumore(q.p, 5.0f);
        }
        return;
    }
    if (lontano(q.p, g.p) > lungo + 0.5f) molla(0);
}

int Mondo::carico() const { return g.tiene < 0 ? 0 : peso(cose[static_cast<std::size_t>(g.tiene)].tipo == Cosa::barile ? "barile" : cose[static_cast<std::size_t>(g.tiene)].nome); }

void Mondo::molla(float forza) {
    if (g.tiene < 0) return;
    const bool leggero = carico() <= LEGGERO;
    const float v = forza * (leggero ? 7.6f : 4.0f) / TIC, z = std::max(-0.2f, g.alzo);
    Tiro t;
    t.cosa = g.tiene, t.mio = true;
    t.v = {std::cos(g.ang) * v + g.vx * forza, std::sin(g.ang) * v + g.vy * forza, forza * ((leggero ? 1.7f : 0.7f) + 5.0f * z) / TIC};
    if (forza > 0) ++g.lanci, suona(Suono::lancio, g.p, leggero ? 0.8f : 1.1f), rumore(g.p, 4.0f);
    else suona(Suono::trascina, g.p, 0.4f);
    tiri.push_back(t), g.tiene = -1, g.attesa = std::max(g.attesa, 12);
}

// Ciò che è in volo o scivola: colpisce, rimbalza, si rompe, si ferma
void Mondo::muovi_tiri() {
    for (std::size_t n = 0; n < tiri.size(); ++n) {
        Tiro t = tiri[n];
        const auto i = static_cast<std::size_t>(t.cosa);
        bool finito = !cose[i].presente && !t.cade;
        ++t.da, t.v.z -= GRAVITA;
        if (t.cade && !finito) {                            // un lampadario: viene giù dritto, e sotto c'è chi c'è
            Cosa& c = cose[i];
            c.p.z += t.v.z;
            if (c.p.z <= t.fondo) {
                c.p.z = t.fondo, c.presente = false, c.resti = 2, finito = true;
                const Punto p{c.p.x, c.p.y, t.fondo + t.alto};
                suona(Suono::lamiera, p, 1.2f), suona(Suono::vetro, p, 1.2f), rumore(p, 14.0f);
                schegge({p.x, p.y, p.z + 0.1f}, {0, 0, 1}, Materia::vetro, 2.4f), urti.push_back({{p.x, p.y, p.z + 0.15f}, {0, 0, 1}, Materia::vetro, 2.2f, vista_.intero()});
                segni.push_back({static_cast<int>(p.x), static_cast<int>(p.y), 4, p.x, p.y, Segno::cocci, vista_.intero(), Materia::vetro, 0, 1.4f});
                causa_ = Causa::ambiente, travolge_crollo(p, 0.62f, 110, 34);
            }
        } else if (!finito) {
            const Punto p = cose[i].p;
            const float forte = std::sqrt(t.v.x * t.v.x + t.v.y * t.v.y + t.v.z * t.v.z) * TIC, piano = std::hypot(t.v.x, t.v.y) * TIC;
            const bool barile = cose[i].tipo == Cosa::barile;
            const int pesa = peso(barile ? "barile" : cose[i].nome);
            const float r = std::max(0.12f, cose[i].raggio * 0.7f);
            const Fibra* f = cose[i].fatta;
            const bool fragile = f && (f->che == Materia::coccio || f->che == Materia::vetro);
            auto sbatte = [&](float quanto) {               // quanto: celle al secondo al momento dell'urto
                if (quanto < 1.2f) return;
                suona(barile || (f && f->che == Materia::ferro) ? Suono::lamiera : fragile ? Suono::coccio : Suono::tonfo, p, std::min(1.2f, quanto / 5.0f)), rumore(p, 9.0f);
                if (barile) { if (quanto > 2.6f) causa_ = Causa::scoppio, danneggia_barile(i, 2); return; }
                if (!f || !tiene(*f)) return;
                cose[i].danno += fragile ? tiene(*f) : static_cast<int>(quanto * 5.0f), cose[i].trema = 8;
                if (cose[i].danno >= tiene(*f)) rompi(i, {t.v.x * 12, t.v.y * 12, 0.4f});
            };
            for (Guardia& a : guardie) {                    // il primo che trova
                if (t.preso || !a.viva() || piano < 1.4f || lontano(a.p, p) > 0.27f + r || p.z - a.p.z > 1.0f || p.z - a.p.z < -0.3f) continue;
                t.preso = true, causa_ = t.mio ? Causa::ambiente : Causa::altrui;
                const int danno = static_cast<int>((pesa <= LEGGERO ? 14.0f + 3.0f * static_cast<float>(pesa) : 40.0f + static_cast<float>(pesa)) * std::min(1.2f, piano / (pesa <= LEGGERO ? 6.5f : 3.4f)));
                const Punto da{a.p.x - t.v.x * 20, a.p.y - t.v.y * 20, a.p.z};
                suona(Suono::colpo_carne, p), sanguina({a.p.x, a.p.y, std::max(p.z, a.p.z + 0.4f)}, {t.v.x * 9, t.v.y * 9, 0}, danno / 2, false, {}, 0), ++g.centrati;
                colpisci(a, danno, da, Parte::corpo);
                if (a.viva() && !capo(a.tipo)) a.cammino.clear(), a.cieco = a.fianco = false, fase(a, Fase::dolore, 46 + caso_.fino(20));
                sbatte(std::max(forte, 3.0f)), t.v.x *= -0.25f, t.v.y *= -0.25f;
                break;
            }
            if (cose[i].presente && !t.preso && piano > 2.0f)      // e quello che sta in mezzo
                for (std::size_t k = 0; k < cose.size(); ++k) {
                    if (k == i || !cose[k].presente || cose[k].raggio <= 0 || std::abs(cose[k].p.z - p.z) > 0.7f || lontano(cose[k].p, p) > r + cose[k].raggio * 0.8f) continue;
                    if ((cose[k].p.x - p.x) * t.v.x + (cose[k].p.y - p.y) * t.v.y <= 0) continue;
                    if (cose[k].tipo == Cosa::barile) danneggia_barile(k, 1);
                    else if (cose[k].fatta && cose[k].tipo == Cosa::arredo) urta(k, {cose[k].p.x, cose[k].p.y, p.z + 0.3f}, {t.v.x * 9, t.v.y * 9, 0}, 20 + pesa);
                    sbatte(forte), t.v.x *= -0.3f, t.v.y *= -0.3f;
                    break;
                }
            if (cose[i].presente) {
                Cosa& c = cose[i];
                auto passa = [&](float x, float y) { return ci_passa({x, y, c.p.z}, r * 0.7f, 0.25f, 0.04f); };
                const bool x = passa(c.p.x + t.v.x, c.p.y), y = passa(c.p.x, c.p.y + t.v.y);
                if (x && y && passa(c.p.x + t.v.x, c.p.y + t.v.y)) c.p.x += t.v.x, c.p.y += t.v.y;
                else {
                    if (x) c.p.x += t.v.x; else t.v.x *= -0.3f;
                    if (!x || !y) { if (y && x) c.p.y += t.v.y; else if (!y) t.v.y *= -0.3f; }
                    sbatte(piano);
                }
            }
            if (cose[i].presente) {
                Cosa& c = cose[i];
                const int cx = static_cast<int>(c.p.x), cy = static_cast<int>(c.p.y);
                const Cella& k = m_.at(cx, cy);
                float base = m_.appoggio(cx, cy, c.p.z, 0.10f);
                if (base < -999.0f) base = std::max(k.f, c.p.z);
                c.p.z = std::min(c.p.z + t.v.z, std::max(base, m_.tetto(cx, cy, c.p.z) - 0.4f));
                if (c.p.z <= base) {
                    const float urto = -t.v.z * TIC;
                    c.p.z = base;
                    if (k.colata && !k.soletta()) {
                        c.presente = false, finito = true, danni += prezzo(c.nome);
                        grana({c.p.x, c.p.y, base + 0.1f}, Grana::brace, 26, 0.045f, {0, 0, 1}), suona(Suono::incendio, c.p);
                    } else {
                        t.v.z = 0, t.v.x *= pesa <= LEGGERO ? 0.72f : 0.88f, t.v.y *= pesa <= LEGGERO ? 0.72f : 0.88f;
                        sbatte(urto + (fragile ? piano * 0.5f : 0.0f));
                        if (std::hypot(t.v.x, t.v.y) * TIC < 0.3f) finito = true;
                    }
                }
                if (t.da > 6 * TIC) finito = true;
            } else finito = true;
        }
        if (finito) tiri.erase(tiri.begin() + static_cast<std::ptrdiff_t>(n--));
        else tiri[n].v = t.v, tiri[n].da = t.da, tiri[n].preso = t.preso;
    }
    // il vapore che esce da un tubo bucato scotta chi ci passa davanti
    if (tempo % 14 == 0)
        for (std::size_t k = 0; k < getti.size(); ++k) {
            if (getti[k].che != Materia::vapore) continue;
            const Punto q{getti[k].p.x + 0.30f * getti[k].verso.x, getti[k].p.y + 0.30f * getti[k].verso.y, getti[k].p.z};
            if (lontano(g.p, q) < 0.34f && q.z > g.p.z && q.z < g.p.z + g.occhi + 0.2f) ferisci(2, q, Colpa::vapore);
            for (Guardia& a : guardie) if (a.viva() && !capo(a.tipo) && a.tipo != Tipo::mutante && lontano(a.p, q) < 0.34f && q.z > a.p.z && q.z < a.p.z + 1.0f) causa_ = Causa::ambiente, colpisci(a, 3, q, Parte::corpo, 1);
        }
}

// --- nafta, gas, braci ------------------------------------------------------------------------------------------------

// Ciò che non si sfascia ha il suo modo di reagire: il fusto perde, le bombole sfiatano e scoppiano, la stufa sparge la brace
void Mondo::reagisce_cosa(std::size_t i, const Punto& p, const Punto& d, int danno) {
    Cosa& c = cose[i];
    const bool fusto = c.nome == "fusto", gas = c.nome == "bombole", stufa = c.nome == "stufa";
    if ((!fusto && !gas && !stufa) || c.miccia >= 0) return;
    c.danno += danno;
    if (c.aperta || c.danno < (fusto ? 45 : gas ? 60 : 80)) return;
    c.aperta = true;
    if (fusto) {
        c.perde = 6 * TIC, suona(Suono::spruzzo, p, 0.8f), notizia = "Il fusto perde nafta: basta una fiamma.";
        if (getti.size() < 24) getti.push_back({p, {-d.x, -d.y, 0}, Materia::nafta, 6 * TIC});
        const float x = c.p.x - d.x * 0.42f, y = c.p.y - d.y * 0.42f;
        const float z = m_.dentro(static_cast<int>(x), static_cast<int>(y)) ? m_.appoggio(static_cast<int>(x), static_cast<int>(y), c.p.z, 0.2f) : -1000.0f;
        if (macchie.size() < MACCHIE) macchie.push_back({z > -999.0f && !m_.at(static_cast<int>(x), static_cast<int>(y)).muro ? Punto{x, y, z} : c.p, 0.18f, static_cast<int>(i)});
    } else if (gas) {
        c.miccia = 110, suona(Suono::sfiato, p, 1.4f), notizia = "Il gas sfugge: via da lì!", rumore(p, 8.0f);
        if (getti.size() < 24) getti.push_back({p, {-d.x, -d.y, 0.5f}, Materia::vapore, 108});
    } else {
        suona(Suono::lamiera, p), grana(p, Grana::brace, 30, 0.04f, {-d.x, -d.y, 0.6f}), accendi({c.p.x - d.x * 0.5f, c.p.y - d.y * 0.5f, c.p.z}, 5 * TIC, causa_ == Causa::altrui ? Causa::altrui : Causa::ambiente, 0.5f);
    }
}

void Mondo::divampa_macchia(std::size_t i, Causa di) {
    const Macchia q = macchie[i];
    macchie.erase(macchie.begin() + static_cast<std::ptrdiff_t>(i));
    accendi(q.p, 6 * TIC, di, std::max(0.4f, q.raggio * 0.7f));
    for (int k = 0; k < 4 && q.raggio > 0.4f; ++k) {
        const float a = q.p.x * 3 + PI / 2 * static_cast<float>(k);
        const Punto p{q.p.x + 0.6f * q.raggio * std::cos(a), q.p.y + 0.6f * q.raggio * std::sin(a), q.p.z};
        if (m_.vede({q.p.x, q.p.y, q.p.z + 0.1f}, {p.x, p.y, p.z + 0.1f})) accendi(p, 5 * TIC, di, 0.42f);
    }
    ++g.incendi;
    if (Cosa& c = cose[static_cast<std::size_t>(q.fusto)]; c.presente && c.miccia < 0 && lontano(c.p, q.p) < 1.2f) c.miccia = 80, notizia = "La fiamma risale verso il fusto!";
}

void Mondo::muovi_macchie() {
    for (std::size_t i = 0; i < macchie.size(); ++i) {
        Macchia& q = macchie[i];
        if (Cosa& c = cose[static_cast<std::size_t>(q.fusto)]; c.presente && c.perde > 0) {
            --c.perde, q.raggio = std::min(0.95f, q.raggio + 0.0021f);
            if (c.perde % 60 == 30) segni.push_back({static_cast<int>(q.p.x), static_cast<int>(q.p.y), 4, q.p.x, q.p.y, Segno::chiazza, static_cast<std::uint32_t>(q.fusto) * 31u + 7u, Materia::nafta, 0, q.raggio * 1.7f});
        }
        const auto f = std::find_if(fuochi.begin(), fuochi.end(), [&](const Fuoco& k) { return lontano(k.p, q.p) < q.raggio + 0.6f * k.raggio && std::abs(k.p.z - q.p.z) < 0.4f; });
        if (f != fuochi.end() && f->vita < f->durata - 8) { const Causa di = f->di; divampa_macchia(i--, di); }
    }
    for (Cosa& c : cose)                                    // un fusto o una bombola nel fuoco
        if (c.presente && c.tipo == Cosa::arredo && c.miccia < 0 && (c.nome == "fusto" || c.nome == "bombole") && tempo % 10 == 0)
            for (const Fuoco& f : fuochi) if (lontano(f.p, c.p) < f.raggio + 0.2f && std::abs(f.p.z - c.p.z) < 0.4f) { if ((c.danno += 6) > 70) c.miccia = 70; break; }
}

// --- e loro -----------------------------------------------------------------------------------------------------------

// Chi comanda non gira intorno a una sedia
void Mondo::sfascia_davanti(const Guardia& a) {
    if (!a.cammina || !a.allertata || tempo % 9 != 0) return;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& c = cose[i];
        if (!c.presente || c.tipo != Cosa::arredo || !c.fatta || c.raggio <= 0 || !tiene(*c.fatta) || std::abs(c.p.z - a.p.z) > 0.5f || lontano(c.p, a.p) > 0.55f + c.raggio) continue;
        const Punto d{std::cos(a.ang), std::sin(a.ang), 0.2f};
        if ((c.p.x - a.p.x) * d.x + (c.p.y - a.p.y) * d.y < 0) continue;
        causa_ = Causa::altrui;
        return urta(i, {c.p.x, c.p.y, c.p.z + 0.4f}, d, 70);
    }
}

// Una guardia svelta di testa si fa un riparo con quello che trova
bool Mondo::si_ripara(Guardia& a, float d) {
    if (a.in_riparo || d < 2.8f || d > 12.0f || a.da_vista > 5 * TIC || a.ira > 0) return false;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& c = cose[i];
        if (static_cast<int>(i) == g.tiene || maneggio(c) != Maneggio::ribalta || std::abs(c.p.z - a.p.z) > 0.3f || lontano(c.p, a.p) > 1.0f) continue;
        const float verso = std::atan2(g.p.y - c.p.y, g.p.x - c.p.x);
        if ((g.p.x - a.p.x) * (c.p.x - a.p.x) + (g.p.y - a.p.y) * (c.p.y - a.p.y) <= 0) continue;      // deve stare fra lui e chi gioca
        if (caso_.uno() > 0.25f + 0.6f * a.animo.disciplina) return false;
        ribalta(i, verso), ++ripari;
        a.cammino.clear(), a.in_riparo = true, a.ang = verso, fase(a, Fase::sospetto, 26);
        return true;
    }
    return false;
}

}  // namespace officina
