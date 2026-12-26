// Gli oggetti hanno un corpo: pesano, si urtano, rotolano, si ribaltano, galleggiano, cadono addosso a chi c'è sotto.
// Il motore è fisica.cpp e non sa nulla del gioco; qui si decide che corpo ha ogni cosa, chi la spinge, e che cosa succede quando sbatte.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr std::size_t TANTE = 160;                          // schegge vere a terra: oltre, spariscono le più vecchie
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }

// Le misure sono quelle dei modelli disegnati; la densità è rispetto all'acqua, sotto uno si galleggia
struct Stampo { const char* nome; Sagoma s; float chili, densita, attrito, rimbalzo, volve; };
constexpr auto TONDO = Sagoma::cilindro;
constexpr auto CASSA = Sagoma::scatola;
constexpr Stampo STAMPI[] = {
    {"fusto", {TONDO, {0.21f, 0.21f, 0.30f}, 0}, 60, 0.75f, 0.55f, 0.18f, 0.25f},       {"barile", {TONDO, {0.215f, 0.215f, 0.285f}, 0}, 48, 0.72f, 0.55f, 0.18f, 0.25f},
    {"botte", {TONDO, {0.26f, 0.26f, 0.29f}, 0}, 45, 0.70f, 0.60f, 0.12f, 0.35f},       {"vaso", {TONDO, {0.15f, 0.15f, 0.12f}, 0}, 4, 1.6f, 0.55f, 0.10f, 0.8f},
    {"giara", {TONDO, {0.145f, 0.145f, 0.285f}, 0}, 9, 1.5f, 0.55f, 0.10f, 0.6f},       {"spighe", {TONDO, {0.11f, 0.11f, 0.50f}, -0.28f}, 5, 0.5f, 0.60f, 0.05f, 2.0f},
    {"alberello", {TONDO, {0.18f, 0.18f, 0.50f}, -0.26f}, 14, 0.6f, 0.65f, 0.05f, 2.5f}, {"piantana", {TONDO, {0.12f, 0.12f, 0.40f}, -0.18f}, 8, 2.2f, 0.50f, 0.12f, 1.0f},
    {"stendardo", {TONDO, {0.13f, 0.13f, 0.60f}, -0.34f}, 6, 0.6f, 0.60f, 0.05f, 2.5f}, {"valigie", {CASSA, {0.16f, 0.24f, 0.19f}, 0}, 12, 0.4f, 0.60f, 0.10f, 1.0f},
    {"remi", {CASSA, {0.086f, 0.20f, 0.43f}, -0.10f}, 9, 0.6f, 0.55f, 0.12f, 1.0f},     {"panca", {CASSA, {0.14f, 0.30f, 0.23f}, -0.05f}, 30, 0.7f, 0.60f, 0.08f, 1.5f},
    {"tavolo", {TONDO, {0.35f, 0.35f, 0.24f}, 0}, 38, 0.7f, 0.60f, 0.08f, 3.5f},        {"tavola", {CASSA, {0.30f, 0.45f, 0.33f}, 0}, 40, 0.6f, 0.60f, 0.08f, 1.5f},
    {"branda", {CASSA, {0.175f, 0.345f, 0.215f}, -0.03f}, 34, 0.6f, 0.60f, 0.08f, 1.5f}, {"scafandro", {CASSA, {0.155f, 0.22f, 0.45f}, -0.12f}, 50, 1.1f, 0.60f, 0.05f, 1.5f},
    {"armatura", {CASSA, {0.16f, 0.22f, 0.60f}, -0.12f}, 45, 5.0f, 0.50f, 0.10f, 1.5f}, {"lance", {CASSA, {0.10f, 0.46f, 0.60f}, -0.15f}, 22, 1.2f, 0.55f, 0.10f, 1.5f},
    {"carrello", {CASSA, {0.34f, 0.24f, 0.29f}, -0.08f}, 70, 1.5f, 0.35f, 0.08f, 1.5f}, {"bombole", {CASSA, {0.10f, 0.22f, 0.32f}, 0}, 55, 2.5f, 0.50f, 0.15f, 1.0f},
    {"cassetta", {CASSA, {0.17f, 0.17f, 0.18f}, 0}, 11, 0.45f, 0.58f, 0.10f, 1.2f},     {"rocchio", {TONDO, {0.35f, 0.35f, 0.157f}, 0}, 120, 2.5f, 0.65f, 0.06f, 0.5f}};
constexpr Stampo LAMPADARIO{"lampadario", {TONDO, {0.225f, 0.225f, 0.17f}, -0.06f}, 26, 5.0f, 0.45f, 0.10f, 1.0f};
constexpr Stampo PEZZI[] = {                                // nell'ordine di Mondo::Pezzo
    {"mattoni", {CASSA, {0.048f, 0.083f, 0.050f}, 0}, 6.0f, 1.9f, 0.65f, 0.12f, 1.5f},   {"mattone", {CASSA, {0.031f, 0.046f, 0.026f}, 0}, 1.6f, 1.9f, 0.65f, 0.15f, 1.5f},
    {"sasso", {CASSA, {0.063f, 0.072f, 0.060f}, 0}, 5.0f, 2.4f, 0.65f, 0.12f, 1.2f},     {"scaglia", {CASSA, {0.034f, 0.038f, 0.030f}, 0}, 1.0f, 2.4f, 0.65f, 0.18f, 1.2f},
    {"asse", {CASSA, {0.029f, 0.143f, 0.015f}, 0}, 2.0f, 0.6f, 0.55f, 0.15f, 1.5f},      {"scheggia", {CASSA, {0.014f, 0.083f, 0.012f}, 0}, 0.5f, 0.6f, 0.55f, 0.15f, 1.5f},
    {"lamiera", {CASSA, {0.065f, 0.090f, 0.019f}, 0}, 2.2f, 7.0f, 0.45f, 0.18f, 1.5f}};
const Stampo* stampo(const std::string& n) {
    const auto k = std::find_if(std::begin(STAMPI), std::end(STAMPI), [&n](const Stampo& s) { return n == s.nome; });
    return k == std::end(STAMPI) ? nullptr : &*k;
}
bool mensa(const std::string& n) { return n == "tavolo" || n == "tavola" || n == "panca"; }      // ciò che rovesciato fa da riparo
Corpo da_stampo(const Stampo& s, float chili) {
    Corpo c;
    c.s = s.s, c.densita = s.densita, c.attrito = s.attrito, c.rimbalzo = s.rimbalzo, c.volve = s.volve;
    c.pesa(chili);
    return c;
}
float regola(Regole::Fisica k) { return static_cast<float>(in_vigore().fisica[static_cast<std::size_t>(k)]) / 100.0f; }
}  // namespace

const char* Mondo::nome_pezzo(int k) { return PEZZI[static_cast<std::size_t>(k)].nome; }

const Corpo* Mondo::corpo_di(const Cosa& c) const { return c.corpo < 0 ? nullptr : &fisica.corpi[static_cast<std::size_t>(c.corpo)]; }

// Dà un corpo a una cosa, in piedi dove sta. Chi non si sposta ne ha uno fermo, contro cui si sbatte
void Mondo::incorpora(std::size_t i) {
    Cosa& c = cose[i];
    if (c.corpo >= 0 || !c.presente || (c.tipo != Cosa::arredo && c.tipo != Cosa::barile && c.tipo != Cosa::lavoro) || c.nome == "locomotiva" || c.nome == "vagone" || c.nome == "pianale") return;
    Corpo b;
    if (!c.era.empty()) c.nome = c.era, c.era.clear(), c.fatta = fibra(c.nome), c.raggio = ingombro(c.nome);
    if (c.nome == "lampadario") {
        const int x = static_cast<int>(c.p.x), y = static_cast<int>(c.p.y);
        b = da_stampo(LAMPADARIO, LAMPADARIO.chili);
        b.p = {c.p.x, c.p.y, c.p.z + 1.036f + b.s.baricentro};
        b.appeso = true, b.anello = {0, 0, b.s.m.z - b.s.baricentro}, b.gancio = {c.p.x, c.p.y, std::max(b.p.z + b.anello.z + 0.03f, m_.dentro(x, y) ? std::min(m_.at(x, y).c, c.p.z + 1.9f) : 0.0f)};
        b.catena = b.gancio.z - b.p.z - b.anello.z + 0.001f;
    } else if (const Stampo* s = stampo(c.tipo == Cosa::barile ? "barile" : c.nome); s && c.tipo != Cosa::lavoro) {
        b = da_stampo(*s, s->chili), b.q = Verso::piano(c.ang);
        b.p = {c.p.x, c.p.y, c.p.z + b.s.m.z + b.s.baricentro};
    } else {
        if (c.raggio <= 0) return;
        const float alto = c.fatta ? std::max(0.2f, c.fatta->alto) : 0.6f;
        b.s = {TONDO, {c.raggio * 0.92f, c.raggio * 0.92f, alto * 0.5f}, 0};
        b.pesa(1000), b.inv = 0, b.inerzia = {0, 0, 0}, b.p = {c.p.x, c.p.y, c.p.z + alto * 0.5f};
    }
    b.cosa = static_cast<int>(i), b.dorme = true;
    c.corpo = fisica.aggiungi(b), c.fermo = true;
}

void Mondo::scorpora(std::size_t i) {
    if (cose[i].corpo < 0) return;
    fisica.togli(cose[i].corpo), cose[i].corpo = -1;
    std::erase_if(guide_, [i](const Guida& q) { return q.cosa == static_cast<int>(i); });
}

// Pezzi veri di ciò che si è rotto: volano, rotolano, si ammucchiano, si spostano con la prossima esplosione
void Mondo::detriti(const Punto& p, const Punto& verso, Materia che, int quanti, float forza, float largo) {
    static constexpr std::uint8_t LEGNO[] = {4, 5, 4, 5, 5}, FERRO[] = {6}, COTTO[] = {0, 1, 1, 0, 3}, SASSO[] = {2, 3, 2, 3, 3};
    const std::uint8_t* v = nullptr;
    int n = 5;
    switch (che) {
        case Materia::legno: v = LEGNO; break;
        case Materia::ferro: v = FERRO, n = 1; break;
        case Materia::mattone: v = COTTO; break;
        case Materia::pietra: case Materia::intonaco: case Materia::terra: v = SASSO; break;
        default: return;
    }
    for (int k = 0; k < quanti; ++k) {
        const std::uint8_t quale = v[k % n];
        const Stampo& s = PEZZI[quale];
        Corpo b = da_stampo(s, s.chili);
        b.pezzo = quale;
        b.p = {p.x + crolli_.fra(-largo, largo), p.y + crolli_.fra(-largo, largo), p.z + crolli_.fra(-largo, largo) * 0.8f};
        const Punto asse{crolli_.fra(-1, 1), crolli_.fra(-1, 1), crolli_.fra(-1, 1)};
        const float l = lunghezza(asse), a = crolli_.fra(0, 1);
        b.q = Verso{1, 0, 0, 0};
        if (l > 0.05f) { const float r = 1.0f / std::sqrt(1.0f + a * a); b.q = {r, asse.x / l * a * r, asse.y / l * a * r, asse.z / l * a * r}; }      // un giro qualunque, senza seni né coseni
        b.v = Punto{verso.x + crolli_.fra(-0.45f, 0.45f), verso.y + crolli_.fra(-0.45f, 0.45f), verso.z + crolli_.fra(-0.1f, 0.6f)} * forza;
        b.w = asse * (2.5f * forza);
        const int x = static_cast<int>(b.p.x), y = static_cast<int>(b.p.y);
        if (!m_.dentro(x, y)) continue;
        const Cella& c = m_.at(x, y);
        if (c.muro || c.tondo || c.chiusa() || b.p.z > c.sopra(b.p.x, b.p.y) - 0.05f) continue;
        b.p.z = std::max(b.p.z, m_.appoggio(x, y, std::max(p.z, c.f), 0.3f) + 0.05f);
        if (std::any_of(fisica.corpi.begin(), fisica.corpi.end(), [&](const Corpo& q) { return !q.tolto && q.cosa >= 0 && lontano(q.p, b.p) < 0.9f && q.distanza(b.p) < 0.02f; })) continue;      // mai dentro qualcos'altro
        int schegge_ = 0, vecchia = -1;
        for (std::size_t j = 0; j < fisica.corpi.size(); ++j) {
            const Corpo& q = fisica.corpi[j];
            if (q.tolto || q.cosa >= 0) continue;
            if (++schegge_; vecchia < 0 || q.da > fisica.corpi[static_cast<std::size_t>(vecchia)].da) vecchia = static_cast<int>(j);
        }
        if (schegge_ >= static_cast<int>(TANTE)) fisica.togli(vecchia);
        fisica.aggiungi(b);
    }
}

// L'onda di uno scoppio: più si è leggeri e vicini, più si vola; prende da sotto, e fa girare
void Mondo::onda(const Punto& p, int danno, float raggio) {
    const float quanto = 3.6f * static_cast<float>(danno) * regola(Regole::spinte);
    for (Corpo& b : fisica.corpi) {
        if (b.tolto || b.inv <= 0 || (b.cosa < 0 && !b.dorme && b.da == 0)) continue;       // i pezzi nati da questo scoppio hanno già il loro slancio
        const Punto o = b.centro(), d = o - p;
        const float l = std::max(0.12f, lunghezza(d));
        if (l > raggio || !m_.vede({p.x, p.y, p.z + 0.1f}, {o.x, o.y, o.z + 0.05f})) continue;
        const float f = 1.0f - l / raggio, mole = std::min(1.0f, 0.15f + 6.0f * (b.s.m.x * b.s.m.z + b.s.m.y * b.s.m.z)), j = std::min(quanto * f * mole, b.massa * (b.cosa < 0 ? 4.5f : 7.5f));
        Punto n = d * (1.0f / l);
        n.z = std::max(n.z, 0.0f) + 0.45f, n = n * (1.0f / lunghezza(n));
        const Punto z = b.mezze();
        b.spinta({o.x - d.x / l * z.x * 0.5f, o.y - d.y / l * z.y * 0.5f, o.z - z.z * 0.35f}, n * j);
        b.dorme = false, b.calmo = 0, b.da = 0, b.presi = 0, b.mio = causa_ != Causa::altrui;
    }
}

// Un colpo su un arredo: lo smuove dove l'ha preso
void Mondo::smuove(std::size_t i, const Punto& p, const Punto& d, float forza) {
    const int k = cose[i].corpo;
    if (k < 0) return;
    Corpo& b = fisica.corpi[static_cast<std::size_t>(k)];
    if (b.inv <= 0) return;
    const Punto z = b.mezze(), o = b.centro();
    b.spinta({std::clamp(p.x, o.x - z.x, o.x + z.x), std::clamp(p.y, o.y - z.y, o.y + z.y), std::clamp(p.z, o.z - z.z, o.z + z.z)}, d * (forza * regola(Regole::spinte)));
    fisica.sveglia(k), b.mio = causa_ != Causa::altrui;
}

// Rovescia un oggetto da quella parte, o lo rimette in piedi: si fa perno sul bordo finché il peso non passa dall'altra parte, il resto lo fa il peso
void Mondo::guida(std::size_t i, float ang, bool su) {
    if (cose[i].corpo < 0) return;
    Corpo& b = fisica.corpi[static_cast<std::size_t>(cose[i].corpo)];
    if (b.inv <= 0) return;
    const Punto o = b.centro(), m = b.s.m;
    Guida q;
    q.cosa = static_cast<int>(i), q.su = su;
    Punto d{std::cos(ang), std::sin(ang), 0};
    if (su) {                                               // il bordo più basso della base resta fermo
        Punto a = vettore(b.a.z, {0, 0, 1});
        const float l = lunghezza(a);
        q.asse = l > 0.05f ? a * (1.0f / l) : b.a.x;
        const Punto base = o - b.a.z * m.z;
        float basso = 1e6f;
        for (int k = 0; k < 4; ++k) {
            const Punto e = b.a.x * (k & 1 ? m.x : -m.x) + b.a.y * (k & 2 ? m.y : -m.y);
            if (b.s.tipo == Sagoma::scatola) { if (base.z + e.z < basso) basso = base.z + e.z, q.perno = base + e; }
            else if (const Punto r = (k < 2 ? b.a.x : b.a.y) * (k & 1 ? m.x : -m.x); base.z + r.z < basso) basso = base.z + r.z, q.perno = base + r;
        }
        if (b.s.tipo == Sagoma::cilindro) {                 // il punto più basso del cerchio
            Punto r = Punto{0, 0, -1} + b.a.z * b.a.z.z;
            if (const float n = lunghezza(r); n > 0.05f) q.perno = base + r * (m.x / n);
        }
    } else {
        q.asse = {-d.y, d.x, 0};
        const float h = b.s.tipo == Sagoma::cilindro ? m.x : std::abs(scalare(b.a.x, d)) * m.x + std::abs(scalare(b.a.y, d)) * m.y;
        q.perno = o + d * h - Punto{0, 0, m.z};
    }
    std::erase_if(guide_, [&](const Guida& k) { return k.cosa == q.cosa; });
    guide_.push_back(q), fisica.sveglia(cose[i].corpo);
    b.mio = causa_ != Causa::altrui, b.presi = 0, b.da = 0;
}

// Chi cammina contro qualcosa di leggero, o che rotola, se lo porta avanti
void Mondo::spintona(const Punto& p, float raggio, float dx, float dy, float forza, bool mio) {
    const float l = std::hypot(dx, dy);
    if (l < 1e-5f) return;
    const Punto d{dx / l, dy / l, 0};
    for (std::size_t k = 0; k < fisica.corpi.size(); ++k) {
        Corpo& b = fisica.corpi[k];
        if (b.tolto || b.inv <= 0 || b.cosa < 0 || b.appeso || b.sotto() > p.z + 0.7f || b.sopra() < p.z + 0.05f || lontano(b.centro(), p) > raggio + 0.75f) continue;
        const Cosa& c = cose[static_cast<std::size_t>(b.cosa)];
        const Punto q{p.x, p.y, std::clamp(p.z + 0.35f, b.sotto(), b.sopra())};
        Punto n;
        const float dist = b.distanza(q, &n);
        if (dist > raggio + 0.06f && lontano(b.centro(), p) > raggio + c.raggio + 0.03f) continue;
        const Punto verso = b.centro() - p;
        if (verso.x * d.x + verso.y * d.y < 0.3f * std::hypot(verso.x, verso.y)) continue;
        const Punto dove = dist > 0 ? q - n * dist : q;
        if (scalare(b.velocita(dove), d) > 0.95f) continue;
        b.spinta(dove, d * (forza * regola(Regole::spinte) / TIC));
        fisica.sveglia(static_cast<int>(k)), b.mio = mio;
        if (mio && b.massa > 10 && (strascico_ += std::hypot(b.v.x, b.v.y) / TIC) > 0.5f) strascico_ = 0, suona(Suono::trascina, b.p, 0.5f), rumore(b.p, 4.0f);
    }
}

// Ciò che si muove e chi gli sta davanti: fa male secondo il peso e la velocità, e chi viene preso lo ferma
void Mondo::investe() {
    for (std::size_t k = 0; k < fisica.corpi.size(); ++k) {
        Corpo& b = fisica.corpi[k];
        if (b.tolto || b.dorme || b.inv <= 0 || b.cosa < 0 || b.appeso) continue;
        auto contro = [&](std::uint64_t chi_e, const Punto& piedi, float raggio, float alta, const Punto& vp, bool fermo, auto&& ferisce) {
            const Punto z = b.mezze(), o = b.centro();
            if (std::abs(o.x - piedi.x) > z.x + raggio || std::abs(o.y - piedi.y) > z.y + raggio || o.z - z.z > piedi.z + alta || o.z + z.z < piedi.z + 0.05f) return;
            float d = 1e6f;
            Punto n, q;
            for (const float h : {0.12f, 0.5f, 0.88f}) {
                const Punto e{piedi.x, piedi.y, piedi.z + alta * h};
                Punto m;
                if (const float v = b.distanza(e, &m); v < d) d = v, n = m, q = e;
            }
            if (d >= raggio) return;
            if (std::abs(n.z) < 0.8f) n.z = 0;
            const float l = lunghezza(n);
            if (l < 1e-4f) return;
            n = n * (1.0f / l);
            const Punto dove = q - n * std::max(0.0f, d);
            const float v = scalare(b.velocita(dove) - vp, n), cede = b.inerte(dove, n);
            bool regge = true;                              // chi cade non fa più da ostacolo: ciò che rotola va avanti
            if (v > 0) {
                if (v > 1.4f && !(b.presi & chi_e)) b.presi |= chi_e, regge = ferisce(v, dove);
                b.spinta(dove, n * ((regge ? -1.15f : -0.30f) * v / (cede + 1.0f / 75.0f)));
            }
            if (fermo && regge && d < raggio - 0.03f && v > -0.8f) b.spinta(dove, n * -std::min(6.0f, 0.25f / cede));      // chi sta in piedi non si fa attraversare
        };
        const float chili = b.massa;
        const int chi = b.cosa;
        const bool mio = b.mio;
        auto quanto = [chili](float v) { return (chili <= 15 ? 14.0f + 3.0f * chili : 40.0f + chili) * std::min(1.2f, v / (chili <= 15 ? 6.5f : 3.4f)) * regola(Regole::urti); };
        for (std::size_t quale = 0; quale < guardie.size(); ++quale) {
            Guardia& a = guardie[quale];
            if (!a.viva()) continue;
            const float mole = capo(a.tipo) ? 1.25f : 1.0f;
            contro(std::uint64_t{1} << quale % 63, a.p, 0.25f * mole, a.tipo == Tipo::cane ? 0.52f : 0.92f * mole, {}, a.cammina, [&](float v, const Punto& dove) {
                causa_ = mio ? Causa::ambiente : Causa::altrui;
                const int danno = static_cast<int>(quanto(v));
                const Punto via = b.v * (1.0f / std::max(0.1f, lunghezza(b.v)));
                suona(Suono::colpo_carne, dove), sanguina({a.p.x, a.p.y, std::max(dove.z, a.p.z + 0.4f)}, {via.x * 0.8f, via.y * 0.8f, 0}, danno / 2, false, {}, 0);
                if (mio) ++g.centrati, g.birilli = std::max(g.birilli, std::popcount(b.presi & ~(std::uint64_t{1} << 63)));
                const float peso_ = std::min(1.0f, chili / 60.0f) * std::min(v, 5.0f) * 0.018f;
                a.spinta.x += via.x * peso_, a.spinta.y += via.y * peso_;
                colpisci(a, danno, {a.p.x - via.x, a.p.y - via.y, a.p.z}, Parte::corpo);
                g.schiacciati += mio && chili > 15 && !a.viva();
                if (a.viva() && !capo(a.tipo)) a.cammino.clear(), a.cieco = a.fianco = false, fase(a, Fase::dolore, 46 + caso_.fino(20));
                rovina_.push_back({chi, v});
                return a.viva();
            });
        }
        if (esito == Esito::in_corso && !(mio && b.da < 24) && chi != g.tiene)
            contro(std::uint64_t{1} << 63, g.p, 0.21f, g.basso ? 0.46f : 0.82f, {g.vx * TIC, g.vy * TIC, 0}, false, [&](float v, const Punto& dove) {
                if (v < 2.0f) { b.presi &= ~(std::uint64_t{1} << 63); return true; }
                g.autogol += mio;
                ferisci(static_cast<int>(quanto(v) * 0.32f), dove, Colpa::crollo), rovina_.push_back({chi, v});
                return true;
            });
    }
}

// Quanto si rovina ciò che sbatte
void Mondo::sbatte(std::size_t i, float forte, float contro) {
    Cosa& c = cose[i];
    if (!c.presente) return;
    const float k = regola(Regole::urti);
    if (c.tipo == Cosa::barile) {
        if (forte * k > 3.3f) causa_ = Causa::scoppio, danneggia_barile(i, 2);
        else if (forte * k > 2.3f && contro > 20) danneggia_barile(i, 1);
        return;
    }
    if (c.tipo != Cosa::arredo || !c.fatta) return;
    const Fibra& f = *c.fatta;
    const bool fragile = f.che == Materia::coccio || f.che == Materia::vetro;
    if (!tiene(f)) { if (forte > 2.2f) reagisce_cosa(i, {c.p.x, c.p.y, c.p.z + 0.3f}, {0, 0, 1}, static_cast<int>(forte * 7 * k)); return; }
    if (forte * k < (fragile ? 1.7f : 2.0f)) return;
    c.danno += fragile ? tiene(f) : static_cast<int>(forte * 6.0f * k * std::clamp(contro / 40.0f, 0.4f, 1.6f)), c.trema = 8;
    if (c.danno >= tiene(f)) {
        const Corpo* b = corpo_di(c);
        const Punto v = b ? b->v : Punto{};
        rompi(i, {std::clamp(v.x * 0.25f, -1.0f, 1.0f), std::clamp(v.y * 0.25f, -1.0f, 1.0f), 0.4f});
    }
}

void Mondo::muovi_fisica() {
    for (std::size_t i = 0; i < cose.size(); ++i) {
        Cosa& c = cose[i];
        if (c.corpo >= 0 && !c.presente) scorpora(i);
        else if (c.corpo < 0 && c.presente && static_cast<int>(i) != g.tiene && (c.nome == "rocchio" || c.nome == "anta")) incorpora(i);
    }
    for (; cambiate_viste_ < cambiate.size(); ++cambiate_viste_) {      // un muro in meno: ciò che ci stava appoggiato lo sa
        const int n = cambiate[cambiate_viste_], x = n % m_.larghezza(), y = n / m_.larghezza();
        fisica.sveglia({static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, m_.at(x, y).f + 0.5f}, 1.4f);
    }
    fisica.gravita = 9.0f * regola(Regole::gravita);
    if (m_.allagabile()) {
        if (std::abs(fisica.pelo - livello) > 0.012f) {
            fisica.pelo = livello;
            for (Corpo& b : fisica.corpi) if (!b.tolto && b.dorme && b.inv > 0 && b.sotto() < livello + 0.03f && b.densita < 1.2f) b.dorme = false, b.calmo = 0;
        }
    }
    for (std::size_t n = 0; n < guide_.size(); ++n) {
        Guida& q = guide_[n];
        const Cosa& c = cose[static_cast<std::size_t>(q.cosa)];
        Corpo* b = c.corpo >= 0 ? &fisica.corpi[static_cast<std::size_t>(c.corpo)] : nullptr;
        if (!b || ++q.tempo > 60 || (q.su ? b->a.z.z > 0.97f : b->a.z.z < 0.42f)) { guide_.erase(guide_.begin() + static_cast<std::ptrdiff_t>(n--)); continue; }
        const float giro = q.su ? 4.2f : std::min(4.6f, 1.6f + 0.2f * static_cast<float>(q.tempo));
        fisica.sveglia(c.corpo), b->w = q.asse * giro, b->v = vettore(b->w, b->p - q.perno);
    }
    if (fisica.corpi.empty()) return;
    const Causa di = causa_;
    rovina_.clear(), investe();
    fisica.passo(m_, 1.0f / TIC);
    racconta_urti();
    for (const auto& [i, v] : rovina_) sbatte(static_cast<std::size_t>(i), std::max(v, 3.0f), 75);
    posa_cose();
    causa_ = di;
}

// Gli urti dell'ultimo passo: rumore, danni a tutti e due, e a ciò contro cui si è sbattuto
void Mondo::racconta_urti() {
    if (fisica.botte.empty()) return;
    struct Lato { int cosa = -1, pezzo = -1; float massa = 0; bool mio = false; Punto p, v; };
    auto lato = [this](int k) {
        Lato r;
        if (k < 0) return r;
        const Corpo& b = fisica.corpi[static_cast<std::size_t>(k)];
        return Lato{b.cosa, b.cosa < 0 ? b.pezzo : -1, b.inv > 0 ? b.massa : 200.0f, b.mio, b.centro(), b.v};
    };
    struct Fatto { Botta b; Lato x, y; };
    std::vector<Fatto> fatti;                               // da qui in poi i corpi possono cambiare posto
    for (const Botta& b : fisica.botte) if (b.forte > 0.9f && std::isfinite(b.p.x + b.p.y + b.p.z) && b.p.x > 0 && b.p.y > 0 && m_.dentro(static_cast<int>(b.p.x), static_cast<int>(b.p.y))) fatti.push_back({b, lato(b.a), lato(b.b)});
    std::stable_sort(fatti.begin(), fatti.end(), [](const Fatto& a, const Fatto& b) { return a.b.forte * a.x.massa > b.b.forte * b.x.massa; });
    int voci = 0;
    for (const Fatto& q : fatti) {
        const float forte = q.b.forte;
        const bool mio = q.x.mio || q.y.mio;
        auto materia_di = [this](const Lato& l) {
            if (l.pezzo >= 0) return l.pezzo < 2 ? Materia::mattone : l.pezzo < 4 ? Materia::pietra : l.pezzo < 6 ? Materia::legno : Materia::ferro;
            const Cosa& c = cose[static_cast<std::size_t>(l.cosa)];
            return c.tipo == Cosa::barile || c.nome == "lampadario" ? Materia::ferro : c.fatta ? c.fatta->che : Materia::legno;
        };
        const Materia che = materia_di(q.x);
        if (voci < 4 && forte > 1.1f) {
            const float volume = std::min(1.2f, forte / 5.0f * (0.35f + 0.65f * std::min(1.0f, q.x.massa / 25.0f)));
            const Suono voce = q.x.pezzo >= 0 ? (che == Materia::legno ? Suono::colpo_legno : che == Materia::ferro ? Suono::colpo_metallo : Suono::rimbalzo) : che == Materia::ferro ? Suono::lamiera : che == Materia::coccio || che == Materia::vetro ? Suono::coccio : che == Materia::pietra ? Suono::frana : Suono::tonfo;
            if (volume > 0.08f) suona(voce, q.b.p, volume), ++voci;
            if (q.x.massa > 3) rumore(q.b.p, std::min(13.0f, 2.0f + 2.2f * forte * std::min(1.0f, 0.3f + q.x.massa / 40.0f)));
        }
        if (forte > 1.6f && q.x.massa > 20 && q.b.n.z > 0.6f) grana({q.b.p.x, q.b.p.y, q.b.p.z + 0.03f}, Grana::polvere, 4 + static_cast<int>(2 * forte), 0.012f, {0, 0, 0.3f});
        causa_ = mio ? Causa::ambiente : Causa::altrui;
        if (q.x.cosa >= 0) {
            const auto i = static_cast<std::size_t>(q.x.cosa);
            Cosa& c = cose[i];
            if (c.nome == "lampadario" && c.rotta) { if (q.b.n.z > 0.3f || forte > 1.8f) schianta_lampadario(i, q.x.p); }
            else if (c.nome == "armatura" && c.presente && q.b.b < 0 && q.b.faccia == 4 && forte > 1.0f && corpo_di(c) && corpo_di(c)->a.z.z < 0.6f) {
                const Punto p = q.x.p;                      // tutta quella ferraglia
                rompi(i, {0, 0, 0.4f}), travolge_crollo({p.x, p.y, c.p.z}, 0.75f, 70, 0), suona(Suono::lamiera, p, 1.4f), rumore(p, 16.0f);
            } else sbatte(i, forte, q.y.massa > 0 ? q.y.massa : 40.0f);
        }
        if (q.y.cosa >= 0 && q.x.massa > 2.5f) {
            const auto i = static_cast<std::size_t>(q.y.cosa);
            if (cose[i].nome != "lampadario") causa_ = mio ? Causa::ambiente : Causa::altrui, sbatte(i, forte, q.x.massa);
        }
        // e il muro: una colonna che cade ne abbatte un'altra
        if (q.b.b < 0 && q.b.cella >= 0 && q.b.faccia < 4 && q.x.massa >= 15 && forte > 1.6f) {
            const int prima = g.colonne;
            scalfisci(q.b.cella % m_.larghezza(), q.b.cella / m_.larghezza(), 0.20f * q.x.massa * forte * forte * regola(Regole::urti), q.b.p, q.b.faccia, q.x.p);
            if (mio) g.catena += g.colonne - prima;
        }
    }
}

void Mondo::schianta_lampadario(std::size_t i, const Punto& dove) {
    Cosa& c = cose[i];
    const int x = static_cast<int>(dove.x), y = static_cast<int>(dove.y);
    const float z = m_.dentro(x, y) ? m_.appoggio(x, y, dove.z, 0.3f) : c.p.z, terra = z > -999.0f ? z : c.p.z;
    const Punto p{dove.x, dove.y, terra};
    const Fibra* f = fibra(c.nome);
    c.presente = false, c.resti = 2, c.p = {p.x, p.y, terra - f->basso};
    suona(Suono::lamiera, p, 1.2f), suona(Suono::vetro, p, 1.2f), rumore(p, 14.0f);
    schegge({p.x, p.y, p.z + 0.1f}, {0, 0, 1}, Materia::vetro, 2.4f), urti.push_back({{p.x, p.y, p.z + 0.15f}, {0, 0, 1}, Materia::vetro, 2.2f, vista_.intero()});
    segni.push_back({x, y, 4, p.x, p.y, Segno::cocci, vista_.intero(), Materia::vetro, 0, 1.4f});
    travolge_crollo(p, 0.62f, 110, 34);
}

// Dopo il passo, le cose stanno dove stanno i loro corpi
void Mondo::posa_cose() {
    for (std::size_t k = 0; k < fisica.corpi.size(); ++k) {
        Corpo& b = fisica.corpi[k];
        if (b.tolto || b.inv <= 0) continue;
        if (b.dorme) b.presi = 0;
        else if (b.mio && b.cosa >= 0 && !b.appeso) smossi_ += 2.0f * std::hypot(b.v.x, b.v.y) / TIC, g.smossi = static_cast<int>(smossi_);       // una cella sono due metri
        if (b.cosa >= 0 && cose[static_cast<std::size_t>(b.cosa)].fermo && b.dorme) continue;
        const Punto o = b.centro();
        const int x = static_cast<int>(o.x), y = static_cast<int>(o.y);
        const bool fuori_ = !std::isfinite(o.x + o.y + o.z) || !m_.dentro(x, y) || o.z < -20;
        const Cella* e = fuori_ ? nullptr : &m_.at(x, y);
        const bool fuso = e && e->colata && !e->soletta() && b.sotto() < e->f + 0.05f;
        if (b.cosa < 0) {
            if (fuso) grana(o, Grana::brace, 6, 0.03f, {0, 0, 1});
            if (fuori_ || fuso) fisica.togli(static_cast<int>(k));
            continue;
        }
        const auto i = static_cast<std::size_t>(b.cosa);
        Cosa& c = cose[i];
        if (fuori_ || (fuso && c.nome != "lampadario")) {
            if (fuso) danni += prezzo(c.nome), grana({o.x, o.y, e->f + 0.1f}, Grana::brace, 26, 0.045f, {0, 0, 1}), suona(Suono::incendio, o);
            c.presente = false, scorpora(i);
            continue;
        }
        if (c.nome == "lampadario") {                       // resta al suo gancio finché non si schianta
            if (c.rotta && b.dorme) schianta_lampadario(i, o), scorpora(i);
            else c.fermo = b.dorme;
            continue;
        }
        const Punto prima = c.p, z = b.mezze();
        c.p = {o.x, o.y, o.z - z.z};
        if (c.fermo && lontano(prima, c.p) + std::abs(prima.z - c.p.z) > 0.03f) scende_da(prima), c.fermo = false;
        else if (c.fermo) { c.p = prima; if (!b.dorme) continue; }
        const float su = b.a.z.z;
        const bool guidato = std::any_of(guide_.begin(), guide_.end(), [i](const Guida& q) { return q.cosa == static_cast<int>(i); });
        if (c.era.empty() && mensa(c.nome) && su < 0.6f) rovescia(i);
        else if (!c.era.empty() && su > 0.9f && !guidato) c.nome = c.era, c.era.clear(), c.fatta = fibra(c.nome), g.rialzati += b.mio;
        if (su > 0.9f) c.ang = std::atan2(b.a.x.y, b.a.x.x), c.raggio = c.tipo == Cosa::barile ? 0.24f : ingombro(c.nome);
        else c.raggio = c.nome == "anta" ? 0.0f : std::max(0.10f, 0.85f * std::max(z.x, z.y));
        if (!c.era.empty() && std::hypot(b.a.z.x, b.a.z.y) > 0.3f) c.ang = std::atan2(b.a.z.y, b.a.z.x);
        if (b.dorme) c.fermo = true;
    }
}

// Quante cassette ha la pila più alta, da ferme
int Mondo::catasta() const {
    int meglio = 0;
    for (const Cosa& c : cose) {
        int alta = 0;
        for (const Cosa* q = &c; q && ++alta < 20;) {
            const Cosa* sopra = nullptr;
            for (const Cosa& k : cose) if (k.presente && k.fermo && k.nome == "cassetta" && lontano(k.p, q->p) < 0.26f && std::abs(k.p.z - q->p.z - 0.36f) < 0.08f) sopra = &k;
            if (!q->presente || !q->fermo || q->nome != "cassetta") { alta = 0; break; }
            q = sopra;
        }
        meglio = std::max(meglio, alta);
    }
    return meglio;
}

// Da adesso è un riparo: basta averlo inclinato
void Mondo::rovescia(std::size_t i) {
    Cosa& c = cose[i];
    c.era = c.nome, c.nome = c.nome == "panca" ? "panca_giu" : "ribaltato", c.fatta = fibra(c.nome), c.raggio = ingombro(c.nome);
}

}  // namespace officina
