#include "grafica/luci.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <numeric>
#include <thread>

#include "grafica/palette.hpp"

namespace officina {

namespace {
constexpr int FINE = 16, GROSSO = 4;                        // punti per lato: luce diretta e rimbalzo
constexpr int VX = 4, VZ = 4, VQ = 18;                      // volume: passo di un quarto di cella, da quota -0,5 a 4
using Tre = std::array<float, 3>;
struct Somma { Tre fissa{}, elettrica{}, tremula{}, emergenza{}; };
Tre& canale(Somma& s, Gruppo g) { return g == Gruppo::fissa ? s.fissa : g == Gruppo::elettrica ? s.elettrica : g == Gruppo::tremula ? s.tremula : s.emergenza; }

Somma diretta(const Mappa& m, const std::vector<int>& vicine, bool cielo, const Punto& p, const Punto* n) {
    Somma s;
    for (int q : vicine) {
        const Luce& l = m.luci[static_cast<std::size_t>(q)];
        const float dx = l.p.x - p.x, dy = l.p.y - p.y, dz = l.p.z - p.z, d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > l.raggio * l.raggio) continue;
        const float d = std::sqrt(d2);
        float f = n ? (dx * n->x + dy * n->y + dz * n->z) / std::max(d, 1e-3f) : 0.6f;
        if (n) f = f * 0.8f + 0.2f;                          // le lampade non sono punti: la luce gira un poco gli spigoli
        if (f <= 0) continue;
        const float c = 1.0f - d / l.raggio;
        f *= c * c * 1.9f / (1.0f + 0.16f * d2);
        if (f < 0.004f || !m.vede(p, l.p)) continue;
        Tre& t = canale(s, l.gruppo);
        t[0] += l.r * f, t[1] += l.g * f, t[2] += l.b * f;
    }
    if (!cielo) return s;
    const Punto luna{m.luna[0], m.luna[1], m.luna[2]};
    const float f = n ? luna.x * n->x + luna.y * n->y + luna.z * n->z : 0.6f;
    if (f > 0)
        if (const Colpito k = m.raggio(p, luna, 60.0f); k.preso && k.faccia == 6)
            for (std::size_t i = 0; i < 3; ++i) s.fissa[i] += m.luna_colore[i] * f;
    return s;
}

Lume componi(const Tre& base, const Tre& tremula) {
    Lume l;
    const Tre t{base[0] + tremula[0], base[1] + tremula[1], base[2] + tremula[2]};
    // la curva comprime le parti chiare e lascia un filo di luce nelle ombre
    auto curva = [](float v) { return static_cast<float>(Tabelle::NORMALE) * 1.22f * (1.0f - std::exp(-1.55f * v)); };
    const float v = std::max({t[0], t[1], t[2]}), tr = std::max({tremula[0], tremula[1], tremula[2]});
    l.tinta = static_cast<std::uint8_t>(Tabelle::tinta(t[0], t[1], t[2]));
    l.livello = static_cast<std::uint8_t>(std::clamp(curva(v) + 1.5f, 2.0f, 58.0f));
    l.tremolo = static_cast<std::uint8_t>(std::clamp((curva(v) - curva(v - tr * 0.45f)), 0.0f, 24.0f));
    return l;
}
}  // namespace

// La cottura resta in memoria con la sua copia della mappa, porte chiuse: quando una lampada si rompe si rifà solo la sua zona, su un altro filo
struct Luci::Cottura {
    using Dividi = std::function<void(int, const std::function<void(int)>&)>;
    struct Faccia { int x, y, f, strato; };
    static constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
    Mappa m;
    int w_ = 0, h_ = 0;
    bool cielo = false;
    std::vector<std::vector<int>> vicine;
    std::vector<Faccia> facce;
    std::vector<int> indice;
    std::vector<Somma> medio;                               // la luce media di ogni faccia, per il rimbalzo
    std::vector<std::pair<int, Somma>> di_prima;            // e com'era prima della prima lampada rotta
    std::vector<Luce> luci_di_prima;
    std::vector<Nuova> celle_di_prima;                      // e le celle prima dei crolli
    std::size_t intere = 0;                                 // quante facce c'erano all'inizio: oltre stanno quelle scoperte dopo

    explicit Cottura(const Mappa& mappa) : m(mappa), w_(mappa.larghezza()), h_(mappa.altezza()), luci_di_prima(mappa.luci) { prepara(); }

    void prepara() {
        // le luci che possono arrivare in ogni cella: su una mappa grande le altre sono quasi tutte
        vicine.assign(static_cast<std::size_t>(w_ * h_), {});
        for (int y = 0; y < h_; ++y)
            for (int x = 0; x < w_; ++x) {
                cielo = cielo || (m.at(x, y).cielo && !m.at(x, y).muro);
                for (std::size_t i = 0; i < m.luci.size(); ++i) {
                    const Luce& l = m.luci[i];
                    const float dx = std::max({static_cast<float>(x) - l.p.x, 0.0f, l.p.x - static_cast<float>(x) - 1.0f}), dy = std::max({static_cast<float>(y) - l.p.y, 0.0f, l.p.y - static_cast<float>(y) - 1.0f});
                    if (std::hypot(dx, dy) < l.raggio + 0.05f) vicine[static_cast<std::size_t>(m.indice(x, y))].push_back(static_cast<int>(i));
                }
            }
        indice.assign(static_cast<std::size_t>(w_ * h_ * 6 * STRATI), -1);
        for (int y = 0; y < h_; ++y)
            for (int x = 0; x < w_; ++x) scopri(x, y);
        medio.assign(facce.size(), {}), intere = facce.size();
    }

    // Le facce che si possono vedere di una cella; quelle già note restano al loro posto
    void scopri(int x, int y) {
        auto aggiungi = [&](int, int, int f, int s) {
            int& posto = indice[static_cast<std::size_t>((m.indice(x, y) * 6 + f) * STRATI + s)];
            if (posto < 0) posto = static_cast<int>(facce.size()), facce.push_back({x, y, f, s});
        };
        {
            {
                const Cella& c = m.at(x, y);
                if (!c.muro) {
                    aggiungi(x, y, 4, 0), aggiungi(x, y, 5, 0);
                    if (c.soletta()) aggiungi(x, y, 4, 1), aggiungi(x, y, 5, 1);
                }
                for (int k = 0; k < 4; ++k) {
                    if (c.tondo) {                               // i quattro quadranti della colonna
                        for (int s = 0; s < STRATI; ++s) if (static_cast<float>(s) > c.f && static_cast<float>(s - 1) < c.c) aggiungi(x, y, k, s);
                        continue;
                    }
                    const int nx = x + DX[k], ny = y + DY[k];
                    if (!m.dentro(nx, ny) || m.at(nx, ny).muro) continue;
                    const bool scorre = c.porta != Cella::piana;
                    const Cella& n = m.at(nx, ny);
                    for (int s = 0; s < STRATI; ++s) {
                        const float z0 = static_cast<float>(s - 1), z1 = z0 + 1.0f;
                        const bool in_vista = z1 > n.fondo() && z0 < std::max(n.c, n.uso == Uso::saracinesca ? 1.0f : 0.0f) + n.rialzo;
                        const bool c_e = c.muro || z0 < c.f || z1 > c.c || c.uso == Uso::saracinesca || (scorre && z0 < c.c && z1 > c.f) || (c.soletta() && z0 < c.s1 && z1 > c.s0);
                        if (in_vista && c_e) aggiungi(x, y, k, s);
                    }
                }
            }
        }
    }

    // punto e normale di una faccia; u e v da 0 a 1 come nella trama
    Punto punto(const Faccia& f, float u, float v, Punto& n) const {
        const float x = static_cast<float>(f.x), y = static_cast<float>(f.y);
        const Cella& c = m.at(f.x, f.y);
        if (f.f >= 4) {
            const bool su = f.f == 4;
            const float z = f.strato ? (su ? c.s1 : c.s0) : (su ? c.fondo() : c.c);
            n = {0, 0, su ? 1.0f : -1.0f};
            if (!su && !f.strato && c.volta != Cella::piana) {
                const float px = x + std::clamp(u, 0.02f, 0.98f), py = y + std::clamp(v, 0.02f, 0.98f), q = ((c.volta == Cella::lungo_y ? px : py) - c.chiave) / c.mezza, h = c.sopra(px, py);
                const float na = -q / c.mezza, nz = -(h - c.c) / (c.rialzo * c.rialzo), l = std::sqrt(na * na + nz * nz);
                n = c.volta == Cella::lungo_y ? Punto{na / l, 0, nz / l} : Punto{0, na / l, nz / l};
                return {px + n.x * 0.02f, py + n.y * 0.02f, h + n.z * 0.02f};
            }
            return {x + std::clamp(u, 0.02f, 0.98f), y + std::clamp(v, 0.02f, 0.98f), z + (su ? 0.012f : -0.012f)};
        }
        if (c.tondo) {
            const float a = (u - 0.5f) * 1.5707963f, s = std::sin(a), k = std::cos(a);
            n = f.f < 2 ? Punto{f.f ? k : -k, s, 0} : Punto{s, f.f == 3 ? k : -k, 0};
            return {x + 0.5f + n.x * (COLONNA + 0.012f), y + 0.5f + n.y * (COLONNA + 0.012f), std::clamp(static_cast<float>(f.strato) - v, c.f + 0.03f, c.c - 0.03f)};
        }
        if (c.porta != Cella::piana && static_cast<float>(f.strato - 1) < c.c) {     // il battente sta a metà cella
            n = {static_cast<float>(DX[f.f]), static_cast<float>(DY[f.f]), 0};
            const float q = std::clamp(u, 0.02f, 0.98f), z = std::clamp(static_cast<float>(f.strato) - v, c.f + 0.03f, c.c - 0.03f);
            return f.f < 2 ? Punto{x + 0.5f + n.x * 0.012f, y + q, z} : Punto{x + q, y + 0.5f + n.y * 0.012f, z};
        }
        const Cella& o = m.at(f.x + DX[f.f], f.y + DY[f.f]);
        const float cima = o.volta == Cella::piana ? o.c : o.sopra(f.f < 2 ? x + static_cast<float>(f.f) : x + u, f.f < 2 ? y + u : y + static_cast<float>(f.f - 2));
        const float z = std::clamp(static_cast<float>(f.strato) - v, o.fondo() + 0.03f, std::max(o.fondo() + 0.04f, cima - 0.03f));
        n = {static_cast<float>(DX[f.f]), static_cast<float>(DY[f.f]), 0};
        const float q = std::clamp(u, 0.02f, 0.98f), e = 0.012f;
        switch (f.f) {
            case 0: return {x - e, y + q, z};
            case 1: return {x + 1 + e, y + q, z};
            case 2: return {x + q, y - e, z};
            default: return {x + q, y + 1 + e, z};
        }
    }

    void rifai(Toppa& toppa, const Dividi& dividi) {
        const std::vector<int>&quali = toppa.facce, &celle = toppa.celle;
        toppa.accese.assign(quali.size() * LATO * LATO, {}), toppa.spente = toppa.accese;
        toppa.vol_accese.assign(celle.size() * VX * VX * VQ, {}), toppa.vol_spente = toppa.vol_accese;
        std::vector<Somma> diretto(quali.size() * FINE * FINE);
        dividi(static_cast<int>(quali.size()), [&](int i) {
            const Faccia& f = facce[static_cast<std::size_t>(quali[static_cast<std::size_t>(i)])];
            Somma tot;
            for (int a = 0; a < FINE; ++a)
                for (int b = 0; b < FINE; ++b) {
                    Punto n;
                    const Punto p = punto(f, (static_cast<float>(a) + 0.5f) / FINE, (static_cast<float>(b) + 0.5f) / FINE, n);
                    const Somma s = diretta(m, vicine[static_cast<std::size_t>(m.indice(std::clamp(static_cast<int>(p.x), 0, w_ - 1), std::clamp(static_cast<int>(p.y), 0, h_ - 1)))], cielo, p, &n);
                    diretto[static_cast<std::size_t>((i * FINE + a) * FINE + b)] = s;
                    for (std::size_t k = 0; k < 3; ++k) tot.fissa[k] += s.fissa[k], tot.elettrica[k] += s.elettrica[k], tot.tremula[k] += s.tremula[k], tot.emergenza[k] += s.emergenza[k];
                }
            // il metallo fuso e la bocca del forno sono sorgenti anche per il rimbalzo
            const Cella& c = m.at(f.x, f.y);
            constexpr float Q = 1.0f / (FINE * FINE);
            for (std::size_t k = 0; k < 3; ++k) tot.fissa[k] *= Q, tot.elettrica[k] *= Q, tot.tremula[k] *= Q, tot.emergenza[k] *= Q;
            if ((c.colata && f.f == 4 && f.strato == 0)) tot.tremula = {3.4f, 1.6f, 0.5f};
            medio[static_cast<std::size_t>(quali[static_cast<std::size_t>(i)])] = tot;
        });

        // rimbalzo: 64 raggi verso l'emisfero, letti dalla media della faccia che incontrano
        constexpr int RAGGI = 64;
        std::array<Punto, RAGGI> dirs;
        for (int i = 0; i < RAGGI; ++i) {
            const float r = std::sqrt((static_cast<float>(i) + 0.5f) / RAGGI), a = static_cast<float>(i) * 2.39996323f;
            dirs[static_cast<std::size_t>(i)] = {r * std::cos(a), r * std::sin(a), std::sqrt(1.0f - r * r)};
        }
        auto faccia_di = [&](const Colpito& k) {
            int s = 0;
            if (k.faccia >= 4) {
                const Cella& c = m.at(k.cx, k.cy);
                s = c.soletta() && (k.faccia == 4 ? std::abs(k.p.z - c.s1) < 0.01f : std::abs(k.p.z - c.s0) < 0.01f) ? 1 : 0;
            } else {
                s = std::clamp(static_cast<int>(std::floor(k.p.z)) + 1, 0, STRATI - 1);
            }
            return indice[static_cast<std::size_t>((m.indice(k.cx, k.cy) * 6 + k.faccia) * STRATI + s)];
        };
        auto rimbalzo = [&](const Punto& p, const Punto& n) {
            Somma s;
            const Punto t = std::abs(n.z) > 0.5f ? Punto{1, 0, 0} : Punto{0, 0, 1}, b{n.y * t.z - n.z * t.y, n.z * t.x - n.x * t.z, n.x * t.y - n.y * t.x};
            for (const Punto& d : dirs) {
                const Punto v{t.x * d.x + b.x * d.y + n.x * d.z, t.y * d.x + b.y * d.y + n.y * d.z, t.z * d.x + b.z * d.y + n.z * d.z};
                const Colpito k = m.raggio(p, v, 14.0f);
                if (!k.preso) continue;
                if (k.faccia == 6) {
                    for (std::size_t q = 0; q < 3; ++q) s.fissa[q] += m.luna_colore[q] * 0.35f;
                    continue;
                }
                const int f = faccia_di(k);
                const float aria = std::min(1.0f, k.t / 0.7f);      // gli angoli stretti ricevono meno luce diffusa
                for (std::size_t q = 0; q < 3; ++q) {
                    s.fissa[q] += m.ambiente[q] * aria;
                    if (f < 0) continue;
                    const Somma& o = medio[static_cast<std::size_t>(f)];
                    constexpr float RIFLESSO = 0.55f;
                    s.fissa[q] += o.fissa[q] * RIFLESSO, s.elettrica[q] += o.elettrica[q] * RIFLESSO, s.tremula[q] += o.tremula[q] * RIFLESSO, s.emergenza[q] += o.emergenza[q] * RIFLESSO;
                }
            }
            for (std::size_t q = 0; q < 3; ++q) s.fissa[q] /= RAGGI, s.elettrica[q] /= RAGGI, s.tremula[q] /= RAGGI, s.emergenza[q] /= RAGGI;
            return s;
        };
        auto unisci = [](const Somma& a, const Somma& b, bool corrente, Tre& base, Tre& tremula) {
            for (std::size_t q = 0; q < 3; ++q) {
                const Tre &x = corrente ? a.elettrica : a.emergenza, &y = corrente ? b.elettrica : b.emergenza;
                base[q] = a.fissa[q] + b.fissa[q] + x[q] + y[q], tremula[q] = a.tremula[q] + b.tremula[q];
            }
        };

        dividi(static_cast<int>(quali.size()), [&](int i) {
            const Faccia& f = facce[static_cast<std::size_t>(quali[static_cast<std::size_t>(i)])];
            std::array<Somma, (GROSSO + 1) * (GROSSO + 1)> g;
            for (int a = 0; a <= GROSSO; ++a)
                for (int b = 0; b <= GROSSO; ++b) {
                    Punto n;
                    const Punto p = punto(f, static_cast<float>(a) / GROSSO, static_cast<float>(b) / GROSSO, n);
                    g[static_cast<std::size_t>(a * (GROSSO + 1) + b)] = rimbalzo(p, n);
                }
            auto fra = [](const Somma& a, const Somma& b, float t) {
                Somma s;
                for (std::size_t q = 0; q < 3; ++q)
                    s.fissa[q] = a.fissa[q] + (b.fissa[q] - a.fissa[q]) * t, s.elettrica[q] = a.elettrica[q] + (b.elettrica[q] - a.elettrica[q]) * t,
                    s.tremula[q] = a.tremula[q] + (b.tremula[q] - a.tremula[q]) * t, s.emergenza[q] = a.emergenza[q] + (b.emergenza[q] - a.emergenza[q]) * t;
                return s;
            };
            for (int a = 0; a < LATO; ++a)
                for (int b = 0; b < LATO; ++b) {
                    const float u = (static_cast<float>(a) + 0.5f) / LATO, v = (static_cast<float>(b) + 0.5f) / LATO;
                    const float x = std::clamp(u * FINE - 0.5f, 0.0f, FINE - 1.001f), y = std::clamp(v * FINE - 0.5f, 0.0f, FINE - 1.001f);
                    const int xi = static_cast<int>(x), yi = static_cast<int>(y);
                    const Somma* d = &diretto[static_cast<std::size_t>((i * FINE + xi) * FINE + yi)];
                    const Somma s = fra(fra(d[0], d[FINE], x - static_cast<float>(xi)), fra(d[1], d[FINE + 1], x - static_cast<float>(xi)), y - static_cast<float>(yi));
                    const float gx = std::min(u * GROSSO, GROSSO - 0.001f), gy = std::min(v * GROSSO, GROSSO - 0.001f);
                    const int gi = static_cast<int>(gx), gj = static_cast<int>(gy);
                    const Somma* e = &g[static_cast<std::size_t>(gi * (GROSSO + 1) + gj)];
                    const Somma r = fra(fra(e[0], e[GROSSO + 1], gx - static_cast<float>(gi)), fra(e[1], e[GROSSO + 2], gx - static_cast<float>(gi)), gy - static_cast<float>(gj));
                    const std::size_t o = static_cast<std::size_t>((i * LATO + a) * LATO + b);
                    Tre base, tremula;
                    unisci(s, r, true, base, tremula), toppa.accese[o] = componi(base, tremula);
                    unisci(s, r, false, base, tremula), toppa.spente[o] = componi(base, tremula);
                }
        });

        dividi(static_cast<int>(celle.size()), [&](int posto) {
            const int k = celle[static_cast<std::size_t>(posto)];
            const int cx = k % w_, cy = k / w_;
            const Cella& c = m.at(cx, cy);
            if (c.muro) return;
            // il rimbalzo varia piano: basta ogni mezza cella, la luce diretta invece si calcola in ogni punto
            std::array<Somma, 2 * 2 * VQ> diffusa;
            std::array<bool, 2 * 2 * VQ> pronta{};
            for (int j = 0; j < VX; ++j)
                for (int i = 0; i < VX; ++i)
                    for (int q = 0; q < VQ; ++q) {
                        // sotto il pavimento e sopra il soffitto si ripete la quota buona piu' vicina, senza rifare i conti
                        const float zq = -0.5f + (static_cast<float>(q) + 0.5f) / VZ, basso = c.f + 0.05f, alto = std::max(c.f + 0.06f, c.c - 0.05f);
                        if (q > 0 && (zq <= basso || zq - 1.0f / VZ >= alto)) {
                            const std::size_t o = static_cast<std::size_t>((posto * VX * VX + j * VX + i) * VQ + q);
                            toppa.vol_accese[o] = toppa.vol_accese[o - 1], toppa.vol_spente[o] = toppa.vol_spente[o - 1];
                            continue;
                        }
                        const Punto p{static_cast<float>(cx) + (static_cast<float>(i) + 0.5f) / VX, static_cast<float>(cy) + (static_cast<float>(j) + 0.5f) / VX,
                                      std::clamp(-0.5f + (static_cast<float>(q) + 0.5f) / VZ, c.f + 0.05f, std::max(c.f + 0.06f, c.c - 0.05f))};
                        const Somma d = diretta(m, vicine[static_cast<std::size_t>(k)], cielo, p, nullptr);
                        const auto z = static_cast<std::size_t>(((j / 2) * 2 + i / 2) * VQ + q / 2);
                        Somma& r = diffusa[z];
                        if (!pronta[z]) {
                            const Punto o{static_cast<float>(cx) + 0.25f + 0.5f * static_cast<float>(i / 2), static_cast<float>(cy) + 0.25f + 0.5f * static_cast<float>(j / 2), p.z};
                            const Somma r1 = rimbalzo(o, {0, 0, 1}), r2 = rimbalzo(o, {0, 0, -1});
                            for (std::size_t t = 0; t < 3; ++t)
                                r.fissa[t] = (r1.fissa[t] + r2.fissa[t]) * 0.6f, r.elettrica[t] = (r1.elettrica[t] + r2.elettrica[t]) * 0.6f, r.tremula[t] = (r1.tremula[t] + r2.tremula[t]) * 0.6f,
                                r.emergenza[t] = (r1.emergenza[t] + r2.emergenza[t]) * 0.6f;
                            pronta[z] = true;
                        }
                        Tre base, tremula;
                        const std::size_t o = static_cast<std::size_t>((posto * VX * VX + j * VX + i) * VQ + q);
                        unisci(d, r, true, base, tremula), toppa.vol_accese[o] = componi(base, tremula);
                        unisci(d, r, false, base, tremula), toppa.vol_spente[o] = componi(base, tremula);
                    }
        });
    }
};

Luci::Luci() = default;
Luci::~Luci() = default;

void Luci::cuoci(const Mappa& m, Squadra& squadra) {
    w_ = m.larghezza(), h_ = m.altezza();
    cottura_ = std::make_unique<Cottura>(m);
    Toppa t;
    t.facce.resize(cottura_->facce.size()), t.celle.resize(static_cast<std::size_t>(w_ * h_));
    std::iota(t.facce.begin(), t.facce.end(), 0), std::iota(t.celle.begin(), t.celle.end(), 0);
    cottura_->rifai(t, [&squadra](int n, const std::function<void(int)>& f) { squadra.dividi(n, f); });
    indice_ = cottura_->indice;
    accese_.swap(t.accese), spente_.swap(t.spente);
    vol_accese_.assign(static_cast<std::size_t>(w_ * VX * h_ * VX * VQ), {}), vol_spente_ = vol_accese_;
    t.facce.clear();
    cuci(t);
}

// Scambia la toppa con ciò che copre: applicata due volte rimette tutto com'era
void Luci::cuci(Toppa& t) {
    constexpr std::size_t PEZZO = LATO * LATO;
    if (t.blocchi > blocchi()) accese_.resize(t.blocchi * PEZZO), spente_.resize(t.blocchi * PEZZO);
    for (auto& [posto, blocco] : t.voci) std::swap(indice_[static_cast<std::size_t>(posto)], blocco);
    for (std::size_t k = 0; k < t.facce.size(); ++k) {
        const auto da = static_cast<std::ptrdiff_t>(k * PEZZO), a = static_cast<std::ptrdiff_t>(static_cast<std::size_t>(t.facce[k]) * PEZZO);
        std::swap_ranges(t.accese.begin() + da, t.accese.begin() + da + static_cast<std::ptrdiff_t>(PEZZO), accese_.begin() + a);
        std::swap_ranges(t.spente.begin() + da, t.spente.begin() + da + static_cast<std::ptrdiff_t>(PEZZO), spente_.begin() + a);
    }
    for (std::size_t k = 0; k < t.celle.size(); ++k)
        for (int j = 0; j < VX; ++j) {
            const int cx = t.celle[k] % w_, cy = t.celle[k] / w_;
            const auto da = static_cast<std::ptrdiff_t>((static_cast<int>(k) * VX * VX + j * VX) * VQ), a = static_cast<std::ptrdiff_t>(((cy * VX + j) * w_ * VX + cx * VX) * VQ);
            std::swap_ranges(t.vol_accese.begin() + da, t.vol_accese.begin() + da + VX * VQ, vol_accese_.begin() + a);
            std::swap_ranges(t.vol_spente.begin() + da, t.vol_spente.begin() + da + VX * VQ, vol_spente_.begin() + a);
        }
}

Luci::Toppa Luci::senza(const std::vector<int>& rotte, const std::vector<Nuova>& nuove) {
    Cottura& c = *cottura_;
    Toppa t;
    auto tocca = [&](float x, float y, float piu) {
        // da un varco la luce arriva a qualche passo; più in là la differenza non si vede
        return std::any_of(rotte.begin(), rotte.end(), [&](int q) { const Luce& l = c.luci_di_prima[static_cast<std::size_t>(q < 0 ? ~q : q)]; return std::hypot(l.p.x - x, l.p.y - y) < l.raggio + piu; }) ||
               std::any_of(nuove.begin(), nuove.end(), [&](const Nuova& n) { return std::hypot(static_cast<float>(n.first % w_) + 0.5f - x, static_cast<float>(n.first / w_) + 0.5f - y) < 3.0f + piu; });
    };
    const std::size_t prima = c.facce.size();
    for (const auto& [k, cella] : nuove) {
        const int x = k % w_, y = k / w_;
        c.celle_di_prima.emplace_back(k, c.m.at(x, y)), c.m.at(x, y) = cella;
        if (cella.porta != Cella::piana) c.m.at(x, y).varco = 0;
    }
    for (const auto& [k, cella] : nuove) {
        const int x = k % w_, y = k / w_;
        c.scopri(x, y);
        for (int q = 0; q < 4; ++q) if (c.m.dentro(x + Cottura::DX[q], y + Cottura::DY[q])) c.scopri(x + Cottura::DX[q], y + Cottura::DY[q]);
    }
    c.medio.resize(c.facce.size()), t.blocchi = c.facce.size();
    for (std::size_t k = prima; k < c.facce.size(); ++k) {
        const Cottura::Faccia& f = c.facce[k];
        t.voci.emplace_back((c.m.indice(f.x, f.y) * 6 + f.f) * STRATI + f.strato, static_cast<int>(k));
    }
    for (const int q : rotte)                               // ~indice: quella che si riaccende
        if (q < 0) c.m.luci[static_cast<std::size_t>(~q)] = c.luci_di_prima[static_cast<std::size_t>(~q)]; else c.m.luci[static_cast<std::size_t>(q)].raggio = 0;
    for (std::size_t k = 0; k < c.facce.size(); ++k)
        if (const auto& f = c.facce[k]; tocca(static_cast<float>(f.x) + 0.5f, static_cast<float>(f.y) + 0.5f, 1.8f)) t.facce.push_back(static_cast<int>(k)), c.di_prima.push_back({static_cast<int>(k), c.medio[k]});
    for (int k = 0; k < w_ * h_; ++k)
        if (!c.m.at(k % w_, k / w_).muro && tocca(static_cast<float>(k % w_) + 0.5f, static_cast<float>(k / w_) + 0.5f, 1.2f)) t.celle.push_back(k);
    c.rifai(t, [](int n, const std::function<void(int)>& f) {       // tre fili bastano, e il disegno non se ne accorge
        std::atomic<int> prossimo{0};
        auto lavora = [&] { for (int k; (k = prossimo++) < n;) f(k); };
        std::array<std::thread, 2> altri{std::thread(lavora), std::thread(lavora)};
        lavora();
        for (std::thread& q : altri) q.join();
    });
    return t;
}

void Luci::ripristina(std::vector<Toppa>& toppe) {
    for (auto t = toppe.rbegin(); t != toppe.rend(); ++t) cuci(*t);
    toppe.clear();
    if (!cottura_) return;
    for (auto q = cottura_->di_prima.rbegin(); q != cottura_->di_prima.rend(); ++q) cottura_->medio[static_cast<std::size_t>(q->first)] = q->second;
    Cottura& c = *cottura_;
    c.di_prima.clear(), c.m.luci = c.luci_di_prima;
    for (auto q = c.celle_di_prima.rbegin(); q != c.celle_di_prima.rend(); ++q) c.m.at(q->first % w_, q->first / w_) = q->second;
    c.celle_di_prima.clear(), c.facce.resize(c.intere), c.medio.resize(c.intere), c.indice = indice_;
    accese_.resize(c.intere * LATO * LATO), spente_.resize(c.intere * LATO * LATO);
}

Lume Luci::volume(const Punto& p, bool corrente) const {
    const int x = std::clamp(static_cast<int>(p.x * VX), 0, w_ * VX - 1), y = std::clamp(static_cast<int>(p.y * VX), 0, h_ * VX - 1), q = std::clamp(static_cast<int>((p.z + 0.5f) * VZ), 0, VQ - 1);
    return (corrente ? vol_accese_ : vol_spente_)[static_cast<std::size_t>((y * w_ * VX + x) * VQ + q)];
}

}  // namespace officina
