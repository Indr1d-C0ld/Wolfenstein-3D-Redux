// Le quattro armi nuove di profilo, come stanno a terra, e i loro colpi. La canna guarda verso +x. Numeri: vedi NOMI in terra054.py
#pragma once
static float penne(const S& s, V c, float lungo, float largo) {                       // tre alette in fondo a un dardo che guarda verso +x
    float d = 1e6f;
    for (int i = 0; i < 3; ++i) { const float a = 2.0944f * static_cast<float>(i); const V q = s.p - c; const float r = q.y * std::cos(a) + q.z * std::sin(a), l = -q.y * std::sin(a) + q.z * std::cos(a), t = cl((q.x + lungo) / (2 * lungo), 0, 1); d = std::min(d, std::max(std::max(std::abs(l) - 0.16f, std::abs(q.x) - lungo), std::max(-r, r - largo * (1.05f - 0.75f * t))) * 0.8f); }
    return d;
}
static void un_dardo(S& s, V c, float mezzo, float k = 1.0f, Mat penna = ROSSO) {
    s.u(s.cilx(c, mezzo, 0.42f * k, 0.1f), LEGNOX), s.u(penne(s, c + V{-mezzo + 2.6f * k, 0, 0}, 2.3f * k, 1.9f * k), penna);
    s.u(s.asta(c + V{mezzo - 0.6f, 0, 0}, c + V{mezzo + 2.6f * k, 0, 0}, 0.85f * k, 0.12f), ACCIAIO), s.u(s.cilx(c + V{-mezzo - 0.2f, 0, 0}, 0.4f, 0.55f * k, 0.1f), OSSO);
}
static void cartuccia(S& s, V c, bool stesa, Mat tubo = ROSSO, float k = 1.0f) {
    if (stesa) s.u(s.cilx(c + V{0.8f * k, 0, 0}, 2.5f * k, 1.15f * k, 0.15f), tubo), s.u(s.cilx(c + V{-2.4f * k, 0, 0}, 0.9f * k, 1.3f * k, 0.15f), OTTONE), s.u(s.cilx(c + V{-3.35f * k, 0, 0}, 0.12f, 0.45f * k, 0.05f), ACCIAIO);
    else s.u(s.cily(c + V{0, 2.6f * k, 0}, 2.3f * k, 1.15f * k, 0.15f), tubo), s.u(s.cily(c + V{0, 0.7f * k, 0}, 0.7f * k, 1.3f * k, 0.15f), OTTONE), s.u(s.cily(c + V{0, 4.95f * k, 0}, 0.12f, 0.75f * k, 0.05f), FERRO);
}
static void arsenale(int k, S& s) {
    const V p = s.p;
    switch (k) {
        case 400: {                                                                   // doppietta: due canne, cani esterni, calcio di noce con il calciolo
            const float y = 7.2f;
            for (float z : {-0.72f, 0.72f}) { s.u(s.cilx({9.6f, y + 0.8f, z}, 12.4f, 0.74f, 0.1f), FERRO), s.u(s.cilx({-2.2f, y + 0.8f, z}, 0.7f, 0.92f, 0.1f), ACCIAIO); s.via(s.cilx({22.2f, y + 0.8f, z}, 0.8f, 0.42f)); }
            s.u(s.cassa({9.6f, y + 1.55f, 0}, {12.2f, 0.18f, 0.26f}, 0.05f), ACCIAIO), s.u(s.palla({21.2f, y + 1.85f, 0}, 0.34f), OTTONE);
            s.u(s.asta({0.6f, y - 0.35f, 0}, {7.6f, y - 0.05f, 0}, 1.35f, 0.95f), LEGNOX), s.u(s.cassa({8.4f, y - 0.1f, 0}, {0.5f, 0.6f, 0.7f}, 0.2f), ACCIAIO);
            s.u(s.cassa({-4.8f, y + 0.1f, 0}, {2.6f, 1.35f, 1.35f}, 0.5f), ACCIAIO), s.via(s.cilz({-4.6f, y, 1.4f}, 0.14f, 0.95f) + 0.0f), s.u(s.cilz({-4.6f, y, 1.25f}, 0.2f, 0.68f, 0.05f), ACCIAIO);
            for (float z : {-1.1f, 1.1f}) s.u(s.asta({-5.6f, y + 0.8f, z}, {-6.3f, y + 2.5f, z}, 0.36f), FERRO), s.u(s.asta({-6.3f, y + 2.5f, z}, {-7.3f, y + 2.9f, z}, 0.34f, 0.22f), FERRO);
            s.u(s.asta({-5.0f, y + 1.45f, 0}, {-7.6f, y + 1.5f, 0}, 0.36f), ACCIAIO);
            s.u(s.asta({-7.0f, y - 0.3f, 0}, {-11.4f, y - 1.9f, 0}, 1.15f, 1.25f), LEGNOX), s.u(s.cassa({-16.4f, y - 3.2f, 0}, {5.4f, 1.8f, 0.95f}, 0.7f) + 0.03f * (p.x + 16.4f), LEGNOX), s.u(s.cassa({-21.9f, y - 3.4f, 0}, {0.45f, 2.05f, 1.0f}, 0.3f), CUOIO);
            s.u(s.anelloz({-6.4f, y - 1.9f, 0}, 1.2f, 0.26f), FERRO), s.u(s.asta({-6.2f, y - 1.2f, 0}, {-6.6f, y - 2.4f, 0}, 0.2f), ACCIAIO);
            break; }
        case 401: {                                                                   // balestra: appoggiata sul teniere, l'arco di traverso
            const float y = 6.2f;
            s.u(s.asta({-6.0f, y - 0.5f, 0}, {13.6f, y - 0.2f, 0}, 1.45f, 1.05f), LEGNOX), s.u(s.asta({-6.0f, y - 0.7f, 0}, {-10.4f, y - 2.1f, 0}, 1.2f, 1.25f), LEGNOX), s.u(s.cassa({-14.8f, y - 3.0f, 0}, {4.8f, 1.7f, 0.95f}, 0.7f), LEGNOX);
            s.u(s.cassa({4.6f, y + 0.95f, 0}, {8.8f, 0.3f, 0.55f}, 0.1f), FERRO), s.u(s.cassa({-3.2f, y + 0.9f, 0}, {2.2f, 0.55f, 1.0f}, 0.15f), ACCIAIO), s.u(s.cilz({-1.6f, y + 1.2f, 0}, 0.6f, 0.75f, 0.1f), OSSO), s.u(s.cassa({-5.0f, y + 2.0f, 0}, {0.18f, 0.9f, 0.6f}, 0.08f), ACCIAIO);
            const float u = std::abs(p.z) / 12.6f, x = 13.8f - 5.4f * u * u, pende = 10.8f * u / 12.6f;            // l'arco, teso
            s.u(std::max(std::hypot(std::max(0.0f, std::abs(p.x - x) / std::sqrt(1 + pende * pende) - 0.12f), std::max(0.0f, std::abs(p.y - y - 0.1f) - 0.62f + 0.25f * u)) - 0.24f, std::abs(p.z) - 12.6f) * 0.8f, ACCIAIO);
            for (float z : {-1.0f, 1.0f}) s.u(s.asta({8.5f, y + 0.1f, z * 12.4f}, {-1.4f, y + 1.35f, z * 0.4f}, 0.22f), PAGLIA), s.u(s.cassa({8.5f, y + 0.1f, z * 12.5f}, {0.5f, 0.65f, 0.35f}, 0.15f), FERRO), s.u(s.asta({12.4f, y - 1.2f, z * 1.2f}, {14.8f, y + 0.9f, z * 1.2f}, 0.24f), PAGLIA);
            s.u(std::hypot(std::hypot(p.x - 15.4f, p.z) - 1.9f, p.y - y + 0.4f) - 0.3f, ACCIAIO), s.u(s.anelloz({-5.6f, y - 2.2f, 0}, 1.15f, 0.25f), FERRO);
            un_dardo(s, {6.2f, y + 1.7f, 0}, 7.4f, 0.8f);
            break; }
        case 402: {                                                                   // pistola lanciarazzi
            const float y = 6.0f;
            s.u(s.cilx({2.6f, y, 0}, 5.4f, 1.55f, 0.2f), FELDGRAU), s.u(s.cilx({7.6f, y, 0}, 0.7f, 1.8f, 0.2f), ACCIAIO), s.via(s.cilx({8.2f, y, 0}, 0.8f, 1.15f)), s.u(s.cilx({0.6f, y, 0}, 0.35f, 1.72f, 0.1f), ACCIAIO), s.u(s.cilx({-2.6f, y, 0}, 0.35f, 1.72f, 0.1f), ACCIAIO);
            s.u(s.cassa({3.0f, y + 1.65f, 0}, {4.2f, 0.22f, 0.26f}, 0.05f), FELDGRAU), s.u(s.cassa({7.4f, y + 2.2f, 0}, {0.45f, 0.45f, 0.14f}, 0.05f), FERRO);
            s.u(s.cilx({-3.5f, y, 0}, 0.6f, 1.68f, 0.3f), ACCIAIO), s.u(s.cassa({-2.2f, y - 1.9f, 0}, {2.6f, 0.7f, 0.8f}, 0.25f), ACCIAIO), s.u(s.cilz({0.6f, y - 1.9f, 0}, 1.0f, 0.5f, 0.1f), OTTONE);
            s.u(s.asta({-3.8f, y - 1.6f, 0}, {-5.8f, 1.5f, 0}, 1.15f, 1.3f), LEGNOY), s.u(s.asta({-4.1f, y + 0.6f, 0}, {-5.2f, y + 2.0f, 0}, 0.42f, 0.34f), FERRO), s.u(s.anelloz({-1.4f, y - 3.2f, 0}, 1.2f, 0.26f), ACCIAIO), s.u(s.anelloz({-6.3f, 0.9f, 0}, 0.6f, 0.2f), ACCIAIO), s.u(s.palla({-4.9f, 3.0f, 1.15f}, 0.32f), OTTONE);
            break; }
        case 403: {                                                                   // lanciafiamme: la lancia sopra, la bombola sotto
            const float y = 10.6f;
            s.u(s.cilx({1.0f, y, 0}, 10.6f, 1.25f, 0.2f), FELDGRAU); for (float x : {-8.6f, 1.0f, 11.2f}) s.u(s.cilx({x, y, 0}, 0.45f, 1.45f, 0.15f), ACCIAIO);
            const float r = std::hypot(p.y - y, p.z), a = std::remainder(std::atan2(p.z, p.y - y), PI / 3); float m = std::max(s.cilx({16.2f, y, 0}, 4.8f, 1.5f, 0.1f), 1.22f - r);
            for (float x : {13.0f, 15.2f, 17.4f, 19.6f}) m = std::max(m, 0.55f - std::hypot(a * 1.4f, p.x - x)); s.u(m * 0.8f, ACCIAIO), s.u(s.cilx({15.6f, y, 0}, 4.4f, 0.6f), FERRO), s.u(s.cilx({21.2f, y, 0}, 0.9f, 0.85f, 0.15f), OTTONE);
            s.u(s.asta({-7.6f, y + 1.7f, 0.5f}, {20.6f, y + 1.9f, 0.5f}, 0.34f), OTTONE), s.u(s.cilz({-4.6f, y + 3.0f, 0}, 0.5f, 1.35f, 0.15f), OTTONE), s.u(s.cilz({-4.6f, y + 3.0f, 0}, 0.62f, 1.05f, 0.05f), OSSO), s.u(s.asta({-4.6f, y + 3.0f, 0.7f}, {-3.9f, y + 3.6f, 0.7f}, 0.14f), FERRO);
            s.u(s.asta({9.4f, y - 1.0f, 0}, {9.0f, y - 6.2f, 0}, 0.85f, 0.95f), CUOIO), s.u(s.asta({-7.2f, y - 1.2f, 0}, {-8.8f, y - 5.6f, 0}, 0.95f, 1.05f), CUOIO), s.u(s.anelloz({-5.0f, y - 2.2f, 0}, 1.15f, 0.26f), ACCIAIO), s.u(s.anelloz({6.2f, y + 1.9f, 0.8f}, 0.75f, 0.22f), ROSSO);
            s.u(s.cilx({1.4f, 3.2f, 0}, 6.4f, 3.0f, 1.4f), FELDGRAU), s.u(s.cilx({1.4f, 3.2f, 0}, 1.0f, 3.06f, 0.05f), ROSSO); for (float x : {-2.6f, 5.4f}) s.u(s.cilx({x, 3.2f, 0}, 0.45f, 3.12f, 0.1f), ACCIAIO), s.u(s.cassa({x, 7.6f, 0}, {0.4f, 1.8f, 0.5f}, 0.1f), ACCIAIO);
            s.u(s.cilx({-5.8f, 3.2f, 0}, 1.0f, 0.8f, 0.15f), OTTONE), s.u(s.asta({-6.6f, 3.2f, 0}, {-7.6f, y - 1.0f, 0}, 0.42f), NERO);
            break; }
        case 404: {                                                                   // scatola di pallettoni aperta, qualcuno fuori
            s.u(s.cassa({-0.6f, 2.6f, -0.8f}, {5.2f, 2.6f, 3.6f}, 0.25f), COTTO), s.via(s.cassa({-0.6f, 4.8f, -0.8f}, {4.7f, 2.4f, 3.1f}, 0.1f));
            s.u(s.cassa({-0.6f, 2.6f, 2.86f}, {3.6f, 1.5f, 0.12f}, 0.05f), PAGLIA), s.u(s.cassa({-0.6f, 7.6f, -4.9f}, {5.2f, 2.6f, 0.22f}, 0.1f) + 0.0f, COTTO);
            for (int i = 0; i < 4; ++i) for (int j = 0; j < 2; ++j) cartuccia(s, {-4.0f + 2.3f * static_cast<float>(i), 1.8f, -2.2f + 2.7f * static_cast<float>(j)}, false, ROSSO, 0.9f);
            cartuccia(s, {4.2f, 1.3f, 4.6f}, true), cartuccia(s, {-3.6f, 1.3f, 5.4f}, true);
            break; }
        case 405: {                                                                   // fascio di dardi con la cinghia
            for (int i = 0; i < 5; ++i) { const float a = 1.2566f * static_cast<float>(i); un_dardo(s, {0.6f * static_cast<float>(i % 2), 2.5f + 1.25f * std::cos(a), 1.25f * std::sin(a)}, 8.6f, 1.0f, i % 2 ? OSSO : ROSSO); }
            un_dardo(s, {-0.5f, 2.5f, 0}, 8.6f);
            for (float x : {-1.8f, 4.0f}) s.u(std::max(std::abs(std::hypot(p.y - 2.5f, p.z) - 2.0f) - 0.22f, std::abs(p.x - x) - 0.7f), CUOIO), s.u(s.cassa({x, 2.5f, 2.1f}, {0.45f, 0.6f, 0.2f}, 0.05f), OTTONE);
            break; }
        case 406: {                                                                   // tre razzi in una scatola di latta con le strisce
            s.u(s.cassa({0, 2.2f, 0}, {5.6f, 2.2f, 2.8f}, 0.35f), FELDGRAU), s.via(s.cassa({0, 4.0f, 0}, {5.1f, 1.6f, 2.3f}, 0.1f)), s.u(s.cassa({0, 1.9f, 2.86f}, {4.4f, 0.5f, 0.1f}, 0.05f), ROSSO);
            for (int i = 0; i < 3; ++i) { const float x = -3.3f + 3.3f * static_cast<float>(i); s.u(s.cily({x, 4.2f, 0}, 2.9f, 1.42f, 0.15f), i == 1 ? OSSO : ROSSO), s.u(s.cily({x, 7.5f, 0}, 0.55f, 1.62f, 0.15f), OTTONE), s.u(s.cily({x, 8.1f, 0}, 0.1f, 0.55f, 0.05f), ACCIAIO); }
            for (float x : {-5.8f, 5.8f}) s.u(s.cassa({x, 2.6f, 0}, {0.3f, 0.9f, 0.9f}, 0.1f), ACCIAIO);
            break; }
        case 407: {                                                                   // tanica di miscela, con la croce stampata e tre maniglie
            float t = s.cassa({0, 7.2f, 0}, {6.0f, 7.0f, 2.6f}, 0.9f);
            for (float a : {-1.0f, 1.0f}) t = std::max(t, -s.asta({-4.2f, 7.0f - a * 4.6f, 3.0f}, {4.2f, 7.0f + a * 4.6f, 3.0f}, 0.75f)), t = std::max(t, -s.asta({-4.2f, 7.0f - a * 4.6f, -3.0f}, {4.2f, 7.0f + a * 4.6f, -3.0f}, 0.75f));
            s.u(t, ROSSO), s.u(s.cassa({0, 7.2f, 0}, {6.2f, 0.35f, 2.75f}, 0.2f) + (std::abs(p.z) > 2.2f && std::abs(p.x) < 5.6f ? 1.0f : 0.0f), ROSSO);
            for (float z : {-1.6f, 0.0f, 1.6f}) s.u(s.asta({-3.0f, 15.9f, z}, {1.6f, 15.9f, z}, 0.42f), ROSSO), s.u(s.asta({-3.0f, 15.9f, z}, {-3.4f, 14.0f, z}, 0.42f), ROSSO), s.u(s.asta({1.6f, 15.9f, z}, {2.0f, 14.0f, z}, 0.42f), ROSSO);
            s.u(s.cily({4.3f, 15.0f, 0}, 1.0f, 1.25f, 0.2f), FERRO), s.u(s.cily({4.3f, 16.2f, 0}, 0.4f, 1.55f, 0.15f), OTTONE), s.u(s.asta({4.3f, 16.4f, 0}, {2.4f, 16.9f, 0}, 0.3f), ACCIAIO);
            break; }
        default: un_dardo(s, {0, 1.0f, 0}, 7.6f); break;                              // un dardo solo: a terra, piantato, in volo
    }
}
