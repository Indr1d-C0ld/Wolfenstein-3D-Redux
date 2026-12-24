// Ciò su cui si lavora negli incarichi, prima, durante e dopo. Numeri da 300: vedi NOMI in incarichi053.py. Il davanti è verso +z, il muro sta dietro.
// ELMO e' lo smalto grigio degli apparecchi, COPRICAPO la carne pallida delle colture, VAMPA una spia rossa accesa.
#pragma once
static V attorno(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), x = p.x - c.x, z = p.z - c.z; return {c.x + x * k - z * s, p.y, c.z + x * s + z * k}; }      // attorno alla verticale
static V riversa(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), y = p.y - c.y, z = p.z - c.z; return {p.x, c.y + y * k - z * s, c.z + y * s + z * k}; }     // attorno all'asse orizzontale
static V ruota(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), x = p.x - c.x, y = p.y - c.y; return {c.x + x * k - y * s, c.y + x * s + y * k, p.z}; }       // nel piano di fronte
static void aggiungi(S& s, const S& q) { if (q.d < s.d) s.d = q.d, s.m = q.m; }

// Quadrante a lancetta: ghiera, fondo chiaro, tacche, ago
static void quadrante(S& s, V c, float r, float ago, Mat ghiera = NERO) {
    s.u(s.cilz(c, 0.45f, r, 0.2f), ghiera), s.u(s.cilz(c + V{0, 0, 0.35f}, 0.25f, r * 0.80f, 0.05f), OSSO);
    for (int i = -2; i <= 2; ++i) { const float a = 0.55f * static_cast<float>(i); s.u(s.asta(c + V{r * 0.52f * std::sin(a), r * 0.52f * std::cos(a), 0.62f}, c + V{r * 0.70f * std::sin(a), r * 0.70f * std::cos(a), 0.62f}, 0.10f), NERO); }
    s.u(s.asta(c + V{0, -r * 0.25f, 0.68f}, c + V{r * 0.62f * std::sin(ago), r * 0.62f * std::cos(ago) - r * 0.1f, 0.68f}, 0.15f), ROSSO);
}
static void manopola(S& s, V c, float r) { s.u(s.cilz(c, 0.7f, r, 0.25f), NERO), s.u(s.cassa(c + V{0, 0, 0.75f}, {r * 0.22f, r * 0.85f, 0.25f}, 0.1f), OSSO); }

// --- la radio: apparecchio sul tavolino, valvole in vista, tasto e blocco per gli appunti. stato: 0 e 1 trasmette, 2 muta
static void radio(S& s, int stato) {
    const bool muta = stato == 2, accesa = stato == 1;
    s.u(s.cassa({0, 21.6f, 0}, {17.0f, 0.95f, 10.0f}, 0.4f), LEGNOX), s.u(s.cassa({0, 19.3f, 0}, {15.2f, 1.5f, 8.4f}, 0.3f), SCUROX);
    for (float x : {-14.4f, 14.4f}) for (float z : {-7.6f, 7.6f}) s.u(s.cassa({x, 9.6f, z}, {1.1f, 9.6f, 1.1f}, 0.25f), LEGNOY);
    s.u(s.cassa({0, 5.2f, -7.6f}, {13.6f, 0.7f, 0.7f}, 0.2f), LEGNOX);
    const V c{-1.0f, 32.0f, -2.2f};                                                 // il mobile dell'apparecchio
    s.u(s.cassa(c, {12.8f, 9.4f, 6.2f}, 0.9f), ELMO);
    for (float x : {-13.0f, 11.0f}) for (float y : {23.6f, 40.4f}) s.u(s.cassa({x + (x < 0 ? -0.6f : 0.6f), y, -2.2f}, {0.5f, 0.8f, 6.5f}, 0.2f), ACCIAIO);
    for (float y : {29.0f, 31.0f, 33.0f, 35.0f, 37.0f}) for (float x : {-1.0f, 1.0f}) s.via(s.cassa({c.x + x * 13.0f, y, -2.6f}, {0.8f, 0.42f, 3.8f}, 0.1f));        // feritoie
    s.via(s.cassa({c.x, 32.0f, 5.0f}, {11.6f, 8.2f, 1.7f}, 0.3f));                  // il pannello sta un poco dentro
    const float z = 3.6f;
    if (!muta) s.u(s.cassa({c.x, 32.0f, z - 0.4f}, {11.6f, 8.2f, 0.4f}, 0.1f), ACCIAIO);
    else s.u(s.cassa({c.x, 32.0f, 0.4f}, {11.4f, 8.0f, 0.4f}, 0.1f), NERO);
    if (!muta) {
        // la scala della sintonia a mezzaluna, illuminata
        const V m{c.x - 3.4f, 34.0f, z + 0.2f};
        s.u(std::max(s.cilz(m, 0.45f, 5.6f, 0.2f), m.y - 0.4f - s.p.y), NERO), s.u(std::max(s.cilz(m + V{0, 0, 0.3f}, 0.3f, 4.8f, 0.05f), m.y + 0.2f - s.p.y), LUCE);
        for (int i = -3; i <= 3; ++i) { const float a = 0.42f * static_cast<float>(i); s.u(s.asta(m + V{3.4f * std::sin(a), 3.4f * std::cos(a), 0.75f}, m + V{4.4f * std::sin(a), 4.4f * std::cos(a), 0.75f}, 0.13f), NERO); }
        { const float a = accesa ? 0.35f : 0.12f; s.u(s.asta(m + V{0, 0.3f, 0.85f}, m + V{4.3f * std::sin(a), 4.3f * std::cos(a), 0.85f}, 0.17f), ROSSO); }
        quadrante(s, {c.x + 6.2f, 36.2f, z + 0.2f}, 2.9f, accesa ? 0.75f : -0.35f);
        s.u(s.palla({c.x + 9.9f, 32.2f, z + 0.3f}, 0.95f), accesa ? VAMPA : SANGUE);
    } else {                                                                        // strappati i fili, il pannello giù di fianco
        for (int i = 0; i < 5; ++i) { const float x = c.x - 7.0f + 3.4f * static_cast<float>(i), y = 27.5f + 2.1f * static_cast<float>(i % 3); s.u(std::min(s.asta({x, 38.0f - y * 0.05f, 1.0f}, {x + 1.2f, y + 3.0f, 3.6f}, 0.28f), s.asta({x + 1.2f, y + 3.0f, 3.6f}, {x - 0.6f, y, 5.8f}, 0.28f)), i % 2 ? RAME : ROSSO); }
        for (float x : {-7.5f, -1.0f, 5.5f}) s.u(s.cily({c.x + x, 26.4f, 1.6f}, 1.6f, 1.5f, 0.3f), x < -2 ? OTTONE : NERO);
        S q; q.p = ruota(riversa(s.p, {15.2f, 8.0f, 11.0f}, -0.30f), {15.2f, 8.0f, 11.0f}, 0.16f);
        q.u(q.cassa({15.2f, 8.0f, 11.0f}, {8.2f, 7.6f, 0.35f}, 0.2f), ACCIAIO); quadrante(q, {19.0f, 11.6f, 11.3f}, 2.7f, -1.1f);
        q.u(std::max(q.cilz({12.4f, 9.6f, 11.4f}, 0.35f, 4.4f, 0.1f), 9.4f - q.p.y), NERO); aggiungi(s, q);
    }
    if (!muta) for (int i = 0; i < 4; ++i) manopola(s, {c.x - 8.4f + 4.5f * static_cast<float>(i), 27.0f, z + 0.5f}, i == 1 ? 1.9f : 1.45f);
    // le valvole sopra, col filamento che arde; dopo restano gli zoccoli
    for (int i = 0; i < 4; ++i) {
        const float x = c.x - 8.2f + 5.4f * static_cast<float>(i), alto = i % 2 ? 5.2f : 6.4f;
        s.u(s.cily({x, 41.9f, -2.4f}, 0.7f, 1.75f, 0.2f), NERO);
        if (muta) { if (i == 2) { S q; q.p = s.p; q.u(q.asta({9.0f, 23.7f, 7.0f}, {13.0f, 23.7f, 5.4f}, 1.35f, 1.0f), CERAMICA); aggiungi(s, q); } continue; }
        // bulbo di vetro: la cupola argentata, il bagliore a mezza altezza, le griglie scure che si vedono in trasparenza
        const float h = s.p.y - 43.0f, bulbo = fondi(s.asta({x, 44.4f, -2.4f}, {x, 41.6f + alto, -2.4f}, 1.95f, 2.05f), s.palla({x, 42.6f + alto, -2.4f}, 1.75f), 0.8f);
        const bool viva = i == (accesa ? 1 : 2), griglia = std::abs(std::fmod(std::abs(s.p.x - x) + 0.2f, 0.95f) - 0.47f) > 0.33f;
        s.u(bulbo, h > alto - 1.7f ? ACCIAIO : h < 0.9f ? CERAMICA : griglia && !viva ? FERRO : h < alto - 2.9f ? viva ? LUCE : BRACE : RAME), s.u(s.cily({x, 42.8f, -2.4f}, 0.75f, 2.05f, 0.2f), NERO);
    }
    s.u(s.asta({10.6f, 41.0f, -6.6f}, {13.4f, 60.5f, -8.4f}, 0.42f, 0.24f), ACCIAIO), s.u(s.cily({10.6f, 41.6f, -6.6f}, 1.0f, 1.0f, 0.2f), NERO), s.u(s.palla({13.4f, 60.6f, -8.4f}, 0.62f), OTTONE);        // antenna
    // tasto, blocco, matita, cuffia
    if (!muta) { s.u(s.cassa({9.4f, 22.9f, 7.0f}, {2.6f, 0.4f, 1.5f}, 0.15f), NERO), s.u(s.asta({7.6f, 23.9f, 7.0f}, {11.0f, accesa ? 23.6f : 24.4f, 7.0f}, 0.34f), OTTONE), s.u(s.cily({11.2f, accesa ? 24.0f : 24.8f, 7.0f}, 0.35f, 1.05f, 0.15f), NERO); }
    s.u(s.cassa({-9.8f, 22.75f, 6.6f}, {4.2f, 0.25f, 2.7f}, 0.1f), OSSO); for (float x : {-11.8f, -10.4f, -9.0f}) s.u(s.cassa({x, 22.98f, 6.4f}, {0.14f, 0.10f, 1.9f}, 0.02f), FERRO); s.u(s.asta({-7.6f, 23.3f, 8.4f}, {-5.0f, 23.3f, 5.4f}, 0.32f, 0.16f), ORO);
    { const V k{-15.4f, 27.0f, 1.6f}; S q; q.p = attorno(s.p, k, 1.1f); q.u(std::max(q.anelloz(k, 4.2f, 0.42f), k.y - 1.0f - q.p.y), ACCIAIO); for (float x : {-4.2f, 4.2f}) q.u(q.cilx(k + V{x, -1.8f, 0}, 0.95f, 2.1f, 0.4f), NERO); aggiungi(s, q); }
    { const float a = s.p.y; s.u((std::hypot(s.p.x - 11.0f - 1.2f * std::sin(a * 0.3f), s.p.z + 9.3f) - 0.45f) * 0.8f + std::max(0.0f, a - 30.0f), NERO); }       // il cavo che scende dietro
}

// --- il forziere
static void corpo_forziere(S& s) {
    s.u(s.cassa({0, 19.6f, 0}, {13.6f, 17.0f, 11.0f}, 0.9f), VERDE);
    for (float x : {-10.6f, 10.6f}) for (float z : {-8.0f, 8.0f}) s.u(s.tornio({{0, 0}, {2.0f, 0}, {2.5f, 1.2f}, {1.7f, 2.8f}, {0, 2.8f}}, {x, 0, z}), FERRO);
    s.u(s.cassa({0, 36.4f, 0}, {14.6f, 1.0f, 12.0f}, 0.6f), VERDE), s.u(s.cassa({0, 35.0f, 0}, {14.0f, 0.42f, 11.4f}, 0.2f), OTTONE), s.u(s.cassa({0, 3.6f, 0}, {14.3f, 1.2f, 11.7f}, 0.5f), VERDE), s.u(s.cassa({0, 5.0f, 0}, {13.9f, 0.32f, 11.3f}, 0.15f), OTTONE);
}
static void battente(S& s) {                                                        // il battente chiuso, davanti; cernierato a sinistra
    s.u(s.cassa({0, 19.8f, 10.6f}, {11.2f, 13.6f, 1.6f}, 0.5f), VERDE);
    for (float x : {-1.0f, 1.0f}) s.u(s.cassa({x * 9.4f, 19.8f, 12.2f}, {0.28f, 11.8f, 0.22f}, 0.1f), OTTONE); for (float y : {-1.0f, 1.0f}) s.u(s.cassa({0, 19.8f + y * 11.8f, 12.2f}, {9.6f, 0.28f, 0.22f}, 0.1f), OTTONE);
    for (float x : {-1.0f, 1.0f}) for (float y : {-1.0f, 1.0f}) s.u(s.cilz({x * 9.4f, 19.8f + y * 11.8f, 12.3f}, 0.35f, 0.95f, 0.15f), OTTONE);
    const V r{-0.4f, 16.4f, 14.6f};                                                 // il volantino
    s.u(s.cilz({r.x, r.y, 13.0f}, 1.6f, 1.2f, 0.2f), ACCIAIO), s.u(s.anelloz(r, 4.2f, 0.62f), ACCIAIO), s.u(s.cilz(r, 0.7f, 1.35f, 0.3f), OTTONE);
    for (int i = 0; i < 5; ++i) { const float a = 0.3f + 2 * PI / 5 * static_cast<float>(i); s.u(s.asta(r, r + V{4.2f * std::sin(a), 4.2f * std::cos(a), 0}, 0.42f), ACCIAIO), s.u(s.palla(r + V{5.0f * std::sin(a), 5.0f * std::cos(a), 0}, 0.72f), OTTONE); }
    const V d{-0.4f, 26.6f, 12.4f};                                                 // il disco della combinazione, con le tacche
    s.u(s.cilz(d, 0.6f, 3.0f, 0.2f), NERO), s.u(s.cilz(d + V{0, 0, 0.7f}, 0.7f, 2.0f, 0.25f) + 0.10f * std::cos(std::atan2(s.p.x - d.x, s.p.y - d.y) * 18.0f), ACCIAIO);
    for (int i = 0; i < 12; ++i) { const float a = PI / 6 * static_cast<float>(i); s.u(s.asta(d + V{2.35f * std::sin(a), 2.35f * std::cos(a), 0.66f}, d + V{2.8f * std::sin(a), 2.8f * std::cos(a), 0.66f}, i % 3 ? 0.10f : 0.17f), OSSO); }
    s.u(s.cassa({d.x, d.y + 3.6f, 12.5f}, {0.3f, 0.55f, 0.3f}, 0.1f), ROSSO);
    s.u(s.cassa({6.2f, 26.6f, 12.3f}, {1.5f, 2.2f, 0.25f}, 0.4f), OTTONE), s.u(s.cilz({6.2f, 27.0f, 12.6f}, 0.2f, 0.42f, 0.05f), NERO), s.u(s.cassa({6.2f, 26.1f, 12.6f}, {0.18f, 0.7f, 0.2f}, 0.05f), NERO);        // la toppa
}
static void forziere(S& s, bool aperto) {
    corpo_forziere(s);
    for (float y : {10.6f, 28.8f}) s.u(s.cily({-12.0f, y, 11.6f}, 2.2f, 0.95f, 0.2f), ACCIAIO);
    if (!aperto) { s.via(s.cassa({0, 19.8f, 11.0f}, {11.7f, 14.1f, 0.6f}, 0.2f)); battente(s); return; }
    s.via(s.cassa({0, 19.8f, 5.0f}, {10.8f, 13.2f, 12.4f}, 0.3f));                  // vuoto, col ripiano e le guide dei chiavistelli
    s.u(s.cassa({0, 19.8f, -8.0f}, {10.8f, 13.2f, 0.4f}, 0.1f), NERO), s.u(s.cassa({0, 20.6f, 0.4f}, {10.8f, 0.5f, 8.4f}, 0.1f), ACCIAIO);
    for (float y : {12.0f, 19.8f, 27.6f}) s.u(s.cassa({11.2f, y, 9.8f}, {0.5f, 1.2f, 0.9f}, 0.1f), ACCIAIO);
    { S q; q.p = attorno(s.p, {-3.6f, 22.0f, 3.4f}, 0.35f); q.u(q.cassa({-3.6f, 21.6f, 3.4f}, {4.0f, 0.42f, 2.8f}, 0.1f), OSSO), q.u(q.cassa({-3.2f, 22.4f, 3.2f}, {3.6f, 0.35f, 2.6f}, 0.1f), PAGLIA); aggiungi(s, q); }
    { S q; q.p = attorno(s.p, {5.6f, 7.0f, 4.0f}, -0.5f); q.u(q.cassa({5.6f, 7.4f, 4.0f}, {3.2f, 0.9f, 2.2f}, 0.2f), CUOIO); aggiungi(s, q); }
    for (int i = 0; i < 4; ++i) { const V c{-6.0f + 5.2f * static_cast<float>(i) + 2.0f * caso(i, 1, 1), 0.34f, 15.0f + 3.4f * caso(i, 2, 5)}; S q; q.p = attorno(s.p, c, 2.6f * caso(i, 3, 7)); q.u(q.cassa(c, {2.5f, 0.14f, 1.8f}, 0.05f) - 0.10f * std::sin(q.p.x * 1.1f + static_cast<float>(i)), i % 2 ? OSSO : PAGLIA); aggiungi(s, q); }
    S q; q.p = attorno(s.p, {-12.0f, 0, 11.6f}, 1.92f); S b; b.p = q.p; battente(b);
    for (float y : {12.0f, 19.8f, 27.6f}) b.u(b.cilx({11.6f, y, 9.9f}, 1.6f, 0.75f, 0.2f), ACCIAIO);
    b.u(b.cassa({0, 19.8f, 8.9f}, {9.4f, 11.8f, 0.3f}, 0.2f), ACCIAIO); for (float y : {12.0f, 19.8f, 27.6f}) b.u(b.asta({-6.0f, y, 8.4f}, {9.6f, y, 8.4f}, 0.5f), OTTONE); b.u(b.cassa({0, 19.8f, 8.3f}, {1.0f, 9.6f, 0.4f}, 0.2f), FERRO);
    aggiungi(s, b);
}

// --- la carica: sei candelotti legati, filo, orologio, spia
static void carica(S& s, V c, bool spia) {
    S q; q.p = s.p - c;
    for (int i = 0; i < 6; ++i) { const float y = i < 3 ? 1.9f : i < 5 ? 4.9f : 7.7f, z = i < 3 ? -3.4f + 3.4f * static_cast<float>(i) : i < 5 ? -1.7f + 3.4f * static_cast<float>(i - 3) : 0.0f; if (i == 5) continue; q.u(q.cilx({0, y, z}, 7.4f, 1.78f, 0.35f), ROSSO), q.u(q.cilx({7.3f, y, z}, 0.35f, 1.55f, 0.1f), PAGLIA), q.u(q.cilx({-7.3f, y, z}, 0.35f, 1.55f, 0.1f), PAGLIA); }
    for (float x : {-4.6f, 4.8f}) q.u((fondi(fondi(q.cilx({x, 1.9f, -3.4f}, 0.75f, 2.1f, 0.1f), q.cilx({x, 1.9f, 3.4f}, 0.75f, 2.1f, 0.1f), 0.5f), fondi(q.cilx({x, 4.9f, -1.7f}, 0.75f, 2.1f, 0.1f), q.cilx({x, 4.9f, 1.7f}, 0.75f, 2.1f, 0.1f), 0.5f), 0.5f)), NERO);
    const V o{0.1f, 6.0f, 4.2f};                                                    // l'orologio guarda in avanti e in alto
    S w; w.p = riversa(q.p, o, 0.55f); w.u(w.cilz(o, 1.1f, 3.3f, 0.4f), OTTONE), w.u(w.cilz(o + V{0, 0, 1.0f}, 0.25f, 2.7f, 0.05f), OSSO); for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i); w.u(w.palla(o + V{2.1f * std::sin(a), 2.1f * std::cos(a), 1.25f}, 0.26f), NERO); }
    w.u(w.asta(o + V{0, 0, 1.4f}, o + V{1.5f, 0.9f, 1.4f}, 0.19f), NERO), w.u(w.asta(o + V{0, 0, 1.4f}, o + V{-0.4f, 2.0f, 1.4f}, 0.15f), ROSSO), w.u(w.palla(o + V{0, 3.7f, 0}, 0.75f), OTTONE); aggiungi(q, w);
    q.u(std::min(q.asta({-1.6f, 8.0f, 3.0f}, {-4.8f, 9.4f, 1.0f}, 0.30f), q.asta({-4.8f, 9.4f, 1.0f}, {-7.6f, 5.4f, 1.6f}, 0.30f)), ROSSO), q.u(std::min(q.asta({1.8f, 8.0f, 3.0f}, {5.4f, 9.2f, 0.6f}, 0.30f), q.asta({5.4f, 9.2f, 0.6f}, {7.6f, 5.2f, -1.4f}, 0.30f)), BLU);
    q.u(q.cily({4.6f, 7.1f, 2.4f}, 0.5f, 0.95f, 0.1f), NERO), q.u(q.palla({4.6f, 8.1f, 2.4f}, 0.92f), spia ? VAMPA : SANGUE);
    aggiungi(s, q);
}
// --- le munizioni: casse di legno coi ferri, bossoli da cannone in piedi, un telo tirato da una parte. stato: 0 da sole, 1 e 2 con la carica
static void munizionamento(S& s, int stato) {
    auto cassa = [&](V c, V h, float giro_, Mat colore) {
        S q; q.p = attorno(s.p, c, giro_) - c; if (const float d = q.cassa({0, 0, 0}, h + V{1.5f, 1.0f, 1.5f}); d > 2.0f) { s.lontano(d); return; }
        q.u(q.cassa({0, 0, 0}, h, 0.35f), LEGNOX); q.via(q.cassa({0, 0, 0}, {h.x + 1, 0.15f, h.z + 0.4f}, 0.05f) + (std::abs(q.p.z) < h.z - 0.5f ? 9.0f : 0.0f));
        for (float x : {-0.62f, 0.62f}) q.u(q.cassa({x * h.x, 0, 0}, {1.0f, h.y + 0.35f, h.z + 0.35f}, 0.15f), FERRO);
        for (float x : {-1.0f, 1.0f}) { q.u(q.asta({x * (h.x + 1.1f), 0.8f, -2.0f}, {x * (h.x + 1.1f), 0.8f, 2.0f}, 0.45f), PAGLIA); for (float z : {-2.0f, 2.0f}) q.u(q.cassa({x * (h.x + 0.5f), 0.9f, z}, {0.7f, 0.7f, 0.5f}, 0.1f), LEGNOY); }
        q.u(q.cassa({0, h.y * 0.12f, h.z + 0.12f}, {h.x * 0.36f, h.y * 0.40f, 0.14f}, 0.05f), colore); for (float x : {-0.18f, 0.0f, 0.18f}) q.u(q.asta({x * h.x, -h.y * 0.12f, h.z + 0.3f}, {x * h.x, h.y * 0.34f, h.z + 0.3f}, 0.30f, 0.18f), NERO);       // l'etichetta: tre proiettili
        aggiungi(s, q);
    };
    cassa({-1.6f, 5.2f, -1.5f}, {17.0f, 5.0f, 8.0f}, 0.0f, ORO), cassa({-3.6f, 15.4f, -2.4f}, {14.5f, 4.9f, 7.2f}, 0.09f, ROSSO), cassa({-5.4f, 24.6f, -2.8f}, {10.4f, 4.0f, 6.2f}, -0.14f, ORO);
    for (int i = 0; i < 4; ++i) {                                                   // bossoli da ottantotto
        const V c{i < 3 ? 13.6f + 1.4f * static_cast<float>(i % 2) - 0.6f * static_cast<float>(i) : 9.2f, 0, i < 3 ? -3.4f + 5.4f * static_cast<float>(i) : 10.6f}; const float k = i == 3 ? 0.80f : 1.0f; S q; q.p = (s.p - c) * (1.0f / k);
        S w; w.p = q.p; const float d = q.cily({0, 13.0f, 0}, 13.5f, 3.4f); if (d > 2.0f) { s.lontano(d * k); continue; }
        w.u(w.tornio({{0, 0}, {2.7f, 0}, {2.7f, 0.7f}, {2.3f, 1.0f}, {2.3f, 15.0f}, {1.95f, 17.0f}, {0, 17.0f}}), OTTONE), w.u(w.tornio({{0, 16.6f}, {1.9f, 16.6f}, {1.9f, 19.0f}, {1.5f, 22.4f}, {0.7f, 25.2f}, {0, 25.8f}}), FERRO), w.u(w.anello({0, 17.6f, 0}, 1.8f, 0.36f), RAME), w.u(w.anello({0, 20.0f, 0}, 1.72f, 0.42f), ORO);
        w.d *= k; aggiungi(s, w);
    }
    { // il telo, buttato sull'angolo di dietro
        const float g = 0.55f * std::sin(s.p.x * 0.75f + 0.5f * std::sin(s.p.y * 0.4f)) + 0.5f * (rumore(s.p * 0.4f) - 0.5f);
        S q; q.p = s.p; float t = std::min(q.cassa({-6.2f, 24.9f, -3.4f}, {10.9f, 4.5f, 6.2f}, 1.2f), q.cassa({-6.4f, 15.0f, -4.4f}, {14.2f, 7.2f, 6.0f}, 1.2f)) - 0.95f - 0.4f * g;
        t = std::max(t, std::max(s.p.x + 7.5f + 0.35f * s.p.z + 1.2f * g, 9.5f + 1.6f * g + 0.25f * s.p.x - s.p.y)); s.u(t * 0.7f, TELA);
    }
    if (stato) carica(s, {1.4f, 20.4f, 2.0f}, stato == 2);
}

// --- il gruppo elettrogeno: motore, volano, dinamo, serbatoio, marmitta. stato: 0 e 1 gira, 2 fermo
static void generatore(S& s, int stato) {
    const bool fermo = stato == 2; const float giro_ = stato == 1 ? PI / 6 : 0.0f;
    for (float z : {-6.8f, 6.8f}) s.u(s.cassa({0, 1.5f, z}, {18.6f, 1.5f, 1.4f}, 0.3f), FERRO); for (float x : {-15.0f, 0.0f, 15.0f}) s.u(s.cassa({x, 2.4f, 0}, {1.4f, 0.9f, 7.4f}, 0.2f), FERRO);
    // blocco motore, a destra di chi guarda, con le alette
    s.u(s.cassa({6.8f, 9.6f, 0}, {7.6f, 6.6f, 5.8f}, 0.7f), ELMO), s.u(s.cassa({6.8f, 4.4f, 0}, {8.2f, 1.6f, 6.4f}, 0.4f), FERRO);
    for (int i = 0; i < 3; ++i) { const float x = 2.4f + 4.4f * static_cast<float>(i); s.u(s.cily({x, 20.4f, 0}, 4.6f, 1.75f, 0.2f), FERRO); for (float y : {17.4f, 19.0f, 20.6f, 22.2f, 23.8f}) s.u(s.cily({x, y, 0}, 0.28f, 2.35f + (y > 23 ? 0.3f : 0.0f), 0.1f), ACCIAIO); s.u(s.asta({x, 25.0f, 0}, {x, 26.8f, 0}, 0.62f, 0.4f), CERAMICA); if (i) s.u(s.asta({x - 4.4f, 27.0f, 0}, {x, 27.0f, 0}, 0.30f), NERO); }
    // scarico: collettore, marmitta, camino
    s.u(s.asta({2.4f, 16.8f, -4.6f}, {11.2f, 16.8f, -4.6f}, 1.15f), RUGGINE), s.u(s.asta({11.2f, 16.8f, -4.6f}, {15.6f, 24.0f, -4.6f}, 1.15f), RUGGINE), s.u(s.asta({15.6f, 24.0f, -4.6f}, {15.6f, 30.0f, -4.6f}, 2.3f), RUGGINE), s.u(s.asta({15.6f, 31.5f, -4.6f}, {15.6f, 38.0f, -4.6f}, 0.95f), RUGGINE);
    if (!fermo) { S q; q.p = ruota(s.p, {14.6f, 38.6f, -4.6f}, stato ? 0.75f : 0.45f); q.u(q.cily({15.6f, 38.6f, -4.6f}, 0.2f, 1.35f, 0.1f), FERRO); aggiungi(s, q); } else s.u(s.cily({15.6f, 38.9f, -4.6f}, 0.2f, 1.35f, 0.1f), FERRO);
    // volano davanti, coi raggi
    const V v{6.8f, 10.6f, 7.8f}; s.u(s.cilz(v, 1.0f, 1.8f, 0.3f), ACCIAIO), s.u(std::max(s.cilz(v, 1.15f, 6.3f, 0.3f), 4.9f - std::hypot(s.p.x - v.x, s.p.y - v.y)), ROSSO);
    for (int i = 0; i < 6; ++i) { const float a = giro_ + PI / 3 * static_cast<float>(i); s.u(s.asta(v, v + V{5.2f * std::sin(a), 5.2f * std::cos(a), 0}, 0.62f), ROSSO); } s.u(s.palla(v + V{5.6f * std::sin(giro_ + 0.5f), 5.6f * std::cos(giro_ + 0.5f), 1.3f}, 0.55f), OSSO);
    // dinamo a sinistra: carcassa a costole, scudo forato, morsettiera
    s.u(s.cilx({-9.2f, 10.0f, 0}, 6.4f, 5.9f, 0.6f), ELMO); for (float x : {-13.2f, -11.0f, -8.8f, -6.6f}) s.u(s.cilx({x, 10.0f, 0}, 0.42f, 6.35f, 0.2f), ELMO); s.u(s.cilx({-15.9f, 10.0f, 0}, 0.7f, 5.0f, 0.3f), ACCIAIO), s.u(s.cilx({-16.8f, 10.0f, 0}, 0.8f, 1.6f, 0.3f), FERRO), s.u(s.cilx({-1.8f, 10.0f, 0}, 1.4f, 2.2f, 0.2f), ACCIAIO);
    for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i); s.via(s.cilx({-16.6f, 10.0f + 3.4f * std::cos(a), 3.4f * std::sin(a)}, 0.6f, 0.85f, 0.1f)); }
    for (float z : {-4.0f, 4.0f}) s.u(s.cassa({-9.2f, 3.6f, z}, {5.0f, 1.2f, 1.2f}, 0.2f), FERRO);
    // quadretto con strumento e spia, sopra la dinamo
    s.u(s.cassa({-9.2f, 20.0f, 0}, {5.6f, 4.4f, 3.0f}, 0.5f), ELMO), s.u(s.cassa({-9.2f, 16.0f, 0}, {3.6f, 0.9f, 2.4f}, 0.2f), FERRO); quadrante(s, {-11.6f, 21.0f, 3.1f}, 2.1f, fermo ? -1.1f : stato ? 0.55f : 0.35f); quadrante(s, {-6.8f, 21.0f, 3.1f}, 2.1f, fermo ? -1.1f : stato ? 0.1f : 0.25f);
    s.u(s.palla({-9.2f, 17.6f, 3.2f}, 0.85f), fermo ? SANGUE : LUCE); for (float x : {-12.4f, -6.0f}) s.u(s.cilz({x, 17.6f, 3.2f}, 0.4f, 0.6f, 0.1f), NERO);
    s.u(std::min(s.asta({-14.8f, 19.0f, -1.0f}, {-18.0f, 12.0f, -4.0f}, 0.62f), s.asta({-18.0f, 12.0f, -4.0f}, {-18.6f, 0.8f, -7.0f}, 0.62f)), NERO);
    // serbatoio e rubinetto del carburante
    s.u(s.cilx({4.4f, 33.0f, 0}, 7.2f, 3.6f, 0.9f), ROSSO), s.u(s.cily({7.4f, 37.0f, 0}, 0.7f, 1.35f, 0.2f), OTTONE); for (float x : {-0.6f, 9.4f}) s.u(s.cilx({x, 33.0f, 0}, 0.5f, 3.85f, 0.15f), FERRO), s.u(s.asta({x, 29.6f, 0}, {x, 25.0f, -4.6f}, 0.6f), FERRO);
    s.u(std::min(s.asta({-2.0f, 30.0f, 2.0f}, {-2.0f, 24.0f, 4.2f}, 0.42f), s.asta({-2.0f, 24.0f, 4.2f}, {1.4f, 15.0f, 5.4f}, 0.42f)), RAME);
    { const V r{-2.0f, 25.6f, 4.2f}; s.u(s.cily(r, 0.9f, 0.95f, 0.2f), OTTONE), s.u(fermo ? s.asta(r + V{0, 0, 0.9f}, r + V{3.0f, 0, 0.9f}, 0.5f) : s.asta(r + V{0, 0, 0.9f}, r + V{0, 3.0f, 0.9f}, 0.5f), ORO); }
    if (fermo) {                                                                    // olio per terra, un cofano appoggiato, cinghia che pende
        const float o = std::hypot((s.p.x - 3.0f) / 12.0f, (s.p.z - 9.0f) / 6.0f) + 0.5f * (rumore({s.p.x * 0.3f, 2, s.p.z * 0.3f}) - 0.5f); s.u(std::max((o - 1.0f) * 5.0f, std::abs(s.p.y) - 0.25f) * 0.7f, NERO);
        S q; q.p = riversa(s.p, {-8.6f, 5.4f, 10.4f}, -0.34f); q.u(q.cassa({-8.6f, 5.4f, 10.4f}, {5.6f, 5.0f, 0.4f}, 0.3f), ELMO); for (float y : {2.6f, 4.4f, 6.2f, 8.0f}) q.u(q.cassa({-8.6f, y, 10.9f}, {3.8f, 0.35f, 0.25f}, 0.1f), NERO); aggiungi(s, q);
    }
}

// --- la coltura: un cilindro di vetro pieno, con dentro qualcosa che cresce. Il vetro e' ACQUA; ciò che si vede oltre lo dice coltura_dentro
constexpr float VETRO0 = 8.6f, VETRO1 = 46.0f, RAGGIO = 8.3f;
static bool vetro(int k) { return k >= 314 && k <= 317; }
static float scheggiato(const S& s) { const float a = s.ang(); return 12.0f + 2.8f * std::sin(a * 3.0f + 0.7f) + 3.2f * std::abs(std::fmod(a * 2.7f + 9.0f, 1.0f) - 0.5f) * 2.0f + 2.0f * std::sin(a * 7.0f); }
static void coltura(S& s, bool rotta) {
    s.u(s.tornio({{0, 0}, {10.6f, 0}, {10.9f, 1.0f}, {10.4f, 2.0f}, {9.4f, 2.6f}, {9.4f, 6.2f}, {10.2f, 7.0f}, {10.2f, 8.4f}, {9.2f, 8.9f}, {0, 8.9f}}), ACCIAIO);
    for (int i = 0; i < 8; ++i) { const float a = PI / 4 * static_cast<float>(i) + PI / 8; s.u(s.palla({10.4f * std::sin(a), 7.7f, 10.4f * std::cos(a)}, 0.55f), OTTONE); }
    s.u(s.cassa({0, 4.4f, 9.4f}, {4.4f, 1.7f, 0.7f}, 0.3f), ELMO); for (float x : {-2.7f, 0.0f, 2.7f}) s.u(s.palla({x, 4.4f, 10.3f}, 0.62f), rotta ? NERO : x < 0 ? VAMPA : LUCE);
    // il coperchio, con la valvola e i tubi
    if (!rotta) s.u(s.cily({0, (VETRO0 + VETRO1) * 0.5f, 0}, (VETRO1 - VETRO0) * 0.5f, RAGGIO, 0.1f), ACQUA);
    else { const float r = std::abs(s.rho() - RAGGIO + 0.3f) - 0.35f; s.u(std::max(r, std::max(VETRO0 - 0.5f - s.p.y, s.p.y - scheggiato(s))) * 0.55f, CERAMICA); s.u(std::max(s.cily({0, 9.6f, 0}, 1.0f, 7.9f, 0.1f) - 0.10f * std::sin(s.p.x * 1.4f), 0.0f) + 0.02f, GEMMAV); }
    s.u(s.tornio({{0, 45.4f}, {9.2f, 45.4f}, {10.0f, 46.2f}, {10.0f, 48.0f}, {8.8f, 49.0f}, {5.0f, 51.4f}, {2.4f, 52.2f}, {0, 52.2f}}), ACCIAIO); s.u(s.anello({0, 47.1f, 0}, 10.0f, 0.5f), OTTONE);
    s.u(s.cily({0, 53.4f, 0}, 1.4f, 1.1f, 0.2f), FERRO), s.u(s.anello({0, 55.0f, 0}, 2.7f, 0.48f), ROSSO); for (int i = 0; i < 3; ++i) { const float a = 2 * PI / 3 * static_cast<float>(i); s.u(s.asta({0, 55.0f, 0}, {2.7f * std::sin(a), 55.0f, 2.7f * std::cos(a)}, 0.32f), ROSSO); }
    for (float x : {-1.0f, 1.0f}) s.u(std::min(s.asta({x * 5.6f, 50.4f, -3.0f}, {x * 9.6f, 53.0f, -6.6f}, 0.72f), std::min(s.asta({x * 9.6f, 53.0f, -6.6f}, {x * 10.4f, 44.0f, -8.0f}, 0.72f), s.asta({x * 10.4f, 44.0f, -8.0f}, {x * 9.6f, 3.0f, -8.0f}, 0.72f))), x < 0 ? RAME : NERO);
    for (float a : {PI / 4, 3 * PI / 4, 5 * PI / 4, 7 * PI / 4}) s.u(s.asta({9.4f * std::sin(a), 8.6f, 9.4f * std::cos(a)}, {9.4f * std::sin(a), 46.0f, 9.4f * std::cos(a)}, 0.5f), ACCIAIO);        // le quattro colonnine
    quadrante(s, {4.6f, 49.4f, 6.8f}, 1.7f, rotta ? -1.1f : 0.4f);
    if (rotta) {
        const float o = std::hypot((s.p.x - 1.0f) / 16.0f, (s.p.z - 6.5f) / 9.5f) + 0.55f * (rumore({s.p.x * 0.26f, 3, s.p.z * 0.26f}) - 0.5f); s.u(std::max((o - 1.0f) * 6.0f, std::abs(s.p.y) - 0.28f) * 0.7f, GEMMAV);
        for (int i = 0; i < 9; ++i) { const float x = -13.0f + 26.0f * caso(i, 1, 4), z = 9.5f + 7.0f * caso(i, 2, 4); S q; q.p = attorno(s.p, {x, 0.5f, z}, 6.0f * caso(i, 5, 4)); q.u(q.cassa({x, 0.55f, z}, {1.5f * (0.4f + caso(i, 3, 4)), 0.4f, 0.6f}, 0.05f), CERAMICA); aggiungi(s, q); }
        s.u(fondi(s.uovo({1.0f, 12.0f, 1.0f}, {4.6f, 2.6f, 3.8f}), s.asta({2.0f, 12.0f, 2.0f}, {4.0f, 11.0f, 6.8f}, 1.4f, 0.8f), 1.6f) - 0.4f * rumore(s.p * 0.9f), COPRICAPO);
        for (int i = 0; i < 4; ++i) {                                                // le radici scavalcano il bordo e pendono, ognuna per conto suo
            const float x = -3.4f + 2.3f * static_cast<float>(i), alto = 11.6f + 1.6f * caso(i, 7, 7), giu = 1.2f + 6.0f * caso(i, 8, 1), via_ = 2.4f * (caso(i, 9, 3) - 0.5f);
            const V a{x * 0.5f, 11.0f, 3.6f}, b{x, alto, 8.4f}, c{x + via_, 0.55f * alto + 0.45f * giu, 10.6f}, d{x + 0.2f * via_, giu, 11.8f};
            s.u(fondi(fondi(s.asta(a, b, 1.15f, 1.0f), s.asta(b, c, 1.0f, 0.78f), 0.9f), s.asta(c, d, 0.78f, 0.38f), 0.9f) - 0.10f * std::sin(s.p.y * 2.6f), COPRICAPO);
        }
    }
}
// Un groviglio pallido: un bulbo a lobi con radici che ondeggiano, e bolle che salgono
static void coltura_dentro(int k, S& s) {
    const float f = 2 * PI / 3 * static_cast<float>(k - 314); const V p = s.p;
    const V c{0.5f * std::sin(f), 31.0f + 0.5f * std::cos(f), 0};
    float b = fondi(s.uovo(c, {3.7f, 4.8f, 3.4f}), s.uovo(c + V{0, 5.0f, -0.4f}, {2.7f, 3.0f, 2.7f}), 1.8f);
    for (int i = 0; i < 5; ++i) { const float a = 2 * PI / 5 * static_cast<float>(i) + 0.4f; b = fondi(b, s.palla(c + V{3.0f * std::sin(a), 1.6f * std::sin(a * 2.0f), 2.8f * std::cos(a)}, 1.75f), 1.0f); }
    s.u((b - 0.35f * std::sin(p.y * 2.1f + 2.0f * s.ang())) * 0.75f, COPRICAPO);
    for (int i = 0; i < 7; ++i) {
        const float a = 2 * PI / 7 * static_cast<float>(i), l = 11.0f + 5.0f * caso(i, 4, 4), t = cl((c.y - 2.0f - p.y) / l, 0, 1), o = 1.7f + 2.8f * t, q = 1.1f * std::sin(t * 6.0f - f + a * 2.0f) * t;
        const float x = o * std::sin(a) + q * std::cos(a), z = o * std::cos(a) - q * std::sin(a), r = 0.85f - 0.55f * t;
        s.u(std::max(std::hypot(p.x - x, p.z - z) - r, std::max(p.y - c.y + 1.0f, c.y - 2.0f - l - p.y)) * 0.65f, COPRICAPO);
    }
    s.u(s.palla(c + V{1.4f, 1.0f, 3.3f}, 0.95f), OSSO), s.u(s.palla(c + V{1.55f, 1.0f, 4.0f}, 0.5f), NERO);      // e guarda fuori
    for (int i = 0; i < 9; ++i) { const float a = 2.4f * static_cast<float>(i), h = std::fmod(caso(i, 1, 2) + f / (2 * PI), 1.0f), y = VETRO0 + 2.0f + (VETRO1 - VETRO0 - 5.0f) * h, r = 5.4f + 1.4f * caso(i, 5, 2); s.u(s.palla({r * std::sin(a) + 0.4f * std::sin(y), y, r * std::cos(a)}, 0.45f + 0.35f * caso(i, 3, 2)), CERAMICA); }
}

// --- il prigioniero: un aviatore, giubba di cuoio col collo di pelo, sciarpa. stato: 0 a testa bassa, 1 la alza, 2 libero, in piedi, che saluta
static const uomini::Ossa& scheletro(int stato) {
    static const std::array<uomini::Ossa, 3> tutti = [] {
        std::array<uomini::Ossa, 3> v;
        for (int k = 0; k < 3; ++k) {
            uomini::Posa q; q.copricapo = false, q.fondina = false, q.volato.o = {0, -90, 0};
            for (std::size_t i = 0; i < 2; ++i) {
                const float x = i ? 1.0f : -1.0f;
                if (k < 2) {
                    q.bacino = {0, 16.2f, -1.6f}, q.giro_bacino = {0, -0.04f, 0}, q.giro_torace = {k ? 0.10f : 0.0f, k ? 0.02f : 0.20f, k ? 0.05f : 0.0f}, q.giro_testa = k ? V{-0.18f, -0.10f, 0.08f} : V{0.12f, 0.52f, -0.10f};
                    q.piede[i] = {x * 4.6f, 0, 9.2f + (i && k ? 1.4f : 0.0f)}, q.giro_piede[i] = {x * 0.18f, 0, 0}, q.polo[i] = {x * 0.12f, 1.0f, 0.7f};
                    q.mano[i] = uomini::pende(i, {x * 2.4f, 16.6f, -9.8f}, 0.1f, {x, 0.1f, -0.5f}); q.mano[i].forma = uomini::PUGNO;
                } else {
                    q.bacino = {-3.2f, 23.7f, 1.0f}, q.piede[i] = {-3.2f + x * 3.8f, 0, 1.2f + x * 0.6f}, q.giro_testa = {0.10f, -0.03f, 0};
                    if (i) q.mano[i] = uomini::pende(i, {-3.2f + 8.9f, 20.3f, 1.4f}, 0.05f, {0.12f, 0, -1});
                    else { uomini::Mano m; m.forma = uomini::TESA; m.f.y = norm({0.62f, 0.72f, 0.18f}); m.f.z = norm(uomini::cross(V{0, 0, -1}, m.f.y)); m.f.x = uomini::cross(m.f.y, m.f.z); m.f.o = {-9.4f, 40.0f, 3.8f}; m.gomito = {-1.0f, -0.35f, -0.1f}; q.mano[i] = m; }
                }
            }
            v[static_cast<std::size_t>(k)] = uomini::monta(q);
        }
        return v;
    }();
    return tutti[static_cast<std::size_t>(stato)];
}
static void prigioniero(S& s, int stato) {
    const uomini::Ossa& k = scheletro(stato); const V p = s.p; const bool legato = stato < 2;
    // la sedia
    { S q; q.p = legato ? p : attorno(p, {9.0f, 0, -4.0f}, 0.5f) - V{9.0f, 0, -4.0f};
        q.u(q.cassa({0, 11.4f, -1.4f}, {7.0f, 0.95f, 6.8f}, 0.4f), LEGNOX); for (float x : {-5.9f, 5.9f}) { q.u(q.asta({x, 0.4f, 4.4f}, {x, 10.8f, 4.0f}, 0.90f), LEGNOY); q.u(q.asta({x, 0.4f, -8.0f}, {x, 29.0f, -8.4f}, 0.90f), LEGNOY); q.u(q.asta({x, 5.0f, 4.2f}, {x, 5.0f, -7.9f}, 0.55f), LEGNOZ); }
        q.u(q.asta({-5.9f, 6.4f, 4.2f}, {5.9f, 6.4f, 4.2f}, 0.55f), LEGNOX); for (float y : {17.0f, 22.0f, 27.4f}) q.u(q.cassa({0, y, -8.3f}, {5.9f, y > 27 ? 1.5f : 0.9f, 0.45f}, 0.3f), LEGNOX); aggiungi(s, q); }
    if (legato) {                                                                   // la corda: tre giri al petto, due alle caviglie
        const float a = std::sin(p.x * 0.9f) * 0.25f; for (float y : {22.6f, 24.0f, 25.5f}) { const float r = (std::hypot(p.x / 9.3f, (p.z + 3.2f) / 6.7f) - 1.0f) * 6.7f; s.u((std::hypot(r, p.y - y - a - 0.10f * p.z) - 0.62f) * 0.75f + 0.08f * std::sin((p.x + p.z) * 3.4f), PAGLIA); }
        for (std::size_t i = 0; i < 2; ++i) { const V c = k.caviglia[i]; for (float y : {1.4f, 2.7f}) s.u(s.anello({c.x, c.y + y, c.z + 0.2f}, 2.4f, 0.48f), PAGLIA); }
        s.u(s.asta(k.caviglia[0] + V{2.2f, 2.0f, 0.6f}, k.caviglia[1] + V{-2.2f, 2.0f, 0.6f}, 0.48f), PAGLIA), s.u(s.uovo({0, 16.8f, -10.0f}, {3.4f, 1.8f, 1.7f}), PAGLIA);
    } else for (int i = 0; i < 4; ++i) { const float b = 1.5f * static_cast<float>(i); s.u((std::hypot(std::hypot(p.x - 6.0f - 0.8f * std::cos(b), p.z - 7.6f - 0.7f * std::sin(b)) - 2.2f - 0.35f * static_cast<float>(i % 3), p.y - 0.5f - 0.35f * static_cast<float>(i)) - 0.5f), PAGLIA); }
    uomini::T t; t.p = p; S w, pezzo; w.p = pezzo.p = p;
    if (const float d = w.palla(k.tes.o, 5.6f); d > 1.5f) t.lontano(d); else uomini::testa(t, k, 0);
    if (const V h = k.tes.dentro(p); len(h) < 6.0f) {                              // gli occhi: chiari quando guarda, una riga d'ombra quando è a testa bassa
        S o; o.p = h;
        for (float x : {-1.0f, 1.0f}) {
            if (stato) pezzo.u(o.uovo({x * 1.28f, 0.0f, 2.92f}, {0.60f, 0.25f, 0.40f}), CERAMICA), pezzo.u(o.palla({x * 1.22f, 0.02f, 3.20f}, 0.26f), NERO), pezzo.u(o.asta({x * 0.72f, 0.36f, 3.12f}, {x * 1.86f, 0.30f, 2.78f}, 0.15f), CUOIO); else pezzo.u(o.asta({x * 0.8f, -0.05f, 3.05f}, {x * 1.8f, -0.02f, 2.75f}, 0.17f), CUOIO);
            pezzo.u(o.asta({x * 0.72f, 0.98f, 3.12f}, {x * 2.0f, 0.95f, 2.62f}, 0.24f, 0.16f), CAPELLI);
        }
        pezzo.u(o.asta({-0.62f, -2.25f, 3.20f}, {0.62f, -2.25f, 3.20f}, 0.16f), COTTO);
    }
    const V u = k.tor.dentro(p), b = k.bac.dentro(p); S e; e.p = u; S g; g.p = b;
    float petto = fondi(e.uovo({0, 5.9f, 0.45f}, {5.9f, 6.2f, 4.25f}), std::min(e.asta({0, 9.7f, -0.25f}, {-5.6f, 8.9f, -0.25f}, 2.55f, 2.25f), e.asta({0, 9.7f, -0.25f}, {5.6f, 8.9f, -0.25f}, 2.55f, 2.25f)), 3.4f);
    petto = fondi(fondi(petto, e.uovo({0, 1.0f, 0.35f}, {5.35f, 4.3f, 3.95f}), 3.0f), g.uovo({0, 0.8f, 0}, {5.4f, 4.6f, 4.1f}), 2.4f);
    float cuoio = petto - 0.55f * uomini::pieghe({u.x * 1.35f, u.y + 0.25f * std::abs(u.x), u.z}, 0.48f, 3);
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.spalla[i], c = k.gomito[i], z = k.polso[i], l = k.f[uomini::BRACCIO + i].dentro(p), m = k.f[uomini::AVAMBRACCIO + i].dentro(p); const float su = w.asta(a, c, 2.65f, 2.2f), giu = w.asta(c, z, 2.2f, 1.6f);
        const float su_ = su > 1.2f ? su - 0.3f : su - 0.8f * (0.5f + 0.7f * uomini::liscia(3.0f, 8.0f, l.y)) * uomini::pieghe(l, 0.78f, 11.0f + static_cast<float>(i)), giu_ = giu > 1.2f ? giu - 0.3f : giu - 0.8f * uomini::pieghe(m, 0.84f, 31.0f + static_cast<float>(i));
        cuoio = fondi(cuoio, fondi(su_, giu_, 0.9f), 1.6f); pezzo.u(std::max(w.asta(c, z, 2.3f, 1.85f), std::abs(m.y - 6.4f) - 0.7f) * 0.9f, MANTO);      // polsini di maglia
        if (const float d = w.palla(k.f[uomini::MANO + i].o, 4.6f); d > 1.0f) t.lontano(d); else uomini::mano(t, k, i);
    }
    pezzo.u(std::max(cuoio, 0.2f - b.y) * 0.78f, CUOIO);
    pezzo.u(std::max(petto - 0.5f, std::abs(b.y - 0.9f) - 0.95f) * 0.85f, MANTO);       // l'orlo di maglia
    pezzo.u(std::max(petto - 0.62f, std::max(std::max(std::abs(u.x) - 0.20f, 0.2f - b.y), std::max(-u.z, u.y - 10.6f))) * 0.85f, ACCIAIO);       // la lampo
    for (float x : {-1.0f, 1.0f}) pezzo.u(std::max(petto - 0.5f, e.cassa({x * 3.2f, 5.4f, 4.6f}, {1.6f, 0.28f, 3.0f}, 0.1f)) * 0.85f, NERO);        // tagli delle tasche
    { const float c = std::hypot(std::hypot(u.x / 1.15f, u.z - 0.1f) - 3.0f, (u.y - 11.6f - 0.16f * u.z) * 0.62f) - 1.15f; pezzo.u((std::max(c, 1.0f - std::hypot(u.x, u.z - 5.2f) * 0.9f) - 0.45f * rumore(u * 1.9f)) * 0.8f, OSSO); }       // collo di pelo
    pezzo.u(w.asta(k.tor.fuori({0, 9.8f, 0}), k.tes.fuori({0, -1.4f, -0.9f}), 2.15f, 1.95f), PELLE), pezzo.u(std::min(e.uovo({0, 10.8f, 2.7f}, {1.8f, 1.3f, 1.2f}), e.asta({0.4f, 10.2f, 3.5f}, {1.3f, 6.6f, 4.9f}, 0.95f, 0.75f)), CERAMICA);       // e la sciarpa di seta
    for (std::size_t i = 0; i < 2; ++i) {
        const V a = k.anca[i], c = k.ginocchio[i], z = k.caviglia[i], f = k.f[uomini::PIEDE + i].dentro(p), l = k.f[uomini::COSCIA + i].dentro(p), m = k.f[uomini::STINCO + i].dentro(p);
        const float su = w.asta(a, c, 3.45f, 2.80f), giu = w.asta(c, z, 2.75f, 2.2f), pie = std::max(std::max(std::abs(f.x) - 2.4f, std::abs(f.y - 1.6f) - 2.2f), std::abs(f.z - 1.6f) - 6.0f); if (const float d = std::min(std::min(su, giu), pie); d > 2.0f) { pezzo.lontano(d - 0.7f); continue; }
        const float su_ = su > 2.0f ? su - 1.0f : su - 0.8f * uomini::pieghe(l, 0.60f, 51.0f + static_cast<float>(i)), giu_ = std::max(giu - (giu > 1.4f ? 0.2f : 0.75f * uomini::pieghe(m, 0.85f, 71.0f + static_cast<float>(i))), m.y - 6.4f);
        pezzo.u(fondi(su_, giu_, 1.0f) * 0.78f, CALZONI);
        S o; o.p = f; float st = std::max(w.asta(c + (z - c) * 0.5f, z, 2.45f, 1.85f), 5.8f - m.y), tom = fondi(o.uovo({0, 1.55f, -0.7f}, {1.62f, 1.75f, 1.95f}), o.asta({0, 1.95f, 0.4f}, {0, 1.05f, 3.4f}, 1.35f, 1.12f), 1.2f); tom = fondi(tom, o.uovo({0, 1.0f, 3.55f}, {1.62f, 1.12f, 2.05f}), 0.9f);
        pezzo.u(std::max(fondi(st, tom, 1.0f), 0.35f - f.y) * 0.88f, STIVALE), pezzo.u(o.cassa({0, 0.32f, 1.2f}, {1.55f, 0.32f, 3.9f}, 0.3f), NERO);
    }
    aggiungi(s, t), aggiungi(s, pezzo);
}

// --- cose da raccogliere
static void dispaccio(S& s) {                                                       // una cartella di cuoio col foglio che spunta e la ceralacca
    S q; q.p = riversa(s.p, {0, 0.6f, 0}, 0.42f);
    q.u(q.cassa({0, 5.6f, -0.3f}, {8.2f, 5.0f, 0.75f}, 0.5f), CUOIO), q.u(q.cassa({0.6f, 8.2f, 0.0f}, {6.6f, 4.6f, 0.18f}, 0.05f), OSSO); for (float y : {11.6f, 10.7f}) q.u(q.cassa({y > 11 ? -0.6f : 0.6f, y, 0.28f}, {y > 11 ? 4.2f : 5.2f, 0.17f, 0.12f}, 0.02f), FERRO);
    q.u(q.cassa({0, 4.7f, 0.75f}, {8.0f, 4.2f, 0.45f}, 0.4f), CUOIO), q.u(q.cassa({0, 4.7f, 1.2f}, {0.9f, 4.4f, 0.25f}, 0.1f), SCUROY), q.u(q.cassa({0, 6.4f, 1.5f}, {1.4f, 1.0f, 0.25f}, 0.2f), OTTONE);
    for (float x : {-1.0f, 1.0f}) q.u(q.cassa({x * 7.4f, 1.3f, 1.1f}, {0.9f, 0.9f, 0.35f}, 0.2f), OTTONE); q.u(q.cilz({4.6f, 6.0f, 1.45f}, 0.45f, 2.0f, 0.3f) - 0.25f * rumore(q.p * 1.2f), ROSSO), q.u(q.anelloz({4.6f, 6.0f, 1.95f}, 1.1f, 0.18f), ROSSO);
    aggiungi(s, q);
}
static void combinazione(S& s) {                                                    // un cartoncino piegato con quattro numeri, legato a una targhetta
    S q; q.p = riversa(s.p, {0, 0.4f, 0}, 0.40f); q.u(q.cassa({0, 4.6f, 0}, {5.4f, 4.2f, 0.22f}, 0.1f), OSSO), q.u(q.cassa({0, 7.8f, 0.25f}, {5.0f, 0.6f, 0.12f}, 0.05f), ROSSO);
    for (int i = 0; i < 4; ++i) { const float x = -3.6f + 2.4f * static_cast<float>(i); q.u(i % 2 ? q.anelloz({x, 4.4f, 0.32f}, 0.72f, 0.20f) : std::min(q.asta({x, 3.4f, 0.32f}, {x, 5.5f, 0.32f}, 0.20f), q.asta({x, 5.5f, 0.32f}, {x - 0.7f, 4.8f, 0.32f}, 0.17f)), NERO); } q.u(q.cassa({0, 2.0f, 0.3f}, {3.6f, 0.16f, 0.1f}, 0.02f), BLU);
    aggiungi(s, q); s.u(s.cilz({6.4f, 2.6f, 2.0f}, 0.4f, 2.3f, 0.2f), OTTONE), s.u(s.cilz({6.4f, 3.9f, 2.0f}, 0.8f, 0.42f, 0.1f), NERO), s.u(std::min(s.asta({6.4f, 4.0f, 2.3f}, {3.6f, 6.0f, 2.6f}, 0.22f), s.asta({3.6f, 6.0f, 2.6f}, {4.6f, 8.0f, 3.6f}, 0.22f)), PAGLIA);
}
static void incarico(int k, S& s) {
    switch (k) {
        case 300: case 301: case 302: radio(s, k - 300); break;
        case 303: case 304: forziere(s, k == 304); break;
        case 305: case 306: case 307: munizionamento(s, k - 305); break;
        case 308: case 309: case 310: prigioniero(s, k - 308); break;
        case 311: case 312: case 313: generatore(s, k - 311); break;
        case 314: case 315: case 316: case 317: coltura(s, k == 317); break;
        case 318: carica(s, {0, 0, 0}, true); break;
        case 319: dispaccio(s); break;
        case 320: combinazione(s); break;
        default: break;
    }
}
