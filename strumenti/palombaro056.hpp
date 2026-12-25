// Il Palombaro: tela cerata, corsaletto ed elmo di rame, piombi, due bombole sulla schiena, una fiocina ad aria compressa.
// Materiali presi in prestito: ELMO il rame lucido, ORO l'ottone delle ghiere, FELDGRAU lo smalto delle bombole, NERO il vetro,
// CUOIO la gomma dei guanti e dei tubi, ARMA il fusto della fiocina, FERRO il piombo.
#pragma once
#include "capi050.hpp"
#undef CORPO
#undef POSA
#undef DIPINGI
#undef ELENCO
enum { FIOCINA = 32 };
static void fiocina(T& s, V g, bool carica, bool scossa, Pezzo z) {                 // presa nell'origine, punta verso +z
    S q; q.p = g;
    s.u(q.cilz({0, 1.2f, 4.0f}, 7.6f, 1.05f, 0.2f), ARMA, z), s.u(q.cilz({0, 1.2f, 11.6f}, 0.6f, 1.45f, 0.2f), ORO, z), s.u(q.cilz({0, 1.2f, -3.8f}, 0.7f, 1.4f, 0.2f), ORO, z);
    s.u(q.cilz({0, -0.9f, 6.2f}, 3.4f, 1.15f, 0.7f), FELDGRAU, z), s.u(q.cilz({0, -0.9f, 2.7f}, 0.5f, 0.6f, 0.1f), ORO, z);                 // il serbatoio dell'aria
    for (int i = 0; i < 5; ++i) s.u(q.anelloz({0, 1.2f, -1.6f + 0.62f * static_cast<float>(i)}, 1.12f, 0.32f), RAME, z);                      // la bobina, dietro l'impugnatura
    s.u(q.cassa({0, 2.7f, 8.4f}, {0.18f, 0.55f, 0.5f}, 0.1f), ARMA, z);
    if (carica) {
        s.u(q.asta({0, 1.2f, 11.0f}, {0, 1.2f, 18.4f}, 0.42f), ACCIAIO, z), s.u(q.cassa({0, 1.2f, 18.4f}, {2.1f, 0.42f, 0.45f}, 0.2f), ACCIAIO, z);
        for (float x : {-1.8f, 0.0f, 1.8f}) { const float l = x == 0 ? 25.0f : 23.4f; s.u(q.asta({x, 1.2f, 18.4f}, {x, 1.2f, l}, 0.40f, 0.10f), ACCIAIO, z); s.u(q.asta({x, 1.2f, l - 0.5f}, {x + (x > 0 ? 0.8f : -0.8f), 1.2f, l - 2.0f}, 0.24f, 0.10f), ACCIAIO, z); }
    }
    if (scossa) for (int i = 0; i < 6; ++i) {                                       // archi spezzati attorno ai rebbi
        const float a = 2 * PI / 6 * static_cast<float>(i) + 0.3f; V p0{0, 1.2f, 19.0f};
        for (int j = 1; j < 4; ++j) { const float r = 1.5f * static_cast<float>(j) + 0.8f * caso(i, j, 2), b = a + 0.9f * (caso(i, j, 5) - 0.5f); const V p1{r * std::cos(b), 1.2f + r * std::sin(b), 19.0f + 2.0f * static_cast<float>(j) * (caso(i, j, 9) - 0.2f)}; s.u(q.asta(p0, p1, 0.24f, 0.16f), LUCE, z); p0 = p1; }
    }
}
static void elmo_rame(T& s, const Ossa& k) {
    const V h = k.tes.dentro(s.p); S q; q.p = h;
    s.u(q.uovo({0, 0.9f, 0.1f}, {5.5f, 5.7f, 5.6f}), ELMO, TESTA);
    s.u(std::max(std::abs(h.x) - 0.32f, q.uovo({0, 0.9f, 0.1f}, {5.78f, 5.98f, 5.88f})), ORO, TESTA);          // la costola che passa sopra
    s.u(q.cily({0, -4.3f, 0.0f}, 0.75f, 5.0f, 0.3f), ORO, TESTA); for (int i = 0; i < 8; ++i) { const float a = PI / 4 * (static_cast<float>(i) + 0.5f); s.u(q.cassa({5.1f * std::sin(a), -4.3f, 5.1f * std::cos(a)}, {0.5f, 0.6f, 0.5f}, 0.2f), ACCIAIO, TESTA); }
    auto oblo = [&](V w, float r, bool grata) {                                     // w: il punto nel riferimento della finestra, con +z in fuori
        S e; e.p = w; s.u(e.cilz({0, 0, 5.2f}, 0.9f, r + 0.75f, 0.25f), ORO, TESTA), s.u(e.anelloz({0, 0, 6.1f}, r + 0.25f, 0.42f), ORO, TESTA);
        s.via(std::max(e.cilz({0, 0, 6.6f}, 1.0f, r - 0.2f, 0.1f), -9.0f)); s.u(e.uovo({0, 0, 4.9f}, {r, r, 0.95f}), NERO, TESTA);
        for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i) + 0.5f; s.u(e.palla({(r + 0.55f) * std::cos(a), (r + 0.55f) * std::sin(a), 6.15f}, 0.30f), ACCIAIO, TESTA); }
        if (grata) for (float a : {-0.85f, 0.85f}) s.u(std::max(e.cassa({a, 0, 6.35f}, {0.20f, r, 0.20f}, 0.1f), -9.0f), ORO, TESTA);
        if (grata) s.u(e.cassa({0, 0, 6.35f}, {r, 0.20f, 0.20f}, 0.1f), ORO, TESTA);
    };
    oblo({h.x, h.y - 0.5f, h.z}, 2.45f, true);
    for (float x : {-1.0f, 1.0f}) oblo({-x * h.z, h.y - 0.8f, x * h.x + 0.1f}, 1.65f, false);
    { S e; e.p = {h.x, (h.y - 0.9f) * 0.72f - h.z * 0.69f, h.z * 0.72f + (h.y - 0.9f) * 0.69f}; e.u(e.cilz({0, 0.3f, 5.4f}, 0.7f, 1.45f, 0.2f), ORO), e.u(e.uovo({0, 0.3f, 5.9f}, {1.1f, 1.1f, 0.6f}), NERO); if (e.d < s.d) s.u(e.d, e.m, TESTA); }       // quello in alto
    for (float x : {-2.4f, 2.4f}) s.u(q.asta({x, 1.6f, -4.6f}, {x * 1.15f, 1.0f, -7.0f}, 0.85f), ORO, TESTA);  // gli attacchi dell'aria
}
static T palombaro(const Ossa& k, int, V p) {
    T s; s.p = p; S w; w.p = p; const Posa& q = k.q; constexpr float B = 1.42f, G = 1.30f;
    { const float d = w.palla(k.tes.o, 9.2f); if (d > 1.5f) s.lontano(d); else elmo_rame(s, k); }
    const V t = k.tor.dentro(p), b = k.bac.dentro(p);
    const float largo = std::min(w.asta(k.tor.fuori({-5.5f, 6.0f, -2.0f}), k.tor.fuori({5.5f, 6.0f, -2.0f}), 11.0f), w.asta(k.bac.fuori({0, -4.0f, 0}), k.tor.fuori({0, 2.0f, 0}), 11.5f));
    if (largo > 1.5f) s.lontano(largo);
    else {
        S e; e.p = t; S g; g.p = b;
        float petto = fondi(e.uovo({0, 5.6f, 0.4f}, {7.7f, 6.6f, 5.6f}), std::min(e.asta({0, 9.6f, -0.3f}, {-SPALLA + 1.0f, SPALLA_SU, -0.3f}, 3.2f, 3.0f), e.asta({0, 9.6f, -0.3f}, {SPALLA - 1.0f, SPALLA_SU, -0.3f}, 3.2f, 3.0f)), 3.4f);
        petto = fondi(petto, e.uovo({0, 0.6f, 0.6f}, {7.2f, 5.0f, 5.5f}), 3.0f), petto = fondi(petto, g.uovo({0, 0.2f, 0.2f}, {7.0f, 4.6f, 5.3f}), 2.4f);
        for (std::size_t i = 0; i < 2; ++i) petto = fondi(petto, w.asta(k.anca[i], k.anca[i] + (k.ginocchio[i] - k.anca[i]) * 0.5f, 3.9f * G, 3.6f * G), 1.8f);
        const float onde = petto > 1.4f ? 0.3f : pieghe({t.x * 1.0f, t.y + 0.25f * std::abs(t.x), t.z}, 0.42f, 3), corpo = petto - 0.95f * onde;
        s.u(corpo * 0.78f, PANNO, t.y > 0 ? TORACE : BACINO);
        // il corsaletto: una mantellina di rame coi dadi lungo l'orlo
        const float orlo = 6.6f + 0.045f * t.x * t.x * (t.z > 0 ? 0.6f : 0.4f), cupola = e.uovo({0, 7.4f, 0.3f}, {8.7f, 6.2f, 6.5f});
        s.u(std::max(cupola, orlo - t.y) * 0.85f, ELMO, TORACE), s.u(std::max(cupola - 0.32f, std::abs(t.y - orlo - 0.4f) - 0.55f) * 0.8f, ORO, TORACE);
        for (int i = 0; i < 12; ++i) { const float a = PI / 6 * (static_cast<float>(i) + 0.5f), x = 8.6f * std::sin(a), zz = 0.3f + 6.45f * std::cos(a); s.u(e.palla({x * 0.985f, 6.95f + 0.045f * x * x * (zz > 0 ? 0.6f : 0.4f), zz * 0.985f}, 0.62f), ACCIAIO, TORACE); }
        s.u(e.cily({0, 12.9f, 0.4f}, 0.8f, 4.9f, 0.3f), ORO, TORACE);
        // piombo sul petto, appeso a due cinghie, e la cintura dei pesi
        for (float x : {-2.9f, 2.9f}) s.u(e.asta({x, 7.6f, 6.3f}, {x * 0.9f, 3.0f, 6.4f}, 0.42f), CUOIO, TORACE);
        s.u(e.cassa({0, 2.9f, 6.5f}, {3.5f, 1.9f, 0.75f}, 0.5f), FERRO, TORACE);
        s.u(std::max(corpo - 0.5f, std::abs(b.y - CINTURA + 0.9f) - 1.05f) * 0.84f, CUOIO, BACINO);
        for (int i = 0; i < 7; ++i) { const float a = -1.65f + 0.55f * static_cast<float>(i), c = std::cos(a), n = std::sin(a); S o; o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c}; s.u(o.cassa({0, CINTURA - 1.0f, 6.55f + 0.75f * std::abs(n)}, {1.25f, 1.45f, 0.75f}, 0.35f), i == 3 ? ORO : FERRO, BACINO); }
        // le bombole
        for (float x : {-3.0f, 3.0f}) {
            s.u(e.asta({x, 0.6f, -8.4f}, {x, 8.8f, -8.4f}, 2.75f) , FELDGRAU, TORACE), s.u(e.cily({x, 12.2f, -8.4f}, 0.9f, 0.85f, 0.2f), ORO, TORACE), s.u(e.cassa({x, 13.3f, -8.4f}, {1.3f, 0.35f, 0.35f}, 0.15f), ROSSO, TORACE);
            for (float y : {1.9f, 7.6f}) s.u(e.cily({x, y, -8.4f}, 0.42f, 2.95f, 0.1f), ACCIAIO, TORACE);
            const V da = k.tor.fuori({x, 12.6f, -8.4f}), arr = k.tes.fuori({x * 0.92f, 1.0f, -7.0f}), mezzo = (da + arr) * 0.5f + k.tor.verso({x * 0.7f, 1.4f, -2.2f});
            s.u((std::min(w.asta(da, mezzo, 0.62f), w.asta(mezzo, arr, 0.62f)) - 0.09f * std::cos(dot(p - da, norm(arr - da)) * 6.0f)) * 0.8f, CUOIO, TORACE);
        }
        s.u(e.cassa({0, 4.8f, -8.0f}, {1.2f, 1.8f, 1.6f}, 0.3f), ORO, TORACE);
    }
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i], c = k.gomito[i], z = k.polso[i]; const float su = w.asta(a, c, 2.5f * B, 2.2f * B), giu = w.asta(c, z, 2.2f * B, 1.65f * B);
        const Pezzo bz = static_cast<Pezzo>(BRACCIO + i), az = static_cast<Pezzo>(AVAMBRACCIO + i); if (std::min(su, giu) > 2.6f) { s.lontano(std::min(su, giu) - 1.2f); continue; }
        const V l = k.f[BRACCIO + i].dentro(p), m = k.f[AVAMBRACCIO + i].dentro(p);
        s.u(fondi(su > 1.2f ? su - 0.3f : su - 0.95f * pieghe(l, 0.62f, 11.0f + static_cast<float>(i)), giu > 1.2f ? giu - 0.3f : giu - 0.95f * pieghe(m, 0.66f, 31.0f + static_cast<float>(i)), 1.0f) * 0.78f, PANNO, giu < su ? az : bz);
        s.u(std::max(w.asta(c, z, 2.9f, 2.55f), std::abs(m.y - 6.2f) - 0.85f) * 0.85f, ORO, az), s.u(std::max(w.asta(c, z, 2.5f, 2.15f), 6.6f - m.y) * 0.85f, CUOIO, az);         // il polsino di ottone e il guanto
        const Pezzo mz = static_cast<Pezzo>(MANO + i); const float d = w.palla(k.f[mz].fuori({0, q.mano[i].forma == PUGNO ? 0.0f : 1.8f, 0}), 4.4f);
        if (d > 1.0f) s.lontano(d); else { T r; const V o = k.f[mz].o; r.p = o + (p - o) * (1.0f / 1.24f); mano(r, k, i); s.u(r.d * 1.24f, CUOIO, mz); }
    }
    if (q.attrezzo & FIOCINA) { const V a = (q.a_terra ? q.ferro : k.f[MANO]).dentro(p); S h; h.p = a; const float d = h.asta({0, 1.2f, -5.0f}, {0, 1.2f, 25.0f}, q.canne > 0 ? 7.5f : 4.0f); if (d > 1.0f) s.lontano(d); else fiocina(s, a - V{0, -1.2f, 0} - V{0, 2.4f, 0}, q.granata, q.canne > 0, MANO); }
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[PIEDE + i].dentro(p); const float su = w.asta(a, c, 3.5f * G, 3.0f * G), giu = w.asta(c, z, 3.0f * G, 2.3f * G), pie = std::max(std::max(std::abs(f.x) - 3.8f, std::abs(f.y - 2.0f) - 3.0f), std::abs(f.z - 1.6f) - 7.6f);
        const float d = std::min(std::min(su, giu), pie); if (d > 2.0f) { s.lontano(d - 0.9f); continue; }
        const V l = k.f[COSCIA + i].dentro(p), m = k.f[STINCO + i].dentro(p); const Pezzo cz = static_cast<Pezzo>(COSCIA + i), sz = static_cast<Pezzo>(STINCO + i), pz = static_cast<Pezzo>(PIEDE + i);
        s.u(fondi(su > 2.0f ? su - 0.8f : su - 0.95f * pieghe(l, 0.52f, 51.0f + static_cast<float>(i)), giu > 1.6f ? giu - 0.4f : giu - 1.05f * pieghe(m, 0.62f, 71.0f + static_cast<float>(i)), 1.0f) * 0.78f, CALZONI, giu < su ? sz : cz);
        for (float y : {2.6f, 6.6f}) s.u(std::max(w.asta(c, z, 3.0f * G + 0.18f, 2.3f * G + 0.18f), std::abs(m.y - y) - 0.42f) * 0.85f, CUOIO, sz);
        S g; g.p = f * (1.0f / 1.32f); float tom = fondi(g.uovo({0, 1.7f, -0.7f}, {1.75f, 2.1f, 2.05f}), g.uovo({0, 1.25f, 3.2f}, {1.8f, 1.45f, 2.5f}), 1.2f) * 1.32f; tom = std::max(tom, 0.6f - f.y);
        s.u(tom * 0.86f, STIVALE, pz), s.u(std::max(tom - 0.28f, 5.0f - f.z) * 0.86f, ORO, pz), s.u(std::min(g.cassa({0, 0.45f, 2.2f}, {1.85f, 0.45f, 3.5f}, 0.25f), g.cassa({0, 0.45f, -1.5f}, {1.65f, 0.45f, 1.4f}, 0.25f)) * 1.3f, FERRO, pz);       // puntale d'ottone, suola di piombo
        s.u(g.cassa({0, 2.5f, 1.4f}, {1.95f, 0.30f, 0.6f}, 0.2f) * 1.3f, CUOIO, pz);
    }
    if (q.vampa) { const V a = k.f[MANO].dentro(p) - V{0, 0, 14.0f}; const float r = len(a); if (r > 7.0f) s.lontano(r - 6.0f); else { S o; o.p = a; float d = o.uovo({0, 0, 1.0f}, {1.6f, 1.6f, 2.6f}); for (int i = 0; i < 7; ++i) { const float u = 2 * PI / 7 * static_cast<float>(i) + 0.4f * static_cast<float>(q.vampa), l = 2.6f + 1.8f * caso(i, q.vampa, 4); d = fondi(d, o.palla({l * std::cos(u), l * std::sin(u), 1.0f + 2.0f * caso(i, q.vampa, 6)}, 1.1f), 0.9f); } s.u(d * 0.9f, OSSO, MANO); } }       // uno sbuffo d'aria, non una fiamma
    return s;
}
static void dipingi_palombaro(const Ossa& k, int, Pezzo z, V p, V n, Mat& m, float& v) {
    const V l = k.f[z].dentro(p);
    if (m == NERO && z == TESTA) {                                                  // il vetro: un riflesso obliquo, e dietro il chiarore verde della lampada interna
        const V h = k.tes.dentro(p); v = 0.20f + 0.05f * h.y; const float u = std::abs(h.x) < 3.0f && h.z > 0 ? h.x + h.y : h.z + h.y; if (std::abs(u - 1.7f) < 0.42f) v = 0.95f; else if (std::abs(u - 0.8f) < 0.20f) v = 0.72f; else if (h.y < -0.6f) v += 0.24f; v = cl(v, 0, 1); return;
    }
    if (m == ELMO) { const float r = rumore(l * 0.55f) + 0.35f * rumore(l * 1.7f); if (r > 0.93f) m = VERDE, v = 0.12f + 0.8f * v; else if (rumore({l.x * 1.6f, l.y * 0.5f, l.z * 1.6f}) > 0.80f) v += 0.12f; return; }     // verderame
    if (m == FERRO) { v = 0.75f * v + 0.18f * rumore(l * 0.9f); return; }
    if (m == FELDGRAU) { if (rumore(l * 1.2f) > 0.78f && rumore(l * 0.4f) > 0.45f) m = RUGGINE; if (z == TORACE && std::abs(l.y - 4.8f) < 0.55f) m = OSSO; return; }
    if (m == PANNO || m == CALZONI) {
        if (z == COSCIA || z == COSCIA_ || z == STINCO || z == STINCO_) { if (std::abs(l.x) < 0.16f) v *= 0.62f; if (z >= STINCO && l.y > 7.0f) v *= 0.80f; }
        if (z == TORACE && l.y > 1.0f && l.x > 4.2f && l.x < 6.6f && l.y < 3.6f && l.z > 0) { v *= 0.86f; if (std::abs(l.x - 4.3f) < 0.16f || std::abs(l.x - 6.5f) < 0.16f || std::abs(l.y - 1.1f) < 0.16f || std::abs(l.y - 3.5f) < 0.16f) v *= 0.6f; }        // una toppa
        const float r = rumore(l * 0.35f); if (r > 0.72f) v *= 0.84f; (void)n;
    }
}
constexpr Voce POSE_PALOMBARO[] = {{"fermo", 1, 16}, {"passo0", 1, 16}, {"passo1", 1, 16}, {"passo2", 1, 16}, {"passo3", 1, 16}, {"passo4", 1, 16}, {"passo5", 1, 16}, {"mira", 1, 16}, {"fuoco0", 1, 16}, {"fuoco1", 1, 16},
    {"scarica0", 1, 16}, {"scarica1", 1, 16}, {"scoperto", 1, 16}, {"dolore0", 1, 16}, {"cade0", 1, 16}, {"cade1", 1, 16}, {"cade2", 1, 16}, {"cade3", 1, 16}};
static Posa posa_palombaro(const char* nome, int) {
    const std::string n = nome; const char* come = n.starts_with("scarica") ? (n == "scarica0" ? "martello0" : "martello2") : nome; Posa q = posa_capo(come, 3);
    SPALLA = 9.0f, SPALLA_SU = 8.2f, ANCA = 4.0f, OMERO = 8.7f, RADIO = 8.3f; const float f = 2 * PI * static_cast<float>(n.back() - '0') / 6.0f;
    q.attrezzo = FIOCINA, q.granata = true, q.canne = 0, q.bocca = false, q.pozza = false, q.ferite = 0; const bool passo = n.starts_with("passo");
    auto tiene = [&](V o, float g, float china) { Mano m; m.f = verso(o, g, china); m.forma = PUGNO, m.gomito = {-0.9f, -0.3f, -0.8f}; q.mano[0] = m; q.mano[1] = pugno(m.f, {0.2f, -0.4f, 7.4f}, {0.9f, -0.8f, 0.1f}); };
    if (n == "fermo") tiene({-7.0f, 24.6f, 8.0f}, 0.75f, -0.35f);
    else if (passo) tiene({-7.4f, 25.0f + 0.5f * std::cos(2 * f), 7.6f}, 0.72f, -0.22f), q.giro_torace.x *= 0.5f;
    else if (n == "mira" || n.starts_with("fuoco")) { const float u = n == "fuoco0" ? 1.0f : n == "fuoco1" ? 0.5f : 0; q.giro_torace = {-0.42f, 0.04f - 0.10f * u, 0}, q.giro_testa = {0.40f, 0.06f, 0}, q.vampa = n == "fuoco0" ? 1 : n == "fuoco1" ? 2 : 0, q.granata = n == "mira"; tiene({-6.4f, 31.0f + 0.7f * u, 8.4f - 2.0f * u}, 0.04f, -0.02f - 0.10f * u); }
    else if (n == "scarica0") { q.canne = 1; F g; g.o = {-3.4f, 42.0f, 9.0f}, g.z = norm(V{0.10f, -0.72f, 0.70f}), g.y = norm(V{0, 0.70f, 0.72f}), g.x = cross(g.y, g.z); Mano m; m.f = g, m.forma = PUGNO, m.gomito = {-1, 0.1f, 0.2f}; q.mano[0] = m, q.mano[1] = pugno(g, {0.2f, -0.4f, 6.0f}, {1, -0.1f, 0.2f}); }
    else if (n == "scarica1") { q.canne = 1; F g; g.o = {-2.8f, 26.0f, 9.6f}, g.z = norm(V{0.08f, -0.94f, 0.34f}), g.y = norm(V{0, 0.34f, 0.94f}), g.x = cross(g.y, g.z); Mano m; m.f = g, m.forma = PUGNO, m.gomito = {-1, 0, 0}; q.mano[0] = m, q.mano[1] = pugno(g, {0.2f, -0.4f, 6.0f}, {1, 0, 0}); q.bacino.y = 20.0f, q.giro_torace.y = 0.42f; }
    else if (n == "scoperto") { q.granata = false; F g = verso({-10.4f, 19.0f, 5.0f}, 0.3f, 0.9f); Mano m; m.f = g, m.forma = PUGNO, m.gomito = {-0.8f, 0, -1}; q.mano[0] = m; Mano r; r.f.o = {8.0f, 33.0f, 7.4f}, r.f.y = norm(V{-0.7f, 0.7f, 0.1f}), r.f.z = norm(V{-0.5f, -0.4f, -0.8f}), r.f.z = norm(r.f.z - r.f.y * dot(r.f.z, r.f.y)), r.f.x = cross(r.f.y, r.f.z), r.gomito = {1, -0.4f, 0}; q.mano[1] = r; }        // si tiene l'elmo
    else if (n == "dolore0") tiene({-8.4f, 23.4f, 6.4f}, 0.6f, 0.30f), q.granata = false;
    else if (n == "cade3") q.a_terra = true, q.granata = false, q.ferro = verso({-19.0f, 1.2f, 6.0f}, 0.8f, 0.0f, 1.4f);
    else q.attrezzo = 0;
    return q;
}
#define CORPO palombaro
#define POSA posa_palombaro
#define DIPINGI dipingi_palombaro
#define ELENCO POSE_PALOMBARO
