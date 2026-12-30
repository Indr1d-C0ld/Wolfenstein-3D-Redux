// Gli oggetti classici come modelli nostri: misure e sagome dell'originale (un'unita' = un punto dei fotogrammi 64 x 64), resi a tinte piene.
// Uso: oggetti044 uscita.raw fili [numero ...]  ->  per ogni quadro: numero, vista, larghezza, altezza, appoggio x e y, poi materiale e tono a punto.
#include "solidi.hpp"
#ifdef REPERTI
#include "reperti051.hpp"                                                           // reperti051.cpp: stesso banco, altri modelli
#endif
#if defined TERRA || defined OBIETTIVI
#include "terra054.hpp"                                                             // terra054.cpp: le armi e le munizioni dell'arsenale
#endif
#ifdef OBIETTIVI
#include "obiettivi052.hpp"                                                         // obiettivi052.cpp: gli emblemi, che riusano anche questi oggetti
#endif
#ifdef INCARICHI
#include "incarichi053.hpp"                                                         // incarichi053.cpp: gli oggetti su cui si lavora
#endif
#ifdef SCALO
#include "scalo057.hpp"                                                             // scalo057.cpp: i treni e gli arredi della stazione
#endif
#ifdef ROVINE
#include "rovine060.hpp"                                                            // rovine060.cpp: arredi rovesciati e porte divelte
#endif
#ifdef RIFUGIO
#include "rifugio062.hpp"                                                           // rifugio062.cpp: il Mulino e chi ci abita
#endif
#ifdef CISTERNE
#include "cisterne056.hpp"                                                          // cisterne056.cpp: gli arredi del quarto quartiere
#endif
static void sedia(S& s, float x, float verso) {
    for (float z : {-6.0f, 6.0f}) { s.u(s.cassa({x + verso * 6.6f, 15.5f, z}, {0.9f, 15.5f, 0.9f}), LEGNOY); s.u(s.cassa({x - verso * 6.0f, 6.0f, z}, {0.85f, 6.0f, 0.85f}), LEGNOY); }
    s.u(s.cassa({x, 12.6f, 0}, {7.4f, 0.9f, 7.2f}, 0.5f), LEGNOX);
    for (float y : {19.5f, 24.0f, 28.5f}) s.u(s.cassa({x + verso * 6.6f, y, 0}, {0.5f, y > 28 ? 1.5f : 0.9f, 6.0f}, 0.3f), LEGNOZ);
    s.u(s.cassa({x, 5.0f, 6.0f}, {6.0f, 0.5f, 0.5f}), LEGNOX), s.u(s.cassa({x, 5.0f, -6.0f}, {6.0f, 0.5f, 0.5f}), LEGNOX);
}
static void tavola(S& s) {                                                          // tonda, apparecchiata per due
    s.u(s.cily({0, 24.4f, 0}, 1.0f, 17.5f, 0.6f), LEGNOX), s.u(s.anello({0, 22.8f, 0}, 15.5f, 0.6f), LEGNOX);
    s.u(s.tornio({{0, 3}, {2.2f, 3}, {2.8f, 6}, {1.6f, 9}, {2.6f, 13}, {1.5f, 17}, {2.4f, 21}, {5, 23}, {0, 23}}), LEGNOY);
    for (int i = 0; i < 4; ++i) { const float a = PI / 4 + PI / 2 * static_cast<float>(i), c = std::cos(a), z = std::sin(a); s.u(s.asta({c, 5.5f, z}, {c * 6, 3.4f, z * 6}, 1.2f, 1.0f), LEGNOX), s.u(s.asta({c * 6, 3.4f, z * 6}, {c * 10, 0.9f, z * 10}, 1.0f, 0.9f), LEGNOX); }
    s.u(s.tornio({{0, 25.3f}, {2.4f, 25.3f}, {3.0f, 27.6f}, {2.2f, 28.4f}, {0, 28.4f}}), CERAMICA);
    for (float x : {-1.2f, 0.9f}) { s.u(s.asta({x, 28, 0}, {x * 1.2f, 32.5f, 0}, 0.55f), ROSSO), s.u(s.uovo({x * 1.2f, 33.9f, 0}, {0.42f, 1.0f, 0.42f}), LUCE); }
    s.u(s.cily({-9, 25.6f, 5}, 0.25f, 3.4f, 0.1f), CERAMICA), s.u(s.cily({9, 25.6f, 4}, 0.25f, 3.4f, 0.1f), CERAMICA), s.u(s.tornio({{0, 0}, {1.0f, 0}, {0.3f, 0.5f}, {0.3f, 2}, {1.2f, 3}, {1.1f, 4.6f}, {0, 4.6f}}, {8, 25.4f, -4}), GEMMAB);
}
static void gabbia(S& s) {
    const float a = std::remainder(s.ang(), PI / 5), r = s.rho();
    const V b{r * std::sin(a), s.p.y, r * std::cos(a)};
    S q; q.p = b;
    s.u(q.asta({0, 18.5f, 10.2f}, {0, 47.0f, 10.2f}, 0.72f), RAME);
    s.u(q.asta({0, 47.0f, 10.2f}, {0, 54.0f, 6.6f}, 0.72f), RAME), s.u(q.asta({0, 54.0f, 6.6f}, {0, 57.0f, 1.0f}, 0.72f), RAME);
    for (float y : {19.0f, 33.5f, 47.0f}) s.u(s.tornio({{9.6f, y - 1}, {11.3f, y - 1}, {11.3f, y + 1}, {9.6f, y + 1}}, {0, 0, 0}, 0.15f), RAME);
    s.u(s.cily({0, 18.4f, 0}, 0.6f, 10.6f), RAME);
    s.u(s.tornio({{0, 56}, {4.5f, 56}, {3.2f, 58.4f}, {1.4f, 59.5f}, {0, 60}}), RAME), s.u(s.anelloz({0, 61.8f, 0}, 1.8f, 0.55f), FERRO);
}
static void giara(S& s, float k) {
    static const std::vector<P2> g = dolce({{0, 0}, {5.2f, 0}, {6.4f, 4}, {9.0f, 14}, {9.6f, 20}, {8.6f, 25}, {5.4f, 27.6f}, {4.8f, 28.6f}, {5.6f, 30}, {4.4f, 30}, {3.6f, 27.0f}, {0, 27.0f}});
    S q; q.p = s.p * (1.0f / k); s.u(q.tornio(g) * k, BLU);
}
static void mitra(S& s, float y) {
    s.u(s.cilx({-3, y, 0}, 10.5f, 1.9f), ACCIAIO), s.u(s.cilx({7.8f, y, 0}, 0.8f, 2.2f), ACCIAIO), s.u(s.cilx({-14.6f, y, 0}, 1.4f, 2.1f), ACCIAIO), s.u(s.cilx({-21, y, 0}, 5.4f, 0.95f), FERRO), s.u(s.cilx({-25.6f, y, 0}, 1.0f, 1.3f), ACCIAIO);
    s.u(s.anello({-24.0f, y + 2.4f, 0}, 0.1f, 0.6f), ACCIAIO), s.u(s.cassa({-24, y + 1.6f, 0}, {0.8f, 1.4f, 0.4f}, 0.1f), ACCIAIO), s.u(s.cassa({-6, y + 2.2f, 0}, {1.5f, 0.7f, 0.8f}, 0.1f), ACCIAIO);
    s.u(s.cassa({-13, y - 2.6f, 0}, {1.7f, 2.0f, 1.5f}), ACCIAIO), s.u(s.cassa({-13, y - 8.6f, 0}, {1.35f, 5.4f, 1.0f}, 0.2f), FERRO), s.u(s.cassa({-13, y - 13.6f, 0}, {1.6f, 0.4f, 1.2f}, 0.1f), ACCIAIO);
    s.u(s.cassa({-2, y - 2.3f, 0}, {9.0f, 0.9f, 1.3f}, 0.3f), CUOIO), s.u(s.asta({4.0f, y - 3.0f, 0}, {6.0f, y - 8.6f, 0}, 1.5f, 1.7f), CUOIO), s.u(std::max(s.anelloz({0.8f, y - 4.0f, 0}, 1.9f, 0.4f), s.p.y - y + 3.0f), FERRO);
    for (float z : {-1.4f, 1.4f}) s.u(s.asta({8.0f, y - 1.0f, z}, {17.0f, y - 2.4f, z}, 0.45f), ACCIAIO); s.u(s.cassa({17.4f, y - 3.0f, 0}, {0.5f, 2.6f, 1.9f}, 0.3f), ACCIAIO);
}
static void chiave(S& s, Mat m) {
    s.u(s.asta({-10.5f, 7, 0}, {4.5f, 7, 0}, 0.95f), m), s.u(s.cilx({3.6f, 7, 0}, 0.5f, 1.7f), m), s.u(s.cilx({1.4f, 7, 0}, 0.4f, 1.4f), m);
    s.u(std::min(std::min(s.anelloz({8.6f, 8.9f, 0}, 2.0f, 0.85f), s.anelloz({8.6f, 5.1f, 0}, 2.0f, 0.85f)), s.anelloz({11.0f, 7, 0}, 2.0f, 0.85f)), m);
    s.u(s.cassa({-9.6f, 4.6f, 0}, {0.85f, 2.2f, 0.6f}, 0.15f), m), s.u(s.cassa({-6.6f, 4.9f, 0}, {0.85f, 1.9f, 0.6f}, 0.15f), m), s.u(s.cassa({-8.1f, 3.4f, 0}, {1.6f, 0.45f, 0.6f}, 0.1f), m);
}
static void pozzo(S& s, bool acqua) {
    const float r = s.rho(), riga = std::floor(s.p.y / 4.7f), n = 14, a = (s.ang() + PI + std::fmod(riga, 2.0f) * PI / n) / (2 * PI) * n, f = std::abs(a - std::round(a)) * 2 * PI * 20 / n, g = std::abs(s.p.y - std::round(s.p.y / 4.7f) * 4.7f);
    const float gonfio = 0.55f * caso(static_cast<int>(std::round(a - 0.5f)), static_cast<int>(riga), 3) + 0.4f * rumore(s.p * 0.6f), fuga = 1.0f * cl(1.0f - std::min(f, s.p.y > 22.6f ? 9.0f : g) / 0.62f, 0, 1);
    s.u((std::max(std::max(r - 20.2f - gonfio, 15.8f - gonfio * 0.5f - r), std::max(s.p.y - 23.2f - gonfio * 0.6f, -s.p.y)) + fuga) * 0.7f, PIETRA);
    if (acqua) s.u(s.cily({0, 21.2f, 0}, 0.6f, 16.2f) - 0.12f * std::sin(r * 1.7f), ACQUA); else s.u(s.cily({0, 9.0f, 0}, 0.6f, 16.0f), NERO);
}
// --- il cane da guardia (048): pastore tedesco con le misure di quello del 1992, su uno scheletro da mettere in posa. Il muso guarda verso +z.
struct Cane {
    float su = 0, china = 0, arco = 0, rolla = 0;                                   // altezza, busto che si alza davanti, schiena inarcata, giro sul fianco
    V collo{0, 6.4f, 6.6f};                                                         // dalla base del collo alla nuca
    float muso = 0.12f, gira = 0, bocca = 0, orecchie = 0;
    V coda{0, -8.5f, -7.5f};
    std::array<V, 4> zampe{{{-3.3f, 0, 8.0f}, {3.3f, 0, 9.4f}, {-3.7f, 0, -15.0f}, {3.7f, 0, -12.6f}}};      // davanti sinistra e destra, dietro sinistra e destra
    float sangue = 0;
};
static V becca(V q, float a) { const float c = std::cos(a), n = std::sin(a); return {q.x, q.y * c + q.z * n, q.z * c - q.y * n}; }      // a > 0 alza cio' che sta davanti
static V snodo(V a, V b, float l1, float l2, float verso) {                         // gomito o ginocchio: due ossa di lunghezza data, piega avanti o indietro
    V u = b - a; float d = len(u); u = u * (1.0f / std::max(d, 1e-4f)); d = std::min(d, (l1 + l2) * 0.998f);
    const float x = (d * d + l1 * l1 - l2 * l2) / (2 * d), h = std::sqrt(std::max(0.0f, l1 * l1 - x * x));
    V n{0, -u.z, u.y}; if (n.z * verso < 0) n = n * -1.0f;
    return a + u * x + norm(n) * h;
}
static void cane(S& s, const Cane& q) {
    V p = s.p;
    if (q.rolla > 0) { const float c = std::cos(q.rolla), n = std::sin(q.rolla), h = 5.2f + 17.3f * (1 - q.rolla / (PI / 2)); const V a{p.x, p.y - h, p.z}; p = {a.x * c + a.y * n, a.y * c - a.x * n + 22.5f, a.z}; }
    S w; w.p = p;
    const V perno{0, 22.5f, -2.0f};
    auto fuori = [&](V b) { b.y += q.arco * (1 - (b.z + 2) * (b.z + 2) / 150.0f); return perno + becca(b - perno, q.china) + V{0, q.su, 0}; };
    V b = perno + becca(p - V{0, q.su, 0} - perno, -q.china); b.y -= q.arco * (1 - std::min(1.6f, (b.z + 2) * (b.z + 2) / 150.0f));
    const V nuca = fuori({0, 24.6f, 8.0f}) + q.collo, spalla = fuori({0, 22.6f, 7.4f});
    const float lontano = std::min(w.asta(fuori({0, 21, -13}), fuori({0, 21, 8}), 9.0f), std::min(w.asta(spalla, nuca, 9.5f, 11.5f), 1e6f));
    // zampe: si calcolano prima, servono anche a capire se si e' lontani
    std::array<V, 4> alto, mezzo, piede, garretto;
    float vicino = lontano;
    for (std::size_t i = 0; i < 4; ++i) {
        const float x = i % 2 ? 1.0f : -1.0f; piede[i] = q.zampe[i];
        if (i < 2) alto[i] = fuori({x * 3.0f, 20.6f, 7.2f}), garretto[i] = piede[i] + V{0, 1.6f, -0.3f}, mezzo[i] = snodo(alto[i], garretto[i], 8.6f, 11.8f, -1);
        else {
            alto[i] = fuori({x * 3.0f, 21.0f, -10.8f});
            const float t = cl((alto[i].z - piede[i].z) / 13.0f - 0.15f, -1, 1);
            garretto[i] = piede[i] + norm({0, 1, -0.22f + (t > 0 ? 1.05f : 0.6f) * t}) * 7.0f, mezzo[i] = snodo(alto[i], garretto[i], 8.6f, 9.2f, 1);
        }
        vicino = std::min(vicino, std::min(w.asta(alto[i], mezzo[i], 4.5f), std::min(w.asta(mezzo[i], garretto[i], 3.2f), w.asta(garretto[i], piede[i], 3.4f))));
    }
    const V c0 = fuori({0, 24.0f, -15.0f}), c1 = c0 + q.coda * 0.5f + V{0, -0.6f, -1.2f}, c2 = c0 + q.coda;
    vicino = std::min(vicino, w.asta(c0, c2, 5.0f));
    if (vicino > 4.0f) { s.lontano(vicino - 1.0f); return; }
    S t; t.p = b;
    const float pelo = rumore({b.x * 1.3f, b.y * 1.0f, b.z * 0.42f}), ciuffo = 0.55f * (pelo - 0.5f);
    float busto = fondi(t.uovo({0, 21.0f, 4.6f}, {4.7f, 6.7f, 8.0f}), t.asta({0, 22.6f, -1.0f}, {0, 22.6f, -10.0f}, 4.3f, 4.5f), 4.0f);
    busto = fondi(busto, t.uovo({0, 21.8f, -11.0f}, {4.5f, 5.4f, 5.4f}), 3.0f);
    busto = fondi(busto, t.uovo({0, 26.0f, 6.4f}, {2.4f, 2.4f, 4.6f}), 3.0f);       // garrese
    const float gola = w.asta(spalla, nuca, 4.7f, 3.1f), petto = t.uovo({0, 20.4f, 9.6f}, {3.4f, 4.6f, 3.4f});
    busto = fondi(fondi(busto, gola, 3.2f), petto, 2.6f);
    float gambe = 1e6f;
    for (std::size_t i = 0; i < 4; ++i) {
        const bool dietro = i > 1;
        const float su = dietro ? w.asta(alto[i], mezzo[i], 3.9f, 2.3f) : w.asta(alto[i], mezzo[i], 2.9f, 2.0f);
        busto = fondi(busto, su, 2.2f);
        float g = dietro ? std::min(w.asta(mezzo[i], garretto[i], 2.1f, 1.25f), w.asta(garretto[i], piede[i] + V{0, 1.2f, 0}, 1.30f, 1.10f)) : w.asta(mezzo[i], garretto[i], 1.95f, 1.15f);
        g = fondi(g, w.uovo(piede[i] + V{0, 1.0f, 0.9f}, {1.45f, 1.05f, 2.15f}), 0.8f);
        gambe = std::min(gambe, g);
        for (float x : {-0.55f, 0.55f}) s.u(w.palla(piede[i] + V{x * 1.3f, 0.65f, 3.0f}, 0.34f) , NERO);               // unghie
    }
    // sella e dorso neri, il resto fulvo; il confine e' a ciocche
    const float orlo = b.y - 21.6f + 0.10f * (b.z + 2) * (b.z > 4 ? 1.0f : 0.3f) + 3.4f * (rumore({b.x * 0.5f, b.y * 0.35f, b.z * 0.30f}) - 0.5f) + 1.6f * (pelo - 0.5f);
    const float lungo = cl(dot(p - spalla, norm(nuca - spalla)) / len(nuca - spalla), 0, 1);
    const bool sella = (orlo > 0 && b.z > -14.0f && lungo < 0.25f) || (lungo >= 0.25f && dot(p - spalla, norm(V{0, q.collo.z, -q.collo.y} * -1.0f)) > 1.6f + 1.8f * (pelo - 0.5f)) || (busto < gambe - 0.8f && b.y < 19.0f && std::abs(b.x) < 2.3f + 1.6f * (pelo - 0.5f) && b.z > 9.0f);
    s.u((fondi(busto, gambe, 1.4f) - ciuffo) * 0.78f, sella ? MANTO : FULVO);
    s.u((fondi(w.asta(c0, c1, 1.8f, 2.0f), w.asta(c1, c2, 2.0f, 0.7f), 1.5f) - ciuffo * 1.3f) * 0.78f, dot(p - c0, norm(c2 - c0)) > len(c2 - c0) * 0.62f || (p.y > c1.y + 0.9f && pelo > 0.45f) ? MANTO : FULVO);
    // collare di cuoio con l'anello
    const V asse = norm(nuca - spalla); const float k = dot(p - spalla, asse) - len(nuca - spalla) * 0.52f;
    s.u(std::max(gola - 0.75f, std::abs(k) - 0.75f) * 0.9f, CUOIO), s.u(w.palla(spalla + asse * (len(nuca - spalla) * 0.52f) + norm(V{0, -q.collo.z, q.collo.y}) * 5.0f + V{0, -0.5f, 0}, 0.75f), ACCIAIO);
    // testa
    V h = p - nuca; { const float c = std::cos(q.gira), n = std::sin(q.gira); h = {h.x * c - h.z * n, h.y, h.x * n + h.z * c}; } h = becca(h, q.muso);
    S g; g.p = h;
    const float mento = -q.bocca * 0.62f; S m; m.p = becca(h - V{0, -1.5f, 1.4f}, -mento) + V{0, -1.5f, 1.4f};
    float testa = fondi(g.uovo({0, 0.7f, 0.2f}, {3.15f, 3.0f, 3.7f}), g.asta({0, -0.1f, 2.6f}, {0, -0.75f, 8.5f}, 1.95f, 1.25f), 1.8f);
    testa = fondi(testa, std::min(g.uovo({-1.9f, -0.7f, 1.0f}, {1.5f, 1.8f, 2.6f}), g.uovo({1.9f, -0.7f, 1.0f}, {1.5f, 1.8f, 2.6f})), 1.2f);
    const float ganascia = m.asta({0, -1.7f, 1.6f}, {0, -2.0f, 7.4f}, 1.35f, 0.80f);
    const bool maschera = h.z > 2.2f + 1.3f * (pelo - 0.5f) + 0.55f * std::abs(h.y - 0.6f) || (std::abs(h.x) < 0.8f && h.y > 1.6f);
    s.u((q.bocca > 0.1f ? std::min(testa, ganascia) : fondi(testa, ganascia, 0.6f)) * 0.85f - ciuffo * 0.25f, maschera ? MANTO : FULVO);
    s.u(g.uovo({0, -0.30f, 9.45f}, {0.95f, 0.75f, 0.65f}), NERO);
    for (float x : {-1.0f, 1.0f}) {
        s.u(g.palla({x * 1.72f, 1.25f, 3.05f}, 0.66f), ORO), s.u(g.palla({x * 1.86f, 1.25f, 3.42f}, 0.40f), NERO);
        const V a{x * 1.9f, 2.5f, -0.9f}, z{x * (2.7f + 0.6f * q.orecchie), 7.6f - 2.6f * q.orecchie, -0.5f - 4.4f * q.orecchie};
        S e; e.p = {h.x, h.y, a.z + (h.z - a.z) * (1.9f - 0.8f * q.orecchie)};
        s.u(e.asta(a, z, 1.75f, 0.22f) * 0.55f, h.y > 6.0f ? MANTO : FULVO), s.u(e.asta(a + V{0, 0.3f, 0.75f}, z + V{0, -1.3f, 0.35f}, 1.05f, 0.10f) * 0.55f, CARNE);
        if (q.bocca > 0.15f) s.u(g.asta({x * 0.95f, -1.2f, 7.7f}, {x * 0.95f, -2.7f, 7.9f}, 0.36f, 0.10f), OSSO), s.u(m.asta({x * 0.70f, -1.5f, 6.9f}, {x * 0.75f, -0.2f, 7.1f}, 0.30f, 0.10f), OSSO), s.u(g.cassa({x * 1.15f, -1.75f, 5.4f}, {0.18f, 0.35f, 1.5f}, 0.1f), OSSO);
    }
    if (q.bocca > 0.15f) s.u(m.asta({0, -1.1f, 2.6f}, {0, -1.0f, 7.3f}, 0.95f, 0.70f) * 0.9f, CARNE), s.u(g.uovo({0, -1.5f, 3.4f}, {1.2f, 1.0f, 2.6f}), SANGUE);
    if (q.sangue > 0) {
        const V f = fuori({3.6f, 22.0f, 4.5f}); s.u(w.palla(f, 1.9f) + 1.3f * (rumore(p * 0.9f) - 0.4f), SANGUE);
        if (q.rolla > 1.2f) { const float o = std::hypot((s.p.x - 1.0f) / 11.0f, (s.p.z - 5.0f) / 8.0f) + 0.35f * (rumore({s.p.x * 0.3f, 1, s.p.z * 0.3f}) - 0.5f); s.u(std::max((o - 1.0f) * 6.0f, std::abs(s.p.y) - 0.22f) * 0.7f, SANGUE); }
    }
}
static Cane posa(int k) {
    Cane q;
    auto passo = [&](float su, float china, float arco, V a, V b, V c, V d) { q.su = su, q.china = china, q.arco = arco, q.zampe = {a, b, c, d}, q.collo = {0, 4.6f, 8.6f}, q.muso = 0.16f, q.coda = {0, -1.5f, -12.0f}, q.orecchie = 0.35f, q.bocca = 0.35f; };
    switch (k) {
        // galoppo: raccolto, spinta, disteso in volo, appoggio davanti, passaggio, spinta delle anteriori
        case 61: passo(1.0f, 0.02f, 2.6f, {-2.6f, 3.0f, 3.5f}, {2.6f, 5.5f, 7.5f}, {-3.2f, 0.4f, 1.0f}, {3.2f, 1.8f, -2.5f}); break;
        case 62: passo(0.4f, 0.12f, 1.2f, {-2.6f, 8.5f, 16.0f}, {2.6f, 11.0f, 14.0f}, {-3.2f, 0.0f, -9.0f}, {3.2f, 0.0f, -12.5f}); break;
        case 63: passo(3.0f, 0.06f, -0.6f, {-2.6f, 6.5f, 23.0f}, {2.6f, 9.5f, 20.5f}, {-3.2f, 4.0f, -24.0f}, {3.2f, 6.5f, -26.0f}); break;
        case 64: passo(1.0f, -0.08f, -0.4f, {-2.6f, 0.0f, 19.0f}, {2.6f, 2.5f, 21.5f}, {-3.2f, 9.5f, -24.0f}, {3.2f, 11.5f, -21.0f}); break;
        case 65: passo(0.2f, -0.08f, 0.8f, {-2.6f, 0.0f, 8.5f}, {2.6f, 0.0f, 13.5f}, {-3.2f, 8.0f, -14.5f}, {3.2f, 7.0f, -10.5f}); break;
        case 66: passo(0.8f, -0.02f, 2.2f, {-2.6f, 0.4f, -1.0f}, {2.6f, 0.0f, 3.5f}, {-3.2f, 5.0f, -4.5f}, {3.2f, 3.5f, -1.5f}); break;
        case 67: q.su = -4.5f, q.china = 0.16f, q.arco = 1.0f, q.zampe = {{{-3.6f, 0, 11.5f}, {3.6f, 0, 9.5f}, {-4.0f, 0, -8.0f}, {4.0f, 0, -9.5f}}}, q.collo = {0, 3.2f, 8.4f}, q.muso = 0.05f, q.bocca = 0.6f, q.orecchie = 1.0f, q.coda = {0, 1.5f, -11.0f}; break;       // si raccoglie e ringhia
        case 68: q.su = 9.0f, q.china = 0.78f, q.arco = -0.6f, q.zampe = {{{-3.8f, 33.0f, 19.0f}, {3.8f, 29.0f, 21.0f}, {-3.6f, 3.0f, -16.5f}, {3.6f, 0.5f, -14.0f}}}, q.collo = {0, 6.0f, 6.6f}, q.muso = -0.06f, q.bocca = 1.0f, q.orecchie = 0.9f, q.coda = {0, -7.0f, -9.5f}; break;       // il salto
        case 69: q.su = 10.0f, q.china = 0.62f, q.arco = 0.5f, q.zampe = {{{-4.4f, 24.0f, 18.5f}, {4.4f, 27.0f, 17.0f}, {-3.6f, 5.0f, -15.0f}, {3.6f, 4.0f, -17.0f}}}, q.collo = {0, 4.2f, 8.2f}, q.muso = 0.22f, q.gira = 0.30f, q.bocca = 0.35f, q.orecchie = 1.0f, q.coda = {0, -3.0f, -11.0f}; break;       // morde e scuote
        case 70: q.su = -2.6f, q.china = -0.10f, q.arco = 2.2f, q.zampe = {{{-4.2f, 0, 5.5f}, {4.6f, 1.5f, 9.0f}, {-4.0f, 0, -9.0f}, {4.2f, 0, -12.5f}}}, q.collo = {1.2f, 2.2f, 8.0f}, q.muso = 0.40f, q.gira = 0.75f, q.bocca = 0.8f, q.orecchie = 1.0f, q.coda = {0, -10.5f, -2.5f}, q.sangue = 1; break;
        case 71: q.su = -7.5f, q.china = -0.34f, q.arco = 1.6f, q.zampe = {{{-4.0f, 0.5f, 15.0f}, {4.4f, 0.5f, 12.0f}, {-4.0f, 0, -12.0f}, {4.0f, 0, -9.0f}}}, q.collo = {0, 0.4f, 8.6f}, q.muso = 0.35f, q.bocca = 0.7f, q.orecchie = 0.8f, q.coda = {0, -3.5f, -10.0f}, q.sangue = 1; break;       // cedono le zampe davanti
        case 72: q.rolla = 0.80f, q.su = -2.0f, q.zampe = {{{-2.6f, 4.0f, 14.0f}, {1.0f, 6.0f, 11.0f}, {-2.8f, 3.5f, -17.0f}, {1.0f, 5.0f, -13.0f}}}, q.collo = {0, 3.2f, 8.4f}, q.muso = 0.20f, q.bocca = 0.6f, q.orecchie = 0.8f, q.coda = {0, -6.0f, -9.0f}, q.sangue = 1; break;
        case 73: q.rolla = PI / 2, q.zampe = {{{-3.2f, 3.0f, 14.5f}, {-1.0f, 5.5f, 11.0f}, {-3.4f, 2.5f, -17.5f}, {-1.4f, 5.0f, -14.0f}}}, q.collo = {-1.4f, 3.0f, 8.8f}, q.muso = 0.30f, q.bocca = 0.45f, q.orecchie = 0.7f, q.coda = {-1.8f, -6.0f, -10.0f}, q.sangue = 1; break;
        default: break;
    }
    return q;
}
// Granata a manico: testa di lamiera, manico di faggio, tappo a vite. Distesa lungo x.
static void granata(S& s, V c) {
    S q; q.p = s.p - c;
    q.u(q.cilx({-7.4f, 0, 0}, 4.0f, 3.5f, 0.5f), FELDGRAU), q.u(q.cilx({-11.5f, 0, 0}, 0.35f, 3.65f, 0.2f), FELDGRAU), q.u(q.cilx({-3.4f, 0, 0}, 0.35f, 3.65f, 0.2f), FELDGRAU), q.u(q.cilx({-2.6f, 0, 0}, 0.7f, 1.9f, 0.3f), ACCIAIO);
    q.u(q.asta({-2.6f, 0, 0}, {10.0f, 0, 0}, 1.30f, 1.15f), LEGNOX), q.u(q.cilx({10.2f, 0, 0}, 0.9f, 1.75f, 0.5f), LEGNOX), q.u(q.cilx({11.6f, 0, 0}, 0.8f, 1.65f, 0.2f) + 0.10f * std::cos(std::atan2(q.p.y, q.p.z) * 12.0f), ACCIAIO);
    q.u(q.cassa({-7.4f, 0, 3.55f}, {2.2f, 0.55f, 0.12f}, 0.1f), OSSO);
    if (q.d < s.d) s.d = q.d, s.m = q.m;
}
static void modello(int k, S& s) {
    const V p = s.p;
    switch (k) {
    case 3: {                                                                       // fusto verde
        s.u(s.cily({0, 16, 0}, 15.7f, 11.7f, 0.5f), VERDE);
        for (float y : {0.9f, 11.0f, 21.2f, 31.2f}) s.u(s.anello({0, y, 0}, 11.8f, y > 31 || y < 1 ? 0.75f : 0.95f), VERDE);
        for (float y : {6.0f, 16.0f, 26.0f}) s.u(s.anello({0, y, 0}, 11.55f, 0.4f), VERDE);
        s.via(s.cily({0, 33.0f, 0}, 2.4f, 10.9f, 0.1f));
        s.u(s.cily({5.0f, 30.9f, 3.0f}, 0.7f, 1.9f), FERRO), s.u(s.cily({-5.5f, 30.8f, -2.0f}, 0.5f, 1.1f), FERRO);
        break; }
    case 4: {                                                                       // tavola apparecchiata con due sedie
        tavola(s), sedia(s, -19.0f, -1), sedia(s, 19.0f, 1);
        break; }
    case 5: {                                                                       // piantana
        s.u(s.tornio({{0, 0}, {8.6f, 0}, {8.8f, 0.9f}, {4, 1.9f}, {1.7f, 3.0f}, {1.5f, 5}, {0, 5}}), ORO), s.u(s.cily({0, 19, 0}, 16.5f, 0.85f), ORO);
        for (float y : {6.5f, 20.0f, 33.0f}) s.u(s.tornio({{0, y - 1}, {1.2f, y - 1}, {1.9f, y}, {1.2f, y + 1}, {0, y + 1}}), ORO);
        static const std::vector<P2> paralume = dolce({{9.6f, 34.6f}, {10.9f, 34.6f}, {9.6f, 37.6f}, {6, 39.9f}, {1.6f, 41.0f}, {0, 41.0f}, {0, 40.0f}, {5.5f, 38.7f}, {8.6f, 36.8f}});
        s.u(s.tornio(paralume), VERDE), s.u(s.anello({0, 34.7f, 0}, 10.3f, 0.45f), ORO), s.u(s.palla({0, 41.6f, 0}, 0.9f), ORO);
        s.u(s.uovo({0, 36.6f, 0}, {5.4f, 2.4f, 5.4f}), LUCE);
        break; }
    case 6: {                                                                       // lampadario a dodici luci
        s.u(s.tornio({{0, 45.5f}, {0.7f, 46}, {2.3f, 48.2f}, {1.1f, 50}, {2.9f, 52.6f}, {1.3f, 55}, {1.0f, 58}, {2.0f, 59.5f}, {0.7f, 61}, {0, 61}}), ORO), s.u(s.anelloz({0, 62.3f, 0}, 1.3f, 0.45f), ORO);
        const float r = s.rho();
        for (int g = 0; g < 2; ++g) {
            const float n = g ? 4.0f : 8.0f, passo = 2 * PI / n, a = std::remainder(s.ang() - (g ? PI / 4 : PI / 8), passo), R = g ? 6.4f : 12.2f, y = g ? 57.0f : 52.6f;
            S q; q.p = {r * std::sin(a), p.y, r * std::cos(a)};
            q.u(std::min(q.asta({0, y - 1.5f, 1}, {0, y - 4.4f, R * 0.55f}, 0.55f), q.asta({0, y - 4.4f, R * 0.55f}, {0, y - 0.5f, R}, 0.55f)), ORO), q.u(q.tornio({{0, 0}, {1.0f, 0}, {1.9f, 1.1f}, {0, 1.1f}}, {0, y - 0.6f, R}), ORO);
            q.u(q.cily({0, y + 1.9f, R}, 1.5f, 0.62f), CERAMICA), q.u(q.uovo({0, y + 4.6f, R}, {0.62f, 1.35f, 0.62f}), LUCE), q.u(q.uovo({0, y - 3.2f, R}, {0.5f, 1.2f, 0.5f}), GEMMAB);
            if (q.d < s.d) s.d = q.d, s.m = q.m;
        }
        s.u(s.anello({0, 50.6f, 0}, 8.6f, 0.38f), ORO);
        break; }
    case 7: {                                                                       // scheletro appeso
        s.u(s.anelloz({0, 61.6f, 0}, 2.0f, 0.55f), FERRO); for (float x : {-3.4f, 3.4f}) s.u(s.asta({x * 0.4f, 60, 0}, {x, 56.6f, 0}, 0.4f), FERRO), s.u(s.anello({x, 55.6f, 0}, 1.2f, 0.65f), FERRO);
        s.osso({-3.6f, 54.5f, 0}, {-5.0f, 46.5f, 0.6f}, 0.62f), s.osso({3.6f, 54.5f, 0}, {5.0f, 46.5f, 0.6f}, 0.62f), s.osso({-5.0f, 46.0f, 0.6f}, {-3.6f, 38.5f, 0}, 0.75f), s.osso({5.0f, 46.0f, 0.6f}, {3.6f, 38.5f, 0}, 0.75f);
        for (float x : {-3.4f, 3.4f}) for (float e : {-0.7f, 0.0f, 0.7f}) s.u(s.asta({x + e * 0.6f, 56.8f, 0}, {x + e, 58.6f, 0.4f}, 0.32f), OSSO);
        s.teschio({-0.7f, 43.0f, 1.6f}, 1.02f, 0.25f, 0.35f), s.gabbia_toracica({0, 33.8f, 0}, 0.98f);
        { const float a = s.ang(), f = 0.7f * std::sin(a * 6 + p.y * 0.25f) + 0.5f * rumore(p * 0.5f), orlo = 9.0f + 3.0f * rumore({p.x * 0.7f, 0, p.z * 0.7f});
          float g = std::min(s.asta({-1.9f, 25.0f, 0}, {-2.3f, 11, 0.4f}, 3.3f, 2.7f), s.asta({1.9f, 25.0f, 0}, {2.3f, 11, -0.4f}, 3.3f, 2.7f)); s.u(std::max((g + f * 0.5f) * 0.8f, std::max(orlo - p.y, p.y - 26.6f)), FOGLIA); s.u(s.tornio({{3.4f, 25.4f}, {4.4f, 25.4f}, {4.4f, 27.0f}, {3.4f, 27.0f}}), CUOIO); }
        for (float x : {-2.3f, 2.3f}) s.osso({x, 11, 0}, {x * 0.9f, 4.2f, 0}, 0.7f), s.u(s.asta({x * 0.9f, 3.6f, 0}, {x, 0.6f, 2.2f}, 0.8f, 0.55f), OSSO);
        break; }
    case 8: {                                                                       // ciotola
        static const std::vector<P2> ciotola = dolce({{0, 0}, {4.0f, 0}, {4.4f, 0.8f}, {6.6f, 4.6f}, {6.9f, 5.2f}, {6.2f, 5.2f}, {4.6f, 2.6f}, {0, 2.2f}});
        s.u(s.tornio(ciotola), CERAMICA);
        for (int i = 0; i < 9; ++i) { const float a = 2.4f * static_cast<float>(i), r = 0.62f * static_cast<float>(i); s.u(s.uovo({std::sin(a) * r, 4.4f + (i < 4 ? 1.2f : 0.0f), std::cos(a) * r}, {1.7f, 1.2f, 1.5f}), CARNE); }
        break; }
    case 9: {                                                                       // colonna di pietra
        const float inc = 0.5f * cl(1.0f - std::min(std::abs(p.y - 18), std::min(std::abs(p.y - 32), std::abs(p.y - 46))) / 0.45f, 0, 1), sb = 0.9f * cl(rumore(p * 0.33f) - 0.72f, 0, 1) * 3;
        s.u((s.tornio({{0, 0}, {15.5f, 0}, {15.5f, 2.6f}, {14.6f, 3.6f}, {15.0f, 5.0f}, {13.4f, 6.4f}, {12.1f, 7.4f}, {11.6f, 30}, {11.2f, 55}, {12.4f, 56.4f}, {12.0f, 57.6f}, {15.2f, 60.8f}, {15.8f, 61.2f}, {15.8f, 64}, {0, 64}}) + inc + sb) * 0.85f, PIETRA);
        break; }
    case 10: {                                                                      // alberello in vaso
        s.u(s.tornio({{0, 0}, {6.6f, 0}, {8.4f, 8.4f}, {9.3f, 8.6f}, {9.3f, 11.2f}, {7.6f, 11.2f}, {7.2f, 9.8f}, {0, 9.8f}}), ORO), s.u(s.cily({0, 9.6f, 0}, 0.6f, 7.4f) + 0.3f * rumore(p), CUOIO);
        s.u((s.asta({0, 9, 0}, {0.8f, 21, 0.3f}, 1.9f, 1.4f) + 0.35f * std::sin(p.y * 1.4f)) * 0.8f, SCUROY), s.u(s.asta({0.8f, 20, 0}, {-5, 31, 2}, 1.1f, 0.6f), SCUROY), s.u(s.asta({0.8f, 20, 0}, {6, 32, -1}, 1.1f, 0.6f), SCUROY), s.u(s.asta({0.8f, 20, 0}, {0, 40, 0}, 1.1f, 0.6f), SCUROY);
        static const V c[] = {{0, 47, 0}, {-7, 42, 3}, {7, 43, 2}, {-10, 34, -1}, {10, 35, 1}, {-4, 34, 8}, {5, 35, 8}, {0, 39, 9}, {-5, 40, -8}, {6, 39, -8}, {0, 31, -5}, {-12, 38, 2}, {11, 40, -3}, {1, 42, 4}};
        float g = 1e6f; for (const V& e : c) g = std::min(g, s.palla(e, 4.9f));
        if (g < 4.0f) { const float n = rumore(p * 0.85f), n2 = rumore(p * 1.9f); g = (g + 3.0f * (n - 0.42f) + 1.5f * (n2 - 0.5f)) * 0.42f; }
        s.u(g, FOGLIA);
        break; }
    case 11: {                                                                      // scheletro a terra
        s.teschio({-16.5f, 3.4f, 2}, 0.92f, -0.8f, 0.5f);
        { S q; q.p = {p.z - 1.0f, -(p.x + 7.0f), p.y - 3.4f}; q.p = {q.p.x, q.p.y, q.p.z}; q.gabbia_toracica({0, 0, 0}, 0.86f); if (q.d < s.d) s.d = q.d, s.m = q.m; }
        s.u(s.uovo({3.4f, 2.4f, 0.6f}, {2.4f, 1.6f, 3.6f}), OSSO);
        s.osso({4.5f, 2.0f, 3.0f}, {11.5f, 3.6f, 5.0f}, 0.75f), s.osso({11.8f, 3.4f, 5.0f}, {18.5f, 1.2f, 3.4f}, 0.65f), s.osso({4.5f, 2.0f, -2.0f}, {12.5f, 1.4f, -4.2f}, 0.75f), s.osso({12.9f, 1.4f, -4.2f}, {19.6f, 1.2f, -2.4f}, 0.65f);
        s.osso({-11.5f, 2.6f, 5.0f}, {-6.0f, 1.0f, 8.0f}, 0.62f), s.osso({-5.6f, 1.0f, 8.0f}, {0.5f, 1.0f, 8.6f}, 0.52f), s.osso({-11.5f, 2.4f, -3.6f}, {-7.5f, 1.0f, -7.6f}, 0.62f);
        for (float e : {-1.0f, 0.0f, 1.0f}) s.u(s.asta({1.0f, 0.8f, 8.6f + e * 0.7f}, {3.2f, 0.5f, 8.8f + e * 1.2f}, 0.3f), OSSO), s.u(s.asta({19.4f, 1.0f, 3.4f + e * 0.6f}, {21.4f, 1.5f, 3.6f + e}, 0.35f), OSSO);
        break; }
    case 12: {                                                                      // lavabo
        static const std::vector<P2> piede = dolce({{0, 0}, {6.4f, 0}, {6.0f, 1.4f}, {3.4f, 3.2f}, {2.8f, 8}, {3.0f, 14}, {4.4f, 17.6f}, {0, 18}});
        s.u(s.tornio(piede), CERAMICA);
        static const std::vector<P2> vasca = dolce({{0, 17}, {4.6f, 17.4f}, {9.4f, 19.6f}, {11.6f, 22.6f}, {12.0f, 24.0f}, {10.8f, 24.2f}, {8.4f, 21.8f}, {0, 20.4f}});
        s.u(s.tornio(vasca), CERAMICA), s.u(s.cily({0, 21.3f, 0}, 0.3f, 7.2f), ACQUA);
        s.u(s.cassa({0, 24.0f, -10.0f}, {5.4f, 0.9f, 1.8f}, 0.5f), CERAMICA), s.u(s.asta({0, 24.6f, -9.6f}, {0, 27.4f, -9.0f}, 0.65f), ORO), s.u(s.asta({0, 27.4f, -9.0f}, {0, 26.4f, -4.6f}, 0.65f, 0.55f), ORO);
        for (float x : {-3.8f, 3.8f}) s.u(s.cily({x, 25.6f, -9.8f}, 1.0f, 0.55f), ORO), s.u(s.asta({x - 1.4f, 26.6f, -9.8f}, {x + 1.4f, 26.6f, -9.8f}, 0.5f), ORO);
        break; }
    case 13: {                                                                      // spighe secche in vaso blu
        giara(s, 0.56f);
        for (int i = 0; i < 9; ++i) {
            const float a = 2.4f * static_cast<float>(i), r = 1.1f + 0.72f * static_cast<float>(i), h = 54.0f - 2.0f * static_cast<float>(i) - 4.0f * caso(i, 1, 2); const V b{std::sin(a) * r, h, std::cos(a) * r}, f = b * 0.62f + V{0, 5.0f, 0};
            if (const float o = len(p - (b + f) * 0.5f) - len(b - f) * 0.5f; o > 7) { s.lontano(o - 4); s.u(s.asta({b.x * 0.2f, 16, b.z * 0.2f}, f, 0.35f), PAGLIA); continue; }
            s.u(s.asta({b.x * 0.2f, 16, b.z * 0.2f}, f, 0.35f), PAGLIA);
            s.u((s.asta(f, b, 2.6f, 0.7f) + 1.7f * (rumore({p.x * 1.4f, p.y * 0.9f, p.z * 1.4f}) - 0.45f) + 0.8f * std::sin(p.y * 2.4f + a) * 0.5f) * 0.5f, PAGLIA);
        }
        break; }
    case 14: { giara(s, 1.0f); s.u(s.anello({0, 24.6f, 0}, 8.75f, 0.42f), ORO), s.u(s.anello({0, 5.0f, 0}, 6.7f, 0.42f), ORO), s.u(s.anello({0, 29.8f, 0}, 5.2f, 0.5f), ORO); break; }
    case 15: {                                                                      // tavolo tondo su piede di pietra
        s.u(s.cily({0, 24.2f, 0}, 1.25f, 20.6f, 0.7f), LEGNOX), s.u(s.anello({0, 22.6f, 0}, 18.2f, 0.7f), LEGNOX);
        static const std::vector<P2> fusto = dolce({{0, 0}, {11.4f, 0}, {11.4f, 1.6f}, {8.6f, 2.8f}, {5.6f, 4.6f}, {4.7f, 8}, {4.7f, 17}, {6.4f, 20.4f}, {8.4f, 22.6f}, {0, 22.6f}});
        s.u(s.tornio(fusto), PIETRA);
        break; }
    case 16: {                                                                      // lampada da soffitto
        s.u(s.cily({0, 62, 0}, 2.6f, 0.7f), FERRO), s.u(s.tornio({{0, 58.6f}, {1.9f, 58.6f}, {1.5f, 60.4f}, {0, 60.4f}}), FERRO);
        static const std::vector<P2> cappello = dolce({{8.6f, 54.8f}, {9.4f, 54.8f}, {8.2f, 57.0f}, {4.6f, 58.8f}, {0, 59.4f}, {0, 58.4f}, {4.2f, 57.8f}, {7.4f, 56.3f}});
        s.u(s.tornio(cappello), VERDE), s.u(s.anello({0, 54.9f, 0}, 9.0f, 0.4f), FERRO), s.u(s.uovo({0, 55.6f, 0}, {4.0f, 2.4f, 4.0f}), LUCE);
        break; }
    case 17: {                                                                      // rastrelliera di pentole
        s.u(s.cassa({0, 57, 0}, {30, 1.6f, 1.3f}, 0.5f), LEGNOX); for (float x : {-25.0f, 25.0f}) s.u(s.anelloz({x, 60.4f, 0}, 1.4f, 0.5f), FERRO), s.u(s.anelloz({x, 62.8f, 0.0f}, 1.2f, 0.45f), FERRO);
        const float xs[] = {-22, -12, -1.5f, 9, 20.5f};
        for (float x : xs) s.u(s.asta({x, 55.6f, 0.8f}, {x, 53.0f, 0.8f}, 0.42f), ORO);
        s.u(s.asta({-22, 53, 0.8f}, {-22, 50, 0.8f}, 0.6f), FERRO), s.u(s.uovo({-22, 47.2f, 1.2f}, {3.1f, 3.1f, 1.8f}), ACCIAIO);
        s.u(s.asta({-12, 53, 0.8f}, {-12, 49, 0.8f}, 0.75f), FERRO), s.u(s.cilz({-12, 43.5f, 1.2f}, 1.4f, 5.6f, 0.5f), ACCIAIO), s.u(s.anelloz({-12, 43.5f, 2.6f}, 5.2f, 0.45f), ACCIAIO);
        s.u(s.asta({-1.5f, 53, 0.8f}, {-1.5f, 46, 0.8f}, 0.6f), LEGNOY), s.u(s.uovo({-1.5f, 43.8f, 0.9f}, {1.9f, 2.6f, 0.9f}), LEGNOY);
        s.u(s.asta({9, 53, 0.8f}, {9, 50, 0.8f}, 0.7f), FERRO), s.u(s.cassa({9, 45.6f, 1.6f}, {3.3f, 4.4f, 2.4f}, 0.9f), ACCIAIO), s.u(s.cassa({9, 49.6f, 1.6f}, {3.7f, 0.5f, 2.8f}, 0.3f), ACCIAIO);
        s.u(s.asta({20.5f, 53, 0.8f}, {20.5f, 46.6f, 0.8f}, 0.85f), FERRO), s.u(s.cilz({20.5f, 40.6f, 1.2f}, 1.7f, 5.9f, 0.6f), FERRO), s.u(s.anelloz({20.5f, 40.6f, 2.8f}, 5.5f, 0.5f), ACCIAIO);
        break; }
    case 18: {                                                                      // armatura con scudo e alabarda
        for (float x : {-4.3f, 4.3f}) {
            s.u(s.uovo({x, 1.7f, 2.2f}, {2.7f, 1.9f, 4.8f}), TURCHESE), s.u(s.asta({x, 3.5f, 0}, {x, 14.5f, 0}, 2.5f, 3.0f), TURCHESE), s.u(s.uovo({x, 16.4f, 1.0f}, {3.0f, 2.6f, 3.1f}), TURCHESE), s.u(s.asta({x, 18.5f, 0}, {x * 0.85f, 28, 0}, 3.1f, 3.9f), TURCHESE), s.u(s.anello({x, 5.0f, 0}, 2.7f, 0.5f), ORO), s.u(s.anello({x, 13.6f, 0}, 2.9f, 0.5f), TURCHESE);
        }
        for (int i = 0; i < 3; ++i) s.u(s.tornio({{0, 0}, {8.6f - static_cast<float>(i) * 0.5f, 0}, {7.4f - static_cast<float>(i) * 0.5f, 2.6f}, {0, 2.6f}}, {0, 25.4f + 2.2f * static_cast<float>(i), 0}), TURCHESE);
        s.u(s.uovo({0, 39, 0.6f}, {8.0f, 8.8f, 6.0f}), TURCHESE), s.u(s.cassa({0, 39, 6.2f}, {0.35f, 7.0f, 0.7f}, 0.2f), ORO), s.u(s.tornio({{5.6f, 31.0f}, {7.4f, 31.0f}, {7.4f, 32.6f}, {5.6f, 32.6f}}), ORO);
        for (float x : {-9.4f, 9.4f}) { for (int i = 0; i < 3; ++i) s.u(s.uovo({x * (1.0f + 0.05f * static_cast<float>(i)), 45.4f - 2.0f * static_cast<float>(i), 0}, {4.4f - 0.4f * static_cast<float>(i), 2.5f, 4.4f}), TURCHESE); }
        s.u(s.asta({-10.4f, 41, 0}, {-12.0f, 33, 2}, 2.3f, 2.2f), TURCHESE), s.u(s.asta({-12.0f, 33, 2}, {-9.0f, 30, 7}, 2.2f, 2.0f), TURCHESE), s.u(s.asta({10.4f, 41, 0}, {12.4f, 34.0f, 1.0f}, 2.3f, 2.2f), TURCHESE), s.u(s.asta({12.4f, 34.0f, 1.0f}, {13.4f, 31.5f, 5.0f}, 2.2f, 2.0f), TURCHESE), s.u(s.uovo({13.6f, 31.6f, 6.0f}, {2.4f, 2.2f, 2.2f}), TURCHESE);
        s.u(s.tornio({{0, 46}, {3.8f, 46}, {4.6f, 48}, {3.6f, 49.4f}, {0, 49.4f}}), TURCHESE), s.u(s.uovo({0, 54.0f, 0}, {5.0f, 6.0f, 5.4f}), TURCHESE), s.u(s.cassa({0, 58.6f, -0.6f}, {0.5f, 2.4f, 5.0f}, 0.4f), ORO);
        s.via(s.cassa({0, 54.6f, 5.0f}, {3.7f, 0.42f, 2.0f}, 0.1f)); for (float x : {-2.4f, -1.2f, 0.0f, 1.2f, 2.4f}) s.via(s.cassa({x, 51.6f, 5.2f}, {0.22f, 1.3f, 1.6f}, 0.05f));
        s.u(s.anello({0, 56.4f, 0}, 5.0f, 0.4f), ORO);
        s.u(s.asta({-0.2f, 60.4f, -1.5f}, {-1.0f, 62.6f, -5.0f}, 1.5f, 1.2f) + 0.5f * rumore(p * 1.2f), ROSSO), s.u(s.asta({-1.0f, 62.6f, -5.0f}, {-1.4f, 57.0f, -8.4f}, 1.3f, 0.5f) + 0.5f * rumore(p * 1.2f), ROSSO);
        { const V q{p.x + 6.8f, p.y - 34.6f, p.z - 9.4f + 0.055f * (p.x + 6.8f) * (p.x + 6.8f)}; const float w = q.y > 0 ? 6.4f : 6.4f * std::sqrt(std::max(0.0f, 1.0f - q.y * q.y / 132.0f)), g = std::max(std::max(std::abs(q.x) - w, q.y - 8.6f), -11.6f - q.y), sp = std::abs(q.z) - 0.55f;
          s.u(std::max(g, sp) * 0.7f, ACCIAIO), s.u(std::max(g + 1.35f, std::abs(q.z) - 0.8f) * 0.7f, ROSSO), s.u(std::max(std::max(g + 1.3f, std::abs(std::abs(q.x) + 0.0f) - 0.55f), std::abs(q.z) - 1.0f) * 0.7f, ORO), s.u(std::max(std::max(g + 1.3f, std::abs(q.y - 1.0f) - 0.55f), std::abs(q.z) - 1.0f) * 0.7f, ORO), s.u(s.palla({-6.8f, 35.6f, 9.9f}, 1.3f), ORO); }
        s.u(s.asta({14.0f, 0.5f, 6}, {14.0f, 60, 6}, 0.85f), LEGNOY), s.u(s.asta({14, 59, 6}, {14, 64, 6}, 1.0f, 0.1f), ACCIAIO), s.u(s.cily({14, 47.4f, 6}, 1.0f, 1.4f), ORO);
        { const float x = p.x - 14.0f, y = p.y - 53.4f, lama = std::max(std::max(std::hypot(x - 1.0f, y) - 7.4f, 4.6f - std::hypot(x - 9.4f, y)), std::max(-x + 0.3f, std::abs(y) - 6.4f)); s.u(std::max(lama, std::abs(p.z - 6.0f) - 0.5f + 0.03f * std::max(0.0f, x)) * 0.7f, ACCIAIO), s.u(s.asta({13.5f, 54.4f, 6}, {8.8f, 53.0f, 6}, 1.2f, 0.15f), ACCIAIO); }
        break; }
    case 19: gabbia(s); break;
    case 20: {
        gabbia(s), s.teschio({1.2f, 38.6f, 1}, 0.86f, -0.4f, 0.5f), s.gabbia_toracica({0.4f, 29.6f, -1}, 0.8f), s.u(s.uovo({0.4f, 21.6f, -0.6f}, {3.0f, 1.7f, 2.0f}), OSSO);
        s.osso({-1.6f, 21.6f, 1}, {-5.4f, 21.0f, 9.6f}, 0.75f), s.osso({2.4f, 21.6f, 1}, {4.6f, 21.0f, 9.8f}, 0.75f), s.osso({-5.4f, 20.0f, 11.6f}, {-7.4f, 10.4f, 12.0f}, 0.65f), s.osso({4.6f, 20.0f, 11.8f}, {4.2f, 10.0f, 12.4f}, 0.65f), s.u(s.asta({-7.4f, 9.8f, 12}, {-8.6f, 8.4f, 14}, 0.8f, 0.5f), OSSO), s.u(s.asta({4.2f, 9.4f, 12.4f}, {3.8f, 8.0f, 14.6f}, 0.8f, 0.5f), OSSO);
        s.osso({-3.0f, 33, -1}, {-8.6f, 28.6f, 3}, 0.6f), s.osso({3.8f, 33, -1}, {9.0f, 36.0f, 4}, 0.6f);
        break; }
    case 21: case 36: {                                                             // mucchio di ossa; resti nel sangue
        const bool resti = k == 36; const int n = resti ? 9 : 46;
        for (int i = 0; i < n; ++i) {
            const float a = 2.399f * static_cast<float>(i), t = std::sqrt((static_cast<float>(i) + 0.5f) / static_cast<float>(n)), X = (resti ? 22.0f : 25.0f) * t * std::sin(a), Z = (resti ? 7.0f : 10.0f) * t * std::cos(a), y = resti ? 1.0f : 1.0f + 9.0f * (1 - t) * (0.5f + 0.5f * caso(i, 2, 5));
            const float g = 6.28f * caso(i, 7, 1), l = 2.0f + 3.0f * caso(i, 3, 9), e = 0.5f * (caso(i, 5, 5) - 0.3f); if (std::abs(p.x - X) > l + 4) { s.lontano(std::abs(p.x - X) - l - 2); continue; }
            const V v{std::cos(g) * l, e * l, std::sin(g) * l}, c{X, y + 0.4f, Z}; if (i % 5 != 2) s.osso(c - v, c + v, 0.6f + 0.25f * caso(i, 8, 8));
        }
        if (resti) { s.teschio({-10, 4.0f, 2}, 1.05f, 0.5f, 0.1f), s.u(s.uovo({0, 0, 0}, {28, 1.0f, 9}) + 1.1f * rumore({p.x * 0.35f, 0, p.z * 0.35f}), SANGUE); }
        else { static const V c[] = {{0, 9.2f, 3}, {-8, 6.4f, 6}, {9, 6.8f, 5}, {-16, 4.0f, 3}, {17, 3.8f, 4}, {3, 4.2f, 10}, {-5, 3.6f, 10.5f}}; int i = 0; for (const V& e : c) s.teschio(e, 0.92f, 1.5f * (caso(i, 4, 4) - 0.5f), 0.25f), ++i; }
        break; }
    case 22: chiave(s, ORO); break;
    case 23: chiave(s, ACCIAIO); break;
    case 24: {                                                                      // branda
        for (float x : {-19.0f, 19.0f}) { for (float z : {-9.0f, 9.0f}) s.u(s.asta({x, 0.8f, z}, {x, x < 0 ? 21.0f : 16.0f, z}, 0.85f), FERRO), s.u(s.palla({x, x < 0 ? 21.6f : 16.6f, z}, 1.2f), FERRO); const float h = x < 0 ? 20.0f : 15.0f; s.u(s.asta({x, h, -9}, {x, h, 9}, 0.7f), FERRO); for (float z : {-4.5f, 0.0f, 4.5f}) s.u(s.asta({x, 9, z}, {x, h, z}, 0.45f), FERRO); }
        s.u(s.cassa({0, 9.4f, 0}, {19, 0.8f, 9.3f}), FERRO), s.u(s.cassa({0, 12.4f, 0}, {18.4f, 2.4f, 8.9f}, 1.5f) + 0.25f * rumore(p * 0.4f), CERAMICA);
        s.u((s.cassa({4.6f, 12.8f, 0}, {13.9f, 2.9f, 9.6f}, 1.4f) + 0.7f * (rumore(p * 0.28f) - 0.3f)) * 0.85f, STOFFA), s.u(s.cassa({-9.2f, 13.6f, 0}, {1.7f, 2.6f, 9.7f}, 1.0f), CERAMICA), s.u(s.uovo({-14.0f, 15.6f, 0}, {4.2f, 2.0f, 7.4f}) + 0.3f * rumore(p * 0.5f), CERAMICA);
        break; }
    case 25: { const float c = 0.35f * std::cos(s.ang() * 16); s.u((s.tornio({{0, 0}, {6.0f, 0}, {8.6f, 9.4f}, {9.9f, 9.8f}, {9.9f, 13}, {8.2f, 13}, {7.4f, 10}, {5.0f, 2}, {0, 2}}) - (p.y < 9 ? c : 0)) * 0.85f, COTTO); break; }
    case 26: {                                                                      // piatto con arrosto
        s.u(s.tornio({{0, 0}, {7.5f, 0}, {12.6f, 1.9f}, {13.2f, 2.5f}, {8.4f, 1.6f}, {0, 1.4f}}), CERAMICA), s.u(s.anello({0, 2.3f, 0}, 12.8f, 0.28f), ORO);
        s.u((s.uovo({-2, 4.6f, 0}, {5.4f, 3.5f, 4.2f}) + 0.4f * rumore(p * 0.7f)) * 0.9f, CARNE), s.u(s.uovo({2.6f, 4.0f, 3.0f}, {3.0f, 2.0f, 1.9f}), CARNE), s.u(s.asta({4.6f, 4.6f, 3.6f}, {8.0f, 6.0f, 4.4f}, 0.55f), OSSO), s.u(s.palla({8.3f, 6.2f, 4.5f}, 0.95f), OSSO), s.u(s.uovo({2.6f, 4.0f, -3.0f}, {3.0f, 2.0f, 1.9f}), CARNE);
        for (int i = 0; i < 7; ++i) { const float a = 0.5f + 0.36f * static_cast<float>(i); s.u(s.palla({std::cos(a) * 8.6f, 2.6f, std::sin(a) * 6.6f - 1.0f}, 1.15f), i % 3 == 1 ? COTTO : FOGLIA); }
        break; }
    case 27: {                                                                      // cassetta di pronto soccorso, croce verde
        s.u(s.cassa({0, 3.6f, 0}, {13.0f, 3.6f, 8.6f}, 0.8f), CERAMICA), s.u(s.cassa({0, 8.4f, 0}, {13.0f, 1.7f, 8.6f}, 0.8f), CERAMICA), s.u(s.cassa({0, 6.9f, 0}, {13.2f, 0.35f, 8.8f}, 0.1f), FERRO);
        s.u(std::min(s.cassa({0, 10.1f, 0}, {4.6f, 0.25f, 1.5f}, 0.05f), s.cassa({0, 10.1f, 0}, {1.5f, 0.25f, 4.6f}, 0.05f)), VERDE), s.u(std::min(s.cassa({0, 4.0f, 8.6f}, {2.5f, 0.8f, 0.25f}, 0.05f), s.cassa({0, 4.0f, 8.6f}, {0.8f, 2.5f, 0.25f}, 0.05f)), VERDE);
        for (float x : {-8.5f, 8.5f}) s.u(s.cassa({x, 7.0f, 8.8f}, {1.1f, 1.5f, 0.5f}, 0.2f), ACCIAIO); s.u(std::max(s.anelloz({0, 6.4f, 9.6f}, 0.1f, 0.4f), -99.0f), ACCIAIO);
        break; }
    case 28: {                                                                      // caricatore
        S q; const float a = 0.22f, c = std::cos(a), z = std::sin(a); q.p = {p.x * c + p.y * z, -p.x * z + p.y * c, p.z};
        q.u(q.cassa({0, 5.0f, 0}, {2.5f, 5.0f, 1.5f}, 0.3f), FERRO), q.u(q.cassa({0, 0.5f, 0}, {2.9f, 0.6f, 1.8f}, 0.2f), ACCIAIO); for (float y : {3.0f, 5.0f, 7.0f}) q.u(q.cassa({0, y, 1.45f}, {1.9f, 0.3f, 0.25f}, 0.1f), ACCIAIO);
        q.u(q.cassa({0, 9.6f, 0}, {2.7f, 0.6f, 1.7f}, 0.2f), ACCIAIO), q.u(q.cilx({-0.4f, 10.7f, 0}, 1.9f, 0.85f), OTTONE), q.u(q.asta({1.5f, 10.7f, 0}, {2.8f, 10.7f, 0}, 0.75f, 0.3f), RAME);
        if (q.d < s.d) s.d = q.d, s.m = q.m;
        break; }
    case 29: mitra(s, 14.0f); break;
    case 30: {                                                                      // mitragliatrice a canne rotanti
        const float a = std::atan2(p.z, p.y - 13.0f), r = std::hypot(p.y - 13.0f, p.z), b = std::remainder(a, PI / 3); S q; q.p = {p.x, r * std::cos(b), r * std::sin(b)};
        s.u(q.cilx({-14, 2.6f, 0}, 12.0f, 0.95f, 0.1f), FERRO); for (float x : {-24.5f, -16.0f, -8.0f}) s.u(s.cilx({x, 13, 0}, 0.7f, 4.0f), ACCIAIO); s.u(s.cilx({-14, 13, 0}, 12, 1.0f), ACCIAIO);
        s.u(s.cilx({4, 13, 0}, 7.0f, 4.7f, 0.8f), TURCHESE), s.u(s.cilx({16, 13, 0}, 5.4f, 4.0f, 1.0f), TURCHESE), s.u(s.cilx({22.6f, 13, 0}, 1.4f, 3.2f, 0.6f), FERRO); for (float x : {-2.4f, 10.4f, 20.4f}) s.u(s.cilx({x, 13, 0}, 0.6f, 5.0f, 0.2f), ACCIAIO);
        s.u(s.cassa({7, 18.6f, 0}, {5.6f, 0.8f, 2.0f}, 0.3f), OTTONE); for (int i = 0; i < 6; ++i) s.u(s.cilz({2.4f + 1.8f * static_cast<float>(i), 19.4f, 0}, 2.6f, 0.75f), OTTONE);
        s.u(s.cassa({-1, 6.4f, 0}, {4.4f, 3.4f, 2.4f}, 0.5f), FERRO), s.u(s.asta({15, 9, 0}, {17.6f, 3.6f, 0}, 1.7f, 1.8f), CUOIO), s.u(s.anelloz({12.6f, 7.4f, 0}, 1.9f, 0.45f), FERRO);
        break; }
    case 31: {                                                                      // croce d'oro
        for (const V& e : {V{0, 14.4f, 0}, V{-4.6f, 11.4f, 0}, V{4.6f, 11.4f, 0}}) s.u(std::min(std::min(s.palla(e, 1.05f), s.palla(e + V{0, 1.2f, 0}, 0.8f)), std::min(s.palla(e + V{-1.1f, 0, 0}, 0.8f), s.palla(e + V{1.1f, 0, 0}, 0.8f))), ORO);
        s.u(s.cassa({0, 8.2f, 0}, {0.95f, 6.4f, 0.7f}), ORO), s.u(s.cassa({0, 11.4f, 0}, {4.4f, 0.95f, 0.7f}), ORO), s.u(s.tornio({{0, 0}, {3.0f, 0}, {2.6f, 1.0f}, {0.9f, 2.0f}, {0, 2}}), ORO);
        s.u(s.uovo({0, 11.4f, 0.8f}, {1.1f, 1.1f, 0.6f}), GEMMAR), s.u(s.uovo({-4.4f, 11.4f, 0.8f}, {0.6f, 0.6f, 0.4f}), GEMMAB), s.u(s.uovo({4.4f, 11.4f, 0.8f}, {0.6f, 0.6f, 0.4f}), GEMMAB), s.u(s.uovo({0, 6.0f, 0.75f}, {0.55f, 0.9f, 0.4f}), GEMMAB);
        break; }
    case 32: {                                                                      // calice
        static const std::vector<P2> coppa = dolce({{0, 0}, {4.2f, 0}, {4.4f, 0.7f}, {2.2f, 1.9f}, {0.9f, 3.0f}, {0.9f, 4.0f}, {1.8f, 4.9f}, {0.9f, 5.8f}, {1.3f, 6.6f}, {4.2f, 8.2f}, {5.3f, 10.6f}, {5.7f, 14.4f}, {5.0f, 14.4f}, {4.6f, 11.0f}, {0, 9.0f}});
        s.u(s.tornio(coppa), ORO), s.u(s.cily({0, 12.8f, 0}, 0.4f, 4.7f), SANGUE);
        for (int i = 0; i < 8; ++i) { const float a = PI / 4 * static_cast<float>(i); s.u(s.palla({std::sin(a) * 5.2f, 10.8f, std::cos(a) * 5.2f}, 0.75f), i % 2 ? GEMMAR : GEMMAB); } s.u(s.anello({0, 14.3f, 0}, 5.4f, 0.4f), ORO), s.u(s.anello({0, 9.3f, 0}, 4.75f, 0.25f), ORO);
        break; }
    case 33: {                                                                      // scrigno aperto
        s.u(s.cassa({0, 3.6f, 0}, {7.8f, 3.6f, 5.0f}), ROSSO); for (float x : {-7.4f, 0.0f, 7.4f}) s.u(s.cassa({x, 3.6f, 0}, {0.75f, 3.8f, 5.3f}, 0.15f), ORO); s.u(s.cassa({0, 0.6f, 0}, {8.1f, 0.6f, 5.3f}, 0.15f), ORO), s.u(s.cassa({0, 6.9f, 0}, {8.1f, 0.6f, 5.3f}, 0.15f), ORO);
        s.via(s.cassa({0, 8.0f, 0}, {6.9f, 2.4f, 4.2f}, 0.1f)); { const V q{p.x, p.y - 9.6f, p.z + 5.8f}; s.u(std::max(std::max(std::hypot(q.y, q.z * 1.3f) - 4.6f, std::abs(q.x) - 7.8f), q.z - 1.2f) * 0.75f, ROSSO); for (float x : {-7.4f, 0.0f, 7.4f}) s.u(std::max(std::max(std::hypot(q.y, q.z * 1.3f) - 4.9f, std::abs(q.x - x) - 0.75f), q.z - 1.4f) * 0.75f, ORO); }
        for (int i = 0; i < 22; ++i) { const float X = 12.4f * (caso(i, 1, 1) - 0.5f), Z = 7.2f * (caso(i, 2, 2) - 0.5f); s.u(i % 4 == 1 ? s.palla({X, 7.4f + caso(i, 3, 3), Z}, 1.0f) : s.uovo({X, 6.9f + 1.3f * caso(i, 3, 3), Z}, {1.4f, 0.5f, 1.4f}), i % 4 == 1 ? (i % 3 == 0 ? GEMMAR : i % 3 == 1 ? GEMMAB : GEMMAV) : ORO); }
        s.u(s.cassa({0, 5.4f, 5.4f}, {1.2f, 1.5f, 0.5f}), ORO), s.u(s.uovo({9.6f, 0.6f, 4.0f}, {1.5f, 0.6f, 1.5f}), ORO), s.u(s.uovo({-10.6f, 0.6f, 3.0f}, {1.5f, 0.6f, 1.5f}), ORO), s.u(s.palla({11.8f, 0.9f, 1.0f}, 0.9f), GEMMAV);
        break; }
    case 34: {                                                                      // corona
        s.u(s.tornio({{7.0f, 0}, {8.0f, 0}, {8.3f, 1.5f}, {8.0f, 3.2f}, {7.0f, 3.2f}}), ORO), s.u(s.anello({0, 0.4f, 0}, 7.8f, 0.6f), ORO), s.u(s.anello({0, 3.2f, 0}, 7.8f, 0.5f), ORO);
        const float r = s.rho(), a = std::remainder(s.ang(), PI / 4); S q; q.p = {r * std::sin(a), p.y, r * std::cos(a)};
        s.u(q.uovo({0, 1.8f, 8.1f}, {0.8f, 0.8f, 0.5f}), std::fmod(std::round(s.ang() / (PI / 4)) + 8, 2.0f) > 0.5f ? GEMMAB : GEMMAR);
        s.u(std::min(q.asta({0, 3, 7.8f}, {0, 9.4f, 8.8f}, 1.1f, 0.6f), q.asta({0, 9.4f, 8.8f}, {0, 13.0f, 0.6f}, 0.6f, 0.7f)), ORO), s.u(q.palla({0, 9.8f, 9.0f}, 1.1f), ORO);
        s.u(s.uovo({0, 5.0f, 0}, {7.7f, 6.4f, 7.7f}) + 0.5f * std::cos(s.ang() * 8), ROSSO), s.u(s.palla({0, 13.6f, 0}, 1.3f), ORO), s.u(std::min(s.cassa({0, 16.0f, 0}, {0.45f, 1.8f, 0.4f}, 0.1f), s.cassa({0, 16.2f, 0}, {1.3f, 0.45f, 0.4f}, 0.1f)), ORO);
        break; }
    case 35: {                                                                      // vita in piu': medaglione col volto dell'eroe
        s.u(s.cilz({0, 17, 0}, 0.9f, 10.2f, 0.5f), BLU), s.u(s.anelloz({0, 17, 0.4f}, 10.0f, 0.75f), ORO);
        s.u(s.uovo({0, 18.0f, 1.2f}, {5.3f, 5.6f, 2.6f}), PELLE), s.u(s.cassa({0, 13.6f, 1.6f}, {3.9f, 3.0f, 1.7f}, 1.5f), PELLE), s.u(s.cassa({0, 9.4f, 0.8f}, {2.6f, 1.8f, 0.8f}, 0.6f), PELLE), s.u(s.asta({0, 17.6f, 3.5f}, {0, 15.3f, 4.2f}, 0.5f, 0.75f), PELLE);
        for (float x : {-5.4f, 5.4f}) s.u(s.uovo({x, 16.6f, 1.0f}, {0.8f, 1.6f, 0.9f}), PELLE);
        s.u(std::max(s.uovo({0, 19.4f, 1.0f}, {6.0f, 5.6f, 3.1f}), 20.2f + 0.5f * std::sin(s.p.x * 1.3f) - 0.16f * s.p.x * s.p.x * (std::abs(s.p.x) > 3.6f ? 1.0f : 0.0f) * 0.9f - s.p.y), CAPELLI), s.u(s.asta({-3.6f, 21.4f, 3.0f}, {1.8f, 20.4f, 3.7f}, 0.9f, 0.5f), CAPELLI);
        for (float x : {-2.1f, 2.1f}) s.u(s.uovo({x, 17.6f, 3.45f}, {1.15f, 0.6f, 0.4f}), CERAMICA), s.u(s.palla({x, 17.6f, 3.75f}, 0.5f), BLU), s.u(s.asta({x * 0.5f, 18.7f, 3.75f}, {x * 1.6f, 19.1f, 3.3f}, 0.34f), CAPELLI);
        s.u(s.cassa({0.2f, 13.3f, 3.3f}, {1.7f, 0.2f, 0.4f}, 0.1f), CUOIO);
        break; }
    case 37: {                                                                      // botte
        const float a = std::remainder(s.ang(), PI / 9), g = 0.45f * cl(1.0f - std::abs(std::abs(a) - PI / 18) * 15.0f / 0.35f, 0, 1);
        s.u((s.tornio({{0, 0}, {12.6f, 0}, {14.6f, 6}, {15.5f, 15.5f}, {14.6f, 25}, {12.6f, 31}, {11.6f, 31}, {11.8f, 29.4f}, {0, 29.4f}}) + g) * 0.85f, LEGNOY);
        s.u(s.tornio({{12.9f, 2.4f}, {14.0f, 2.4f}, {14.8f, 5.2f}, {13.5f, 5.2f}}), FERRO), s.u(s.tornio({{14.4f, 10.0f}, {15.75f, 10.0f}, {15.95f, 12.8f}, {14.6f, 12.8f}}), FERRO), s.u(s.tornio({{14.6f, 18.4f}, {15.95f, 18.4f}, {15.75f, 21.2f}, {14.4f, 21.2f}}), FERRO), s.u(s.tornio({{13.5f, 26.0f}, {14.8f, 26.0f}, {14.0f, 28.8f}, {12.9f, 28.8f}}), FERRO);
        break; }
    case 38: pozzo(s, true); break;
    case 39: pozzo(s, false); break;
    case 41: {                                                                      // stendardo: solo stoffa rossa con banda chiara, nessun simbolo
        s.u(s.tornio({{0, 0}, {8.0f, 0}, {7.6f, 1.0f}, {3.0f, 2.4f}, {1.4f, 4}, {0, 4}}), ORO), s.u(s.cily({0, 30, 0}, 28, 0.9f), LEGNOY), s.u(s.tornio({{0, 57}, {1.7f, 57.6f}, {0.8f, 58.8f}, {2.0f, 60.4f}, {0.2f, 64}, {0, 64}}), ORO);
        const float t = cl((54.0f - p.y) / 46.0f, 0, 1), a = std::atan2(p.x - 0.6f, p.z), R = 1.0f + 5.4f * std::sqrt(t) * (1.0f - 0.35f * t), f = 0.30f * std::sin(a * 5 + p.y * 0.07f) + 0.12f * std::sin(a * 11 + p.y * 0.2f), g = std::hypot(p.x - 0.6f - 1.2f * t, p.z * 1.4f) - R * (1.0f + f), y = p.y - 1.6f * std::sin(a * 2.0f) + p.x * 0.55f;
        s.u(std::max(g * 0.55f, std::max(p.y - 53.6f, 9.0f + 2.4f * std::sin(a * 2) - p.y)), std::abs(y - 31.0f) < 4.0f ? CERAMICA : ROSSO), s.u(s.anello({0, 53.0f, 0}, 1.6f, 0.6f), ORO);
        break; }
    case 43: {                                                                      // macerie
        for (int i = 0; i < 26; ++i) {
            const float a = 2.399f * static_cast<float>(i), t = std::sqrt((static_cast<float>(i) + 0.5f) / 26.0f), X = 25 * t * std::sin(a), Z = 9 * t * std::cos(a), r = 1.5f + 3.2f * caso(i, 1, 6) * (1.15f - t); if (std::abs(p.x - X) > 11) { s.lontano(std::abs(p.x - X) - 9); continue; }
            const float g = 6.28f * caso(i, 6, 2), c = std::cos(g), z = std::sin(g); S q; const V o{p.x - X, p.y - r * 0.55f, p.z - Z}; q.p = {o.x * c - o.z * z, o.y + 0.25f * o.x, o.x * z + o.z * c};
            s.u((q.cassa({0, 0, 0}, {r * 1.25f, r * 0.7f, r}, 0.35f) + 0.5f * rumore(p * 0.8f)) * 0.8f, i % 6 == 4 ? LEGNOX : i % 3 == 1 ? COTTO : PIETRA);
        }
        s.osso({-9, 1.8f, 8}, {-3, 2.6f, 9}, 0.6f);
        break; }
    case 47: {                                                                      // stufa di ghisa
        s.u(s.tornio({{0, 4.6f}, {10.2f, 4.6f}, {11.0f, 6}, {10.6f, 8}, {10.4f, 22}, {11.8f, 24}, {11.8f, 26.0f}, {9.4f, 27.4f}, {4.8f, 28.8f}, {0, 28.8f}}), FERRO);
        for (int i = 0; i < 4; ++i) { const float a = PI / 4 + PI / 2 * static_cast<float>(i); s.u(s.asta({std::sin(a) * 8, 5.4f, std::cos(a) * 8}, {std::sin(a) * 10.4f, 0.8f, std::cos(a) * 10.4f}, 1.3f, 1.0f), FERRO); }
        s.u(s.cassa({0, 15.2f, 9.6f}, {6.6f, 5.2f, 1.9f}, 0.5f), FERRO), s.via(s.cassa({0, 15.6f, 12.0f}, {5.0f, 3.4f, 3.2f}, 0.2f)), s.u(s.cassa({0, 14.6f, 8.6f}, {5.0f, 2.6f, 0.6f}) + 0.7f * rumore(p * 0.9f), BRACE); for (float x : {-3.75f, -1.25f, 1.25f, 3.75f}) s.u(s.asta({x, 12.0f, 11.3f}, {x, 19.2f, 11.3f}, 0.5f), FERRO);
        s.u(s.asta({7.4f, 15.6f, 11.0f}, {7.4f, 13.4f, 11.8f}, 0.6f), ORO); for (float y : {6.2f, 24.6f}) s.u(s.anello({0, y, 0}, 11.2f, 0.55f), ACCIAIO);
        s.u(s.cily({0, 42, 0}, 14.0f, 4.1f), FERRO); for (float y : {30.0f, 37.0f, 44.0f, 51.0f}) s.u(s.anello({0, y, 0}, 4.2f, 0.6f), FERRO); s.u(s.uovo({0, 59.0f, 0}, {5.9f, 4.6f, 5.9f}), FERRO), s.u(s.anello({0, 57.0f, 0}, 5.6f, 0.5f), ACCIAIO);
        break; }
    case 48: {                                                                      // rastrelliera di lance
        for (float x : {-25.0f, 25.0f}) s.u(s.cassa({x, 11.0f, 0}, {1.3f, 11.0f, 3.4f}, 0.3f), SCUROY), s.u(s.cassa({x, 0.9f, 0}, {1.8f, 0.9f, 6.0f}, 0.3f), SCUROX); s.u(s.cassa({0, 21.6f, 0}, {27, 1.3f, 3.4f}, 0.3f), SCUROX), s.u(s.cassa({0, 4.4f, 0}, {25, 1.1f, 3.0f}, 0.3f), SCUROX);
        for (int i = 0; i < 6; ++i) { const float x = -17.5f + 7.0f * static_cast<float>(i); s.u(s.asta({x, 5.4f, 0}, {x, 55, 0}, 0.95f), LEGNOY), s.u(s.cily({x, 55.4f, 0}, 1.2f, 1.25f), FERRO); const V c{x, 60.0f, 0}; s.u((std::abs(p.x - c.x) * 1.0f + std::abs(p.y - c.y) * 0.42f + std::abs(p.z) * 2.0f - 1.75f) * 0.5f, ACCIAIO); s.u(s.cassa({x + 3.5f, 13, 0}, {0.55f, 8.0f, 0.55f}, 0.2f), SCUROY); }
        break; }
    case 49: {                                                                      // rampicanti dal soffitto
        for (int i = 0; i < 7; ++i) {
            const float X = -27.0f + 9.0f * static_cast<float>(i), fondo = 4.0f + 26.0f * caso(i, 2, 2), Z = 3.0f * (caso(i, 4, 1) - 0.5f), f = 6.28f * caso(i, 9, 9); if (p.y < fondo - 4) { s.lontano(fondo - p.y - 1); continue; }
            const float x = X + 4.2f * std::sin(p.y * 0.16f + f) + 1.6f * std::sin(p.y * 0.41f + f * 2), z = Z + 2.0f * std::cos(p.y * 0.2f + f);
            s.u((std::max(std::hypot(p.x - x, p.z - z) - (0.45f + 0.75f * (p.y - fondo) / 60.0f), fondo - p.y)) * 0.6f, SCUROY);
            if (const float o = std::hypot(p.x - x, p.z - z); o > 7) { s.lontano(o * 0.6f - 3); continue; }
            const float g = std::round(p.y / 3.1f); for (float e : {-1.0f, 0.0f, 1.0f}) { const float y = (g + e) * 3.1f; if (y < fondo || y > 63) continue; const int n = static_cast<int>(g + e); const float l = caso(i, n, 1) > 0.5f ? 1.0f : -1.0f, xx = X + 4.2f * std::sin(y * 0.16f + f) + 1.6f * std::sin(y * 0.41f + f * 2) + l * 2.1f, zz = Z + 2.0f * std::cos(y * 0.2f + f) + 0.8f, k2 = 0.8f + 0.5f * caso(i, n, 3); const V q{p.x - xx, p.y - y + 0.5f * std::abs(p.x - xx), p.z - zz}; S o; o.p = q; s.u(o.uovo({0, 0, 0}, {2.0f * k2, 1.35f * k2, 0.5f}) * 0.8f, FOGLIA); }
        }
        break; }
    // --- oggetti del bottino (047)
    case 50: {                                                                      // pistola P38
        const float y = 4.6f, K = 1.45f; S q; q.p = p * (1.0f / K);
        q.u(q.cassa({-0.6f, y, 0}, {4.6f, 0.95f, 0.85f}, 0.35f), FERRO), q.via(q.cassa({1.9f, y + 0.8f, 0}, {1.9f, 0.6f, 0.6f}, 0.1f)), q.u(q.cilx({2.6f, y + 0.05f, 0}, 4.0f, 0.55f), ACCIAIO), q.u(q.cilx({6.3f, y + 0.05f, 0}, 0.4f, 0.72f), FERRO), q.u(q.cassa({6.0f, y + 0.95f, 0}, {0.35f, 0.4f, 0.14f}, 0.05f), FERRO);
        q.u(q.cassa({0.1f, y - 1.3f, 0}, {4.2f, 0.6f, 0.7f}, 0.2f), FERRO), q.u(q.asta({-3.2f, y - 1.6f, 0}, {-4.9f, 0.9f, 0}, 1.05f, 1.15f), LEGNOY), q.u(q.asta({-4.6f, 1.4f, 0}, {-4.9f, 0.5f, 0}, 1.15f), FERRO);
        q.u(q.anelloz({-0.9f, y - 2.6f, 0}, 1.15f, 0.25f), FERRO), q.u(q.cassa({-5.4f, y + 0.6f, 0}, {0.4f, 0.8f, 0.35f}, 0.15f), ACCIAIO), q.u(q.palla({-3.9f, 2.4f, 1.0f}, 0.35f), ACCIAIO);
        if (q.d * K < s.d) s.d = q.d * K, s.m = q.m;
        break; }
    case 51: {                                                                      // fucile K98
        const float y = 7.0f;
        s.u(s.asta({-6.0f, y - 0.4f, 0}, {15.0f, y, 0}, 1.35f, 0.95f), LEGNOX), s.u(s.asta({-6.0f, y - 0.6f, 0}, {-10.5f, y - 1.9f, 0}, 1.25f, 1.3f), LEGNOX), s.u(s.cassa({-15.6f, y - 3.0f, 0}, {5.4f, 1.7f, 0.95f}, 0.7f) + 0.10f * (p.x + 15.6f) * 0.3f, LEGNOX), s.u(s.cassa({-20.9f, y - 3.0f, 0}, {0.45f, 2.0f, 1.0f}, 0.3f), ACCIAIO);
        s.u(s.cilx({-2.4f, y + 0.95f, 0}, 5.2f, 0.95f), ACCIAIO), s.u(s.cilx({11.5f, y + 0.85f, 0}, 10.5f, 0.6f), FERRO), s.u(s.asta({5.0f, y + 0.8f, 0}, {9.6f, y + 0.7f, 0}, 0.95f), LEGNOX);
        for (float x : {10.6f, 14.8f}) s.u(s.cassa({x, y + 0.2f, 0}, {0.45f, 1.35f, 1.25f}, 0.4f), ACCIAIO);
        s.u(s.cassa({3.4f, y + 1.9f, 0}, {1.2f, 0.45f, 0.5f}, 0.1f), FERRO), s.u(s.anello({20.6f, y + 1.9f, 0}, 0.1f, 0.55f), FERRO), s.u(s.asta({-5.2f, y + 0.9f, 0.6f}, {-5.0f, y - 0.6f, 2.0f}, 0.4f), ACCIAIO), s.u(s.palla({-5.0f, y - 0.9f, 2.2f}, 0.75f), ACCIAIO);
        s.u(s.cassa({-2.2f, y - 1.9f, 0}, {2.2f, 0.4f, 0.6f}, 0.15f), FERRO), s.u(s.anelloz({-5.6f, y - 2.1f, 0}, 1.1f, 0.25f), FERRO);
        s.u(s.asta({-12.6f, y - 2.8f, 1.0f}, {-2.0f, y - 4.8f, 1.2f}, 0.38f), CUOIO), s.u(s.asta({-2.0f, y - 4.8f, 1.2f}, {10.6f, y - 1.0f, 1.2f}, 0.38f), CUOIO);
        break; }
    case 52: case 53: {                                                             // cassa d'armi, chiusa e aperta
        const float A = 13.0f, B = 17.5f, C = 9.5f;                                 // altezza, mezza larghezza, mezza profondita'
        s.u(s.cassa({0, A * 0.5f + 0.7f, 0}, {B, A * 0.5f - 0.7f, C}, 0.4f), LEGNOX);
        for (float y : {4.9f, 9.0f}) s.via(s.cassa({0, y, 0}, {B + 1, 0.16f, C + 0.35f}, 0.05f) + (std::abs(p.z) < C - 0.5f ? 9.0f : 0.0f));       // fughe fra le tavole
        for (float x : {-13.4f, 13.4f})
            s.u(s.cassa({x, A * 0.5f + 0.7f, 0}, {1.5f, A * 0.5f - 0.4f, C + 0.7f}, 0.25f), SCUROY);
        s.u(s.cassa({0, 0.6f, 0}, {B + 0.5f, 0.6f, C + 0.5f}, 0.2f), SCUROX);
        for (float x : {-1.0f, 1.0f}) for (float z : {-1.0f, 1.0f}) s.u(s.cassa({x * (B - 0.5f), A * 0.5f, z * (C - 0.5f)}, {0.95f, A * 0.5f, 0.95f}, 0.2f), ACCIAIO);
        for (float x : {-1.0f, 1.0f}) { s.u(s.asta({x * (B + 1.5f), 8.4f, -3.2f}, {x * (B + 1.5f), 8.4f, 3.2f}, 0.6f), CUOIO); for (float z : {-3.2f, 3.2f}) s.u(s.cassa({x * (B + 0.7f), 8.6f, z}, {0.9f, 1.0f, 0.6f}, 0.2f), FERRO); }
        for (float x : {-13.4f, 13.4f}) for (float y : {2.4f, 7.0f, 11.4f}) s.u(s.uovo({x, y, C + 0.75f}, {0.5f, 0.5f, 0.35f}), ACCIAIO);
        auto coperchio = [&](V q) {                                                 // coordinate del coperchio: cerniera in basso dietro
            S k; k.p = q;
            k.u(k.cassa({0, 1.5f, C}, {B + 0.3f, 1.5f, C + 0.4f}, 0.5f), LEGNOX); for (float x : {-13.4f, 13.4f}) k.u(k.cassa({x, 1.6f, C}, {1.5f, 1.85f, C + 0.9f}, 0.25f), LEGNOZ);
            for (float x : {-1.0f, 1.0f}) k.u(k.cassa({x * (B - 0.3f), 1.5f, 2 * C - 0.2f}, {1.0f, 1.8f, 1.0f}, 0.2f), ACCIAIO);
            for (float x : {-6.6f, 6.6f}) k.u(k.cassa({x, -0.1f, 2 * C + 0.7f}, {1.0f, 1.7f, 0.4f}, 0.2f), ACCIAIO);
            if (k.d < s.d) s.d = k.d, s.m = k.m;
        };
        if (k == 52) { coperchio({p.x, p.y - A, p.z + C}); for (float x : {-6.6f, 6.6f}) s.u(s.cassa({x, 10.2f, C + 0.5f}, {1.3f, 1.2f, 0.5f}, 0.2f), FERRO), s.u(s.asta({x - 0.8f, 10.0f, C + 1.1f}, {x + 0.8f, 10.0f, C + 1.1f}, 0.35f), ACCIAIO); }
        else {
            s.via(s.cassa({0, A, 0}, {B - 1.6f, 6.5f, C - 1.6f}, 0.3f));
            s.u(s.cassa({0, 7.6f, 0}, {B - 1.6f, 1.0f, C - 1.6f}, 0.2f) + 1.5f * (rumore({p.x * 1.1f, p.y * 1.5f, p.z * 1.1f}) - 0.55f), PAGLIA);
            const float a = 1.92f, c1 = std::cos(a), s1 = std::sin(a), Y = p.y - A, Z = p.z + C;                                    // aperto poco oltre la verticale
            coperchio({p.x, Y * c1 - Z * s1, Y * s1 + Z * c1});
        }
        break; }
    case 54: {                                                                      // cartucce da fucile sulla lastrina
        for (int r = 0; r < 2; ++r) for (int i = 0; i < 5; ++i) { const float x = -4.4f + 2.2f * static_cast<float>(i) + (r ? 1.1f : 0.0f), z = r ? -2.6f : 1.4f; s.u(s.cily({x, 3.6f, z}, 3.0f, 0.95f, 0.15f), OTTONE), s.u(s.cily({x, 0.5f, z}, 0.35f, 1.1f, 0.1f), OTTONE), s.u(s.asta({x, 6.6f, z}, {x, 7.6f, z}, 0.62f), OTTONE), s.u(s.asta({x, 7.6f, z}, {x, 10.0f, z}, 0.58f, 0.16f), RAME); }
        s.u(s.cassa({0, 0.7f, 1.4f}, {5.9f, 0.7f, 1.35f}, 0.2f), ACCIAIO), s.u(s.cassa({1.1f, 0.7f, -2.6f}, {5.9f, 0.7f, 1.35f}, 0.2f), ACCIAIO);
        break; }
    case 55: {                                                                      // pezzo da montare: astuccio di cuoio aperto con un'ottica e una molla
        s.u(s.cassa({0, 0.9f, 0}, {9.5f, 0.9f, 5.6f}, 0.6f) + 0.25f * (rumore(p * 0.5f) - 0.5f), CUOIO), s.u(s.cassa({0, 2.3f, -4.6f}, {9.5f, 1.8f, 1.1f}, 0.7f), CUOIO); for (float x : {-7.0f, 7.0f}) s.u(s.cassa({x, 1.1f, 0.4f}, {0.7f, 1.0f, 5.6f}, 0.2f), SCUROX), s.u(s.cassa({x, 1.4f, 5.7f}, {1.1f, 0.9f, 0.4f}, 0.2f), OTTONE);
        s.u(s.cilx({0, 3.7f, -0.6f}, 5.2f, 1.25f), FERRO), s.u(s.cilx({5.4f, 3.7f, -0.6f}, 1.5f, 1.85f), FERRO), s.u(s.cilx({-5.4f, 3.7f, -0.6f}, 1.3f, 1.65f), FERRO), s.u(s.cilx({7.0f, 3.7f, -0.6f}, 0.2f, 1.5f), GEMMAB), s.u(s.cilx({-6.7f, 3.7f, -0.6f}, 0.2f, 1.3f), GEMMAB), s.u(s.cily({0, 5.3f, -0.6f}, 0.7f, 0.95f), ACCIAIO); for (float x : {-2.6f, 2.6f}) s.u(s.cassa({x, 2.6f, -0.6f}, {0.7f, 1.4f, 1.5f}, 0.2f), ACCIAIO);
        for (int i = 0; i < 7; ++i) { S q; q.p = {p.z - 3.2f, p.x + 4.4f - 1.1f * static_cast<float>(i), p.y - 2.7f}; s.u(q.anello({0, 0, 0}, 0.95f, 0.24f), ACCIAIO); }
        s.u(s.cilx({3.6f, 2.4f, 3.2f}, 1.7f, 0.8f), OTTONE);
        break; }
    case 56: {                                                                      // siero: fiala in un astuccio di metallo
        s.u(s.cassa({0, 0.8f, 0}, {5.6f, 0.8f, 3.6f}, 0.4f), ACCIAIO), s.u(s.cassa({0, 1.7f, 0}, {4.9f, 0.3f, 2.9f}, 0.2f), CUOIO);
        s.u(s.cily({-1.6f, 5.0f, 0}, 3.4f, 1.85f, 0.5f), GEMMAV), s.u(s.cily({-1.6f, 9.0f, 0}, 0.8f, 1.05f, 0.2f), CERAMICA), s.u(s.cily({-1.6f, 10.0f, 0}, 0.5f, 1.35f, 0.2f), ACCIAIO), s.u(s.cily({-1.6f, 5.0f, 0}, 1.0f, 1.92f, 0.1f), CERAMICA);
        s.u(s.cily({2.6f, 4.2f, 0}, 2.3f, 0.95f, 0.2f), CERAMICA), s.u(s.cily({2.6f, 6.9f, 0}, 0.4f, 1.2f, 0.1f), ACCIAIO), s.u(s.cily({2.6f, 8.3f, 0}, 1.1f, 0.3f, 0.1f), ACCIAIO), s.u(s.cily({2.6f, 9.5f, 0}, 0.25f, 0.95f, 0.1f), ACCIAIO), s.u(s.cily({2.6f, 3.4f, 0}, 1.2f, 1.0f, 0.1f), GEMMAV);
        break; }
    case 57: {                                                                      // mappa arrotolata, un lembo aperto
        s.u(s.cilx({0, 2.1f, -1.6f}, 8.6f, 2.0f, 0.3f), OSSO), s.via(s.cilx({0, 2.1f, -1.6f}, 9.0f, 1.0f, 0.1f)), s.u(s.cilx({0, 2.1f, -1.6f}, 8.3f, 1.35f, 0.1f), PAGLIA);
        s.u(s.cassa({0, 0.35f + 0.10f * std::max(0.0f, p.z - 2.0f), 2.6f}, {8.6f, 0.28f, 4.0f}, 0.1f) * 0.9f, OSSO);
        s.u(s.asta({-6.0f, 0.55f, 4.6f}, {-2.0f, 0.6f, 2.2f}, 0.35f), ROSSO), s.u(s.asta({-2.0f, 0.6f, 2.2f}, {2.6f, 0.6f, 4.0f}, 0.35f), ROSSO), s.u(s.cily({3.8f, 0.6f, 4.4f}, 0.25f, 0.95f, 0.1f), ROSSO); for (float x : {-5.0f, 5.0f}) s.u(s.cilx({x, 2.1f, -1.6f}, 0.7f, 2.25f, 0.2f), CUOIO);
        break; }
    case 58: {                                                                      // medaglia: stella a otto punte su nastro verde e bianco
        const V c{0, 4.9f, 0}; const float a = std::atan2(p.x - c.x, p.y - c.y), r = std::hypot(p.x - c.x, p.y - c.y), t = std::remainder(a, PI / 4), bordo = 4.6f - 1.55f * std::abs(t) / (PI / 8);
        s.u(std::max((r - bordo) * 0.7f, std::abs(p.z) - 0.5f + 0.09f * r) * 0.9f, ORO), s.u(s.cilz(c, 0.62f, 2.05f, 0.2f), CERAMICA), s.u(s.anelloz({0, 4.9f, 0.45f}, 2.15f, 0.32f), ORO), s.u(s.cilz(c, 0.85f, 1.05f, 0.3f), GEMMAR);
        s.u(s.cassa({0, 12.6f, 0}, {2.6f, 2.7f, 0.35f}, 0.1f), VERDE), s.u(s.cassa({0, 12.6f, 0}, {0.8f, 2.75f, 0.45f}, 0.1f), CERAMICA), s.u(s.anelloz({0, 9.9f, 0}, 0.7f, 0.28f), ORO), s.u(s.cassa({0, 15.5f, 0}, {3.1f, 0.5f, 0.6f}, 0.2f), ORO);
        break; }
    case 74: granata(s, {0, 3.55f, 0}); break;
    case 75: granata(s, {0, 14.0f, 0}); break;                                      // in volo: gira su se stessa nel piano dello schermo
    default:
#ifdef OBIETTIVI
        if (k >= 200) { emblema(k - 200, s); break; }
#endif
#ifdef REPERTI
        if (k >= 100) { reperto(k, s); break; }
#endif
#ifdef INCARICHI
        if (k >= 300) { incarico(k, s); break; }
#endif
#ifdef ROVINE
        if (k >= 540) { rovine(k, s); break; }
#endif
#ifdef SCALO
        if (k >= 520) { stazione(k, s); break; }
#endif
#ifdef RIFUGIO
        if (k >= 560) { rifugio(k, s); break; }
#endif
#ifdef CISTERNE
        if (k >= 500) { cisterna(k, s); break; }
#endif
#ifdef TERRA
        if (k >= 400) { arsenale(k, s); break; }
#endif
#ifdef TAVOLE
        if (k >= 710) {                                                             // il cane accucciato: il ventre a terra, il muso sulle zampe. 711: respira
            Cane q; q.su = -13.6f + 0.35f * static_cast<float>(k - 710), q.arco = 0.6f + 0.5f * static_cast<float>(k - 710), q.china = -0.10f; q.zampe = {{{-3.9f, 0, 19.0f}, {3.7f, 0, 20.5f}, {-6.4f, 0, -7.0f}, {6.2f, 0, -5.4f}}};
            q.collo = {1.2f, -1.6f, 8.6f}, q.muso = 0.02f, q.gira = 0.35f, q.orecchie = 0.55f, q.coda = {6.5f, -8.8f, -5.0f}; cane(s, q); break;
        }
        if (k >= 700) {                                                             // la tavola del 4, con le sole sedie che restano libere
            S t; t.p = p; tavola(t); if (t.d < s.d) s.d = t.d, s.m = t.m;
            if (k == 701) sedia(s, -19.0f, -1); if (k == 702) sedia(s, 19.0f, 1);
            break;
        }
#endif
        if (k >= 60 && k <= 73) cane(s, posa(k));
        break;
    }
}
struct Voce { int n, viste; };
#ifdef OBIETTIVI
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 200; k < 369; ++k) v.push_back({k, 1}); return v; }();
#elif defined INCARICHI
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 300; k < 321; ++k) v.push_back({k, 16}); return v; }();
#elif defined CISTERNE
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 500; k < 512; ++k) v.push_back({k, 16}); return v; }();
#elif defined RIFUGIO
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 560; k < 573; ++k) v.push_back({k, 16}); return v; }();
#elif defined ROVINE
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 540; k < 543; ++k) v.push_back({k, 16}); return v; }();
#elif defined SCALO
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 520; k < 535; ++k) v.push_back({k, 16}); return v; }();
#elif defined TERRA
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 400; k < 409; ++k) v.push_back({k, 16}); return v; }();
#elif defined TAVOLE
constexpr Voce VOCI[] = {{700, 16}, {701, 16}, {702, 16}, {710, 16}, {711, 16}};
#elif defined REPERTI
static const std::vector<Voce> VOCI = [] { std::vector<Voce> v; for (int k = 100; k < 146; ++k) v.push_back({k, 16}); return v; }();
#else
constexpr Voce VOCI[] = {{3, 1}, {4, 16}, {5, 1}, {6, 1}, {7, 16}, {8, 1}, {9, 1}, {10, 1}, {11, 16}, {12, 16}, {13, 1}, {14, 1}, {15, 1}, {16, 1}, {17, 16}, {18, 16}, {19, 1}, {20, 16}, {21, 16}, {22, 16}, {23, 16}, {24, 16}, {25, 1}, {26, 16}, {27, 16}, {28, 16},
    {29, 16}, {30, 16}, {31, 16}, {32, 1}, {33, 16}, {34, 1}, {35, 16}, {36, 16}, {37, 1}, {38, 1}, {39, 1}, {41, 16}, {43, 16}, {47, 16}, {48, 16}, {49, 16}, {50, 16}, {51, 16}, {52, 16}, {53, 16}, {54, 16}, {55, 16}, {56, 16}, {57, 16}, {58, 16},
    {60, 16}, {61, 16}, {62, 16}, {63, 16}, {64, 16}, {65, 16}, {66, 16}, {67, 16}, {68, 16}, {69, 16}, {70, 16}, {71, 16}, {72, 16}, {73, 16}, {74, 16}, {75, 16}};
#endif
#ifdef OBIETTIVI
constexpr int L = LATO, A = LATO, BASSO = LATO * 43 / 48;                           // un emblema sta in un medaglione largo ventiquattro unita', e i cerchi restano cerchi
constexpr float Q = LATO / 24.0f, SMUSSO = 1.0f, CHINO = 0.16f;
#else
constexpr int L = 288, A = 304, BASSO = 284;                                        // punto di appoggio: L / 2, BASSO
constexpr float Q = 4.0f, SMUSSO = 1.10f, CHINO = 0.16f;                            // quattro punti per unita'; altezza allungata come la guardia; sguardo un poco dall'alto
#endif
static void striscia(int k, int vista, int by, std::vector<std::uint8_t>& out, std::vector<float>& fondo) {
    const float an = PI / 8 * static_cast<float>(vista), ca = std::cos(an), sa = std::sin(an), cp = std::cos(CHINO), sp = std::sin(CHINO);
    auto campo = [&](V w) { S s; if (k == 75) { const V q{w.x, w.y - 14.0f, w.z}; s.p = {q.x * ca + q.y * sa, q.y * ca - q.x * sa + 14.0f, q.z}; modello(k, s); return s; } s.p = {w.x * ca + w.z * sa, w.y, -w.x * sa + w.z * ca}; modello(k, s); return s; };
    const V avanti{0, -sp, -cp}, su{0, cp, -sp}, luce = norm({-0.55f, 0.78f, 0.55f}), contro = norm({0.9f, 0.2f, -0.35f});
    auto raggio = [&](float x, float y, float& t, float vicino, S& c, float da) {   // x e y in unita' sullo schermo
        const V o = V{x, 0, 0} + su * y - avanti * 60.0f; t = da;
        float minimo = 1e6f;
        for (int i = 0; i < 110 && t < 108.0f; ++i) { c = campo(o + avanti * t); minimo = std::min(minimo, c.d); if (c.d < vicino) return minimo; t += std::max(vicino * 0.7f, c.d * 0.86f); }
        t = 1e6f; return minimo;
    };
    constexpr int B = 8;
    for (int bx = 0; bx < L; bx += B) {
        S c; float t, inizio; const float X = (static_cast<float>(bx) + B * 0.5f - L * 0.5f) / Q, Y = (BASSO - static_cast<float>(by) - B * 0.5f) / (Q * SMUSSO);
        if (raggio(X, Y, inizio, 1.55f, c, 14.0f) > 1.55f) continue;                // nessun raggio del blocco tocca qualcosa prima di "inizio"
        for (int y = by; y < by + B; ++y) for (int x = bx; x < bx + B; ++x) {
            std::array<float, QUANTI> peso{}, tono{}; Mat primo = NIENTE;
            std::array<float, 4> dist; std::array<Mat, 4> mat; float vicino = 1e6f, lontano = 0;
            for (std::size_t g = 0; g < 4; ++g) {
                raggio((static_cast<float>(x) + 0.25f + 0.5f * static_cast<float>(g & 1) - L * 0.5f) / Q, (BASSO - static_cast<float>(y) - 0.25f - 0.5f * static_cast<float>(g >> 1)) / (Q * SMUSSO), t, 0.02f, c, inizio);
                dist[g] = t, mat[g] = c.m, vicino = std::min(vicino, t), lontano = std::max(lontano, t);
            }
            if (vicino > 1e5f) continue;
            const bool liscio = lontano - vicino < 0.9f && mat[0] == mat[1] && mat[0] == mat[2] && mat[0] == mat[3];   // quattro punti sullo stesso pezzo: basta una luce
            fondo[static_cast<std::size_t>(y * L + x)] = vicino;
            for (int g = 0; g < 4; ++g) {
                if (liscio && g) { if (primo) peso[primo] = 4, tono[primo] *= g == 1 ? 4.0f : 1.0f; else peso[0] += 1; continue; }
                const float px = (static_cast<float>(x) + 0.25f + 0.5f * static_cast<float>(g & 1) - L * 0.5f) / Q, py = (BASSO - static_cast<float>(y) - 0.25f - 0.5f * static_cast<float>(g >> 1)) / (Q * SMUSSO);
                t = dist[static_cast<std::size_t>(g)], c.m = mat[static_cast<std::size_t>(g)];
                if (t > 1e5f) { peso[0] += 1; continue; }
                const V p = V{px, 0, 0} + su * py - avanti * 60.0f + avanti * t; const float h = 0.05f;
                if (p.y < -0.3f) { peso[0] += 1; continue; }
                const V n = norm({campo(p + V{h, 0, 0}).d - campo(p - V{h, 0, 0}).d, campo(p + V{0, h, 0}).d - campo(p - V{0, h, 0}).d, campo(p + V{0, 0, h}).d - campo(p - V{0, 0, h}).d});
                float buio = 0; for (int i = 1; i <= 4; ++i) { const float q = 0.55f * static_cast<float>(i * i) * 0.6f; buio += std::max(0.0f, q - campo(p + n * q).d) / q * (0.40f / static_cast<float>(i)); }
                if (p.y < 2.0f) buio += 0.16f * (2.0f - p.y) * 0.5f;
                float ombra = 1; for (float q = 0.7f; q < 26.0f;) { const float e = campo(p + n * 0.15f + luce * q).d; ombra = std::min(ombra, 8.0f * e / q); if (ombra < 0.02f) break; q += std::max(0.5f, e); } ombra = cl(ombra, 0, 1);
                const float spigolo = cl((campo(p - n * 0.55f).d + 0.55f) / 0.55f, 0, 1), ld = std::max(0.0f, dot(n, luce)), lc = std::max(0.0f, dot(n, contro)), cielo = 0.5f + 0.5f * n.y, lucido = std::max(0.0f, dot(n, norm(luce - avanti)));
                const V o = k == 75 ? V{p.x * ca + (p.y - 14.0f) * sa, (p.y - 14.0f) * ca - p.x * sa, p.z} : V{p.x * ca + p.z * sa, p.y, -p.x * sa + p.z * ca}; const float lar = std::atan2(n.x, n.z), piano = std::sqrt(std::max(0.0f, 1 - n.y * n.y));
                auto banda = [&](float dove, float largo) { return cl((largo - std::abs(lar - dove)) / (largo * 0.5f), 0, 1) * piano; };
                const float specchio = 0.30f * banda(-0.62f, 0.17f) * (0.35f + 0.65f * ombra) + 0.16f * banda(0.95f, 0.12f) - 0.12f * banda(0.25f, 0.4f), opaco = 0.13f + 0.52f * ld * (0.15f + 0.85f * ombra) + 0.16f * cielo + 0.09f * lc;
                Mat m = c.m; float v = 0;
                switch (m) {
                    case FERRO: v = 0.09f + 0.30f * ld * ombra + 0.11f * cielo + 0.13f * lc + 0.7f * specchio + 0.30f * std::pow(lucido, 30.0f) * ombra + 0.24f * spigolo + 0.10f * (rumore(o * 1.1f) - 0.5f); if (k != 47 && k != 28 && k != 30 && rumore(o * 0.45f + V{9, 2, 4}) > 0.80f) m = RUGGINE, v = opaco * 1.15f; break;
                    case ACCIAIO: case TURCHESE: v = 0.12f + 0.32f * ld * ombra + 0.12f * cielo + 0.15f * lc + specchio + 0.40f * std::pow(lucido, 30.0f) * ombra + 0.22f * spigolo + (k == 23 ? 0.24f : k == 18 && m == ACCIAIO ? 0.12f : 0.0f); break;
                    case ORO: case RAME: case OTTONE: v = 0.20f + 0.34f * ld * ombra + 0.12f * cielo + 0.12f * lc + 0.9f * specchio + 0.45f * std::pow(lucido, 24.0f) * ombra + 0.18f * spigolo; break;
                    case VERDE: case ROSSO: if (m == ROSSO && (k == 41 || k == 34 || k == 18) ) { v = opaco * 0.95f + (k == 18 ? 0.25f * std::pow(lucido, 30.0f) : 0.0f); break; }
                        v = 0.12f + 0.42f * ld * ombra + 0.13f * cielo + 0.10f * lc + 0.6f * specchio + 0.45f * std::pow(lucido, 40.0f) * ombra + 0.10f * spigolo;
                        if (k == 3) { const float r1 = rumore(o * 0.22f) + 0.35f * rumore({o.x * 1.3f, o.y * 0.25f, o.z * 1.3f}), sc = rumore(o * 1.6f); if (r1 > 1.02f || (spigolo > 0.55f && sc > 0.66f)) m = RUGGINE, v = opaco * (0.7f + 0.5f * sc); else v -= 0.10f * cl(r1 - 0.8f, 0, 1) * 3; }
                        break;
                    case BLU: case CERAMICA: v = 0.18f + 0.44f * ld * (0.2f + 0.8f * ombra) + 0.13f * cielo + 0.12f * lc + 0.35f * specchio + 0.50f * std::pow(lucido, 60.0f) * ombra; break;
                    case MARMO: case PIETRA: { const float ve = std::abs(rumore(o * 0.17f) + 0.4f * rumore(o * 0.5f) - 0.7f); v = opaco + 0.07f * spigolo + 0.16f * (rumore(o * 0.45f) - 0.5f) + 0.09f * (rumore(o * 1.7f) - 0.5f) - (ve < 0.012f ? 0.16f : 0.0f); break; }
                    case LEGNOX: case LEGNOY: case LEGNOZ: case SCUROX: case SCUROY: { const V q = m == LEGNOX || m == SCUROX ? V{o.x * 0.09f, o.y * 1.1f, o.z * 1.1f} : m == LEGNOZ ? V{o.x * 1.1f, o.y * 1.1f, o.z * 0.09f} : V{o.x * 1.1f, o.y * 0.09f, o.z * 1.1f}; const float f = rumore(q) + 0.5f * rumore(q * 2.3f), vena = std::abs(std::sin(f * 9.0f)); v = opaco + 0.10f * spigolo + 0.10f * (vena - 0.6f) - (vena < 0.10f ? 0.09f : 0.0f) + 0.12f * std::pow(lucido, 26.0f) * ombra; break; }
                    case FOGLIA: v = opaco * (k == 7 ? 0.9f : 1.0f) + (k == 7 ? 0.0f : 0.30f * (rumore(o * 1.3f) - 0.5f)) + 0.06f * spigolo; break;
                    case PAGLIA: v = opaco + 0.34f * (rumore({o.x * 1.6f, o.y * 0.8f, o.z * 1.6f}) - 0.45f); break;
                    case OSSO: v = 0.10f + 0.60f * ld * (0.2f + 0.8f * ombra) + 0.18f * cielo + 0.10f * lc + 0.08f * (rumore(o * 0.8f) - 0.5f); break;
                    case SANGUE: v = 0.14f + 0.34f * ld * ombra + 0.14f * cielo + 0.55f * std::pow(lucido, 40.0f); break;
                    case ACQUA: v = 0.30f + 0.20f * cielo + 0.5f * std::pow(lucido, 30.0f) + 0.30f * (rumore({o.x * 0.5f, 0, o.z * 1.2f}) - 0.5f); break;
                    case LUCE: v = 0.66f + 0.34f * std::max(0.0f, -dot(n, avanti)); break;
                    case BRACE: v = 0.25f + 0.85f * rumore(o * 0.75f); break;
                    case STOFFA: case CUOIO: v = opaco + 0.08f * (rumore(o * 0.7f) - 0.5f) + (m == CUOIO ? 0.18f * std::pow(lucido, 24.0f) : 0.0f); break;
                    case GEMMAB: case GEMMAR: case GEMMAV: v = 0.26f + 0.30f * ld + 0.34f * std::max(0.0f, -dot(n, luce) * 0.7f + 0.35f) + 0.9f * std::pow(lucido, 40.0f); break;
                    case PELLE: case CAPELLI: case CARNE: v = opaco * 1.05f + 0.16f * std::pow(lucido, 16.0f) + (m == CARNE ? 0.14f * (rumore(o * 0.9f) - 0.5f) : 0.0f); break;
                    case FULVO: case MANTO: { const float ciocche = rumore({o.x * 1.5f, o.y * 1.1f, o.z * 0.5f}) - 0.5f, onde = rumore(o * 0.33f) - 0.5f; v = (m == MANTO ? 0.10f : 0.13f) + 0.50f * ld * (0.25f + 0.75f * ombra) + 0.17f * cielo + 0.13f * lc + (m == MANTO ? 0.20f : 0.24f) * ciocche + 0.12f * onde + 0.12f * std::pow(lucido, 12.0f) * ombra; break; }
                    case FELDGRAU: v = 0.12f + 0.42f * ld * ombra + 0.13f * cielo + 0.10f * lc + 0.5f * specchio + 0.30f * std::pow(lucido, 30.0f) * ombra + 0.16f * spigolo; if (spigolo > 0.6f && rumore(o * 1.7f) > 0.62f) m = ACCIAIO, v += 0.12f; break;
                    case COTTO: v = opaco + 0.10f * (rumore(o * 0.8f) - 0.5f) + 0.08f * spigolo; break;
                    case PANNO: case CALZONI: case TELA: v = opaco * 1.05f + 0.07f * (rumore(o * 0.8f) - 0.5f) + 0.05f * (rumore({o.x * 3.0f, o.y * 0.7f, o.z * 3.0f}) - 0.5f) + 0.05f * spigolo; break;   // i tessuti di reperti051.hpp
                    case STIVALE: v = 0.10f + 0.30f * ld * ombra + 0.12f * cielo + 0.14f * lc + 0.7f * specchio + 0.40f * std::pow(lucido, 22.0f) * ombra + 0.16f * spigolo; break;                       // cuoio nero, bachelite, lacca
#if defined INCARICHI || defined CISTERNE || defined SCALO || defined ROVINE || defined RIFUGIO
                    case ELMO: v = 0.13f + 0.42f * ld * ombra + 0.13f * cielo + 0.11f * lc + 0.45f * specchio + 0.25f * std::pow(lucido, 34.0f) * ombra + 0.14f * spigolo + 0.06f * (rumore(o * 0.8f) - 0.5f); if (spigolo > 0.6f && rumore(o * 1.6f) > 0.64f) m = ACCIAIO, v += 0.08f; break;      // smalto scrostato agli spigoli
                    case RUGGINE: v = opaco + 0.10f * specchio + 0.22f * (rumore(o * 0.9f) - 0.5f) + 0.12f * (rumore(o * 2.3f) - 0.5f) + 0.08f * spigolo; break;
                    case VAMPA: v = 0.62f + 0.38f * std::max(0.0f, -dot(n, avanti)); break;
                    case COPRICAPO: v = opaco + 0.12f * std::pow(lucido, 14.0f); break;
#endif
                    default: v = 0.05f; break;
                }
#ifdef INCARICHI
                if (m == VERDE) {                                                   // smalto vecchio: opaco, sbiadito a chiazze, scrostato dove si tocca
                    v = 0.10f + 0.36f * ld * ombra + 0.12f * cielo + 0.09f * lc + 0.30f * specchio + 0.16f * std::pow(lucido, 30.0f) * ombra + 0.10f * spigolo + 0.13f * (rumore({o.x * 0.16f, o.y * 0.10f, o.z * 0.16f}) - 0.5f) + 0.05f * (rumore({o.x * 1.4f, o.y * 0.22f, o.z * 1.4f}) - 0.5f);
                    const float sc = rumore(o * 1.3f) + 0.4f * rumore(o * 0.35f); if (spigolo > 0.55f && sc > 0.98f) m = sc > 1.12f ? RUGGINE : ACCIAIO, v += 0.05f;
                    v *= 1.0f - cl(buio, 0, 0.75f), buio = 0;
                }
                if (m == ACQUA && vetro(k)) {                                       // oltre il vetro: il liquido, più chiaro in basso dove c'è la lampada, e ciò che ci sta dentro
                    auto dentro = [&](V w) { S e; e.p = {w.x * ca + w.z * sa, w.y, -w.x * sa + w.z * ca}; coltura_dentro(k, e); return e; };
                    float q = 0.2f; S e; bool preso = false;
                    for (int i = 0; i < 70 && q < 18.0f; ++i) { e = dentro(p + avanti * q); if (e.d < 0.05f) { preso = true; break; } q += std::max(0.06f, e.d * 0.8f); }
                    const float su_ = cl((o.y - VETRO0) / (VETRO1 - VETRO0), 0, 1), lume = 0.50f - 0.30f * su_ + 0.10f * std::max(0.0f, su_ - 0.85f) * 6.0f, orlo = piano * std::pow(1.0f - std::max(0.0f, -dot(n, avanti)), 1.6f);
                    m = GEMMAV, v = lume - 0.20f * orlo;
                    if (preso) {
                        const V r = p + avanti * q; const V w = norm({dentro(r + V{h, 0, 0}).d - dentro(r - V{h, 0, 0}).d, dentro(r + V{0, h, 0}).d - dentro(r - V{0, h, 0}).d, dentro(r + V{0, 0, h}).d - dentro(r - V{0, 0, h}).d});
                        m = e.m == CERAMICA ? GEMMAV : e.m, v = e.m == NERO ? 0.1f : e.m == CERAMICA ? lume + 0.30f : 0.20f + 0.34f * std::max(0.0f, dot(w, luce)) + 0.26f * std::max(0.0f, -w.y) * (1.0f - 0.6f * su_) + 0.10f * (0.5f + 0.5f * w.y);
                    }
                    const float riga = banda(-0.62f, 0.13f) * 0.42f + banda(-0.30f, 0.05f) * 0.20f + banda(0.80f, 0.07f) * 0.22f;
                    if (riga > 0.16f) m = GEMMAV; v += riga; buio = 0;
                }
#endif
                if (m != LUCE && m != BRACE) v *= 1.0f - cl(buio, 0, 0.75f);
                peso[m] += 1, tono[m] += cl(v, 0, 1); if (!g) primo = m;
            }
            std::size_t w = 0; for (std::size_t i = 1; i < QUANTI; ++i) if (peso[i] > peso[w]) w = i;
            if (peso[0] >= 3 || !w) continue;
            const std::size_t q = static_cast<std::size_t>(y * L + x) * 2; out[q] = static_cast<std::uint8_t>(w), out[q + 1] = static_cast<std::uint8_t>(tono[w] / peso[w] * 255.0f);
        }
    }
}
int main(int n, char** v) {
    if (n < 3) return 2;
    std::vector<int> quali; for (int i = 3; i < n; ++i) quali.push_back(std::atoi(v[i]));
    std::vector<std::array<int, 2>> l;
    const bool una = std::getenv("UNA_VISTA") != nullptr; const int prima = una ? std::atoi(std::getenv("UNA_VISTA")) : 0;     // UNA_VISTA=4: solo il profilo
    for (const Voce& e : VOCI) if (quali.empty() || std::find(quali.begin(), quali.end(), e.n) != quali.end()) for (int i = 0; i < (una ? 1 : e.viste); ++i) l.push_back({e.n, i + prima});
    constexpr std::size_t N = static_cast<std::size_t>(L * A), RIGHE = A / 8;
    std::vector<std::vector<std::uint8_t>> out(l.size(), std::vector<std::uint8_t>(N * 2));
    std::vector<std::vector<float>> fondo(l.size(), std::vector<float>(N, 1e6f));
    std::vector<std::atomic<int>> costo(l.size());
    std::atomic<std::size_t> prossimo{0}; std::vector<std::thread> th;              // il lavoro si divide a strisce, cosi' un oggetto pesante non resta a un filo solo
    for (int i = 0; i < std::atoi(v[2]); ++i) th.emplace_back([&] { for (std::size_t j; (j = prossimo++) < l.size() * RIGHE;) {
        const std::size_t q = j / RIGHE; timespec a{}, b{}; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a);
        striscia(l[q][0], l[q][1], static_cast<int>(j % RIGHE) * 8, out[q], fondo[q]);
        clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b); costo[q] += static_cast<int>((b.tv_sec - a.tv_sec) * 1000000 + (b.tv_nsec - a.tv_nsec) / 1000);
    } });
    for (auto& t : th) t.join();
    for (std::size_t q = 0; q < l.size(); ++q) {                                    // un filo scuro dove un pezzo passa davanti a un altro
        const std::vector<std::uint8_t> prima = out[q]; const auto& z = fondo[q];
        for (int y = 1; y < A - 1; ++y) for (int x = 1; x < L - 1; ++x) {
            const std::size_t e = static_cast<std::size_t>(y * L + x); if (!prima[e * 2]) continue;
            float d = 0; for (std::size_t w : {e - 1, e + 1, e - static_cast<std::size_t>(L), e + static_cast<std::size_t>(L)}) if (prima[w * 2]) d = std::max(d, z[e] - z[w]);
            if (d > 1.3f) out[q][e * 2 + 1] = static_cast<std::uint8_t>(static_cast<float>(prima[e * 2 + 1]) * (d > 3.0f ? 0.5f : 0.68f));
        }
        if (std::getenv("TEMPI")) std::fprintf(stderr, "%d/%d %.2fs\n", l[q][0], l[q][1], static_cast<double>(costo[q]) / 1e6);
    }
    FILE* f = std::fopen(v[1], "wb"); if (!f) return 1;
    std::fwrite("OFO1", 1, 4, f); const std::int32_t c = static_cast<std::int32_t>(l.size()); std::fwrite(&c, 4, 1, f);
    for (std::size_t j = 0; j < l.size(); ++j) { const std::int32_t t[6] = {l[j][0], l[j][1], L, A, L / 2, BASSO}; std::fwrite(t, 4, 6, f), std::fwrite(out[j].data(), 1, out[j].size(), f); }
    return std::fclose(f) ? 1 : 0;
}
