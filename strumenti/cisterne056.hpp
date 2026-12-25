// Arredi delle Cisterne. Numeri da 500, come in NOMI di cisterne056.py. Il davanti e' verso +z.
#pragma once
static V attorno(V p, V c, float a) { const float s = std::sin(a), k = std::cos(a), x = p.x - c.x, z = p.z - c.z; return {c.x + x * k - z * s, p.y, c.z + x * s + z * k}; }
static void aggiungi(S& s, const S& q) { if (q.d < s.d) s.d = q.d, s.m = q.m; }
static void volantino(S& s, V c, float r, float giro_, Mat m) {                     // orizzontale, asse y
    s.u(s.anello(c, r, 0.62f), m), s.u(s.cily(c, 0.8f, 1.2f, 0.3f), OTTONE);
    for (int i = 0; i < 5; ++i) { const float a = giro_ + 2 * PI / 5 * static_cast<float>(i); s.u(s.asta(c, c + V{r * std::sin(a), 0, r * std::cos(a)}, 0.40f), m); }
}
static void idrovora(S& s, bool mezzo) {                                            // chiocciola, giunto, motore, mandata che sale
    s.u(s.cassa({0, 1.4f, 0}, {19.0f, 1.4f, 8.6f}, 0.4f), PIETRA); for (float z : {-5.6f, 5.6f}) s.u(s.cassa({0, 3.3f, z}, {17.4f, 0.8f, 1.1f}, 0.2f), FERRO);
    const V c{-9.6f, 14.0f, 0};
    s.u(fondi(s.cilx(c, 3.6f, 9.4f, 1.6f), s.asta(c + V{0, 5.0f, -5.4f}, c + V{0, 12.0f, -5.4f}, 3.5f), 2.0f), TURCHESE);
    s.u(s.cilx(c + V{-4.0f, 0, 0}, 0.7f, 6.4f, 0.3f), TURCHESE), s.u(s.cilx(c + V{-6.6f, 0, 0}, 2.6f, 3.3f, 0.3f), FERRO), s.u(s.cilx(c + V{-8.8f, 0, 0}, 0.7f, 4.9f, 0.2f), ACCIAIO);
    for (int i = 0; i < 10; ++i) { const float a = PI / 5 * static_cast<float>(i); s.u(s.cilx(c + V{-4.8f, 5.4f * std::cos(a), 5.4f * std::sin(a)}, 0.45f, 0.62f, 0.15f), OTTONE); }
    s.u(s.cily(c + V{0, 12.6f, -5.4f}, 0.7f, 5.1f, 0.2f), ACCIAIO), s.u(s.cily(c + V{0, 14.2f, -5.4f}, 0.7f, 5.1f, 0.2f), ACCIAIO), s.u(s.cily(c + V{0, 22.0f, -5.4f}, 8.0f, 3.4f, 0.3f), TURCHESE);
    for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i); s.u(s.cily(c + V{4.3f * std::sin(a), 13.4f, -5.4f + 4.3f * std::cos(a)}, 1.9f, 0.45f, 0.1f), OTTONE); }
    s.u(s.cassa({c.x, 5.0f, 0}, {3.0f, 2.4f, 6.4f}, 0.4f), TURCHESE);
    s.u(s.cilx({-2.8f, 14.0f, 0}, 3.0f, 1.3f, 0.1f), ACCIAIO), s.u(s.cilx({-1.8f, 14.0f, 0}, 1.1f, 3.4f, 0.2f), ROSSO); for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i) + (mezzo ? PI / 4 : 0.0f); s.u(s.cilx({-1.8f, 14.0f + 2.5f * std::cos(a), 2.5f * std::sin(a)}, 1.5f, 0.55f, 0.1f), OSSO); }
    s.u(s.cilx({9.4f, 14.0f, 0}, 7.4f, 6.6f, 0.6f), FERRO); for (int i = 0; i < 16; ++i) { const float a = PI / 8 * static_cast<float>(i); s.u(s.cassa({9.4f, 14.0f + 6.9f * std::cos(a), 6.9f * std::sin(a)}, {6.0f, std::abs(std::cos(a)) * 0.7f + 0.28f, std::abs(std::sin(a)) * 0.7f + 0.28f}, 0.1f), FERRO); }
    s.u(s.cilx({17.2f, 14.0f, 0}, 1.0f, 6.0f, 0.5f), ACCIAIO), s.u(s.cassa({9.4f, 6.0f, 0}, {6.0f, 2.2f, 5.4f}, 0.3f), FERRO), s.u(s.cassa({9.4f, 21.8f, 1.2f}, {3.0f, 1.6f, 2.4f}, 0.3f), RUGGINE), s.u(s.cassa({9.4f, 14.2f, 7.6f}, {2.4f, 1.3f, 0.3f}, 0.1f), OTTONE);
    s.u(s.asta({9.4f, 23.0f, -1.0f}, {13.0f, 25.0f, -6.0f}, 0.6f), NERO), s.u(s.asta({13.0f, 25.0f, -6.0f}, {15.6f, 3.0f, -8.0f}, 0.6f), NERO);
}
static void valvola(S& s) {
    s.u(s.cily({0, 1.0f, 0}, 1.0f, 6.8f, 0.3f), PIETRA), s.u(s.cily({0, 2.7f, 0}, 0.7f, 5.2f, 0.2f), ACCIAIO), s.u(s.cily({0, 9.0f, 0}, 6.4f, 3.2f, 0.2f), TURCHESE);
    for (int i = 0; i < 6; ++i) { const float a = PI / 3 * static_cast<float>(i); s.u(s.cily({4.3f * std::sin(a), 3.4f, 4.3f * std::cos(a)}, 0.6f, 0.55f, 0.1f), OTTONE); }
    s.u(fondi(s.palla({0, 17.0f, 0}, 5.0f), s.cilx({0, 17.0f, 0}, 7.6f, 3.0f, 0.3f), 1.6f), TURCHESE); for (float x : {-8.0f, 8.0f}) s.u(s.cilx({x, 17.0f, 0}, 0.8f, 4.6f, 0.2f), ACCIAIO), s.u(s.cilx({x * 1.18f, 17.0f, 0}, 0.8f, 4.6f, 0.2f), TURCHESE);
    s.u(s.cily({0, 22.6f, 0}, 0.8f, 3.8f, 0.2f), ACCIAIO), s.u(s.tornio({{0, 22}, {3.0f, 22}, {2.4f, 26}, {1.5f, 28}, {0, 28}}), TURCHESE), s.u(s.cily({0, 31.0f, 0}, 4.0f, 0.75f, 0.1f), ACCIAIO), volantino(s, {0, 34.2f, 0}, 6.6f, 0.2f, ROSSO);
    s.u(s.cilz({0, 17.4f, 5.4f}, 0.9f, 2.6f, 0.2f), OTTONE), s.u(s.cilz({0, 17.4f, 6.3f}, 0.2f, 2.0f, 0.05f), OSSO), s.u(s.asta({0, 17.0f, 6.7f}, {1.1f, 18.5f, 6.7f}, 0.22f), NERO);
}
static void bombole(S& s) {
    s.u(s.cassa({0, 0.8f, 0}, {12.6f, 0.8f, 5.4f}, 0.2f), LEGNOX); for (float x : {-12.0f, 12.0f}) s.u(s.cassa({x, 16.0f, -4.4f}, {0.8f, 15.4f, 0.8f}, 0.2f), LEGNOY); for (float y : {11.0f, 25.0f}) s.u(s.cassa({0, y, -4.4f}, {12.0f, 1.1f, 0.7f}, 0.2f), LEGNOX);
    for (int i = 0; i < 3; ++i) { const float x = -7.8f + 7.8f * static_cast<float>(i), h = i == 1 ? 25.0f : 27.5f; const Mat m = i == 1 ? ROSSO : i ? BLU : TURCHESE;
        s.u(s.asta({x, 4.8f, 0.2f}, {x, h, 0.2f}, 3.35f), m), s.u(s.cily({x, 3.0f, 0.2f}, 1.6f, 3.0f, 0.2f), FERRO), s.u(s.cily({x, h + 3.8f, 0.2f}, 1.2f, 1.0f, 0.2f), OTTONE), s.u(s.cilx({x + 1.2f, h + 4.2f, 0.2f}, 1.2f, 0.6f, 0.1f), OTTONE), volantino(s, {x, h + 5.8f, 0.2f}, 1.7f, 0, ACCIAIO), s.u(s.cily({x, h - 4.4f, 0.2f}, 0.9f, 3.48f, 0.1f), OSSO), s.u(s.cassa({x, 14.0f, 3.5f}, {1.5f, 2.1f, 0.25f}, 0.1f), OSSO); }
    s.u((s.cassa({0, 18.4f + 0.3f * std::cos(s.p.x * 1.4f), 3.7f}, {11.6f, 0.45f, 0.45f}, 0.3f)) * 0.8f, ACCIAIO);
}
static void scafandro(S& s) {                                                       // l'attrezzatura di ricambio su un manichino di legno
    s.u(s.cassa({0, 0.7f, 0}, {8.6f, 0.7f, 1.2f}, 0.2f), LEGNOX), s.u(s.cassa({0, 0.7f, 0}, {1.2f, 0.7f, 8.6f}, 0.2f), LEGNOZ), s.u(s.cily({0, 14.0f, 0}, 13.0f, 1.1f, 0.2f), LEGNOY);
    const float g = 0.7f * (rumore({s.p.x * 0.35f, s.p.y * 0.30f, s.p.z * 0.35f}) - 0.5f) + 0.35f * std::sin(s.ang() * 7.0f + 0.2f * s.p.y);
    s.u((fondi(s.uovo({0, 25.0f, 0}, {7.8f, 9.0f, 5.0f}), s.uovo({0, 14.0f, 0}, {6.0f, 8.0f, 3.8f}), 3.0f) - 0.5f * g) * 0.75f, STOFFA);
    for (float x : {-1.0f, 1.0f}) { s.u((s.asta({x * 7.0f, 30.0f, 0}, {x * 10.4f, 17.0f, 1.0f}, 2.7f, 2.1f) - 0.4f * g) * 0.75f, STOFFA), s.u(s.asta({x * 10.4f, 17.2f, 1.0f}, {x * 10.6f, 15.6f, 1.0f}, 2.3f), OTTONE), s.u(s.asta({x * 10.7f, 14.4f, 1.0f}, {x * 10.9f, 11.0f, 1.2f}, 1.7f, 1.2f), NERO);
        s.u((s.asta({x * 3.1f, 12.0f, 0}, {x * 3.6f, 3.6f, 0.6f}, 2.9f, 2.4f) - 0.4f * g) * 0.75f, STOFFA), s.u(s.cassa({x * 5.6f, 1.9f, 5.2f}, {2.2f, 1.9f, 3.9f}, 1.1f), CUOIO), s.u(s.cassa({x * 5.6f, 0.5f, 5.2f}, {2.4f, 0.5f, 4.2f}, 0.2f), FERRO), s.u(s.cassa({x * 5.6f, 1.7f, 8.4f}, {2.1f, 1.5f, 1.2f}, 0.9f), OTTONE); }
    s.u(std::max(s.uovo({0, 30.0f, 0}, {8.8f, 5.8f, 6.4f}), 29.4f - s.p.y) * 0.85f, RAME); for (int i = 0; i < 12; ++i) { const float a = PI / 6 * (static_cast<float>(i) + 0.5f); s.u(s.palla({8.7f * std::sin(a), 30.0f, 6.3f * std::cos(a)}, 0.62f), ACCIAIO); }
    const V c{0, 41.4f, 0}; s.u(s.cily({0, 36.0f, 0}, 0.8f, 5.0f, 0.3f), OTTONE), s.u(s.uovo(c, {5.6f, 5.9f, 5.7f}), RAME), s.u(std::max(s.uovo(c, {5.9f, 6.2f, 6.0f}), std::abs(s.p.x) - 0.35f), OTTONE);
    auto oblo = [&](V w, float r) { S e; e.p = w; e.u(e.cilz({0, 0, 5.3f}, 0.9f, r + 0.8f, 0.2f), OTTONE), e.u(e.cilz({0, 0, 5.75f}, 0.6f, r, 0.2f), NERO), e.u(e.anelloz({0, 0, 6.2f}, r + 0.3f, 0.4f), OTTONE); e.u(std::max(std::min(e.cassa({0, 0, 6.5f}, {0.22f, r, 0.2f}), e.cassa({0, 0, 6.5f}, {r, 0.22f, 0.2f})), -9.0f), OTTONE); e.u(e.asta({-r * 0.55f, r * 0.15f, 6.4f}, {-r * 0.1f, r * 0.6f, 6.4f}, 0.22f), OSSO); aggiungi(s, e); };
    const V h = s.p - c; oblo({h.x, h.y + 0.4f, h.z}, 2.5f), oblo({-h.z, h.y + 0.4f, h.x}, 1.7f), oblo({h.z, h.y + 0.4f, -h.x}, 1.7f);
    s.u(s.cassa({0, 23.0f, 5.4f}, {2.8f, 1.7f, 0.7f}, 0.5f), FERRO); for (float x : {-2.2f, 2.2f}) s.u(s.asta({x, 24.0f, 5.3f}, {x, 29.6f, 5.8f}, 0.4f), CUOIO);
}
static void barca(S& s) {                                                           // un battellino a remi lungo z, con le ordinate, due banchi e i remi dentro
    const V p = s.p; const float u = p.z / 21.0f, largo = 8.6f * std::sqrt(std::max(0.02f, 1.0f - std::pow(std::abs(u), 2.6f))) * (u < -0.7f ? 1.05f : 1.0f), bordo = 10.4f + 3.4f * u * u, sotto = 1.6f + 3.0f * std::pow(std::abs(u), 3.0f);
    const float alto = cl((p.y - sotto) / std::max(1.0f, bordo - sotto), 0, 1), fianco = largo * (0.52f + 0.48f * std::sqrt(alto)), guscio = std::max(std::max((std::abs(p.x) - fianco) * 0.72f, (sotto - p.y) * 0.8f), std::max(p.y - bordo, std::abs(p.z) - 20.6f));
    const float cavo = std::max(std::max((std::abs(p.x) - fianco + 1.0f) * 0.72f, (sotto + 1.1f - p.y) * 0.8f), std::abs(p.z) - 19.2f), scafo = std::max(guscio, -cavo);
    s.u((scafo + 0.10f * std::max(0.0f, std::cos(p.y * 2.6f))) * 0.7f, alto > 0.86f ? ROSSO : alto > 0.30f ? OSSO : TURCHESE);
    s.u(std::max(std::abs((std::abs(p.x) - largo) * 0.8f) - 0.6f, std::max(std::abs(p.y - bordo) - 0.5f, std::abs(p.z) - 19.8f)) * 0.7f, LEGNOZ);
    for (float z : {-9.0f, 4.0f}) s.u(std::max(s.cassa({0, 8.6f, z}, {8.4f, 0.55f, 1.9f}, 0.2f), std::abs(p.x) - fianco + 0.4f) * 0.8f, LEGNOX);
    for (float z : {-14.0f, -3.0f, 10.0f, 15.0f}) s.u(std::max(std::max(guscio + 0.8f, -cavo - 0.7f), std::abs(p.z - z) - 0.5f) * 0.7f, LEGNOX);
    s.u(s.cassa({0, 6.0f, -20.4f}, {4.4f, 4.6f, 0.5f}, 0.2f), LEGNOX), s.u(s.asta({0, 2.0f, 20.0f}, {0, 15.0f, 21.4f}, 0.8f), LEGNOY), s.u(s.anelloz({0, 13.0f, 22.0f}, 1.0f, 0.28f), ACCIAIO);
    for (float x : {-1.0f, 1.0f}) { s.u(s.asta({x * 2.2f, 10.2f, -16.0f}, {x * 3.6f, 10.6f, 10.0f}, 0.62f), LEGNOZ), s.u(s.cassa({x * 3.8f, 10.8f, 14.0f}, {1.5f, 0.35f, 4.2f}, 0.3f), ROSSO), s.u(s.asta({x * 8.4f, 10.4f, -3.0f}, {x * 8.4f, 13.0f, -3.0f}, 0.42f), ACCIAIO); }
}
static void cima(S& s) {                                                            // un cavo da ormeggio arrotolato, col capo che si perde a terra
    for (int j = 0; j < 4; ++j) for (int i = 0; i < 2 + (j < 2); ++i) { const float r = 8.0f - 2.1f * static_cast<float>(i) - 0.3f * static_cast<float>(j), y = 1.2f + 2.0f * static_cast<float>(j); s.u((s.anello({0.4f * std::sin(static_cast<float>(j) * 2.0f), y, 0.4f * std::cos(static_cast<float>(j) * 2.0f)}, r, 1.18f) + 0.16f * std::cos(s.ang() * r * 1.7f + s.rho() * 2.2f + s.p.y * 1.5f)) * 0.8f, PAGLIA); }
    s.u((s.asta({7.6f, 1.1f, 3.0f}, {11.6f, 1.1f, 7.0f}, 1.1f) + 0.14f * std::cos(s.p.z * 2.2f)) * 0.8f, PAGLIA), s.u((s.asta({11.6f, 1.1f, 7.0f}, {7.6f, 1.1f, 11.4f}, 1.1f) + 0.14f * std::cos(s.p.z * 2.2f)) * 0.8f, PAGLIA), s.u(s.cilx({7.4f, 1.2f, 11.6f}, 0.6f, 1.35f, 0.3f), FERRO);
}
static void boa(S& s, bool accesa) {                                                // gavitello di lamiera con la gabbia e la lampada
    s.u(s.tornio({{0, 0}, {5.0f, 0}, {8.6f, 4.0f}, {9.4f, 9.0f}, {8.4f, 13.4f}, {5.4f, 16.0f}, {0, 16.0f}}), s.p.y > 5.4f && s.p.y < 10.6f ? OSSO : ROSSO), s.u(s.anello({0, 9.0f, 0}, 9.6f, 0.9f), NERO);
    for (int i = 0; i < 4; ++i) { const float a = PI / 2 * static_cast<float>(i) + PI / 4; s.u(s.asta({4.6f * std::sin(a), 15.6f, 4.6f * std::cos(a)}, {2.0f * std::sin(a), 30.0f, 2.0f * std::cos(a)}, 0.5f), ACCIAIO); }
    s.u(s.anello({0, 22.4f, 0}, 3.3f, 0.42f), ACCIAIO), s.u(s.cily({0, 24.0f, 0}, 0.6f, 2.3f, 0.2f), FERRO), s.u(s.cily({0, 26.8f, 0}, 2.2f, 1.7f, 0.5f), accesa ? VAMPA : SANGUE), s.u(s.tornio({{0, 29.4f}, {2.9f, 29.4f}, {1.2f, 31.6f}, {0, 32.0f}}), FERRO);
    s.u(s.anelloz({0, 34.0f, 0}, 1.3f, 0.35f), ACCIAIO);
}
static void cavo(S& s, bool scarica) {                                              // una cassetta sventrata e due cavi spellati
    s.u(s.cassa({0, 15.0f, -3.0f}, {6.6f, 8.6f, 2.6f}, 0.4f), FERRO); s.via(s.cassa({0, 15.0f, 0.2f}, {5.4f, 7.4f, 2.4f}, 0.2f)); s.u(s.cassa({0, 15.0f, -2.6f}, {5.6f, 7.6f, 0.3f}, 0.1f), OSSO);
    for (float x : {-3.0f, 0.0f, 3.0f}) s.u(s.cassa({x, 18.4f, -1.8f}, {1.0f, 2.2f, 0.6f}, 0.2f), CERAMICA), s.u(s.cilz({x, 13.4f, -1.8f}, 0.5f, 0.8f, 0.1f), RAME);
    { S q; q.p = attorno(s.p, {-6.6f, 0, -0.4f}, -1.9f); q.u(q.cassa({0, 15.0f, -0.2f}, {6.2f, 8.2f, 0.35f}, 0.2f), FERRO), q.u(q.cassa({0, 17.0f, 0.3f}, {2.6f, 2.6f, 0.2f}, 0.1f), ORO), q.u(q.asta({0.6f, 18.8f, 0.6f}, {-0.6f, 16.9f, 0.6f}, 0.35f), NERO), q.u(q.asta({-0.6f, 16.9f, 0.6f}, {0.7f, 17.0f, 0.6f}, 0.3f), NERO), q.u(q.asta({0.7f, 17.0f, 0.6f}, {-0.5f, 15.2f, 0.6f}, 0.35f), NERO); aggiungi(s, q); }
    for (float x : {-4.6f, 4.6f}) s.u(s.cassa({x, 3.4f, -3.4f}, {0.7f, 3.4f, 0.7f}, 0.1f), ACCIAIO);
    auto filo = [&](V a, V b, V c, V d, Mat m) { s.u(std::min(s.asta(a, b, 0.75f), std::min(s.asta(b, c, 0.75f), s.asta(c, d, 0.75f))), m); const V t = norm(d - c); s.u(s.asta(d, d + t * 2.6f, 0.42f), RAME); };
    filo({-1.0f, 9.4f, -1.0f}, {-2.4f, 3.0f, 3.0f}, {-6.0f, 0.8f, 7.6f}, {-9.6f, 1.6f, 9.6f}, NERO), filo({2.6f, 9.4f, -1.0f}, {4.4f, 4.0f, 2.6f}, {5.0f, 0.8f, 7.4f}, {8.8f, 2.6f, 10.6f}, ROSSO);
    if (scarica) { V a{-12.0f, 2.2f, 10.8f}; const V z{11.0f, 4.0f, 11.8f}; for (int i = 1; i < 9; ++i) { const float u = static_cast<float>(i) / 8.0f; V b = a; b = V{-12.0f + (z.x + 12.0f) * u, 2.2f + 1.8f * u + 6.4f * std::sin(PI * u) * (0.5f + caso(i, 3, 1)), 10.8f + u + 2.6f * (caso(i, 5, 2) - 0.5f)}; if (i == 8) b = z; s.u(s.asta(a, b, 0.42f), LUCE); if (i % 3 == 1) s.u(s.asta(b, b + V{1.0f, 3.6f * caso(i, 2, 2) + 1.0f, 0.8f}, 0.28f, 0.12f), LUCE); a = b; } s.u(std::min(s.palla({-12.0f, 2.2f, 10.8f}, 1.2f), s.palla(z, 1.2f)), LUCE); }
}
static void remi(S& s) {                                                            // rastrelliera: fiocine, un remo, un mezzo marinaio
    for (float x : {-10.6f, 10.6f}) s.u(s.cassa({x, 12.0f, -2.0f}, {0.9f, 12.0f, 0.9f}, 0.2f), LEGNOY), s.u(s.cassa({x, 0.7f, 0}, {1.0f, 0.7f, 5.0f}, 0.2f), LEGNOZ); for (float y : {6.0f, 21.0f}) s.u(s.cassa({0, y, -2.0f}, {11.4f, 0.9f, 1.1f}, 0.2f), LEGNOX);
    for (int i = 0; i < 4; ++i) { const float x = -7.4f + 4.9f * static_cast<float>(i); const V a{x, 0.6f, 2.8f}, b{x + 0.5f, i == 1 ? 34.0f : 38.0f, -1.6f};
        s.u(s.asta(a, b, 0.62f), LEGNOY); if (i == 1) { s.u(s.cassa(b + V{0, 5.0f, -0.6f}, {2.1f, 6.4f, 0.4f}, 0.4f), ROSSO), s.u(s.cassa(b + V{0, 3.0f, -0.5f}, {2.15f, 0.8f, 0.45f}, 0.3f), OSSO); continue; }
        if (i == 3) { s.u(s.asta(b, b + V{0, 5.0f, -0.6f}, 0.7f, 0.2f), ACCIAIO), s.u(std::max(s.anelloz(b + V{1.7f, 1.6f, -0.2f}, 1.7f, 0.42f), b.y + 1.2f - s.p.y - 9.0f * (s.p.x > b.x + 1.7f)), ACCIAIO); continue; }
        s.u(s.cassa(b + V{0, 0.8f, 0}, {2.3f, 0.45f, 0.5f}, 0.2f), ACCIAIO); for (float w : {-2.0f, 0.0f, 2.0f}) s.u(s.asta(b + V{w, 0.8f, 0}, b + V{w, 6.8f, -0.6f}, 0.42f, 0.12f), ACCIAIO), s.u(s.asta(b + V{w, 6.0f, -0.6f}, b + V{w + 0.9f, 4.4f, -0.5f}, 0.25f, 0.1f), ACCIAIO); }
}
static void cisterna(int k, S& s) {
    switch (k) {
        case 500: idrovora(s, false); break; case 501: idrovora(s, true); break; case 502: valvola(s); break; case 503: bombole(s); break; case 504: scafandro(s); break; case 505: barca(s); break;
        case 506: cima(s); break; case 507: boa(s, false); break; case 508: boa(s, true); break; case 509: cavo(s, false); break; case 510: cavo(s, true); break; case 511: remi(s); break;
    }
}
