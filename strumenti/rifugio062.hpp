// Gli arredi del Mulino e i suoi sei abitanti. Numeri da 560: vedi NOMI in rifugio062.py. Davanti e' +z; una cella sono cinquantasei unita'.
// Di ogni persona cambiano corporatura, posa, capelli, vestito e attrezzo; le tinte dei panni le sceglie rifugio062.py.
#pragma once
static void aggiungi(S& s, const S& q) { if (q.d < s.d) s.d = q.d, s.m = q.m; }
static V riversa(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), y = p.y - c.y, z = p.z - c.z; return {p.x, c.y + y * k - z * s, c.z + y * s + z * k}; }

// --- arredi
static void bersaglio(S& s) {                                                       // dieci anelli larghi quanto quelli che contano i punti, su un cavalletto
    const V c{0, 39.2f, 0}; const float r = std::hypot(s.p.x, s.p.y - c.y), passo = 1.456f; const int k = static_cast<int>(r / passo);
    s.u(s.cilz(c, 1.1f, 14.7f, 0.2f), k < 2 ? ROSSO : k / 2 % 2 ? OSSO : NERO);
    s.u(std::max(s.cilz(c + V{0, 0, -1.4f}, 1.2f, 15.6f, 0.3f), 14.4f - r), PAGLIA);
    for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 11.5f, 0.4f, 1.5f}, {x * 5.0f, 56.0f, -2.8f}, 1.05f), LEGNOY);
    s.u(s.asta({0, 0.4f, -14.0f}, {0, 54.0f, -3.4f}, 1.0f), LEGNOY), s.u(s.cassa({0, 21.8f, -1.6f}, {11.0f, 1.1f, 1.2f}, 0.3f), LEGNOX), s.u(s.cassa({0, 9.0f, 0.2f}, {10.6f, 0.9f, 0.8f}, 0.3f), LEGNOX);
    for (float x : {-9.0f, 9.0f}) s.u(s.palla({x, 21.8f, -0.3f}, 0.55f), FERRO);
}
static void zampe(S& s, float x, float z, float alto, float r = 1.5f) { for (float a : {-x, x}) for (float b : {-z, z}) s.u(s.cassa({a, alto * 0.5f, b}, {r, alto * 0.5f, r}, 0.3f), LEGNOY); }
static void banco_arm(S& s) {                                                       // piano spesso, morsa, attrezzi appesi, un'arma smontata a meta'
    s.u(s.cassa({0, 25.0f, 0}, {25.0f, 1.6f, 11.0f}, 0.4f), LEGNOX), zampe(s, 22.0f, 8.5f, 23.5f, 1.8f), s.u(s.cassa({0, 7.0f, 0}, {22.0f, 0.8f, 8.6f}, 0.3f), SCUROX);
    s.u(s.cassa({0, 20.6f, 9.6f}, {19.0f, 2.4f, 0.6f}, 0.2f), SCUROX); for (float x : {-9.5f, 9.5f}) s.u(s.cassa({x, 20.6f, 10.3f}, {8.4f, 1.9f, 0.4f}, 0.2f), LEGNOX), s.u(s.palla({x, 20.6f, 11.2f}, 0.75f), OTTONE);
    s.u(s.cassa({0, 42.0f, -10.2f}, {24.0f, 13.0f, 0.8f}, 0.3f), SCUROX); for (float x : {-23.2f, 23.2f}) s.u(s.cassa({x, 40.0f, -9.8f}, {1.1f, 15.4f, 1.1f}, 0.3f), LEGNOY);
    // la rastrelliera degli attrezzi: martello, lime, chiavi, sega
    s.u(s.asta({-19, 34, -8.6f}, {-19, 47, -8.6f}, 0.7f), LEGNOY), s.u(s.cassa({-19, 48.0f, -8.4f}, {3.2f, 1.4f, 1.2f}, 0.3f), FERRO);
    for (int i = 0; i < 3; ++i) { const float x = -12.5f + 3.6f * static_cast<float>(i), l = 5.4f - 1.1f * static_cast<float>(i); s.u(s.asta({x, 49.0f, -8.8f}, {x, 45.4f, -8.8f}, 0.85f), i % 2 ? ROSSO : LEGNOY), s.u(s.asta({x, 45.4f, -8.8f}, {x, 45.4f - 2 * l, -8.8f}, 0.42f, 0.28f), ACCIAIO); }
    for (float x : {1.5f, 6.0f}) { s.u(s.asta({x, 37.0f, -8.8f}, {x, 46.0f, -8.8f}, 0.6f), ACCIAIO), s.u(std::max(s.cilz({x, 47.6f, -8.8f}, 0.5f, 2.0f, 0.1f), -s.cassa({x, 49.0f, -8.8f}, {0.8f, 1.5f, 2.0f}, 0.1f)), ACCIAIO); }
    s.u(std::max(s.cassa({15.5f, 42.5f, -8.9f}, {6.0f, 2.6f, 0.2f}, 0.05f), -(s.p.y - 39.6f - 0.18f * (s.p.x - 9.5f))) * 0.9f, ACCIAIO), s.u(s.anelloz({20.6f, 46.0f, -8.8f}, 1.9f, 0.7f), LEGNOY);
    // la morsa
    s.u(s.cassa({-15.0f, 28.2f, 6.0f}, {2.6f, 1.6f, 3.4f}, 0.4f), VERDE); for (float z : {4.6f, 9.2f}) s.u(s.cassa({-15.0f, 31.0f, z}, {3.6f, 2.0f, 0.9f}, 0.3f), VERDE), s.u(s.cassa({-15.0f, 32.6f, z + (z < 6 ? 0.8f : -0.8f)}, {3.4f, 0.7f, 0.3f}, 0.1f), ACCIAIO);
    s.u(s.cilz({-15.0f, 29.4f, 11.4f}, 2.2f, 0.7f, 0.2f), ACCIAIO), s.u(s.asta({-18.0f, 29.0f, 13.2f}, {-12.0f, 29.8f, 13.2f}, 0.42f), ACCIAIO);
    // la canna, il calcio e la scatola delle viti; la lampada a braccio
    s.u(s.asta({-6.0f, 27.4f, 3.0f}, {11.0f, 27.4f, 5.6f}, 0.75f, 0.6f), FERRO), s.u(s.asta({2.0f, 27.7f, -2.6f}, {9.5f, 28.1f, -3.8f}, 1.0f, 1.7f), LEGNOX), s.u(s.asta({9.5f, 28.1f, -3.8f}, {15.0f, 28.4f, -2.8f}, 1.7f, 2.1f), LEGNOX);
    s.u(s.cassa({18.4f, 27.8f, 6.0f}, {3.2f, 1.3f, 2.4f}, 0.2f), ELMO), s.u(s.cily({-5.5f, 28.4f, -3.0f}, 1.9f, 1.3f, 0.3f), OTTONE), s.u(s.asta({-5.5f, 30.2f, -3.0f}, {-3.6f, 32.4f, -2.4f}, 0.32f, 0.18f), OTTONE);
    s.u(s.cily({20.0f, 27.0f, -5.5f}, 0.5f, 2.6f, 0.2f), FERRO), s.u(s.asta({20.0f, 27.0f, -5.5f}, {21.5f, 37.0f, -5.0f}, 0.5f), FERRO), s.u(s.asta({21.5f, 37.0f, -5.0f}, {15.0f, 40.5f, 0.5f}, 0.5f), FERRO);
    s.u(std::max(s.tornio({{0.9f, 41.8f}, {1.3f, 41.8f}, {4.4f, 37.4f}, {4.0f, 37.0f}, {0.9f, 41.0f}}, {14.0f, 0, 1.2f}), -9.0f), VERDE), s.u(s.palla({14.0f, 38.4f, 1.2f}, 1.5f), LUCE);
}
static void scaffale(S& s) {                                                        // tre ripiani foderati di panno: su ognuno ci sta un'arma lunga
    for (float x : {-25.0f, 25.0f}) for (float z : {-5.6f, 5.6f}) s.u(s.cassa({x, 24.5f, z}, {1.2f, 24.5f, 1.2f}, 0.3f), LEGNOY);
    for (float y : {7.6f, 22.1f, 36.7f}) { s.u(s.cassa({0, y, 0}, {24.6f, 0.9f, 6.6f}, 0.3f), LEGNOX), s.u(s.cassa({0, y + 0.95f, 0}, {23.4f, 0.22f, 5.8f}, 0.1f), STOFFA); }
    s.u(s.cassa({0, 48.6f, 0}, {27.4f, 1.0f, 7.6f}, 0.4f), LEGNOX), s.u(s.cassa({0, 27.0f, -6.3f}, {24.4f, 21.0f, 0.4f}, 0.1f), SCUROX);
    for (float x : {-16.0f, -8.0f, 0.0f, 8.0f, 16.0f}) s.u(s.cassa({x, 27.0f, -5.8f}, {0.3f, 20.6f, 0.2f}, 0.05f), LEGNOY);
    for (float x : {-25.0f, 25.0f}) for (float y : {8.0f, 22.5f, 37.0f}) s.u(s.cassa({x, y, 6.9f}, {0.9f, 1.5f, 0.35f}, 0.1f), OTTONE);
}
static void carte(S& s) {                                                           // la mappa distesa sul tavolo, fermata dai pesi; lume, matita, bandierine
    s.u(s.cassa({0, 24.8f, 0}, {23.0f, 1.2f, 15.0f}, 0.4f), LEGNOX), s.u(s.cassa({0, 21.8f, 0}, {20.5f, 1.8f, 12.6f}, 0.3f), SCUROX), zampe(s, 20.0f, 12.0f, 23.0f);
    const float onda = 0.25f * std::sin(s.p.x * 0.33f + 0.5f); s.u(s.cassa({-1.0f, 26.35f + onda, 1.0f}, {18.0f, 0.22f, 11.5f}, 0.05f) * 0.85f, OSSO);
    for (float x : {-19.4f, 17.4f}) s.u(s.cilz({x, 27.0f, 1.0f}, 11.6f, 0.9f, 0.1f), OSSO);                                          // i bordi che si arrotolano
    auto linea = [&](V a, V b, Mat m, float r = 0.28f) { s.u(s.asta(a, b, r), m); };
    linea({-15, 26.7f, -6}, {-7, 26.7f, -2}, BLU, 0.5f), linea({-7, 26.7f, -2}, {-2, 26.7f, 5}, BLU, 0.5f), linea({-2, 26.7f, 5}, {7, 26.7f, 11}, BLU, 0.5f);      // il fiume
    linea({-12, 26.7f, 8}, {-3, 26.7f, 0}, NERO), linea({-3, 26.7f, 0}, {5, 26.7f, 1}, NERO), linea({5, 26.7f, 1}, {12, 26.7f, -7}, NERO);
    for (int i = 0; i < 5; ++i) { const V c{std::array<float, 5>{-12, -3, 5, 12, 9}[static_cast<std::size_t>(i)], 26.6f, std::array<float, 5>{8, 0, 1, -7, 6}[static_cast<std::size_t>(i)]}; s.u(s.asta(c, c + V{0, 5.2f, 0}, 0.24f), ACCIAIO), s.u(std::max(s.cassa(c + V{1.7f, 4.4f, 0}, {1.7f, 1.1f, 0.2f}, 0.05f), -9.0f), i == 3 ? OTTONE : ROSSO); }
    s.u(s.cassa({-14.5f, 27.6f, -8.6f}, {2.6f, 1.0f, 2.0f}, 0.3f), FERRO), s.u(s.asta({2, 27.0f, 9.4f}, {11, 27.0f, 11.6f}, 0.42f, 0.36f), ROSSO);
    s.u(s.tornio({{0, 26}, {3.6f, 26}, {3.4f, 27.4f}, {1.3f, 28.2f}, {1.0f, 31.0f}, {2.9f, 32.4f}, {2.9f, 34.6f}, {1.4f, 35.6f}, {0, 35.6f}}, {17.5f, 0, -9.0f}), OTTONE), s.u(s.uovo({17.5f, 38.8f, -9.0f}, {2.3f, 3.6f, 2.3f}), LUCE), s.u(s.cily({17.5f, 42.8f, -9.0f}, 0.8f, 1.2f, 0.2f), OTTONE);
}
static void progetti(S& s) {                                                        // il tavolo da disegno: la pianta del Mulino, la riga e un secchio di calce ai piedi
    S q; q.p = riversa(s.p, {0, 31.0f, 0}, 0.42f);
    q.u(q.cassa({0, 31.0f, 0}, {19.0f, 14.0f, 0.9f}, 0.3f), LEGNOX), q.u(q.cassa({0, 31.4f, 1.0f}, {16.6f, 11.6f, 0.15f}, 0.05f), BLU), q.u(q.cassa({0, 16.8f, 1.6f}, {19.0f, 0.8f, 1.6f}, 0.2f), SCUROX);
    auto muro = [&](float x0, float y0, float x1, float y1) { q.u(q.asta({x0, y0, 1.15f}, {x1, y1, 1.15f}, 0.34f), OSSO); };
    muro(-12, 24, 12, 24), muro(-12, 39, 12, 39), muro(-12, 24, -12, 39), muro(12, 24, 12, 39), muro(-4, 24, -4, 33), muro(-4, 33, 12, 33), muro(4, 33, 4, 39), muro(-12, 30, -8, 30); q.u(q.anelloz({-8.0f, 35.2f, 1.15f}, 2.2f, 0.3f), OSSO);
    q.u(q.cassa({0, 27.4f, 1.6f}, {17.6f, 0.7f, 0.3f}, 0.1f), PAGLIA), aggiungi(s, q);
    for (float x : {-13.0f, 13.0f}) s.u(s.asta({x, 0.6f, 7.0f}, {x, 35.0f, -5.0f}, 1.1f), LEGNOY), s.u(s.asta({x, 0.6f, -11.0f}, {x, 27.0f, 0.0f}, 1.1f), LEGNOY);
    s.u(s.cassa({0, 10.0f, 3.4f}, {13.0f, 0.9f, 0.9f}, 0.3f), LEGNOX);
    s.u(std::max(s.tornio({{0, 0}, {3.4f, 0}, {4.4f, 8.0f}, {3.9f, 8.0f}, {3.1f, 0.9f}, {0, 0.9f}}, {20.0f, 0, 6.0f}), -9.0f), ACCIAIO), s.u(s.cily({20.0f, 6.2f, 6.0f}, 0.4f, 3.7f, 0.1f), CERAMICA), s.u(s.asta({20.5f, 6.0f, 6.0f}, {23.4f, 13.0f, 4.4f}, 0.5f), LEGNOY);
}
static void macina(S& s) {                                                          // le due mole, la tramoggia e l'albero che sale alle pale
    s.u(s.cily({0, 4.0f, 0}, 4.0f, 21.0f, 0.5f), LEGNOY), s.u(std::max(s.cily({0, 4.0f, 0}, 1.0f, 21.5f, 0.2f), -9.0f), FERRO);
    s.u(s.cily({0, 11.4f, 0}, 3.4f, 18.6f, 0.7f), PIETRA);
    { const float a = s.ang(), r = s.rho(), u = std::remainder(a + 0.02f * r, PI / 7) * r; float mola = s.cily({0, 19.2f, 0}, 3.8f, 17.8f, 0.9f); mola = std::max(mola, -std::max(std::abs(u) - 0.45f, 22.3f - s.p.y)); s.u(mola * 0.85f, PIETRA); }      // i solchi
    s.u(s.anello({0, 19.2f, 0}, 17.9f, 0.65f), FERRO);
    s.u(s.cily({0, 40.0f, 0}, 21.0f, 1.9f, 0.3f), LEGNOY); for (float y : {27.0f, 55.0f}) s.u(s.cily({0, y, 0}, 0.8f, 2.4f, 0.2f), FERRO);
    { S q; q.p = s.p - V{0, 34.0f, 0}; const float h = std::max(std::abs(q.p.x), std::abs(q.p.z)), g = std::abs(h - 6.5f - 0.75f * (q.p.y + 4.0f)) * 0.75f - 0.55f; s.u(std::max(std::max(g, std::abs(q.p.y) - 6.0f), -9.0f) * 0.8f, LEGNOX), s.u(std::max(h - 9.6f, std::abs(q.p.y - 2.4f) - 0.5f + 0.25f * rumore(q.p * 0.8f)) * 0.8f, PAGLIA); }
    for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 15.5f, 8.0f, 0}, {x * 12.5f, 39.0f, 0}, 1.1f), LEGNOY);
    { S q; q.p = s.p; s.u(q.asta({13.0f, 24.2f, 9.0f}, {25.0f, 27.0f, 17.0f}, 1.1f), LEGNOX); }                                             // la stanga per girarla a mano
    s.u(fondi(s.uovo({-20.0f, 5.0f, 17.0f}, {5.0f, 5.6f, 4.2f}), s.uovo({-20.0f, 10.8f, 17.0f}, {2.0f, 1.8f, 1.8f}), 2.0f) + 0.2f * rumore(s.p * 0.7f), TELA), s.u(s.anello({-20.0f, 9.7f, 17.0f}, 1.6f, 0.4f), PAGLIA);      // un sacco di farina
}
static void mensola(S& s) {                                                         // il banco dei trofei: panno rosso, targhette, zampe tornite
    s.u(s.cassa({0, 23.6f, 0}, {25.0f, 1.3f, 8.6f}, 0.4f), LEGNOX), s.u(s.cassa({0, 25.05f, 0}, {23.6f, 0.25f, 7.6f}, 0.1f), STOFFA), s.u(s.cassa({0, 20.4f, 0}, {23.0f, 2.0f, 7.2f}, 0.3f), SCUROX);
    for (float x : {-22.0f, 22.0f}) for (float z : {-6.0f, 6.0f}) s.u(s.tornio({{0, 0}, {1.5f, 0}, {1.1f, 2.0f}, {1.9f, 5.0f}, {1.0f, 8.0f}, {1.8f, 14.0f}, {1.4f, 18.4f}, {0, 18.4f}}, {x, 0, z}), LEGNOY);
    for (float x : {-15.0f, 0.0f, 15.0f}) s.u(s.cassa({x, 20.6f, 7.4f}, {3.4f, 1.0f, 0.3f}, 0.1f), OTTONE); s.u(s.cassa({0, 5.0f, 0}, {21.0f, 0.6f, 0.9f}, 0.2f), LEGNOX);
}

// --- chi ci abita
struct Aspetto { float spalle, vita; Mat busto, manica, gambe; float gonna; };      // gonna: dove arriva l'orlo sotto il bacino, 0 se porta i calzoni
constexpr std::array<Aspetto, 6> ASPETTI{{{0.90f, 0.94f, PANNO, PANNO, CALZONI, -15.0f}, {1.12f, 1.16f, CUOIO, PANNO, CALZONI, 0}, {0.92f, 0.90f, PANNO, PANNO, CALZONI, 0}, {0.94f, 0.88f, MANTO, MANTO, CALZONI, 0}, {0.92f, 0.94f, PANNO, PANNO, CALZONI, -10.5f}, {1.00f, 1.02f, PANNO, PANNO, CALZONI, -12.5f}}};
static uomini::Mano impugna(V o, V asse, V avanti, V polo) { uomini::Mano m; m.forma = uomini::PUGNO; m.f.o = o, m.f.y = norm(asse), m.f.x = norm(uomini::cross(m.f.y, norm(avanti))), m.f.z = uomini::cross(m.f.x, m.f.y), m.gomito = polo; return m; }
static const uomini::Ossa& ossa_di(int chi) {
    static const std::array<uomini::Ossa, 6> tutti = [] {
        std::array<uomini::Ossa, 6> v;
        for (int k = 0; k < 6; ++k) {
            uomini::Posa q; q.copricapo = false, q.fondina = false, q.volato.o = {0, -90, 0}, q.bacino = {0, 23.75f, 0};
            for (std::size_t i = 0; i < 2; ++i) q.mano[i] = uomini::pende(i, {i ? 8.8f : -8.8f, 20.3f, 0.8f}, 0.05f, {i ? 0.12f : -0.12f, 0, -1});
            switch (k) {
                case 0: q.giro_testa = {0.10f, 0.04f, 0.05f}, q.mano[0] = impugna({-7.2f, 29.6f, 8.4f}, {0.10f, 1, 0.30f}, {0.25f, 0.1f, 1}, {-0.9f, -0.8f, -0.4f}), q.mano[1] = impugna({7.0f, 26.6f, 2.0f}, {0.2f, 0.4f, 1}, {-1, -0.25f, 0.1f}, {1, 0.1f, -0.5f}); break;      // mestolo e mano sul fianco
                case 1: q.giro_testa = {-0.08f, 0.05f, 0}, q.piede[0] = {-4.6f, 0, 0.6f}, q.piede[1] = {4.6f, 0, 0.8f}, q.mano[0] = impugna({-9.8f, 20.6f, 3.0f}, {0.05f, 0.15f, 1}, {-0.1f, -1, 0.15f}, {-0.4f, 0, -1}); break;      // la mazza lungo la gamba
                case 2: q.giro_testa = {0.04f, 0.16f, 0}, q.mano[0] = impugna({-3.6f, 29.4f, 8.6f}, {1, 0.25f, 0}, {0.35f, 0.1f, 1}, {-0.9f, -0.9f, -0.2f}), q.mano[1] = impugna({5.2f, 31.2f, 8.4f}, {1, 0.25f, 0}, {-0.35f, 0.1f, 1}, {0.9f, -0.9f, -0.2f}); break;      // una canna fra le mani
                case 3: q.giro_testa = {0.12f, 0.03f, 0.10f}, q.mano[0] = impugna({-5.6f, 43.6f, 1.4f}, {0, 0.5f, 1}, {0.55f, 0.8f, 0.1f}, {-1, -0.4f, 0.2f}); break;      // tiene la cuffia
                case 4: q.giro_testa = {-0.14f, -0.02f, 0}, q.piede[0].z = 1.8f, q.mano[0] = impugna({-10.6f, 30.6f, 7.6f}, {0.03f, 1, 0.05f}, {-0.3f, 0.1f, 1}, {-0.7f, -0.9f, -0.3f}); break;      // il bastone
                default: q.giro_testa = {0.14f, 0.06f, -0.05f}, q.mano[1] = impugna({5.0f, 30.0f, 8.8f}, {0.2f, 0.9f, 0.3f}, {-0.3f, 0.2f, 1}, {0.9f, -0.9f, -0.2f}); break;      // l'orologio nel palmo
            }
            uomini::Ossa& w = v[static_cast<std::size_t>(k)]; w = uomini::monta(q);
            if (k == 0 || k == 2 || k == 4) for (uomini::F* f : {&w.tes, &w.f[uomini::TESTA], &w.f[uomini::CAPPELLO]}) f->x = f->x * 1.13f, f->y = f->y * 1.06f, f->z = f->z * 1.07f;      // un viso piu' minuto
        }
        return v;
    }();
    return tutti[static_cast<std::size_t>(chi)];
}
static void abitante(S& s, int chi) {
    const uomini::Ossa& k = ossa_di(chi); const Aspetto& v = ASPETTI[static_cast<std::size_t>(chi)]; const V p = s.p;
    uomini::T t; t.p = p; S w, pezzo; w.p = pezzo.p = p;
    if (const float d = w.palla(k.tes.o, 5.6f); d > 1.5f) t.lontano(d); else uomini::testa(t, k, 0);
    const V h = k.tes.dentro(p);
    if (len(h) > 11.0f) pezzo.lontano(len(h) - 10.0f);
    else {
        S o; o.p = h;
        for (float x : {-1.0f, 1.0f}) pezzo.u(o.uovo({x * 1.28f, 0.0f, 2.92f}, {0.60f, 0.27f, 0.40f}), CERAMICA), pezzo.u(o.palla({x * 1.22f, 0.02f, 3.20f}, 0.27f), NERO), pezzo.u(o.asta({x * 0.72f, 0.36f, 3.12f}, {x * 1.86f, 0.30f, 2.78f}, 0.15f), CUOIO), pezzo.u(o.asta({x * 0.72f, 0.98f, 3.12f}, {x * 2.0f, 0.95f, 2.62f}, chi == 1 ? 0.34f : 0.20f, 0.16f), CAPELLI);
        pezzo.u(o.asta({-0.66f, -2.22f, 3.20f}, {0.66f, -2.22f, 3.20f}, chi == 0 || chi == 2 || chi == 4 ? 0.24f : 0.16f), COTTO);
        auto calotta = [&](float largo, float giu, float davanti) { return std::max(std::max(o.uovo({0, 1.0f, -0.75f}, {3.18f + largo, 3.3f + largo, 3.66f + largo}), giu - h.y), h.z - davanti - (h.y > 1.5f ? 9.0f : 0.0f)) * 0.9f + 0.14f * (rumore({h.x * 2.4f, h.y * 0.8f, h.z * 1.4f}) - 0.5f); };
        switch (chi) {
            case 0:                                                                 // raccolti sulla nuca, il fazzoletto sulla fronte
                pezzo.u(calotta(0.55f, -2.6f, 1.0f), CAPELLI), pezzo.u(o.palla({0, 0.4f, -5.2f}, 2.2f) + 0.15f * std::sin(h.y * 4 + h.x * 2), CAPELLI);
                for (float x : {-1.0f, 1.0f}) pezzo.u(o.asta({x * 0.5f, 3.7f, 2.0f}, {x * 2.9f, 1.4f, 2.3f}, 0.75f, 0.7f) + 0.12f * std::sin(h.x * 5), CAPELLI), pezzo.u(o.asta({x * 2.9f, 1.4f, 2.3f}, {x * 3.2f, -2.6f, 0.9f}, 0.7f, 0.35f) + 0.12f * std::sin(h.y * 4), CAPELLI);
                pezzo.u(std::max(o.uovo({0, 1.25f, -0.9f}, {3.95f, 3.75f, 4.15f}), 2.2f - h.y + 0.75f * h.z) * 0.8f, ROSSO), pezzo.u(o.uovo({0, 0.4f, -4.3f}, {1.0f, 0.7f, 0.8f}), ROSSO); break;
            case 1: {                                                               // barba piena e coppola
                float barba = std::max(o.uovo({0, -2.5f, 1.0f}, {2.85f, 2.5f, 2.75f}), h.y + 1.25f - 0.35f * std::abs(h.x)); barba = std::max(barba, -o.uovo({0, -2.25f, 3.5f}, {0.95f, 0.42f, 0.9f})); pezzo.u(barba * 0.85f + 0.22f * (rumore({h.x * 2.2f, h.y * 0.9f, h.z * 2.2f}) - 0.5f), CAPELLI);
                pezzo.u(o.asta({-1.3f, -1.75f, 3.1f}, {0, -1.5f, 3.6f}, 0.42f), CAPELLI), pezzo.u(o.asta({1.3f, -1.75f, 3.1f}, {0, -1.5f, 3.6f}, 0.42f), CAPELLI), pezzo.u(calotta(0.1f, -1.0f, 0.2f), CAPELLI);
                pezzo.u(o.uovo({0.2f, 3.1f, -0.2f}, {4.1f, 1.6f, 4.6f}) * 0.85f + 0.15f * uomini::pieghe({h.x, h.z, h.y}, 0.5f, 4), COPRICAPO), pezzo.u(std::max(o.uovo({0, 2.05f, 3.2f}, {2.9f, 0.45f, 2.4f}), 1.6f - h.z) * 0.8f, COPRICAPO); break; }
            case 2:                                                                 // coda di cavallo, occhiali da lavoro sulla fronte
                pezzo.u(calotta(0.45f, -2.0f, 0.9f), CAPELLI); for (float x : {-1.0f, 1.0f}) pezzo.u(o.asta({x * 0.2f, 4.0f, 1.9f}, {x * 2.9f, 1.6f, 2.2f}, 0.7f, 0.6f), CAPELLI), pezzo.u(o.asta({x * 2.9f, 1.6f, 2.2f}, {x * 3.1f, -2.8f, 1.6f}, 0.6f, 0.25f), CAPELLI);
                pezzo.u(fondi(o.asta({0, 1.8f, -4.0f}, {0.3f, -1.0f, -5.8f}, 1.25f, 1.1f), o.asta({0.3f, -1.0f, -5.8f}, {0.6f, -6.0f, -5.2f}, 1.1f, 0.35f), 1.0f) + 0.12f * std::sin(h.x * 5), CAPELLI), pezzo.u(o.palla({0, 1.7f, -4.2f}, 1.0f), ROSSO);
                pezzo.u(std::max((std::hypot(h.x / 3.45f, (h.z + 0.6f) / 3.95f) - 1.0f) * 3.4f, std::abs(h.y - 2.35f + 0.1f * h.z) - 0.42f), CUOIO); for (float x : {-1.35f, 1.35f}) pezzo.u(o.cilz({x, 2.25f, 3.15f}, 0.6f, 1.05f, 0.15f), OTTONE), pezzo.u(o.cilz({x, 2.25f, 3.6f}, 0.25f, 0.78f, 0.1f), BLU); break;
            case 3:                                                                 // cuffia, occhiali tondi, capelli corti pettinati
                pezzo.u(calotta(0.05f, -0.6f, 1.5f), CAPELLI), pezzo.u(std::max(std::hypot(std::hypot(h.x / 3.75f, (h.y - 0.4f) / 4.35f) * 4.0f - 4.0f, h.z + 0.4f) - 0.35f, -h.y - 0.2f) * 0.85f, ACCIAIO);
                for (float x : {-1.0f, 1.0f}) pezzo.u(o.cilx({x * 3.55f, -0.3f, -0.4f}, 0.75f, 1.55f, 0.3f), STIVALE), pezzo.u(o.anelloz({x * 1.35f, 0.0f, 3.35f}, 0.95f, 0.15f), OTTONE), pezzo.u(o.asta({x * 2.25f, 0.1f, 3.2f}, {x * 3.0f, 0.1f, 0.4f}, 0.13f), OTTONE); pezzo.u(o.asta({-0.4f, 0.1f, 3.6f}, {0.4f, 0.1f, 3.6f}, 0.13f), OTTONE); break;
            case 4:                                                                 // treccia sulla spalla, cappuccio gettato indietro
                pezzo.u(calotta(0.55f, -2.6f, 0.9f), CAPELLI); for (float x : {-1.0f, 1.0f}) pezzo.u(o.asta({x * 0.3f, 4.1f, 1.8f}, {x * 3.0f, 1.2f, 2.0f}, 0.75f, 0.65f) + 0.1f * std::sin(h.x * 5), CAPELLI);
                pezzo.u(o.asta({2.6f, -2.0f, -1.6f}, {4.0f, -6.0f, 1.6f}, 1.0f, 0.95f) + 0.16f * std::sin(h.y * 3.4f), CAPELLI), pezzo.u(o.asta({4.0f, -6.0f, 1.6f}, {3.6f, -10.5f, 3.6f}, 0.95f, 0.45f) + 0.14f * std::sin(h.y * 3.4f), CAPELLI), pezzo.u(o.palla({3.7f, -9.6f, 3.3f}, 0.62f), ROSSO); break;
            default:                                                                // cappello a tesa larga, baffi sottili
                pezzo.u(calotta(0.1f, -1.0f, 0.4f), CAPELLI), pezzo.u(o.asta({-1.5f, -1.75f, 3.0f}, {-0.1f, -1.45f, 3.6f}, 0.18f, 0.28f), CAPELLI), pezzo.u(o.asta({1.5f, -1.75f, 3.0f}, {0.1f, -1.45f, 3.6f}, 0.18f, 0.28f), CAPELLI);
                pezzo.u(std::max((std::hypot(h.x / 5.7f, (h.z + 0.1f) / 6.1f) - 1.0f) * 5.4f, std::abs(h.y - 2.0f - 0.02f * h.x * h.x) - 0.26f) * 0.8f, COPRICAPO), pezzo.u(std::max(std::max((std::hypot(h.x / 3.55f, (h.z + 0.4f) / 4.1f) - 1.0f) * 3.6f + 0.10f * (h.y - 2.0f), std::abs(h.y - 4.0f) - 2.0f), -o.uovo({0, 6.5f, 0}, {0.9f, 1.0f, 3.2f})) * 0.85f, COPRICAPO);
                pezzo.u(std::max((std::hypot(h.x / 3.68f, (h.z + 0.4f) / 4.23f) - 1.0f) * 3.7f, std::abs(h.y - 2.75f) - 0.55f) * 0.9f, NERO); break;
        }
    }
    // busto e maniche
    const V u = k.tor.dentro(p), b = k.bac.dentro(p), uu{u.x / v.spalle, u.y, u.z / v.vita}, bb{b.x / v.vita, b.y, b.z / v.vita}; S e, f_, g; e.p = u, f_.p = uu, g.p = bb;
    const float stretta = std::min(v.spalle, v.vita) * 0.94f;
    float petto = fondi(f_.uovo({0, 5.9f, 0.45f}, {5.7f, 6.2f, 4.1f}), std::min(f_.asta({0, 9.7f, -0.25f}, {-5.5f, 8.9f, -0.25f}, 2.45f, 2.2f), f_.asta({0, 9.7f, -0.25f}, {5.5f, 8.9f, -0.25f}, 2.45f, 2.2f)), 3.4f) * stretta;
    if (chi == 0 || chi == 2 || chi == 4) petto = fondi(petto, std::min(e.uovo({-1.9f, 6.4f, 2.7f}, {2.0f, 1.9f, 1.9f}), e.uovo({1.9f, 6.4f, 2.7f}, {2.0f, 1.9f, 1.9f})), 2.2f);
    petto = fondi(fondi(petto, f_.uovo({0, 1.0f, 0.25f}, {4.9f, 4.3f, 3.7f}) * stretta, 3.0f), g.uovo({0, 0.8f, 0}, {5.1f, 4.4f, 3.9f}) * stretta, 2.4f);
    if (chi == 1) petto = fondi(petto, e.uovo({0, 1.6f, 2.6f}, {4.6f, 4.0f, 3.4f}), 2.0f);
    const float onde = petto > 1.4f ? 0.2f : uomini::pieghe({u.x * 1.35f, u.y + 0.25f * std::abs(u.x), u.z}, 0.48f, 3.0f + static_cast<float>(chi) * 7);
    const bool corte = chi <= 2;                                                    // maniche rimboccate: chi lavora con le mani
    float maniche = 1e6f;
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i] + k.tor.x * ((i ? 1.0f : -1.0f) * (v.spalle - 1.0f) * 5.0f), c = k.gomito[i], z = k.polso[i], l = k.f[uomini::BRACCIO + i].dentro(p), m = k.f[uomini::AVAMBRACCIO + i].dentro(p); const float gr = chi == 1 ? 1.12f : chi == 0 || chi == 2 || chi == 4 ? 0.90f : 1.0f, su = w.asta(a, c, 2.5f * gr, 2.05f * gr), giu = w.asta(c, z, (corte ? 1.75f : 2.1f) * gr, (corte ? 1.15f : 1.5f) * gr);
        const float su_ = su > 1.2f ? su - 0.3f : su - 0.7f * (0.5f + 0.7f * uomini::liscia(3.0f, 8.0f, l.y)) * uomini::pieghe(l, 0.78f, 11.0f + static_cast<float>(i)), giu_ = corte || giu > 1.2f ? giu - (corte ? 0.0f : 0.3f) : giu - 0.7f * uomini::pieghe(m, 0.84f, 31.0f + static_cast<float>(i));
        maniche = std::min(maniche, corte ? su_ : fondi(su_, giu_, 0.9f));
        if (corte) pezzo.u(giu_ * 0.9f, PELLE), pezzo.u(std::max(w.asta(c, z, 2.25f * gr, 1.9f * gr), std::abs(m.y - 0.9f) - 1.1f) * 0.85f, v.manica); else pezzo.u(std::max(w.asta(c, z, 2.3f, 1.75f), std::abs(m.y - 6.3f) - 0.7f) * 0.9f, v.manica);
        if (const float d = w.palla(k.f[uomini::MANO + i].o, 4.6f); d > 1.0f) t.lontano(d); else uomini::mano(t, k, i);
    }
    const float vita = 0.4f - b.y, camicia = fondi(std::max(petto - 0.55f * onde, vita), maniche, b.y > 6.0f ? 1.6f : 0.1f);
    pezzo.u(camicia * 0.76f, v.manica);
    if (v.busto != v.manica) pezzo.u(std::max(std::max(petto - 0.45f - 0.4f * onde, vita - 0.6f), std::max(std::abs(uu.x) - 5.4f, 1.0f + 0.9f * (u.y - 8.0f) - std::abs(u.x) - (u.z < 0 ? 9.0f : 0.0f))) * 0.8f, v.busto);      // il panciotto aperto sul collo
    pezzo.u(w.asta(k.tor.fuori({0, 9.8f, 0}), k.tes.fuori({0, -1.4f, -0.9f}), 1.95f, 1.75f), PELLE);
    pezzo.u(std::max(petto - 0.35f, std::abs(b.y - 1.3f) - 0.75f) * 0.85f, CUOIO), pezzo.u(g.cassa({0, 1.3f, 4.2f}, {1.0f, 0.95f, 0.6f}, 0.2f), OTTONE);
    // gambe, gonna o falde del cappotto
    if (v.gonna < 0) {
        const float giu = cl((1.0f - b.y) / (1.0f - v.gonna), 0, 1), ax = (6.0f + 1.9f * giu) * v.vita, az = (4.7f + 1.8f * giu) * v.vita, a = std::atan2(b.x, b.z); float q = (std::hypot(b.x / ax, b.z / az) - 1.0f) * az;
        q -= 0.55f * giu * std::sin(a * 9.0f + 0.5f * std::sin(b.y * 0.4f)); q = std::max(q, std::max(b.y - 1.2f, v.gonna - b.y - 0.25f * std::sin(a * 5)));
        if (chi == 5 || chi == 4) q = std::max(q, giu * 2.0f + 0.15f - std::abs(b.x) - (b.z < 0 ? 9.0f : 0.0f));                                 // il cappotto si apre davanti
        pezzo.u(q * 0.72f, chi == 0 ? CALZONI : v.busto);
    }
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[uomini::PIEDE + i].dentro(p), l = k.f[uomini::COSCIA + i].dentro(p), m = k.f[uomini::STINCO + i].dentro(p); const float gr = chi == 1 ? 1.10f : 0.94f;
        const float stretto = v.gonna < 0 ? 0.80f : 1.0f, su = w.asta(a, c, 3.35f * gr * stretto, 2.70f * gr * stretto), giu = w.asta(c, z, 2.65f * gr, 2.1f), pie = std::max(std::max(std::abs(f.x) - 2.4f, std::abs(f.y - 1.6f) - 2.2f), std::abs(f.z - 1.6f) - 6.0f); if (const float d = std::min(std::min(su, giu), pie); d > 2.0f) { pezzo.lontano(d - 0.7f); continue; }
        const float su_ = su > 2.0f ? su - 1.0f : su - 0.8f * uomini::pieghe(l, 0.60f, 51.0f + static_cast<float>(i)), giu_ = std::max(giu - (giu > 1.4f ? 0.2f : 0.75f * uomini::pieghe(m, 0.85f, 71.0f + static_cast<float>(i))), m.y - 6.4f);
        pezzo.u(fondi(su_, giu_, 1.0f) * 0.78f, chi == 0 ? STIVALE : CALZONI);
        S o; o.p = f; const float st = std::max(w.asta(c + (z - c) * 0.5f, z, 2.45f, 1.85f), 5.8f - m.y); float tom = fondi(o.uovo({0, 1.55f, -0.7f}, {1.62f, 1.75f, 1.95f}), o.asta({0, 1.95f, 0.4f}, {0, 1.05f, 3.4f}, 1.35f, 1.12f), 1.2f); tom = fondi(tom, o.uovo({0, 1.0f, 3.55f}, {1.62f, 1.12f, 2.05f}), 0.9f);
        pezzo.u(std::max(fondi(st, tom, 1.0f), 0.35f - f.y) * 0.88f, chi % 2 ? STIVALE : CUOIO), pezzo.u(o.cassa({0, 0.32f, 1.2f}, {1.55f, 0.32f, 3.9f}, 0.3f), NERO);
    }
    // ciò che dice il mestiere
    auto in_mano = [&](std::size_t i, V l) { return k.f[uomini::MANO + i].fuori(l); };
    auto grembiule = [&](Mat m, float su, float giu) {
        const float ax = 5.7f * v.vita, az = 4.7f * v.vita, largo = b.y > 1.5f ? 3.4f : 4.9f + 0.05f * (1.5f - b.y); float q = b.y > 1.0f ? petto - 0.75f : (std::hypot(b.x / (ax + 0.17f * (1 - b.y)), b.z / (az + 0.17f * (1 - b.y))) - 1.0f) * az;
        q = std::max(std::max(std::abs(q) - 0.25f, std::abs(b.x) - largo), std::max(std::max(b.y - su, giu - b.y), 0.5f - b.z)); pezzo.u(q * 0.75f, m);
    };
    switch (chi) {
        case 0: grembiule(TELA, 9.5f, -12.5f), pezzo.u(w.asta(in_mano(0, {0, -3.5f, 0.9f}), in_mano(0, {0, 8.5f, 0.9f}), 0.42f), LEGNOY), pezzo.u(std::max(w.palla(in_mano(0, {0, 9.6f, 1.6f}), 1.9f), -w.palla(in_mano(0, {0, 10.4f, 2.4f}), 1.7f)), ACCIAIO); break;
        case 1: { const V a = in_mano(0, {0, -4.0f, 0.9f}), c = in_mano(0, {0, 11.0f, 0.9f}); pezzo.u(w.asta(a, c, 0.6f), LEGNOZ); S q; q.p = k.f[uomini::MANO].dentro(p); pezzo.u(q.cassa({0, 11.0f, 0.9f}, {1.5f, 1.4f, 3.0f}, 0.4f), FERRO);
            for (float x : {-1.0f, 1.0f}) pezzo.u(std::max(petto - 0.75f, std::abs(uu.x - x * 3.1f) - 0.6f) * 0.8f, SCUROY); break; }
        case 2: grembiule(CUOIO, 8.5f, -9.5f); { const V a = in_mano(0, {0, 5.5f, 0.9f}), d = norm(in_mano(1, {0, 0, 0.9f}) - in_mano(0, {0, 0, 0.9f})), o = in_mano(0, {0, 0, 0.9f}); (void)a; pezzo.u(w.asta(o - d * 5.0f, o + d * 17.0f, 0.62f, 0.5f), ACCIAIO), pezzo.u(w.asta(o - d * 6.5f, o - d * 2.0f, 0.95f), ARMA == NERO ? NERO : FERRO); } break;
        case 3: pezzo.u(w.asta(k.tes.fuori({-3.8f, -1.8f, -0.4f}), k.tor.fuori({-3.4f, 6.0f, 4.4f}), 0.24f), NERO), pezzo.u(w.asta(k.tor.fuori({-3.4f, 6.0f, 4.4f}), k.bac.fuori({-4.6f, 0.0f, 4.0f}), 0.24f), NERO), pezzo.u(e.cassa({3.0f, 7.0f, 3.9f}, {1.4f, 1.6f, 0.5f}, 0.2f), OSSO), pezzo.u(e.asta({2.6f, 7.2f, 4.5f}, {2.6f, 9.6f, 4.0f}, 0.24f), OTTONE); break;
        case 4: { const V o = in_mano(0, {0, 0, 0.9f}), d = k.f[uomini::MANO].y; pezzo.u(w.asta(o - d * (o.y - 0.5f), o + d * 17.0f, 0.75f, 0.62f) + 0.15f * rumore(p * 0.8f), LEGNOY), pezzo.u(w.asta(o + d * 12.5f, o + d * 14.0f, 0.95f), CUOIO);
            const float c = std::hypot(std::hypot(u.x / 1.25f, u.z + 0.8f) - 3.3f, (u.y - 11.2f - 0.25f * u.z) * 0.6f) - 1.35f; pezzo.u((c - 0.3f * rumore(u * 0.8f)) * 0.75f, STOFFA), pezzo.u(e.uovo({0, 8.6f, -4.2f}, {3.8f, 3.2f, 1.8f}) * 0.8f, v.busto);      // sciarpa e cappuccio
            pezzo.u(std::max(petto - 0.6f, std::abs(0.69f * (u.x + 5.0f) + 0.72f * (u.y - 10.6f)) - 0.65f) * 0.8f, CUOIO), pezzo.u(g.cassa({6.0f, -2.2f, 1.5f}, {1.4f, 2.6f, 2.6f}, 0.5f), CUOIO); break; }
        default: { const V o = in_mano(1, {0, 0.4f, 2.0f}); pezzo.u(w.uovo(o, {1.75f, 1.75f, 0.7f}), ORO), pezzo.u(w.uovo(o + V{0, 0.1f, 0.35f}, {1.3f, 1.3f, 0.5f}), OSSO);
            for (int i = 0; i < 9; ++i) { const float a = static_cast<float>(i) / 8.0f; const V c = o + (k.bac.fuori({2.0f, 3.6f, 4.6f}) - o) * a - V{0, 5.0f * a * (1 - a), 0}; pezzo.u(w.palla(c, 0.34f), ORO); }
            for (float x : {-1.0f, 1.0f}) pezzo.u(std::max(petto - 0.75f, std::abs(std::abs(u.x) - 0.5f - 0.24f * u.y + (x > 2 ? x : 0)) - 0.85f - (u.z < 0 ? -9.0f : 0.0f)) * 0.75f, STOFFA);      // i risvolti
            pezzo.u(std::max(petto - 0.55f, std::max(std::abs(u.x) - 0.2f - 0.20f * u.y, 0.5f - u.y) + (u.z < 0 ? 9.0f : 0.0f)) * 0.8f, OSSO), pezzo.u(e.asta({0, 10.4f, 3.5f}, {0, 3.4f, 4.9f}, 0.55f, 0.75f), ROSSO); break; }
    }
    if (chi == 1 || chi == 3) { const float c = std::hypot(std::hypot(u.x / 1.05f, u.z - 0.25f) - 2.4f, (u.y - 11.9f - 0.12f * u.z) * 0.62f) - 0.6f; pezzo.u(std::max(c, chi == 3 ? -9.0f : 0.8f - std::hypot(u.x, u.z - 3.0f)) * 0.85f, v.manica); }
    { S q; for (int j = 0; j < 1; ++j) { q.d = t.d, q.m = t.m; } aggiungi(s, q); }
    aggiungi(s, pezzo);
}
static void rifugio(int k, S& s) {
    switch (k) {
        case 560: bersaglio(s); break;
        case 561: banco_arm(s); break;
        case 562: scaffale(s); break;
        case 563: carte(s); break;
        case 564: progetti(s); break;
        case 565: macina(s); break;
        case 566: mensola(s); break;
        default: abitante(s, k - 567); break;
    }
}
