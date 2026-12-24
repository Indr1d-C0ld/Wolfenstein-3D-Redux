// I pezzi da raccolta e l'equipaggiamento della tappa 6, con gli stessi solidi e gli stessi materiali di oggetti044.cpp, che lo include.
// Numeri da 100 a 129: i trenta reperti, serie per serie. Da 130 a 145: i sedici capi, posto per posto.
#pragma once
static V volta(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), x = p.x - c.x, z = p.z - c.z; return {c.x + x * k - z * s, p.y, c.z + x * s + z * k}; }                  // attorno alla verticale
static V china(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), y = p.y - c.y, z = p.z - c.z; return {p.x, c.y + y * k - z * s, c.z + y * s + z * k}; }                 // attorno all'asse orizzontale
static V piega(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), x = p.x - c.x, y = p.y - c.y; return {c.x + x * k - y * s, c.y + x * s + y * k, p.z}; }                 // nel piano dello schermo

// Una giacca in piedi, come se dentro ci fosse qualcuno: busto, spalle, maniche, collo aperto
static void giacca(S& s, Mat m, float orlo, float largo, bool imbottita) {
    const V p = s.p;
    const float g = 0.35f * (rumore(p * 0.42f) - 0.5f) + (imbottita ? 0.38f * std::abs(std::sin(p.y * 0.95f)) : 0.0f);
    const float vita = 1.0f - 0.12f * std::exp(-(p.y - 11.0f) * (p.y - 11.0f) / 16.0f) + (p.y < 9.0f ? (9.0f - p.y) * 0.014f : 0.0f);
    S q; q.p = {p.x / (largo * vita), p.y, p.z / (0.82f * vita)};
    float busto = q.cassa({0, (orlo + 21.5f) * 0.5f, 0}, {6.3f, (21.5f - orlo) * 0.5f, 4.0f}, 3.3f) * 0.8f;
    busto = std::max(busto, orlo + 0.6f - p.y);
    for (float x : {-1.0f, 1.0f}) {
        const V a{x * 5.6f * largo, 18.8f, 0}, b{x * 9.4f * largo, 11.6f, -0.4f}, c{x * 8.8f * largo, 5.2f, 2.6f};
        busto = fondi(busto, std::min(s.asta(a, b, 2.7f, 2.35f), s.asta(b, c, 2.35f, 2.2f)), 0.9f);
    }
    s.u(busto + g, m);
    for (float x : {-1.0f, 1.0f}) s.via(s.asta({x * 8.85f * largo, 5.8f, 2.35f}, {x * 8.65f * largo, 3.2f, 3.6f}, 1.55f));       // le maniche sono vuote
    s.via(s.cassa({0, orlo, 0}, {4.9f * largo, 1.6f, 2.5f}, 1.2f)), s.via(s.uovo({0, 23.0f, 0.6f}, {2.9f, 3.6f, 2.4f}));
    s.u(std::max(s.uovo({0, 19.0f, -0.4f}, {4.4f * largo, 1.8f, 2.4f}), p.y - 20.5f), NERO);                                  // e dentro e' buio
}
static void bottoni(S& s, int n, float da, float a, float x, float z, Mat m, float r = 0.62f) { for (int i = 0; i < n; ++i) s.u(s.uovo({x, da + (a - da) * static_cast<float>(i) / static_cast<float>(std::max(1, n - 1)), z}, {r, r, 0.45f}), m); }
static void colletto(S& s, Mat m, float alto) {
    for (float x : {-1.0f, 1.0f}) { S q; q.p = piega(china(s.p, {x * 2.4f, 21.0f, 1.9f}, 0.35f), {x * 2.4f, 21.0f, 1.9f}, x * 0.6f); s.u(q.cassa({x * 2.5f, 20.6f, 2.2f}, {1.5f, alto, 0.45f}, 0.3f), m); }
    s.u(std::max(std::abs(std::hypot(s.p.x * 0.85f, s.p.z + 0.3f) - 3.3f) - 0.45f, std::max(std::abs(s.p.y - 21.2f) - alto, s.p.z - 1.6f)) * 0.8f, m);
}
// Un paio di stivali, uno un poco avanti: gambale, collo del piede, punta, suola e tacco
static void stivali(S& s, Mat m, float alto, float largo, Mat suola) {
    for (float x : {-1.0f, 1.0f}) {
        S q; q.p = volta(s.p, {x * 4.3f, 0, 0}, x * 0.22f); q.p.z += x * 1.3f - 0.5f;
        const float g = 0.28f * (rumore(q.p * 0.55f + V{x * 7, 0, 0}) - 0.5f) - (q.p.y > 4.0f && q.p.y < 8.0f ? 0.16f * std::sin(q.p.y * 3.3f) : 0.0f);
        float f = fondi(q.asta({x * 4.3f, 5.2f, -2.2f}, {x * 4.4f, alto, -2.6f}, 2.25f * largo, 2.75f * largo), q.uovo({x * 4.3f, 2.6f, 1.6f}, {2.35f * largo, 2.2f, 5.0f}), 2.2f);
        f = std::max(f, q.p.y - alto); f = std::max(f, 0.9f - q.p.y);
        s.u(f + g, m); s.via(q.cily({x * 4.4f, alto, -2.6f}, 3.4f, 2.0f * largo, 0.4f)); s.u(q.cily({x * 4.4f, alto - 3.4f, -2.6f}, 0.2f, 2.1f * largo), NERO);
        s.u(std::max(q.uovo({x * 4.3f, 0.6f, 1.4f}, {2.7f * largo, 1.1f, 5.5f}), std::abs(q.p.y - 0.65f) - 0.55f), suola), s.u(q.cassa({x * 4.3f, 0.8f, -3.3f}, {2.0f * largo, 0.9f, 1.7f}, 0.5f), suola);
    }
}
// Una cintura chiusa in cerchio, posata di taglio: la fibbia guarda avanti
static void cintura(S& s, Mat m, float R, float mezza, Mat fibbia, bool quadra) {
    const float r = s.rho() + 0.2f * (rumore(s.p * 0.5f) - 0.5f), y = s.p.y - mezza - 0.25f - 0.5f * std::sin(s.ang() * 2.0f + 0.6f) - 0.5f;
    s.u(std::max(std::abs(r - R) - 0.5f, std::abs(y) - mezza) * 0.85f, m);
    s.u(std::max(std::abs(std::abs(r - R) - 0.35f) - 0.28f, std::abs(std::abs(y) - mezza + 0.55f) - 0.12f) * 0.85f, SCUROX);                                                    // le cuciture
    const V c{0, mezza + 0.9f, R + 0.55f};
    if (quadra) { s.u(std::max(s.cassa(c, {2.5f, mezza + 0.7f, 0.45f}, 0.35f), -s.cassa(c, {1.5f, mezza - 0.35f, 2.0f}, 0.2f)), fibbia), s.u(s.asta({-0.2f, c.y, c.z + 0.4f}, {2.2f, c.y, c.z + 0.5f}, 0.3f), fibbia); }
    else { s.u(s.cilz(c, 0.5f, mezza + 1.0f, 0.3f), fibbia), s.u(s.anelloz(c + V{0, 0, 0.5f}, mezza + 0.45f, 0.3f), fibbia), s.u(s.cilz(c + V{0, 0, 0.5f}, 0.3f, 0.8f, 0.2f), fibbia); }
}
static void tasca(S& s, float a, float R, V mezzo, Mat m, Mat chiusura, float y0 = 0.3f) {          // una giberna sulla cintura, all'angolo a
    S q; q.p = volta(s.p, {0, 0, 0}, a);
    const V c{0, y0 + mezzo.y, R + mezzo.z + 0.4f};
    q.d = s.d, q.m = s.m;
    q.u(q.cassa(c, mezzo, 0.5f) + 0.15f * (rumore(q.p * 0.8f) - 0.5f), m), q.u(q.cassa(c + V{0, mezzo.y * 0.5f, 0.35f}, {mezzo.x + 0.15f, mezzo.y * 0.55f, mezzo.z + 0.05f}, 0.4f), m), q.u(q.uovo(c + V{0, 0, mezzo.z + 0.45f}, {0.5f, 0.5f, 0.4f}), chiusura);
    s.d = q.d, s.m = q.m;
}
static void laccio(S& s, float y, Mat m) {                                          // il cordino di un amuleto, aperto a goccia sopra il ciondolo
    const float t = cl((s.p.y - y) / 11.0f, 0, 1), l = 3.9f * std::sin(PI * std::pow(t, 0.72f)) * (1 - 0.15f * t);
    s.u(std::max(std::hypot(std::abs(s.p.x) - l, s.p.z) * 0.62f - 0.26f, std::max(y - 0.3f - s.p.y, s.p.y - y - 11.2f)), m), s.u(s.cily({0, y + 0.5f, 0}, 0.55f, 0.75f, 0.2f), m);
}

static void reperto(int k, S& s) {
    const V p = s.p;
    switch (k) {
    // --- il tempo
    case 100: {                                                                     // clessidra
        for (float y : {0.8f, 15.2f}) s.u(s.cily({0, y, 0}, 0.8f, 5.2f, 0.4f), SCUROX), s.u(s.anello({0, y, 0}, 5.1f, 0.35f), OTTONE);
        for (int i = 0; i < 3; ++i) { const float a = 2 * PI / 3 * static_cast<float>(i) + 0.5f, x = 4.3f * std::sin(a), z = 4.3f * std::cos(a); s.u(s.asta({x, 1, z}, {x, 15, z}, 0.42f), SCUROY); for (float y : {4.6f, 8.0f, 11.4f}) s.u(s.palla({x, y, z}, 0.68f), SCUROY); }
        s.u(s.tornio(dolce({{0, 1.6f}, {2.6f, 1.7f}, {3.3f, 3.6f}, {2.4f, 6.0f}, {0.62f, 8.0f}, {2.4f, 10.0f}, {3.3f, 12.4f}, {2.6f, 14.3f}, {0, 14.4f}})), p.y < 4.2f + 1.0f * (1 - s.rho() / 3.3f) ? PAGLIA : p.y > 9.3f && p.y < 11.2f - 0.4f * s.rho() ? PAGLIA : ACQUA);
        break; }
    case 101: {                                                                     // sveglia con le campane
        const V c{0, 7.2f, 0}; s.u(s.cilz(c, 2.4f, 5.6f, 0.6f), VERDE), s.u(s.anelloz(c + V{0, 0, 2.4f}, 5.2f, 0.5f), OTTONE), s.u(s.cilz(c + V{0, 0, 2.35f}, 0.25f, 4.7f, 0.1f), CERAMICA);
        for (int i = 0; i < 12; ++i) { const float a = PI / 6 * static_cast<float>(i), r = 3.9f; s.u(s.cassa(c + V{r * std::sin(a), r * std::cos(a), 2.6f}, {i % 3 ? 0.18f : 0.32f, i % 3 ? 0.18f : 0.32f, 0.2f}, 0.05f), NERO); }
        s.u(s.asta(c + V{0, 0, 2.75f}, c + V{-1.5f, 1.7f, 2.75f}, 0.28f), NERO), s.u(s.asta(c + V{0, 0, 2.75f}, c + V{2.4f, 2.6f, 2.75f}, 0.22f), NERO), s.u(s.palla(c + V{0, 0, 2.8f}, 0.45f), ROSSO);
        for (float x : {-1.0f, 1.0f}) { const V b{x * 3.3f, 13.4f, 0}; s.u(std::max(s.palla(b, 2.3f), -((p.x - b.x) * x * 0.55f + (p.y - b.y) * 0.84f)), OTTONE), s.u(s.asta(c + V{x * 2.4f, 5.0f, 0}, b, 0.35f), FERRO), s.u(s.palla(b + V{x * 1.3f, 2.0f, 0}, 0.45f), FERRO), s.u(s.asta({x * 3.4f, 2.8f, 0}, {x * 4.4f, 0.4f, 0}, 0.6f), OTTONE); }
        s.u(s.asta({0, 12.6f, 0}, {0, 15.0f, 0}, 0.3f), FERRO), s.u(s.uovo({0, 15.2f, 0}, {0.7f, 0.9f, 0.7f}), FERRO), s.u(s.anelloz({0, 17.0f, 0}, 1.5f, 0.32f), OTTONE);
        break; }
    case 102: {                                                                     // orologio da tasca aperto, con la catena
        S q; q.p = china(p, {0, 0.6f, 0}, -0.18f);
        const V c{0, 6.2f, 0}; s.u(q.cilz(c, 0.8f, 5.0f, 0.5f), ORO), s.u(q.anelloz(c + V{0, 0, 0.8f}, 4.6f, 0.45f), ORO), s.u(q.cilz(c + V{0, 0, 0.8f}, 0.15f, 4.2f, 0.1f), CERAMICA);
        for (int i = 0; i < 12; ++i) { const float a = PI / 6 * static_cast<float>(i); s.u(q.cassa(c + V{3.4f * std::sin(a), 3.4f * std::cos(a), 0.95f}, {i % 3 ? 0.14f : 0.26f, i % 3 ? 0.14f : 0.26f, 0.15f}, 0.05f), NERO); }
        s.u(q.asta(c + V{0, 0, 1.1f}, c + V{1.2f, 1.6f, 1.1f}, 0.24f), NERO), s.u(q.asta(c + V{0, 0, 1.1f}, c + V{-2.2f, 1.9f, 1.1f}, 0.18f), NERO), s.u(q.cilz(c + V{0, -2.0f, 0.95f}, 0.12f, 0.9f, 0.05f), OTTONE);
        s.u(q.cily({0, 11.9f, 0}, 0.8f, 0.9f), ORO), s.u(q.anelloz({0, 13.6f, 0}, 1.3f, 0.32f), ORO);
        { S w; w.p = volta(q.p, {-5.0f, 0, 0}, -0.9f); s.u(w.cilz({-10.0f, 6.2f, 0}, 0.35f, 4.9f, 0.3f), ORO), s.u(w.anelloz({-10.0f, 6.2f, 0.35f}, 3.4f, 0.25f), ORO), s.u(w.cilz({-10.0f, 6.2f, 0.35f}, 0.25f, 1.2f, 0.15f), GEMMAB); }
        for (int i = 0; i < 9; ++i) { const float t = static_cast<float>(i); s.u(s.palla({1.6f + t * 1.0f, 12.6f - t * 1.5f + 0.055f * t * t, 0.3f + 0.35f * t}, 0.55f), ORO); }
        break; }
    case 103: {                                                                     // metronomo
        const float t = cl(p.y / 15.5f, 0, 1), l = 5.6f - 3.2f * t; s.u(std::max(std::max(std::abs(p.x), std::abs(p.z)) - l, std::abs(p.y - 8.2f) - 7.4f) * 0.93f, SCUROY), s.u(s.cassa({0, 0.7f, 0}, {6.2f, 0.7f, 6.2f}, 0.3f), SCUROX), s.u(s.cassa({0, 16.0f, 0}, {2.6f, 0.55f, 2.6f}, 0.3f), SCUROX);
        s.via(std::max(std::abs(p.x) - (l - 1.2f), std::max(std::abs(p.y - 9.0f) - 5.4f, 3.0f - p.z)));
        for (int i = 0; i < 7; ++i) s.u(s.cassa({0, 4.6f + 1.4f * static_cast<float>(i), l - 2.3f}, {1.0f, 0.12f, 0.4f}, 0.05f), OTTONE);
        s.u(s.asta({0, 2.6f, 5.0f}, {2.6f, 14.8f, 3.2f}, 0.28f), ACCIAIO), s.u(s.cassa({1.75f, 11.0f, 3.8f}, {0.95f, 1.1f, 0.5f}, 0.2f), OTTONE), s.u(s.cassa({0, 2.2f, 5.3f}, {2.4f, 0.7f, 0.25f}, 0.1f), OTTONE);
        for (float x : {-4.6f, 4.6f}) for (float z : {-4.6f, 4.6f}) s.u(s.palla({x, 0.3f, z}, 0.8f), OTTONE);
        break; }
    case 104: {                                                                     // astrolabio sul piede
        s.u(s.tornio(dolce({{0, 0}, {4.4f, 0}, {4.2f, 0.9f}, {1.4f, 1.8f}, {0.7f, 3.2f}, {1.1f, 4.0f}, {0.6f, 4.8f}, {0, 5}})), OTTONE);
        const V c{0, 11.0f, 0}; s.u(s.cilz(c, 0.45f, 6.0f, 0.3f), OTTONE), s.u(s.anelloz(c, 6.1f, 0.6f), ORO); s.u(s.anelloz(c + V{0, 0, 0.55f}, 4.7f, 0.22f), ORO), s.u(s.anelloz(c + V{1.0f, 1.3f, 0.6f}, 2.7f, 0.3f), ORO), s.u(s.anelloz(c + V{-0.8f, -1.4f, 0.6f}, 1.8f, 0.24f), ORO);
        for (int i = 0; i < 24; ++i) { const float a = PI / 12 * static_cast<float>(i); s.u(s.asta(c + V{5.1f * std::sin(a), 5.1f * std::cos(a), 0.6f}, c + V{5.6f * std::sin(a), 5.6f * std::cos(a), 0.6f}, 0.13f), NERO); }
        { S q; q.p = piega(p, c, 0.7f); s.u(q.cassa(c + V{0, 0, 1.0f}, {5.6f, 0.45f, 0.22f}, 0.1f), ORO); for (float x : {-4.8f, 4.8f}) s.u(q.cassa(c + V{x, 0, 1.4f}, {0.3f, 0.7f, 0.5f}, 0.1f), ORO); }
        s.u(s.palla(c + V{0, 0, 1.3f}, 0.75f), GEMMAB), s.u(s.anelloz({0, 18.6f, 0}, 1.2f, 0.35f), ORO); for (const V& e : {V{2.6f, 3.4f, 0.7f}, V{-3.1f, 2.4f, 0.7f}, V{-2.6f, -3.6f, 0.7f}, V{3.4f, -2.2f, 0.7f}}) s.u(s.palla(c + e, 0.42f), GEMMAR);
        break; }
    // --- la musica
    case 105: {                                                                     // armonica
        S q; q.p = volta(p, {0, 0, 0}, 0.0f); s.u(q.cassa({0, 2.6f, 0}, {8.4f, 0.75f, 2.4f}, 0.3f), SCUROX);
        for (float y : {1.2f, 4.0f}) { s.u(q.cassa({0, y, 0}, {8.8f, 1.0f, 2.7f}, 0.8f) + (std::hypot(p.x - 4.6f, p.z - 1.0f) < 1.8f && y > 2 ? 0.35f * (1.8f - std::hypot(p.x - 4.6f, p.z - 1.0f)) : 0.0f), ACCIAIO); for (float x : {-7.9f, 7.9f}) s.u(q.cily({x, y + (y > 2 ? 0.9f : -0.2f), 0}, 0.25f, 0.5f, 0.1f), OTTONE); }
        for (int i = 0; i < 10; ++i) s.via(q.cassa({-6.3f + 1.4f * static_cast<float>(i), 2.6f, 2.6f}, {0.48f, 0.55f, 1.4f}, 0.1f));
        s.u(q.cassa({0, 4.95f, 0}, {4.0f, 0.12f, 1.3f}, 0.1f), OTTONE), s.u(q.cassa({0, 2.6f, 0.6f}, {8.0f, 0.5f, 0.4f}, 0.1f), NERO);
        break; }
    case 106: {                                                                     // campanella col manico
        s.u(s.tornio(dolce({{4.0f, 0}, {5.4f, 0}, {5.6f, 0.8f}, {4.5f, 2.4f}, {3.7f, 5.4f}, {3.0f, 7.6f}, {1.2f, 8.8f}, {0, 9.0f}, {0, 8.2f}, {2.4f, 7.0f}, {3.2f, 3.4f}})), OTTONE), s.u(s.anello({0, 1.0f, 0}, 5.35f, 0.3f), OTTONE), s.u(s.anello({0, 5.6f, 0}, 3.75f, 0.25f), OTTONE);
        s.u(s.palla({0.8f, 0.9f, 0.6f}, 1.0f), FERRO), s.u(s.tornio(dolce({{0, 8.8f}, {1.1f, 8.8f}, {0.8f, 9.8f}, {1.2f, 11.4f}, {1.35f, 13.0f}, {0.9f, 14.6f}, {1.4f, 15.8f}, {0.9f, 16.8f}, {0, 17.0f}})), SCUROY), s.u(s.anello({0, 9.4f, 0}, 1.0f, 0.3f), OTTONE);
        break; }
    case 107: {                                                                     // tromba: canna piegata e padiglione
        const float y = 6.0f; { S q; q.p = {p.y - y, p.x + 9.0f, p.z}; s.u(q.tornio(dolce({{0.7f, 0}, {5.0f, -1.0f}, {4.6f, -0.2f}, {2.2f, 2.4f}, {1.15f, 5.4f}, {0.75f, 9.0f}, {0.45f, 9.0f}, {0.8f, 5.0f}, {1.8f, 2.2f}})) * 0.9f, OTTONE), s.u(q.anello({0, -0.9f, 0}, 4.9f, 0.32f), OTTONE); }
        s.u(s.asta({-1, y, 0}, {7.0f, y, 0}, 0.75f), OTTONE); { S q; q.p = {p.x - 7.0f, p.y - y + 1.9f, p.z}; s.u(std::max(q.anelloz({0, 0, 0}, 1.9f, 0.75f), -q.p.x), OTTONE); } s.u(s.asta({7.0f, y - 3.8f, 0}, {-3.0f, y - 3.8f, 0}, 0.75f), OTTONE); { S q; q.p = {p.x + 3.0f, p.y - y + 1.2f, p.z - 0.8f}; s.u(std::max(q.anelloz({0, 0, 0}, 2.6f, 0.65f), q.p.x), OTTONE); }
        s.u(s.asta({-3.0f, y + 1.4f, 0.9f}, {10.0f, y + 1.4f, 0.9f}, 0.55f), OTTONE), s.u(s.asta({10.0f, y + 1.4f, 0.9f}, {11.4f, y + 1.4f, 0.9f}, 0.5f, 1.15f), ACCIAIO);
        { const float a = p.x * 1.4f; s.u(std::hypot(p.y - y + 6.0f - 1.6f * std::sin(p.x * 0.5f), p.z - 0.8f * std::cos(a)) * 0.6f - (std::abs(p.x - 1.5f) < 4.4f ? 0.32f : -9.0f), ROSSO); for (float x : {-2.8f, 5.8f}) s.u(s.asta({x, 1.4f, 0.8f}, {x + 0.4f, 0.2f, 1.6f}, 0.55f, 0.9f), ROSSO); }
        for (float x : {-2.4f, 5.0f}) s.u(s.cassa({x, y - 1.9f, 0}, {0.28f, 1.9f, 0.28f}, 0.1f), OTTONE);
        break; }
    case 108: {                                                                     // carillon aperto con la ballerina
        s.u(s.cassa({0, 2.6f, 0}, {6.6f, 2.6f, 4.8f}, 0.5f), BLU); for (float y : {0.6f, 4.8f}) s.u(s.cassa({0, y, 0}, {6.9f, 0.4f, 5.1f}, 0.2f), ORO); s.via(s.cassa({0, 5.4f, 0}, {5.8f, 1.5f, 4.0f}, 0.2f)), s.u(s.cassa({0, 3.7f, 0}, {5.9f, 0.4f, 4.1f}, 0.1f), ROSSO);
        { S q; q.p = china(p, {0, 5.2f, -4.8f}, -1.25f); s.u(q.cassa({0, 5.7f, 0}, {6.6f, 0.6f, 4.8f}, 0.4f), BLU), s.u(q.cassa({0, 5.3f, 0}, {5.6f, 0.4f, 3.8f}, 0.1f), ACQUA), s.u(q.anello({0, 6.3f, 0}, 2.4f, 0.28f), ORO), s.u(q.palla({0, 6.3f, 0}, 0.8f), GEMMAR); }
        s.u(s.cily({0, 4.4f, 0}, 0.4f, 2.0f), ORO), s.u(s.asta({0, 4.6f, 0}, {0, 7.4f, 0}, 0.32f), PELLE), s.u(s.tornio(dolce({{0.4f, 7.0f}, {2.6f, 7.0f}, {2.2f, 7.8f}, {0.8f, 8.8f}, {0, 8.8f}})), CERAMICA), s.u(s.asta({0, 8.6f, 0}, {0, 10.2f, 0}, 0.62f), CERAMICA), s.u(s.palla({0, 11.4f, 0}, 0.8f), PELLE), s.u(s.palla({0, 12.0f, -0.4f}, 0.66f), CAPELLI);
        for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 0.5f, 10.1f, 0}, {x * 1.6f, 11.6f, 0.2f}, 0.25f), PELLE), s.u(s.asta({x * 1.6f, 11.6f, 0.2f}, {x * 0.4f, 13.2f, 0.2f}, 0.22f), PELLE);
        for (float x : {-4.6f, 0.0f, 4.6f}) s.u(s.uovo({x, 2.6f, 4.9f}, {0.8f, 0.8f, 0.4f}), x == 0 ? GEMMAR : ORO); s.u(s.cilx({7.4f, 2.6f, 0}, 0.8f, 0.4f), OTTONE), s.u(s.asta({8.2f, 2.6f, 0}, {8.2f, 0.9f, 1.4f}, 0.32f), OTTONE), s.u(s.palla({8.2f, 0.9f, 1.4f}, 0.6f), SCUROX);
        break; }
    case 109: {                                                                     // violino in piedi, con l'archetto
        S q; q.p = china(p, {0, 0, 0}, 0.10f); const V w = q.p; const float y = w.y - 1.0f;
        const float largo = y < 4.6f ? 4.5f * std::sqrt(std::max(0.0f, 1 - (y - 3.6f) * (y - 3.6f) / 14.0f)) : 0, stretto = 3.6f * std::sqrt(std::max(0.0f, 1 - (y - 11.0f) * (y - 11.0f) / 11.0f)), vita = 2.5f + 0.13f * (y - 7.4f) * (y - 7.4f);
        const float l = y < 0 || y > 14.4f ? 0.0f : y < 5.0f ? std::max(largo, y > 3.6f ? std::min(4.5f, vita) : 0.0f) : y > 10.4f ? std::max(stretto, y < 11.0f ? vita * 0.95f : 0.0f) : std::min(vita, 4.3f);
        s.u(std::max(std::max(std::abs(w.x) - l, std::abs(w.z) - 1.15f - 0.25f * (1 - std::abs(w.x) / 4.5f)), std::max(-y, y - 14.4f)) * 0.62f, COTTO);
        s.u(q.cassa({0, 13.5f, 1.7f}, {0.55f, 6.2f, 0.28f}, 0.15f), NERO), s.u(q.cassa({0, 17.6f, 0.9f}, {0.6f, 3.2f, 0.7f}, 0.3f), COTTO), s.u(q.cassa({0, 21.6f, 0.6f}, {0.75f, 1.4f, 0.8f}, 0.3f), COTTO), s.u(q.cilx({0, 23.4f, 0.2f}, 0.95f, 1.0f, 0.3f), COTTO); for (int i = 0; i < 4; ++i) s.u(q.cilx({i % 2 ? 1.4f : -1.4f, 21.0f + 0.7f * static_cast<float>(i), 0.6f}, 0.8f, 0.34f), NERO);
        s.u(q.cassa({0, 7.0f, 2.1f}, {1.5f, 0.9f, 0.18f}, 0.1f), PAGLIA), s.u(q.cassa({0, 3.7f, 1.7f}, {0.75f, 1.8f, 0.35f}, 0.2f), NERO); for (float x : {-0.36f, -0.12f, 0.12f, 0.36f}) s.u(q.asta({x * 1.6f, 5.2f, 2.15f}, {x, 20.0f, 1.85f}, 0.09f), ACCIAIO);
        for (float x : {-2.1f, 2.1f}) s.u(q.asta({x * 0.95f, 6.6f, 1.42f}, {x * 1.12f, 8.8f, 1.32f}, 0.2f), NERO); s.u(s.asta({5.8f, 0.6f, 1.4f}, {3.4f, 22.0f, -1.2f}, 0.3f), SCUROY), s.u(s.asta({6.6f, 1.2f, 1.7f}, {4.2f, 21.6f, -0.9f}, 0.22f), OSSO), s.u(s.cassa({6.1f, 1.6f, 1.5f}, {0.7f, 0.9f, 0.4f}, 0.2f), NERO);
        break; }
    // --- lo scrittoio
    case 110: {                                                                     // calamaio d'argento con la penna
        s.u(s.cassa({0, 0.7f, 0}, {6.6f, 0.7f, 4.2f}, 0.5f), ACCIAIO), s.u(s.cassa({0, 1.35f, 0}, {6.0f, 0.35f, 3.6f}, 0.2f), ACCIAIO);
        { S q; q.p = p - V{-2.6f, 0, 0}; s.u(q.tornio(dolce({{0, 1.2f}, {2.8f, 1.2f}, {3.2f, 2.8f}, {2.3f, 4.8f}, {1.5f, 5.4f}, {1.8f, 6.2f}, {1.1f, 6.2f}, {0.9f, 5.2f}, {0, 5.0f}})), ACCIAIO), s.u(q.anello({0, 3.0f, 0}, 3.1f, 0.28f), ORO), s.u(q.cily({0, 5.9f, 0}, 0.1f, 1.2f), NERO); }
        { S q; q.p = p - V{3.4f, 0, 0}; s.u(q.tornio(dolce({{0, 1.2f}, {1.8f, 1.2f}, {2.1f, 2.4f}, {1.8f, 4.0f}, {1.9f, 4.4f}, {0, 5.0f}})), ACCIAIO); for (int i = 0; i < 5; ++i) { const float a = 1.256f * static_cast<float>(i); s.u(q.palla({0.9f * std::sin(a), 4.75f, 0.9f * std::cos(a)}, 0.22f), NERO); } }
        { const V a{-2.6f, 5.6f, 0}, b{3.4f, 19.0f, -1.6f}; s.u(s.asta(a, b, 0.26f, 0.2f), PAGLIA); const V u = norm(b - a), w = p - a; const float t = dot(w, u), l = len(b - a), lato = dot(w, norm(V{u.y, -u.x, 0})) , fuori = p.z - (a.z + (b.z - a.z) * cl(t / l, 0, 1)), k = cl((t - l * 0.32f) / (l * 0.68f), 0, 1);
          s.u(std::max(std::max(std::abs(lato + 0.5f * k * k) - (1.9f * std::sqrt(std::max(0.0f, std::sin(PI * std::min(1.0f, k * 0.93f + 0.05f)))) + 0.10f * std::sin(t * 5.0f + lato * 2.0f)), std::abs(fuori) - 0.22f), std::max(l * 0.32f - t, t - l * 1.04f)) * 0.7f, CERAMICA); }
        break; }
    case 111: {                                                                     // sigillo, bastone di ceralacca e una colata gia' timbrata
        { S q; q.p = p - V{-2.8f, 0, 0}; s.u(q.tornio(dolce({{0, 0}, {2.5f, 0}, {2.6f, 1.2f}, {1.4f, 2.2f}, {0, 2.2f}})), OTTONE), s.u(q.tornio(dolce({{0, 2.1f}, {1.1f, 2.1f}, {0.8f, 3.6f}, {1.5f, 5.6f}, {2.2f, 8.2f}, {1.9f, 10.2f}, {0, 11.0f}})), SCUROY), s.u(q.anello({0, 2.4f, 0}, 1.1f, 0.35f), ORO); }
        { S q; q.p = volta(p, {3.6f, 0, 0}, 0.45f); s.u(q.cilx({3.4f, 1.0f, -2.6f}, 4.4f, 0.95f, 0.3f), ROSSO), s.u(q.cilx({6.2f, 1.0f, -2.6f}, 0.9f, 1.1f, 0.1f), ORO); }
        { const V c{3.6f, 0.5f, 3.0f}; const float a = std::atan2(p.x - c.x, p.z - c.z), r = std::hypot(p.x - c.x, p.z - c.z); s.u(std::max(r - 3.2f - 0.45f * std::sin(a * 5 + 1) - 0.25f * std::sin(a * 3), std::abs(p.y - c.y) - 0.62f) * 0.7f, ROSSO), s.via(std::max(std::abs(r - 2.0f) - 0.28f, 0.75f - p.y)); s.via(std::max(std::min(std::abs(p.x - c.x), std::abs(p.z - c.z)) - 0.25f, std::max(r - 1.4f, 0.75f - p.y))); }
        break; }
    case 112: {                                                                     // lente sul suo sostegno
        s.u(s.cassa({0, 0.8f, 0}, {4.6f, 0.8f, 3.4f}, 0.5f), SCUROX), s.u(s.asta({0, 1.4f, 0}, {0, 3.6f, 0}, 1.2f, 0.7f), OTTONE);
        S q; q.p = piega(china(p, {0, 3.6f, 0}, -0.12f), {0, 3.6f, 0}, -0.42f); s.u(q.tornio(dolce({{0, 2.4f}, {1.0f, 2.5f}, {1.15f, 5.0f}, {0.75f, 8.2f}, {0, 8.4f}})), STIVALE), s.u(q.cily({0, 8.6f, 0}, 0.7f, 0.95f), OTTONE), s.u(q.anello({0, 3.0f, 0}, 0.95f, 0.3f), OTTONE);
        s.u(q.anelloz({0, 14.2f, 0}, 4.9f, 0.62f), OTTONE), s.u(std::max(q.palla({0, 14.2f, -7.0f}, 8.45f), std::max(q.palla({0, 14.2f, 7.0f}, 8.45f), q.cilz({0, 14.2f, 0}, 1.6f, 4.7f))), ACQUA);
        break; }
    case 113: {                                                                     // mappamondo inclinato nel suo meridiano
        s.u(s.tornio(dolce({{0, 0}, {4.6f, 0}, {4.4f, 1.0f}, {2.0f, 1.9f}, {0.9f, 3.2f}, {1.2f, 4.0f}, {0.6f, 4.8f}, {0, 4.9f}})), SCUROY);
        const V c{0, 10.8f, 0}; S q; q.p = piega(p, c, 0.41f); const V w = q.p - c; const float terra = rumore({w.x * 0.42f + 5, w.y * 0.42f, w.z * 0.42f + 9}) + 0.4f * rumore(w * 0.95f);
        s.u(q.palla(c, 4.9f), std::abs(w.y) > 4.35f ? CERAMICA : terra > 0.80f ? (terra > 0.98f ? PAGLIA : FOGLIA) : BLU), s.u(q.anelloz(c, 5.7f, 0.36f), OTTONE), s.u(q.asta(c - V{0, 6.4f, 0}, c + V{0, 6.4f, 0}, 0.32f), OTTONE), s.u(std::max(q.anello(c, 5.05f, 0.16f), -1.0f), ORO);
        for (float y : {-6.3f, 6.3f}) s.u(q.palla(c + V{0, y, 0}, 0.6f), ORO);
        break; }
    case 114: {                                                                     // disco cifrante sul leggio
        s.u(s.asta({-3.6f, 0.4f, 2.0f}, {0, 7.0f, -2.2f}, 0.5f), SCUROY), s.u(s.asta({3.6f, 0.4f, 2.0f}, {0, 7.0f, -2.2f}, 0.5f), SCUROY), s.u(s.asta({0, 0.4f, -5.4f}, {0, 7.0f, -2.2f}, 0.5f), SCUROY), s.u(s.cassa({0, 1.7f, 2.5f}, {4.2f, 0.6f, 0.7f}, 0.2f), SCUROX);
        const V c{0, 8.6f, 0.8f}; S q; q.p = china(p, {0, 2.0f, 1.8f}, 0.24f); s.u(q.cilz(c, 0.5f, 6.4f, 0.3f), OTTONE), s.u(q.cilz(c + V{0, 0, 0.5f}, 0.3f, 5.8f, 0.1f), CERAMICA), s.u(q.cilz(c + V{0, 0, 0.9f}, 0.3f, 4.1f, 0.2f), ACCIAIO), s.u(q.cilz(c + V{0, 0, 1.25f}, 0.2f, 3.4f, 0.1f), CERAMICA), s.u(q.cilz(c + V{0, 0, 1.5f}, 0.35f, 1.7f, 0.2f), OTTONE), s.u(q.palla(c + V{0, 0, 2.0f}, 0.7f), ORO);
        for (int j = 0; j < 2; ++j) { const int n = j ? 13 : 20; const V w = q.p - c; const float a = std::remainder(std::atan2(w.x, w.y) + (j ? 0.1f : 0.0f), 2 * PI / static_cast<float>(n)), r = std::hypot(w.x, w.y), z = j ? 1.48f : 0.84f; s.u(std::max(std::max(std::abs(r * a) - 0.2f, std::abs(r - (j ? 2.65f : 4.95f)) - (j ? 0.4f : 0.5f)), std::abs(w.z - z) - 0.12f) * 0.8f, NERO); }
        s.u(q.asta(c + V{0, 4.2f, 1.2f}, c + V{0, 5.9f, 1.0f}, 0.34f), ROSSO);
        break; }
    // --- il guardaroba
    case 115: {                                                                     // anello nel suo astuccio
        s.u(s.cassa({0, 2.2f, 0}, {4.8f, 2.2f, 4.0f}, 0.8f), BLU), s.via(s.cassa({0, 4.6f, 0}, {4.0f, 1.0f, 3.2f}, 0.4f)), s.u(s.cassa({0, 3.6f, 0}, {4.1f, 0.6f, 3.3f}, 0.5f), CERAMICA), s.u(s.cassa({0, 4.3f, 0}, {4.95f, 0.22f, 4.15f}, 0.1f), ORO), s.via(s.cassa({0, 4.9f, 0}, {4.0f, 0.75f, 3.2f}, 0.4f));
        { S q; q.p = china(p, {0, 4.4f, -4.0f}, -1.15f); s.u(q.cassa({0, 5.6f, 0}, {4.8f, 1.2f, 4.0f}, 0.8f), BLU), s.via(q.cassa({0, 4.5f, 0}, {4.0f, 0.9f, 3.2f}, 0.4f)), s.u(q.cassa({0, 5.5f, 0}, {4.0f, 0.35f, 3.2f}, 0.2f), CERAMICA); }
        s.u(s.anelloz({0, 6.6f, 0.4f}, 2.5f, 0.52f), ORO), s.u(s.cily({0, 9.3f, 0.4f}, 0.5f, 1.3f, 0.3f), ORO); { S q; q.p = volta(p, {0, 0, 0.4f}, 0.39f); s.u(q.tornio({{0, 9.4f}, {1.2f, 9.7f}, {1.75f, 10.6f}, {1.1f, 11.6f}, {0, 11.7f}}, {0, 0, 0.4f}), GEMMAR); for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i); s.u(q.asta({1.2f * std::sin(a), 9.3f, 0.4f + 1.2f * std::cos(a)}, {1.6f * std::sin(a), 11.0f, 0.4f + 1.6f * std::cos(a)}, 0.24f), ORO); } }
        break; }
    case 116: {                                                                     // spilla a libellula sul cuscino
        const float g = 0.3f * std::sin(p.x * 0.8f) * std::sin(p.z * 0.9f); s.u(s.uovo({0, 2.0f, -1.0f}, {7.2f, 2.3f, 4.8f}) + g, ROSSO); for (float x : {-6.4f, 6.4f}) for (float z : {-4.6f, 2.6f}) s.u(s.uovo({x, 1.6f, z}, {0.7f, 1.0f, 0.7f}), ORO);
        S q; q.p = china(p, {0, 3.2f, 0}, -0.55f); const float y = 3.4f;
        s.u(q.asta({0, y, 0.6f}, {0, y + 7.6f, 0.4f}, 0.42f, 0.62f), GEMMAB); for (int i = 0; i < 5; ++i) s.u(q.anello({0, y + 0.8f + 1.15f * static_cast<float>(i), 0.55f}, 0.42f, 0.2f), ORO); s.u(q.uovo({0, y + 8.0f, 0.5f}, {1.05f, 1.5f, 0.9f}), ORO), s.u(q.palla({0, y + 10.0f, 0.6f}, 0.85f), ORO); for (float x : {-0.62f, 0.62f}) s.u(q.palla({x, y + 10.4f, 1.1f}, 0.5f), GEMMAR);
        for (float x : {-1.0f, 1.0f}) for (int j = 0; j < 2; ++j) { S w; const V c{0, y + (j ? 7.4f : 8.6f), 0.3f}; w.p = piega(q.p, c, x * (j ? 0.30f : -0.22f)); const V e{x * (j ? 3.9f : 4.7f), c.y, c.z}; const float r = w.uovo(e, {j ? 3.6f : 4.4f, j ? 1.35f : 1.25f, 0.34f}); const float b = std::hypot((w.p.x - e.x) / (j ? 3.6f : 4.4f), (w.p.y - e.y) / 1.3f); s.u(r, b > 0.80f || std::abs(w.p.y - e.y) < 0.12f || std::abs(std::remainder(w.p.x, 1.7f)) < 0.13f ? ORO : ACQUA); }
        break; }
    case 117: {                                                                     // ventaglio aperto
        S q; q.p = china(p, {0, 1.0f, 0}, -0.16f); const V c{0, 1.2f, 0}, w = q.p - c; const float a = std::atan2(w.x, w.y), r = std::hypot(w.x, w.y), apre = 1.12f, passo = 2 * apre / 12.0f, piega_ = std::abs(std::remainder(a, passo)) / (passo * 0.5f);
        const float z = (piega_ - 0.5f) * 0.7f * cl(r / 13.0f, 0, 1); const float fascia = std::max(std::max(r - 13.4f - 0.25f * std::cos(a * 2 * PI / passo), 6.6f - r), (std::abs(a) - apre) * r); const float fiore = std::min(std::hypot(r - 10.0f, (std::abs(a) - 0.55f) * 10.0f), std::hypot(r - 10.4f, a * 10.0f));
        s.u(std::max(fascia, std::abs(w.z - z) - 0.18f) * 0.55f, r > 12.6f ? ORO : fiore < 1.0f ? GEMMAR : fiore < 1.9f && std::sin(a * 24.0f + r * 1.5f) > 0.1f ? FOGLIA : CERAMICA);
        s.u(std::max(std::max(std::max(r - 7.0f, 0.4f - r), (std::abs(a) - apre) * r), std::max(std::abs(std::remainder(a, passo)) * r - 0.34f, std::abs(w.z) - 0.3f)) * 0.8f, OSSO); for (float x : {-1.0f, 1.0f}) s.u(q.asta(c, c + V{x * 13.2f * std::sin(apre), 13.2f * std::cos(apre), 0}, 0.42f, 0.55f), OSSO);
        s.u(q.cilz(c, 0.7f, 0.75f, 0.2f), ORO); for (int i = 0; i < 6; ++i) s.u(s.palla({0.5f + 0.75f * static_cast<float>(i), 0.45f, 1.2f + 0.5f * static_cast<float>(i)}, 0.42f), ROSSO);
        break; }
    case 118: {                                                                     // pettine d'avorio in piedi sui denti
        const float dorso = 9.4f + 1.9f * std::cos(p.x * 0.24f), xx = cl(p.x, -8.0f, 8.0f), curva = 0.05f * xx * xx - 1.4f; S q; q.p = {p.x, p.y, p.z + curva};
        s.u(std::max(std::max(std::abs(p.x) - 7.4f, std::abs(q.p.z) - 0.6f), std::max(6.0f - p.y, p.y - dorso)) * 0.85f, OSSO); s.u(std::max(std::max(std::abs(p.x) - 7.4f, std::abs(q.p.z) - 0.42f + 0.03f * (6.0f - p.y)), std::max(std::max(0.2f - p.y, p.y - 6.4f), std::abs(std::remainder(p.x, 1.32f)) - 0.40f + 0.03f * (6.0f - p.y))) * 0.85f, OSSO);
        for (float x : {-4.4f, 0.0f, 4.4f}) s.u(q.uovo({x, 8.3f + 0.7f * std::cos(x * 0.24f), 0}, {x == 0 ? 1.3f : 0.95f, x == 0 ? 1.3f : 0.95f, 1.05f}), x == 0 ? GEMMAB : GEMMAV); for (float x : {-2.3f, 2.3f}) s.u(q.anelloz({x, 8.7f, 0.55f}, 0.95f, 0.22f), ORO); s.u(std::max(std::abs(p.y - 6.5f) - 0.25f, std::max(std::abs(p.x) - 7.5f, std::abs(q.p.z) - 0.75f)) * 0.85f, ORO);
        break; }
    case 119: {                                                                     // diadema
        const float a = s.ang(), r = s.rho(), t = std::abs(a) / 2.3f, alto = 2.4f + 6.8f * std::exp(-a * a * 1.5f) + 1.5f * std::abs(std::cos(a * 5.0f)) * (1 - 0.6f * t);
        const float lamina = std::abs(r - 7.4f) - 0.34f, foro = std::min(std::abs(std::remainder(a, PI / 5)) * 7.4f - 0.62f, std::min(p.y - 2.2f, alto - 1.1f - p.y)); s.u(std::max(std::max(std::max(lamina, std::abs(a) * 4.0f - 9.2f), std::max(0.2f - p.y, p.y - alto)), foro) * 0.62f, ORO); s.u(std::max(std::abs(std::hypot(r - 7.4f, p.y - 1.1f)) - 0.75f, std::abs(a) * 4.0f - 9.2f) * 0.8f, ORO);
        for (int i = -5; i <= 5; ++i) { const float b = PI / 10 * static_cast<float>(i), h = 2.4f + 6.8f * std::exp(-b * b * 1.5f) + 1.5f * std::abs(std::cos(b * 5.0f)) * (1 - 0.6f * std::abs(b) / 2.3f); const V e{7.5f * std::sin(b), 0, 7.5f * std::cos(b)}; if (i % 2 == 0) s.u(s.palla({e.x, h + 0.4f, e.z}, i ? 0.85f : 1.15f), i ? CERAMICA : GEMMAB); else s.u(s.palla({e.x * 1.04f, 1.1f, e.z * 1.04f}, 0.6f), GEMMAB); }
        s.u(s.uovo({0, 5.0f, 7.8f}, {1.5f, 2.1f, 0.9f}), GEMMAB), s.u(s.anelloz({0, 5.0f, 7.7f}, 1.95f, 0.3f), ORO); s.u(s.palla({0, 1.1f, 7.95f}, 0.7f), GEMMAR);
        break; }
    // --- gli scavi
    case 120: {                                                                     // lucerna di terracotta
        const V q{p.x + 1.0f, p.y, p.z}; S w; w.p = q; float d = w.tornio(dolce({{0, 0}, {2.8f, 0}, {4.9f, 2.0f}, {5.0f, 3.2f}, {3.4f, 4.8f}, {2.4f, 5.0f}, {2.2f, 4.5f}, {0, 4.3f}})); d = fondi(d, w.asta({3.6f, 2.6f, 0}, {8.8f, 3.6f, 0}, 2.0f, 1.45f), 1.4f); s.u(d + 0.18f * (rumore(p * 0.9f) - 0.5f), COTTO);
        s.via(w.palla({9.3f, 4.9f, 0}, 1.0f)), s.via(w.palla({0, 5.0f, 0}, 0.9f)), s.u(w.palla({9.2f, 3.8f, 0}, 0.8f), NERO), s.u(w.asta({9.0f, 3.9f, 0}, {9.9f, 5.0f, 0}, 0.32f), PAGLIA); s.u(std::max(w.anelloz({-6.0f, 3.4f, 0}, 1.9f, 0.62f), -99.0f), COTTO); for (int i = 0; i < 10; ++i) { const float a = PI / 5 * static_cast<float>(i); s.u(w.palla({3.55f * std::sin(a), 4.55f, 3.55f * std::cos(a)}, 0.42f), COTTO); } s.u(w.anello({0, 3.0f, 0}, 4.95f, 0.22f), COTTO);
        break; }
    case 121: {                                                                     // anforetta sul treppiede
        for (int i = 0; i < 3; ++i) { const float a = 2 * PI / 3 * static_cast<float>(i) + 0.4f; s.u(s.asta({4.4f * std::sin(a), 0.4f, 4.4f * std::cos(a)}, {2.9f * std::sin(a), 5.6f, 2.9f * std::cos(a)}, 0.45f), FERRO); } s.u(s.anello({0, 5.6f, 0}, 3.0f, 0.45f), FERRO);
        const float d = s.tornio(dolce({{0, 1.2f}, {0.8f, 1.6f}, {2.4f, 5.0f}, {3.9f, 9.4f}, {3.7f, 12.0f}, {1.5f, 14.0f}, {1.15f, 16.6f}, {2.0f, 17.4f}, {1.9f, 18.0f}, {0, 18.0f}})); const float o = std::abs(std::remainder(s.ang(), PI / 6)) * s.rho();
        s.u(d, (p.y > 9.0f && p.y < 11.2f && o < 0.62f * (1 + std::sin(p.y * 2.8f))) || std::abs(p.y - 8.2f) < 0.32f || std::abs(p.y - 12.0f) < 0.32f || p.y < 4.6f || (p.y > 16.6f && p.y < 17.3f) ? NERO : COTTO); for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 3.2f, 12.0f, 0}, {x * 3.7f, 14.8f, 0}, 0.42f), COTTO), s.u(s.asta({x * 3.7f, 14.8f, 0}, {x * 1.3f, 16.4f, 0}, 0.42f), COTTO); s.u(s.uovo({0, 18.4f, 0}, {1.3f, 0.9f, 1.3f}), ROSSO);
        break; }
    case 122: {                                                                     // statuetta votiva: braccia conserte, volto liscio, un sorriso
        s.u(s.cassa({0, 0.9f, 0}, {3.6f, 0.9f, 2.8f}, 0.3f), SCUROX); for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 1.1f, 2.4f, 0.3f}, {x * 1.25f, 8.0f, 0}, 0.95f, 1.35f), OSSO);
        float d = fondi(s.uovo({0, 9.0f, 0}, {2.9f, 2.0f, 1.7f}), s.uovo({0, 12.6f, 0}, {3.1f, 3.4f, 1.6f}), 1.2f); d = fondi(d, s.asta({0, 15.0f, 0}, {0, 17.0f, 0}, 0.9f), 0.8f); d = fondi(d, s.uovo({0, 19.0f, 0.1f}, {2.0f, 2.7f, 1.6f}), 0.5f); s.u(d, OSSO); for (float x : {-1.0f, 1.0f}) s.u(s.asta({x * 3.0f, 14.2f, 0}, {x * 2.9f, 11.4f, 1.0f}, 0.78f), OSSO), s.u(s.asta({x * 2.9f, 11.4f, 1.0f}, {-x * 0.9f, 11.6f + x * 0.55f, 2.0f}, 0.68f), OSSO);
        s.u(s.asta({0, 19.8f, 1.6f}, {0, 18.6f, 2.0f}, 0.30f, 0.46f), OSSO), s.via(std::max(std::abs(std::hypot(p.x, p.y - 19.2f) - 1.7f) - 0.14f, std::max(p.y - 18.0f, 1.0f - p.z))); for (float x : {-0.8f, 0.8f}) s.via(s.uovo({x, 19.6f, 1.6f}, {0.42f, 0.2f, 0.6f})); s.u(s.tornio({{0, 20.6f}, {1.95f, 20.6f}, {2.2f, 21.2f}, {1.8f, 22.4f}, {0, 22.6f}}), COTTO);
        break; }
    case 123: {                                                                     // maschera di bronzo sul perno
        s.u(s.cassa({0, 0.9f, -0.6f}, {4.0f, 0.9f, 3.0f}, 0.4f), STIVALE), s.u(s.asta({0, 1.6f, -0.6f}, {0, 6.0f, -0.6f}, 0.5f), FERRO);
        S q; q.p = p - V{0, 11.4f, 0}; float d = q.uovo({0, 0, -0.6f}, {5.3f, 7.4f, 4.0f}); d = fondi(d, q.asta({0, 2.4f, 3.0f}, {0, -1.0f, 4.0f}, 0.62f, 1.05f), 0.9f); for (float x : {-1.0f, 1.0f}) d = fondi(d, q.asta({x * 0.9f, 2.5f, 3.1f}, {x * 3.7f, 2.9f, 1.5f}, 0.5f), 0.8f), d = fondi(d, q.uovo({x * 2.7f, -1.4f, 2.1f}, {1.4f, 1.3f, 1.0f}), 1.0f); d = fondi(d, q.uovo({0, -3.6f, 2.9f}, {1.7f, 0.8f, 0.7f}), 0.5f); d = fondi(d, q.uovo({0, -5.8f, 2.0f}, {1.5f, 1.2f, 1.2f}), 0.9f);
        d = std::max(d, -q.uovo({0, 0, -2.0f}, {4.6f, 6.7f, 4.0f})), d = std::max(d, -1.8f - q.p.z); for (float x : {-2.1f, 2.1f}) d = std::max(d, -q.uovo({x, 1.2f, 2.6f}, {1.35f, 0.72f, 3.0f})); d = std::max(d, -q.uovo({0, -3.6f, 3.4f}, {1.3f, 0.26f, 2.0f}));
        const float ric = std::abs(std::sin(q.p.x * 1.5f + 0.6f)) ; s.u(d, q.p.y > 4.2f || std::hypot(q.p.x / 5.0f, q.p.y / 7.0f) > 0.93f ? OTTONE : RAME); s.u(std::max(q.uovo({0, 5.4f, -0.3f}, {5.5f, 3.0f, 3.9f}) + 0.35f * ric, 4.4f - q.p.y), OTTONE), s.u(q.uovo({0, -0.4f, -1.2f}, {4.4f, 6.2f, 2.0f}), NERO);
        break; }
    case 124: {                                                                     // scarabeo di lapislazzuli
        s.u(s.uovo({0, 0.7f, 0}, {5.2f, 0.9f, 6.6f}), ORO); const float d = std::max(s.uovo({0, 1.2f, -0.6f}, {4.6f, 4.4f, 5.2f}), 0.9f - p.y); s.u(d + 0.12f * std::abs(std::sin(p.x * 2.4f)) * (std::abs(p.x) > 0.5f && p.z < 1.4f ? 1.0f : 0.0f), GEMMAB); s.via(std::max(std::abs(p.x) - 0.17f, std::max(p.z - 1.6f, 3.4f - p.y))), s.via(std::max(std::abs(p.z - 1.7f + 0.03f * p.x * p.x) - 0.2f, 2.6f - p.y));
        s.u(std::max(s.uovo({0, 1.4f, 4.4f}, {3.0f, 2.2f, 1.9f}), 0.9f - p.y), GEMMAB); for (float x : {-1.0f, 1.0f}) { s.u(s.palla({x * 1.7f, 2.6f, 5.3f}, 0.52f), ORO); s.u(s.asta({x * 2.4f, 1.3f, 4.4f}, {x * 5.4f, 0.8f, 6.0f}, 0.42f), ORO), s.u(s.asta({x * 4.2f, 1.2f, 0.8f}, {x * 6.6f, 0.6f, 1.4f}, 0.42f), ORO), s.u(s.asta({x * 3.8f, 1.2f, -2.6f}, {x * 6.0f, 0.6f, -4.6f}, 0.42f), ORO); } s.u(s.anello({0, 1.1f, -0.2f}, 4.9f, 0.3f), ORO);
        break; }
    // --- il laboratorio
    case 125: {                                                                     // valvola: vetro, placche e filamento ancora acceso
        s.u(s.tornio(dolce({{0, 1.6f}, {3.5f, 1.6f}, {3.6f, 4.8f}, {3.2f, 5.2f}, {0, 5.2f}})), STIVALE); for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i) + 0.3f; s.u(s.asta({2.3f * std::sin(a), 0.3f, 2.3f * std::cos(a)}, {2.3f * std::sin(a), 1.8f, 2.3f * std::cos(a)}, 0.38f), OTTONE); } s.u(s.anello({0, 5.1f, 0}, 3.3f, 0.32f), ACCIAIO);
        const float a = std::remainder(s.ang(), PI / 2); s.u(s.tornio(dolce({{0, 5.0f}, {2.9f, 5.0f}, {3.4f, 6.4f}, {4.8f, 9.0f}, {5.1f, 12.0f}, {4.4f, 15.2f}, {2.6f, 17.4f}, {0.9f, 18.2f}, {0.5f, 19.2f}, {0, 19.4f}})), p.y > 17.0f ? ACCIAIO : p.y > 8.6f && p.y < 14.4f && std::abs(a) < 0.62f ? (std::abs(a - 0.12f * std::sin(p.y * 4.4f)) < 0.07f ? LUCE : std::abs(a) < 0.24f ? (std::abs(a - 0.12f * std::sin(p.y * 4.4f)) < 0.13f ? BRACE : ACQUA) : std::abs(std::remainder(p.y, 1.5f)) < 0.2f ? ACCIAIO : FERRO) : p.y < 8.6f && std::abs(std::abs(a) - 0.4f) < 0.06f ? OTTONE : ACQUA);
        break; }
    case 126: {                                                                     // bilancina da speziale
        s.u(s.cassa({0, 1.5f, 0}, {6.6f, 1.5f, 3.4f}, 0.4f), SCUROX), s.u(s.cassa({0, 1.5f, 3.3f}, {5.2f, 0.9f, 0.3f}, 0.1f), LEGNOX), s.u(s.palla({0, 1.5f, 3.9f}, 0.5f), OTTONE); s.u(s.tornio(dolce({{0, 3.0f}, {1.8f, 3.0f}, {0.7f, 4.4f}, {0.55f, 10.0f}, {0.9f, 11.0f}, {0.5f, 12.0f}, {0.5f, 17.0f}, {0, 18.4f}})), OTTONE);
        const float t = 0.10f; const V m{0, 16.2f, 0.5f}, a{-7.6f, 16.2f - 7.6f * t, 0.5f}, b{7.6f, 16.2f + 7.6f * t, 0.5f}; s.u(s.asta(m, a, 0.6f, 0.32f), OTTONE), s.u(s.asta(m, b, 0.6f, 0.32f), OTTONE), s.u(s.palla(m, 0.9f), OTTONE), s.u(s.asta(m, {0.9f, 12.2f, 0.9f}, 0.26f), ACCIAIO);
        for (const V& e : {a, b}) { const float y = e.y - 8.6f; for (int i = 0; i < 3; ++i) { const float g = 2 * PI / 3 * static_cast<float>(i) + 0.5f; s.u(s.asta(e, {e.x + 2.7f * std::sin(g), y + 0.5f, e.z + 2.7f * std::cos(g)}, 0.16f), OTTONE); } S q; q.p = p - V{e.x, y, e.z}; s.u(q.tornio(dolce({{0, -1.1f}, {1.8f, -0.8f}, {3.1f, 0.5f}, {2.8f, 0.6f}, {1.6f, -0.4f}, {0, -0.6f}})), OTTONE); if (e.x < 0) s.u(q.cily({0, 0.2f, 0}, 0.8f, 1.0f), ACCIAIO); else s.u(q.uovo({0, -0.3f, 0}, {1.8f, 0.8f, 1.8f}), VERDE); }
        break; }
    case 127: {                                                                     // microscopio
        s.u(s.cassa({0, 0.8f, -0.4f}, {4.0f, 0.8f, 5.0f}, 0.6f), STIVALE), s.u(s.asta({0, 1.2f, -3.6f}, {0, 7.4f, -3.4f}, 1.0f, 0.8f), OTTONE), s.u(s.cilx({0, 7.4f, -3.4f}, 1.7f, 1.2f), OTTONE), s.u(s.asta({0, 7.6f, -3.4f}, {0, 13.8f, -3.0f}, 0.85f), OTTONE), s.u(s.asta({0, 13.8f, -3.0f}, {0, 13.6f, 0.6f}, 0.85f), OTTONE);
        s.u(s.cassa({0, 6.2f, 0.4f}, {3.0f, 0.42f, 2.9f}, 0.2f), STIVALE), s.u(s.cassa({0, 6.8f, 0.6f}, {2.4f, 0.16f, 0.9f}, 0.05f), ACQUA), s.u(s.cassa({0, 6.95f, 0.6f}, {0.5f, 0.1f, 0.5f}, 0.05f), GEMMAR); { S q; q.p = china(p, {0, 3.4f, 0.6f}, 0.5f); s.u(q.cily({0, 3.4f, 0.6f}, 0.3f, 1.9f), ACCIAIO), s.u(q.anello({0, 3.5f, 0.6f}, 1.9f, 0.28f), OTTONE); }
        s.u(s.cily({0, 13.8f, 0.8f}, 4.4f, 1.45f), OTTONE), s.u(s.cily({0, 19.2f, 0.8f}, 1.2f, 1.1f), OTTONE), s.u(s.cily({0, 20.4f, 0.8f}, 0.3f, 1.4f), NERO), s.u(s.asta({0, 9.4f, 0.8f}, {0, 7.9f, 0.8f}, 1.0f, 0.55f), ACCIAIO), s.u(s.anello({0, 17.6f, 0.8f}, 1.45f, 0.3f), OTTONE), s.u(s.anello({0, 10.4f, 0.8f}, 1.45f, 0.3f), OTTONE); s.u(s.cilx({0, 11.4f, -3.1f}, 2.1f, 1.1f, 0.2f), ACCIAIO);
        break; }
    case 128: {                                                                     // prisma sul sostegno: gli otto colori
        s.u(s.cassa({0, 0.7f, 0}, {8.0f, 0.7f, 3.8f}, 0.4f), STIVALE); for (float x : {-6.4f, 6.4f}) s.u(s.cassa({x, 2.2f, 0}, {0.6f, 1.4f, 3.0f}, 0.2f), OTTONE);
        const float y = p.y - 7.0f, tri = std::max(-y - 3.4f, 0.5f * y + 0.866f * std::abs(p.z) - 3.4f); const float t = (p.x + 7.4f + 0.55f * p.y) / 14.8f; static const Mat C[8] = {GEMMAR, BRACE, PAGLIA, FOGLIA, GEMMAV, ACQUA, GEMMAB, BLU}; const bool fascio = std::abs(p.y - 6.0f - 0.18f * p.x) < 1.9f; const float q = (p.y - 4.1f - 0.18f * p.x) / 3.8f * 8.0f;
        s.u(std::max(tri, std::abs(p.x) - 7.4f), fascio && t > 0.42f ? C[std::clamp(static_cast<int>(q), 0, 7)] : fascio && std::abs(p.y - 6.0f - 0.18f * p.x) < 0.5f ? CERAMICA : ACQUA);
        break; }
    case 129: {                                                                     // scheggia di meteorite
        s.u(s.cassa({0, 0.7f, 0}, {5.0f, 0.7f, 4.2f}, 0.4f), SCUROX); for (float x : {-2.8f, 2.8f}) s.u(s.asta({x, 1.2f, 1.8f}, {x * 1.15f, 4.2f, 2.0f}, 0.36f), OTTONE); s.u(s.asta({0, 1.2f, -2.4f}, {0, 5.0f, -3.0f}, 0.36f), OTTONE);
        const V c{0, 8.0f, 0}; float d = s.uovo(c, {5.6f, 6.4f, 4.6f}) + 2.6f * (rumore(p * 0.30f + V{3, 7, 1}) - 0.5f) + 0.9f * (rumore(p * 0.8f) - 0.5f); for (const V& e : {V{2.4f, 10.5f, 3.6f}, V{-2.6f, 6.6f, 3.9f}, V{-3.4f, 11.6f, 1.8f}, V{3.8f, 6.0f, 1.2f}, V{0.4f, 9.0f, -4.4f}}) d = std::max(d, -s.palla(e, 1.35f)); const float crepa = std::abs(rumore(p * 0.36f + V{11, 2, 5}) - 0.5f);
        s.u(d * 0.6f, crepa < 0.028f ? BRACE : crepa < 0.06f ? NERO : rumore(p * 0.7f + V{1, 1, 9}) > 0.70f ? ACCIAIO : FERRO);
        break; }
    // --- giubbe
    case 130: {                                                                     // giacca di tela
        s.p.y += 3.3f; giacca(s, TELA, 4.4f, 1.0f, false), colletto(s, TELA, 1.2f), bottoni(s, 5, 18.0f, 7.4f, 0.1f, 3.55f, SCUROX); s.u(std::max(std::max(std::abs(s.p.x - 0.9f) - 0.10f, std::abs(s.p.y - 12.0f) - 7.0f), std::abs(s.p.z - 3.35f) - 0.25f), SCUROX);
        for (float x : {-1.0f, 1.0f}) s.u(s.cassa({x * 3.1f, 15.4f, 3.0f}, {1.5f, 1.5f, 0.55f}, 0.3f), TELA), s.u(s.cassa({x * 3.1f, 16.6f, 3.2f}, {1.65f, 0.6f, 0.6f}, 0.2f), TELA), s.u(s.palla({x * 3.1f, 16.3f, 3.9f}, 0.32f), SCUROX), s.u(s.cassa({x * 3.3f, 8.0f, 3.2f}, {1.8f, 1.9f, 0.6f}, 0.3f), TELA), s.u(s.cassa({x * 3.3f, 9.7f, 3.4f}, {1.95f, 0.6f, 0.6f}, 0.2f), TELA); s.u(s.cassa({-8.1f, 12.4f, 1.5f}, {1.1f, 1.2f, 1.1f}, 0.4f), CUOIO);
        break; }
    case 131: {                                                                     // giubba imbottita: le trapunte e la cintura
        s.p.y += 3.3f; giacca(s, CALZONI, 4.2f, 1.10f, true), colletto(s, CUOIO, 1.6f), bottoni(s, 4, 17.6f, 12.4f, 0.0f, 3.9f, OTTONE, 0.7f); s.u(std::max(std::abs(std::hypot(s.p.x * 0.60f, s.p.z) - 3.9f) - 0.35f, std::abs(s.p.y - 10.2f) - 0.75f) * 0.7f, CUOIO), s.u(std::max(s.cassa({0, 10.2f, 4.0f}, {1.4f, 1.2f, 0.5f}, 0.2f), -s.cassa({0, 10.2f, 4.0f}, {0.8f, 0.6f, 1.0f}, 0.1f)), OTTONE);
        for (float x : {-1.0f, 1.0f}) s.u(s.cassa({x * 3.8f, 7.2f, 3.2f}, {1.9f, 1.6f, 0.8f}, 0.5f), CALZONI);
        break; }
    case 132: {                                                                     // cappotto scuro, lungo, a doppio petto
        giacca(s, PANNO, 0.6f, 1.04f, false), colletto(s, PANNO, 2.0f); for (float x : {-1.7f, 1.7f}) bottoni(s, 4, 17.0f, 8.0f, x, 3.55f, ACCIAIO, 0.55f); s.u(s.cassa({0.2f, 5.0f, 3.5f}, {0.12f, 4.6f, 0.3f}, 0.05f), NERO), s.u(std::max(std::abs(std::hypot(s.p.x * 0.62f, s.p.z) - 3.75f) - 0.3f, std::abs(s.p.y - 10.9f) - 0.6f) * 0.7f, PANNO); for (float x : {-1.0f, 1.0f}) s.u(s.cassa({x * 3.6f, 7.4f, 3.3f}, {1.7f, 0.5f, 0.6f}, 0.2f), PANNO), s.u(s.cassa({x * 6.4f, 20.2f, 0}, {1.7f, 0.35f, 1.0f}, 0.2f), PANNO);
        break; }
    case 133: {                                                                     // grembiule da fonditore sopra la giacca
        s.p.y += 1.2f; giacca(s, STOFFA, 5.0f, 1.0f, false); { S q; q.p = {s.p.x, s.p.y, s.p.z}; const float xx = cl(s.p.x, -7.0f, 7.0f), arco = 3.95f - 0.045f * xx * xx, l = s.p.y > 13.0f ? 3.3f + 0.16f * (19.0f - s.p.y) : 5.4f + 0.05f * (13.0f - s.p.y); s.u(std::max(std::max(std::abs(s.p.z - arco) - 0.42f, std::abs(s.p.x) - l), std::abs(s.p.y - 10.4f) - 8.8f) * 0.8f + 0.2f * (rumore(s.p * 0.5f) - 0.5f), CUOIO); }
        for (float x : {-1.0f, 1.0f}) { s.u(s.asta({x * 2.9f, 18.8f, 3.9f}, {x * 2.3f, 21.4f, 1.2f}, 0.45f), SCUROX), s.u(s.palla({x * 2.9f, 18.4f, 4.1f}, 0.55f), OTTONE), s.u(s.palla({x * 5.0f, 12.4f, 3.2f}, 0.55f), OTTONE); } s.u(s.cassa({0, 9.0f, 4.4f}, {2.6f, 2.2f, 0.5f}, 0.3f), CUOIO); for (float x : {-2.2f, 2.2f}) s.u(s.palla({x, 10.8f, 5.0f}, 0.32f), OTTONE); s.u(s.asta({-0.6f, 9.0f, 4.7f}, {-1.1f, 13.6f, 4.9f}, 0.38f), FERRO), s.u(s.asta({0.6f, 9.0f, 4.7f}, {1.2f, 13.4f, 4.9f}, 0.38f), FERRO);
        s.u(std::max(std::max(std::abs(s.p.x) - 5.6f, std::abs(s.p.y - 12.9f) - 0.5f), std::abs(s.p.z - 4.3f + 0.045f * cl(s.p.x, -7.0f, 7.0f) * cl(s.p.x, -7.0f, 7.0f)) - 0.3f) * 0.8f, SCUROX);
        break; }
    // --- stivali
    case 134: {                                                                     // scarponi chiodati
        stivali(s, CUOIO, 10.6f, 1.08f, NERO); for (float x : {-1.0f, 1.0f}) { S q; q.p = volta(p, {x * 4.3f, 0, 0}, x * 0.22f); q.p.z += x * 1.3f - 0.5f; s.u(std::max(q.uovo({x * 4.3f, 1.9f, 4.4f}, {2.5f, 2.1f, 2.9f}), 3.9f - q.p.z), FERRO); for (int i = 0; i < 5; ++i) { const float y = 3.9f + 1.25f * static_cast<float>(i), z = 2.6f - 0.62f * static_cast<float>(i); s.u(q.asta({x * 4.3f - 1.0f, y, z}, {x * 4.3f + 1.0f, y + 0.6f, z}, 0.26f), PAGLIA); } for (int i = 0; i < 6; ++i) for (float l : {-2.75f, 2.75f}) s.u(q.palla({x * 4.3f + l * (i > 4 ? 0.7f : 1.0f), 0.55f, -4.0f + 1.9f * static_cast<float>(i)}, 0.36f), ACCIAIO); s.u(std::max(std::abs(std::hypot(q.p.x - x * 4.4f, q.p.z + 2.6f) - 2.95f) - 0.35f, std::abs(q.p.y - 10.2f) - 0.7f), SCUROX); }
        break; }
    case 135: {                                                                     // stivali di feltro: alti, morbidi, senza tacco duro
        stivali(s, STOFFA, 13.6f, 1.16f, CUOIO); for (float x : {-1.0f, 1.0f}) { S q; q.p = volta(p, {x * 4.3f, 0, 0}, x * 0.22f); q.p.z += x * 1.3f - 0.5f; const float a = std::atan2(q.p.x - x * 4.4f, q.p.z + 2.6f); s.u(std::hypot(std::hypot(q.p.x - x * 4.4f, q.p.z + 2.6f) - 3.15f - 0.2f * std::sin(a * 6), q.p.y - 13.2f) - 0.75f, TELA); s.u(std::max(std::abs(std::hypot(q.p.x - x * 4.35f, q.p.z + 2.4f) - 2.75f) - 0.3f, std::abs(q.p.y - 7.4f - 0.3f * std::sin(a)) - 0.42f) * 0.8f, CUOIO), s.u(q.cassa({x * 7.3f, 7.4f, -2.4f}, {0.35f, 0.8f, 0.7f}, 0.15f), OTTONE); }
        break; }
    case 136: {                                                                     // stivali da sella: gambale alto, risvolto, sperone
        stivali(s, STIVALE, 15.4f, 0.98f, SCUROX); for (float x : {-1.0f, 1.0f}) { S q; q.p = volta(p, {x * 4.3f, 0, 0}, x * 0.22f); q.p.z += x * 1.3f - 0.5f; s.u(std::max(std::abs(std::hypot(q.p.x - x * 4.4f, q.p.z + 2.6f) - 2.75f) - 0.4f, std::abs(q.p.y - 14.2f) - 1.6f), CUOIO); const V c{x * 4.3f, 3.2f, -2.0f}; s.u(std::max(std::abs(std::hypot(q.p.x - c.x, (q.p.z - c.z) * 0.8f) - 2.6f) - 0.22f, std::abs(q.p.y - c.y) - 0.35f) * 0.8f, ACCIAIO), s.u(q.asta(c + V{0, 0, -3.0f}, c + V{0, 0.5f, -5.4f}, 0.32f), ACCIAIO), s.u(q.cilx(c + V{0, 0.6f, -5.8f}, 0.15f, 1.0f), ACCIAIO); s.u(q.cassa({x * 7.0f, 12.0f, -2.6f}, {0.25f, 1.4f, 0.5f}, 0.1f), OTTONE); }
        break; }
    case 137: {                                                                     // scarpe di corda
        for (float x : {-1.0f, 1.0f}) {
            S q; q.p = volta(p, {x * 4.0f, 0, 0}, x * 0.25f); q.p.z += x * 1.4f; const float treccia = 0.22f * std::sin((q.p.z + q.p.x * 0.6f) * 3.2f);
            s.u((std::max(q.uovo({x * 4.0f, 0.9f, 0.2f}, {2.9f, 1.5f, 6.0f}), std::abs(q.p.y - 0.85f) - 0.8f) + treccia * 0.6f) * 0.8f, PAGLIA); float f = q.uovo({x * 4.0f, 2.2f, 0.4f}, {2.5f, 2.6f, 5.3f}); f = std::max(f, 1.4f - q.p.y); f = std::max(f, -q.uovo({x * 4.0f, 4.8f, -1.8f}, {1.75f, 2.8f, 3.1f})); s.u(f, TELA); s.u(std::max(q.uovo({x * 4.0f, 2.2f, 3.6f}, {2.3f, 1.8f, 2.4f}), 1.2f - q.p.y), TELA);
            s.u(q.asta({x * 4.0f - 2.0f, 3.6f, 0.4f}, {x * 4.0f + 2.0f, 3.9f, -0.8f}, 0.3f), ROSSO), s.u(q.asta({x * 4.0f + 2.0f, 3.6f, 0.4f}, {x * 4.0f - 2.0f, 3.9f, -0.8f}, 0.3f), ROSSO), s.u(q.anello({x * 4.0f, 6.0f, -2.6f}, 1.9f, 0.3f), ROSSO), s.u(q.asta({x * 4.0f, 3.4f, -4.4f}, {x * 4.0f, 6.0f, -4.4f}, 0.45f), TELA), s.u(q.asta({x * 4.0f + 0.4f, 6.0f, -0.7f}, {x * 4.0f + 1.8f, 4.6f, 0.8f}, 0.26f), ROSSO);
        }
        break; }
    // --- cinture
    case 138: cintura(s, CUOIO, 7.4f, 1.5f, OTTONE, true), tasca(s, 1.15f, 7.4f, {1.5f, 2.0f, 1.0f}, CUOIO, OTTONE), tasca(s, -1.15f, 7.4f, {1.5f, 2.0f, 1.0f}, CUOIO, OTTONE), tasca(s, 2.0f, 7.4f, {1.5f, 2.0f, 1.0f}, CUOIO, OTTONE), tasca(s, -2.0f, 7.4f, {1.5f, 2.0f, 1.0f}, CUOIO, OTTONE); break;
    case 139: cintura(s, SCUROX, 7.4f, 1.4f, FERRO, false), tasca(s, 1.0f, 7.4f, {1.9f, 2.7f, 1.3f}, TELA, FERRO), tasca(s, -1.9f, 7.4f, {1.7f, 2.3f, 1.2f}, TELA, FERRO);
        { S q; q.p = volta(p, {0, 0, 0}, -0.95f); q.d = s.d, q.m = s.m; q.u(q.uovo({0, 2.6f, 9.0f}, {1.5f, 2.1f, 1.5f}) + 0.12f * std::abs(std::sin(q.p.y * 2.6f)), VERDE), q.u(q.cily({0, 5.0f, 9.0f}, 0.6f, 0.6f), FERRO), q.u(q.asta({0.4f, 5.4f, 9.0f}, {1.5f, 3.2f, 9.6f}, 0.25f), ACCIAIO), q.u(q.anelloz({-0.9f, 5.3f, 9.4f}, 0.6f, 0.16f), OTTONE); s.d = q.d, s.m = q.m; }
        { S q; q.p = volta(p, {0, 0, 0}, 2.3f); q.d = s.d, q.m = s.m; q.u(q.asta({-0.6f, 0.5f, 8.6f}, {0.5f, 6.4f, 8.6f}, 0.42f), ROSSO), q.u(q.asta({0.6f, 0.5f, 8.6f}, {-0.5f, 6.4f, 8.6f}, 0.42f), ROSSO), q.u(q.uovo({0, 7.2f, 8.6f}, {0.9f, 1.4f, 0.5f}), ACCIAIO); s.d = q.d, s.m = q.m; }
        break;
    case 140: cintura(s, TELA, 7.4f, 1.2f, ACCIAIO, true), tasca(s, 1.1f, 7.4f, {2.6f, 3.1f, 1.7f}, CERAMICA, ACCIAIO), tasca(s, -1.2f, 7.4f, {1.7f, 2.2f, 1.2f}, CERAMICA, ACCIAIO);
        { S q; q.p = volta(p, {0, 0, 0}, 1.1f); q.d = s.d, q.m = s.m; q.u(q.cassa({0, 2.0f, 11.0f}, {1.5f, 0.45f, 0.35f}, 0.1f), VERDE), q.u(q.cassa({0, 2.0f, 11.0f}, {0.45f, 1.4f, 0.35f}, 0.1f), VERDE); s.d = q.d, s.m = q.m; }
        for (int i = 0; i < 3; ++i) { S q; q.p = volta(p, {0, 0, 0}, 2.1f + 0.26f * static_cast<float>(i)); q.d = s.d, q.m = s.m; q.u(q.cily({0, 2.4f, 8.6f}, 1.9f, 0.72f, 0.3f), i == 1 ? GEMMAR : i ? GEMMAV : GEMMAB), q.u(q.cily({0, 4.7f, 8.6f}, 0.5f, 0.5f), OSSO), q.u(q.cassa({0, 2.4f, 8.4f}, {0.95f, 0.4f, 1.0f}, 0.1f), CUOIO); s.d = q.d, s.m = q.m; }
        break;
    case 141: {                                                                     // bandoliera: cartucce tutt'intorno
        cintura(s, CUOIO, 7.4f, 1.7f, OTTONE, true); S q; const float a = s.ang(), t = std::remainder(a, 2 * PI / 26); if (std::abs(a) > 0.42f) { q.p = {s.rho() * std::sin(t), p.y - 0.5f * std::sin(a * 2.0f + 0.6f) - 0.5f, s.rho() * std::cos(t)}; s.u(q.cily({0, 1.6f, 8.5f}, 1.6f, 0.62f, 0.15f) * 0.9f, OTTONE), s.u(q.asta({0, 3.2f, 8.5f}, {0, 4.7f, 8.5f}, 0.58f, 0.2f) * 0.9f, RAME), s.u(q.cassa({0, 1.9f, 8.6f}, {0.95f, 0.5f, 0.75f}, 0.2f) * 0.9f, CUOIO); } else s.lontano(1.2f);
        break; }
    // --- amuleti, ognuno appeso al suo laccio
    case 142: { laccio(s, 8.2f, SCUROX); const V c{0, 4.3f, 0}; s.u(std::max(s.cilz(c, 0.55f, 4.0f, 0.2f), -s.cassa(c, {0.95f, 0.95f, 2.0f}, 0.1f)), OTTONE), s.u(s.anelloz(c + V{0, 0, 0.5f}, 3.5f, 0.35f), OTTONE), s.u(s.anelloz(c + V{0, 0, -0.5f}, 3.5f, 0.35f), OTTONE); s.u(std::max(std::max(std::max(std::abs(p.x), std::abs(p.y - c.y)) - 1.45f, 1.0f - std::max(std::abs(p.x), std::abs(p.y - c.y))), std::abs(p.z) - 0.85f), OTTONE);
        for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i) + PI / 4; s.u(s.uovo(c + V{2.35f * std::sin(a), 2.35f * std::cos(a), 0.5f}, {0.62f, 0.62f, 0.4f}), RAME); } break; }
    case 143: { laccio(s, 9.4f, CUOIO); s.u(s.cily({0, 8.5f, 0}, 1.1f, 1.55f, 0.3f), ACCIAIO), s.u(s.anello({0, 7.6f, 0}, 1.55f, 0.28f), ACCIAIO); for (int i = 0; i < 7; ++i) { const float t = static_cast<float>(i) / 7.0f, u = static_cast<float>(i + 1) / 7.0f; auto z = [](float k) { return V{2.6f * k * k - 0.2f, 7.8f - 7.4f * k, 0.3f * k}; }; s.d = std::min(s.d, 1e6f), s.u(s.asta(z(t), z(u), 1.5f * (1 - t * t * 0.86f), 1.5f * (1 - u * u * 0.86f)), OSSO); }
        for (float x : {-1.9f, 1.9f}) s.u(s.palla({x, 10.6f, 0}, 0.75f), x < 0 ? ROSSO : TURCHESE); break; }
    case 144: { laccio(s, 8.8f, PAGLIA); const V c{0, 4.6f, 0}; const float a = std::atan2(p.x, p.y - c.y), r = std::hypot(p.x * 1.08f, (p.y - c.y) * 0.92f); s.u(std::max(std::max(std::abs(r - 3.3f) - 0.95f, std::abs(p.z) - 0.5f), 0.55f - std::abs(a)) * 0.85f, FERRO); for (float x : {-1.0f, 1.0f}) { s.u(s.cassa({x * 2.0f, 8.0f, 0}, {0.75f, 0.6f, 0.75f}, 0.2f), FERRO); for (int i = 0; i < 3; ++i) { const float b = x * (1.05f + 0.62f * static_cast<float>(i)); s.via(s.cassa({3.05f * std::sin(b), c.y + 3.55f * std::cos(b), 0.6f}, {0.28f, 0.42f, 0.5f}, 0.05f)); } } s.u(s.asta({-2.0f, 8.4f, 0}, {0, 9.4f, 0}, 0.34f), PAGLIA), s.u(s.asta({2.0f, 8.4f, 0}, {0, 9.4f, 0}, 0.34f), PAGLIA); break; }
    case 145: { laccio(s, 10.2f, CUOIO); const V c{0, 4.7f, 0}; s.u(s.cilz(c, 0.95f, 4.5f, 0.4f), OTTONE), s.u(s.anelloz(c + V{0, 0, 0.95f}, 4.1f, 0.42f), OTTONE), s.u(s.cilz(c + V{0, 0, 0.95f}, 0.12f, 3.8f, 0.05f), CERAMICA), s.u(s.anelloz({0, 9.8f, 0}, 0.75f, 0.3f), OTTONE); for (int i = 0; i < 8; ++i) { const float a = PI / 4 * static_cast<float>(i); s.u(s.asta(c + V{2.6f * std::sin(a), 2.6f * std::cos(a), 1.1f}, c + V{3.3f * std::sin(a), 3.3f * std::cos(a), 1.1f}, i % 2 ? 0.13f : 0.24f), NERO); }
        { S q; q.p = piega(p, c, 0.62f); s.u(std::max(std::abs(q.p.x) - 0.62f * (1 - std::abs(q.p.y - c.y) / 2.9f), std::abs(q.p.z - 1.25f) - 0.16f) * 0.8f, q.p.y > c.y ? ROSSO : ACCIAIO); } s.u(s.palla(c + V{0, 0, 1.35f}, 0.45f), OTTONE); break; }
    default: break;
    }
}
