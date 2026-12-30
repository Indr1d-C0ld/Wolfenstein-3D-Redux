// Lo includono soldati049.cpp (con VITA): pose, sedia, branda e cio' che i soldati hanno in mano.
enum Attrezzo { NULLA_, CUCCHIAIO, PENNA, SIGARETTA, TAZZA, CHIAVE_, CERINO, CARTA };

static T& metti(T& s, const S& q, Pezzo z = TERRA) { if (q.d < s.d) s.d = q.d, s.m = q.m, s.z = z; return s; }
static void sedia_mia(T& s) {                                                       // quella di oggetti044.cpp, girata come chi ci siede
    S q; q.p = {-s.p.z, s.p.y, s.p.x};
    for (float z : {-6.0f, 6.0f}) { q.u(q.cassa({6.6f, 15.5f, z}, {0.9f, 15.5f, 0.9f}), LEGNOY); q.u(q.cassa({-6.0f, 6.0f, z}, {0.85f, 6.0f, 0.85f}), LEGNOY); }
    q.u(q.cassa({0, 12.6f, 0}, {7.4f, 0.9f, 7.2f}, 0.5f), LEGNOX);
    for (float y : {19.5f, 24.0f, 28.5f}) q.u(q.cassa({6.6f, y, 0}, {0.5f, y > 28 ? 1.5f : 0.9f, 6.0f}, 0.3f), LEGNOZ);
    q.u(q.cassa({0, 5.0f, 6.0f}, {6.0f, 0.5f, 0.5f}), LEGNOX), q.u(q.cassa({0, 5.0f, -6.0f}, {6.0f, 0.5f, 0.5f}), LEGNOX);
    metti(s, q);
}
static T branda(const Ossa& k, int tipo, V p) {                                     // la branda di oggetti044.cpp, e lui sotto la coperta: si vedono la testa, una mano e l'elmo appeso
    T s; s.p = p; S q; q.p = p;
    for (float x : {-19.0f, 19.0f}) { for (float z : {-9.0f, 9.0f}) q.u(q.asta({x, 0.8f, z}, {x, x < 0 ? 21.0f : 16.0f, z}, 0.85f), FERRO), q.u(q.palla({x, x < 0 ? 21.6f : 16.6f, z}, 1.2f), FERRO); const float h = x < 0 ? 20.0f : 15.0f; q.u(q.asta({x, h, -9}, {x, h, 9}, 0.7f), FERRO); for (float z : {-4.5f, 0.0f, 4.5f}) q.u(q.asta({x, 9, z}, {x, h, z}, 0.45f), FERRO); }
    q.u(q.cassa({0, 9.4f, 0}, {19, 0.8f, 9.3f}), FERRO), q.u(q.cassa({0, 12.4f, 0}, {18.4f, 2.4f, 8.9f}, 1.5f) + 0.25f * rumore(p * 0.4f), CERAMICA);
    // la coperta sale sulle spalle, scende in vita e fa un angolo sulle ginocchia piegate
    const float r = k.q.respira;
    float coperta = q.cassa({4.6f, 12.8f, 0}, {13.9f, 2.9f, 9.6f}, 1.4f);
    coperta = fondi(coperta, q.uovo({-4.6f, 15.4f, 0.2f}, {5.6f, 4.3f + r, 7.2f}), 2.6f);
    coperta = fondi(coperta, q.asta({-1.0f, 15.0f, 0.3f}, {5.4f, 15.2f, 1.6f}, 3.9f + 0.4f * r, 3.7f), 2.6f);
    coperta = fondi(coperta, q.asta({5.4f, 15.6f, 1.6f}, {11.4f, 16.6f, -3.6f}, 3.3f, 2.5f), 2.2f);
    coperta = fondi(coperta, q.asta({11.4f, 16.0f, -3.6f}, {16.0f, 14.6f, 1.4f}, 2.4f, 2.2f), 2.0f);
    q.u((coperta + 0.7f * (rumore(p * 0.28f) - 0.3f) + 0.5f * (rumore({p.x * 0.55f, p.y * 0.4f, p.z * 0.16f}) - 0.5f)) * 0.80f, STOFFA);
    q.u((q.uovo({-14.0f, 15.6f, 0}, {4.2f, 2.0f, 7.4f}) + 0.3f * rumore(p * 0.5f)) * 0.95f, CERAMICA);
    // risvolto chiaro sotto il mento
    q.u(q.asta({-9.4f, 17.2f + 0.5f * r, -5.4f}, {-9.2f, 17.4f + 0.5f * r, 5.6f}, 1.55f, 1.55f) + 0.3f * rumore(p * 0.6f), CERAMICA);
    // gli stivali accanto alla branda
    for (float x : {2.0f, 6.4f}) { q.u(fondi(q.asta({x, 1.7f, 12.4f}, {x + 0.2f, 1.2f, 16.2f}, 1.45f, 1.25f), q.asta({x, 2.0f, 12.4f}, {x - 0.3f, 8.4f, 12.2f}, 1.55f, 1.95f), 0.8f), STIVALE); q.via(q.asta({x - 0.3f, 7.2f, 12.2f}, {x - 0.3f, 10.0f, 12.2f}, 1.35f)); }
    metti(s, q);
    if (const float d = q.palla(k.tes.o, 6.5f); d > 1.5f) s.lontano(d); else testa(s, k, tipo);
    copricapo(s, k, tipo);
    // la mano sulla coperta
    if (const float d = q.palla(k.f[MANO_].fuori({0, 1.8f, 0}), 4.2f); d > 1.0f) s.lontano(d);
    else { mano(s, k, 1); const V a = k.f[MANO_].fuori({0, -0.6f, 0}), b = k.f[MANO_].fuori({0, -5.6f, -1.4f}); s.u((q.asta(b, a, 1.95f, 1.45f) - 0.35f * pieghe({p.z, p.x, p.y}, 0.84f, 31)) * 0.8f, PANNO, AVAMBRACCIO_); }
    return s;
}
static T gente(const Ossa& k, int tipo, V p) {
    if (k.q.letto) return branda(k, tipo, p);
    T s = uomo(k, tipo, p);
    if (k.q.sedia) sedia_mia(s);
    if (!k.q.attrezzo) return s;
    const F& d = k.f[MANO]; const V h = d.dentro(p); S q; q.p = h;
    if (len(h) > 12.0f && len(k.f[MANO_].dentro(p)) > 12.0f) return s;
    switch (k.q.attrezzo) {
        case CUCCHIAIO: {                                                           // cucchiaio nella destra, gavetta nella sinistra
            q.u(q.asta({0, 1.2f, 0.9f}, {0, 4.6f, 1.5f}, 0.26f), ACCIAIO), q.u(q.uovo({0, 5.4f, 1.5f}, {0.75f, 1.0f, 0.38f}), ACCIAIO), metti(s, q, MANO);
            const V c = k.f[MANO_].fuori({0, 1.6f, 0}); S g; g.p = {p.x - c.x, p.y - c.y, p.z - c.z};
            g.u(g.tornio({{0, 0.4f}, {2.3f, 0.4f}, {3.0f, 1.4f}, {3.25f, 3.7f}, {2.75f, 3.7f}, {2.5f, 1.8f}, {0, 1.6f}}), FELDGRAU), g.u(g.cily({0, 2.6f, 0}, 0.35f, 2.6f, 0.1f) + 0.35f * rumore(p * 1.4f), CARNE), metti(s, g, MANO_);
            break; }
        case PENNA: { q.u(q.asta({0.4f, 2.6f, 0.4f}, {-0.6f, 3.4f, 3.4f}, 0.24f), NERO), q.u(q.asta({0.4f, 2.6f, 0.4f}, {0.75f, 2.3f, -0.4f}, 0.20f), ACCIAIO), metti(s, q, MANO); break; }
        case CARTA: { const V c = k.f[MANO_].fuori({0, 2.6f, 0.5f}); S g; g.p = {p.x - c.x + 1.5f, p.y - c.y, p.z - c.z - 1.0f}; g.u(g.cassa({0, 0.35f * std::sin(g.p.x * 0.8f), 0}, {3.6f, 0.16f, 2.7f}, 0.05f) * 0.8f, OSSO), metti(s, g, TERRA);
            q.u(q.asta({0.4f, 2.6f, 0.4f}, {-0.6f, 3.4f, 3.4f}, 0.24f), NERO), metti(s, q, MANO); break; }
        case SIGARETTA: { q.u(q.asta({0.1f, 3.2f, 0.5f}, {0.1f, 4.4f, 3.0f}, 0.38f), CERAMICA), q.u(q.palla({0.1f, 4.6f, 3.4f}, 0.52f), BRACE), metti(s, q, MANO); break; }
        case TAZZA: { const V c = d.fuori({0, 2.0f, 1.9f}); S g; g.p = {p.x - c.x, p.y - c.y, p.z - c.z}; g.u(std::max(g.cily({0, 0, 0}, 1.6f, 1.55f, 0.25f), -g.cily({0, 0.9f, 0}, 1.4f, 1.15f, 0.1f)), ACCIAIO), metti(s, g, MANO); break; }
        case CHIAVE_: { q.u(q.asta({0, -1.6f, 0.4f}, {0, 5.6f, 0.4f}, 0.42f), ACCIAIO), q.u(std::max(q.anelloz({0, 7.0f, 0.4f}, 1.25f, 0.55f), h.y - 7.5f), ACCIAIO), metti(s, q, MANO); break; }
        case CERINO: { q.u(q.asta({0, 2.8f, 0.6f}, {0, 5.4f, 1.0f}, 0.20f), LEGNOY), q.u(q.uovo({0, 6.2f, 1.1f}, {0.5f, 0.95f, 0.5f}), BRACE), metti(s, q, MANO); break; }
        default: break;
    }
    return s;
}

constexpr Voce ELENCO_VITA[] = {{"panca0", 7, 8}, {"panca1", 7, 8}, {"siede0", 7, 8}, {"siede1", 7, 8}, {"mangia0", 7, 8}, {"mangia1", 7, 8}, {"scrive0", 7, 8}, {"scrive1", 7, 8}, {"rancio0", 7, 8}, {"rancio1", 7, 8}, {"carte0", 7, 8}, {"carte1", 7, 8},
    {"beve", 7, 8}, {"scalda0", 7, 8}, {"scalda1", 7, 8}, {"fuma0", 7, 8}, {"fuma1", 7, 8}, {"parla0", 7, 8}, {"parla1", 7, 8}, {"parla2", 7, 8}, {"lava0", 7, 8}, {"lava1", 7, 8}, {"ripara0", 7, 8}, {"ripara1", 7, 8}, {"accende", 7, 8}, {"saluta", 7, 8}, {"alza", 7, 8},
    {"letto0", 7, 16}, {"letto1", 7, 16}};
static Mano tiene(std::size_t i, V o, V dita, V palmo, V polo, Forma forma = APERTA) {      // una mano dove serve: dove vanno le dita, dove guarda il palmo
    Mano m = pende(i, o, 0, polo); m.f.y = norm(dita), m.f.z = norm(palmo - m.f.y * dot(palmo, m.f.y)), m.f.x = cross(m.f.y, m.f.z), m.forma = forma; return m;
}
static Posa posa_vita(const char* nome, int tipo) {
    Posa q = posa("fermo", tipo); const std::string n = nome; const int k = n.back() >= '0' && n.back() <= '9' ? n.back() - '0' : 0;
    q.arma = 0, q.giro_torace = {0, 0.03f, 0}, q.giro_testa = {0, 0, 0};
    for (std::size_t i = 0; i < 2; ++i) q.mano[i] = pende(i, {i ? 8.9f : -8.9f, 20.3f, 0.6f}, 0.05f, {i ? 0.12f : -0.12f, 0, -1});
    const bool ss = tipo == 1; auto a_tracolla = [&] { if (ss) q.arma = 2, q.ferro = verso({7.2f, q.bacino.y + 5.6f, -3.6f}, 0.15f, 1.30f); };
    auto seduto = [&](float alto, float avanti) {                                   // alto: dove finisce il bacino; i piedi davanti, non proprio pari
        q.bacino = {0, alto, avanti}, q.giro_bacino = {0, -0.05f, 0}, q.piede = {{{-3.9f, 0, avanti + 11.4f}, {4.1f, 0, avanti + 13.2f}}}, q.giro_piede = {{{-0.26f, 0, 0}, {0.30f, -0.05f, 0}}}, q.polo = {{{-0.30f, 0.6f, 1}, {0.34f, 0.6f, 1}}};
    };
    auto coscia = [&](std::size_t i, float dove) { const float x = i ? 1.0f : -1.0f; return tiene(i, {x * 5.0f, q.bacino.y + 3.0f, q.bacino.z + dove}, {-0.25f * x, -0.42f, 1}, {0, -1, -0.3f}, {x, -0.2f, -0.8f}); };
    if (n.starts_with("panca")) {
        seduto(17.4f, 0.4f), q.mano[0] = coscia(0, 7.2f), q.mano[1] = coscia(1, 6.4f);
        if (k == 0) q.giro_torace = {0, 0.10f, 0}, q.giro_testa = {0.18f, 0.02f, 0}; else q.giro_torace = {0.05f, 0.20f, 0.03f}, q.giro_testa = {0.10f, 0.52f, 0.06f}, q.occhi = false;       // la testa gli cade
    } else if (n.starts_with("siede")) {                                            // appoggiato allo schienale, le braccia conserte
        seduto(17.2f, -0.8f), q.sedia = true, q.giro_torace = {k ? 0.10f : 0.0f, -0.06f, 0}, q.giro_testa = k ? V{-0.35f, 0.02f, 0} : V{0.06f, 0.16f, 0};
        q.mano[0] = tiene(0, {3.4f, 26.8f, 5.6f}, {1, 0.12f, -0.15f}, {0, -0.2f, -1}, {-1, -0.5f, 0.2f}), q.mano[1] = tiene(1, {-3.0f, 28.2f, 6.6f}, {-1, 0.10f, -0.15f}, {0, -0.2f, -1}, {1, -0.5f, 0.2f});
    } else if (n.starts_with("mangia") || n.starts_with("rancio")) {
        const bool su = n[0] == 'r'; const float y = su ? 23.6f : 17.2f, z = su ? 0.0f : -0.2f;
        if (su) q.piede = {{{-4.4f, 0, -1.0f}, {4.4f, 0, 1.4f}}}, a_tracolla(); else seduto(y, z), q.sedia = true;
        q.attrezzo = CUCCHIAIO, q.giro_torace = {0, su ? 0.10f : 0.20f, 0}, q.giro_testa = {0, k ? 0.16f : 0.42f, 0};
        q.mano[1] = tiene(1, {2.2f, y + 9.0f, z + 9.6f}, {-0.6f, -0.05f, 0.8f}, {0, 1, 0.1f}, {1, -0.8f, 0});
        q.mano[0] = k ? tiene(0, {-4.6f, y + 13.9f, z + 9.4f}, {0.72f, 0.52f, -0.30f}, {0.3f, 0.2f, 0.9f}, {-1, -0.6f, 0.1f}) : tiene(0, {-2.6f, y + 12.4f, z + 10.4f}, {0.70f, -0.62f, 0.05f}, {0.3f, 0.3f, -1}, {-1, -0.4f, 0});
    } else if (n.starts_with("scrive")) {
        seduto(17.2f, 0.4f), q.sedia = true, q.attrezzo = CARTA; const float d = k ? 1.8f : 0.0f;
        q.giro_torace = {0.06f, 0.32f, 0.04f}, q.giro_testa = {0.10f - 0.10f * static_cast<float>(k), 0.42f, 0.05f};
        q.mano[0] = tiene(0, {-4.2f + d, 27.2f, 11.4f}, {0.45f, -0.30f, 1}, {0.4f, -1, 0}, {-1, -0.3f, 0}), q.mano[1] = tiene(1, {5.4f, 26.4f, 10.4f}, {-0.75f, -0.05f, 0.8f}, {0, -1, 0}, {1, -0.3f, 0});
    } else if (n.starts_with("carte")) {                                            // chino sulla tavola: una mano ci si appoggia, l'altra segna un punto
        q.bacino = {0, 22.8f, -3.2f}, q.piede = {{{-4.6f, 0, -4.4f}, {4.4f, 0, 0.8f}}}, q.giro_bacino = {0, 0.20f, 0}, q.giro_torace = {k ? 0.10f : -0.06f, 0.36f, 0}, q.giro_testa = {k ? -0.20f : 0.12f, k ? 0.02f : 0.18f, 0}, a_tracolla();
        q.mano[1] = tiene(1, {6.2f, 27.6f, 10.6f}, {-0.1f, -0.25f, 1}, {0, -1, -0.2f}, {1, 0, -0.4f}, TESA);
        q.mano[0] = k ? tiene(0, {-4.4f, 28.4f, 13.2f}, {0.35f, -0.25f, 1}, {0, -1, 0}, {-1, 0, -0.2f}) : tiene(0, {-5.6f, 27.4f, 9.6f}, {0.15f, -0.25f, 1}, {0, -1, 0}, {-1, 0, -0.3f});
    } else if (n == "beve") {
        a_tracolla(), q.attrezzo = TAZZA, q.giro_torace = {0, -0.10f, 0}, q.giro_testa = {0, -0.26f, 0};
        q.mano[0] = tiene(0, {-3.6f, 38.4f, 6.4f}, {0.75f, 0.35f, 0.35f}, {0.5f, -0.1f, 0.4f}, {-1, -0.3f, 0});
    } else if (n.starts_with("scalda")) {                                           // le palme al fuoco, poi se le strofina
        a_tracolla(), q.giro_torace = {0, 0.14f, 0}, q.giro_testa = {0, 0.22f, 0}, q.bacino = {0, 23.2f, -0.6f}, q.piede = {{{-4.6f, 0, 0.0f}, {4.6f, 0, 0.8f}}};
        for (std::size_t i = 0; i < 2; ++i) { const float x = i ? 1.0f : -1.0f;
            q.mano[i] = k ? tiene(i, {x * 1.3f, 29.4f + 0.8f * x, 9.6f}, {-0.35f * x, 0.55f, 0.75f}, {-x, 0, 0}, {x, -0.7f, 0}) : tiene(i, {x * 5.4f, 28.4f, 12.0f}, {0.12f * x, 0.75f, 0.65f}, {0, -0.65f, 0.75f}, {x, -0.8f, -0.2f}, TESA); }
    } else if (n.starts_with("fuma")) {                                             // la schiena al muro, un piede contro
        a_tracolla(), q.bacino = {0, 22.6f, 1.6f}, q.giro_bacino = {0, -0.12f, 0}, q.attrezzo = SIGARETTA;
        q.piede = {{{-3.4f, 0, 5.4f}, {3.8f, 7.6f, -4.4f}}}, q.giro_piede = {{{-0.20f, 0, 0}, {0.15f, 0.95f, 0}}};
        q.mano[1] = tiene(1, {5.8f, 24.6f, 4.8f}, {-0.6f, -0.7f, 0.1f}, {0, 0.1f, -1}, {1, 0, -0.6f});
        if (k) q.mano[0] = tiene(0, {-2.2f, 38.2f, 7.6f}, {0.60f, 0.62f, -0.10f}, {0.35f, 0.1f, 0.9f}, {-1, -0.5f, 0.1f}), q.giro_testa = {0.05f, 0.02f, 0}; else q.mano[0] = tiene(0, {-7.6f, 24.8f, 7.4f}, {0.15f, -0.35f, 1}, {0.4f, -0.7f, 0.2f}, {-1, 0, -0.7f}), q.giro_testa = {0.42f, -0.10f, 0};
    } else if (n.starts_with("parla")) {
        a_tracolla(), q.bacino = {0.9f, 23.3f, 0}, q.giro_bacino = {0, 0, -0.05f}, q.piede = {{{-4.6f, 0, 1.8f}, {3.6f, 0, -0.4f}}}, q.giro_piede = {{{-0.35f, 0, 0}, {0.20f, 0, 0}}};
        if (k == 0) q.giro_testa = {0.06f, 0.05f, 0}, q.mano[1] = tiene(1, {4.4f, 25.6f, 5.4f}, {-0.8f, -0.5f, 0.2f}, {0, 0, -1}, {1, 0.1f, -0.6f}), q.mano[0] = tiene(0, {-4.4f, 25.0f, 5.4f}, {0.8f, -0.5f, 0.2f}, {0, 0, -1}, {-1, 0.1f, -0.6f});       // i pollici nel cinturone, ascolta
        if (k == 1) q.giro_testa = {-0.06f, -0.04f, 0.05f}, q.bocca = true, q.giro_torace = {0.12f, 0.04f, 0}, q.mano[0] = tiene(0, {-7.0f, 31.0f, 10.6f}, {-0.25f, 0.45f, 1}, {0.2f, 1, -0.3f}, {-1, -0.8f, -0.3f}, TESA);       // la mano aperta
        if (k == 2) q.giro_testa = {0.10f, 0.10f, -0.04f}, q.bocca = true, q.giro_torace = {-0.14f, 0.10f, 0}, q.mano[0] = tiene(0, {-4.6f, 33.4f, 10.0f}, {0.30f, 0.85f, 0.55f}, {0.6f, -0.2f, 0.6f}, {-1, -0.8f, 0}), q.mano[1] = tiene(1, {6.6f, 27.6f, 8.8f}, {-0.3f, 0.1f, 1}, {0, 1, 0}, {1, -0.6f, -0.4f}, TESA);
    } else if (n.starts_with("lava")) {                                             // chino sul lavabo; poi l'acqua in faccia
        a_tracolla(), q.bacino = {0, 22.4f, -4.4f}, q.piede = {{{-4.6f, 0, -2.4f}, {4.6f, 0, -1.4f}}}, q.giro_bacino = {0, 0.30f, 0}, q.giro_torace = {0, k ? 0.42f : 0.52f, 0}, q.giro_testa = {0, k ? 0.30f : 0.12f, 0}, q.occhi = k == 0;
        for (std::size_t i = 0; i < 2; ++i) { const float x = i ? 1.0f : -1.0f; q.mano[i] = k ? tiene(i, {x * 2.7f, 32.0f, 10.8f}, {-0.35f * x, 0.75f, -0.10f}, {-0.2f * x, 0, -1}, {x, -0.9f, 0}) : tiene(i, {x * 2.8f, 25.6f, 11.4f}, {-0.30f * x, -0.35f, 0.9f}, {-0.6f * x, 0.8f, 0}, {x, -0.2f, -0.5f}); }
    } else if (n.starts_with("ripara")) {                                           // un ginocchio a terra e la chiave inglese
        q.bacino = {0, 13.6f, -2.6f}, q.piede = {{{-4.4f, 1.8f, -11.4f}, {4.6f, 0, 6.2f}}}, q.giro_piede = {{{-0.1f, 1.10f, 0}, {0.2f, 0, 0}}}, q.polo = {{{-0.2f, -0.4f, 1}, {0.3f, 0.7f, 1}}};
        q.giro_torace = {k ? 0.22f : -0.05f, 0.30f, 0}, q.giro_testa = {k ? -0.14f : 0.06f, 0.06f, 0}, q.attrezzo = CHIAVE_, a_tracolla();
        q.mano[1] = tiene(1, {4.2f, 19.6f, 10.8f}, {-0.35f, 0.1f, 1}, {-0.6f, -0.7f, 0}, {1, -0.4f, 0});
        F f; f.y = norm(k ? V{0.75f, 0.62f, 0.55f} : V{0.35f, -0.15f, 1}), f.z = norm(cross(V{1, 0, 0}, f.y)), f.x = cross(f.y, f.z), f.o = k ? V{-5.6f, 23.4f, 8.8f} : V{-4.2f, 18.2f, 9.6f};
        q.mano[0].f = f, q.mano[0].forma = PUGNO, q.mano[0].gomito = {-1, -0.2f, -0.4f};
    } else if (n == "accende") {
        a_tracolla(), q.attrezzo = CERINO, q.giro_torace = {0.10f, -0.06f, 0}, q.giro_testa = {-0.05f, -0.10f, 0};
        q.mano[0] = tiene(0, {-2.4f, 38.4f, 11.6f}, {0.15f, 0.55f, 0.75f}, {0.6f, 0.2f, -0.3f}, {-1, -0.8f, 0}), q.mano[1] = tiene(1, {3.2f, 37.4f, 11.0f}, {-0.45f, 0.75f, 0.3f}, {-0.8f, -0.2f, 0.1f}, {1, -0.8f, 0});
    } else if (n == "saluta") {                                                     // la mano alla visiera, i tacchi uniti
        a_tracolla(), q.bacino.y = 23.95f, q.piede = {{{-1.9f, 0, 0.2f}, {1.9f, 0, 0.2f}}}, q.giro_piede = {{{-0.45f, 0, 0}, {0.45f, 0, 0}}}, q.giro_torace = {0, -0.05f, 0};
        q.mano[0] = tiene(0, {-7.6f, 41.6f, 4.0f}, {0.82f, 0.36f, 0.10f}, {0.25f, -0.75f, 0.45f}, {-1, -0.12f, 0.12f}), q.mano[1] = pende(1, {8.0f, 20.0f, 0.2f}, 0.0f, {0.4f, 0, -1});
    } else if (n == "alza") {                                                       // si tira su in fretta, le mani sulle ginocchia
        q.bacino = {0, 19.4f, -2.6f}, q.giro_bacino = {0, 0.30f, 0}, q.piede = {{{-4.6f, 0, 2.8f}, {4.8f, 0, 5.4f}}}, q.giro_torace = {0.10f, 0.36f, 0.04f}, q.giro_testa = {-0.05f, -0.42f, 0}, a_tracolla();
        q.mano[0] = tiene(0, {-6.4f, 17.4f, 8.6f}, {0.2f, -0.6f, 0.7f}, {0.2f, -0.8f, -0.6f}, {-1, 0.2f, -0.5f}), q.mano[1] = tiene(1, {11.4f, 24.6f, 3.6f}, {0.8f, -0.5f, 0.3f}, {0, -1, 0}, {1, 0.1f, -0.6f}, TESA);
    } else {                                                                        // nella branda, girato di tre quarti; il copricapo e' appeso alla testiera
        q.letto = true, q.chino = 0.16f, q.occhi = false, q.respira = static_cast<float>(k), q.copricapo = false;
        q.radice.y = {-1, 0, 0}, q.radice.z = {0, 1, 0}, q.radice.x = {0, 0, -1}, q.radice.o = {30.4f, 18.6f + 0.15f * static_cast<float>(k), -0.6f};
        q.bacino = {0, 23.4f, 0}, q.giro_torace = {0, 0, 0}, q.giro_testa = {-0.62f, 0.10f, 0.05f};
        q.volato = tipo == 0 ? verso({-20.9f, 19.0f, 9.6f}, -PI / 2 + 0.35f, 0.55f) : verso({-20.6f, 18.6f, 9.4f}, -PI / 2 + 0.35f, 0.75f);
        // in coordinate del corpo sdraiato: la sinistra sulla pancia, sopra la coperta
        q.mano[1] = tiene(1, {-1.6f, 33.4f, 0.7f + 0.9f * static_cast<float>(k)}, {-0.9f, -0.35f, 0.05f}, {0, 0, -1}, {1, -0.3f, 0.2f});
    }
    return q;
}
#define CORPO gente
#define POSA posa_vita
#define DIPINGI dipingi
#define ELENCO ELENCO_VITA
static V bocca_di(const Ossa&, int, V o) { return o; }
