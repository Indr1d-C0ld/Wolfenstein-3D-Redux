#include "nucleo/fisica.hpp"

#include <algorithm>
#include <array>
#include <bit>

namespace officina {

namespace {
constexpr int PASSETTI = 4, CALMA = 30;
constexpr float MARGINE = 0.018f, GIOCO = 0.0025f, TROPPO_V = 16.0f, TROPPO_W = 22.0f;
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
float fra(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
Punto norma(const Punto& p) { const float l = lunghezza(p); return l > 1e-9f ? p * (1.0f / l) : Punto{0, 0, 1}; }
// Oltre una certa velocità non si va: né volando, né girando
void frena(Corpo& c) {
    const float vv = lunghezza(c.v), ww = lunghezza(c.w);
    if (vv > TROPPO_V) c.v = c.v * (TROPPO_V / vv);
    if (ww > TROPPO_W) c.w = c.w * (TROPPO_W / ww);
}
// Due direzioni di lato a una data, sempre le stesse
void lati(const Punto& n, Punto& u, Punto& t) {
    u = std::abs(n.x) < 0.6f ? norma(vettore(n, {1, 0, 0})) : norma(vettore(n, {0, 1, 0}));
    t = vettore(n, u);
}
// Otto punti su un cerchio di raggio uno, il primo sull'asse
constexpr float OTTO[8][2] = {{1, 0}, {0.70710678f, 0.70710678f}, {0, 1}, {-0.70710678f, 0.70710678f}, {-1, 0}, {-0.70710678f, -0.70710678f}, {0, -1}, {0.70710678f, -0.70710678f}};

struct Punti { std::array<Punto, 48> p; std::array<std::uint32_t, 48> k; int n = 0; void piu(const Punto& q, std::uint32_t c) { if (n < 48) p[static_cast<std::size_t>(n)] = q, k[static_cast<std::size_t>(n++)] = c; } };

// I punti di un corpo che possono toccare qualcosa, nel mondo. verso: da che parte sta l'altro; un cerchio ci mette sempre un punto proprio lì
void punti(const Corpo& c, const Punto& verso, Punti& r, bool spigoli) {
    const Punto o = c.centro(), m = c.s.m;
    if (c.s.tipo == Sagoma::scatola) {
        for (int k = 0; k < 8; ++k) r.piu(o + c.a.fuori({k & 1 ? m.x : -m.x, k & 2 ? m.y : -m.y, k & 4 ? m.z : -m.z}), static_cast<std::uint32_t>(k));
        if (spigoli)
            for (int a = 0; a < 3; ++a)
                for (int k = 0; k < 4; ++k)
                    for (int j = 0; j < 3; ++j) {
                        const float s = 0.5f * static_cast<float>(j - 1), i = k & 1 ? 1.0f : -1.0f, l = k & 2 ? 1.0f : -1.0f;
                        const Punto q = a == 0 ? Punto{m.x * s, m.y * i, m.z * l} : a == 1 ? Punto{m.x * i, m.y * s, m.z * l} : Punto{m.x * i, m.y * l, m.z * s};
                        r.piu(o + c.a.fuori(q), static_cast<std::uint32_t>(8 + a * 12 + k * 3 + j));
                    }
        return;
    }
    const Punto d = c.a.dentro(verso);
    const float l = std::sqrt(d.x * d.x + d.y * d.y);
    const bool dritto = l < 0.08f;                          // in piedi: tutti i punti del cerchio valgono lo stesso
    const float cx = dritto ? 1.0f : d.x / l, cy = dritto ? 0.0f : d.y / l;
    for (int z = 0; z < 3; ++z) {
        const float h = m.z * static_cast<float>(z - 1);
        for (int k = 0; k < 8; ++k) {
            if (z == 1 && k != 0) break;                    // a metà basta quello dalla parte giusta
            const float x = OTTO[k][0] * cx - OTTO[k][1] * cy, y = OTTO[k][0] * cy + OTTO[k][1] * cx;
            r.piu(o + c.a.fuori({m.x * x, m.x * y, h}), static_cast<std::uint32_t>(z * 8 + k));
        }
    }
}

// La faccia di `b` da cui `a` esce prima, e quanto manca o avanza. n: verso fuori da b
struct Faccia { Punto n; float stacco = -1e6f; int quale = 0; };
Faccia faccia_migliore(const Corpo& b, const Punti& a, const Punto& centro_a) {
    const Punto o = b.centro(), m = b.s.m;
    Faccia r;
    auto prova = [&](const Punto& n, float mezza, int quale, float favore) {
        float s = 1e6f;
        for (int k = 0; k < a.n; ++k) s = std::min(s, scalare(a.p[static_cast<std::size_t>(k)] - o, n) - mezza);
        if (s > r.stacco + favore) r = {n, s, quale};
    };
    prova(b.a.z, m.z, 0, 0), prova(b.a.z * -1.0f, m.z, 1, 0);
    if (b.s.tipo == Sagoma::scatola) prova(b.a.x, m.x, 2, 0.001f), prova(b.a.x * -1.0f, m.x, 3, 0.001f), prova(b.a.y, m.y, 4, 0.001f), prova(b.a.y * -1.0f, m.y, 5, 0.001f);
    else {
        const Punto d = b.a.dentro(centro_a - o);
        const float l = std::sqrt(d.x * d.x + d.y * d.y);
        if (l > 1e-4f) prova(b.a.x * (d.x / l) + b.a.y * (d.y / l), m.x, 6, 0.001f);
    }
    return r;
}
}  // namespace

// --- versi ------------------------------------------------------------------------------------------------------------

Verso Verso::attorno(const Punto& k, float ang) {
    // seno e coseno di mezzo angolo con una serie: le funzioni di sistema cambiano l'ultima cifra da una libreria all'altra
    float h = ang * 0.5f;
    while (h > 3.14159265f) h -= 6.28318531f;
    while (h < -3.14159265f) h += 6.28318531f;
    const float g = h * 0.25f, q = g * g;                   // un quarto, poi due raddoppi: la serie converge subito
    float s = g * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))), c = 1 - q / 2 * (1 - q / 12 * (1 - q / 30 * (1 - q / 56)));
    for (int i = 0; i < 2; ++i) { const float s2 = 2 * s * c, c2 = c * c - s * s; s = s2, c = c2; }
    return {c, k.x * s, k.y * s, k.z * s};
}
Verso operator*(const Verso& a, const Verso& b) {
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
Assi assi(const Verso& q) {
    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z, wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    return {{1 - 2 * (yy + zz), 2 * (xy + wz), 2 * (xz - wy)}, {2 * (xy - wz), 1 - 2 * (xx + zz), 2 * (yz + wx)}, {2 * (xz + wy), 2 * (yz - wx), 1 - 2 * (xx + yy)}};
}

// --- un corpo ---------------------------------------------------------------------------------------------------------

void Corpo::pesa(float chili) {
    massa = std::max(0.05f, chili), inv = 1.0f / massa;
    const Punto m = s.m;
    Punto i;
    if (s.tipo == Sagoma::scatola) i = {(m.y * m.y + m.z * m.z) / 3, (m.x * m.x + m.z * m.z) / 3, (m.x * m.x + m.y * m.y) / 3};
    else i = {(3 * m.x * m.x + 4 * m.z * m.z) / 12, (3 * m.x * m.x + 4 * m.z * m.z) / 12, m.x * m.x / 2};
    inerzia = {inv / std::max(1e-5f, i.x), inv / std::max(1e-5f, i.y), inv / std::max(1e-5f, i.z)};
    a = assi(q);
}
Punto Corpo::mezze() const {
    const Punto m = s.m;
    if (s.tipo == Sagoma::scatola) return {std::abs(a.x.x) * m.x + std::abs(a.y.x) * m.y + std::abs(a.z.x) * m.z, std::abs(a.x.y) * m.x + std::abs(a.y.y) * m.y + std::abs(a.z.y) * m.z, std::abs(a.x.z) * m.x + std::abs(a.y.z) * m.y + std::abs(a.z.z) * m.z};
    auto lungo = [&](float z) { return m.x * std::sqrt(std::max(0.0f, 1 - z * z)) + m.z * std::abs(z); };
    return {lungo(a.z.x), lungo(a.z.y), lungo(a.z.z)};
}
void Corpo::spinta(const Punto& dove, const Punto& j) {
    v = v + j * inv;
    const Punto l = a.dentro(vettore(dove - p, j));
    w = w + a.fuori({l.x * inerzia.x, l.y * inerzia.y, l.z * inerzia.z});
}
float Corpo::inerte(const Punto& dove, const Punto& n) const {
    const Punto l = a.dentro(vettore(dove - p, n));
    return inv + l.x * l.x * inerzia.x + l.y * l.y * inerzia.y + l.z * l.z * inerzia.z;
}
float Corpo::distanza(const Punto& q_, Punto* n) const {
    const Punto l = a.dentro(q_ - centro()), m = s.m;
    if (s.tipo == Sagoma::scatola) {
        const Punto d{std::abs(l.x) - m.x, std::abs(l.y) - m.y, std::abs(l.z) - m.z}, g{l.x < 0 ? -1.0f : 1.0f, l.y < 0 ? -1.0f : 1.0f, l.z < 0 ? -1.0f : 1.0f};
        if (d.x <= 0 && d.y <= 0 && d.z <= 0) {
            const float v_ = std::max(d.x, std::max(d.y, d.z));
            if (n) *n = v_ == d.z ? a.z * g.z : v_ == d.x ? a.x * g.x : a.y * g.y;
            return v_;
        }
        const Punto e{std::max(0.0f, d.x) * g.x, std::max(0.0f, d.y) * g.y, std::max(0.0f, d.z) * g.z};
        if (n) *n = norma(a.fuori(e));
        return lunghezza(e);
    }
    const float r = std::sqrt(l.x * l.x + l.y * l.y), dr = r - m.x, dz = std::abs(l.z) - m.z, ux = r > 1e-6f ? l.x / r : 1.0f, uy = r > 1e-6f ? l.y / r : 0.0f, gz = l.z < 0 ? -1.0f : 1.0f;
    if (dr <= 0 && dz <= 0) {
        if (n) *n = dz > dr ? a.z * gz : a.x * ux + a.y * uy;
        return std::max(dr, dz);
    }
    const Punto e{std::max(0.0f, dr) * ux, std::max(0.0f, dr) * uy, std::max(0.0f, dz) * gz};
    if (n) *n = norma(a.fuori(e));
    return lunghezza(e);
}
bool Corpo::raggio(const Punto& o, const Punto& d, float fine, float& t) const {
    const Punto l = a.dentro(o - centro()), g = a.dentro(d), m = s.m;
    float t0 = 0, t1 = fine;
    auto lastra = [&](float q0, float dq, float mezza) {
        if (std::abs(dq) < 1e-7f) return std::abs(q0) <= mezza;
        float x = (-mezza - q0) / dq, y = (mezza - q0) / dq;
        if (x > y) std::swap(x, y);
        t0 = std::max(t0, x), t1 = std::min(t1, y);
        return t0 <= t1;
    };
    if (!lastra(l.z, g.z, m.z)) return false;
    if (s.tipo == Sagoma::scatola) { if (!lastra(l.x, g.x, m.x) || !lastra(l.y, g.y, m.y)) return false; }
    else {
        const float A = g.x * g.x + g.y * g.y, B = l.x * g.x + l.y * g.y, C = l.x * l.x + l.y * l.y - m.x * m.x;
        if (A < 1e-9f) { if (C > 0) return false; }
        else {
            const float q_ = B * B - A * C;
            if (q_ < 0) return false;
            const float r = std::sqrt(q_);
            t0 = std::max(t0, (-B - r) / A), t1 = std::min(t1, (-B + r) / A);
            if (t0 > t1) return false;
        }
    }
    t = t0;
    return t0 < fine;
}
float Corpo::energia() const {
    const Punto l = a.dentro(w);
    return 0.5f * (massa * scalare(v, v) + l.x * l.x / inerzia.x + l.y * l.y / inerzia.y + l.z * l.z / inerzia.z);
}

// --- chi c'è ----------------------------------------------------------------------------------------------------------

int Fisica::aggiungi(Corpo c) {
    c.a = assi(c.q), c.tolto = false;
    for (std::size_t k = 0; k < corpi.size(); ++k) if (corpi[k].tolto) { corpi[k] = c; return static_cast<int>(k); }
    corpi.push_back(c);
    return static_cast<int>(corpi.size()) - 1;
}
void Fisica::togli(int k) {
    Corpo& c = corpi[static_cast<std::size_t>(k)];
    if (c.tolto) return;
    c.tolto = true;
    std::erase_if(ricordi_, [k](const Ricordo& r) { return static_cast<int>(r.k >> 44) == k || static_cast<int>((r.k >> 24) & 0xfffffu) == k + 1; });
    const Punto m = c.mezze();
    sveglia(c.p, std::max(m.x, std::max(m.y, m.z)) + 0.1f);
}
void Fisica::sveglia(int k) { Corpo& c = corpi[static_cast<std::size_t>(k)]; if (c.inv > 0) c.dorme = false, c.calmo = 0; }
void Fisica::sveglia(const Punto& p, float r) {
    for (Corpo& c : corpi) {
        if (c.tolto || !c.dorme) continue;
        const Punto m = c.mezze(), o = c.centro();
        if (std::abs(o.x - p.x) < r + m.x && std::abs(o.y - p.y) < r + m.y && std::abs(o.z - p.z) < r + m.z) c.dorme = c.inv <= 0, c.calmo = 0;
    }
}
std::uint64_t Fisica::firma(std::uint64_t h) const {
    auto num = [&](float v) { h = (h ^ std::bit_cast<std::uint32_t>(v)) * 1099511628211ull; };
    for (const Corpo& c : corpi) if (!c.tolto) num(c.p.x), num(c.p.y), num(c.p.z), num(c.q.w), num(c.q.x), num(c.q.y), num(c.q.z);
    return h;
}

// --- dove si toccano --------------------------------------------------------------------------------------------------

// p: a metà fra le due superfici. b: indice, MONDO se è fermo
void Fisica::metti(int a, int b, std::uint32_t chiave, const Punto& p, const Punto& n, float stacco, int cella, int faccia) {
    const Corpo& A = corpi[static_cast<std::size_t>(a)];
    Contatto k;
    k.a = a, k.b = b, k.chiave = chiave, k.n = n, k.stacco = stacco, k.cella = cella, k.faccia = faccia;
    lati(n, k.u, k.t);
    k.ra = A.a.dentro(p - A.p);
    k.attrito = A.attrito, k.rimbalzo = A.rimbalzo;
    if (b >= 0) {
        const Corpo& B = corpi[static_cast<std::size_t>(b)];
        k.rb = B.a.dentro(p - B.p);
        k.attrito = std::sqrt(A.attrito * B.attrito), k.rimbalzo = std::max(A.rimbalzo, B.rimbalzo);
    } else k.rb = p;
    c_.push_back(k);
}

void Fisica::col_mondo(const Mappa& m, int k) {
    const Corpo& c = corpi[static_cast<std::size_t>(k)];
    const Punto o = c.centro(), mz = c.mezze();
    const float vicino = MARGINE + std::min(0.24f, lunghezza(c.v) / 70.0f);      // chi va forte si accorge del muro prima di esserci dentro
    Punti q;
    punti(c, {0, 0, -1}, q, false);
    const int giu = q.n;
    if (c.s.tipo == Sagoma::cilindro && std::abs(c.a.z.z) < 0.997f)      // coricato: serve anche il punto dalla parte di ciascun muro
        for (int j = 0; j < 4; ++j) {
            Punti r;
            punti(c, {static_cast<float>(DX[j]), static_cast<float>(DY[j]), 0}, r, false);
            for (int i : {0, 8, 9}) q.piu(r.p[static_cast<std::size_t>(i)], 100u + static_cast<std::uint32_t>(j * 24 + i));
        }
    // il pieno di una cella visto da una quota: un muro, una porta chiusa, un gradino, il bordo di una soletta
    auto piena = [&](int x, int y, float z) {
        if (!m.dentro(x, y)) return true;
        const Cella& e = m.at(x, y);
        if (e.muro || e.chiusa()) return true;
        if (z < e.f - GIOCO) return true;
        return e.soletta() && z > e.s0 && z < e.s1 - GIOCO;
    };
    const float scarto = 0.10f + 0.5f * std::max(0.0f, -c.v.z) / 70.0f;
    for (int i = 0; i < q.n; ++i) {
        const Punto p = q.p[static_cast<std::size_t>(i)];
        const std::uint32_t chiave = q.k[static_cast<std::size_t>(i)] + (i >= giu ? 200u : 0u);
        int cx = static_cast<int>(std::floor(p.x)), cy = static_cast<int>(std::floor(p.y));
        const float fx = p.x - static_cast<float>(cx), fy = p.y - static_cast<float>(cy);
        const float esce[4] = {fx, 1 - fx, fy, 1 - fy};     // quanto manca a ciascun bordo della cella
        if (piena(cx, cy, p.z)) {                           // dentro il pieno: si esce dalla parte più vicina che sia libera
            const bool dentro = m.dentro(cx, cy);
            const Cella* e = dentro ? &m.at(cx, cy) : nullptr;
            const bool massiccia = !e || e->muro || e->chiusa();
            const float base = massiccia ? 1e6f : e->soletta() && p.z > e->s0 ? e->s1 : e->f;
            const float su = base - p.z;
            int lato = -1;
            float meglio = su <= scarto ? su : 1e6f;
            for (int j = 0; j < 4; ++j) {
                if (piena(cx + DX[j], cy + DY[j], p.z + (massiccia ? 0.0f : 0.02f))) continue;
                // si esce solo verso dove sta il corpo
                const float verso = static_cast<float>(DX[j]) * (o.x - static_cast<float>(cx) - 0.5f) + static_cast<float>(DY[j]) * (o.y - static_cast<float>(cy) - 0.5f);
                if (verso < 0) continue;
                if (esce[j] < meglio) meglio = esce[j], lato = j;
            }
            if (lato >= 0) metti(k, Corpo::MONDO, chiave * 8 + 1, p, {static_cast<float>(DX[lato]), static_cast<float>(DY[lato]), 0}, -meglio, dentro ? m.indice(cx, cy) : -1, lato);
            else if (su < 1e5f) metti(k, Corpo::MONDO, chiave * 8, p, {0, 0, 1}, -su, m.indice(cx, cy), 4);
            else {                                          // tutto murato intorno: verso il centro del corpo
                const Punto n = norma({o.x - p.x, o.y - p.y, 0});
                metti(k, Corpo::MONDO, chiave * 8 + 1, p, n, -0.05f);
            }
            continue;
        }
        const Cella& e = m.at(cx, cy);
        const float base = e.soletta() && p.z >= e.s1 - GIOCO ? e.s1 : e.f, alto = e.soletta() && p.z <= e.s0 ? e.s0 : e.cielo ? 1e6f : e.sopra(p.x, p.y);
        if (p.z - base < vicino) metti(k, Corpo::MONDO, chiave * 8, p, {0, 0, 1}, p.z - base, m.indice(cx, cy), 4);
        if (alto - p.z < vicino) metti(k, Corpo::MONDO, chiave * 8 + 2, p, {0, 0, -1}, alto - p.z, m.indice(cx, cy), 5);
        for (int j = 0; j < 4; ++j) {
            const Punto n{-static_cast<float>(DX[j]), -static_cast<float>(DY[j]), 0};
            if (esce[j] < vicino && piena(cx + DX[j], cy + DY[j], p.z)) metti(k, Corpo::MONDO, chiave * 8 + 3 + (j > 1), p, n, esce[j], m.dentro(cx + DX[j], cy + DY[j]) ? m.indice(cx + DX[j], cy + DY[j]) : -1, j ^ 1);
        }
        if (e.tondo) {
            const float dx = p.x - static_cast<float>(cx) - 0.5f, dy = p.y - static_cast<float>(cy) - 0.5f, l = std::sqrt(dx * dx + dy * dy);
            if (l - COLONNA < vicino && l > 1e-4f) metti(k, Corpo::MONDO, chiave * 8 + 5, p, {dx / l, dy / l, 0}, l - COLONNA, m.indice(cx, cy), 0);
        }
    }
    // gli spigoli del mondo contro le facce del corpo: l'orlo di un gradino, l'angolo di un muro, una ringhiera, il fianco di una colonna
    auto contro = [&](const Punto& p, std::uint32_t chiave, int cella, int faccia, const Punto& vieta) {
        Punto n;
        const float d = c.distanza(p, &n);
        if (d > vicino || d < -0.25f || scalare(n, vieta) > 0.2f) return;
        metti(k, Corpo::MONDO, 0x10000u + chiave, p, n * -1.0f, d, cella, faccia);
    };
    const int x0 = static_cast<int>(std::floor(o.x - mz.x)), x1 = static_cast<int>(std::floor(o.x + mz.x)), y0 = static_cast<int>(std::floor(o.y - mz.y)), y1 = static_cast<int>(std::floor(o.y + mz.y));
    const float bz0 = o.z - mz.z, bz1 = o.z + mz.z;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            if (!m.dentro(x, y)) continue;
            const Cella& e = m.at(x, y);
            const std::uint32_t mia = static_cast<std::uint32_t>(((x - x0) & 3) * 4 + ((y - y0) & 3)) * 64u;
            const float X = static_cast<float>(x), Y = static_cast<float>(y);
            const bool massiccia = e.muro || e.chiusa();
            if (!massiccia) {
                const float quota = e.soletta() && bz1 > e.s1 ? e.s1 : e.f;
                for (int j = 0; j < 4; ++j) {
                    const float a0 = j < 2 ? std::max(o.y - mz.y, Y) : std::max(o.x - mz.x, X), a1 = j < 2 ? std::min(o.y + mz.y, Y + 1) : std::min(o.x + mz.x, X + 1);
                    if (a0 >= a1) continue;
                    const float bordo = j == 0 ? X : j == 1 ? X + 1 : j == 2 ? Y : Y + 1;
                    const bool orlo = quota > bz0 - MARGINE && quota < bz1 && !piena(x + DX[j], y + DY[j], quota - 0.03f), ring = (e.ringhiera >> j) & 1;
                    if (!orlo && !ring) continue;
                    for (int i = 0; i < 3; ++i) {
                        const float s = a0 + (a1 - a0) * (0.04f + 0.46f * static_cast<float>(i));
                        const Punto p = j < 2 ? Punto{bordo, s, quota} : Punto{s, bordo, quota};
                        if (orlo) contro(p, mia + static_cast<std::uint32_t>(j * 3 + i), m.indice(x, y), 4, {0, 0, 1});
                        if (ring) for (int h = 1; h < 3; ++h) contro({p.x, p.y, e.piede() + RINGHIERA * 0.5f * static_cast<float>(h)}, mia + 16u + static_cast<std::uint32_t>((j * 3 + i) * 2 + h), -1, j, {0, 0, 0});
                    }
                }
            }
            if (e.tondo && !massiccia)                      // il punto della colonna più vicino, a tre altezze
                for (int i = 0; i < 3; ++i) {
                    const Punto n = norma({o.x - X - 0.5f, o.y - Y - 0.5f, 0});
                    contro({X + 0.5f + n.x * COLONNA, Y + 0.5f + n.y * COLONNA, bz0 + (bz1 - bz0) * (0.1f + 0.4f * static_cast<float>(i))}, mia + 48u + static_cast<std::uint32_t>(i), m.indice(x, y), 0, {0, 0, 0});
                }
            if (massiccia)                                  // gli angoli liberi
                for (int j = 0; j < 4; ++j) {
                    const int sx = j & 1 ? 1 : -1, sy = j & 2 ? 1 : -1;
                    if (piena(x + sx, y, o.z) || piena(x, y + sy, o.z)) continue;
                    for (int i = 0; i < 3; ++i) contro({X + (sx > 0 ? 1.0f : 0.0f), Y + (sy > 0 ? 1.0f : 0.0f), bz0 + (bz1 - bz0) * (0.1f + 0.4f * static_cast<float>(i))}, mia + 51u + static_cast<std::uint32_t>(j * 3 + i), m.indice(x, y), sx < 0 ? 0 : 1, {0, 0, 0});
                }
        }
}

void Fisica::fra_corpi(int ia, int ib) {
    const Corpo &A = corpi[static_cast<std::size_t>(ia)], &B = corpi[static_cast<std::size_t>(ib)];
    const Punto d = B.centro() - A.centro();
    const std::size_t prima = c_.size();
    Punti pa, pb;
    punti(A, d, pa, true), punti(B, d * -1.0f, pb, true);
    // i punti di uno contro la faccia dell'altro da cui si esce prima: così due casse in fila non si spingono di lato per un capello
    const float vicino = MARGINE + std::min(0.12f, lunghezza(A.v - B.v) / 70.0f);
    const Faccia fb = faccia_migliore(B, pa, A.centro());
    if (fb.stacco > vicino) return;
    const Faccia fa = faccia_migliore(A, pb, B.centro());
    if (fa.stacco > vicino) return;
    auto lato = [&](const Corpo& C, const Punti& q, const Faccia& f, bool primo) {      // i punti q dell'altro contro la faccia f di C
        const Punto o = C.centro(), m = C.s.m;
        for (int k = 0; k < q.n; ++k) {
            const Punto p = q.p[static_cast<std::size_t>(k)], l = C.a.dentro(p - o);
            Punto n = f.n;
            float s = 0;
            bool sopra = false;
            const float r2 = l.x * l.x + l.y * l.y;
            if (f.quale == 6) {
                const float r = std::sqrt(r2);
                s = r - m.x, sopra = std::abs(l.z) <= m.z + GIOCO && r > 1e-4f;
                if (sopra) n = C.a.x * (l.x / r) + C.a.y * (l.y / r);
            } else {
                s = scalare(p - o, f.n) - (f.quale < 2 ? m.z : f.quale < 4 ? m.x : m.y);
                if (C.s.tipo == Sagoma::cilindro) sopra = r2 <= (m.x + GIOCO) * (m.x + GIOCO);
                else sopra = (f.quale < 2 || std::abs(l.z) <= m.z + GIOCO) && (f.quale == 2 || f.quale == 3 || std::abs(l.x) <= m.x + GIOCO) && (f.quale >= 4 || std::abs(l.y) <= m.y + GIOCO);
            }
            if (!sopra || s > vicino) continue;
            // n esce da C; il contatto vuole la normale da b verso a
            metti(ia, ib, (primo ? 0u : 64u) + q.k[static_cast<std::size_t>(k)], p, primo ? n : n * -1.0f, s);
        }
    };
    lato(B, pa, fb, true), lato(A, pb, fa, false);
    if (c_.size() == prima) return;
    // troppi punti non aiutano: restano quelli più in fuori in otto direzioni, sempre le stesse, e il più dentro
    if (c_.size() - prima > 6) {
        const std::vector<Contatto> tutti(c_.begin() + static_cast<std::ptrdiff_t>(prima), c_.end());
        std::array<int, 9> scelti{};
        const Punto o = tutti[0].n, c0 = A.centro();
        Punto u, t;
        lati(o, u, t);
        for (int k = 0; k < 9; ++k) {
            float meglio = -1e6f;
            for (std::size_t j = 0; j < tutti.size(); ++j) {
                const Punto q = A.p + A.a.fuori(tutti[j].ra) - c0;
                const float e = k == 8 ? -tutti[j].stacco : scalare(q, u) * OTTO[k][0] + scalare(q, t) * OTTO[k][1];
                if (e > meglio + 0.004f) meglio = e, scelti[static_cast<std::size_t>(k)] = static_cast<int>(j);      // a pari merito resta il primo: niente scambi da un tic all'altro
            }
        }
        std::sort(scelti.begin(), scelti.end());
        c_.resize(prima);
        for (std::size_t k = 0; k < 9; ++k) if (k == 0 || scelti[k] != scelti[k - 1]) c_.push_back(tutti[static_cast<std::size_t>(scelti[k])]);
    }
}

// --- il conto ---------------------------------------------------------------------------------------------------------

void Fisica::prepara(float) {
    for (Contatto& k : c_) {
        const Corpo& A = corpi[static_cast<std::size_t>(k.a)];
        const Corpo* B = k.b >= 0 ? &corpi[static_cast<std::size_t>(k.b)] : nullptr;
        const Punto p = A.p + A.a.fuori(k.ra), v = A.velocita(p) - (B ? B->velocita(p) : Punto{});
        auto massa = [&](const Punto& n) { const float i = (A.dorme ? 0.0f : A.inerte(p, n)) + (B && !B->dorme ? B->inerte(p, n) : 0.0f); return i > 0 ? 1.0f / i : 0.0f; };
        k.mn = massa(k.n), k.mu = massa(k.u), k.mt = massa(k.t), k.prima = scalare(v, k.n);
        const std::uint64_t mia = (static_cast<std::uint64_t>(k.a) << 44) | (static_cast<std::uint64_t>(k.b + 1) << 24) | (k.chiave & 0xffffffu);
        const auto r = std::lower_bound(ricordi_.begin(), ricordi_.end(), mia, [](const Ricordo& x, std::uint64_t y) { return x.k < y; });
        if (r != ricordi_.end() && r->k == mia) k.jn = r->jn, k.ju = r->ju, k.jt = r->jt;
    }
}

void Fisica::risolvi(float h, bool spinge, int giri) {
    // il contatto è una molla dura e smorzata: rientra senza far saltare niente
    const float omega = 2 * 3.14159265f * std::min(30.0f, 0.25f / h), z = 10.0f, a1 = 2 * z + h * omega, a2 = h * omega * a1, a3 = 1.0f / (1.0f + a2);
    const float molla = omega / a1, forza = a2 * a3, cede = a3;
    // prima chi regge, poi chi striscia: se no quattro angoli si spingono di lato a vicenda.
    // Ogni volta dal capo opposto della fila: nessuno ha sempre la precedenza
    auto ognuno = [&](auto&& f) {
        indietro_ = !indietro_;
        for (std::size_t j = 0; j < c_.size(); ++j) {
            Contatto& k = c_[indietro_ ? c_.size() - 1 - j : j];
            Corpo& A = corpi[static_cast<std::size_t>(k.a)];
            Corpo* B = k.b >= 0 ? &corpi[static_cast<std::size_t>(k.b)] : nullptr;
            const Punto pa = A.p + A.a.fuori(k.ra), pb = B ? B->p + B->a.fuori(k.rb) : k.rb, v = A.velocita(pa) - (B ? B->velocita(pb) : Punto{}), g = f(k, pa, pb, v);
            if (!A.dorme) A.spinta(pa, g);
            if (B && !B->dorme) B->spinta(pb, g * -1.0f);
        }
    };
    for (int giro = 0; giro < giri; ++giro)
        ognuno([&](Contatto& k, const Punto& pa, const Punto& pb, const Punto& v) {
            const float s = scalare(pa - pb, k.n) + k.stacco;
            float bias = 0, m = 1, i = 0;
            if (s > 0) bias = s / h;
            else if (spinge) bias = std::max(molla * std::min(0.0f, s + GIOCO), -3.0f), m = forza, i = cede;
            const float jn = std::max(0.0f, k.jn - k.mn * m * (scalare(v, k.n) + bias) - i * k.jn), dn = jn - k.jn;
            k.jn = jn, k.massimo = std::max(k.massimo, jn);
            return k.n * dn;
        });
    ognuno([&](Contatto& k, const Punto&, const Punto&, const Punto& v) {
        float ju = k.ju - k.mu * scalare(v, k.u), jt = k.jt - k.mt * scalare(v, k.t);
        const float lim = k.attrito * k.jn, l = std::sqrt(ju * ju + jt * jt);
        if (l > lim) { const float q = l > 0 ? lim / l : 0.0f; ju *= q, jt *= q; }
        const Punto j = k.u * (ju - k.ju) + k.t * (jt - k.jt);
        k.ju = ju, k.jt = jt;
        return j;
    });
}

void Fisica::passo(const Mappa& m, float dt) {
    botte.clear(), c_.clear(), svegli = 0, indietro_ = false;
    if (larga_ != m.larghezza() || celle_.size() != static_cast<std::size_t>(m.larghezza() * m.altezza())) larga_ = m.larghezza(), celle_.assign(static_cast<std::size_t>(m.larghezza() * m.altezza()), {});
    for (const Corpo& c : corpi) svegli += !c.tolto && !c.dorme;
    if (svegli == 0) { contatti = 0; return; }
    // chi sta vicino a chi: ogni corpo si segna nelle celle che tocca
    std::vector<int> usate;
    auto riquadro = [&](const Corpo& c, auto&& f) {
        const Punto z = c.mezze(), o = c.centro();
        const float l = MARGINE + std::min(0.12f, lunghezza(c.v) / 70.0f);
        const int x0 = std::max(0, static_cast<int>(std::floor(o.x - z.x - l))), x1 = std::min(m.larghezza() - 1, static_cast<int>(std::floor(o.x + z.x + l)));
        const int y0 = std::max(0, static_cast<int>(std::floor(o.y - z.y - l))), y1 = std::min(m.altezza() - 1, static_cast<int>(std::floor(o.y + z.y + l)));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) f(static_cast<std::size_t>(y * larga_ + x));
    };
    for (std::size_t k = 0; k < corpi.size(); ++k)
        if (!corpi[k].tolto) riquadro(corpi[k], [&](std::size_t q) { if (celle_[q].empty()) usate.push_back(static_cast<int>(q)); celle_[q].push_back(static_cast<int>(k)); });
    std::vector<std::pair<int, int>> coppie;
    for (std::size_t k = 0; k < corpi.size(); ++k) {
        if (corpi[k].tolto || corpi[k].dorme) continue;
        const Punto a = corpi[k].mezze(), oa = corpi[k].centro();
        riquadro(corpi[k], [&](std::size_t q) {
            for (const int j : celle_[q]) {
                const Corpo& b = corpi[static_cast<std::size_t>(j)];
                if (j == static_cast<int>(k) || (!b.dorme && j < static_cast<int>(k))) continue;
                const Punto zb = b.mezze(), ob = b.centro();
                const float vicino = MARGINE + std::min(0.12f, lunghezza(corpi[k].v - b.v) / 70.0f);
                if (std::abs(oa.x - ob.x) > a.x + zb.x + vicino || std::abs(oa.y - ob.y) > a.y + zb.y + vicino || std::abs(oa.z - ob.z) > a.z + zb.z + vicino) continue;
                coppie.emplace_back(std::min(static_cast<int>(k), j), std::max(static_cast<int>(k), j));
            }
        });
    }
    for (const int q : usate) celle_[static_cast<std::size_t>(q)].clear();
    std::sort(coppie.begin(), coppie.end()), coppie.erase(std::unique(coppie.begin(), coppie.end()), coppie.end());
    for (std::size_t k = 0; k < corpi.size(); ++k) if (!corpi[k].tolto && !corpi[k].dorme) col_mondo(m, static_cast<int>(k));
    for (const auto& [a, b] : coppie) {
        const std::size_t prima = c_.size();
        fra_corpi(a, b);
        if (c_.size() == prima) continue;
        // chi dorme si sveglia solo se il colpo si sente
        Corpo &A = corpi[static_cast<std::size_t>(a)], &B = corpi[static_cast<std::size_t>(b)];
        if (A.dorme != B.dorme) {
            Corpo &desto = A.dorme ? B : A, &altro = A.dorme ? A : B;
            if (altro.inv > 0 && (scalare(desto.v, desto.v) > 0.06f || (desto.calmo == 0 && desto.massa > altro.massa * 0.5f && desto.p.z > altro.p.z))) altro.dorme = false, altro.calmo = 0;
        }
    }
    prepara(dt);
    const float h = dt / PASSETTI;
    const bool colpo = std::any_of(c_.begin(), c_.end(), [](const Contatto& k) { return k.prima < -0.9f; });        // un urto fresco va distribuito bene fra i punti
    for (Corpo& c : corpi) c.tocca = false;
    for (int n = 0; n < PASSETTI; ++n) {
        for (Corpo& c : corpi) {
            if (c.tolto || c.dorme) continue;
            c.v.z -= gravita * h;
            if (c.sotto() < pelo) {                         // la spinta dell'acqua su otto punti: chi è leggero galleggia, e si raddrizza
                Punti q;
                punti(c, {0, 0, -1}, q, false);
                const float quota = c.massa * gravita * h / (std::max(0.05f, c.densita) * static_cast<float>(q.n));
                for (int i = 0; i < q.n; ++i) {
                    const Punto p = q.p[static_cast<std::size_t>(i)];
                    const float sotto = fra((pelo - p.z) / 0.10f, 0, 1);
                    if (sotto <= 0) continue;
                    c.spinta(p, {0, 0, quota * sotto});
                    c.spinta(p, c.velocita(p) * (-c.massa / static_cast<float>(q.n) * std::min(0.5f, 2.6f * h) * sotto));
                }
            }
            frena(c);
        }
        if (n > 0)                                          // un pezzo sottile che gira cambia braccio in un attimo: la massa che oppone si rifà ogni volta
            for (Contatto& k : c_) {
                const Corpo& A = corpi[static_cast<std::size_t>(k.a)];
                const Corpo* B = k.b >= 0 ? &corpi[static_cast<std::size_t>(k.b)] : nullptr;
                if ((A.dorme || scalare(A.w, A.w) < 4.0f) && (!B || B->dorme || scalare(B->w, B->w) < 4.0f)) continue;
                const Punto pa = A.p + A.a.fuori(k.ra), pb = B ? B->p + B->a.fuori(k.rb) : k.rb;
                auto massa = [&](const Punto& q) { const float i = (A.dorme ? 0.0f : A.inerte(pa, q)) + (B && !B->dorme ? B->inerte(pb, q) : 0.0f); return i > 0 ? 1.0f / i : 0.0f; };
                k.mn = massa(k.n), k.mu = massa(k.u), k.mt = massa(k.t);
            }
        for (Contatto& k : c_) {                            // si riparte da ciò che bastava prima
            Corpo& A = corpi[static_cast<std::size_t>(k.a)];
            const Punto j = k.n * k.jn + k.u * k.ju + k.t * k.jt;
            if (!A.dorme) A.spinta(A.p + A.a.fuori(k.ra), j);
            if (k.b >= 0) if (Corpo& B = corpi[static_cast<std::size_t>(k.b)]; !B.dorme) B.spinta(B.p + B.a.fuori(k.rb), j * -1.0f);
        }
        risolvi(h, true, colpo ? 8 : 2);
        for (Corpo& c : corpi) {
            if (c.tolto || c.dorme || !c.appeso) continue;  // la catena tira e non spinge
            const Punto p = c.p + c.a.fuori(c.anello), d = p - c.gancio;
            const float l = lunghezza(d);
            if (l < c.catena || l < 1e-5f) continue;
            const Punto n_ = d * (1.0f / l);
            const float vn = scalare(c.velocita(p), n_) + 0.2f * (l - c.catena) / h;
            if (vn > 0) c.spinta(p, n_ * (-vn / c.inerte(p, n_)));
        }
        for (Corpo& c : corpi) {
            if (c.tolto || c.dorme) continue;
            frena(c);
            c.p = c.p + c.v * h;
            const Verso g = Verso{0, c.w.x, c.w.y, c.w.z} * c.q;
            Verso q{c.q.w + 0.5f * h * g.w, c.q.x + 0.5f * h * g.x, c.q.y + 0.5f * h * g.y, c.q.z + 0.5f * h * g.z};
            const float l = 1.0f / std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
            c.q = {q.w * l, q.x * l, q.y * l, q.z * l}, c.a = assi(c.q);
        }
        risolvi(h, false, colpo ? 8 : 1);
    }
    for (const Contatto& k : c_) {
        if (k.massimo <= 0) continue;
        if (k.n.z > 0.5f) corpi[static_cast<std::size_t>(k.a)].tocca = true;
        if (k.n.z < -0.5f && k.b >= 0) corpi[static_cast<std::size_t>(k.b)].tocca = true;
    }
    for (int giro = 0; giro < 8; ++giro)                    // il rimbalzo, solo se il colpo era vero; a più riprese, perché quattro angoli non ne facciano girare uno
        for (std::size_t i = 0; i < c_.size(); ++i) {
            Contatto& k = c_[giro % 2 ? c_.size() - 1 - i : i];
            if (k.massimo <= 0 || k.prima > -0.9f) continue;
            Corpo& A = corpi[static_cast<std::size_t>(k.a)];
            Corpo* B = k.b >= 0 ? &corpi[static_cast<std::size_t>(k.b)] : nullptr;
            const Punto pa = A.p + A.a.fuori(k.ra), pb = B ? B->p + B->a.fuori(k.rb) : k.rb;
            const float vn = scalare(A.velocita(pa) - (B ? B->velocita(pb) : Punto{}), k.n), nuovo = std::max(0.0f, k.jn - k.mn * (vn + k.rimbalzo * k.prima)), j = nuovo - k.jn;
            k.jn = nuovo;
            if (!A.dorme) A.spinta(pa, k.n * j);
            if (B && !B->dorme) B->spinta(pb, k.n * -j);
        }
    ricordi_.clear();
    for (const Contatto& k : c_) {
        if (k.jn > 0) ricordi_.push_back({(static_cast<std::uint64_t>(k.a) << 44) | (static_cast<std::uint64_t>(k.b + 1) << 24) | (k.chiave & 0xffffffu), k.jn, k.ju, k.jt});
        if (k.massimo <= 0 || k.prima > -0.5f) continue;
        // un urto solo per coppia: il più forte
        const auto g = std::find_if(botte.begin(), botte.end(), [&](const Botta& b) { return b.a == k.a && b.b == k.b && (k.b >= 0 || (b.faccia == 4) == (k.faccia == 4)); });
        const Punto p = corpi[static_cast<std::size_t>(k.a)].p + corpi[static_cast<std::size_t>(k.a)].a.fuori(k.ra);
        if (g == botte.end()) botte.push_back({k.a, k.b, p, k.n, -k.prima, k.massimo, k.cella, k.faccia});
        else { g->spinta += k.massimo; if (-k.prima > g->forte) g->forte = -k.prima, g->p = p, g->n = k.n, g->cella = k.cella, g->faccia = k.faccia; }
    }
    std::sort(ricordi_.begin(), ricordi_.end(), [](const Ricordo& x, const Ricordo& y) { return x.k < y.k; });
    contatti = static_cast<int>(c_.size());
    // il sonno: si addormentano insieme tutti quelli che si toccano, quando nessuno si muove più
    isola_.resize(corpi.size());
    for (std::size_t k = 0; k < corpi.size(); ++k) isola_[k] = static_cast<int>(k);
    for (const Contatto& k : c_) if (k.b >= 0 && !corpi[static_cast<std::size_t>(k.a)].dorme && !corpi[static_cast<std::size_t>(k.b)].dorme) isola_[static_cast<std::size_t>(capo(k.a))] = capo(k.b);
    std::vector<std::uint8_t> desta(corpi.size(), 0);
    for (std::size_t k = 0; k < corpi.size(); ++k) {
        Corpo& c = corpi[k];
        if (c.tolto || c.dorme) continue;
        ++c.da;
        const float freno = c.tocca ? 1.0f - fra(c.volve * dt, 0, 1) : 1.0f - 0.15f * dt;
        c.w = c.w * freno;
        if (c.appeso) c.v = c.v * (1.0f - 0.35f * dt), c.w = c.w * (1.0f - 0.8f * dt);
        const Punto z = c.mezze();
        const float r = std::max(z.x, std::max(z.y, z.z)), piano = scalare(c.v, c.v) + scalare(c.w, c.w) * r * r;
        c.calmo = piano < 0.0025f ? c.calmo + 1 : piano < 0.010f ? std::max(0, c.calmo - 1) : 0;
        if (c.calmo < CALMA || (!c.tocca && !c.appeso && c.sotto() >= pelo)) desta[static_cast<std::size_t>(capo(static_cast<int>(k)))] = 1;
    }
    for (std::size_t k = 0; k < corpi.size(); ++k)
        if (Corpo& c = corpi[k]; !c.tolto && !c.dorme && !desta[static_cast<std::size_t>(capo(static_cast<int>(k)))]) c.dorme = true, c.v = c.w = {}, c.mio = false, c.presi = 0;
}

}  // namespace officina
