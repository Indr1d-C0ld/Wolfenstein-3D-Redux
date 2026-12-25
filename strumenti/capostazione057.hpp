// Il Capostazione: cappotto lungo a doppio petto, berretto rosso, baffi bianchi; pistola nella destra, lanterna nella sinistra, paletta e fischietto.
// Materiali presi in prestito: COPRICAPO il panno rosso, FASCIA la banda nera, ORO i bottoni e i galloni, LUCE il vetro della lanterna,
// ELMO la lacca rossa di lanterna e paletta, VERDE il guanto bianco.
#pragma once
#include "capi050.hpp"
#undef CORPO
#undef POSA
#undef DIPINGI
#undef ELENCO
enum { LANTERNA = 64, PALETTA = 128, FISCHIETTO = 256 };

static void berretto_rosso(T& s, V h) {                                             // tamburo dritto, piatto poco piu' largo, banda nera col gallone, visiera lucida
    S q; q.p = h; const V p{h.x, h.y - 0.35f - 0.09f * h.z, h.z}; const float r = std::hypot(p.x / 3.42f, (p.z + 0.1f) / 3.86f), o = (r - 1.0f) * 3.4f;
    s.u(std::max(o + 0.18f * (p.y - 3.4f) * -0.3f, std::abs(p.y - 3.4f) - 2.0f) * 0.85f, COPRICAPO, CAPPELLO);
    s.u((std::max(o - 0.42f, std::abs(p.y - 5.3f) - 0.42f) - 0.12f) * 0.85f, COPRICAPO, CAPPELLO);
    s.u(std::max(o - 0.14f, std::abs(p.y - 2.05f) - 0.72f) * 0.9f, FASCIA, CAPPELLO); for (float y : {1.22f, 2.9f}) s.u(std::max(o - 0.24f, std::abs(p.y - y) - 0.17f) * 0.9f, ORO, CAPPELLO);
    const V w{h.x, h.y - 1.5f + 0.34f * (h.z - 3.0f), h.z}; s.u(std::max(std::max((std::hypot(w.x / 3.3f, (w.z - 0.5f) / 4.75f) - 1.0f) * 3.2f, std::abs(w.y) - 0.22f), 1.9f - w.z) * 0.9f, NERO, CAPPELLO);
    { S e; e.p = {h.x, h.y - 2.7f, h.z}; s.u(e.cilz({0, 0, 3.9f}, 0.35f, 0.85f, 0.15f), ORO, CAPPELLO); for (float x : {-1.0f, 1.0f}) s.u(e.uovo({x * 1.55f, 0.05f, 3.6f}, {0.95f, 0.36f, 0.35f}), ORO, CAPPELLO); }     // una ruota alata
}
static void testa_vecchia(T& s, const Ossa& k) {
    testa(s, k, 0); const V h = k.tes.dentro(s.p); S q; q.p = h; const float cute = q.uovo({0, 1.0f, -0.7f}, {3.14f, 3.24f, 3.68f});
    s.u(std::max(std::max(cute, h.y - 2.2f), std::max(h.z - 0.2f, -2.3f - h.y)) * 0.9f + 0.2f * (rumore({h.x * 2.6f, h.y * 0.7f, h.z * 2.6f}) - 0.5f), CAPELLI, TESTA);
    for (float x : {-1.0f, 1.0f}) {                                                 // baffi a manubrio, favoriti, sopracciglia folte
        s.u(q.asta({x * 0.25f, -1.72f, 3.45f}, {x * 2.1f, -2.05f, 2.75f}, 0.62f, 0.42f) + 0.10f * (rumore(h * 3.0f) - 0.5f), CAPELLI, TESTA), s.u(q.asta({x * 2.1f, -2.05f, 2.75f}, {x * 3.1f, -1.15f, 2.35f}, 0.40f, 0.14f), CAPELLI, TESTA);
        s.u(q.uovo({x * 2.55f, -1.75f, 0.75f}, {0.75f, 1.75f, 1.35f}) + 0.3f * (rumore(h * 2.0f) - 0.5f), CAPELLI, TESTA), s.u(q.asta({x * 0.55f, 0.80f, 3.10f}, {x * 1.95f, 0.98f, 2.55f}, 0.34f, 0.24f), CAPELLI, TESTA);
    }
}
static void lanterna_mano(T& s, V h, Pezzo z) {                                     // appesa alla mano: l'origine e' il manico
    S q; q.p = (h + V{0, 15.4f, 0} * 0.92f) * (1.0f / 0.92f); auto u = [&](float d, Mat m) { s.u(d * 0.92f, m, z); };
    u(q.cily({0, 1.6f, 0}, 1.6f, 3.6f, 0.5f), ELMO), u(q.anello({0, 3.4f, 0}, 3.2f, 0.42f), ORO), u(q.tornio({{0, 4.0f}, {2.4f, 4.0f}, {3.0f, 6.4f}, {2.5f, 9.4f}, {0, 9.8f}}), LUCE);
    for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i) + 0.4f, x = std::cos(a), y = std::sin(a); u(q.asta({3.3f * x, 3.6f, 3.3f * y}, {2.8f * x, 10.0f, 2.8f * y}, 0.30f), ORO); }
    u(q.tornio({{0, 9.8f}, {3.4f, 9.8f}, {2.7f, 11.0f}, {1.7f, 11.6f}, {1.7f, 13.0f}, {2.2f, 13.5f}, {0, 14.0f}}), ELMO), u(std::max(q.anelloz({0, 11.8f, 0}, 3.7f, 0.34f), 11.0f - q.p.y), ACCIAIO);
}
static void paletta(T& s, V g, Pezzo z) {                                           // manico lungo y, disco rosso bordato di bianco rivolto a +z
    S q; q.p = g; s.u(q.asta({0, -3.4f, 0}, {0, 8.4f, 0}, 0.52f), LEGNOY, z), s.u(q.asta({0, 7.4f, 0}, {0, 9.0f, 0}, 0.75f), ORO, z);
    s.u(q.cilz({0, 13.2f, 0}, 0.32f, 4.8f, 0.15f), VERDE, z), s.u(q.cilz({0, 13.2f, 0}, 0.42f, 3.5f, 0.15f), ELMO, z);
}
static T capostazione(const Ossa& k, int, V p) {
    T s; s.p = p; S w; w.p = p; const Posa& q = k.q; constexpr float B = 1.10f, G = 1.02f;
    { const float d = w.palla(k.tes.o, 7.4f); if (d > 1.5f) s.lontano(d); else testa_vecchia(s, k); }
    { const V h = k.f[CAPPELLO].dentro(p); const float d = len(h - V{0, 2.8f, 0}) - 7.2f; if (d > 1.5f) s.lontano(d); else berretto_rosso(s, h); }
    const V t = k.tor.dentro(p), b = k.bac.dentro(p); float corpo = 1e6f, falda = 1e6f;
    const float largo = std::min(w.asta(k.tor.fuori({-5.0f, 7.0f, 0}), k.tor.fuori({5.0f, 7.0f, 0}), 9.0f), w.asta(k.bac.fuori({0, -9.0f, 0}), k.tor.fuori({0, 2.0f, 0}), 12.6f));
    const bool vicino = largo < 1.5f;
    if (!vicino) s.lontano(largo);
    else {
        S e; e.p = t; S g; g.p = b;
        float petto = fondi(e.uovo({0, 6.2f, 0.4f}, {6.7f, 6.4f, 4.7f}), std::min(e.asta({0, 9.9f, -0.35f}, {-SPALLA + 1.0f, SPALLA_SU + 0.1f, -0.3f}, 2.8f, 2.6f), e.asta({0, 9.9f, -0.35f}, {SPALLA - 1.0f, SPALLA_SU + 0.1f, -0.3f}, 2.8f, 2.6f)), 3.2f);
        petto = fondi(petto, e.uovo({0, 1.0f, 0.4f}, {5.5f, 5.0f, 4.3f}), 3.0f), petto = fondi(petto, g.uovo({0, 0.6f, 0.2f}, {5.6f, 4.4f, 4.4f}), 2.4f);
        corpo = petto - 0.5f * (petto > 1.4f ? 0.3f : pieghe({t.x * 1.1f, t.y + 0.25f * std::abs(t.x), t.z}, 0.46f, 3)); s.u(corpo * 0.80f, PANNO, TORACE);
        // la falda scende sotto il ginocchio e si apre davanti a ogni passo
        const float orlo = -15.6f + 0.4f * std::sin(b.x * 1.1f), scende = CINTURA - b.y, ax = 5.5f + 0.19f * scende, az = 4.5f + 0.18f * scende;
        falda = (std::hypot(b.x / ax, b.z / az) - 1.0f) * az;
        for (std::size_t i = 0; i < 2; ++i) falda = fondi(falda, w.asta(k.anca[i], k.ginocchio[i], 3.8f, 3.7f), 1.8f), falda = fondi(falda, w.asta(k.ginocchio[i], k.ginocchio[i] + (k.caviglia[i] - k.ginocchio[i]) * 0.40f, 3.9f), 1.8f);
        falda -= falda > 1.4f ? 0.2f : 0.55f * liscia(CINTURA, orlo, b.y) * std::sin(std::atan2(b.x, b.z) * 8.0f + 1.2f) + 0.35f * pieghe({b.y * 0.5f, b.x * 1.2f, b.z}, 0.7f, 17);
        falda = std::max(falda, std::max(b.y - CINTURA, orlo - b.y)); falda = std::max(falda, b.z > 0 && b.y < -2.0f ? 0.25f + 0.09f * (-2.0f - b.y) - std::abs(b.x + 1.2f) : -9.0f);
        s.u(falda * 0.80f, PANNO, BACINO);
        const float vita = std::min(corpo, falda);
        s.u(std::max(vita - 0.45f, std::abs(b.y - CINTURA) - 0.85f) * 0.84f, CUOIO, BACINO), s.u(g.cassa({0, CINTURA, 4.95f}, {1.4f, 1.1f, 0.4f}, 0.25f), ORO, BACINO);
        // bavero, risvolti, due file di bottoni, spalline
        s.u((std::hypot(std::hypot(t.x / 1.05f, t.z - 0.2f) - 3.1f, (t.y - 12.0f - 0.10f * t.z) * 0.6f) - 0.62f) * 0.85f, PANNO, TORACE), s.u(e.asta({0, 11.4f, 0}, {0, 12.9f, 0.3f}, 2.75f, 2.4f), VERDE, TORACE);
        for (float x : {-1.0f, 1.0f}) {
            s.u(e.asta({x * 1.3f, 11.9f, 2.4f}, {x * 2.5f, 7.8f, 4.75f}, 0.95f, 0.50f), PANNO, TORACE);
            for (float y : {7.4f, 4.6f, 1.8f}) s.u(e.palla({x * 2.5f, y, 4.95f - 0.06f * (7.4f - y)}, 0.50f), ORO, TORACE);
            s.u(e.cassa({x * (SPALLA - 0.9f), SPALLA_SU + 2.75f, -0.2f}, {2.1f, 0.35f, 1.25f}, 0.3f), COPRICAPO, TORACE), s.u(e.palla({x * (SPALLA - 2.4f), SPALLA_SU + 3.1f, -0.2f}, 0.42f), ORO, TORACE);
        }
        s.u(e.asta({0, 11.3f, 2.7f}, {0, 8.4f, 4.4f}, 0.60f, 0.70f), NERO, TORACE);
        // la borsa a tracolla, sul fianco sinistro, e la catena del fischietto
        const V n = norm(V{9.0f, 11.0f, 0}); const float su = (t.x + 4.6f) * n.x + (t.y - 10.4f) * n.y; s.u(std::max(std::max(corpo - 0.35f, std::abs(su) - 0.62f), -t.y - 1.0f) * 0.84f, CUOIO, TORACE);
        s.u(g.cassa({7.4f, -2.6f, 0.4f}, {1.5f, 3.2f, 3.6f}, 0.7f), CUOIO, BACINO), s.u(g.cassa({8.6f, -1.4f, 0.4f}, {0.5f, 2.1f, 3.7f}, 0.3f), CUOIO, BACINO), s.u(g.cassa({9.1f, -3.0f, 0.4f}, {0.3f, 0.7f, 0.6f}, 0.2f), ORO, BACINO);
        if (!(q.attrezzo & FISCHIETTO)) s.u(e.asta({-2.5f, 7.6f, 4.9f}, {-4.4f, 5.6f, 4.4f}, 0.22f), ORO, TORACE), s.u(e.asta({-4.4f, 5.6f, 4.5f}, {-4.4f, 4.2f, 4.6f}, 0.42f), ACCIAIO, TORACE);
        s.u(e.asta({0, 10.0f, 0}, {0, 14.2f, 0.5f}, 2.3f, 2.1f), PELLE, TESTA);
    }
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i], c = k.gomito[i], z = k.polso[i]; const float su = w.asta(a, c, 2.45f * B, 2.05f * B), giu = w.asta(c, z, 2.05f * B, 1.55f * B);
        const Pezzo bz = static_cast<Pezzo>(BRACCIO + i), az = static_cast<Pezzo>(AVAMBRACCIO + i), mz = static_cast<Pezzo>(MANO + i);
        if (std::min(su, giu) > 2.6f) s.lontano(std::min(su, giu) - 1.2f);
        else {
            const V l = k.f[BRACCIO + i].dentro(p), m = k.f[AVAMBRACCIO + i].dentro(p);
            s.u(fondi(su > 1.2f ? su - 0.3f : su - 0.85f * (0.5f + 0.7f * liscia(3.0f, 8.0f, l.y)) * pieghe(l, 0.74f, 11.0f + static_cast<float>(i)), giu > 1.2f ? giu - 0.3f : giu - 0.80f * (1.1f - 0.7f * liscia(1.0f, 6.0f, m.y)) * pieghe(m, 0.80f, 31.0f + static_cast<float>(i)), 0.9f) * 0.78f, PANNO, giu < su ? az : bz);
            s.u(std::max(w.asta(c, z, 2.55f, 2.15f), std::abs(m.y - 5.8f) - 1.35f) * 0.85f, PANNO, az), s.u(std::max(w.asta(c, z, 2.66f, 2.26f), std::abs(m.y - 4.5f) - 0.20f) * 0.85f, ORO, az), s.u(std::max(w.asta(c, z, 2.66f, 2.26f), std::abs(m.y - 5.3f) - 0.20f) * 0.85f, ORO, az);
        }
        const float d = w.palla(k.f[mz].fuori({0, q.mano[i].forma == PUGNO ? 0.0f : 1.8f, 0}), 4.0f);
        if (d > 1.0f) s.lontano(d); else { T m; const V o = k.f[mz].o; m.p = o + (p - o) * (1.0f / 1.08f); mano(m, k, i); s.u(m.d * 1.08f, VERDE, mz); }
    }
    if (q.arma) { const float d = w.asta(k.f[ARMA_].fuori({0, 0, 0}), k.f[ARMA_].fuori({0, 0, 4.0f}), 4.0f); if (d > 1.0f) s.lontano(d); else pistola(s, k.f[ARMA_].dentro(p)); }
    if (q.a_terra) { S e; e.p = q.ferro.dentro(p); const float d = e.asta({0, -1, 0}, {0, 0, 4.0f}, 4.0f); if (d > 1.0f) s.lontano(d); else pistola(s, e.p); }
    if (q.attrezzo & LANTERNA) { const V o = q.a_terra ? q.ferro2.dentro(p) : p - k.f[MANO_].o; S e; e.p = o; const float d = e.asta({0, -13.0f, 0}, {0, -1.0f, 0}, 4.6f); if (d > 1.0f) s.lontano(d); else lanterna_mano(s, o, MANO_); }
    if (q.attrezzo & PALETTA) { const V o = k.f[MANO].dentro(p); S e; e.p = o; const float d = e.asta({0, -3.0f, 0}, {0, 13.0f, 0}, 5.4f); if (d > 1.0f) s.lontano(d); else paletta(s, o, MANO); }
    if (q.attrezzo & FISCHIETTO) { S e; e.p = k.tes.dentro(p); s.u(e.asta({0, -2.5f, 3.4f}, {0.3f, -2.6f, 5.4f}, 0.42f), ACCIAIO, TESTA), s.u(e.cilx({0.4f, -3.0f, 5.6f}, 0.5f, 0.8f, 0.2f), ACCIAIO, TESTA); }
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[PIEDE + i].dentro(p);
        const float su = w.asta(a, c, 3.45f * G, 2.80f * G), giu = w.asta(c, z, 2.70f * G, 1.95f * G), pie = std::max(std::max(std::abs(f.x) - 3.0f, std::abs(f.y - 1.8f) - 2.6f), std::abs(f.z - 1.6f) - 6.8f), d = std::min(std::min(su, giu), pie);
        if (d > 2.0f) { s.lontano(d - 0.9f); continue; }
        const V l = k.f[COSCIA + i].dentro(p), m = k.f[STINCO + i].dentro(p); const Pezzo cz = static_cast<Pezzo>(COSCIA + i), sz = static_cast<Pezzo>(STINCO + i), pz = static_cast<Pezzo>(PIEDE + i);
        s.u(fondi(su > 2.0f ? su - 1.0f : su - 0.95f * pieghe(l, 0.58f, 51.0f + static_cast<float>(i)), std::max(giu, m.y - 6.0f), 1.0f) * 0.78f, CALZONI, giu < su ? sz : cz);
        S g; g.p = f * (1.0f / 1.10f); float st = std::max(w.asta(c + (z - c) * 0.36f, z, 2.45f, 1.80f) - 0.25f * liscia(5.5f, 8.6f, m.y) * pieghe(m, 1.35f, 91.0f), 3.4f - m.y);
        float tom = fondi(g.uovo({0, 1.55f, -0.7f}, {1.62f, 1.75f, 1.95f}), g.asta({0, 1.95f, 0.4f}, {0, 1.05f, 3.4f}, 1.35f, 1.12f), 1.2f); tom = fondi(tom, g.uovo({0, 1.0f, 3.55f}, {1.62f, 1.12f, 2.05f}), 0.9f) * 1.10f;
        s.u(std::max(fondi(st, tom, 1.0f), 0.35f - f.y) * 0.86f, STIVALE, m.y < 7.5f && f.y > 2.8f ? sz : pz), s.u(std::min(g.cassa({0, 0.32f, 2.2f}, {1.55f, 0.32f, 3.25f}, 0.3f), g.cassa({0, 0.55f, -1.5f}, {1.42f, 0.55f, 1.1f}, 0.2f)) * 1.1f, SUOLA, pz);
    }
    if (q.vampa) vampa(s, k.f[ARMA_].dentro(p) - V{0, 0.8f, 5.6f}, q.vampa);
    if (q.pozza) { const V c = k.tor.fuori({0, 6, 0}); const float o = std::hypot((p.x - c.x) / 14.0f, (p.z - c.z) / 12.0f) + 0.45f * (rumore({p.x * 0.28f, 1, p.z * 0.28f}) - 0.5f); s.u(std::max((o - 1.0f) * 6.0f, std::abs(p.y) - 0.20f) * 0.7f, SANGUE, TERRA); }
    return s;
}
static void dipingi_capostazione(const Ossa& k, int, Pezzo z, V p, V n, Mat& m, float& v) {
    if (z == TESTA && m == PELLE) { dipingi(k, 0, z, p, n, m, v); if (m == CUOIO) m = PELLE, v = 0.55f; return; }
    if (m == LUCE) { const V l = z == MANO_ ? (k.q.a_terra ? k.q.ferro2.dentro(p) : p - k.f[MANO_].o) : V{}; const float y = l.y + 8.2f, r = std::hypot(l.x, l.z); v = cl(1.0f - 0.10f * std::abs(y) * std::abs(y) - 0.05f * r, 0.25f, 1); return; }
    if (m != PANNO) return;
    const V t = k.tor.dentro(p), b = k.bac.dentro(p);
    if (z == TORACE && t.z > 0 && t.y < 7.8f && t.y > 0 && std::abs(t.x + 3.6f) < 0.12f) v *= 0.55f;                                       // il bordo della giacca, chiusa a destra
    if (z == TORACE && t.z <= 0 && std::abs(t.x) < 0.12f) v *= 0.62f;
    if (z == BACINO) { if (b.y < -14.2f) v *= 0.78f; for (float x : {-4.4f, 4.4f}) if (b.z > 0 && std::abs(b.x - x) < 1.5f && std::abs(b.y + 0.9f) < 0.55f) v *= std::abs(b.y + 0.9f) > 0.38f ? 0.5f : 1.12f; if (b.z <= 0 && std::abs(b.x) < 0.14f) v *= 0.5f; }
    if (k.q.ferite & 1 && z == TORACE) { const float r = std::hypot(t.x - 2.6f, (t.y - 5.6f) * (t.y < 5.6f ? 0.55f : 1.0f)) + 1.4f * (rumore(p * 0.9f) - 0.5f); if (t.z > 0 && r < 2.4f) m = SANGUE, v = 0.18f + 0.45f * v; }
}
constexpr Voce POSE_CAPOSTAZIONE[] = {{"fermo", 1, 16}, {"passo0", 1, 16}, {"passo1", 1, 16}, {"passo2", 1, 16}, {"passo3", 1, 16}, {"passo4", 1, 16}, {"passo5", 1, 16}, {"mira", 1, 16}, {"fuoco0", 1, 16}, {"fuoco1", 1, 16},
    {"lancia0", 1, 16}, {"lancia1", 1, 16}, {"fischio0", 1, 16}, {"fischio1", 1, 16}, {"scoperto", 1, 16}, {"dolore0", 1, 16}, {"cade0", 1, 16}, {"cade1", 1, 16}, {"cade2", 1, 16}, {"cade3", 1, 16}};
static Posa posa_capostazione(const char* nome, int) {
    const std::string n = nome; const bool passo = n.starts_with("passo"), cade = n.starts_with("cade"); const float f = 2 * PI * static_cast<float>(n.back() - '0') / 6.0f;
    Posa q = posa_capo(passo || cade || n == "dolore0" || n == "fermo" ? nome : "mira", 2);
    SPALLA = 7.2f, SPALLA_SU = 9.2f, ANCA = 3.2f, OMERO = 8.3f, RADIO = 7.7f; q.attrezzo = LANTERNA, q.canne = 0;
    auto presa = [&](std::size_t i, V o, V y, V z, V polo) { Mano m; m.f.o = o, m.f.y = norm(y), m.f.z = norm(z - m.f.y * dot(z, m.f.y)), m.f.x = cross(m.f.y, m.f.z), m.forma = PUGNO, m.gomito = polo; q.mano[i] = m; };
    auto pistola_ = [&](V o, float china, float g, V polo) { q.arma = 1, q.ferro = verso(o, g, china), q.mano[0] = pugno(q.ferro, {0, -1.40f, 0.05f}, polo, 0.10f); };
    auto appesa = [&](V o) { presa(1, o, {0.15f, 0, 1}, {0, -1, 0}, {0.6f, 0, -1}); };                                                       // il braccio lungo il fianco
    auto alzata = [&](V o, V polo = {0.8f, -1, -0.2f}) { presa(1, o, {1, 0.1f, 0}, {0.1f, 0.1f, 1}, polo); };                                  // la lanterna tenuta avanti
    if (n == "fermo") { q.giro_torace = {0.05f, 0.0f, 0}, q.giro_testa = {-0.10f, 0.04f, 0}; pistola_({-9.4f, 21.6f, 2.2f}, 1.10f, 0.05f, {-0.3f, 0, -1}); alzata({9.6f, 34.0f, 8.4f}); }
    else if (passo) { const float c = std::cos(f); pistola_({-9.0f, 23.4f + 0.4f * std::cos(2 * f), 3.4f - 3.0f * c}, 0.80f, 0.05f, {-0.4f, 0, -1}); alzata({9.6f, 33.4f + 0.7f * std::cos(2 * f), 8.0f + 1.6f * c}); }
    else if (n == "mira" || n.starts_with("fuoco")) {                               // di fianco, il braccio teso come al tiro a segno
        const float u = n == "fuoco0" ? 1.0f : n == "fuoco1" ? 0.5f : 0; q.vampa = n == "fuoco0" ? 1 : n == "fuoco1" ? 2 : 0;
        q.bacino = {0, 23.0f, 0}, q.giro_bacino = {0.30f, 0, 0}, q.giro_torace = {0.42f, 0.02f - 0.05f * u, 0}, q.giro_testa = {-0.62f, 0.05f, 0}, q.piede = {{{-3.4f, 0, 4.4f}, {3.8f, 0, -4.2f}}}, q.giro_piede = {{{-0.05f, 0, 0}, {0.75f, 0, 0}}};
        pistola_({-3.4f, 38.4f + 1.0f * u, 14.6f - 1.4f * u}, -0.16f * u, 0.0f, {-0.7f, -1, 0}); alzata({12.6f, 35.0f, 2.4f}, {0.6f, -1, -0.5f});
    } else if (n == "lancia0") {                                                    // il braccio indietro, la lanterna alta
        q.bacino = {0.5f, 22.6f, -1.6f}, q.giro_torace = {-0.55f, -0.18f, -0.08f}, q.giro_testa = {0.50f, 0.12f, 0}, q.piede = {{{-3.6f, 0, 4.0f}, {4.2f, 0, -5.2f}}}, q.giro_piede = {{{0, 0, 0}, {0.6f, 0, 0}}}; q.bocca = true;
        pistola_({-10.6f, 27.4f, 5.6f}, 0.55f, 0.2f, {-0.9f, 0, -0.8f}); presa(1, {11.6f, 45.6f, -5.0f}, {1, 0, 0.2f}, {0, 1, 0.1f}, {0.9f, 0.1f, -0.5f});
    } else if (n == "lancia1") {                                                    // ha lasciato: il corpo segue il braccio
        q.bacino = {-0.3f, 22.0f, 2.2f}, q.giro_torace = {0.50f, 0.30f, 0.06f}, q.giro_testa = {-0.42f, -0.22f, 0}, q.piede = {{{-3.8f, 0, 4.8f}, {3.6f, 1.0f, -6.0f}}}, q.giro_piede = {{{0, 0, 0}, {0.2f, 0.6f, 0}}}; q.bocca = true, q.attrezzo = 0;
        pistola_({-9.8f, 25.0f, -0.6f}, 0.7f, 0.1f, {-0.8f, 0, -1}); Mano m; m.f.o = {3.4f, 33.6f, 16.4f}, m.f.y = norm(V{-0.1f, -0.1f, 1}), m.f.z = norm(V{0, -1, -0.1f}), m.f.x = cross(m.f.y, m.f.z), m.gomito = {1, 0.1f, 0}, m.forma = TESA; q.mano[1] = m;
    } else if (n.starts_with("fischio")) {                                          // fischietto alle labbra, e la paletta sale
        const bool su = n == "fischio1"; q.bacino = {0, 23.6f, 0}, q.giro_bacino = {}, q.giro_torace = {-0.10f, su ? -0.08f : 0.04f, 0}, q.giro_testa = {0.08f, su ? -0.10f : 0.02f, 0}, q.piede = {{{-3.4f, 0, 0.6f}, {3.4f, 0, 0.2f}}}, q.giro_piede = {{{-0.25f, 0, 0}, {0.25f, 0, 0}}};
        q.arma = 0, q.fondina = true, q.attrezzo = LANTERNA | PALETTA | (su ? FISCHIETTO : 0);
        if (su) presa(0, {-10.4f, 41.4f, 5.6f}, {-0.22f, 1, 0.05f}, {0, 0, 1}, {-1, -0.2f, 0}); else presa(0, {-9.4f, 27.0f, 8.6f}, {-0.1f, 0.8f, 0.55f}, {0, -0.55f, 0.8f}, {-0.6f, -0.4f, -1});
        alzata({10.4f, 32.0f, 7.0f});
    } else if (n == "scoperto") {                                                   // cambia il caricatore, chino sull'arma; la lanterna gli pende dal polso
        q.bacino = {0, 22.4f, -0.4f}, q.giro_bacino = {}, q.giro_torace = {0.06f, 0.30f, 0}, q.giro_testa = {-0.05f, 0.26f, 0.05f}, q.piede = {{{-4.4f, 0, 1.6f}, {4.2f, 0, -1.8f}}}, q.giro_piede = {{{-0.3f, 0, 0}, {0.35f, 0, 0}}};
        pistola_({-3.0f, 28.6f, 10.6f}, -0.5f, 0.55f, {-1, -0.5f, -0.2f}); presa(1, {3.4f, 27.0f, 11.0f}, {0.4f, 0.9f, 0.1f}, {-1, 0.2f, 0.3f}, {1, -0.5f, -0.1f});
    } else if (n == "dolore0") { pistola_({-10.6f, 27.0f, 5.0f}, 0.4f, -0.3f, {-0.8f, 0, -1}); alzata({12.4f, 33.6f, 3.4f}); q.bocca = true; }
    else if (n == "cade3") { q.a_terra = true, q.arma = 0; q.ferro = verso({-15.0f, 0.8f, 9.0f}, 0.8f, 0.0f, 1.5f); q.ferro2 = verso({17.0f, 3.2f, 8.0f}, 0.5f, 1.45f, 0.0f); }
    else q.arma = 0, q.attrezzo = 0;
    return q;
}
static V bocca_capostazione(const Ossa& k, int, V o) { return k.f[ARMA_].dentro(o) - V{0, 0.9f, 5.6f}; }
#define bocca_di bocca_capostazione
#define CORPO capostazione
#define POSA posa_capostazione
#define DIPINGI dipingi_capostazione
#define ELENCO POSE_CAPOSTAZIONE
