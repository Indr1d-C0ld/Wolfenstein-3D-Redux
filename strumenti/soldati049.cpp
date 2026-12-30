// Gli uomini come modelli nostri: uno scheletro con braccia e gambe che si piegano, un'uniforme per tipo, resi a tinte piene da sedici angoli.
// Misure prese dai soldati del 1992 (un'unita' = un punto dei fotogrammi 64 x 64), testa un poco piu' piccola e spalle larghe: uomini adulti.
// Il corpo guarda verso +z; x cresce verso la sua sinistra, che per chi lo guarda e' la destra.
// Uso: soldati049 uscita.raw fili tipo [posa ...]   tipo: 0 guardia, 1 ss, 2 ufficiale, 3 mutante. Senza pose le rende tutte.
//      per ogni quadro: posa, vista, larghezza, altezza, appoggio x e y, poi materiale e tono a punto. Fuori dalle pose: "elenco" stampa i nomi.
#include "solidi.hpp"

#include <cstring>
#include <string>

static V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float liscia(float a, float b, float x) { const float t = cl((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

// --- riferimenti: ogni pezzo ha il suo, cosi' pieghe e bottoni restano attaccati quando si muove
struct F {
    V o{0, 0, 0}, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    V dentro(V p) const { const V q = p - o; return {dot(q, x), dot(q, y), dot(q, z)}; }
    V verso(V l) const { return x * l.x + y * l.y + z * l.z; }
    V fuori(V l) const { return o + verso(l); }
};
// gira: gira > 0 verso la sua sinistra, china > 0 in avanti, piega > 0 verso la sua destra
static F gira(float g, float china, float piega) {
    auto r = [&](V v) {
        float c = std::cos(piega), s = std::sin(piega); v = {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
        c = std::cos(china), s = std::sin(china); v = {v.x, v.y * c - v.z * s, v.y * s + v.z * c};
        c = std::cos(g), s = std::sin(g); return V{v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
    };
    return {{0, 0, 0}, r({1, 0, 0}), r({0, 1, 0}), r({0, 0, 1})};
}
static F figlio(const F& a, V l, const F& r) { return {a.fuori(l), a.verso(r.x), a.verso(r.y), a.verso(r.z)}; }
static F lungo(V a, V b, V davanti) { F f; f.o = a, f.y = norm(b - a), f.z = norm(davanti - f.y * dot(davanti, f.y)), f.x = cross(f.y, f.z); return f; }       // y va da a verso b
static V gomito(V a, V& b, float l1, float l2, V polo) {                            // due ossa di lunghezza data; b si avvicina se non ci si arriva
    V u = b - a; float d = len(u); u = u * (1.0f / std::max(d, 1e-4f)); if (d > (l1 + l2) * 0.997f) d = (l1 + l2) * 0.997f, b = a + u * d;
    const float x = (d * d + l1 * l1 - l2 * l2) / (2 * d), h = std::sqrt(std::max(0.0f, l1 * l1 - x * x));
    return a + u * x + norm(polo - u * dot(polo, u)) * h;
}

enum Pezzo : std::uint8_t { TORACE, BACINO, TESTA, BRACCIO, BRACCIO_, AVAMBRACCIO, AVAMBRACCIO_, MANO, MANO_, COSCIA, COSCIA_, STINCO, STINCO_, PIEDE, PIEDE_, ARMA_, CAPPELLO, TERRA, PEZZI };
struct T : S {                                                                      // come S, ma ricorda anche a quale pezzo appartiene il punto
    Pezzo z = TORACE;
    void u(float q, Mat k, Pezzo w) { if (q < d) d = q, m = k, z = w; }
};

enum Forma { APERTA, PUGNO, TESA };
struct Mano { F f; V gomito; Forma forma = APERTA; };                               // aperta: y lungo le dita, z dal palmo in fuori; pugno: y lungo l'impugnatura, z verso le nocche
struct Posa {
    F radice;                                                                       // il corpo intero: serve a chi cade
    V bacino{0, 23.4f, 0};
    V giro_bacino{0, 0, 0}, giro_torace{0, 0.03f, 0}, giro_testa{0, 0, 0};          // gira, china, piega
    std::array<V, 2> piede{{{-3.6f, 0, 0.4f}, {3.6f, 0, 0.4f}}};                    // pianta del piede: destro e sinistro
    std::array<V, 2> giro_piede{{{-0.22f, 0, 0}, {0.22f, 0, 0}}};
    std::array<V, 2> polo{{{-0.15f, 0, 1}, {0.15f, 0, 1}}};                         // dove punta il ginocchio
    std::array<Mano, 2> mano;
    int arma = 0;                                                                   // 0 niente in mano, 1 pistola, 2 mitra
    F ferro;                                                                        // impugnatura dell'arma: z lungo la canna
    int vampa = 0;                                                                  // 1 e 2: due fiammate diverse
    bool granata = false, senza = false;                                              // la granata nella destra; il mitra senza caricatore
    bool copricapo = true, fondina = true;                                          // la testa e' coperta; la pistola e' ancora nella fondina
    F volato;                                                                       // dove finisce l'elmo quando salta via
    int ferite = 0; bool pozza = false; float chino = 0.055f;                       // ferite: 1 petto, 2 braccio sinistro, 4 braccio destro, 8 coscia sinistra; quanto si guarda dall'alto
#ifdef CAPI
    F ferro2; int attrezzo = 0; bool a_terra = false; float canne = 0;              // la seconda arma; che cosa si ha in mano, vedi capi050.hpp; armi posate a terra; giro delle canne
#endif
#ifdef VITA
    int attrezzo = 0, chi = 0; bool sedia = false, letto = false; float respira = 0; // che cosa ha in mano, vedi vita065.hpp; seduto sulla sua sedia; sotto la coperta
#endif
    bool bocca = false, occhi = true;                                               // urla; occhi aperti
};
struct Ossa {
    Posa q; F tor, bac, tes; std::array<F, PEZZI> f;
    std::array<V, 2> spalla, gomito, polso, anca, ginocchio, caviglia;
};
#ifdef CAPI                                                                         // capi050.cpp cambia taglia da un comandante all'altro
static float SPALLA = 6.7f, SPALLA_SU = 8.9f, OMERO = 8.1f, RADIO = 7.4f, ANCA = 3.0f;
#else
constexpr float SPALLA = 6.7f, SPALLA_SU = 8.9f, OMERO = 8.1f, RADIO = 7.4f, ANCA = 3.0f;
#endif
constexpr float CINTURA = 2.7f;                                                     // sopra il centro del bacino
static F di(V g) { return gira(g.x, g.y, g.z); }
static Ossa monta(const Posa& q) {
    Ossa k; k.q = q;
    k.bac = figlio(q.radice, q.bacino, di(q.giro_bacino)), k.tor = figlio(k.bac, {0, CINTURA, 0}, di(q.giro_torace)), k.tes = figlio(k.tor, {0, 17.6f, 1.0f}, F{});
    { const F c = figlio(k.tor, {0, 12.4f, 0.1f}, di(q.giro_testa)); k.tes = c; k.tes.o = c.fuori({0, 5.2f, 0.9f}); }
    k.f[TORACE] = k.tor, k.f[BACINO] = k.bac, k.f[TESTA] = k.f[CAPPELLO] = k.tes;
    if (!q.copricapo) k.f[CAPPELLO] = q.volato;
    k.f[ARMA_] = figlio(q.radice, {0, 0, 0}, F{}); k.f[ARMA_] = {q.radice.fuori(q.ferro.o), q.radice.verso(q.ferro.x), q.radice.verso(q.ferro.y), q.radice.verso(q.ferro.z)};
    for (std::size_t i = 0; i < 2; ++i) {
        const float x = i ? 1.0f : -1.0f;
        k.spalla[i] = k.tor.fuori({x * SPALLA, SPALLA_SU, -0.2f});
        const Mano& m = q.mano[i]; F f = {q.radice.fuori(m.f.o), q.radice.verso(m.f.x), q.radice.verso(m.f.y), q.radice.verso(m.f.z)};
        k.polso[i] = m.forma == PUGNO ? f.fuori({0, -0.35f, -1.7f}) : f.o;
        const V prima = k.polso[i]; k.gomito[i] = gomito(k.spalla[i], k.polso[i], OMERO, RADIO, q.radice.verso(m.gomito)); f.o = f.o + (k.polso[i] - prima);
        k.f[MANO + i] = f;
        const V fuori = k.tor.x * x;
        k.f[BRACCIO + i] = lungo(k.spalla[i], k.gomito[i], fuori), k.f[AVAMBRACCIO + i] = lungo(k.gomito[i], k.polso[i], fuori);
        k.anca[i] = k.bac.fuori({x * ANCA, -0.4f, 0});
        F s = di(q.giro_piede[i]); s = {q.radice.fuori(q.piede[i]), q.radice.verso(s.x), q.radice.verso(s.y), q.radice.verso(s.z)};
        k.caviglia[i] = s.fuori({0, 2.6f, -0.6f});
        const V c = k.caviglia[i]; k.ginocchio[i] = gomito(k.anca[i], k.caviglia[i], 10.9f, 10.3f, q.radice.verso(q.polo[i])); s.o = s.o + (k.caviglia[i] - c);
        k.f[PIEDE + i] = s, k.f[COSCIA + i] = lungo(k.anca[i], k.ginocchio[i], k.bac.z), k.f[STINCO + i] = lungo(k.ginocchio[i], k.caviglia[i], s.z);
    }
    k.f[TERRA] = F{};
    return k;
}

// Pieghe di panno: increspature di traverso alla lunghezza (y), piu' fitte dove il braccio o la gamba si piega
static float pieghe(V l, float passo, float seme) { return rumore({l.x * 0.34f + seme, (l.y + 0.35f * l.x) * passo, l.z * 0.34f + seme}) - 0.5f; }

// ------------------------------------------------------------------------------------------------ copricapo, testa, armi
static void elmetto(T& s, V h, bool cavo) {                                                    // calotta, gola che si allarga, visiera corta davanti e nuca coperta
    const float r = std::hypot(h.x / 3.62f, (h.z + 0.35f) / 4.30f), y = h.y - 1.35f;
    const float bordo = y > 0 ? std::sqrt(std::max(0.0f, 1 - y * y / (3.55f * 3.55f))) : 1.0f + 0.20f * std::pow(cl(-y / 2.5f, 0, 1.2f), 1.5f) + (h.z > 0 ? 0.05f * h.z * cl(-y / 1.0f + 0.4f, 0, 1) * 0.6f : 0.0f);
    const float taglio = 1.25f - 2.25f * liscia(2.6f, -0.6f, h.z) - 0.35f * liscia(-1.0f, -4.5f, h.z);
    float d = std::max(y > 0 ? (std::hypot(r, y / 3.55f) - 1.0f) * 3.4f : (r - bordo) * 3.3f, taglio - h.y);
    if (cavo) { const V i{h.x * 1.13f, 1.35f + (h.y - 1.35f) * 1.13f, (h.z + 0.35f) * 1.13f - 0.35f}; const float dentro = i.y > 1.35f ? (std::hypot(std::hypot(i.x / 3.62f, (i.z + 0.35f) / 4.30f), (i.y - 1.35f) / 3.55f) - 1.0f) * 3.2f : (std::hypot(i.x / 3.62f, (i.z + 0.35f) / 4.30f) - 1.0f) * 3.2f;
        if (-dentro > d) { s.u(-dentro * 0.8f, CUOIO, CAPPELLO); return; } }
    s.u(d * 0.80f, ELMO, CAPPELLO);
    S q; q.p = h; for (float x : {-3.62f, 3.62f}) s.u(q.palla({x, 2.1f, 0.2f}, 0.42f), ELMO, CAPPELLO);
}
static void berretto(T& s, V h) {                                                   // panno scuro, tondo e basso, con la fascia
    S q; q.p = h;
    s.u(q.uovo({0.25f, 3.35f, -0.35f}, {3.95f, 1.75f, 4.35f}) * 0.9f + 0.18f * pieghe({h.x, h.z, h.y}, 0.5f, 4), COPRICAPO, CAPPELLO);
    s.u(std::max((std::hypot(h.x / 3.32f, (h.z + 0.3f) / 3.85f) - 1.0f) * 3.3f, std::abs(h.y - 2.35f) - 0.62f), FASCIA, CAPPELLO);
    s.u(q.uovo({0.9f, 3.05f, 3.85f}, {0.60f, 0.60f, 0.45f}), ACCIAIO, CAPPELLO);
}
static void visiera(T& s, V h) {                                                    // berretto da ufficiale: piatto largo rialzato davanti, fascia con due filetti, visiera lucida
    S q; q.p = h;
    const V p = {h.x, h.y - 0.35f - 0.13f * h.z, h.z}; const float ovale = (std::hypot(p.x / 3.42f, (p.z + 0.1f) / 3.86f) - 1.0f) * 3.4f, r = std::hypot(p.x, (p.z + 0.1f) / 1.12f), alto = cl((p.y - 2.9f) / 1.6f, 0, 1);
    S e; e.p = p; s.u(e.uovo({0, 4.45f, 0.0f}, {4.70f, 0.90f, 5.0f}) * 0.85f, COPRICAPO, CAPPELLO);
    s.u(std::max(r - 3.35f - 1.05f * alto * alto, std::abs(p.y - 3.5f) - 0.95f) * 0.8f, COPRICAPO, CAPPELLO);
    s.u(std::max(ovale, std::abs(p.y - 2.05f) - 0.85f), COPRICAPO, CAPPELLO);
    for (float y : {1.38f, 2.86f}) s.u(std::max(ovale - 0.16f, std::abs(p.y - y) - 0.20f), FASCIA, CAPPELLO);
    s.u(std::max(std::hypot((std::hypot(p.x / 4.70f, p.z / 5.0f) - 1.0f) * 4.6f, p.y - 4.40f) - 0.22f, -9.0f), FASCIA, CAPPELLO);
    const V w{h.x, h.y - 1.62f + 0.30f * (h.z - 3.0f), h.z}; s.u(std::max(std::max((std::hypot(w.x / 3.30f, (w.z - 0.5f) / 4.55f) - 1.0f) * 3.2f, std::abs(w.y) - 0.20f), 2.0f - w.z) * 0.9f, NERO, CAPPELLO);
    s.u(std::min(q.asta({-3.0f, 2.0f, 2.35f}, {0, 1.98f, 4.02f}, 0.20f), q.asta({3.0f, 2.0f, 2.35f}, {0, 1.98f, 4.02f}, 0.20f)), ACCIAIO, CAPPELLO);
    s.u(q.uovo({0, 3.05f, 4.25f}, {0.55f, 0.55f, 0.40f}), ACCIAIO, CAPPELLO), s.u(q.uovo({0, 4.75f, 4.75f}, {0.62f, 0.52f, 0.40f}), ACCIAIO, CAPPELLO);
}
static void testa(T& s, const Ossa& k, int tipo) {
    const V h = k.tes.dentro(s.p); S q; q.p = h;
    float t = fondi(q.uovo({0, 0.95f, -0.55f}, {2.95f, 3.05f, 3.55f}), q.uovo({0, -1.35f, 0.55f}, {2.42f, 2.45f, 2.55f}), 1.6f);
    t = fondi(t, q.uovo({0, -3.15f, 1.85f}, {1.35f, 0.80f, 1.05f}), 1.2f);                                      // mento
    t = fondi(t, std::min(q.asta({-2.05f, -2.0f, -0.2f}, {-0.8f, -3.3f, 1.9f}, 0.62f), q.asta({2.05f, -2.0f, -0.2f}, {0.8f, -3.3f, 1.9f}, 0.62f)), 0.9f);      // mascella
    t = fondi(t, std::min(q.uovo({-1.65f, -0.75f, 2.0f}, {0.95f, 0.70f, 0.85f}), q.uovo({1.65f, -0.75f, 2.0f}, {0.95f, 0.70f, 0.85f})), 0.8f);                // zigomi
    t = fondi(t, q.asta({-1.55f, 0.72f, 2.45f}, {1.55f, 0.72f, 2.45f}, 0.48f), 0.6f);                             // arcata
    t = std::max(t, -std::min(q.uovo({-1.28f, 0.05f, 3.35f}, {0.85f, 0.42f, 0.62f}), q.uovo({1.28f, 0.05f, 3.35f}, {0.85f, 0.42f, 0.62f})));
    if (k.q.bocca) t = std::max(t, -q.uovo({0, -2.45f, 3.1f}, {0.85f, 0.62f, 1.1f}));
    t = fondi(t, q.asta({0, 0.55f, 2.80f}, {0, -1.05f, 3.62f}, 0.30f, 0.50f), 0.35f);                             // naso
    t = std::min(t, std::min(q.uovo({-0.45f, -1.18f, 3.25f}, {0.36f, 0.30f, 0.42f}), q.uovo({0.45f, -1.18f, 3.25f}, {0.36f, 0.30f, 0.42f})));
    if (!k.q.bocca) t = fondi(t, q.uovo({0, -2.25f, 2.75f}, {0.98f, 0.46f, 0.45f}), 0.3f);                        // labbra
    for (float x : {-1.0f, 1.0f}) t = std::min(t, q.uovo({x * 2.98f, -0.35f, -0.45f}, {0.34f, 0.98f, 0.66f}));     // orecchie
    s.u(t * 0.92f, PELLE, TESTA);
    if (tipo == 1 || tipo == 2) s.u(std::max(std::max(q.uovo({0, 1.0f, -0.75f}, {3.18f, 3.2f, 3.62f}), -1.35f - h.y + 0.55f * std::max(0.0f, h.z)), h.z - 1.15f - (h.y > 1.4f ? 9.0f : 0.0f)) * 0.9f + 0.12f * (rumore({h.x * 2.4f, h.y * 0.8f, h.z * 1.4f}) - 0.5f), CAPELLI, TESTA);
    if (tipo == 3) {
        s.u((fondi(q.cassa({0, 3.55f, -0.55f}, {2.62f, 0.95f, 3.10f}, 0.7f), std::max(q.uovo({0, 0.9f, -0.75f}, {3.10f, 3.2f, 3.60f}), 2.45f - h.y - 0.25f * std::abs(h.x)), 1.0f) + 0.30f * (rumore({h.x * 2.6f, h.y * 0.6f, h.z * 2.6f}) - 0.5f)) * 0.85f, CAPELLI, TESTA);
        s.u(std::max(q.uovo({0, 0.9f, -0.9f}, {3.14f, 3.1f, 3.45f}), h.z - 0.35f - (h.y > 2.2f ? 9.0f : 0.0f)) * 0.9f, CAPELLI, TESTA);
        for (float x : {-1.0f, 1.0f}) s.u(q.cilx({x * 2.9f, -2.6f, -0.2f}, 0.75f, 0.48f, 0.1f), ARMA, TESTA);     // perni nel collo
    }
    if (!k.q.copricapo && tipo != 3) { if (tipo == 0) s.u(std::max(std::max(q.uovo({0, 1.0f, -0.75f}, {3.18f, 3.2f, 3.62f}), -1.0f - h.y + 0.55f * std::max(0.0f, h.z)), h.z - 1.15f - (h.y > 1.6f ? 9.0f : 0.0f)) * 0.9f + 0.12f * (rumore({h.x * 2.4f, h.y * 0.8f, h.z * 1.4f}) - 0.5f), CAPELLI, TESTA); }
}
static void copricapo(T& s, const Ossa& k, int tipo) {
    const V h = k.f[CAPPELLO].dentro(s.p); if (len(h - V{0, 2, 0}) > 9.0f) { s.lontano(len(h - V{0, 2, 0}) - 7.0f); return; }
    if (tipo == 0) elmetto(s, h, !k.q.copricapo); else if (tipo == 1) berretto(s, h); else if (tipo == 2) visiera(s, h);
}
static void pistola(T& s, V g) {                                                    // origine sull'impugnatura, canna verso +z
    S q; q.p = g;
    s.u(q.cassa({0, 0.72f, 1.55f}, {0.52f, 0.58f, 2.55f}, 0.2f), ARMA, ARMA_), s.u(q.cilz({0, 0.80f, 4.55f}, 0.75f, 0.36f, 0.1f), ARMA, ARMA_);
    S i; i.p = {g.x, g.y, g.z - 0.30f * g.y}; s.u(i.cassa({0, -1.45f, -0.35f}, {0.48f, 1.75f, 0.80f}, 0.25f), SCUROY, ARMA_);
    s.u(std::max(q.anelloz({0, -0.35f, 1.55f}, 0.72f, 0.18f), -9.0f), ARMA, ARMA_), s.u(q.cassa({0, 1.38f, 4.0f}, {0.12f, 0.22f, 0.22f}, 0.05f), ARMA, ARMA_), s.u(q.cassa({0, 1.38f, -0.6f}, {0.35f, 0.18f, 0.18f}, 0.05f), ARMA, ARMA_);
}
static void mitra(T& s, V g, bool senza) {                                                      // mitra a caricatore dritto, calcio ripiegato sotto
    S q; q.p = g;
    s.u(q.cilz({0, 1.0f, 3.9f}, 5.2f, 0.92f, 0.2f), ARMA, ARMA_), s.u(q.cilz({0, 1.0f, 9.6f}, 0.7f, 1.05f, 0.15f), ARMA, ARMA_), s.u(q.cilz({0, 1.0f, 12.6f}, 2.7f, 0.46f, 0.1f), ARMA, ARMA_), s.u(q.cilz({0, 1.0f, 15.0f}, 0.45f, 0.62f, 0.1f), ARMA, ARMA_);
    s.u(q.cassa({0, -0.15f, 7.6f}, {0.72f, 1.0f, 0.95f}, 0.2f), ARMA, ARMA_), s.u(q.cassa({0, 0.05f, 2.4f}, {0.60f, 0.55f, 3.4f}, 0.2f), SCUROX, ARMA_);
    if (!senza) s.u(q.cassa({0, -3.7f, 7.6f}, {0.50f, 2.9f, 0.72f}, 0.15f), ARMA, ARMA_);
    S i; i.p = {g.x, g.y, g.z - 0.28f * g.y}; s.u(i.cassa({0, -1.75f, -0.45f}, {0.55f, 1.75f, 0.80f}, 0.3f), SCUROY, ARMA_);
    s.u(q.cassa({0, 2.25f, 13.9f}, {0.16f, 0.55f, 0.30f}, 0.05f), ARMA, ARMA_), s.u(q.cassa({0, 2.05f, 3.6f}, {0.35f, 0.32f, 0.35f}, 0.05f), ARMA, ARMA_), s.u(q.asta({-0.9f, 1.3f, 5.4f}, {-1.75f, 1.3f, 5.4f}, 0.26f), ARMA, ARMA_);
    for (float x : {-0.75f, 0.75f}) s.u(q.asta({x, 0.6f, -0.9f}, {x, -0.75f, 5.6f}, 0.24f), ARMA, ARMA_);
}
static void vampa(T& s, V g, int quale) {                                           // stella di punte disuguali attorno a un cuore acceso
    const float r = len(g); if (r > 9.0f) { s.lontano(r - 8.0f); return; }
    S q; q.p = g; float d = q.uovo({0, 0, 1.6f}, {1.9f, 1.9f, 2.6f});
    for (int i = 0; i < 9; ++i) {
        const float a = 2 * PI * static_cast<float>(i) / 9 + 0.35f * static_cast<float>(quale) + 0.22f * caso(i, quale, 3), l = (quale == 1 ? 4.4f : 3.1f) + 2.6f * caso(i, quale, 7), b = i % 3 == 0 ? 0.75f : 0.18f;
        d = fondi(d, q.asta({0, 0, 0.9f}, {std::cos(a) * l * std::cos(b), std::sin(a) * l * std::cos(b), 0.9f + l * std::sin(b)}, 0.95f, 0.06f), 0.6f);
    }
    s.u(d * 0.9f, VAMPA, ARMA_);
}
static void mano(T& s, const Ossa& k, std::size_t i) {
    const V h = k.f[MANO + i].dentro(s.p); S q; q.p = h; const float x = i ? 1.0f : -1.0f; const Pezzo z = static_cast<Pezzo>(MANO + i);
    if (k.q.mano[i].forma == PUGNO) {
        float d = q.cassa({0, 0, 0.1f}, {1.05f, 1.45f, 1.20f}, 0.60f);
        for (float y : {-1.0f, -0.33f, 0.33f, 1.0f}) d = std::min(d, q.cassa({0, y, 0.75f}, {1.18f, 0.30f, 0.82f}, 0.28f));
        d = std::min(d, q.asta({-x * 0.75f, 1.05f, -0.8f}, {-x * 0.95f, 1.45f, 1.0f}, 0.46f, 0.36f));               // pollice, dalla parte interna
        s.u(fondi(d, q.asta({0, -0.35f, -1.8f}, {0, -0.1f, -0.6f}, 1.02f, 1.1f), 0.8f) * 0.95f, PELLE, z);
        return;
    }
    const bool tesa = k.q.mano[i].forma == TESA;
    float d = q.cassa({0, 1.25f, 0}, {1.12f, 1.25f, 0.58f}, 0.5f); d = fondi(d, q.asta({0, -0.4f, 0}, {0, 0.6f, 0}, 0.92f), 0.8f);
    for (int j = 0; j < 4; ++j) {
        const float a = -0.82f + 0.55f * static_cast<float>(j), l = (j == 0 || j == 3 ? 1.35f : 1.75f), apre = tesa ? a * 0.65f : 0.0f;
        const V m{a * 1.05f + apre * 0.5f, 2.35f + l * 0.5f, tesa ? 0.10f : 0.35f}; d = std::min(d, std::min(q.asta({a, 2.1f, 0}, m, 0.36f), q.asta(m, {a * 1.05f + apre, 2.35f + l, tesa ? 0.25f : 1.10f}, 0.35f, 0.28f)));
    }
    d = std::min(d, q.asta({x * -1.0f, 0.5f, 0.2f}, {x * (tesa ? -2.2f : -1.35f), tesa ? 1.7f : 2.2f, 0.75f}, 0.44f, 0.32f));
    s.u(d * 0.95f, PELLE, z);
}

// ------------------------------------------------------------------------------------------------ il corpo intero
static T uomo(const Ossa& k, int tipo, V p) {
    T s; s.p = p; S w; w.p = p;
    const Posa& q = k.q;
    // testa
    { const float d = w.palla(k.tes.o, 5.6f); if (d > 1.5f) s.lontano(d); else testa(s, k, tipo); copricapo(s, k, tipo); }
    // busto e falda
    float panno = 1e6f, busto = 1e6f; const V t = k.tor.dentro(p), b = k.bac.dentro(p);
    const float lontano = std::min(w.asta(k.tor.fuori({-4.5f, 7.0f, 0}), k.tor.fuori({4.5f, 7.0f, 0}), 7.6f), w.asta(k.bac.fuori({0, -2.5f, 0}), k.tor.fuori({0, 2.0f, 0}), 8.2f));
    const bool vicino = lontano < 1.5f;
    if (!vicino) s.lontano(lontano);
    if (vicino) {
        S e; e.p = t; S g; g.p = b;
        float petto = fondi(e.uovo({0, 5.9f, 0.45f}, {5.9f, 6.2f, 4.25f}), std::min(e.asta({0, 9.7f, -0.25f}, {-5.6f, 8.9f, -0.25f}, 2.55f, 2.25f), e.asta({0, 9.7f, -0.25f}, {5.6f, 8.9f, -0.25f}, 2.55f, 2.25f)), 3.4f);
        petto = fondi(petto, e.asta({0, 9.6f, -0.5f}, {0, 12.0f, -0.1f}, 3.3f, 2.1f), 3.0f);
        petto = fondi(petto, e.uovo({0, 1.0f, 0.35f}, {5.25f, 4.3f, 3.85f}), 3.0f);
        busto = panno = fondi(petto, g.uovo({0, 0.8f, 0}, {5.3f, 4.6f, 4.0f}), 2.4f);
    }
    // braccia: le maniche si fondono con le spalle
    std::array<float, 2> avam{};
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i], c = k.gomito[i], z = k.polso[i]; const float su = w.asta(a, c, 2.45f, 2.02f), giu = w.asta(c, z, 2.05f, 1.42f);
        avam[i] = giu;
        if (std::min(su, giu) > 2.0f) { s.lontano(std::min(su, giu) - 0.5f); panno = fondi(panno, su, 1.8f); continue; }
        const V l = k.f[BRACCIO + i].dentro(p), m = k.f[AVAMBRACCIO + i].dentro(p);
        const float su_ = su > 1.2f ? su - 0.3f : su - 0.80f * (0.5f + 0.7f * liscia(3.0f, 8.0f, l.y)) * pieghe(l, 0.78f, 11.0f + static_cast<float>(i));
        const float giu_ = giu > 1.2f ? giu - 0.3f : giu - 0.82f * (1.1f - 0.7f * liscia(1.0f, 6.0f, m.y)) * pieghe(m, 0.84f, 31.0f + static_cast<float>(i));
        const float spalla = fondi(panno, su_, 1.8f); if (su_ < panno) s.z = static_cast<Pezzo>(BRACCIO + i);
        panno = spalla;
        s.u(fondi(su_, giu_, 0.9f) * 0.78f, PANNO, giu_ < su_ ? static_cast<Pezzo>(AVAMBRACCIO + i) : static_cast<Pezzo>(BRACCIO + i));
        s.u(std::max(w.asta(c, z, 2.12f, 1.62f), std::abs(m.y - 6.35f) - 0.78f) * 0.9f, PANNO, static_cast<Pezzo>(AVAMBRACCIO + i));                                       // risvolto
    }
    if (vicino) {
        S e; e.p = t; S g; g.p = b;
        const float increspa = 0.75f * liscia(7.5f, 1.5f, t.y) + 0.50f, onde = panno > 1.4f ? 0.3f : pieghe({t.x * 1.35f, t.y + 0.25f * std::abs(t.x), t.z}, 0.48f, 3);
        const float corpo = panno - increspa * onde;
        s.u(corpo * 0.80f, PANNO, TORACE);
        // falda della giubba: segue le cosce
        const float ax = 5.45f + 0.16f * (CINTURA - b.y), az = 4.05f + 0.15f * (CINTURA - b.y), orlo = tipo == 2 ? -5.4f : tipo == 3 ? -3.6f + 1.5f * (rumore({b.x * 0.9f, 1, b.z * 0.9f}) - 0.5f) : -4.6f;
        float falda = (std::hypot(b.x / ax, b.z / az) - 1.0f) * az;
        for (std::size_t i = 0; i < 2; ++i) falda = fondi(falda, w.asta(k.anca[i], k.ginocchio[i], 3.75f, 3.70f), 1.6f);
        const float onda = falda > 1.4f ? 0.2f : 0.40f * liscia(CINTURA, orlo, b.y) * std::sin(std::atan2(b.x, b.z) * 7.0f + 1.2f) * 0.5f + 0.35f * pieghe({b.y * 0.5f, b.x * 1.4f, b.z}, 0.7f, 17);
        falda = std::max(falda - onda, std::max(b.y - CINTURA, orlo - b.y));
        s.u(falda * 0.84f, PANNO, BACINO);
        // colletto
        const float collo = std::hypot(std::hypot(t.x / 1.05f, t.z - 0.25f) - 2.35f, (t.y - 12.1f - 0.12f * t.z) * 0.62f) - 0.62f;
        if (tipo != 3) s.u(collo * 0.9f, tipo == 2 ? CUOIO : tipo == 1 ? CUOIO : CUOIO, TORACE);
        // cinturone
        const float vita = std::min(busto - increspa * onde, falda);
        if (tipo != 3) {
            s.u(std::max(vita - 0.42f, std::abs(b.y - CINTURA) - 0.88f) * 0.86f, CUOIO, BACINO);
            const V f{0, CINTURA, 4.45f}; s.u(g.cassa(f, {1.15f, 0.95f, 0.45f}, 0.2f), tipo == 2 ? ORO : ACCIAIO, BACINO);
            // tracolla, dalla spalla destra al fianco sinistro
            const V n = norm(V{9.6f, 9.8f, 0}); const float su = (t.x + 4.6f) * n.x + (t.y - 9.8f) * n.y;
            s.u(std::max(std::max(busto - increspa * onde - 0.34f, std::abs(su) - 0.70f), -t.y) * 0.86f, CUOIO, TORACE);
            // spalline
            for (float x : {-1.0f, 1.0f}) s.u(e.asta({x * 3.4f, 11.75f, -0.35f}, {x * 6.6f, 11.05f, -0.35f}, 0.62f), tipo == 0 ? CUOIO : ACCIAIO, TORACE);
        }
        if (tipo == 0) {
            for (float x : {-1.0f, 1.0f}) { S o; const float c = std::cos(0.45f * x), n = std::sin(0.45f * x); o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c};       // giberne
                s.u(o.cassa({x * 1.7f, 2.35f, 4.75f}, {1.35f, 1.45f, 0.75f}, 0.3f), CUOIO, BACINO), s.u(o.cassa({x * 1.7f, 3.0f, 5.05f}, {1.42f, 0.75f, 0.62f}, 0.25f), CUOIO, BACINO); }
            S o; o.p = {b.y, b.x - 0.6f, b.z}; s.u(g.cilx({0.8f, 0.7f, -5.5f}, 3.9f, 1.65f, 0.35f), FELDGRAU, BACINO); for (float x : {-1.6f, 3.6f}) s.u(g.cilx({x, 0.7f, -5.5f}, 0.42f, 1.86f, 0.1f), FELDGRAU, BACINO);     // astuccio della maschera
        }
        if (tipo == 1) for (float x : {-1.0f, 1.0f}) for (int j = 0; j < 3; ++j) { S o; const float a = x * (0.55f + 0.34f * static_cast<float>(j)), c = std::cos(a), n = std::sin(a); o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c};
            s.u(o.cassa({0, 0.9f, 4.95f}, {0.72f, 2.45f, 0.62f}, 0.25f), CUOIO, BACINO); }
        if ((tipo == 0 || tipo == 2)) {                                             // fondina sul fianco destro
            S o; const float c = std::cos(-1.25f), n = std::sin(-1.25f); o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c};
            s.u(o.cassa({0, 0.35f, 5.55f}, {1.35f, 1.75f, 0.70f}, 0.4f), CUOIO, BACINO), s.u(o.cassa({0, -1.9f, 5.55f}, {0.85f, 1.4f, 0.55f}, 0.35f), CUOIO, BACINO);
            if (q.fondina) s.u(o.cassa({0, 1.15f, 5.85f}, {1.42f, 1.0f, 0.62f}, 0.4f), CUOIO, BACINO), s.u(o.palla({0, 0.35f, 6.45f}, 0.26f), tipo == 2 ? ORO : ACCIAIO, BACINO);
        }
        if (tipo == 3) {                                                            // l'arma avvitata nel petto
            s.u(e.cilz({0, 5.6f, 3.9f}, 0.75f, 2.75f, 0.3f), ARMA, TORACE), s.u(e.cilz({0, 5.6f, 5.2f}, 1.3f, 1.75f, 0.2f), ARMA, TORACE), s.u(e.cilz({0, 5.6f, 8.4f}, 2.9f, 0.80f, 0.1f), ARMA, TORACE), s.u(e.cilz({0, 5.6f, 10.9f}, 0.55f, 1.12f, 0.1f), ARMA, TORACE);
            for (float z_ : {7.2f, 8.2f, 9.2f}) s.u(e.cilz({0, 5.6f, z_}, 0.18f, 1.02f, 0.05f), ARMA, TORACE);
            for (int j = 0; j < 6; ++j) { const float a = PI / 3 * static_cast<float>(j); s.u(e.palla({2.25f * std::cos(a), 5.6f + 2.25f * std::sin(a), 4.62f}, 0.32f), ACCIAIO, TORACE); }
            s.u(e.cassa({2.7f, 2.9f, 5.3f}, {0.62f, 2.2f, 0.95f}, 0.2f), ARMA, TORACE), s.u(e.asta({1.2f, 4.6f, 4.9f}, {2.7f, 4.2f, 5.3f}, 0.5f), ARMA, TORACE);
            s.u(std::min(e.asta({-1.9f, 6.6f, 4.8f}, {-4.4f, 8.8f, 3.6f}, 0.42f), e.asta({-4.4f, 8.8f, 3.6f}, {-4.6f, 11.0f, 0.2f}, 0.42f)), NERO, TORACE), s.u(e.asta({-1.7f, 4.8f, 4.8f}, {-4.6f, 1.4f, 3.6f}, 0.36f), RAME, TORACE);       // tubi
        }
        // collo
        s.u(e.asta({0, 9.5f, 0}, {0, 14.0f, 0.5f}, 2.0f, 1.95f), PELLE, TESTA);
    }
    // mani
    for (std::size_t i = 0; i < 2; ++i) { const float d = w.palla(k.f[MANO + i].fuori({0, k.q.mano[i].forma == PUGNO ? 0.0f : 1.8f, 0}), 3.6f); if (d > 1.0f) s.lontano(d); else mano(s, k, i); }
    // gambe
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[PIEDE + i].dentro(p);
        const float su = w.asta(a, c, 3.45f, 2.80f), giu = w.asta(c, z, 2.70f, 1.90f), pie = std::max(std::max(std::abs(f.x) - 2.4f, std::abs(f.y - 1.6f) - 2.2f), std::abs(f.z - 1.6f) - 6.0f);
        const float d = std::min(std::min(su, giu), pie); if (d > 2.0f) { s.lontano(d - 0.7f); continue; }
        const V l = k.f[COSCIA + i].dentro(p), m = k.f[STINCO + i].dentro(p); const Pezzo cz = static_cast<Pezzo>(COSCIA + i), sz = static_cast<Pezzo>(STINCO + i), pz = static_cast<Pezzo>(PIEDE + i);
        const float gonfia = tipo == 2 ? 0.75f * liscia(9.5f, 5.0f, l.y) * liscia(0.0f, 4.0f, l.y) * cl(0.3f + (i ? 1.0f : -1.0f) * dot(p - (a + k.f[COSCIA + i].y * l.y), k.bac.x) / 3.0f, 0, 1) : 0.0f;
        const float su_ = su > 2.0f ? su - 1.0f : su - gonfia - 0.95f * (0.45f + 0.65f * liscia(5.0f, 10.5f, l.y)) * pieghe(l, 0.60f, 51.0f + static_cast<float>(i));
        const float sbuffo = 0.55f * std::exp(-(m.y - 3.0f) * (m.y - 3.0f) / 1.7f);  // il panno sborda sopra lo stivale
        const float giu_ = std::max(w.asta(c, z, 2.62f, 2.35f) - sbuffo - (giu > 1.4f ? 0.2f : 0.75f * pieghe(m, 0.85f, 71.0f + static_cast<float>(i))), m.y - 4.7f);
        s.u(fondi(su_, giu_, 1.0f) * 0.78f, CALZONI, giu_ < su_ ? sz : cz);
        // stivale: gambale con le grinze alla caviglia, tomaia, tacco e suola
        S g; g.p = f; const float grinze = giu > 1.4f ? 0.0f : 0.30f * liscia(5.5f, 8.6f, m.y) * pieghe(m, 1.35f, 91.0f);
        float st = std::max(w.asta(c + (z - c) * 0.36f, z, 2.48f, 1.72f) - grinze, 4.0f - m.y);
        float tom = fondi(g.uovo({0, 1.55f, -0.7f}, {1.62f, 1.75f, 1.95f}), g.asta({0, 1.95f, 0.4f}, {0, 1.05f, 3.4f}, 1.35f, 1.12f), 1.2f); tom = fondi(tom, g.uovo({0, 1.0f, 3.55f}, {1.62f, 1.12f, 2.05f}), 0.9f);
        st = std::max(fondi(st, tom, 1.0f), 0.35f - f.y);
        s.u(st * 0.88f, STIVALE, m.y < 7.5f && f.y > 2.6f ? sz : pz);
        s.u(std::max(w.asta(c + (z - c) * 0.40f, c + (z - c) * 0.47f, 2.72f), std::abs(m.y - 4.45f) - 0.40f) * 0.9f, STIVALE, sz);
        s.u(std::min(g.cassa({0, 0.32f, 2.2f}, {1.55f, 0.32f, 3.25f}, 0.3f), g.cassa({0, 0.55f, -1.5f}, {1.42f, 0.55f, 1.1f}, 0.2f)), SUOLA, pz);
    }
    // arma e fiammata
    if (q.arma) { const V g = k.f[ARMA_].dentro(p); const float d = w.asta(k.f[ARMA_].fuori({0, 0, 0}), k.f[ARMA_].fuori({0, 0, q.arma == 1 ? 4.0f : 13.0f}), q.arma == 1 ? 4.0f : 7.0f); if (d > 1.0f) s.lontano(d); else if (q.arma == 1) pistola(s, g); else mitra(s, g, q.senza); }
    if (q.granata) {                                                                // col manico, come quella che si trova a terra
        S o; o.p = k.f[MANO].dentro(p) - V{0, 2.4f, 0.75f}; o.p = {o.p.y, o.p.x, o.p.z}; const float d = o.asta({-2, 0, 0}, {7, 0, 0}, 1.8f);
        if (d > 1.0f) s.lontano(d); else s.u(o.asta({-2.6f, 0, 0}, {4.0f, 0, 0}, 0.55f), LEGNOX, MANO), s.u(o.cilx({5.2f, 0, 0}, 1.7f, 1.30f, 0.25f), FELDGRAU, MANO), s.u(o.cilx({3.4f, 0, 0}, 0.3f, 1.0f, 0.1f), ACCIAIO, MANO);
    }
    if (q.vampa) { V g; if (tipo == 3) g = k.tor.dentro(p) - V{0, 5.6f, 11.6f}; else g = k.f[ARMA_].dentro(p) - V{0, q.arma == 1 ? 0.8f : 1.0f, q.arma == 1 ? 5.6f : 15.8f}; vampa(s, g, q.vampa); }
    if (q.pozza) {                                                             // pozza sotto un caduto
        const V c = k.tor.fuori({0, 6, 0}); const float o = std::hypot((p.x - c.x) / 13.5f, (p.z - c.z) / 11.5f) + 0.45f * (rumore({p.x * 0.28f, 1, p.z * 0.28f}) - 0.5f);
        s.u(std::max((o - 1.0f) * 6.0f, std::abs(p.y) - 0.20f) * 0.7f, SANGUE, TERRA);
    }
    return s;
}

// ------------------------------------------------------------------------------------------------ le pose
static F verso(V o, float g = 0, float china = 0, float piega = 0) { F f = gira(g, china, piega); f.o = o; return f; }
// una mano che pende: dita verso il basso, palmo verso la coscia
static Mano pende(std::size_t i, V o, float avanti = 0, V polo = {0, 0, 0}) {
    const float x = i ? 1.0f : -1.0f; Mano m; m.f.o = o; m.f.y = norm({-0.10f * x, -1, avanti}); m.f.z = norm(cross(V{0, 0, 1}, m.f.y) * -x); m.f.x = cross(m.f.y, m.f.z);
    m.gomito = len(polo) > 0 ? polo : V{x * 0.55f, 0, -1}; return m;
}
static Mano pugno(const F& ferro, V l, V polo, float gira_ = 0) { Mano m; m.f = figlio(ferro, l, gira(gira_, 0, 0)); m.forma = PUGNO; m.gomito = polo; return m; }
struct Voce { const char* nome; int tipi, viste; };                                 // tipi: una cifra binaria per tipo (1 guardia, 2 ss, 4 ufficiale, 8 mutante)
constexpr Voce POSE[] = {{"fermo", 15, 16}, {"passo0", 15, 16}, {"passo1", 15, 16}, {"passo2", 15, 16}, {"passo3", 15, 16}, {"passo4", 15, 16}, {"passo5", 15, 16},
    {"corsa0", 7, 16}, {"corsa1", 7, 16}, {"corsa2", 7, 16}, {"corsa3", 7, 16}, {"corsa4", 7, 16}, {"corsa5", 7, 16}, {"zoppo0", 15, 8}, {"zoppo1", 15, 8}, {"zoppo2", 15, 8}, {"zoppo3", 15, 8},
    {"pronto", 7, 16}, {"estrae", 7, 16}, {"mira", 15, 16}, {"fuoco0", 15, 16}, {"fuoco1", 15, 16}, {"mirab", 7, 16}, {"fuocob", 7, 16}, {"ricarica0", 7, 8}, {"ricarica1", 7, 8}, {"lancia0", 7, 16}, {"lancia1", 7, 16},
    {"disarmato", 7, 8}, {"nudo0", 2, 8}, {"nudo1", 2, 8}, {"nudo2", 2, 8}, {"nudo3", 2, 8}, {"nudo4", 2, 8}, {"nudo5", 2, 8}, {"dolore0", 15, 8}, {"dolore1", 15, 8},
    {"cade0", 15, 8}, {"cade1", 15, 8}, {"cade2", 15, 8}, {"cade3", 15, 16}, {"cadeb0", 15, 8}, {"cadeb1", 15, 8}, {"cadeb2", 15, 8}, {"cadeb3", 15, 16}};
static Posa posa(const char* nome, int tipo) {
    Posa q; const std::string n = nome; const bool lungo_ = tipo == 1, mostro = tipo == 3;
    const int k = n.back() >= '0' && n.back() <= '9' ? n.back() - '0' : 0;
    q.bacino.y = 23.75f;
    for (std::size_t i = 0; i < 2; ++i) q.mano[i] = pende(i, {i ? 8.9f : -8.9f, mostro ? 20.9f : 20.3f, mostro ? 2.6f : 0.6f}, mostro ? 0.25f : 0.05f, {i ? 0.12f : -0.12f, 0, -1});
    // --- come si tiene l'arma
    auto due_mani = [&](V dove, float china, float g = 0) {                         // pistola a due mani
        q.arma = 1, q.fondina = false, q.ferro = verso(dove, g, china);
        q.mano[0] = pugno(q.ferro, {-0.15f, -1.35f, 0.05f}, {-1, -0.85f, 0}, 0.30f), q.mano[1] = pugno(q.ferro, {0.75f, -1.70f, 0.30f}, {1, -0.95f, 0}, -0.75f);
    };
    auto una_mano = [&](V dove, float china, float g, V polo) { q.arma = 1, q.fondina = false, q.ferro = verso(dove, g, china); q.mano[0] = pugno(q.ferro, {0, -1.40f, 0.05f}, polo, 0.10f); };
    auto imbraccia = [&](V dove, float g, float china, float piega = 0, V destro = {-1, -0.7f, -0.7f}, V sinistro = {0.7f, -1, 0}) {
        q.arma = 2, q.ferro = verso(dove, g, china, piega); q.mano[0] = pugno(q.ferro, {0, -1.75f, -0.10f}, destro, 0.15f), q.mano[1] = pugno(q.ferro, {0.1f, -2.35f, 7.55f}, sinistro, -0.9f);
    };
    auto al_petto = [&](float su = 0, float gira_ = 0) { imbraccia({-4.4f, 27.6f + su, 5.6f}, 1.18f + gira_, -0.16f, -0.35f); };        // di traverso davanti alla cintura
    auto a_tracolla = [&] { q.arma = 2, q.ferro = verso({7.4f, 29.0f, -1.5f}, 0.15f, 1.25f); };
    auto andatura = [&](float f, float ampio, float alza, float busto) {            // f: giro del passo; c = 1 tallone avanti, mentre la gamba torna avanti si alza
        q.bacino = {0.35f * std::sin(f), 23.0f - 0.45f * std::cos(2 * f) - 0.05f * ampio, 0}, q.giro_bacino = {0.16f * std::cos(f), 0.02f, 0.03f * std::sin(f)}, q.giro_torace = {-0.30f * std::cos(f), busto, -0.03f * std::sin(f)}, q.giro_testa = {0.14f * std::cos(f), -0.6f * busto, 0};
        for (std::size_t i = 0; i < 2; ++i) {
            const float a = f + (i ? PI : 0.0f), x = i ? 1.0f : -1.0f, c = std::cos(a), su = std::max(0.0f, -std::sin(a));
            q.piede[i] = {x * 2.7f, alza * su * su + (c < -0.3f ? 0.13f * ampio * (-c - 0.3f) : 0.0f), ampio * c + 0.5f};
            q.giro_piede[i] = {x * 0.12f, c > 0.5f ? -0.9f * (c - 0.5f) : 0.095f * ampio * std::max(0.0f, -c - 0.1f) + 0.40f * su, 0};
        }
    };
    auto dondola = [&](float f, float quanto) { for (std::size_t i = 0; i < 2; ++i) { const float x = i ? 1.0f : -1.0f, b = -std::cos(f + (i ? PI : 0.0f)); q.mano[i] = pende(i, {x * (8.5f - 0.5f * std::abs(b)), 21.0f + 1.6f * std::abs(b), 0.8f + quanto * b}, 0.45f * b, {x * 0.25f, 0, -1}); } };
    const float f = 2 * PI * static_cast<float>(k) / 6.0f;                          // sei tempi per due passi
    auto larghe = [&] { q.bacino = {0, 22.5f, 0}, q.piede = {{{-5.2f, 0, -2.4f}, {5.0f, 0, 2.8f}}}, q.giro_piede = {{{-0.50f, 0, 0}, {0.20f, 0, 0}}}; };

    if (n == "fermo") { if (lungo_) al_petto(); if (mostro) q.giro_torace.y = 0.10f, q.giro_testa = {0, -0.04f, 0.06f}; if (tipo == 2) q.giro_torace.y = -0.02f; }
    else if (n.starts_with("passo")) {
        andatura(f, mostro ? 5.6f : 6.6f, mostro ? 2.2f : 3.0f, mostro ? 0.12f : 0.07f); dondola(f, mostro ? 3.2f : 6.2f);
        if (lungo_) q.giro_torace.x *= 0.4f, al_petto(0.4f * std::cos(2 * f));
        if (mostro) for (Mano& m : q.mano) m.f.o.z += 2.2f, m.f.o.y += 0.6f;
    } else if (n.starts_with("nudo")) andatura(f, 7.6f, 4.2f, 0.20f), dondola(f, 7.5f);
    else if (n.starts_with("corsa")) {
        andatura(f, 8.8f, 5.6f, 0.24f); q.bacino.y -= 0.5f, q.bacino.z = 0.4f;
        const float su = 0.7f * std::cos(2 * f), c = std::cos(f);
        if (lungo_) { q.giro_torace.x = -0.35f - 0.10f * c, q.giro_testa.x = 0.35f + 0.10f * c; imbraccia({-3.4f, 28.4f + su, 6.8f}, 0.42f, 0.10f, -0.12f); }
        else { una_mano({-6.2f, 27.4f + su, 8.6f + 2.2f * -c}, 0.25f, 0.12f, {-0.6f, -0.3f, -1}); q.mano[1] = pende(1, {7.2f, 27.0f + su - 1.6f * c, 5.0f + 5.6f * c}, 0, {0.5f, -0.2f, -1}); q.mano[1].f = figlio(F{q.mano[1].f.o, {1, 0, 0}, {0, 0.5f, 0.866f}, {0, -0.866f, 0.5f}}, {0, 0, 0}, F{}); q.mano[1].f.x = {0, 0.5f, -0.866f}; q.mano[1].f.y = norm(V{-0.25f, 0.30f, 1}); q.mano[1].f.z = norm(cross(q.mano[1].f.y, V{0, 1, 0})); q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z); }
    } else if (n.starts_with("zoppo")) {                                            // la gamba sinistra ferita: rigida, il busto le cade sopra e la mano la tiene
        constexpr float DX[] = {-4.6f, 0.0f, 4.8f, 1.2f}, SX[] = {4.2f, 1.0f, -4.6f, -1.6f}, SU[] = {0, 2.4f, 0, 0}, STRISCIA[] = {0, 0, 0.6f, 0.4f}, GIU[] = {-1.5f, -0.3f, 0.0f, -0.6f};
        const std::size_t i = static_cast<std::size_t>(k);
        q.bacino = {i == 0 ? 0.8f : -0.4f, 23.0f + GIU[i], 0}, q.giro_bacino = {0, 0.05f, i == 0 ? -0.12f : 0.04f}, q.giro_torace = {0.12f, 0.34f, i == 0 ? -0.14f : -0.05f}, q.giro_testa = {-0.10f, -0.30f, 0.05f};
        q.piede = {{{-3.0f, SU[i], DX[i]}, {3.6f, STRISCIA[i], SX[i]}}}, q.giro_piede = {{{-0.15f, i == 0 ? 0.35f : 0.0f, 0}, {0.45f, i == 2 ? 0.35f : 0.0f, 0}}};
        const V coscia{4.8f, 19.6f + GIU[i], 3.9f + 0.32f * SX[i]}; q.mano[1] = pende(1, {coscia.x + 0.6f, coscia.y + 2.0f, coscia.z}, 0.15f, {1, 0, -0.5f}); q.mano[1].f.z = norm(V{-0.3f, 0, -1}); q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z);
        if (lungo_) { q.arma = 2, q.ferro = verso({-7.6f, 24.0f + GIU[i], 4.4f}, 0.10f, 0.55f); q.mano[0] = pugno(q.ferro, {0, -1.75f, -0.10f}, {-0.6f, 0, -1}, 0.1f); }
        else if (!mostro) una_mano({-7.6f, 24.4f + GIU[i], 5.8f}, 0.75f, 0.05f, {-0.5f, 0, -1});
        q.ferite = 8;
    } else if (n == "pronto") {
        larghe(); q.giro_testa = {0, 0.02f, 0};
        if (lungo_) q.giro_torace = {-0.55f, 0.10f, 0}, q.giro_testa.x = 0.50f, imbraccia({-3.4f, 27.8f, 4.6f}, 0.10f, 0.08f); else q.giro_torace = {0, 0.08f, 0}, due_mani({-0.2f, 30.2f, 10.6f}, 0.60f);
    } else if (n == "estrae") {
        larghe();
        if (lungo_) q.giro_torace = {-0.45f, 0.08f, 0}, q.giro_testa.x = 0.42f, imbraccia({-3.6f, 31.0f, 5.4f}, 0.45f, -0.30f, -0.15f);
        else { q.giro_torace = {0.18f, 0.10f, 0.10f}, q.giro_testa = {-0.16f, 0.06f, -0.05f}; una_mano({-7.5f, 27.6f, 2.4f}, 1.15f, -0.15f, {-0.8f, 0.25f, -1}); q.mano[1] = pende(1, {9.6f, 23.0f, 3.4f}, 0.35f, {1, 0, -0.7f}); q.mano[1].forma = TESA; }
    } else if (n == "mira" || n == "fuoco0" || n == "fuoco1") {
        larghe(); const float urto = n == "fuoco0" ? 1.0f : n == "fuoco1" ? 0.5f : 0.0f; q.vampa = n == "fuoco0" ? 1 : n == "fuoco1" ? 2 : 0;
        if (mostro) {                                                               // apre le braccia e spinge avanti il petto
            q.giro_torace = {0, -0.10f - 0.06f * urto, 0}, q.giro_testa = {0, 0.16f, 0}; q.piede[1].z = 1.2f, q.piede[0].z = -0.6f;
            for (std::size_t i = 0; i < 2; ++i) { const float x = i ? 1.0f : -1.0f; q.mano[i] = pende(i, {x * (14.6f + urto), 26.4f + 2.4f * urto, 1.6f}, 0.1f, {x * 0.3f, 0.6f, -1}); q.mano[i].f.y = norm(V{x * 0.75f, -0.65f, 0.25f}); q.mano[i].f.z = norm(cross(V{0, 0, 1}, q.mano[i].f.y) * -x); q.mano[i].f.x = cross(q.mano[i].f.y, q.mano[i].f.z); q.mano[i].forma = TESA; }
        } else if (lungo_) q.giro_torace = {-0.62f, 0.06f - 0.03f * urto, 0}, q.giro_testa = {0.58f, 0.10f, 0.06f}, imbraccia({-2.9f, 35.4f + 0.2f * urto, 4.6f - 0.7f * urto}, 0.0f, -0.03f * urto);
        else q.giro_torace = {0, 0.06f - 0.03f * urto, 0}, q.giro_testa = {0, 0.10f, 0}, due_mani({0, 37.9f + 0.5f * urto, 11.9f - 0.9f * urto}, -0.10f * urto);
    } else if (n == "mirab" || n == "fuocob") {                                     // con un braccio ferito si tira con una mano sola, di fianco. Le SS qui hanno la pistola di riserva
        larghe(); const float urto = n == "fuocob"; q.vampa = urto > 0; q.piede = {{{-4.6f, 0, 3.0f}, {4.8f, 0, -2.6f}}}, q.giro_piede = {{{-0.10f, 0, 0}, {0.55f, 0, 0}}};
        q.giro_torace = {0.62f, 0.05f, 0.05f}, q.giro_testa = {-0.55f, 0.08f, 0}; una_mano({-3.6f, 38.0f + 0.6f * urto, 16.4f - 0.9f * urto}, -0.14f * urto, 0, {-0.7f, -1, 0});
        q.mano[1] = pende(1, {5.2f, 21.6f, -3.0f}, 0.15f, {0.8f, 0, -1}); q.ferite = 2;
    } else if (n.starts_with("ricarica")) {
        larghe(); q.giro_testa = {-0.05f, 0.34f, 0}; const bool cerca = k == 1; q.senza = !cerca || true;
        if (lungo_) { q.giro_torace = {-0.30f, 0.12f, 0}, q.giro_testa.x = 0.15f; imbraccia({-4.2f, 30.6f, 6.4f}, 0.70f, -0.38f, -0.25f); }
        else una_mano({-2.4f, 32.0f, 9.6f}, -0.55f, 0.35f, {-1, -0.8f, -0.3f}), q.giro_torace = {0, 0.12f, 0};
        if (cerca) q.mano[1] = pende(1, {5.6f, 26.4f, 4.6f}, -0.1f, {1, 0, -0.8f}); else if (!lungo_) q.mano[1] = pugno(q.ferro, {0.35f, -3.6f, -1.4f}, {1, -0.8f, 0}, -0.4f);
        if (lungo_ && !cerca) q.mano[1] = pugno(q.ferro, {0.1f, -6.4f, 8.2f}, {0.8f, -1, 0}, -0.6f), q.senza = false;
    } else if (n.starts_with("lancia")) {
        if (lungo_) a_tracolla();
        if (k == 0) {
            larghe(); q.bacino = {-0.6f, 22.6f, -1.4f}, q.piede = {{{-4.4f, 0, -4.2f}, {4.0f, 0, 4.0f}}}; q.giro_bacino = {-0.25f, 0, 0}, q.giro_torace = {-0.55f, -0.16f, 0.10f}, q.giro_testa = {0.72f, 0.05f, -0.05f}; q.granata = true;
            q.mano[0] = pende(0, {-9.0f, 43.4f, -6.0f}, 0, {-1, -0.3f, -0.2f}); q.mano[0].f.y = norm(V{0.1f, 1, -0.35f}), q.mano[0].f.z = norm(V{0.2f, 0.33f, 1}), q.mano[0].f.x = cross(q.mano[0].f.y, q.mano[0].f.z), q.mano[0].forma = APERTA;
            q.mano[1] = pende(1, {5.8f, 38.6f, 13.4f}, 0, {0.6f, -1, 0}); q.mano[1].f.y = norm(V{0, 0.12f, 1}), q.mano[1].f.z = norm(V{-0.4f, -1, 0.12f}), q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z), q.mano[1].forma = TESA;
        } else {
            q.bacino = {0.4f, 21.8f, 2.4f}, q.piede = {{{-3.6f, 1.1f, -7.2f}, {3.8f, 0, 5.0f}}}, q.giro_piede = {{{-0.2f, 0.7f, 0}, {0.15f, 0, 0}}}; q.giro_bacino = {0.2f, 0.10f, 0}, q.giro_torace = {0.45f, 0.36f, -0.05f}, q.giro_testa = {-0.55f, -0.34f, 0};
            q.mano[0] = pende(0, {-2.4f, 31.5f, 17.0f}, 0, {-1, 0.2f, 0}); q.mano[0].f.y = norm(V{0.1f, -0.35f, 1}), q.mano[0].f.z = norm(V{0, 1, 0.35f}), q.mano[0].f.x = cross(q.mano[0].f.y, q.mano[0].f.z), q.mano[0].forma = TESA;
            q.mano[1] = pende(1, {9.6f, 24.0f, -4.6f}, -0.35f, {0.8f, 0, -1});
        }
    } else if (n == "disarmato") {                                                  // si tiene il braccio colpito
        larghe(); q.bacino.y = 22.2f, q.fondina = false; q.giro_torace = {0.15f, 0.30f, 0.12f}, q.giro_testa = {-0.05f, 0.05f, 0.08f}, q.ferite = 4, q.bocca = true;
        q.mano[0] = pende(0, {-6.6f, 23.8f, 7.4f}, 0.35f, {-1, 0, -0.7f}); q.mano[1] = pende(1, {-3.4f, 27.4f, 8.6f}, 0, {1, -0.6f, 0.2f}); q.mano[1].f.y = norm(V{-1, -0.15f, -0.25f}), q.mano[1].f.z = norm(V{0.25f, 0, -1}), q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z);
    } else if (n.starts_with("dolore")) {
        larghe(); q.ferite = k ? 1 : 2, q.bocca = true;
        if (k == 0) {                                                               // il colpo gli porta indietro la spalla sinistra
            q.bacino = {-0.8f, 22.2f, -1.0f}, q.giro_torace = {0.55f, -0.20f, 0.12f}, q.giro_testa = {-0.35f, -0.12f, 0.14f};
            q.mano[1] = pende(1, {12.6f, 29.0f, -5.2f}, 0, {0.3f, -1, -0.5f}); q.mano[1].f.y = norm(V{0.9f, -0.1f, -0.3f}), q.mano[1].f.z = norm(V{0, 1, 0.1f}), q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z), q.mano[1].forma = TESA;
            q.mano[0] = pende(0, {-9.6f, 24.6f, 7.4f}, 0.4f, {-1, 0.2f, -0.5f});
        } else {                                                                    // si piega sullo stomaco
            q.bacino = {0.3f, 21.2f, -1.8f}, q.giro_bacino.y = 0.12f, q.giro_torace = {-0.12f, 0.52f, -0.06f}, q.giro_testa = {0.10f, 0.02f, -0.10f};
            q.mano[1] = pende(1, {1.8f, 26.0f, 8.4f}, 0, {1, -0.2f, 0.1f}); q.mano[1].f.y = norm(V{-1, -0.2f, -0.1f}), q.mano[1].f.z = norm(V{0.1f, 0.1f, -1}), q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z);
            q.mano[0] = pende(0, {-8.4f, 21.8f, 6.2f}, 0.3f, {-1, 0.1f, -0.6f});
        }
        if (lungo_) { q.arma = 2, q.ferro = verso(q.mano[0].f.o + V{0.4f, 1.2f, 1.6f}, 0.5f, 0.55f, -0.4f); q.mano[0] = pugno(q.ferro, {0, -1.75f, -0.10f}, q.mano[0].gomito, 0.1f); }
        else if (!mostro) una_mano(q.mano[0].f.o + V{0, 0.8f, 1.6f}, 0.7f, -0.2f, q.mano[0].gomito);
    } else if (n.starts_with("cadeb")) {                                            // in avanti: in ginocchio, poi faccia a terra
        q.fondina = false, q.ferite = 1, q.bocca = k < 2, q.occhi = k < 2;
        const float china[] = {0.0f, 0.06f, 0.92f, PI / 2}, gir[] = {0.0f, -0.25f, -0.55f, -0.85f}; const std::size_t i = static_cast<std::size_t>(k);
        q.radice = gira(gir[i], china[i], 0);
        if (k == 0) { q.bacino = {0.5f, 19.8f, -1.0f}, q.piede = {{{-4.6f, 0, 1.6f}, {4.2f, 0.6f, -4.0f}}}, q.giro_piede[1].y = 0.4f, q.giro_torace = {0.2f, 0.42f, 0.08f}, q.giro_testa = {0, 0.25f, 0.1f}; }
        if (k == 1) { q.bacino = {0, 12.6f, -1.5f}, q.piede = {{{-4.2f, 1.8f, -9.6f}, {4.4f, 1.8f, -9.0f}}}, q.giro_piede = {{{-0.2f, 1.15f, 0}, {0.2f, 1.15f, 0}}}, q.giro_torace = {-0.15f, 0.30f, -0.12f}, q.giro_testa = {0.1f, 0.45f, -0.1f}; }
        if (k < 2) { const float y = q.bacino.y; q.mano[0] = pende(0, {-2.2f, y + 5.2f, 6.8f}, 0, {-1, 0, 0}); q.mano[1] = pende(1, {2.0f, y + 3.6f, 7.2f}, 0, {1, 0, 0}); for (std::size_t j = 0; j < 2; ++j) { const float x = j ? 1.0f : -1.0f; Mano& m = q.mano[j]; m.f.y = norm(V{-x, -0.15f, 0.1f}), m.f.z = norm(V{0, 0.1f, -1}), m.f.x = cross(m.f.y, m.f.z); } }
        else {
            if (k == 2) q.radice.o = q.radice.verso({0, 0, 0}) + V{0, 3.4f, -9.0f}; else q.radice.o = q.radice.y * -24.0f + V{0, 4.1f, 0};
            q.bacino = {0, k == 2 ? 19.0f : 23.4f, 0}, q.piede = {{{-4.4f, k == 2 ? 0.0f : 0.6f, k == 2 ? -4.0f : -0.6f}, {5.2f, k == 2 ? 3.0f : 1.6f, k == 2 ? -6.0f : -0.8f}}}, q.giro_piede = {{{-0.7f, 0.9f, 0}, {0.8f, 0.9f, 0}}}, q.polo = {{{-0.6f, 0, 1}, {1, 0, 0.6f}}};
            q.giro_torace = {0.06f, k == 2 ? 0.15f : -0.04f, 0.08f}, q.giro_testa = {k == 2 ? 0.4f : 1.15f, k == 2 ? -0.2f : 0.0f, 0.1f};
            q.mano[0] = pende(0, {-11.0f, 44.0f, k == 2 ? 7.0f : 2.4f}, 0, {-1, 0, 0.2f}); q.mano[0].f.y = norm(V{0.15f, 1, 0}), q.mano[0].f.z = {0, 0, 1}, q.mano[0].f.x = cross(q.mano[0].f.y, q.mano[0].f.z), q.mano[0].forma = TESA;
            q.mano[1] = pende(1, {12.5f, 26.0f, k == 2 ? 6.0f : 2.4f}, 0, {1, 0.2f, 0}); q.mano[1].f.y = norm(V{0.35f, -1, 0}), q.mano[1].f.z = {0, 0, 1}, q.mano[1].f.x = cross(q.mano[1].f.y, q.mano[1].f.z);
        }
        if (k > 1 && !mostro) { q.copricapo = false; if (k == 2) q.volato = verso({9.0f, 16.0f, 17.0f}, 0.6f, 0.9f, 0.4f); else q.volato = verso({12.0f, tipo ? -0.4f : 1.6f, 22.0f}, 0.9f, tipo ? 0.0f : 0.25f, 0.2f); }
        if (k == 3) q.pozza = true; q.chino = k == 3 ? 0.17f : k == 2 ? 0.12f : 0.07f;
    } else if (n.starts_with("cade")) {                                             // all'indietro, a braccia larghe
        q.fondina = false, q.ferite = 1, q.bocca = true, q.occhi = k < 2;
        const float china[] = {-0.12f, -0.55f, -1.15f, -PI / 2}, gir[] = {0.0f, 0.20f, 0.50f, 0.80f}; const std::size_t i = static_cast<std::size_t>(k);
        q.radice = gira(gir[i], china[i], 0);
        if (k == 3) q.radice.o = q.radice.y * -24.0f + V{0, 4.0f, 0}; else if (k == 2) q.radice.o = q.radice.y * -9.0f + V{0, 7.6f, 0}; else if (k == 1) q.radice.o = V{0, 0.6f, 2.0f};
        q.bacino = {0, k == 0 ? 21.8f : k == 1 ? 20.0f : k == 2 ? 20.5f : 23.2f, k == 2 ? 2.5f : k == 1 ? 1.5f : 0.0f};
        if (k == 0) q.piede = {{{-4.4f, 0.6f, 3.2f}, {4.6f, 0, -2.4f}}}, q.giro_piede[0].y = -0.35f;
        if (k == 1) q.piede = {{{-4.6f, 3.0f, 7.6f}, {4.6f, 0.6f, 2.0f}}}, q.giro_piede = {{{-0.3f, -0.2f, 0}, {0.3f, 0.2f, 0}}};
        if (k == 2) q.piede = {{{-5.4f, 2.0f, 8.6f}, {5.0f, 0.4f, 4.0f}}}, q.giro_piede = {{{-0.4f, 0.1f, 0}, {0.4f, 0.2f, 0}}};
        if (k == 3) q.piede = {{{-6.0f, 0.4f, -1.6f}, {5.2f, 7.5f, -1.4f}}}, q.giro_piede = {{{-0.75f, 0.15f, 0}, {0.45f, -0.55f, 0}}}, q.polo[1] = {0.55f, 0, 1};
        q.giro_torace = {k == 0 ? -0.35f : 0.10f, k == 0 ? -0.18f : k == 3 ? 0.03f : 0.10f, 0.08f}, q.giro_testa = {k == 3 ? -0.85f : 0.2f, k == 0 ? -0.25f : k == 3 ? 0.10f : 0.30f, 0.1f};
        const V destra[] = {{-14.0f, 38.5f, 5.0f}, {-14.5f, 41.0f, 4.5f}, {-15.5f, 41.5f, 2.0f}, {-16.8f, 42.0f, -2.6f}}, sinistra[] = {{13.2f, 34.0f, 6.0f}, {14.0f, 37.5f, 6.0f}, {14.6f, 31.0f, 3.0f}, {13.4f, 25.2f, -2.6f}};
        for (std::size_t j = 0; j < 2; ++j) { const float x = j ? 1.0f : -1.0f; Mano& m = q.mano[j]; m = pende(j, j ? sinistra[i] : destra[i], 0, {x * 0.2f, -1, -0.4f}); m.f.y = norm(V{x, j && k == 3 ? -0.6f : 0.35f, 0.05f}), m.f.z = {0, 0, k == 3 ? -1.0f : 1.0f}, m.f.z = norm(m.f.z - m.f.y * dot(m.f.z, m.f.y)), m.f.x = cross(m.f.y, m.f.z), m.forma = k == 3 ? APERTA : TESA; }
        if (k > 0 && !mostro) { q.copricapo = false; F o; if (k == 1) o = verso({5.0f, 49.0f, -20.0f}, 0.5f, -0.8f, 0.5f); else if (k == 2) o = verso({9.0f, 27.0f, -28.0f}, 1.0f, -1.8f, 0.7f); else o = verso({-2.0f, tipo ? -0.4f : 1.7f, -29.0f}, 0.4f, tipo ? 0.05f : 0.15f, -0.25f); q.volato = o; }
        if (k == 3) q.pozza = true; q.chino = k == 3 ? 0.17f : k == 2 ? 0.12f : 0.07f;
    }
    if (mostro) q.copricapo = true;
    return q;
}

// ------------------------------------------------------------------------------------------------ resa
constexpr int L = 384, A = 304, BASSO = 276;                                        // punto di appoggio: L / 2, BASSO
constexpr float Q = 4.0f, SMUSSO = 1.10f;                                           // quattro punti per unita'; altezza allungata come gli altri nemici
struct Colpo { Mat m; float v; };
// Cio' che sul modello e' dipinto: occhi, bocca, bottoni, tasche, cuciture. Lavora nelle coordinate del pezzo.
static void dipingi(const Ossa& k, int tipo, Pezzo z, V p, V n, Mat& m, float& v) {
    if (z == TESTA && m == PELLE) {
        const V h = k.tes.dentro(p); const V w{dot(n, k.tes.x), dot(n, k.tes.y), dot(n, k.tes.z)};
        if (h.y < -4.2f) return;
        const float x = std::abs(h.x);
        if (h.z > 1.2f) {
            const float ex = x - 1.30f, ey = h.y - 0.02f;
            if (k.q.occhi) {
                if (std::abs(ex) < 0.74f && std::abs(ey) < 0.27f) m = OSSO, v = tipo == 3 ? 0.62f : 0.80f;
                if (std::abs(ex + 0.06f) < 0.27f && std::abs(ey) < 0.30f) m = tipo == 3 ? ROSSO : BLU, v = tipo == 3 ? 0.62f : 0.40f;
                if (std::abs(ex) < 0.86f && ey > 0.24f && ey < 0.47f) m = NERO, v = 0.6f;
            } else if (std::abs(ex) < 0.80f && std::abs(ey) < 0.13f) v *= 0.35f;
            if (std::abs(ex - 0.02f) < 1.02f && std::abs(h.y - 0.82f - 0.10f * ex) < 0.17f) m = tipo == 3 ? NERO : CAPELLI, v = 0.22f;
            if (!k.q.bocca && x < 0.98f && std::abs(h.y + 2.20f + 0.05f * x) < 0.115f && h.z > 2.2f) v *= 0.30f;
            if (x < 0.75f && std::abs(h.y + 2.72f) < 0.13f) v *= 0.78f;
            if (x > 0.26f && x < 0.62f && std::abs(h.y + 1.36f) < 0.13f && h.z > 3.0f) v *= 0.45f;
            if (k.q.bocca && x < 0.80f && std::abs(h.y + 2.45f) < 0.55f && w.z > -0.4f && h.z < 3.0f) m = SANGUE, v = 0.12f;
        }
        if (tipo == 3) {                                                            // cuciture sulla guancia e sulla fronte
            const float a = h.x * 0.6f - (h.y + 1.6f) * 0.8f, l = h.x * 0.8f + (h.y + 1.6f) * 0.6f;
            if (h.z > 0.8f && l > 0.9f && l < 3.0f && (std::abs(a) < 0.10f || (std::abs(a) < 0.42f && std::abs(std::remainder(l, 0.62f)) < 0.10f))) v *= 0.30f;
            if (h.z > 0.8f && std::abs(h.x) < 1.9f && (std::abs(h.y - 1.55f) < 0.10f || (std::abs(h.y - 1.55f) < 0.36f && std::abs(std::remainder(h.x, 0.62f)) < 0.10f))) v *= 0.35f;
        } else {
            if (tipo == 0 && k.q.copricapo && std::abs(h.x) > 1.0f && std::abs(h.z - 0.95f + 0.0f * h.y - (h.y < -2.2f ? 0.75f * (-2.2f - h.y) : 0.0f)) < 0.17f && h.y < 0.6f && h.y > -3.7f) m = CUOIO, v = 0.40f;                      // sottogola
            if (h.z > 0.6f && h.y < -1.7f) v *= 0.93f;                              // ombra della barba
        }
        return;
    }
    if (z == MANO || z == MANO_) {
        const V h = k.f[z].dentro(p); const std::size_t i = z == MANO_;
        if (k.q.mano[i].forma == PUGNO) { if (h.z > 0.25f && std::min(std::abs(h.y + 0.66f), std::min(std::abs(h.y), std::abs(h.y - 0.66f))) < 0.13f) v *= 0.48f; }
        else if (h.y > 1.9f) { const float a = std::abs(std::remainder(h.x - 0.0f, 0.56f)); if (std::abs(h.x) < 1.0f && a < 0.10f && std::abs(h.x) < 0.9f) v *= 0.55f; }
        return;
    }
    if (m == CUOIO && z == TORACE && tipo != 3) { const V t = k.tor.dentro(p); const float x = std::abs(t.x); if (t.z > 0.8f && t.y > 11.5f && t.y < 13.2f && x > 0.62f && x < 2.05f) { m = ACCIAIO; v = 0.45f + 0.25f * (t.y > 12.1f); if (x < 0.86f || x > 1.82f || t.y < 11.75f || t.y > 12.95f) v = 0.18f; } return; }
    if (k.q.ferite && (m == PANNO || m == CALZONI)) {                               // la macchia si allarga attorno al foro
        float r = 9.0f; const V a = k.tor.dentro(p);
        if (k.q.ferite & 1 && z == TORACE && a.z > 0) r = std::hypot(a.x - 2.2f, (a.y - 5.6f) * (a.y < 5.6f ? 0.60f : 1.0f));
        auto braccio = [&](Pezzo w) { if (z != w) return; const V l = k.f[w].dentro(p); r = std::hypot(l.x * 0.7f - 0.2f, (l.y - 5.0f) * 0.75f) - 0.4f * (l.z > 0); };
        if (k.q.ferite & 2) braccio(BRACCIO_); if (k.q.ferite & 4) braccio(BRACCIO);
        if (k.q.ferite & 8 && z == COSCIA_) { const V l = k.f[COSCIA_].dentro(p); if (l.z > -1.0f) r = std::hypot(l.x * 0.7f, (l.y - 7.2f) * (l.y > 7.2f ? 0.55f : 1.0f)); }
        const float orlo = r + 1.3f * (rumore(p * 0.9f) - 0.5f); if (orlo < 1.55f) { m = SANGUE, v = (orlo < 0.55f ? 0.12f : 0.26f) + 0.45f * v; return; }
    }
    if (tipo == 3 && m == PANNO) {                                                  // camicia lacera: toppe grigie cucite, strappi sulla pelle, il viola attorno all'innesto
        const V l = k.f[z].dentro(p); const float a = rumore({l.x * 0.22f + 5.0f * static_cast<float>(z), l.y * 0.20f, l.z * 0.22f}) + 0.25f * (rumore(l * 0.7f) - 0.5f), b = rumore({l.x * 0.42f + 3.0f * static_cast<float>(z) + 9.0f, l.y * 0.55f, l.z * 0.42f});
        if (z == TORACE && l.z > 0 && std::hypot(l.x, l.y - 5.6f) < 3.3f + 1.3f * (rumore(l * 0.9f) - 0.4f)) { m = SANGUE, v *= 0.75f; return; }
        if (z == AVAMBRACCIO_ && l.y > 1.6f + 1.6f * rumore(l * 0.8f)) { m = PELLE, v = v * 1.1f + 0.08f; if (l.y < 2.6f) v *= 0.7f; return; }
        if (b > 0.80f) { m = PELLE, v = b < 0.83f ? 0.10f : v * 0.95f + 0.05f; return; }
        if (a > 0.60f) { m = CALZONI; v = a < 0.625f ? v * 0.35f : v * 1.05f + 0.05f; } else if (a > 0.585f) v *= 0.60f;
        return;
    }
    if (m != PANNO) return;
    const V t = k.tor.dentro(p), b = k.bac.dentro(p);
    auto bottone = [&](float x, float y, V q) { const float r = std::hypot(q.x - x, q.y - y); if (r < 0.40f) m = tipo == 2 ? ORO : ACCIAIO, v = 0.42f + 0.45f * (q.y > y - 0.05f) * (q.x < x + 0.1f); else if (r < 0.62f && q.y < y) v *= 0.62f; };
    auto tasca = [&](float x, float y, float w, float a, V q) {                     // y = lembo in alto
        const float dx = std::abs(q.x - x), dy = y - q.y; if (dx > w + 0.15f || dy < -0.12f || dy > a + 0.15f) return;
        const float punta = 1.25f + 0.45f * (1 - dx / w);
        if (std::abs(dy - punta) < 0.13f || (std::abs(dx - w) < 0.13f && dy > 0) || std::abs(dy) < 0.12f || std::abs(dy - a) < 0.13f) v *= 0.55f; else if (dy > 0.12f && dy < 0.36f) v += 0.09f; else if (dy > punta && dy < punta + 0.45f) v *= 0.80f;
    };
    if ((z == TORACE || z == BACINO) && b.z > 0 && tipo != 3) {
        const bool alto = b.y > CINTURA; const V q = alto ? t : b;
        if (std::abs(q.x - 0.16f) < 0.12f) v *= 0.50f; else if (q.x > 0.28f && q.x < 0.50f) v += 0.08f;
        if (alto) { for (float y : {9.9f, 7.5f, 5.1f, 2.7f}) bottone(-0.62f, y, t); tasca(-3.35f, 8.0f, 1.55f, 3.6f, t), tasca(3.35f, 8.0f, 1.55f, 3.6f, t), bottone(-3.35f, 6.75f, t), bottone(3.35f, 6.75f, t); }
        else { bottone(-0.62f, 0.2f, b), bottone(-0.62f, -2.2f, b), tasca(-3.6f, 0.1f, 1.65f, 3.9f, b), tasca(3.6f, 0.1f, 1.65f, 3.9f, b); }
        if (tipo == 2 && alto) for (int j = 0; j < 3; ++j) if (std::abs(t.x - 2.45f - 0.85f * static_cast<float>(j)) < 0.40f && std::abs(t.y - 8.75f) < 0.42f) m = j == 1 ? ORO : ROSSO, v = 0.55f;         // nastrini
    }
    if (z == TORACE && b.z <= 0 && b.y > CINTURA && std::abs(t.x) < 0.12f && t.y < 10.5f) v *= 0.62f;                                       // cucitura della schiena
    if (z == BACINO && b.z <= 0 && b.y < CINTURA && std::abs(b.x) < 0.14f && b.y < -0.6f) v *= 0.45f;                                       // spacco
    if (z == BRACCIO || z == BRACCIO_) { const V l = k.f[z].dentro(p); if (std::abs(l.y - 0.4f) < 0.13f && l.z > 0) v *= 0.62f; }
    if (z == AVAMBRACCIO || z == AVAMBRACCIO_) { const V l = k.f[z].dentro(p); if (std::abs(l.y - 5.45f) < 0.15f) v *= 0.55f; }
}
#ifdef PALOMBARO
#include "palombaro056.hpp"
#elif defined CAPOSTAZIONE
#include "capostazione057.hpp"
#elif defined CAPI
#include "capi050.hpp"
#elif defined VITA
#include "vita065.hpp"
#else
#define CORPO uomo
#define POSA posa
#define DIPINGI dipingi
#define ELENCO POSE
static V bocca_di(const Ossa& k, int tipo, V o) { return tipo == 3 ? k.tor.dentro(o) - V{0, 5.6f, 11.6f} : k.f[ARMA_].dentro(o) - V{0, 0.9f, k.q.arma == 1 ? 5.6f : 15.8f}; }
#endif
static bool stoffa(int m) { return m == PANNO || m == CALZONI || m == COPRICAPO || m == FASCIA; }
static void striscia(const Ossa& k, int tipo, int vista, int by, std::vector<std::uint8_t>& out, std::vector<float>& fondo, std::vector<float>& lume, std::vector<std::uint8_t>& chi_e) {
    const float an = PI / 8 * static_cast<float>(vista), ca = std::cos(an), sa = std::sin(an), cp = std::cos(k.q.chino), sp = std::sin(k.q.chino);
    auto gira_ = [&](V w) { return V{w.x * ca + w.z * sa, w.y, -w.x * sa + w.z * ca}; };
    auto campo = [&](V w) { return CORPO(k, tipo, gira_(w)); };
    const V avanti{0, -sp, -cp}, su{0, cp, -sp}, luce = norm({-0.55f, 0.78f, 0.55f}), contro = norm({0.9f, 0.2f, -0.35f});
    auto raggio = [&](float x, float y, float& t, float vicino, T& c, float da) {
        const V o = V{x, 0, 0} + su * y - avanti * 60.0f; t = da;
        float minimo = 1e6f;
        for (int i = 0; i < 120 && t < 112.0f; ++i) { c = campo(o + avanti * t); minimo = std::min(minimo, c.d); if (c.d < vicino) return minimo; t += std::max(vicino * 0.7f, c.d * 0.86f); }
        t = 1e6f; return minimo;
    };
    constexpr int B = 8;
    for (int bx = 0; bx < L; bx += B) {
        T c; float t, inizio; const float X = (static_cast<float>(bx) + B * 0.5f - L * 0.5f) / Q, Y = (BASSO - static_cast<float>(by) - B * 0.5f) / (Q * SMUSSO);
        if (raggio(X, Y, inizio, 1.55f, c, 14.0f) > 1.55f) continue;
        for (int y = by; y < by + B; ++y) for (int x = bx; x < bx + B; ++x) {
            std::array<float, QUANTI> peso{}, tono{}; Mat primo = NIENTE;
            std::array<float, 4> dist; std::array<T, 4> chi; float vicino = 1e6f;
            auto schermo = [&](std::size_t g, float& px, float& py) { px = (static_cast<float>(x) + 0.25f + 0.5f * static_cast<float>(g & 1) - L * 0.5f) / Q, py = (BASSO - static_cast<float>(y) - 0.25f - 0.5f * static_cast<float>(g >> 1)) / (Q * SMUSSO); };
            for (std::size_t g = 0; g < 4; ++g) { float px, py; schermo(g, px, py); raggio(px, py, t, 0.02f, c, inizio); dist[g] = t, chi[g] = c, vicino = std::min(vicino, t); }
            if (vicino > 1e5f) continue;
            fondo[static_cast<std::size_t>(y * L + x)] = vicino;
            float luce_ = 0, somma = 0, volte = 0; V normale{}; std::size_t da = 9;
            for (std::size_t g = 0; g < 4; ++g) {
                t = dist[g]; if (t > 1e5f) { peso[0] += 1; continue; }
                float px, py; schermo(g, px, py);
                const V p = V{px, 0, 0} + su * py - avanti * 60.0f + avanti * t; const float h = 0.05f;
                if (p.y < -0.3f) { peso[0] += 1; continue; }
                Mat m = chi[g].m; const Pezzo z = chi[g].z; const V o = gira_(p); float v = 0;
                if (m == VAMPA) {
                    const V q = bocca_di(k, tipo, o);
                    v = cl(1.10f - len(q) / (k.q.vampa == 1 ? 6.6f : 5.2f), 0, 1); peso[m] += 1, tono[m] += v; if (!g) primo = m; continue;
                }
                V n;
                if (da < 4 && chi[da].m == m && chi[da].z == z && std::abs(dist[da] - t) < 0.45f) n = normale, v = luce_;
                else {
                n = norm({campo(p + V{h, 0, 0}).d - campo(p - V{h, 0, 0}).d, campo(p + V{0, h, 0}).d - campo(p - V{0, h, 0}).d, campo(p + V{0, 0, h}).d - campo(p - V{0, 0, h}).d});
                float buio = 0; for (int i = 1; i <= 4; ++i) { const float q = 0.33f * static_cast<float>(i * i); buio += std::max(0.0f, q - campo(p + n * q).d) / q * (0.40f / static_cast<float>(i)); }
                if (p.y < 2.0f) buio += 0.08f * (2.0f - p.y);
                float ombra = 1; for (float q = 0.7f; q < 24.0f;) { const float e = campo(p + n * 0.15f + luce * q).d; ombra = std::min(ombra, 8.0f * e / q); if (ombra < 0.02f) break; q += std::max(0.5f, e); } ombra = cl(ombra, 0, 1);
                const float spigolo = cl((campo(p - n * 0.55f).d + 0.55f) / 0.55f, 0, 1), ld = std::max(0.0f, dot(n, luce)), lc = std::max(0.0f, dot(n, contro)), cielo = 0.5f + 0.5f * n.y, lucido = std::max(0.0f, dot(n, norm(luce - avanti)));
                const V l = k.f[z].dentro(o); const float lar = std::atan2(n.x, n.z), piano = std::sqrt(std::max(0.0f, 1 - n.y * n.y));
                auto banda = [&](float dove, float largo) { return cl((largo - std::abs(lar - dove)) / (largo * 0.5f), 0, 1) * piano; };
                const float opaco = 0.13f + 0.52f * ld * (0.15f + 0.85f * ombra) + 0.16f * cielo + 0.09f * lc;
                switch (m) {
                    case PANNO: case CALZONI: v = 0.09f + 0.82f * std::pow(ld, 1.15f) * (0.16f + 0.84f * ombra) + 0.19f * cielo + 0.09f * lc; if (m == CALZONI) v *= 0.95f; break;
                    case PELLE: v = 0.20f + 0.58f * ld * (0.25f + 0.75f * ombra) + 0.18f * cielo + 0.10f * lc + 0.10f * std::pow(lucido, 14.0f); break;
                    case ELMO: v = 0.12f + 0.42f * ld * (0.2f + 0.8f * ombra) + 0.15f * cielo + 0.12f * lc + 0.32f * std::pow(lucido, 14.0f) * ombra + 0.16f * spigolo + 0.07f * (rumore(l * 1.3f) - 0.5f); if (spigolo > 0.5f && rumore(l * 1.9f) > 0.72f) v += 0.14f; break;
                    case STIVALE: v = 0.06f + 0.26f * ld * (0.2f + 0.8f * ombra) + 0.12f * cielo + 0.16f * lc + 0.42f * std::pow(lucido, 16.0f) * ombra + 0.22f * banda(-0.50f, 0.16f) * (0.3f + 0.7f * ombra) + 0.10f * banda(0.95f, 0.12f); break;
                    case SUOLA: v = 0.10f + 0.25f * ld + 0.10f * cielo; break;
                    case CUOIO: v = 0.10f + 0.40f * ld * (0.2f + 0.8f * ombra) + 0.14f * cielo + 0.10f * lc + 0.26f * std::pow(lucido, 18.0f) * ombra + 0.16f * spigolo; break;
                    case COPRICAPO: case FASCIA: v = 0.10f + 0.52f * ld * (0.2f + 0.8f * ombra) + 0.18f * cielo + 0.10f * lc; break;
                    case CAPELLI: v = 0.14f + 0.50f * ld * (0.2f + 0.8f * ombra) + 0.16f * cielo + 0.08f * lc + 0.34f * (rumore({l.x * 2.6f, l.y * 0.7f, l.z * 1.8f}) - 0.5f); break;
                    case ARMA: v = 0.12f + 0.30f * ld * (0.2f + 0.8f * ombra) + 0.14f * cielo + 0.16f * lc + 0.42f * std::pow(lucido, 22.0f) * ombra + 0.24f * spigolo; break;
                    case ACCIAIO: case ORO: v = 0.24f + 0.36f * ld * (0.3f + 0.7f * ombra) + 0.16f * cielo + 0.10f * lc + 0.40f * std::pow(lucido, 16.0f) * ombra + 0.18f * spigolo; break;
                    case NERO: v = 0.12f + 0.24f * ld * ombra + 0.12f * cielo + 0.75f * std::pow(lucido, 20.0f) * ombra; break;
                    case SANGUE: v = 0.14f + 0.34f * ld * ombra + 0.14f * cielo + 0.55f * std::pow(lucido, 40.0f); break;
                    case FELDGRAU: v = 0.12f + 0.42f * ld * (0.2f + 0.8f * ombra) + 0.13f * cielo + 0.10f * lc + 0.30f * std::pow(lucido, 20.0f) * ombra + 0.16f * spigolo; break;
#ifdef VITA                                                                         // gli arredi con le stesse luci di oggetti044.cpp: chi si siede non cambia il colore della sedia
                    case FERRO: { const float specchio = 0.30f * banda(-0.62f, 0.17f) * (0.35f + 0.65f * ombra) + 0.16f * banda(0.95f, 0.12f) - 0.12f * banda(0.25f, 0.4f); v = 0.09f + 0.30f * ld * ombra + 0.11f * cielo + 0.13f * lc + 0.7f * specchio + 0.30f * std::pow(lucido, 30.0f) * ombra + 0.24f * spigolo + 0.10f * (rumore(o * 1.1f) - 0.5f); if (rumore(o * 0.45f + V{9, 2, 4}) > 0.80f) m = RUGGINE, v = opaco * 1.15f; break; }
                    case CERAMICA: v = 0.18f + 0.44f * ld * (0.2f + 0.8f * ombra) + 0.13f * cielo + 0.12f * lc + 0.35f * (0.30f * banda(-0.62f, 0.17f) * (0.35f + 0.65f * ombra) + 0.16f * banda(0.95f, 0.12f) - 0.12f * banda(0.25f, 0.4f)) + 0.50f * std::pow(lucido, 60.0f) * ombra; break;
                    case STOFFA: v = opaco + 0.08f * (rumore(o * 0.7f) - 0.5f); break;
                    case BRACE: v = 0.35f + 0.65f * std::max(0.0f, -dot(n, avanti)); break;
                    case LEGNOX: case LEGNOY: case LEGNOZ: { const V r = m == LEGNOX ? V{o.x * 1.1f, o.y * 1.1f, o.z * 0.09f} : m == LEGNOZ ? V{o.x * 0.09f, o.y * 1.1f, o.z * 1.1f} : V{o.x * 1.1f, o.y * 0.09f, o.z * 1.1f}; const float f = rumore(r) + 0.5f * rumore(r * 2.3f); v = opaco + 0.10f * spigolo + 0.10f * (std::abs(std::sin(f * 9.0f)) - 0.6f); break; }
#endif
                    default: v = opaco; break;
                }
                v *= 1.0f - cl(buio, 0, 0.72f); luce_ = v, normale = n, da = g;
                }
                if (m == SUOLA) m = STIVALE;
                const Mat prima = m; const float base = v; DIPINGI(k, tipo, z, o, gira_(n), m, v);
                if (stoffa(m) && (m == prima || tipo == 3)) somma += base, volte += 1;
                peso[m] += 1, tono[m] += cl(v, 0, 1); if (!g) primo = m;
            }
            (void)primo;
            std::size_t w = 0; for (std::size_t i = 1; i < QUANTI; ++i) if (peso[i] > peso[w]) w = i;
            if (peso[0] >= 3 || !w) continue;
            if (stoffa(static_cast<int>(w)) && volte > 0) lume[static_cast<std::size_t>(y * L + x)] = somma / volte, chi_e[static_cast<std::size_t>(y * L + x)] = static_cast<std::uint8_t>(chi[0].z + 1);
            const std::size_t q = static_cast<std::size_t>(y * L + x) * 2; out[q] = static_cast<std::uint8_t>(w), out[q + 1] = static_cast<std::uint8_t>(tono[w] / peso[w] * 255.0f);
        }
    }
}
int main(int n, char** v) {
    if (n > 1 && !std::strcmp(v[1], "elenco")) { for (const Voce& e : ELENCO) std::printf("%s %d %d\n", e.nome, e.tipi, e.viste); return 0; }
    if (n < 4) return 2;
    const int tipo = std::atoi(v[3]);
    std::vector<int> quali; for (int i = 4; i < n; ++i) for (int j = 0; j < static_cast<int>(std::size(ELENCO)); ++j) if (!std::strcmp(v[i], ELENCO[j].nome)) quali.push_back(j);
    const char* viste = std::getenv("VISTE");                                       // VISTE=0,2,4: solo quelle
    std::vector<int> giro; if (viste) for (const char* c = viste; *c;) { giro.push_back(std::atoi(c)); while (*c && *c != ',') ++c; if (*c) ++c; } else for (int i = 0; i < 16; ++i) giro.push_back(i);
    std::vector<std::array<int, 2>> l; std::vector<Ossa> ossa;
    for (int j = 0; j < static_cast<int>(std::size(ELENCO)); ++j) if ((ELENCO[j].tipi >> tipo & 1) && (quali.empty() ? n < 5 : std::find(quali.begin(), quali.end(), j) != quali.end())) for (int i : giro) if (viste || i % (16 / ELENCO[j].viste) == 0) l.push_back({j, i}), ossa.push_back(monta(POSA(ELENCO[j].nome, tipo)));
    constexpr std::size_t N = static_cast<std::size_t>(L * A), RIGHE = A / 8;
    std::vector<std::vector<std::uint8_t>> out(l.size(), std::vector<std::uint8_t>(N * 2));
    std::vector<std::vector<float>> fondo(l.size(), std::vector<float>(N, 1e6f)), lume(l.size(), std::vector<float>(N, 0.0f));
    std::vector<std::vector<std::uint8_t>> chi_e(l.size(), std::vector<std::uint8_t>(N, 0));
    std::atomic<std::size_t> prossimo{0}; std::vector<std::thread> th;
    for (int i = 0; i < std::atoi(v[2]); ++i) th.emplace_back([&] { for (std::size_t j; (j = prossimo++) < l.size() * RIGHE;) striscia(ossa[j / RIGHE], tipo, l[j / RIGHE][1], static_cast<int>(j % RIGHE) * 8, out[j / RIGHE], fondo[j / RIGHE], lume[j / RIGHE], chi_e[j / RIGHE]); });
    for (auto& t : th) t.join();
    FILE* f = std::fopen(v[1], "wb"); if (!f) return 1;
    std::fwrite("OFO1", 1, 4, f); const std::int32_t c = static_cast<std::int32_t>(l.size()); std::fwrite(&c, 4, 1, f);
    for (std::size_t q = 0; q < l.size(); ++q) {
        for (int y = 1; y < A - 1; ++y) for (int x = 1; x < L - 1; ++x) {           // via la grana: la luce del panno e' la mediana di quella attorno
            const std::size_t e = static_cast<std::size_t>(y * L + x); if (!chi_e[q][e] || lume[q][e] < 0.01f) continue;
            std::array<float, 9> v_{}; std::size_t quanti = 0; for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) { const std::size_t w = static_cast<std::size_t>((y + dy) * L + x + dx); if (chi_e[q][w] == chi_e[q][e]) v_[quanti++] = lume[q][w]; }
            std::nth_element(v_.begin(), v_.begin() + quanti / 2, v_.begin() + quanti);
            out[q][e * 2 + 1] = static_cast<std::uint8_t>(cl(static_cast<float>(out[q][e * 2 + 1]) * cl(v_[quanti / 2] / lume[q][e], 0.6f, 1.4f), 0, 255));
        }
        const std::vector<std::uint8_t> prima = out[q]; const auto& z = fondo[q];
        for (int y = 1; y < A - 1; ++y) for (int x = 1; x < L - 1; ++x) {           // un filo scuro dove un pezzo passa davanti a un altro
            const std::size_t e = static_cast<std::size_t>(y * L + x); if (!prima[e * 2] || prima[e * 2] == VAMPA) continue;
            float d = 0; for (std::size_t w : {e - 1, e + 1, e - static_cast<std::size_t>(L), e + static_cast<std::size_t>(L)}) if (prima[w * 2]) d = std::max(d, z[e] - z[w]);
            if (d > 1.3f) out[q][e * 2 + 1] = static_cast<std::uint8_t>(static_cast<float>(prima[e * 2 + 1]) * (d > 3.0f ? 0.5f : 0.68f));
        }
        int x0 = L, x1 = -1, y0 = A, y1 = -1;                                       // si scrive solo il riquadro pieno
        for (int y = 0; y < A; ++y) for (int x = 0; x < L; ++x) if (out[q][static_cast<std::size_t>(y * L + x) * 2]) x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        if (x1 < 0) x0 = y0 = x1 = y1 = 0;
        const std::int32_t t[6] = {l[q][0], l[q][1], x1 - x0 + 1, y1 - y0 + 1, L / 2 - x0, BASSO - y0}; std::fwrite(t, 4, 6, f);
        for (int y = y0; y <= y1; ++y) std::fwrite(&out[q][static_cast<std::size_t>(y * L + x0) * 2], 1, static_cast<std::size_t>(t[2]) * 2, f);
    }
    return std::fclose(f) ? 1 : 0;
}
