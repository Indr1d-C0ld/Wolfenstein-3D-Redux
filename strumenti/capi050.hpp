// Corpi, armi, pose e dettagli dei comandanti; lo include soldati049.cpp quando lo compila capi050.cpp.
// attrezzo: una cifra binaria per cosa. Ognuna segue la mano che la tiene, oppure il ferro indicato se e' a terra.
enum Attrezzo { ROTANTI = 1, FIALA = 2, BISTURI = 4, MARTELLO = 8, TROMBONE = 16 };
constexpr float LUNGA = 14.6f, TUBO = 13.4f;                                         // dalla presa alla bocca: rotante e lanciagranate
static bool corazzato(int t) { return t == 0; }
static bool castellano(int t) { return t < 2; }

static void rotante(T& s, V g, float giro, Pezzo z) {                               // presa nell'origine, canne verso +z
    S q; q.p = g;
    s.u(q.cassa({0, 1.1f, 1.4f}, {1.55f, 1.45f, 3.3f}, 0.5f), ARMA, z), s.u(q.cilz({0, 1.0f, -2.3f}, 0.9f, 1.25f, 0.3f), FERRO, z);
    s.u(q.cassa({0, 2.75f, 1.2f}, {0.45f, 0.35f, 2.2f}, 0.15f), ACCIAIO, z), s.u(q.cilz({0, 1.0f, 5.0f}, 0.55f, 1.85f, 0.2f), ACCIAIO, z);
    for (int j = 0; j < 6; ++j) { const float a = PI / 3 * static_cast<float>(j) + giro; s.u(q.cilz({1.12f * std::cos(a), 1.0f + 1.12f * std::sin(a), 9.6f}, 4.8f, 0.44f, 0.08f), ARMA, z); }
    s.u(q.cilz({0, 1.0f, 9.3f}, 0.32f, 1.72f, 0.1f), ACCIAIO, z), s.u(q.cilz({0, 1.0f, 13.2f}, 0.42f, 1.78f, 0.12f), ACCIAIO, z);
    s.u(q.cassa({0, -0.75f, 3.2f}, {0.85f, 0.95f, 1.1f}, 0.3f), OTTONE, z);          // bocchetta del nastro
}
static void fiala(T& s, V h, Pezzo z) {                                             // matraccio nel palmo: vetro verde, collo e tappo
    S q; q.p = h;
    s.u(q.palla({0, 3.4f, 1.0f}, 1.75f), GEMMAV, z), s.u(q.asta({0, 4.6f, 1.0f}, {0, 6.6f, 1.0f}, 0.62f), GEMMAV, z), s.u(q.asta({0, 6.5f, 1.0f}, {0, 7.3f, 1.0f}, 0.72f), LEGNOX, z);
}
static void bisturi(T& s, V h, Pezzo z) {
    S q; q.p = h;
    s.u(q.asta({0, -1.6f, 0.4f}, {0, 3.0f, 0.4f}, 0.34f), ACCIAIO, z), s.u(q.cassa({0, 4.6f, 0.55f}, {0.14f, 1.9f, 0.52f}, 0.08f), ACCIAIO, z);
}
static void martello(T& s, V g, Pezzo z) {                                          // manico lungo y, testa in alto: una mazza da fonderia con le facce battute
    S q; q.p = g;
    s.u(q.asta({0, -7.0f, 0}, {0, 12.5f, 0}, 0.62f), LEGNOY, z), s.u(q.asta({0, -7.6f, 0}, {0, -6.4f, 0}, 0.85f), FERRO, z);
    s.u(q.cassa({0, 14.2f, 0}, {1.95f, 2.15f, 3.1f}, 0.35f), ACCIAIO, z), s.u(std::min(q.cilz({0, 14.2f, 3.5f}, 0.8f, 2.35f, 0.3f), q.cilz({0, 14.2f, -3.5f}, 0.8f, 2.35f, 0.3f)), ACCIAIO, z);
    s.u(q.cassa({0, 14.2f, 0}, {2.15f, 0.55f, 1.1f}, 0.2f), RAME, z), s.u(q.asta({0, 11.4f, 0}, {0, 12.2f, 0}, 1.05f), FERRO, z);
}
static void trombone(T& s, V g, Pezzo z) {                                          // lanciagranate: un tubo di fonderia col tamburo
    S q; q.p = g;
    s.u(std::max(q.cilz({0, 1.6f, 6.0f}, 7.0f, 1.75f, 0.2f), -q.cilz({0, 1.6f, 13.5f}, 3.0f, 1.25f, 0.1f)), ARMA, z), s.u(std::max(q.cilz({0, 1.6f, 12.6f}, 0.8f, 2.25f, 0.25f), -q.cilz({0, 1.6f, 13.5f}, 3.0f, 1.25f, 0.1f)), RAME, z);
    s.u(q.cilz({0, 0.2f, 3.2f}, 2.0f, 2.75f, 0.35f), FERRO, z), s.u(q.cilz({0, 1.6f, -1.6f}, 1.0f, 2.05f, 0.3f), RAME, z);
    for (int j = 0; j < 6; ++j) { const float a = PI / 3 * static_cast<float>(j) + 0.4f; s.u(q.cilz({1.6f * std::cos(a), 0.2f + 1.6f * std::sin(a), 5.2f}, 0.25f, 0.62f, 0.1f), OTTONE, z); }
    s.u(q.cassa({0, 3.6f, 9.0f}, {0.2f, 0.7f, 0.5f}, 0.1f), ARMA, z), s.u(q.asta({0, -0.6f, 9.0f}, {0, -2.6f, 8.6f}, 0.75f), LEGNOY, z);
}
static V bocca_di(const Ossa& k, int tipo, V o) {
    const V a = k.f[MANO].dentro(o) - V{0, 2.3f, LUNGA + 0.6f}, b = k.f[MANO_].dentro(o) - V{0, castellano(tipo) ? 2.3f : 3.0f, castellano(tipo) ? LUNGA + 0.6f : TUBO + 1.2f};
    return castellano(tipo) && len(a) < len(b) ? a : b;
}

// --- teste: la stessa faccia adulta dei soldati, poi barba, occhiali, cicatrici
static void testa_capo(T& s, const Ossa& k, int tipo) {
    testa(s, k, 0);
    const V h = k.tes.dentro(s.p); S q; q.p = h;
    const float cute = q.uovo({0, 1.0f, -0.7f}, {3.12f, 3.22f, 3.66f});
    if (castellano(tipo)) {                                                         // spazzola grigia, basette, baffi folti
        s.u(std::max(std::max(cute, 1.2f - h.y + 0.55f * std::max(0.0f, h.z)), h.z - 2.2f) * 0.9f + 0.20f * (rumore({h.x * 2.6f, h.y * 0.6f, h.z * 2.6f}) - 0.5f), CAPELLI, TESTA);
        s.u(std::max(std::max(cute - 0.05f, -1.5f - h.y), h.z - 0.5f - (h.y > 1.0f ? 9.0f : 0.0f)) * 0.9f, CAPELLI, TESTA);
        for (float x : {-1.0f, 1.0f}) s.u(q.asta({x * 0.25f, -1.72f, 3.35f}, {x * 1.95f, -2.15f, 2.35f}, 0.50f, 0.24f) + 0.10f * (rumore(h * 3.0f) - 0.5f), CAPELLI, TESTA), s.u(q.asta({x * 1.95f, -2.15f, 2.35f}, {x * 2.55f, -1.55f, 1.70f}, 0.24f, 0.12f), CAPELLI, TESTA);
    } else if (tipo == 2) {                                                         // calvo in cima, ciuffi ai lati, occhiali tondi
        for (float x : {-1.0f, 1.0f}) s.u(q.uovo({x * 2.75f, 0.35f, -1.5f}, {0.95f, 1.55f, 1.95f}) + 0.35f * (rumore({h.x * 2.2f, h.y * 1.6f, h.z * 2.2f}) - 0.5f), CAPELLI, TESTA);
        s.u(q.uovo({0, -0.3f, -3.5f}, {2.4f, 1.5f, 0.9f}) + 0.3f * (rumore(h * 2.2f) - 0.5f), CAPELLI, TESTA);
        for (float x : {-1.32f, 1.32f}) s.u(q.anelloz({x, 0.05f, 3.30f}, 0.98f, 0.17f), ACCIAIO, TESTA), s.u(q.cilz({x, 0.05f, 3.26f}, 0.07f, 0.92f, 0.03f), ACQUA, TESTA);
        s.u(q.asta({-0.36f, 0.22f, 3.40f}, {0.36f, 0.22f, 3.40f}, 0.13f), ACCIAIO, TESTA);
        for (float x : {-1.0f, 1.0f}) s.u(q.asta({x * 2.25f, 0.18f, 3.1f}, {x * 3.05f, 0.25f, -0.6f}, 0.13f), ACCIAIO, TESTA);
        s.u(q.uovo({0, -3.35f, 0.9f}, {1.9f, 0.85f, 1.6f}) * 0.9f, PELLE, TESTA);     // il doppio mento
    } else {                                                                        // calvo, barba quadrata, occhiali da saldatore sulla fronte
        const float barba = fondi(q.uovo({0, -2.9f, 1.5f}, {2.35f, 1.7f, 2.0f}), q.uovo({0, -5.0f, 1.9f}, {1.55f, 2.3f, 1.15f}), 1.4f) + 0.42f * (rumore({h.x * 1.9f, h.y * 0.7f, h.z * 1.9f}) - 0.5f);
        s.u(std::max(barba, h.y + 1.15f + 0.35f * std::max(0.0f, 1.0f - std::abs(h.x))) * 0.85f, CAPELLI, TESTA);
        for (float x : {-1.0f, 1.0f}) s.u(q.asta({x * 0.2f, -1.75f, 3.3f}, {x * 1.7f, -2.3f, 2.4f}, 0.48f, 0.30f), CAPELLI, TESTA), s.u(q.asta({x * 2.85f, 0.5f, 0.3f}, {x * 2.5f, -2.4f, 0.6f}, 0.50f), CAPELLI, TESTA);
        s.u(std::max((std::hypot(h.x / 3.05f, (h.z + 0.6f) / 3.62f) - 1.0f) * 3.2f - 0.10f, std::abs(h.y - 2.35f - 0.12f * h.z) - 0.42f) * 0.9f, CUOIO, TESTA);
        for (float x : {-1.35f, 1.35f}) s.u(q.cilz({x, 2.75f, 2.75f}, 0.75f, 1.12f, 0.2f), RAME, TESTA), s.u(q.cilz({x, 2.75f, 3.35f}, 0.22f, 0.82f, 0.08f), NERO, TESTA);
    }
}

// --- il corpo: come uomo(), ma ogni misura si allarga con la taglia
static T gigante(const Ossa& k, int tipo, V p) {
    T s; s.p = p; S w; w.p = p;
    const Posa& q = k.q; const bool ferro = castellano(tipo), camice = tipo == 2, fuoco = tipo == 3;
    const float B = ferro ? 1.30f : camice ? 1.10f : 1.45f, G = ferro ? 1.20f : camice ? 1.06f : 1.22f;
    { const float d = w.palla(k.tes.o, 8.0f); if (d > 1.5f) s.lontano(d); else testa_capo(s, k, tipo); }
    const V t = k.tor.dentro(p), b = k.bac.dentro(p);
    float corpo = 1e6f, falda = 1e6f;
    const float largo = std::min(w.asta(k.tor.fuori({-6.5f, 7.0f, 0}), k.tor.fuori({6.5f, 7.0f, 0}), 9.6f), w.asta(k.bac.fuori({0, camice ? -9.0f : -4.0f, 0}), k.tor.fuori({0, 2.0f, 0}), camice ? 13.0f : 11.0f));
    const bool vicino = largo < 1.5f;
    if (!vicino) s.lontano(largo);
    else {
        S e; e.p = t; S g; g.p = b;
        const float px = ferro ? 7.6f : camice ? 6.5f : 7.7f, pz = ferro ? 5.0f : camice ? 4.7f : 5.2f, pancia = camice ? 2.0f : fuoco ? 1.2f : 0.3f;
        float petto = fondi(e.uovo({0, 6.0f, 0.45f}, {px, 6.4f, pz}), std::min(e.asta({0, 10.2f, -0.35f}, {-SPALLA + 1.0f, SPALLA_SU + 0.2f, -0.3f}, 3.0f, 2.8f), e.asta({0, 10.2f, -0.35f}, {SPALLA - 1.0f, SPALLA_SU + 0.2f, -0.3f}, 3.0f, 2.8f)), 3.4f);
        petto = fondi(petto, e.asta({0, 10.0f, -0.6f}, {0, 12.4f, -0.1f}, 3.9f, 2.6f), 3.0f);
        petto = fondi(petto, e.uovo({0, 1.0f, 0.5f + pancia * 0.7f}, {px * 0.88f, 5.0f, pz - 0.4f + pancia * 0.6f}), 3.0f);
        petto = fondi(petto, g.uovo({0, 0.6f, 0.2f + pancia * 0.4f}, {px * 0.86f, 4.6f, pz - 0.2f + pancia * 0.4f}), 2.4f);
        const float onde = petto > 1.4f ? 0.3f : pieghe({t.x * 1.1f, t.y + 0.25f * std::abs(t.x), t.z}, 0.46f, 3);
        corpo = petto - (0.5f + 0.6f * liscia(7.5f, 1.5f, t.y)) * onde * (ferro ? 0.5f : 1.0f);
        s.u(corpo * 0.80f, PANNO, TORACE);
        // falda: corta per chi porta la corazza, fino alle ginocchia per il camice
        const float orlo = camice ? -14.5f + 0.4f * std::sin(b.x * 1.1f) : -4.4f, scende = CINTURA - b.y;
        const float ax = px * 0.90f + (camice ? 0.17f : 0.13f) * scende, az = pz + pancia * 0.5f + (camice ? 0.16f : 0.12f) * scende;
        falda = (std::hypot(b.x / ax, (b.z - pancia * 0.35f) / az) - 1.0f) * az;
        for (std::size_t i = 0; i < 2; ++i) {
            falda = fondi(falda, w.asta(k.anca[i], k.ginocchio[i], 3.75f * G, 3.6f * G), 1.8f);
            if (camice) falda = fondi(falda, w.asta(k.ginocchio[i], k.ginocchio[i] + (k.caviglia[i] - k.ginocchio[i]) * 0.35f, 3.9f), 1.8f);
        }
        falda -= falda > 1.4f ? 0.2f : (camice ? 0.55f : 0.3f) * liscia(CINTURA, orlo, b.y) * std::sin(std::atan2(b.x, b.z) * (camice ? 8.0f : 7.0f) + 1.2f) + 0.35f * pieghe({b.y * 0.5f, b.x * 1.2f, b.z}, 0.7f, 17);
        falda = std::max(falda, std::max(b.y - CINTURA, orlo - b.y));
        if (camice) falda = std::max(falda, b.z > 0 ? 0.45f + 0.07f * scende - std::abs(b.x) : -9.0f);        // lo spacco davanti
        s.u(falda * 0.80f, PANNO, BACINO);
    }
    // braccia
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i], c = k.gomito[i], z = k.polso[i]; const float su = w.asta(a, c, 2.45f * B, 2.05f * B), giu = w.asta(c, z, 2.05f * B, 1.45f * B), x = i ? 1.0f : -1.0f;
        const Pezzo bz = static_cast<Pezzo>(BRACCIO + i), az = static_cast<Pezzo>(AVAMBRACCIO + i);
        if (std::min(su, giu) > 2.6f) { s.lontano(std::min(su, giu) - 1.2f); continue; }
        const V l = k.f[BRACCIO + i].dentro(p), m = k.f[AVAMBRACCIO + i].dentro(p);
        if (fuoco) {                                                                // braccia nude: deltoide, bicipite, avambraccio, poi il bracciale di cuoio
            S o; o.p = l; S r; r.p = m; const V muscolo = norm(k.f[BRACCIO + i].z);
            float d = fondi(w.asta(a, c, 2.7f, 2.2f), w.uovo(a + (c - a) * 0.52f, {2.9f, 2.9f, 2.9f}), 1.6f); d = fondi(d, w.palla(a + V{x * 0.2f, 0.3f, 0} + muscolo * 0.1f, 3.35f), 1.8f);
            d = fondi(d, fondi(w.asta(c, z, 2.35f, 1.7f), w.palla(c + (z - c) * 0.30f, 2.65f), 1.6f), 1.1f);
            s.u(d * 0.88f, PELLE, giu < su ? az : bz);
            s.u(std::max(w.asta(c, z, 2.62f, 2.15f), std::abs(m.y - 5.4f) - 1.75f) * 0.88f, CUOIO, az);
            for (float y : {4.4f, 6.3f}) s.u(std::max(w.asta(c, z, 2.78f, 2.30f), std::abs(m.y - y) - 0.26f) * 0.88f, ACCIAIO, az);
            continue;
        }
        const float su_ = su > 1.2f ? su - 0.3f : su - 0.85f * (0.5f + 0.7f * liscia(3.0f, 8.0f, l.y)) * pieghe(l, 0.74f, 11.0f + static_cast<float>(i));
        const float giu_ = giu > 1.2f ? giu - 0.3f : giu - 0.80f * (1.1f - 0.7f * liscia(1.0f, 6.0f, m.y)) * pieghe(m, 0.80f, 31.0f + static_cast<float>(i));
        s.u(fondi(su_, giu_, 0.9f) * 0.78f, PANNO, giu_ < su_ ? az : bz);
        if (ferro) {
            if (corazzato(tipo) || i == 1) {                                        // spallaccio a tre lame: con la corazza aperta ne resta uno
                S o; o.p = l;
                for (int j = 0; j < 3; ++j) { const float y = -0.7f + 2.3f * static_cast<float>(j), r = 4.55f - 0.30f * static_cast<float>(j);
                    s.u(std::max(std::abs(std::hypot(l.x, l.z) * 0.96f - r + 0.10f * (l.y - y) * (l.y - y) - (j ? 0.0f : 0.0f)) - 0.34f, std::max(std::abs(l.y - y) - 1.35f, -l.z - 0.6f)) * 0.75f, ELMO, bz); }
                s.u(std::max(o.uovo({0, -1.2f, 0.4f}, {4.45f, 3.0f, 4.5f}), l.y - 0.4f) * 0.85f, ELMO, bz);
                for (float zz : {-2.4f, 2.4f}) s.u(o.palla({zz, 0.4f, 3.75f}, 0.42f), ACCIAIO, bz);
            }
            s.u(std::max(w.asta(c, z, 3.05f, 2.45f), std::abs(m.y - 4.6f) - 2.3f) * 0.85f, ELMO, az);          // bracciale
            for (float y : {2.7f, 6.5f}) s.u(std::max(w.asta(c, z, 3.25f, 2.65f), std::abs(m.y - y) - 0.28f) * 0.85f, ACCIAIO, az);
        } else s.u(std::max(w.asta(c, z, 2.35f, 1.98f), 5.5f - m.y) * 0.85f, VERDE, az);                       // guanti di gomma, fin sopra il polso
    }
    if (vicino) {
        S e; e.p = t; S g; g.p = b;
        const float vita = std::min(corpo, falda);
        if (ferro) {
            s.u((std::hypot(std::hypot(t.x / 1.05f, t.z - 0.35f) - 3.35f, (t.y - 12.4f - 0.14f * t.z) * 0.55f) - 0.75f) * 0.85f, corazzato(tipo) ? ELMO : CUOIO, TORACE);                       // gorgiera
            if (corazzato(tipo)) {                                                  // piastra col filo al centro, tre lame sull'addome, schienale
                const float filo = 0.55f * std::max(0.0f, 1.0f - std::abs(t.x) / 5.5f) * (t.z > 0 ? 1.0f : 0.2f);
                const float piastra = std::max(std::max(e.uovo({0, 6.1f, 0.45f}, {8.35f, 7.0f, 5.75f}) - filo, 3.4f - t.y), t.y - 11.2f + 0.05f * t.x * t.x * (t.z > 0));
                s.u(piastra * 0.82f, ELMO, TORACE);
                s.u(std::max(std::abs(piastra) - 0.42f, std::abs(t.y - 10.6f + 0.05f * t.x * t.x * (t.z > 0)) - 0.42f) * 0.8f, ACCIAIO, TORACE);     // il bordo ribattuto
                for (int j = 0; j < 3; ++j) { const float y = 2.7f - 1.75f * static_cast<float>(j); s.u(std::max(e.uovo({0, y + 0.8f, 0.7f}, {7.6f - 0.25f * static_cast<float>(j), 5.2f, 5.35f}) - 0.3f * filo, std::abs(t.y - y) - 1.02f) * 0.8f, ELMO, TORACE); }
                for (float x : {-1.0f, 1.0f}) { s.u(e.palla({x * 5.6f, 8.6f, 4.35f}, 0.48f), ACCIAIO, TORACE), s.u(e.palla({x * 6.6f, 4.8f, 3.35f}, 0.48f), ACCIAIO, TORACE);
                    s.u(e.asta({x * 4.2f, 11.6f, 3.0f}, {x * 5.0f, 11.8f, -3.0f}, 0.75f), CUOIO, TORACE); }
            } else {                                                                // sotto c'e' la giubba imbottita, le cinghie penzolano
                s.u(e.asta({-4.9f, 11.4f, 1.8f}, {-5.5f, 5.6f, 5.15f}, 0.62f, 0.45f), CUOIO, TORACE), s.u(e.asta({4.4f, 11.6f, 2.2f}, {2.7f, 3.6f, 5.75f}, 0.62f, 0.45f), CUOIO, TORACE);
                s.u(std::max(std::max(e.uovo({0, 6.1f, 0.45f}, {8.35f, 7.0f, 5.75f}), 5.0f - t.y + 0.9f * std::sin(t.x * 1.7f)), std::max(t.z + 0.6f, t.y - 11.2f)) * 0.8f, ELMO, TORACE);      // resta lo schienale
            }
            s.u(e.cily({-4.2f, 5.6f, -7.2f}, 3.9f, 2.55f, 0.5f), FERRO, TORACE), s.u(e.cily({4.2f, 5.6f, -7.2f}, 3.9f, 2.55f, 0.5f), FERRO, TORACE);        // due tamburi di colpi sulla schiena
            for (float x : {-4.2f, 4.2f}) for (float y : {3.2f, 8.0f}) s.u(e.cily({x, y, -7.2f}, 0.35f, 2.72f, 0.1f), ACCIAIO, TORACE);
            s.u(std::max(vita - 0.5f, std::abs(b.y - CINTURA + 0.6f) - 1.10f) * 0.84f, CUOIO, BACINO), s.u(g.cassa({0, CINTURA - 0.6f, 5.75f}, {1.7f, 1.2f, 0.5f}, 0.25f), ACCIAIO, BACINO);
            for (float x : {-1.0f, 1.0f}) { S o; const float c = std::cos(0.62f * x), n = std::sin(0.62f * x); o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c}; s.u(o.cassa({0, -1.9f, 5.9f}, {2.1f, 2.5f, 0.42f}, 0.4f), ELMO, BACINO); }        // scarselle
        } else if (camice) {
            for (float x : {-1.0f, 1.0f}) s.u(e.asta({x * 1.5f, 12.3f, 2.2f}, {x * 2.0f, 6.6f, 5.75f}, 0.95f, 0.55f), PANNO, TORACE);        // risvolti
            s.u(e.asta({0, 11.9f, 2.6f}, {0, 7.4f, 5.4f}, 0.75f, 0.85f), SANGUE, TORACE);                                              // una cravatta scura
            s.u(e.asta({0, 11.8f, 0}, {0, 13.1f, 0.3f}, 3.0f, 2.6f), TELA, TORACE);
            // la cintura delle fiale
            const V n = norm(V{9.6f, 8.6f, 0}); const float su = (t.x + 4.8f) * n.x + (t.y - 9.6f) * n.y;
            s.u(std::max(std::max(corpo - 0.40f, std::abs(su) - 0.95f), -t.y - 3.0f) * 0.84f, CUOIO, TORACE);
            for (int j = 0; j < 5; ++j) { const float a = 0.10f + 0.20f * static_cast<float>(j), x = -4.6f + 8.4f * a, y = 9.4f - 9.4f * a, zz = 5.05f + 3.0f * std::sin(a * 2.4f);
                s.u(e.asta({x, y - 1.0f, zz}, {x, y + 0.8f, zz}, 0.72f), j % 2 ? GEMMAV : ACQUA, TORACE), s.u(e.asta({x, y + 1.3f, zz}, {x, y + 1.7f, zz}, 0.52f), LEGNOX, TORACE); }
            s.u(g.cassa({-4.9f, -3.2f, 5.4f}, {1.9f, 2.2f, 0.5f}, 0.3f), PANNO, BACINO), s.u(g.cassa({5.0f, -3.2f, 5.4f}, {1.9f, 2.2f, 0.5f}, 0.3f), PANNO, BACINO);      // tasche
            s.u(std::min(g.asta({4.4f, -1.6f, 5.9f}, {4.2f, 0.4f, 6.1f}, 0.28f), g.asta({5.4f, -1.6f, 5.7f}, {5.6f, 0.0f, 5.9f}, 0.28f)), ACCIAIO, BACINO);
        } else {                                                                    // grembiule di cuoio: pettorina, bretelle incrociate, falda fino alle ginocchia
            const float grembo = std::max(std::max(corpo - 0.50f, std::max(std::abs(t.x) - 4.3f + 0.22f * t.y, t.y - 9.0f)), std::max(-t.z + 0.8f, -9.0f));
            s.u(grembo * 0.80f, CUOIO, TORACE);
            const float tel = std::max(std::max(std::abs(b.x) - 5.4f - 0.05f * (CINTURA - b.y), std::abs(b.y + 4.6f) - 7.4f), std::abs(b.z - 6.0f - 0.10f * (CINTURA - b.y) + 0.055f * b.x * b.x - 0.35f * std::sin(b.x * 0.9f) * liscia(0, -10.0f, b.y)) - 0.42f);
            s.u(tel * 0.72f, CUOIO, BACINO);
            s.u(std::max(vita - 0.62f, std::abs(b.y - CINTURA) - 0.95f) * 0.84f, NERO, BACINO), s.u(g.cassa({0, CINTURA, 6.65f}, {1.4f, 1.1f, 0.5f}, 0.25f), OTTONE, BACINO);
            for (float x : {-1.0f, 1.0f}) s.u(e.asta({x * 2.5f, 8.6f, 5.35f}, {x * 3.8f, 12.0f, 1.0f}, 0.55f), CUOIO, TORACE), s.u(std::min(e.asta({x * 3.8f, 12.0f, 0.6f}, {x * 2.6f, 9.8f, -5.2f}, 0.62f), e.asta({x * 2.6f, 9.8f, -5.2f}, {-x * 4.0f, 0.2f, -5.7f}, 0.70f)), CUOIO, TORACE), s.u(e.palla({x * 2.5f, 8.3f, 5.75f}, 0.52f), OTTONE, TORACE);
            for (int j = 0; j < 3; ++j) { S o; const float a = 0.80f + 0.42f * static_cast<float>(j), c = std::cos(a), n = std::sin(a); o.p = {b.x * c - b.z * n, b.y, b.x * n + b.z * c}; s.u(o.cily({0, 0.6f, 6.9f}, 1.5f, 1.05f, 0.35f), FELDGRAU, BACINO), s.u(o.cily({0, 2.3f, 6.9f}, 0.35f, 0.55f, 0.1f), OTTONE, BACINO); }      // granate al cinturone
        }
        s.u(e.asta({0, 10.0f, 0}, {0, 14.4f, 0.5f}, 2.7f, 2.35f), PELLE, TESTA);       // collo di toro
    }
    // mani e cio' che stringono
    for (std::size_t i = 0; i < 2; ++i) {
        const Pezzo mz = static_cast<Pezzo>(MANO + i); const float d = w.palla(k.f[mz].fuori({0, q.mano[i].forma == PUGNO ? 0.0f : 1.8f, 0}), 4.2f);
        if (d > 1.0f) s.lontano(d);
        else { T m; m.p = p; Ossa const& o = k; const V c = k.f[mz].o, era = p; m.p = c + (era - c) * (1.0f / 1.16f); mano(m, o, i); s.u(m.d * 1.16f, camice ? VERDE : PELLE, mz); }
    }
    if (q.attrezzo) {
        const F &d0 = q.a_terra ? q.ferro : k.f[MANO], &d1 = q.a_terra ? q.ferro2 : k.f[MANO_];
        const V a = d0.dentro(p), b2 = d1.dentro(p); S h; h.p = a; S j; j.p = b2;
        if (q.attrezzo & ROTANTI) for (int i = 0; i < 2; ++i) { const S& o = i ? j : h; const float d = o.asta({0, 1.9f, -2.5f}, {0, 1.9f, 13.0f}, 3.4f); if (d > 1.0f) s.lontano(d); else rotante(s, o.p - V{0, 1.3f, 0}, q.canne, static_cast<Pezzo>(MANO + i)); }
        if ((q.attrezzo & ROTANTI) && !q.a_terra) for (int i = 0; i < 2; ++i) {     // i nastri dai tamburi alle armi
            const float x = i ? 1.0f : -1.0f; const V da = k.tor.fuori({x * 5.4f, 4.0f, -6.6f}), arr = k.f[MANO + i].fuori({x * 0.6f, 0.2f, 1.6f}), mezzo = (da + arr) * 0.5f + V{x * 3.2f, -3.4f, -1.0f};
            const float d1_ = w.asta(da, mezzo, 0.85f), d2_ = w.asta(mezzo, arr, 0.85f), l = dot(p - da, norm(arr - da)); s.u((std::min(d1_, d2_) - 0.16f * std::cos(l * 5.0f)) * 0.75f, OTTONE, TORACE); }
        if (q.attrezzo & FIALA) { if (h.palla({0, 4, 1}, 4.5f) > 1.0f) s.lontano(h.palla({0, 4, 1}, 4.5f)); else fiala(s, a, MANO); }
        if (q.attrezzo & BISTURI) { if (j.palla({0, 2, 0}, 5.5f) > 1.0f) s.lontano(j.palla({0, 2, 0}, 5.5f)); else bisturi(s, b2, MANO_); }
        if (q.attrezzo & MARTELLO) { const float d = h.asta({0, -7, 0}, {0, 14, 0}, 5.2f); if (d > 1.0f) s.lontano(d); else martello(s, a, MANO); }
        if (q.attrezzo & TROMBONE) { const float d = j.asta({0, 1.6f, -2}, {0, 1.6f, 13}, 4.2f); if (d > 1.0f) s.lontano(d); else trombone(s, b2 - V{0, 1.4f, 0}, MANO_); }
    }
    // gambe
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[PIEDE + i].dentro(p);
        const float su = w.asta(a, c, 3.45f * G, 2.80f * G), giu = w.asta(c, z, 2.70f * G, 1.95f * G), pie = std::max(std::max(std::abs(f.x) - 3.0f, std::abs(f.y - 1.8f) - 2.6f), std::abs(f.z - 1.6f) - 6.8f);
        const float d = std::min(std::min(su, giu), pie); if (d > 2.0f) { s.lontano(d - 0.9f); continue; }
        const V l = k.f[COSCIA + i].dentro(p), m = k.f[STINCO + i].dentro(p); const Pezzo cz = static_cast<Pezzo>(COSCIA + i), sz = static_cast<Pezzo>(STINCO + i), pz = static_cast<Pezzo>(PIEDE + i);
        const float su_ = su > 2.0f ? su - 1.0f : su - 0.95f * (0.45f + 0.65f * liscia(5.0f, 10.5f, l.y)) * pieghe(l, 0.58f, 51.0f + static_cast<float>(i));
        const float giu_ = std::max(w.asta(c, z, 2.62f * G, 2.35f * G) - 0.55f * std::exp(-(m.y - 3.0f) * (m.y - 3.0f) / 1.7f) - (giu > 1.4f ? 0.2f : 0.75f * pieghe(m, 0.85f, 71.0f + static_cast<float>(i))), m.y - 4.7f);
        s.u(fondi(su_, giu_, 1.0f) * 0.78f, CALZONI, giu_ < su_ ? sz : cz);
        S g; g.p = f * (1.0f / 1.14f); const float grinze = giu > 1.4f ? 0.0f : 0.30f * liscia(5.5f, 8.6f, m.y) * pieghe(m, 1.35f, 91.0f);
        float st = std::max(w.asta(c + (z - c) * 0.36f, z, 2.48f * G, 1.78f * G) - grinze, 4.0f - m.y);
        float tom = fondi(g.uovo({0, 1.55f, -0.7f}, {1.62f, 1.75f, 1.95f}), g.asta({0, 1.95f, 0.4f}, {0, 1.05f, 3.4f}, 1.35f, 1.12f), 1.2f); tom = fondi(tom, g.uovo({0, 1.0f, 3.55f}, {1.62f, 1.12f, 2.05f}), 0.9f) * 1.14f;
        st = std::max(fondi(st, tom, 1.0f), 0.35f - f.y);
        s.u(st * 0.86f, STIVALE, m.y < 7.5f && f.y > 2.8f ? sz : pz);
        s.u(std::min(g.cassa({0, 0.32f, 2.2f}, {1.55f, 0.32f, 3.25f}, 0.3f), g.cassa({0, 0.55f, -1.5f}, {1.42f, 0.55f, 1.1f}, 0.2f)) * 1.1f, SUOLA, pz);
        if (ferro) {                                                                // ginocchiera e schiniere
            s.u(std::max(w.asta(c + (z - c) * 0.10f, c + (z - c) * 0.85f, 3.55f, 2.75f), -m.z + 0.3f) * 0.82f, ELMO, sz);
            S o; o.p = m; s.u(o.uovo({0, -0.2f, 2.5f}, {2.5f, 2.3f, 1.9f}) * 0.85f, ELMO, sz), s.u(o.palla({0, -0.2f, 4.4f}, 0.50f), ACCIAIO, sz);
        } else if (fuoco) { S o; o.p = m; s.u(o.uovo({0, 0.0f, 2.3f}, {2.5f, 2.2f, 1.6f}) * 0.85f, CUOIO, sz); }
    }
    if (q.vampa) {
        if (castellano(tipo)) { const V a = k.f[MANO].dentro(p) - V{0, 2.3f, LUNGA}, b2 = k.f[MANO_].dentro(p) - V{0, 2.3f, LUNGA}; if (q.vampa == 1) vampa(s, a, 1), vampa(s, b2 * 1.35f, 2); else vampa(s, b2, 1), vampa(s, a * 1.35f, 2); }
        else vampa(s, k.f[MANO_].dentro(p) - V{0, 3.0f, TUBO}, q.vampa);
    }
    if (q.pozza) { const V c = k.tor.fuori({0, 6, 0}); const float o = std::hypot((p.x - c.x) / 16.5f, (p.z - c.z) / 14.0f) + 0.45f * (rumore({p.x * 0.28f, 1, p.z * 0.28f}) - 0.5f); s.u(std::max((o - 1.0f) * 6.0f, std::abs(p.y) - 0.20f) * 0.7f, SANGUE, TERRA); }
    return s;
}

// --- cio' che e' dipinto
static void dipingi_capo(const Ossa& k, int tipo, Pezzo z, V p, V n, Mat& m, float& v) {
    if (z == TESTA && m == PELLE) {
        dipingi(k, 0, z, p, n, m, v); if (m == CUOIO) m = PELLE, v = 0.55f;             // senza sottogola
        const V h = k.tes.dentro(p);
        if (castellano(tipo) && h.z > 1.0f && std::abs(h.x - 1.55f - 0.10f * (h.y - 0.4f)) < 0.15f && h.y > -1.7f && h.y < 2.2f && std::abs(h.y) > 0.30f) m = SANGUE, v = 0.50f;      // la cicatrice sull'occhio
        if (tipo == 3) { const float r = rumore(h * 1.1f); if (r > 0.66f && h.y > -2.0f) v *= 0.72f; }                // fuliggine
        return;
    }
    if (z == MANO || z == MANO_) { if (m == PELLE || m == VERDE) { Mat q = m; dipingi(k, 0, z, p, n, q, v); } return; }
    if (m == ELMO) {                                                                // lame battute: graffi chiari, ruggine negli angoli, e i colpi presi
        const V l = k.f[z].dentro(p); const float g = rumore({l.x * 0.5f + l.y * 1.9f, l.y * 0.45f - l.x * 1.4f, l.z * 0.5f});
        if (g > 0.80f) v += 0.16f; else if (rumore(l * 0.55f) > 0.72f) m = RUGGINE, v = v * 0.8f + 0.05f;
        if (tipo == 0 && z == TORACE && l.z > 0) for (const V c : {V{-3.2f, 6.9f, 0}, V{2.1f, 4.6f, 0}, V{4.0f, 8.0f, 0}}) { const float r = std::hypot(l.x - c.x, l.y - c.y); if (r < 0.42f) v = 0.08f, m = ELMO; else if (r < 0.75f && l.y < c.y) v += 0.25f; }
        if (tipo == 0 && z == TORACE && l.z > 0 && std::abs(l.x) < 0.14f && l.y > 3.4f) v += 0.20f;
        return;
    }
    if (tipo == 2 && m == PANNO) {                                                  // camice macchiato: davanti schizzi vecchi, orlo sporco
        const V t = k.tor.dentro(p), b = k.bac.dentro(p); const float x = b.x, y = b.y;
        // tre macchie con le colature, dove si pulisce le mani e dove schizza il lavoro: non un motivo sparso
        auto macchia = [&](float mx, float my, float r, float cola) {
            const float orlo = 0.9f * (rumore({x * 1.3f, y * 1.3f, 3}) - 0.5f), dy = y - my;
            if (std::hypot(x - mx, dy) + orlo < r) return true;
            return dy < 0 && dy > -cola * (0.55f + 0.45f * rumore({std::floor((x - mx) * 1.4f), 5, 1})) && std::abs(x - mx) < r * 0.8f && std::abs(std::remainder(x - mx, 0.9f)) < 0.20f;
        };
        const bool a = b.z > 0 && (macchia(3.3f, -2.6f, 1.7f, 6.5f) || macchia(-2.9f, -6.8f, 1.15f, 4.0f) || macchia(3.2f, 9.6f, 0.95f, 2.4f) || macchia(-5.2f, 0.6f, 0.7f, 1.6f));
        if (z == BACINO && a) { m = SANGUE, v = 0.16f + 0.50f * v; return; }
        if (z == BACINO && y < -11.5f + 1.5f * rumore({x, 1, b.z})) v *= 0.74f;
        if (z == TORACE && t.z > 0) { if (std::abs(t.x - 0.2f) < 0.11f && t.y < 6.4f) v *= 0.5f; if (t.y < 6.0f) for (float yy : {4.8f, 1.6f}) if (std::hypot(t.x + 0.75f, t.y - yy) < 0.42f) m = OSSO, v = 0.55f; if (a) m = SANGUE, v = 0.16f + 0.50f * v; }
        if ((z == BRACCIO || z == BRACCIO_)) { const V l = k.f[z].dentro(p); if (std::abs(l.y - 0.4f) < 0.13f) v *= 0.66f; }
    }
    if (tipo == 3) {
        if (m == PANNO) { const V t = k.tor.dentro(p); if (std::abs(std::remainder(t.x + 0.15f * std::sin(t.y), 1.5f)) < 0.14f) v *= 0.76f; }          // costine della canottiera
        if (m == CUOIO && (z == BACINO || z == TORACE)) {                           // bruciature e cuciture del grembiule
            const V b = k.bac.dentro(p); const float a = rumore({b.x * 0.75f, b.y * 0.65f, 2});
            if (a > 0.78f) v *= 0.40f; else if (a > 0.72f) v *= 0.70f;
            if (z == BACINO && std::abs(std::abs(b.x) - 4.7f) < 0.13f && std::remainder(b.y, 0.9f) > 0) v += 0.22f;
        }
        if (m == PELLE && z != TESTA) { const V l = k.f[z].dentro(p); const float r = rumore(l * 0.8f); if (r > 0.70f) v *= 0.70f; if (z == BRACCIO_ && l.x > 0.8f && l.y > 2.5f && l.y < 6.5f && std::abs(l.z - 0.5f * std::sin(l.y * 1.6f)) < 0.20f) v *= 0.55f; }      // fuliggine e una vecchia scottatura
    }
    if (castellano(tipo) && m == PANNO) {                                           // giubba trapuntata: losanghe cucite
        const V t = k.tor.dentro(p); if (z == TORACE) { const float a = std::abs(std::remainder(t.x + t.y, 2.6f)), b = std::abs(std::remainder(t.x - t.y, 2.6f)); if (std::min(a, b) < 0.15f) v *= 0.55f; else if (std::min(a, b) < 0.45f) v *= 0.86f; }
        if (tipo == 1 && z == TORACE && t.z > 0) { const float r = std::hypot(t.x + 2.4f, (t.y - 6.2f) * (t.y < 6.2f ? 0.5f : 1.0f)) + 1.2f * (rumore(p * 0.9f) - 0.5f); if (r < 1.9f) m = SANGUE, v = 0.22f + 0.4f * v; }
    }
    if (k.q.ferite & 1 && m == PANNO && z == TORACE) { const V a = k.tor.dentro(p); const float r = std::hypot(a.x - 2.6f, (a.y - 5.6f) * (a.y < 5.6f ? 0.55f : 1.0f)) + 1.4f * (rumore(p * 0.9f) - 0.5f); if (a.z > 0 && r < 2.6f) m = SANGUE, v = 0.18f + 0.45f * v; }
}

// --- le pose. tipi: 1 castellano, 2 castellano con la corazza aperta, 4 primario, 8 fonditore
constexpr Voce POSE_CAPI[] = {{"fermo", 13, 16}, {"passo0", 15, 16}, {"passo1", 15, 16}, {"passo2", 15, 16}, {"passo3", 15, 16}, {"passo4", 15, 16}, {"passo5", 15, 16},
    {"mira", 15, 16}, {"fuoco0", 11, 16}, {"fuoco1", 11, 16}, {"lancia1", 4, 16}, {"taglio0", 4, 16}, {"taglio1", 4, 16}, {"martello0", 8, 16}, {"martello1", 8, 16}, {"martello2", 8, 16}, {"scoperto", 15, 16}, {"dolore0", 15, 16},
    {"cade0", 14, 16}, {"cade1", 14, 16}, {"cade2", 14, 16}, {"cade3", 14, 16}};
static Posa posa_capo(const char* nome, int tipo) {
    SPALLA = castellano(tipo) ? 9.0f : tipo == 2 ? 7.5f : 9.1f, SPALLA_SU = castellano(tipo) ? 9.3f : 8.8f, ANCA = castellano(tipo) ? 3.9f : tipo == 2 ? 3.6f : 3.9f, OMERO = tipo == 3 ? 8.6f : 8.3f, RADIO = tipo == 3 ? 8.0f : 7.7f;
    const std::string n = nome; const int k = n.back() >= '0' && n.back() <= '9' ? n.back() - '0' : 0; const bool ferro = castellano(tipo), camice = tipo == 2;
    const float f = 2 * PI * static_cast<float>(k) / 6.0f;
    Posa q = n.starts_with("cade") || n.starts_with("dolore") ? posa(nome, 0) : posa("fermo", 0);
    q.arma = 0, q.copricapo = true, q.fondina = false; const float L_ = ferro ? 4.9f : camice ? 4.0f : 4.8f;
    // una mano che impugna: la presa sta nell'origine del ferro
    auto stringe = [&](std::size_t i, F g, V polo) { Mano m; m.f = g, m.forma = PUGNO, m.gomito = polo; q.mano[i] = m; };
    auto regge = [&](std::size_t i, V o, V dita, V palmo, V polo) { Mano m; m.f.o = o, m.f.y = norm(dita), m.f.z = norm(palmo - m.f.y * dot(palmo, m.f.y)), m.f.x = cross(m.f.y, m.f.z), m.gomito = polo; q.mano[i] = m; };
    auto rotanti = [&](V dove, float china, float g) { q.attrezzo |= ROTANTI; stringe(0, verso({-dove.x, dove.y, dove.z}, g, china), {-0.9f, -0.2f, -1}), stringe(1, verso(dove, -g, china), {0.9f, -0.2f, -1}); };
    auto larghe = [&](float w = 1.0f) { q.bacino = {0, 22.6f, 0}, q.piede = {{{-L_ - w, 0, -2.0f}, {L_ + w, 0, 2.4f}}}, q.giro_piede = {{{-0.45f, 0, 0}, {0.25f, 0, 0}}}; };
    auto andatura = [&](float ampio, float alza, float busto) {                     // passo pesante: il corpo cade su ogni piede
        q.bacino = {0.9f * std::sin(f), 22.9f - 0.6f * std::cos(2 * f) - 0.05f * ampio, 0}, q.giro_bacino = {0.14f * std::cos(f), 0.02f, 0.05f * std::sin(f)}, q.giro_torace = {-0.20f * std::cos(f), busto, -0.06f * std::sin(f)}, q.giro_testa = {0.10f * std::cos(f), -0.5f * busto, 0};
        for (std::size_t i = 0; i < 2; ++i) {
            const float a = f + (i ? PI : 0.0f), x = i ? 1.0f : -1.0f, c = std::cos(a), su = std::max(0.0f, -std::sin(a));
            q.piede[i] = {x * (L_ - 1.1f), alza * su * su + (c < -0.3f ? 0.13f * ampio * (-c - 0.3f) : 0.0f), ampio * c + 0.5f}, q.giro_piede[i] = {x * 0.16f, c > 0.5f ? -0.8f * (c - 0.5f) : 0.09f * ampio * std::max(0.0f, -c - 0.1f) + 0.35f * su, 0};
        }
    };
    const float c1 = std::cos(f), c2 = std::cos(2 * f);
    q.piede = {{{-L_, 0, -0.4f}, {L_, 0, 0.8f}}}, q.giro_piede = {{{-0.30f, 0, 0}, {0.30f, 0, 0}}};
    if (n.starts_with("cade") || n == "dolore0") {
        q.polo = {{{-0.15f, 0, 1}, {0.15f, 0, 1}}}; const Posa era = posa(nome, 0); q.piede = era.piede, q.giro_piede = era.giro_piede, q.polo = era.polo, q.chino = era.chino;
        for (std::size_t i = 0; i < 2; ++i) q.piede[i].x += i ? 1.0f : -1.0f;
        if (n == "dolore0") {
            q.bacino = {-0.6f, 22.4f, -1.4f}, q.giro_torace = {0.30f, -0.22f, 0.12f}, q.giro_testa = {-0.25f, -0.14f, 0.12f}, q.piede = {{{-L_ - 1.2f, 0, 1.6f}, {L_ + 1.0f, 0, -3.2f}}};
            if (ferro) rotanti({13.0f, 24.4f, 4.0f}, 0.35f, -0.45f);
            else if (camice) regge(0, {-12.4f, 31.0f, 6.0f}, {-0.6f, 0.5f, 0.4f}, {0.3f, 0.2f, 1}, {-0.5f, -1, -0.3f}), regge(1, {4.4f, 30.0f, 8.6f}, {-1, 0.1f, 0}, {0, 0, -1}, {1, -0.4f, 0});
            else q.attrezzo = TROMBONE | MARTELLO, stringe(0, verso({-13.5f, 25.0f, 3.0f}, 0.2f, 0.9f, 0.5f), {-0.8f, 0, -1}), stringe(1, verso({12.8f, 27.0f, 4.6f}, -0.5f, 0.5f), {0.9f, 0, -1});
        } else {
            for (std::size_t i = 0; i < 2; ++i) q.mano[i].f.o.x += i ? 1.5f : -1.5f;
            q.pozza = k == 3;
            if (k == 3) {                                                           // cio' che gli e' caduto di mano resta accanto a lui
                q.a_terra = true;
                if (ferro) q.attrezzo = ROTANTI, q.ferro = verso({-21.0f, 0.6f, 9.0f}, 0.9f, 0.0f, 1.2f), q.ferro2 = verso({19.0f, 0.6f, 4.0f}, -0.5f, 0.0f, -1.3f);
                else if (camice) q.attrezzo = FIALA, q.ferro = verso({-15.0f, 1.4f, 14.0f}, 0.6f, PI / 2, 0);
                else q.attrezzo = MARTELLO | TROMBONE, q.ferro = verso({-19.0f, 1.8f, -2.0f}, 0.35f, PI / 2, 0), q.ferro2 = verso({18.0f, 1.0f, 2.0f}, -0.6f, 0.0f, 1.4f);
            }
        }
        return q;
    }
    if (ferro) {
        if (n == "fermo") q.giro_torace.y = 0.04f, rotanti({12.0f, 21.6f, 4.0f}, 0.62f, 0.06f);
        else if (n.starts_with("passo")) { andatura(6.2f, 3.0f, 0.09f); rotanti({12.0f, 24.0f + 0.6f * c2, 5.2f}, 0.34f, 0.08f); q.mano[0].f.o.z -= 1.2f * c1, q.mano[1].f.o.z += 1.2f * c1; }
        else if (n == "scoperto") { larghe(); q.bacino.y = 21.6f, q.giro_torace = {0, 0.26f, 0.03f}, q.giro_testa = {0, 0.10f, 0.05f}, q.bocca = true; rotanti({12.6f, 19.6f, 6.0f}, 0.95f, 0.10f); }
        else { larghe(1.4f); const float urto = n == "fuoco0" ? 1.0f : n == "fuoco1" ? 0.6f : 0; q.vampa = n == "fuoco0" ? 1 : n == "fuoco1" ? 2 : 0, q.canne = n == "mira" ? 0.0f : 0.5f * urto + 0.2f; q.giro_torace = {n == "fuoco0" ? 0.04f : -0.04f * urto, 0.05f - 0.05f * urto, 0}, q.giro_testa = {0, 0.06f, 0}, q.bocca = urto > 0; rotanti({11.4f, 28.2f + 0.4f * urto, 7.4f - 0.9f * urto}, -0.02f * urto, 0.05f); }
    } else if (camice) {
        auto lama = [&](V o, V dita, V polo) { q.attrezzo |= BISTURI; F g; g.o = o, g.y = norm(dita), g.z = norm(V{0, 0.2f, 1} - g.y * dot(V{0, 0.2f, 1}, g.y)), g.x = cross(g.y, g.z); stringe(1, g, polo); };
        auto mostra = [&](V o) { q.attrezzo |= FIALA; regge(0, o, {0.15f, 1, 0.1f}, {0.25f, -0.1f, 1}, {-0.8f, -1, -0.2f}); };
        if (n == "fermo") mostra({-7.0f, 28.6f, 10.0f}), lama({9.6f, 20.6f, 2.6f}, {0.1f, -0.75f, 1}, {0.6f, 0, -1}), q.giro_testa = {-0.12f, 0.08f, 0.05f};
        else if (n.starts_with("passo")) { andatura(5.4f, 2.4f, 0.10f); mostra({-7.6f, 28.0f + 0.5f * c2, 9.4f - 0.8f * c1}), lama({9.8f, 21.6f + 0.4f * c2, 3.0f + 3.6f * c1}, {0.1f, -0.6f, 1}, {0.5f, 0, -1}); }
        else if (n == "mira") { larghe(); q.bacino = {-0.5f, 22.6f, -1.2f}, q.giro_bacino = {-0.22f, 0, 0}, q.giro_torace = {-0.45f, -0.14f, 0.08f}, q.giro_testa = {0.62f, 0.04f, -0.04f}; mostra({-10.4f, 43.0f, -2.6f}); lama({8.6f, 30.0f, 9.6f}, {-0.4f, 0.4f, 1}, {0.8f, -0.8f, 0}); }
        else if (n == "lancia1") { larghe(); q.bacino = {0.3f, 21.9f, 2.0f}, q.piede = {{{-L_, 0.9f, -6.4f}, {L_, 0, 4.6f}}}, q.giro_piede = {{{-0.2f, 0.6f, 0}, {0.15f, 0, 0}}}, q.giro_torace = {0.40f, 0.34f, -0.05f}, q.giro_testa = {-0.48f, -0.30f, 0}; regge(0, {-2.6f, 32.0f, 17.4f}, {0.1f, -0.2f, 1}, {0, -1, -0.2f}, {-1, 0.2f, 0}); q.mano[0].forma = TESA; lama({10.8f, 23.4f, -3.4f}, {0.3f, -0.8f, 0.6f}, {0.8f, 0, -1}); }
        else if (n == "taglio0") { larghe(); q.giro_torace = {0.50f, 0.02f, 0.06f}, q.giro_testa = {-0.45f, 0.05f, 0}, q.bocca = true; lama({14.6f, 37.6f, 3.6f}, {0.5f, 0.9f, 0.5f}, {0.6f, -0.8f, -0.4f}); regge(0, {-8.0f, 29.6f, 10.4f}, {0.2f, 0.5f, 1}, {0.2f, -1, 0.5f}, {-1, -0.6f, 0}); q.mano[0].forma = TESA; }
        else if (n == "taglio1") { larghe(); q.bacino = {-0.6f, 21.8f, 2.4f}, q.piede = {{{-L_, 0, 4.4f}, {L_, 1.0f, -5.4f}}}, q.giro_torace = {-0.62f, 0.30f, -0.05f}, q.giro_testa = {0.50f, -0.24f, 0}, q.bocca = true; lama({-3.6f, 30.6f, 17.0f}, {-0.9f, -0.1f, 0.6f}, {1, -0.6f, 0.2f}); regge(0, {-12.0f, 24.0f, -2.0f}, {-0.3f, -0.9f, -0.2f}, {1, 0, 0.2f}, {-0.8f, 0, -1}); }
        else { larghe(); q.bacino.y = 22.0f, q.giro_torace = {-0.12f, 0.30f, 0.05f}, q.giro_testa = {0.05f, 0.24f, 0.04f}; regge(0, {-1.8f, 25.8f, 9.8f}, {0.9f, -0.45f, -0.1f}, {0.1f, 0, -1}, {-1, -0.3f, 0.2f}), lama({11.0f, 26.0f, 5.4f}, {0.2f, 0.3f, 1}, {0.9f, -0.2f, -0.7f}); }      // cerca un'altra fiala alla cintura
    } else {
        auto mazza = [&](V o, V manico, V faccia, V polo) { q.attrezzo |= MARTELLO; F g; g.o = o, g.y = norm(manico), g.z = norm(faccia - g.y * dot(faccia, g.y)), g.x = cross(g.y, g.z); stringe(0, g, polo); };
        auto tubo = [&](V o, float china, float g, float piega = 0) { q.attrezzo |= TROMBONE; stringe(1, verso(o, g, china, piega), {0.9f, -0.2f, -1}); };
        if (n == "fermo") mazza({-12.2f, 23.0f, 3.6f}, {0.10f, 0.96f, 0.26f}, {0, 0, 1}, {-0.8f, 0, -1}), tubo({11.8f, 22.6f, 3.6f}, 0.55f, -0.10f);
        else if (n.starts_with("passo")) { andatura(6.0f, 3.0f, 0.12f); mazza({-11.6f, 26.2f + 0.5f * c2, 5.0f - 1.6f * c1}, {0.16f, 0.90f, -0.42f}, {0, 0.4f, 1}, {-0.8f, 0, -1}), tubo({12.2f, 23.6f + 0.5f * c2, 4.4f + 1.6f * c1}, 0.42f, -0.06f); }
        else if (n == "mira" || n.starts_with("fuoco")) { larghe(1.2f); const float urto = n == "fuoco0" ? 1.0f : n == "fuoco1" ? 0.5f : 0; q.vampa = n == "fuoco0" ? 1 : n == "fuoco1" ? 2 : 0; q.giro_torace = {-0.28f - 0.06f * urto, -0.02f - 0.06f * urto, 0}, q.giro_testa = {0.28f, 0.05f, 0}; tubo({9.6f, 30.0f + 0.6f * urto, 6.8f - 1.6f * urto}, -0.42f - 0.10f * urto, -0.04f), mazza({-13.0f, 23.4f, 1.0f}, {-0.25f, 0.55f, -0.80f}, {0, 0.8f, 0.5f}, {-0.8f, 0, -1}); }
        else if (n == "martello0") { larghe(1.2f); q.bacino = {0, 22.4f, -1.2f}, q.giro_torace = {0.10f, -0.26f, 0}, q.giro_testa = {-0.06f, 0.18f, 0}, q.bocca = true; mazza({-4.6f, 46.0f, 1.0f}, {0.42f, 0.62f, -0.66f}, {0, 0.7f, 0.7f}, {-1, 0.1f, 0.3f}); q.mano[1] = pugno(q.mano[0].f, {0, -4.6f, 0}, {1, 0.1f, 0.3f}, 0); q.giro_piede[1].x = 0.1f; }
        else if (n == "martello1") { larghe(1.2f); q.bacino = {0, 21.2f, 1.2f}, q.giro_torace = {0, 0.36f, 0}, q.giro_testa = {0, -0.20f, 0}, q.bocca = true; mazza({-2.6f, 35.0f, 16.0f}, {0.05f, 0.35f, 0.94f}, {0, -1, 0.35f}, {-1, -0.2f, 0}); q.mano[1] = pugno(q.mano[0].f, {0, -4.6f, 0}, {1, -0.2f, 0}, 0); }
        else if (n == "martello2") { larghe(1.4f); q.bacino = {0, 18.6f, -0.6f}, q.giro_bacino.y = 0.20f, q.giro_torace = {0, 0.60f, 0}, q.giro_testa = {0, -0.50f, 0}; mazza({-1.6f, 17.6f, 13.4f}, {0.02f, -0.80f, 0.60f}, {0, -0.60f, -0.80f}, {-1, 0, 0}); q.mano[1] = pugno(q.mano[0].f, {0, -4.6f, 0}, {1, 0, 0}, 0); }
        else { larghe(); q.bacino = {-0.6f, 21.6f, 0}, q.giro_torace = {0, 0.28f, -0.08f}, q.giro_testa = {0, 0.02f, 0.06f}, q.bocca = true; mazza({-9.6f, 20.4f, 9.0f}, {0.05f, -0.98f, 0.10f}, {0, 0.1f, 1}, {-1, 0, -0.4f}), tubo({12.6f, 20.6f, 4.0f}, 0.95f, -0.10f); }      // si appoggia alla mazza
    }
    return q;
}
#define CORPO gigante
#define POSA posa_capo
#define DIPINGI dipingi_capo
#define ELENCO POSE_CAPI
