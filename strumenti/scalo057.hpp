// Lo Scalo: locomotiva, carri e arredi della stazione. Davanti e' +z; un carro e' lungo una cella, cinquantasei unita'.
// Materiali presi in prestito: ELMO lo smalto verde della locomotiva, COPRICAPO la vernice rossa dei carri, TELA il telone, VAMPA la luce rossa, LUCE quella chiara.
#pragma once
static float liscia(float a, float b, float x) { const float t = cl((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static void aggiungi(S& s, const S& q) { if (q.d < s.d) s.d = q.d, s.m = q.m; }
static V attorno(V p, V c, float a) { p = p - c; const float k = std::cos(a), n = std::sin(a); return {p.x * k - p.z * n, p.y, p.x * n + p.z * k}; }
constexpr float META = 27.0f, ROTAIA = 13.0f;                                       // mezza lunghezza; mezzo scartamento

static void ruota(S& s, float x, float z, float r, float giro, bool razze) {        // cerchione, razze e contrappeso
    const float d = s.cilx({x, r, z}, 1.6f, r + 0.8f); if (d > 1.5f) { s.lontano(d); return; }
    const float l = x > 0 ? 1.0f : -1.0f, y = s.p.y - r, w = s.p.z - z, h = std::hypot(y, w);
    s.u(std::max(s.cilx({x, r, z}, 1.1f, r, 0.2f), r - 1.3f - h), ACCIAIO), s.u(std::max(s.cilx({x - l * 1.1f, r, z}, 0.35f, r + 0.7f, 0.1f), r - 1.3f - h), ACCIAIO);
    s.u(s.cilx({x + l * 0.3f, r, z}, 1.2f, 1.5f, 0.3f), COPRICAPO);
    if (!razze) { s.u(s.cilx({x - l * 0.2f, r, z}, 0.5f, r - 1.0f, 0.1f), FERRO); return; }
    const float a = std::atan2(y, w) - giro, passo = PI / 4, u = std::remainder(a, passo) * h;
    s.u(std::max(std::max(std::abs(u) - 0.55f, h - r + 1.0f), std::abs(s.p.x - x) - 0.6f) * 0.8f, COPRICAPO);
    s.u(std::max(std::max(h - r + 1.0f, r * 0.45f - w * std::cos(giro) - y * std::sin(giro)), std::abs(s.p.x - x) - 0.8f) * 0.8f, COPRICAPO);
}
static void telaio(S& s, float mezza, Mat testata) {                                // longheroni, testate coi respingenti, ganci e assi
    for (float x : {-9.4f, 9.4f}) s.u(s.cassa({x, 9.6f, 0}, {0.8f, 1.7f, mezza - 1.0f}, 0.2f), STIVALE);
    s.u(s.cassa({0, 10.4f, 0}, {9.0f, 0.7f, mezza - 1.0f}, 0.2f), STIVALE);
    for (float z : {-1.0f, 1.0f}) {
        s.u(s.cassa({0, 9.8f, z * (mezza - 0.6f)}, {15.6f, 2.0f, 0.7f}, 0.2f), testata);
        for (float x : {-10.5f, 10.5f}) s.u(s.cilz({x, 9.8f, z * (mezza + 0.8f)}, 1.0f, 0.95f, 0.1f), FERRO), s.u(s.cilz({x, 9.8f, z * (mezza + 1.9f)}, 0.4f, 2.1f, 0.2f), ACCIAIO);
        s.u(s.cassa({0, 9.2f, z * (mezza + 0.9f)}, {0.55f, 1.4f, 1.0f}, 0.3f), FERRO), s.u(s.anelloz({0, 7.0f, z * (mezza + 0.9f)}, 1.2f, 0.38f), FERRO);
        for (float x : {-13.0f, -4.0f, 4.0f, 13.0f}) s.u(s.palla({x, 10.6f, z * (mezza + 0.15f)}, 0.42f), ACCIAIO);
    }
}
static void locomotiva(S& s, float giro) {
    telaio(s, META, COPRICAPO);
    // ruote accoppiate, bielle e cilindri
    for (float x : {-ROTAIA, ROTAIA}) {
        const float l = x > 0 ? 1.0f : -1.0f, g = giro + (x > 0 ? PI / 2 : 0.0f);   // le due parti sono sfasate di un quarto di giro
        for (float z : {-14.5f, -2.0f, 10.5f}) ruota(s, x, z, 6.0f, g, true);
        const float py = 6.0f + 3.0f * std::sin(g), pz = 3.0f * std::cos(g), fuori = x + l * 2.2f;
        s.u(s.cassa({fuori, py, pz - 2.0f}, {0.38f, 0.75f, 13.4f}, 0.2f), ACCIAIO); for (float z : {-14.5f, -2.0f, 10.5f}) s.u(s.cilx({fuori, py, z + pz}, 0.8f, 1.15f, 0.2f), OTTONE);
        s.u(s.asta({fuori + l * 0.9f, py, -2.0f + pz}, {fuori + l * 0.9f, 6.6f, 14.0f + pz * 0.6f}, 0.62f), ACCIAIO), s.u(s.asta({fuori + l * 0.4f, 6.6f, 13.6f + pz * 0.6f}, {fuori + l * 0.4f, 6.6f, 20.0f}, 0.42f), ACCIAIO);
        s.u(s.cassa({fuori + l * 0.2f, 6.8f, 21.0f}, {2.2f, 2.9f, 3.6f}, 0.6f), ELMO), s.u(s.cilz({fuori + l * 0.2f, 6.6f, 21.0f}, 4.0f, 2.1f, 0.3f), FERRO), s.u(s.cilz({fuori + l * 0.2f, 6.6f, 24.8f}, 0.3f, 1.2f, 0.1f), OTTONE);
        s.u(s.cassa({x + l * 0.4f, 12.8f, 3.0f}, {4.0f, 0.4f, 22.0f}, 0.15f), FERRO), s.u(s.cassa({x + l * 4.2f, 12.6f, 3.0f}, {0.25f, 0.6f, 22.0f}, 0.1f), COPRICAPO);      // la passerella col filetto rosso
    }
    s.u(s.cassa({0, 14.0f, 4.0f}, {6.5f, 3.0f, 19.0f}, 0.4f), STIVALE);
    // caldaia, camera a fumo, fasce
    const float cy = 25.6f, r = 9.6f;
    s.u(s.cilz({0, cy, 4.0f}, 14.5f, r, 0.3f), ELMO), s.u(s.cilz({0, cy, 21.4f}, 4.0f, r + 0.7f, 0.5f), STIVALE);
    for (float z : {-6.0f, 5.0f, 16.6f}) s.u(s.cilz({0, cy, z}, 0.42f, r + 0.3f, 0.15f), OTTONE);
    s.u(s.cilz({0, cy, 25.5f}, 0.5f, r - 1.0f, 0.4f), STIVALE), s.u(std::max(s.uovo({0, cy, 25.6f}, {r - 2.0f, r - 2.0f, 1.8f}), -9.0f), STIVALE), s.u(s.anelloz({0, cy, 25.9f}, r - 1.9f, 0.32f), ACCIAIO);
    s.u(s.cilz({0, cy, 27.2f}, 0.5f, 1.2f, 0.2f), OTTONE), s.u(s.asta({-2.6f, cy - 1.2f, 27.7f}, {2.6f, cy + 1.2f, 27.7f}, 0.36f), ACCIAIO);
    for (float y : {-3.2f, 3.2f}) s.u(s.cassa({-3.6f, cy + y, 26.6f}, {4.8f, 0.55f, 0.5f}, 0.2f), FERRO);
    for (int i = 0; i < 12; ++i) { const float a = PI / 6 * static_cast<float>(i); s.u(s.palla({(r - 0.4f) * std::cos(a), cy + (r - 0.4f) * std::sin(a), 25.7f}, 0.40f), ACCIAIO); }
    // fanale in alto e due bassi
    s.u(s.cassa({0, cy + r + 1.0f, 24.2f}, {1.2f, 1.0f, 1.0f}, 0.2f), FERRO), s.u(s.cilz({0, cy + r + 4.0f, 24.4f}, 1.7f, 2.9f, 0.4f), STIVALE), s.u(s.cilz({0, cy + r + 4.0f, 26.2f}, 0.35f, 3.0f, 0.15f), OTTONE), s.u(s.uovo({0, cy + r + 4.0f, 26.2f}, {2.4f, 2.4f, 0.9f}), LUCE);
    for (float x : {-11.6f, 11.6f}) s.u(s.cilz({x, 14.6f, 25.6f}, 1.3f, 1.9f, 0.3f), STIVALE), s.u(s.uovo({x, 14.6f, 26.9f}, {1.5f, 1.5f, 0.7f}), LUCE);
    // fumaiolo, duomo, sabbiera, fischio
    s.u(s.tornio({{0, 33.0f}, {4.2f, 33.0f}, {3.0f, 36.6f}, {2.8f, 42.6f}, {3.9f, 44.2f}, {3.9f, 45.6f}, {2.4f, 45.6f}, {2.2f, 41.0f}, {0, 41.0f}}, {0, 0, 19.4f}), STIVALE), s.u(s.anello({0, 43.8f, 19.4f}, 3.7f, 0.45f), OTTONE);
    s.u(s.tornio({{0, 33.0f}, {4.6f, 33.0f}, {4.0f, 35.0f}, {4.0f, 38.0f}, {2.6f, 40.6f}, {0, 41.2f}}, {0, 0, 9.0f}), OTTONE), s.u(s.uovo({0, 35.0f, 0.0f}, {3.6f, 3.8f, 4.2f}), ELMO), s.u(s.anello({0, 35.6f, 0.0f}, 3.6f, 0.3f), OTTONE);
    s.u(s.cily({2.2f, 42.0f, -5.0f}, 1.6f, 0.6f, 0.2f), OTTONE), s.u(s.asta({2.2f, 36.0f, -5.0f}, {2.2f, 40.0f, -5.0f}, 0.35f), OTTONE);
    for (float x : {-r + 0.3f, r - 0.3f}) s.u(s.cilz({x, cy + 3.8f, 9.0f}, 14.0f, 0.42f, 0.1f), ACCIAIO);              // corrimano
    // casse d'acqua ai lati
    for (float x : {-13.4f, 13.4f}) { s.u(s.cassa({x, 20.4f, -1.0f}, {3.4f, 7.2f, 9.0f}, 0.7f), ELMO); s.u(s.cassa({x + (x > 0 ? 3.3f : -3.3f), 20.4f, -1.0f}, {0.25f, 5.4f, 7.2f}, 0.15f), OTTONE), s.u(s.cassa({x + (x > 0 ? 3.45f : -3.45f), 20.4f, -1.0f}, {0.25f, 4.9f, 6.7f}, 0.15f), ELMO), s.u(s.cily({x, 28.0f, 3.0f}, 0.6f, 1.7f, 0.2f), OTTONE); }
    // cabina: vuota dentro, con i finestrini e il fuoco che fa luce dal basso
    const float sotto = (std::hypot(s.p.x / 1.9f, std::max(0.0f, s.p.y - 36.8f)) - 9.2f) * 0.55f;      // le pareti finiscono sotto la curva del tetto
    s.u(std::max(std::max(s.cassa({0, 28.4f, -17.4f}, {16.4f, 15.4f, 8.8f}, 0.7f), -s.cassa({0, 28.6f, -18.6f}, {15.2f, 14.4f, 9.2f}, 0.4f)), sotto), ELMO);
    s.via(s.cassa({0, 35.4f, -17.6f}, {20.0f, 4.0f, 4.6f}, 0.6f)); for (float x : {-11.6f, 11.6f}) s.via(s.cilz({x, 36.2f, -9.0f}, 3.0f, 2.9f, 0.2f));
    for (float x : {-16.5f, 16.5f}) s.u(std::max(s.cassa({x, 35.4f, -17.6f}, {0.35f, 4.6f, 5.2f}, 0.4f), -s.cassa({x, 35.4f, -17.6f}, {1.0f, 3.8f, 4.4f}, 0.4f)), OTTONE);
    for (float x : {-11.6f, 11.6f}) s.u(s.anelloz({x, 36.2f, -8.4f}, 3.0f, 0.42f), OTTONE), s.u(s.cilz({x, 36.2f, -9.0f}, 0.2f, 2.8f, 0.1f), LUCE);
    s.u(std::max(std::hypot(s.p.x / 1.9f, s.p.y - 36.8f) - 9.6f, std::max(37.6f - s.p.y, std::abs(s.p.z + 17.6f) - 10.4f)) * 0.55f, STIVALE);
    s.u(s.cassa({0, 18.0f, -11.0f}, {5.4f, 5.0f, 1.2f}, 0.4f), STIVALE), s.u(s.cassa({0, 18.4f, -12.4f}, {2.8f, 2.2f, 0.4f}, 0.5f), BRACE), s.u(s.cassa({0, 13.2f, -17.8f}, {15.6f, 0.6f, 8.6f}, 0.1f), LEGNOZ);
    s.u(s.cassa({0, 17.8f, -26.4f}, {13.6f, 5.4f, 0.7f}, 0.3f), ELMO);
    for (float x : {-9.0f, 9.0f}) s.u(s.cilz({x, 25.4f, -26.6f}, 0.8f, 1.5f, 0.2f), STIVALE), s.u(s.uovo({x, 25.4f, -27.4f}, {1.1f, 1.1f, 0.5f}), VAMPA);
}
static void carro(S& s) { telaio(s, META, STIVALE); for (float x : {-ROTAIA, ROTAIA}) for (float z : {-15.0f, 15.0f}) { ruota(s, x, z, 4.8f, 0, false); s.u(s.cassa({x + (x > 0 ? 2.0f : -2.0f), 6.2f, z}, {0.7f, 1.8f, 1.8f}, 0.3f), FERRO), s.u(s.cassa({x + (x > 0 ? 2.0f : -2.0f), 8.6f, z}, {0.6f, 0.5f, 5.2f}, 0.2f), FERRO); } }
static void vagone(S& s) {                                                          // un carro chiuso: tavole verticali, porta scorrevole, tetto bombato
    carro(s);
    const float d = s.cassa({0, 28.0f, 0}, {17.0f, 17.0f, 27.0f}); if (d > 1.5f) { s.lontano(d); return; }
    const float passo = 3.1f, tavole = 0.22f * liscia(0.28f, 0.0f, std::abs(std::remainder(std::abs(s.p.x) > 15.0f ? s.p.z : s.p.x, passo)));
    const float sotto = (std::hypot(s.p.x / 1.75f, std::max(0.0f, s.p.y - 33.6f)) - 9.6f) * 0.6f;
    s.u(std::max((s.cassa({0, 28.4f, 0}, {16.0f, 16.4f, 26.0f}, 0.3f) + tavole) * 0.9f, sotto), COPRICAPO);
    s.u(std::max(std::hypot(s.p.x / 1.75f, s.p.y - 33.6f) - 10.0f, std::max(38.6f - s.p.y, std::abs(s.p.z) - 27.0f)) * 0.6f, STIVALE);
    for (float z : {-13.5f, 0.0f, 13.5f}) s.u(std::max(std::abs(std::hypot(s.p.x / 1.75f, s.p.y - 33.6f) - 10.1f) - 0.3f, std::max(38.8f - s.p.y, std::abs(s.p.z - z) - 0.4f)) * 0.6f, FERRO);
    for (float x : {-16.1f, 16.1f}) {
        const float l = x > 0 ? 1.0f : -1.0f;
        for (float z : {-25.4f, 25.4f}) s.u(s.cassa({x, 25.4f, z}, {0.7f, 13.4f, 0.9f}, 0.2f), FERRO);
        s.u((s.cassa({x + l * 0.5f, 25.6f, 0}, {0.6f, 12.2f, 7.6f}, 0.2f) + 0.22f * liscia(0.28f, 0.0f, std::abs(std::remainder(s.p.z, 2.5f)))) * 0.9f, LEGNOY);
        for (float y : {14.4f, 37.0f}) s.u(s.cassa({x + l * 0.9f, y, 0}, {0.5f, 0.7f, 15.0f}, 0.2f), FERRO);
        for (float z : {-7.2f, 7.2f}) s.u(s.cassa({x + l * 1.0f, 25.6f, z}, {0.4f, 11.6f, 0.6f}, 0.15f), FERRO);
        s.u(s.asta({x + l * 1.2f, 15.6f, -6.6f}, {x + l * 1.2f, 35.6f, 6.6f}, 0.55f), FERRO), s.u(s.cassa({x + l * 1.5f, 25.6f, 6.0f}, {0.4f, 1.6f, 0.7f}, 0.2f), OTTONE);
        s.u(s.cassa({x + l * 0.4f, 34.6f, -17.6f}, {0.4f, 2.4f, 4.2f}, 0.2f), FERRO); for (float y : {33.4f, 34.7f, 36.0f}) s.u(s.cassa({x + l * 0.8f, y, -17.6f}, {0.3f, 0.35f, 3.8f}, 0.1f), ACCIAIO);
        s.u(s.cassa({x + l * 0.3f, 22.0f, 18.0f}, {0.3f, 3.0f, 3.6f}, 0.2f), OSSO); for (float y : {20.8f, 22.4f, 23.8f}) s.u(s.cassa({x + l * 0.65f, y, 17.6f}, {0.1f, 0.25f, y < 21 ? 1.6f : 2.6f}, 0.05f), NERO);       // il cartellino di carico
    }
    for (float z : {-26.2f, 26.2f}) { s.u(s.asta({-14.0f, 13.6f, z}, {14.0f, 38.0f, z}, 0.55f), FERRO), s.u(s.asta({14.0f, 13.6f, z}, {-14.0f, 38.0f, z}, 0.55f), FERRO); }
    for (float x : {-9.0f, 9.0f}) s.u(s.uovo({x, 13.4f, -27.4f}, {1.1f, 1.1f, 0.7f}), VAMPA);
}
static void pianale(S& s) {                                                         // tronchi legati da un lato, casse e un telone teso dall'altro
    carro(s);
    const float d = s.cassa({0, 24.0f, 0}, {17.5f, 13.0f, 27.0f}); if (d > 1.5f) { s.lontano(d); return; }
    s.u((s.cassa({0, 12.4f, 0}, {16.4f, 1.0f, 26.2f}, 0.2f) + 0.2f * liscia(0.28f, 0.0f, std::abs(std::remainder(s.p.z, 3.4f)))) * 0.9f, LEGNOX);
    for (float x : {-16.0f, 16.0f}) for (float z : {-22.0f, -4.6f, 6.0f, 22.0f}) s.u(s.cassa({x, z < 0 ? 20.0f : 16.0f, z}, {0.7f, z < 0 ? 8.0f : 4.4f, 0.8f}, 0.2f), FERRO);
    const float tr[6][3] = {{-10.4f, 18.0f, 4.7f}, {-0.6f, 18.2f, 4.9f}, {9.6f, 18.0f, 4.7f}, {-5.4f, 26.2f, 4.5f}, {4.8f, 26.4f, 4.7f}, {-0.4f, 33.6f, 3.9f}};
    for (const auto& t : tr) { const float scorza = 0.35f * rumore({s.p.x * 0.9f, s.p.y * 0.9f, s.p.z * 0.12f}); s.u((s.cilz({t[0], t[1], -13.4f}, 11.6f, t[2], 0.4f) + scorza) * 0.85f, SCUROX); for (float z : {-25.0f, -1.8f}) { const float a = std::hypot(s.p.x - t[0], s.p.y - t[1]); s.u(s.cilz({t[0], t[1], z}, 0.25f, t[2] - 0.7f - 0.2f * std::cos(a * 5.0f), 0.1f), LEGNOY); } }
    for (float z : {-20.0f, -7.0f}) { s.u(s.asta({-15.6f, 27.0f, z}, {-0.4f, 38.0f, z}, 0.42f), FERRO), s.u(s.asta({15.6f, 27.0f, z}, {-0.4f, 38.0f, z}, 0.42f), FERRO); }
    const float gonfia = 0.8f * std::sin(s.p.z * 0.8f + 0.3f * s.p.x) * liscia(26.0f, 14.0f, s.p.y);
    s.u((fondi(s.cassa({-4.0f, 20.6f, 13.4f}, {10.4f, 7.6f, 10.6f}, 2.0f), s.cassa({6.0f, 18.4f, 13.0f}, {8.6f, 5.4f, 10.6f}, 2.0f), 2.6f) - 0.4f * gonfia) * 0.75f, TELA);
    for (float z : {7.0f, 19.6f}) s.u(std::max(fondi(s.cassa({-4.0f, 20.6f, 13.4f}, {10.4f, 7.6f, 10.6f}, 2.0f), s.cassa({6.0f, 18.4f, 13.0f}, {8.6f, 5.4f, 10.6f}, 2.0f), 2.6f) - 0.9f, std::abs(s.p.z - z) - 0.42f) * 0.75f, CUOIO);
    for (float x : {-9.0f, 9.0f}) s.u(s.uovo({x, 13.4f, -27.2f}, {1.1f, 1.1f, 0.7f}), VAMPA);
}
static void panca(S& s) {                                                           // doghe curve su due fianchi di ghisa
    for (float x : {-15.0f, 0.0f, 15.0f}) {
        s.u(s.asta({x, 9.4f, 5.6f}, {x, 0.6f, 7.2f}, 0.85f), STIVALE), s.u(s.asta({x, 9.4f, -3.4f}, {x, 0.6f, -6.4f}, 0.85f), STIVALE), s.u(s.asta({x, 9.2f, -4.0f}, {x, 9.2f, 6.0f}, 0.85f), STIVALE), s.u(s.asta({x, 9.2f, -4.0f}, {x, 23.4f, -7.6f}, 0.85f), STIVALE);
        { S q; q.p = {s.p.z - 1.0f, s.p.y - 4.8f, s.p.x - x}; s.u(q.anelloz({0, 0, 0}, 2.6f, 0.5f), STIVALE); }
        if (x != 0) s.u(s.asta({x, 15.6f, -5.4f}, {x, 15.4f, 5.4f}, 0.8f), STIVALE), s.u(s.asta({x, 15.4f, 5.4f}, {x, 9.6f, 6.0f}, 0.7f), STIVALE), s.u(s.palla({x, 15.4f, 5.8f}, 1.1f), OTTONE);
    }
    for (int i = 0; i < 4; ++i) s.u(s.cassa({0, 10.6f + 0.25f * std::abs(static_cast<float>(i) - 1.5f), -3.0f + 2.7f * static_cast<float>(i)}, {17.4f, 0.6f, 1.1f}, 0.3f), LEGNOX);
    for (int i = 0; i < 3; ++i) s.u(s.cassa({0, 14.6f + 3.8f * static_cast<float>(i), -4.7f - 1.0f * static_cast<float>(i)}, {17.4f, 1.4f, 0.5f}, 0.3f), LEGNOX);
}
static void valigia(S& s, V c, V h, float giro, Mat m) {                            // angoli rinforzati, cinghie, maniglia e un'etichetta
    S q; q.p = attorno(s.p, c, giro); q.u(q.cassa({0, h.y, 0}, h, 0.7f), m), q.u(q.cassa({0, h.y, 0}, {h.x + 0.12f, 0.22f, h.z + 0.12f}, 0.1f), STIVALE);
    for (float x : {-1.0f, 1.0f}) { q.u(q.cassa({x * h.x * 0.55f, h.y, 0}, {0.75f, h.y + 0.22f, h.z + 0.22f}, 0.2f), CUOIO), q.u(q.cassa({x * h.x * 0.55f, h.y * 1.35f, h.z + 0.4f}, {0.85f, 0.7f, 0.2f}, 0.1f), OTTONE); for (float y : {0.4f, h.y * 2 - 0.4f}) for (float z : {-1.0f, 1.0f}) q.u(q.palla({x * (h.x - 0.4f), y, z * (h.z - 0.4f)}, 1.05f), OTTONE); }
    q.u(std::max(q.anelloz({0, h.y, h.z + 0.3f}, 1.6f, 0.4f), -9.0f), CUOIO), q.u(q.cassa({h.x * 0.12f, h.y * 1.45f, h.z + 0.08f}, {1.5f, 0.9f, 0.1f}, 0.05f), OSSO); aggiungi(s, q);
}
static void valigie(S& s) { valigia(s, {0, 0, -1.0f}, {11.0f, 4.0f, 6.6f}, 0.12f, FULVO), valigia(s, {-1.2f, 8.1f, -0.6f}, {8.8f, 3.2f, 5.4f}, -0.22f, ROSSO), valigia(s, {1.0f, 14.6f, -1.0f}, {5.6f, 2.4f, 3.8f}, 0.42f, TURCHESE), valigia(s, {11.4f, 0, 5.6f}, {3.4f, 6.2f, 2.2f}, -0.6f, VERDE); }
static void carrello(S& s) {                                                        // carrello portabagagli: due ruote grandi, sponda alta, un baule e un sacco postale
    for (float x : {-12.4f, 12.4f}) { ruota(s, x, -5.0f, 5.4f, 0.3f, true); s.u(s.cassa({x * 0.80f, 9.0f, 0}, {0.8f, 0.9f, 19.0f}, 0.2f), LEGNOZ); }
    s.u(s.cilx({0, 5.4f, -5.0f}, 12.4f, 0.6f, 0.1f), FERRO); for (int i = 0; i < 9; ++i) s.u(s.cassa({0, 10.4f, -16.0f + 4.0f * static_cast<float>(i)}, {11.4f, 0.55f, 1.65f}, 0.2f), LEGNOX);
    for (float x : {-9.0f, 9.0f}) s.u(s.asta({x, 9.4f, 15.0f}, {x, 0.8f, 16.0f}, 0.75f), FERRO), s.u(s.asta({x, 10.0f, -17.6f}, {x, 30.0f, -20.6f}, 0.72f), FERRO);
    for (float y : {17.0f, 23.0f, 29.6f}) s.u(s.asta({-9.0f, y, -18.6f - 0.15f * (y - 17.0f)}, {9.0f, y, -18.6f - 0.15f * (y - 17.0f)}, 0.6f), FERRO);
    { S q; q.p = attorno(s.p, {-0.6f, 11.0f, -5.4f}, 0.06f); q.u(q.cassa({0, 6.0f, 0}, {9.8f, 6.0f, 7.4f}, 0.5f), SCUROX), q.u(std::max(std::hypot(q.p.z, q.p.y - 8.6f) - 8.0f, std::max(12.0f - q.p.y, std::abs(q.p.x) - 9.8f)), SCUROX);
      for (float x : {-9.0f, -3.2f, 3.2f, 9.0f}) q.u(std::max(std::min(q.cassa({x, 6.0f, 0}, {0.8f, 6.2f, 7.7f}, 0.2f), std::max(std::hypot(q.p.z, q.p.y - 8.6f) - 8.3f, std::max(12.0f - q.p.y, std::abs(q.p.x - x) - 0.8f))), -9.0f), OTTONE);
      q.u(q.cassa({0, 10.6f, 7.6f}, {1.5f, 1.7f, 0.4f}, 0.2f), OTTONE), q.u(q.cassa({0, 10.4f, 8.0f}, {0.35f, 0.7f, 0.2f}, 0.1f), STIVALE); aggiungi(s, q); }
    s.u((fondi(s.uovo({3.4f, 15.6f, 9.6f}, {6.2f, 5.2f, 5.0f}), s.asta({-1.0f, 18.6f, 9.0f}, {-4.4f, 20.6f, 8.0f}, 1.8f, 1.1f), 2.4f) - 0.35f * std::sin(s.p.x * 1.4f + s.p.y)) * 0.8f, TELA), s.u(s.anello({-3.4f, 19.9f, 8.3f}, 1.2f, 0.4f), CUOIO);
}
static void respingente(S& s) {                                                     // il fine corsa: travi, una traversa rossa e bianca, due respingenti e una lanterna rossa
    for (float x : {-ROTAIA, ROTAIA}) s.u(s.cassa({x, 11.0f, -2.0f}, {1.5f, 11.0f, 1.8f}, 0.3f), SCUROY), s.u(s.asta({x, 17.0f, -3.0f}, {x, 1.4f, -15.0f}, 1.6f), SCUROY), s.u(s.cassa({x, 1.2f, -5.0f}, {1.3f, 1.2f, 12.0f}, 0.2f), FERRO);
    s.u(s.cassa({0, 17.0f, 1.0f}, {19.0f, 3.2f, 1.7f}, 0.3f), std::remainder(s.p.x + s.p.y - 17.0f, 11.0f) > 0 ? OSSO : COPRICAPO);
    for (float x : {-10.5f, 10.5f}) s.u(s.cilz({x, 17.0f, 4.0f}, 1.6f, 1.5f, 0.2f), FERRO), s.u(s.cilz({x, 17.0f, 6.4f}, 0.7f, 3.3f, 0.4f), ACCIAIO), s.u(s.anelloz({x, 17.0f, 4.2f}, 1.8f, 0.5f), STIVALE);
    for (float x : {-ROTAIA, ROTAIA}) for (float y : {15.6f, 18.4f}) s.u(s.palla({x, y, 2.8f}, 0.7f), ACCIAIO);
    s.u(s.cassa({0, 21.0f, 0.6f}, {1.6f, 0.8f, 1.6f}, 0.2f), STIVALE), s.u(s.cily({0, 24.0f, 0.6f}, 2.2f, 1.9f, 0.4f), VAMPA), s.u(s.tornio({{0, 26.0f}, {2.5f, 26.0f}, {1.0f, 28.2f}, {0, 28.4f}}, {0, 0, 0.6f}), STIVALE); for (float x : {-2.0f, 2.0f}) s.u(s.asta({x, 21.6f, 0.6f}, {x, 26.2f, 0.6f}, 0.28f), STIVALE);
}
static void colonna(S& s) {                                                         // la gru idraulica: colonna di ghisa, braccio girevole, manica di cuoio che gocciola
    s.u(s.tornio({{0, 0}, {7.0f, 0}, {7.0f, 1.6f}, {4.8f, 3.4f}, {3.6f, 6.0f}, {3.2f, 38.0f}, {4.4f, 40.0f}, {4.4f, 42.0f}, {3.0f, 43.6f}, {3.0f, 50.0f}, {1.6f, 53.0f}, {0, 54.0f}}), TURCHESE);
    for (float y : {7.0f, 24.0f, 41.0f}) s.u(s.anello({0, y, 0}, y > 40 ? 4.3f : 3.5f, 0.6f), OTTONE);
    for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i); s.u(s.palla({6.0f * std::cos(a), 1.9f, 6.0f * std::sin(a)}, 0.7f), ACCIAIO); }
    s.u(s.asta({0, 47.0f, 0}, {0, 47.0f, 19.0f}, 2.3f), TURCHESE), s.u(s.asta({0, 47.0f, 19.0f}, {0, 42.6f, 21.0f}, 2.4f), TURCHESE), s.u(s.cily({0, 41.6f, 21.0f}, 0.8f, 2.9f, 0.2f), OTTONE);
    for (float z : {5.0f, 15.0f}) s.u(s.cilz({0, 47.0f, z}, 0.7f, 2.9f, 0.2f), OTTONE); s.u(s.asta({0, 53.0f, 0}, {0, 49.4f, 16.0f}, 0.45f), ACCIAIO);
    const float onda = 0.35f * std::sin(s.p.y * 1.3f); s.u((s.asta({0, 41.0f, 21.0f}, {0.6f, 26.0f, 21.4f}, 2.3f, 1.9f) + onda * 0.4f) * 0.9f, CUOIO); s.u(s.uovo({0.6f, 22.2f, 21.6f}, {0.5f, 1.0f, 0.5f}), ACQUA), s.u(s.uovo({0.7f, 12.0f, 21.6f}, {0.4f, 0.8f, 0.4f}), ACQUA);
    { S q; q.p = {s.p.x - 4.8f, s.p.y - 20.0f, s.p.z}; q.p = {q.p.z, q.p.y, q.p.x}; s.u(q.anelloz({0, 0, 0}, 3.4f, 0.6f), COPRICAPO), s.u(std::min(q.asta({-3.2f, 0, 0}, {3.2f, 0, 0}, 0.45f), q.asta({0, -3.2f, 0}, {0, 3.2f, 0}, 0.45f)), COPRICAPO), s.u(q.cilz({0, 0, -0.6f}, 1.4f, 0.9f, 0.2f), OTTONE); }
}
static void lampione(S& s) {                                                        // ghisa scanalata, due bracci a ricciolo e due globi
    const float f = std::atan2(s.p.x, s.p.z);
    s.u((s.tornio({{0, 0}, {5.6f, 0}, {5.6f, 2.0f}, {3.8f, 3.6f}, {3.2f, 9.0f}, {2.0f, 11.0f}, {1.6f, 40.0f}, {2.4f, 42.0f}, {1.2f, 44.0f}, {1.0f, 53.0f}, {0, 55.0f}}) + (s.p.y > 11 && s.p.y < 39 ? 0.12f * std::cos(f * 8.0f) : 0.0f)) * 0.9f, STIVALE);
    for (float y : {10.6f, 41.6f, 54.0f}) s.u(y > 50 ? s.palla({0, y, 0}, 1.3f) : s.anello({0, y, 0}, 2.2f, 0.5f), OTTONE);
    for (float x : {-1.0f, 1.0f}) {
        s.u(s.asta({0, 44.0f, 0}, {x * 5.0f, 48.6f, 0}, 0.7f), STIVALE), s.u(s.asta({x * 5.0f, 48.6f, 0}, {x * 9.6f, 47.6f, 0}, 0.65f), STIVALE), s.u(s.anelloz({x * 3.6f, 43.0f, 0}, 1.8f, 0.42f), STIVALE);
        s.u(s.cily({x * 9.6f, 46.4f, 0}, 0.8f, 2.0f, 0.2f), OTTONE), s.u(s.palla({x * 9.6f, 42.4f, 0}, 3.9f), LUCE), s.u(s.palla({x * 9.6f, 38.2f, 0}, 0.8f), OTTONE), s.u(s.anello({x * 9.6f, 42.4f, 0}, 3.9f, 0.3f), OTTONE);
    }
    s.u(s.cassa({0, 30.0f, 2.2f}, {5.6f, 2.2f, 0.4f}, 0.3f), BLU), s.u(std::max(s.cassa({0, 30.0f, 2.5f}, {5.4f, 2.0f, 0.3f}, 0.3f), -s.cassa({0, 30.0f, 2.5f}, {4.9f, 1.5f, 0.6f}, 0.2f)), OSSO), s.u(s.cassa({0, 30.0f, 2.7f}, {3.4f, 0.45f, 0.15f}, 0.1f), OSSO);
}
static void semaforo(S& s, int acceso) {                                            // 0 spento, 1 rosso, 2 verde: due lenti sotto le palpebre, scala e cavo
    s.u(s.cassa({0, 1.2f, 0}, {4.6f, 1.2f, 4.6f}, 0.4f), PIETRA), s.u(s.cily({0, 26.0f, 0}, 25.0f, 1.35f, 0.2f), std::fmod(s.p.y, 16.0f) < 8.0f && s.p.y < 34 ? OSSO : FERRO);
    s.u(s.cassa({0, 49.4f, 0.6f}, {4.6f, 10.4f, 2.4f}, 1.8f), STIVALE), s.u(std::max(s.cassa({0, 49.4f, 2.8f}, {5.4f, 11.2f, 0.3f}, 0.3f), -s.cassa({0, 49.4f, 2.8f}, {4.8f, 10.6f, 1.0f}, 0.3f)), OSSO);
    for (int i = 0; i < 2; ++i) {                                                   // in alto il rosso, in basso il verde
        const float y = i ? 44.6f : 54.2f; const bool su = acceso == (i ? 2 : 1);
        s.u(s.cilz({0, y, 3.0f}, 0.6f, 3.5f, 0.2f), FERRO), s.u(s.uovo({0, y, 3.5f}, {3.0f, 3.0f, 1.0f}), su ? LUCE : i ? VERDE : SANGUE);
        s.u(std::max(std::abs(std::hypot(s.p.x, s.p.y - y) - 3.6f) - 0.32f, std::max(std::abs(s.p.z - 5.0f) - 2.4f, y - 0.4f - s.p.y)), STIVALE);
    }
    for (float x : {-1.6f, 1.6f}) s.u(s.asta({x, 3.0f, -2.6f}, {x, 44.0f, -2.6f}, 0.35f), FERRO); for (int i = 0; i < 9; ++i) s.u(s.asta({-1.6f, 6.0f + 4.4f * static_cast<float>(i), -2.6f}, {1.6f, 6.0f + 4.4f * static_cast<float>(i), -2.6f}, 0.3f), FERRO);
    s.u(s.cassa({0, 10.0f, 2.2f}, {2.6f, 3.6f, 1.4f}, 0.4f), FERRO), s.u(s.palla({1.6f, 10.0f, 3.8f}, 0.5f), OTTONE);
}
static void campana(S& s) {                                                         // un ceppo di ghisa, la campana d'ottone e la corda annodata
    s.u(s.tornio({{0, 0}, {6.4f, 0}, {6.4f, 1.6f}, {4.0f, 3.6f}, {2.2f, 6.0f}, {1.7f, 44.0f}, {2.6f, 46.0f}, {0, 47.6f}}, {0, 0, -5.0f}), STIVALE), s.u(s.anello({0, 24.0f, -5.0f}, 2.0f, 0.5f), OTTONE);
    s.u(s.asta({0, 43.4f, -5.0f}, {0, 45.4f, 6.0f}, 1.0f), STIVALE), s.u(s.asta({0, 34.0f, -4.4f}, {0, 43.6f, 3.0f}, 0.7f), STIVALE), s.u(s.anelloz({0, 43.0f, 6.0f}, 1.2f, 0.42f), FERRO);
    s.u(s.tornio({{0, 41.6f}, {1.8f, 41.4f}, {3.4f, 40.0f}, {4.0f, 36.6f}, {4.8f, 33.0f}, {6.8f, 30.4f}, {6.8f, 29.6f}, {5.6f, 29.8f}, {3.6f, 33.0f}, {2.8f, 38.0f}, {0, 39.6f}}, {0, 0, 6.0f}), ORO);
    s.u(s.anello({0, 34.6f, 6.0f}, 4.5f, 0.34f), ORO), s.u(s.anello({0, 39.6f, 6.0f}, 3.5f, 0.3f), ORO), s.u(s.asta({0, 38.0f, 6.0f}, {0.4f, 29.8f, 6.0f}, 0.4f), FERRO), s.u(s.palla({0.4f, 29.0f, 6.0f}, 1.5f), FERRO);
    const V a{0.4f, 27.6f, 6.0f}, b{0.9f, 15.0f, 6.4f}; s.u((s.asta(a, b, 0.52f) + 0.12f * std::sin(s.p.y * 4.0f + s.p.x * 3.0f)) * 0.85f, PAGLIA); for (float y : {24.0f, 19.4f}) s.u(s.palla({0.7f, y, 6.2f}, 1.05f), PAGLIA); s.u(s.uovo({0.9f, 13.6f, 6.4f}, {1.3f, 1.8f, 1.3f}), PAGLIA);
}
static void lanterna(S& s) {                                                        // la lanterna da segnalazione, in volo: fiamma, gabbia, manico
    s.u(s.cily({0, 1.6f, 0}, 1.6f, 4.0f, 0.5f), COPRICAPO), s.u(s.anello({0, 3.4f, 0}, 3.6f, 0.45f), OTTONE), s.u(s.tornio({{0, 4.0f}, {2.6f, 4.0f}, {3.4f, 6.4f}, {2.8f, 10.0f}, {0, 10.4f}}), LUCE);
    for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i) + 0.4f, x = std::cos(a), z = std::sin(a); s.u(s.asta({3.7f * x, 3.6f, 3.7f * z}, {3.1f * x, 10.6f, 3.1f * z}, 0.32f), OTTONE); }
    s.u(s.anello({0, 7.2f, 0}, 3.7f, 0.28f), OTTONE), s.u(s.tornio({{0, 10.4f}, {3.8f, 10.4f}, {3.0f, 11.6f}, {1.9f, 12.2f}, {1.9f, 14.0f}, {2.5f, 14.6f}, {0, 15.4f}}), COPRICAPO), s.u(std::max(s.anelloz({0, 13.0f, 0}, 4.4f, 0.36f), 12.0f - s.p.y), ACCIAIO);
}
static void stazione(int k, S& s) {
    switch (k) {
        case 520: panca(s); break; case 521: valigie(s); break; case 522: carrello(s); break; case 523: respingente(s); break; case 524: colonna(s); break; case 525: lampione(s); break;
        case 526: semaforo(s, 0); break; case 527: semaforo(s, 1); break; case 528: semaforo(s, 2); break; case 529: campana(s); break; case 530: locomotiva(s, 0.35f); break; case 531: locomotiva(s, 0.35f + PI); break;
        case 532: vagone(s); break; case 533: pianale(s); break; case 534: lanterna(s); break;
    }
}
