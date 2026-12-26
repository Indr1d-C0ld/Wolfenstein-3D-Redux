// Gli arredi dopo i guai: il tavolo sul fianco, la panca rovesciata, l'anta strappata dai cardini. Davanti e' +z.
#pragma once
#include "scalo057.hpp"
static void ribaltato(S& s) {                                                       // il piano guarda avanti: dietro, il piede tornito e le quattro zampe
    S q; q.p = V{s.p.x, s.p.y - 18.0f, s.p.z - 3.0f}; { const V r = q.p; q.p = {r.x, r.z, -r.y}; }        // l'asse del tavolo ora corre lungo z
    q.u(q.cily({0, 0, 0}, 1.1f, 18.0f, 0.6f), LEGNOX), q.u(q.anello({0, -1.7f, 0}, 15.8f, 0.7f), LEGNOX);
    for (float x : {-9.0f, 0.0f, 9.0f}) q.u(q.cassa({x, 1.12f, 0}, {0.12f, 0.12f, std::sqrt(18.0f * 18.0f - x * x) - 1.0f}, 0.05f), SCUROX);      // le assi del piano
    q.u(q.cassa({0, -2.0f, 0}, {13.0f, 0.9f, 1.5f}, 0.3f), LEGNOX), q.u(q.cassa({0, -2.0f, 0}, {1.5f, 0.9f, 13.0f}, 0.3f), LEGNOX);
    q.u(q.tornio({{0, -20.0f}, {2.2f, -20.0f}, {2.9f, -17.0f}, {1.7f, -14.0f}, {2.7f, -10.0f}, {1.6f, -6.0f}, {2.6f, -3.0f}, {5.2f, -1.4f}, {0, -1.4f}}), LEGNOY);
    for (int i = 0; i < 4; ++i) { const float a = PI / 4 + PI / 2 * static_cast<float>(i), c = std::cos(a), z = std::sin(a); q.u(q.asta({c, -17.0f, z}, {c * 6, -19.2f, z * 6}, 1.2f, 1.0f), LEGNOX), q.u(q.asta({c * 6, -19.2f, z * 6}, {c * 10, -21.6f, z * 10}, 1.0f, 0.9f), LEGNOX); }
    aggiungi(s, q);
    s.u(s.cily({-13.0f, 0.4f, 11.0f}, 0.3f, 3.2f, 0.1f), CERAMICA);                 // un piatto e' rotolato giu'
    s.u(std::max(s.tornio({{0, 0}, {2.0f, 0}, {2.2f, 3.0f}, {1.7f, 3.0f}, {1.5f, 0.6f}, {0, 0.6f}}, {9.0f, 0, 12.0f}), s.p.x * 0.6f + s.p.y - 8.0f), CERAMICA);
}
static void panca_giu(S& s) {                                                       // schienale a terra, seduta in piedi
    S q; q.p = {s.p.x, s.p.z + 11.0f, s.p.y - 8.6f};                                // l'alto della panca ora punta avanti, la spalliera sta sotto
    panca(q), aggiungi(s, q);
}
static void anta(S& s) {                                                            // lamiera imbarcata, telaio, bulloni, il volantino e i cardini divelti
    const float imbarca = 2.6f * std::sin(s.p.z * 0.11f + 0.6f) + 0.06f * s.p.x + 1.8f; S q; q.p = {s.p.x, s.p.y - std::max(0.0f, imbarca), s.p.z};
    S w; w.p = q.p;
    w.u(w.cassa({0, 1.4f, 0}, {13.0f, 0.7f, 19.0f}, 0.3f), FERRO);
    for (float x : {-12.0f, 12.0f}) w.u(w.cassa({x, 1.7f, 0}, {1.4f, 1.2f, 19.4f}, 0.3f), STIVALE);
    for (float z : {-18.2f, -6.0f, 6.0f, 18.2f}) w.u(w.cassa({0, 1.8f, z}, {12.6f, 1.0f, 1.2f}, 0.3f), STIVALE);
    for (float x : {-12.0f, 12.0f}) for (int i = 0; i < 7; ++i) w.u(w.palla({x, 2.9f, -16.0f + 5.3f * static_cast<float>(i)}, 0.62f), ACCIAIO);
    w.u(w.anello({5.0f, 4.0f, 0}, 3.4f, 0.55f), COPRICAPO), w.u(w.asta({1.8f, 4.0f, 0}, {8.2f, 4.0f, 0}, 0.4f), COPRICAPO), w.u(w.asta({5.0f, 4.0f, -3.2f}, {5.0f, 4.0f, 3.2f}, 0.4f), COPRICAPO), w.u(w.cily({5.0f, 2.8f, 0}, 1.4f, 0.8f), ACCIAIO);
    for (float z : {-12.0f, 12.0f}) w.u(w.cilz({-14.4f, 1.6f, z}, 2.6f, 1.1f, 0.2f), RUGGINE), w.u(w.cassa({-16.2f, 1.8f, z + 0.8f}, {1.5f, 0.4f, 1.9f}, 0.1f), RUGGINE);
    s.d = std::min(s.d, 1e6f); if (w.d * 0.75f < s.d) s.d = w.d * 0.75f, s.m = w.m;
}
static void rovine(int k, S& s) { switch (k) { case 540: ribaltato(s); break; case 541: panca_giu(s); break; case 542: anta(s); break; } }
