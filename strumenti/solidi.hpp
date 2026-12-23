// Attrezzi comuni ai modelli a tinte piene: vettori, rumore, distanze dai solidi. Li usano oggetti044.cpp e soldati049.cpp.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <initializer_list>
#include <thread>
#include <vector>
struct V { float x, y, z; };
static V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len(V a) { return std::sqrt(dot(a, a)); }
static V norm(V a) { return a * (1.0f / std::max(1e-9f, len(a))); }
static float cl(float v, float a, float b) { return std::clamp(v, a, b); }
constexpr float PI = 3.14159265f;
enum Mat : std::uint8_t { NIENTE, FERRO, ACCIAIO, TURCHESE, ORO, RAME, VERDE, ROSSO, BLU, MARMO, PIETRA, LEGNOX, LEGNOY, LEGNOZ, SCUROX, SCUROY, COTTO, FOGLIA, PAGLIA, OSSO, SANGUE, ACQUA, LUCE, BRACE, STOFFA,
    CERAMICA, PELLE, CAPELLI, GEMMAB, GEMMAR, GEMMAV, OTTONE, CARNE, RUGGINE, CUOIO, NERO, FULVO, MANTO, FELDGRAU,
    PANNO, CALZONI, ELMO, STIVALE, COPRICAPO, FASCIA, ARMA, TELA, VAMPA, SUOLA, QUANTI };                   // gli ultimi li usano gli uomini di soldati049.cpp
static float caso(int x, int y, int z) { std::uint32_t h = static_cast<std::uint32_t>(x) * 73856093u ^ static_cast<std::uint32_t>(y) * 19349663u ^ static_cast<std::uint32_t>(z) * 83492791u; h ^= h >> 13, h *= 0x5bd1e995u, h ^= h >> 15; return static_cast<float>(h & 0xffff) / 65535.0f; }
static float rumore(V p) {
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz);
    float u = p.x - fx, v = p.y - fy, w = p.z - fz;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v), w = w * w * (3 - 2 * w);
    auto l = [](float a, float b, float t) { return a + (b - a) * t; };
    return l(l(l(caso(x, y, z), caso(x + 1, y, z), u), l(caso(x, y + 1, z), caso(x + 1, y + 1, z), u), v),
             l(l(caso(x, y, z + 1), caso(x + 1, y, z + 1), u), l(caso(x, y + 1, z + 1), caso(x + 1, y + 1, z + 1), u), v), w);
}
struct P2 { float r, y; };
// Profilo ammorbidito: taglia gli angoli dolci e lascia vivi gli spigoli veri.
static std::vector<P2> dolce(std::vector<P2> g) {
    for (int giro = 0; giro < 2; ++giro) {
        std::vector<P2> h; const std::size_t n = g.size();
        for (std::size_t i = 0; i < n; ++i) {
            const P2 a = g[(i + n - 1) % n], b = g[i], c = g[(i + 1) % n]; const float ux = b.r - a.r, uy = b.y - a.y, vx = c.r - b.r, vy = c.y - b.y, l = std::hypot(ux, uy) * std::hypot(vx, vy);
            if (b.r <= 0 || l < 1e-6f || (ux * vx + uy * vy) / l < 0.55f) { h.push_back(b); continue; }
            h.push_back({b.r - ux * 0.25f, b.y - uy * 0.25f}), h.push_back({b.r + vx * 0.25f, b.y + vy * 0.25f});
        }
        g = h;
    }
    return g;
}
struct S {                                                                          // il punto che si interroga e il pezzo piu' vicino
    V p;
    float d = 1e6f;
    Mat m = NIENTE;
    void u(float q, Mat k) { if (q < d) d = q, m = k; }
    void lontano(float q) { d = std::min(d, q); }                                   // pezzo saltato: almeno a questa distanza
    void via(float q) { d = std::max(d, -q); }                                      // scava tutto cio' che c'e' finora
    float rho() const { return std::hypot(p.x, p.z); }
    float ang() const { return std::atan2(p.x, p.z); }
    float palla(V c, float r) const { return len(p - c) - r; }
    float uovo(V c, V r) const { const V q = p - c, a{q.x / r.x, q.y / r.y, q.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z}; const float k = len(a); return k < 1e-4f ? -std::min(r.x, std::min(r.y, r.z)) : k * (k - 1.0f) / len(b); }
    float asta(V a, V b, float r0, float r1) const { const V pa = p - a, ba = b - a; const float h = cl(dot(pa, ba) / dot(ba, ba), 0, 1); return len(pa - ba * h) - (r0 + (r1 - r0) * h); }
    float asta(V a, V b, float r) const { return asta(a, b, r, r); }
    float cassa(V c, V h, float r = 0.3f) const {
        const V q{std::abs(p.x - c.x) - h.x + r, std::abs(p.y - c.y) - h.y + r, std::abs(p.z - c.z) - h.z + r};
        return len({std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r;
    }
    static float disco(float a, float b, float s, float m, float h, float r) { const float x = std::hypot(a, b) - r + s, y = std::abs(m) - h + s; return std::min(std::max(x, y), 0.f) + std::hypot(std::max(x, 0.f), std::max(y, 0.f)) - s; }
    float cily(V c, float h, float r, float s = 0.2f) const { return disco(p.x - c.x, p.z - c.z, s, p.y - c.y, h, r); }
    float cilx(V c, float h, float r, float s = 0.2f) const { return disco(p.y - c.y, p.z - c.z, s, p.x - c.x, h, r); }
    float cilz(V c, float h, float r, float s = 0.2f) const { return disco(p.x - c.x, p.y - c.y, s, p.z - c.z, h, r); }
    float anello(V c, float R, float r) const { return std::hypot(std::hypot(p.x - c.x, p.z - c.z) - R, p.y - c.y) - r; }
    float anelloz(V c, float R, float r) const { return std::hypot(std::hypot(p.x - c.x, p.y - c.y) - R, p.z - c.z) - r; }
    float tornio(std::initializer_list<P2> g, V c = {0, 0, 0}, float gonfia = 0) const { return giro(g.begin(), g.size(), c, gonfia); }
    float tornio(const std::vector<P2>& g) const { return giro(g.data(), g.size(), {0, 0, 0}, 0); }
    float giro(const P2* a, std::size_t n, V c, float gonfia) const {                // solido di rotazione dal profilo chiuso
        const float x = std::hypot(p.x - c.x, p.z - c.z), y = p.y - c.y;
        float q = 1e12f; bool dentro = false;
        for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
            const float ex = a[j].r - a[i].r, ey = a[j].y - a[i].y, wx = x - a[i].r, wy = y - a[i].y, t = cl((wx * ex + wy * ey) / std::max(1e-9f, ex * ex + ey * ey), 0, 1);
            q = std::min(q, (wx - ex * t) * (wx - ex * t) + (wy - ey * t) * (wy - ey * t));
            if ((a[i].y > y) != (a[j].y > y) && x < ex * (y - a[i].y) / ey + a[i].r) dentro = !dentro;
        }
        return (dentro ? -1.0f : 1.0f) * std::sqrt(q) - gonfia;
    }
    // --- pezzi che tornano
    void osso(V a, V b, float r) {
        u(asta(a, b, r), OSSO); const V t = norm(b - a), l = norm(V{-t.y, t.x, 0.3f}) * (r * 0.75f);
        for (V e : {a, b}) u(std::min(palla(e + l, r * 1.45f), palla(e - l, r * 1.45f)), OSSO);
    }
    void teschio(V c, float k, float giro = 0, float china = 0) {
        S q; const float a = std::cos(giro), b = std::sin(giro), e = std::cos(china), f = std::sin(china);
        V t = (p - c) * (1.0f / k); t = {t.x * a - t.z * b, t.y, t.x * b + t.z * a}; t = {t.x, t.y * e - t.z * f, t.y * f + t.z * e};
        q.p = t;
        float s = q.uovo({0, 1.0f, -0.5f}, {3.4f, 3.5f, 4.0f});
        s = std::min(s, q.cassa({0, -1.9f, 1.6f}, {2.2f, 1.7f, 1.7f}, 1.0f));
        s = std::max(s, -std::min(q.uovo({-1.35f, 0.1f, 3.3f}, {1.05f, 1.05f, 1.5f}), q.uovo({1.35f, 0.1f, 3.3f}, {1.05f, 1.05f, 1.5f})));
        s = std::max(s, -q.uovo({0, -1.25f, 3.4f}, {0.5f, 0.75f, 1.0f}));
        s = std::max(s, -q.cassa({0, -2.55f, 3.3f}, {1.7f, 0.16f, 0.9f}, 0.05f));
        for (float x : {-1.0f, -0.33f, 0.33f, 1.0f}) s = std::max(s, -q.cassa({x, -2.5f, 3.35f}, {0.08f, 0.7f, 0.5f}, 0.03f));
        u(s * k, OSSO);
    }
    void gabbia_toracica(V c, float k) {                                            // coste, sterno e colonna; c e' il centro
        const V t = (p - c) * (1.0f / k);
        S q; q.p = t;
        for (int i = 0; i < 5; ++i) {
            const float y = 4.0f - 2.0f * static_cast<float>(i), R = i == 0 ? 2.9f : i == 4 ? 3.3f : 3.9f;
            const V e{t.x, t.y - y + 0.28f * t.z, t.z * 1.25f};
            const float g = std::hypot(std::hypot(e.x, e.z) - R, e.y) - 0.52f;
            u(std::max(g, std::abs(t.x) < 0.7f && t.z > 0 ? 0.7f - std::abs(t.x) : -9.0f) * k * 0.8f, OSSO);
        }
        u(q.cassa({0, 1.6f, 3.1f}, {0.6f, 3.2f, 0.4f}, 0.3f) * k, OSSO);
        u((q.asta({0, 5.5f, -2.6f}, {0, -9.0f, -2.0f}, 0.75f) - 0.22f * std::cos(t.y * 4.2f)) * k * 0.8f, OSSO);
    }
};
static float fondi(float a, float b, float k) { const float h = std::max(k - std::abs(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; }
