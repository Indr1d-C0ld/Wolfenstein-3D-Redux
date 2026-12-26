#include <algorithm>
#include <cmath>

#include "nucleo/carriera.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/rifugio.hpp"

// Il Mulino da percorrere a piedi: la sala con le mole al centro, tre stanze a nord, il dormitorio a ovest, dispensa e trofei a
// est, il poligono lungo il vecchio canale e il cortile a sud. La pianta è sempre la stessa: cambia ciò che c'è dentro.
namespace officina {
namespace {
constexpr int W = 32, H = 23;
constexpr float NORD = -1.5707963f, SUD = 1.5707963f, EST = 0.0f, OVEST = 3.1415927f;
struct Vano { int x, y, w, h; float alto; int px, py; };      // px, py: la sua porta, nel muro della sala
constexpr std::array<Vano, STANZE> VANI{{{5, 1, 6, 5, 1.25f, 9, 6}, {12, 1, 5, 5, 1.25f, 14, 6}, {1, 15, 14, 4, 1.35f, 11, 14}, {18, 1, 6, 5, 1.25f, 20, 6}, {23, 7, 5, 4, 1.25f, 22, 8}, {23, 12, 8, 5, 1.30f, 22, 12}, {1, 7, 6, 7, 1.20f, 7, 10}}};
constexpr Vano SALA{8, 7, 14, 7, 1.20f, 0, 0}, CORTILE{16, 15, 6, 7, 3.0f, 18, 14};
const Vano& vano(Stanza s) { return VANI[static_cast<std::size_t>(s)]; }
bool entro(const Vano& v, float x, float y) { return x >= static_cast<float>(v.x) && y >= static_cast<float>(v.y) && x < static_cast<float>(v.x + v.w) && y < static_cast<float>(v.y + v.h); }

// Dove sta ognuno quando la sua stanza è in piedi, e dove aspetta se non lo è
struct Luogo { Stanza stanza; Punto li, sala; float ang; };
constexpr std::array<Luogo, ABITANTI> LUOGHI{{
    {Stanza::dispensa, {26.4f, 9.6f, 0}, {20.9f, 9.9f, 0}, OVEST}, {Stanza::QUANTE, {17.2f, 17.4f, 0}, {17.2f, 17.4f, 0}, NORD}, {Stanza::banco, {15.7f, 3.3f, 0}, {12.6f, 7.7f, 0}, OVEST},
    {Stanza::radio, {22.6f, 3.6f, 0}, {18.4f, 7.7f, 0}, OVEST}, {Stanza::QUANTE, {16.6f, 13.2f, 0}, {16.6f, 13.2f, 0}, NORD}, {Stanza::rastrelliera, {5.8f, 4.4f, 0}, {8.8f, 8.3f, 0}, EST}}};
Punto posto_di(const Carriera& c, Abitante a) {
    const Luogo& l = LUOGHI[static_cast<std::size_t>(a)];
    return l.stanza == Stanza::QUANTE || c.casa.grado(l.stanza) ? l.li : l.sala;
}
constexpr std::array<Punto, ANGOLI> ANGOLO{{{8.6f, 7.6f, 0}, {21.4f, 7.6f, 0}, {8.6f, 13.4f, 0}, {21.4f, 13.4f, 0}, {16.6f, 21.4f, 0}, {21.4f, 21.4f, 0}}};

bool e_persona(const std::string& n) { for (int k = 0; k < ABITANTI; ++k) if (n == persona(static_cast<Abitante>(k)).figura) return true; return false; }

// Le armi: tre per scaffale, uno scaffale accanto all'altro
int scaffali(const Carriera& c) { return c.casa.grado(Stanza::rastrelliera) ? 3 + c.casa.grado(Stanza::rastrelliera) : 0; }
Punto posa_arma(const Carriera& c, int k) {
    const int n = scaffali(c);
    if (!n || k >= 3 * n) return {9.7f + 0.55f * static_cast<float>(k % 3), 12.75f + 0.35f * static_cast<float>(k / 3 % 2), 0.48f};       // sul tavolo della sala
    return {5.52f + static_cast<float>(k / 3) * 0.99f, 1.36f, std::array<float, 3>{0.66f, 0.43f, 0.20f}[static_cast<std::size_t>(k % 3)]};
}
}  // namespace

Stanza stanza_di(const Punto& p) {
    for (int k = 0; k < STANZE; ++k) if (entro(VANI[static_cast<std::size_t>(k)], p.x, p.y)) return static_cast<Stanza>(k);
    return Stanza::QUANTE;
}

Mappa mulino(const Carriera& c) {
    const Rifugio& r = c.casa;
    Cella pieno;
    pieno.muro = true, pieno.f = 0, pieno.c = 1, pieno.lato = Sup::sasso, pieno.alto = Sup::sasso;
    Mappa m(W, H, pieno);
    m.titolo = "Il Mulino", m.palette = "castello";
    m.partenza = {15.0f, 12.9f, 0}, m.partenza_ang = NORD;
    m.ambiente = {0.17f, 0.16f, 0.18f}, m.luna = {0.35f, 0.25f, 0.9f}, m.luna_colore = {0.36f, 0.46f, 0.72f};
    auto metti = [&m](const char* t, float x, float y, float ang, float z = 0) { m.oggetti.push_back({t, {x, y, z}, ang}); };
    auto luce = [&m](float x, float y, float z, const Chiarore& l, float forza, float raggio) { m.luci.push_back({{x, y, z}, l.r * forza, l.g * forza, l.b * forza, raggio, Gruppo::fissa}); };

    auto scava = [&](const Vano& v, const Tinteggio& t, bool in_piedi) {
        const Pelle& q = pelle(t.muro);
        for (int y = v.y; y < v.y + v.h; ++y)
            for (int x = v.x; x < v.x + v.w; ++x) {
                Cella k;
                k.muro = false, k.f = 0, k.c = v.alto, k.pav = in_piedi ? suolo(t.pavimento).pav : (x * 7 + y * 5) % 3 ? Sup::selciato : Sup::calcinacci, k.sof = in_piedi ? Sup::solaio : Sup::sasso;
                k.lato = in_piedi ? q.lato : Sup::sasso, k.alto = in_piedi ? q.alto : Sup::sasso;
                m.at(x, y) = k;
            }
        // un muro fra due stanze mostra a ciascuna la sua pelle
        auto riveste = [&](int x, int y, std::size_t faccia) {
            Cella& k = m.at(x, y);
            if (!k.muro) return;
            const bool crepa = !in_piedi && (x * 3 + y * 5) % 4 == 0;
            k.pelle[faccia] = in_piedi ? q.lato : crepa ? Sup::breccia_pietra : Sup::sasso, k.pelle_alta[faccia] = in_piedi ? q.alto : Sup::sasso;
        };
        for (int x = v.x; x < v.x + v.w; ++x) riveste(x, v.y - 1, 3), riveste(x, v.y + v.h, 2);
        for (int y = v.y; y < v.y + v.h; ++y) riveste(v.x - 1, y, 1), riveste(v.x + v.w, y, 0);
    };
    const Tinteggio& sala = r.stile[STANZE];
    scava(SALA, sala, true);
    for (int k = 0; k < STANZE; ++k) scava(VANI[static_cast<std::size_t>(k)], r.stile[static_cast<std::size_t>(k)], r.gradi[static_cast<std::size_t>(k)] > 0);
    scava(CORTILE, {3, 1, 0}, true);
    for (int y = SALA.y; y < SALA.y + SALA.h; ++y) for (int x = SALA.x; x < SALA.x + SALA.w; ++x) m.at(x, y).volta = Cella::lungo_x, m.at(x, y).rialzo = 0.55f;
    for (int y = CORTILE.y; y < CORTILE.y + CORTILE.h; ++y) for (int x = CORTILE.x; x < CORTILE.x + CORTILE.w; ++x) m.at(x, y).cielo = m.at(x, y).bagnato = true, m.at(x, y).sof = Sup::cielo;

    // le porte: una rovina ne ha perso il battente
    auto porta = [&](const Vano& v, bool in_piedi) {
        Cella k;
        k.muro = false, k.f = 0, k.c = 1, k.pav = Sup::assito, k.sof = Sup::solaio, k.alto = pelle(sala.muro).alto;
        const bool lungo_x = m.at(v.px - 1, v.py).muro == false || m.at(v.px + 1, v.py).muro == false;
        if (in_piedi) k.porta = lungo_x ? Cella::lungo_x : Cella::lungo_y, k.uso = Uso::porta, k.lato = Sup::uscio;
        else k.lato = Sup::breccia_legno;
        m.at(v.px, v.py) = k;
    };
    for (int k = 0; k < STANZE; ++k) porta(VANI[static_cast<std::size_t>(k)], r.gradi[static_cast<std::size_t>(k)] > 0);
    porta(CORTILE, true);

    // --- la sala
    const Chiarore& ls = lume(sala.luce);
    for (float x : {11.0f, 19.0f}) metti("lampadario", x, 10.5f, 0, 0.42f), luce(x, 10.5f, 1.15f, ls, 0.95f, 6.5f);
    luce(15.0f, 8.4f, 0.85f, ls, 0.55f, 4.0f), luce(15.0f, 12.6f, 1.0f, ls, 0.45f, 4.0f);
    metti("macina", 18.6f, 10.4f, SUD);
    metti("carte", 15.0f, 9.4f, SUD), metti("progetti", 11.6f, 8.1f, SUD);
    metti("stufa", 8.6f, 10.0f + 1.6f, EST), m.luci.push_back({{9.2f, 11.6f, 0.35f}, 1.5f, 0.65f, 0.22f, 2.6f, Gruppo::tremula});
    metti("tavola", 13.2f, 7.8f, SUD), metti("botte", 21.4f, 11.8f, 0), metti("spighe", 17.5f, 7.5f, 0), metti("giara", 17.6f, 11.6f, 0);
    if (!scaffali(c)) metti("tavola", 10.2f, 12.9f, NORD);
    for (int k = 0; k < ANGOLI; ++k) if (const int q = r.angoli[static_cast<std::size_t>(k)]) metti(ornamento(q).oggetto, ANGOLO[static_cast<std::size_t>(k)].x, ANGOLO[static_cast<std::size_t>(k)].y, k == 0 || k == 1 ? SUD : NORD);
    // --- il cortile
    metti("pozzo", 19.6f, 18.8f, 0), metti("lampione", 16.6f, 15.6f, SUD), m.luci.push_back({{16.9f, 16.0f, 1.1f}, 1.9f, 1.4f, 0.7f, 5.5f, Gruppo::fissa});
    metti("botte", 21.4f, 15.6f, 0), metti("alberello", 21.3f, 17.6f, 0);

    // --- le stanze: rovine da sgomberare, oppure ciò che ci si è costruito
    for (int k = 0; k < STANZE; ++k) {
        const auto s = static_cast<Stanza>(k);
        const Vano& v = vano(s);
        const int g = r.grado(s);
        const float x = static_cast<float>(v.x), y = static_cast<float>(v.y), w = static_cast<float>(v.w), h = static_cast<float>(v.h), cx = x + w / 2, cy = y + h / 2;
        if (!g) {
            metti("macerie", x + w * 0.25f, y + h * 0.3f, 0.6f), metti("macerie", x + w * 0.78f, y + h * 0.7f, 2.4f), metti("macerie", x + w * 0.62f, y + h * 0.2f, 4.1f);
            m.luci.push_back({{cx, cy, 0.9f}, 0.30f, 0.36f, 0.50f, std::max(w, h) * 0.7f, Gruppo::fissa});
            continue;
        }
        const Chiarore& l = lume(r.stile[static_cast<std::size_t>(k)].luce);
        const int file = w > 9 ? 3 : 1;
        for (int i = 0; i < file; ++i) {
            const float lx = file > 1 ? 4.4f + 4.9f * static_cast<float>(i) : cx;       // al poligono l'ultima resta alle spalle di chi tira
            const float ly = file > 1 ? y + 0.45f : cy;              // e le altre di lato, fuori dalla linea di tiro
            metti("lampada", lx, ly, 0, v.alto), luce(lx, ly, v.alto - 0.25f, l, 1.0f, 5.5f);
        }
        switch (s) {
            case Stanza::rastrelliera:
                for (int i = 0; i < scaffali(c); ++i) metti("scaffale", 5.52f + static_cast<float>(i) * 0.99f, 1.34f, SUD);
                metti("tavola", 6.6f, 3.6f, SUD);
                break;
            case Stanza::banco:
                metti("banco_arm", 14.5f, 1.45f, SUD), metti("stufa", 12.5f, 1.5f, SUD);
                if (g > 1) metti("munizionamento", 16.4f, 1.6f, SUD);
                if (g > 2) metti("lance", 12.5f, 4.5f, EST);
                break;
            case Stanza::poligono:
                for (int i = 0; i < 3; ++i) metti("bersaglio", 2.0f, 16.0f + static_cast<float>(i), EST);
                for (int i = 0; i < 4; ++i) m.at(12, 15 + i).ringhiera |= 1;
                metti("tavolo", 14.4f, 18.4f, OVEST);
                break;
            case Stanza::radio:
                metti("radio", 21.0f, 1.5f, SUD), metti("tavolo", 19.0f, 1.7f, SUD);
                if (g > 1) metti("generatore", 23.4f, 1.6f, SUD);
                if (g > 2) metti("piantana", 18.5f, 4.5f, 0);
                break;
            case Stanza::dispensa:
                for (int i = 0; i < g; ++i) metti("botte", 23.6f + 0.7f * static_cast<float>(i), 10.5f, 0);
                metti("tavola", 25.4f, 7.6f, SUD), metti("giara", 27.4f, 7.6f, 0), metti("pentole", 26.6f, 8.0f, 0, v.alto);
                if (g > 1) metti("vaso", 23.5f, 7.5f, 0), metti("giara", 26.9f, 7.5f, 0);
                if (g > 2) metti("spighe", 27.5f, 10.5f, 0);
                break;
            case Stanza::trofei: {
                for (int i = 0; i < (g * 10 + 2) / 3; ++i) metti("mensola", 24.0f + 1.25f * static_cast<float>(i % 5), i < 5 ? 12.45f : 16.55f, i < 5 ? SUD : NORD);
                int posto = 0;
                for (int q = 0; q < REPERTI && posto < g * 10; ++q) {
                    if (!c.pezzi[static_cast<std::size_t>(q)]) continue;
                    const int b = posto / 3;
                    m.oggetti.push_back({std::string("r_") + reperto(q).sigla, {24.0f + 1.25f * static_cast<float>(b % 5) + 0.27f * static_cast<float>(posto % 3 - 1), b < 5 ? 12.47f : 16.53f, 0.46f}, 0});
                    ++posto;
                }
                if (g > 2) {
                    constexpr std::array<const char*, 5> RICORDO{"armatura", "coltura", "lance", "scafandro", "semaforo"};
                    for (int q = 0; q < 5; ++q) if (c.conto(static_cast<Conto>(static_cast<int>(Conto::castellano) + q)) > 0) metti(RICORDO[static_cast<std::size_t>(q)], 30.5f, 12.55f + 0.95f * static_cast<float>(q), OVEST);
                }
                break;
            }
            case Stanza::dormitorio:
                for (int i = 0; i < 2 * g; ++i) metti("branda", i % 2 ? 5.7f : 2.0f, 7.9f + 2.1f * static_cast<float>(i / 2), i % 2 ? OVEST : EST);
                metti("stufa", 3.9f, 13.4f, NORD), metti("tavolo", 3.9f, 7.7f, SUD), metti("valigie", 6.4f, 13.4f, NORD);
                break;
            default: break;
        }
    }
    for (int k = 0; k < ABITANTI; ++k)
        if (const auto a = static_cast<Abitante>(k); abita(c, a)) { const Punto p = posto_di(c, a); metti(persona(a).figura, p.x, p.y, LUOGHI[static_cast<std::size_t>(k)].ang); }
    m.sale.push_back({"sala", SALA.x, SALA.y, SALA.w, SALA.h});
    for (int k = 0; k < STANZE; ++k) { const Vano& v = VANI[static_cast<std::size_t>(k)]; m.sale.push_back({"stanza" + std::to_string(k), v.x, v.y, v.w, v.h}); }
    m.sale.push_back({"cortile", CORTILE.x, CORTILE.y, CORTILE.w, CORTILE.h});
    m.completa();
    return m;
}

std::vector<Postazione> postazioni(const Carriera& c) {
    std::vector<Postazione> v;
    v.push_back({Postazione::partenza, 0, {15.0f, 9.4f, 0}, 1.5f}), v.push_back({Postazione::lavori, STANZE, {11.6f, 8.1f, 0}, 1.4f});
    for (int k = 0; k < STANZE; ++k) {
        const auto s = static_cast<Stanza>(k);
        const Vano& q = vano(s);
        if (!c.casa.grado(s)) { v.push_back({Postazione::lavori, k, {static_cast<float>(q.x) + static_cast<float>(q.w) / 2, static_cast<float>(q.y) + static_cast<float>(q.h) / 2, 0}, std::max(1.6f, static_cast<float>(std::max(q.w, q.h)) * 0.55f)}); continue; }
        switch (s) {
            case Stanza::rastrelliera: for (int i = 0; i < scaffali(c); ++i) v.push_back({Postazione::stanza, k, {5.52f + static_cast<float>(i) * 0.99f, 1.34f, 0}, 1.5f}); break;
            case Stanza::banco: v.push_back({Postazione::stanza, k, {14.5f, 1.45f, 0}, 1.5f}); break;
            case Stanza::poligono: v.push_back({Postazione::stanza, k, {14.4f, 18.4f, 0}, 1.4f}); break;
            case Stanza::radio: v.push_back({Postazione::stanza, k, {21.0f, 1.5f, 0}, 1.5f}); break;
            case Stanza::dispensa: v.push_back({Postazione::stanza, k, {25.4f, 7.6f, 0}, 1.5f}); break;
            case Stanza::trofei: for (int i = 0; i < (c.casa.grado(s) * 10 + 2) / 3; ++i) v.push_back({Postazione::album, 0, {24.0f + 1.25f * static_cast<float>(i % 5), i < 5 ? 12.45f : 16.55f, 0}, 1.3f}); break;
            default: break;
        }
    }
    if (!c.casa.grado(Stanza::rastrelliera)) v.push_back({Postazione::stanza, static_cast<int>(Stanza::rastrelliera), {10.2f, 12.9f, 0}, 1.4f});       // le prime due stanno sul tavolo
    for (int k = 0; k < ABITANTI; ++k) if (const auto a = static_cast<Abitante>(k); abita(c, a)) v.push_back({Postazione::abitante, k, posto_di(c, a), 1.5f});
    return v;
}

int davanti(const std::vector<Postazione>& v, const Punto& p, float ang) {
    int k = -1;
    float meglio = 1e6f;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const float dx = v[i].p.x - p.x, dy = v[i].p.y - p.y, d = std::sqrt(dx * dx + dy * dy);
        if (d > v[i].raggio) continue;
        const float giro = std::abs(std::remainder(std::atan2(dy, dx) - ang, 6.2831853f));
        const bool rovina = v[i].che == Postazione::lavori && v[i].quale < STANZE;             // una rovina è tutta la stanza
        if (!rovina && giro > 0.75f) continue;
        if (rovina && stanza_di(p) != static_cast<Stanza>(v[i].quale)) continue;
        if (const float q = d + giro + (rovina ? 1.0f : 0.0f); q < meglio) meglio = q, k = static_cast<int>(i);
    }
    return k;
}

void arreda(Mondo& m, const Carriera& c) {
    m.casa = true, m.armato = false, m.impegno = {};         // una radio e delle casse, qui, non sono un incarico
    std::erase_if(m.cose, [](const Cosa& q) { return q.tipo == Cosa::arma; });
    for (std::size_t k = 0; k < c.casa.rastrelliera.size(); ++k) {
        Cosa q = m.crea(immagine(c.casa.rastrelliera[k].modello), posa_arma(c, static_cast<int>(k)), 0);
        q.pezzo = c.casa.rastrelliera[k], q.ang = SUD;           // di fianco, come si appende un'arma
        m.cose.push_back(q);
    }
}

void saluta(Mondo& m) {
    for (Cosa& c : m.cose) {
        if (!e_persona(c.nome)) continue;
        const float dx = m.g.p.x - c.p.x, dy = m.g.p.y - c.p.y;
        if (dx * dx + dy * dy > 16.0f || dx * dx + dy * dy < 0.01f) continue;
        c.ang += std::clamp(std::remainder(std::atan2(dy, dx) - c.ang, 6.2831853f), -0.045f, 0.045f);
    }
}
}  // namespace officina
