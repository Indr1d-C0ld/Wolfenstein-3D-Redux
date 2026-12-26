// Le sezioni non di serie, viste sull'arma: tredici per ognuna delle otto. I numeri sono quelli di `indice` in fogge.cpp, più dieci.
//   0-2 canna   3-5 castello   6-7 presa   8-10 mira   11-12 alimentazione
// Si compila con -DFOGGE dentro arsenale054.cpp. In fondo, lo strato dei segni: dice al gioco dove cadono graffi, chiazze, tacche e fascia.
#pragma once
static float dentro(V p, float r) { return r - std::hypot(p.x, p.y); }                // per scavare un foro lungo la canna
static void alette(V p, Ris& e, float z0, float z1, float r, float passo) {           // dischi sottili per disperdere il calore
    const float k = std::abs(std::remainder(p.z - z0, passo)) / (passo * 0.5f), giu = r * 0.34f * cl((k - 0.46f) * 7.0f, 0, 1);
    uni(e, (cil(p, z0, z1, r, 0.0006f) + giu) * 0.55f, ACCIAIO);
}
static void cono(V p, Ris& e, float z0, float z1, float r0, float r1) {               // imbuto che nasconde la vampa
    const float u = cl((p.z - z0) / (z1 - z0), 0, 1), r = r0 + (r1 - r0) * u * u;
    uni(e, std::max(cil(p, z0, z1, r, 0.0008f), dentro(p, r - 0.0022f) - (p.z < z0 + 0.010f ? 1.0f : 0.0f)) * 0.75f, CANNA);
    uni(e, std::max(cil(p, z1 - 0.0045f, z1 + 0.001f, r1 + 0.0012f, 0.0008f), dentro(p, r1 - 0.0022f)), ACCIAIO);
    uni(e, cil(p, z0 - 0.004f, z0 + 0.007f, r0 + 0.0022f, 0.001f), OTTONE);
}
static void freno(V p, Ris& e, float z0, float lungo, float r) {                      // blocco squadrato con due finestre per lato
    float f = std::max(scatola(p - V{0, 0, z0 + lungo * 0.5f}, {r * 1.30f, r, lungo * 0.5f}, 0.002f), dentro(p, r * 0.45f));
    for (float k : {0.34f, 0.72f}) f = std::max(f, -scatola(p - V{0, 0, z0 + lungo * k}, {r * 2.0f, r * 0.56f, lungo * 0.105f}, 0.0006f));
    uni(e, f, ACCIAIO);
    uni(e, scatola(p - V{0, r, z0 + lungo * 0.5f}, {r * 0.30f, 0.0014f, lungo * 0.5f}, 0.0004f), CANNA);
}
static float spire(float h, float passo) { return 0.0009f * cl(std::sin(h * 6.2831853f / passo) * 2.0f, -1, 1); }
static void telo(V p, Ris& e, float d, float h) { uni(e, (d + spire(h + p.x * 0.35f, 0.0105f) + 0.0012f * (rumore(p * 150.0f) - 0.5f)) * 0.7f, CORDA); }      // strisce di sacco, storte
static void spago(Ris& e, float d, float h) { uni(e, (d + spire(h, 0.0044f)) * 0.65f, CORDA); }
static void lastra(V p, Ris& e, V c, V b) {                                           // piastra imbullonata, un bullone d'ottone per angolo
    uni(e, scatola(p - c, b, 0.0012f), ACCIAIO);
    for (int i : {-1, 1}) for (int j : {-1, 1}) uni(e, len(p - c - V{static_cast<float>(i) * (b.x - 0.0036f), b.y, static_cast<float>(j) * (b.z - 0.0050f)}) - 0.0024f, OTTONE);
}
static void anello(V p, Ris& e, V c, float base) {                                    // diottra: un anello grande sul suo piede
    const V q = p - c;
    uni(e, std::hypot(std::hypot(q.x, q.y) - 0.0096f, q.z * 0.8f) - 0.0021f, CANNA);
    uni(e, scatola(p - V{c.x, (c.y - 0.0096f + base) * 0.5f, c.z}, {0.0030f, std::max(0.001f, (c.y - 0.0096f - base) * 0.5f), 0.0024f}, 0.0006f), CANNA);
    uni(e, scatola(p - V{c.x, base, c.z}, {0.0082f, 0.0024f, 0.0060f}, 0.0008f), ACCIAIO);
}
static void scala(V p, Ris& e, V c, float alta) {                                     // alzo a scala, dritto, con il cursore e le tacche
    const V q = p - c - V{0, alta, 0};
    uni(e, std::max(scatola(q, {0.0094f, alta, 0.0016f}, 0.0008f), -scatola(q + V{0, 0.0008f, 0}, {0.0056f, alta - 0.0036f, 0.02f}, 0.0004f)), ACCIAIO);
    uni(e, std::max(scatola(q - V{0, alta * 0.10f, 0}, {0.0118f, 0.0030f, 0.0030f}, 0.0008f), -scatola(q - V{0, alta * 0.10f + 0.0030f, 0}, {0.0018f, 0.0024f, 0.02f}, 0.0002f)), OTTONE);
    for (int i = 0; i < 4; ++i) uni(e, scatola(q - V{0.0074f, alta * (-0.66f + 0.40f * static_cast<float>(i)), -0.0014f}, {0.0014f, 0.0006f, 0.0008f}, 0.0001f), AVORIO);
    uni(e, scatola(p - c, {0.0100f, 0.0030f, 0.0050f}, 0.0010f), CANNA);
}
static void perla(V p, Ris& e, V avanti, V dietro) {                                  // una perla davanti, due punti chiari ai lati della tacca
    uni(e, len(p - avanti) - 0.0062f, AVORIO), uni(e, cil(p - V{avanti.x, avanti.y - 0.0050f, 0}, avanti.z - 0.004f, avanti.z + 0.006f, 0.0040f, 0.001f), OTTONE);
    uni(e, scatola(p - dietro + V{0, 0.0010f, 0}, {0.0092f, 0.0024f, 0.0024f}, 0.0006f), CANNA);
    for (int k : {-1, 1}) uni(e, len(p - dietro - V{static_cast<float>(k) * 0.0060f, 0.0022f, -0.0016f}) - 0.0023f, AVORIO);
}
static void disco(V p, Ris& e, float z, float r, float cima) {                        // paramano: un disco tagliato in alto, per non coprire la mira
    const float d = std::max(cil(p, z - 0.0016f, z + 0.0016f, r, 0.0010f), p.y - cima);
    uni(e, d, ACCIAIO), uni(e, std::max(std::hypot(std::hypot(p.x, p.y) - r, p.z - z) - 0.0026f, p.y - cima), CANNA);
}
static void guscio(V p, Ris& e, V c, V b) {                                           // coppa a lato della mano, come su una sciabola
    const V q = p - c;
    const float k = len({q.x / b.x, q.y / b.y, q.z / b.z}), d = (k - 1.0f) * std::min({b.x, b.y, b.z});
    uni(e, std::max(std::abs(d) - 0.0013f, q.x + b.x * 0.25f) * 0.7f, ACCIAIO);
}
void Modello::fogge(V p, Ris& e) const {
    const int k = s.pezzo - 10;
    const V corre = p - V{0, 0, -0.034f * s.otturatore};                              // il carrello della pistola
    const float a = std::atan2(p.x, p.y);
    const V c = s.tipo == 6 ? attorno(p, PERNO_DOPPIETTA, APRE_DOPPIETTA * s.apri) : s.tipo == 8 ? attorno(p, PERNO_RAZZI, APRE_RAZZI * s.apri) : p;
    switch (s.tipo) {
        case 0:                                                                       // MP40
            if (k == 0) alette(p, e, 0.334f, 0.462f, 0.0168f, 0.0128f);
            else if (k == 1) cono(p, e, 0.520f, 0.578f, 0.0112f, 0.0230f);
            else if (k == 2) freno(p, e, 0.512f, 0.056f, 0.0150f);
            else if (k == 3) { lastra(p, e, {0, 0.0190f, 0.088f}, {0.0120f, 0.0026f, 0.040f}); for (float z : {0.050f, 0.214f}) uni(e, cil(p, z - 0.0055f, z + 0.0055f, 0.0226f, 0.001f), CANNA); }
            else if (k == 4) uni(e, (cil(p, 0.018f, 0.168f, 0.0212f, 0.001f) + 0.0022f * cl(std::cos(a * 14.0f) * -2.5f + 0.4f, 0, 1) + (p.x < -0.008f && std::abs(p.y - 0.0035f) < 0.0050f ? 0.006f : 0.0f)) * 0.6f, CANNA);
            else if (k == 5) { telo(p, e, cil(p, 0.018f, 0.074f, 0.0222f, 0.002f), p.z), telo(p, e, cil(p, 0.336f, 0.400f, 0.0142f, 0.002f), p.z); uni(e, caps(p, {-0.016f, 0.015f, 0.052f}, {-0.040f, -0.004f, 0.040f}, 0.0030f, 0.0040f), CORDA); }
            else if (k == 6) spago(e, scatola(p - V{0, -0.0290f, 0.105f}, {0.0262f, 0.0200f, 0.046f}, 0.008f), p.z);
            else if (k == 7) disco(p, e, 0.318f, 0.0400f, 0.0140f);
            else if (k == 8) anello(p, e, {0, 0.0385f, 0.182f}, 0.0225f);
            else if (k == 9) scala(p, e, {0, 0.0260f, 0.186f}, 0.0165f);
            else if (k == 10) perla(p, e, {0, 0.0300f, 0.474f}, {0, 0.0375f, 0.184f});
            else if (k == 11 && s.ha_car) {                                           // tamburo a lato, con il fregio e la chiavetta per caricarlo
                const V q = p - s.car - V{-0.0600f, -0.0560f, 0};
                uni(e, cil(q, 0.300f, 0.340f, 0.0480f, 0.003f), CANNA), uni(e, std::max(cil(q, 0.2965f, 0.302f, 0.0410f, 0.001f), dentro(q, 0.0330f)), ACCIAIO), uni(e, cil(q, 0.294f, 0.302f, 0.0100f, 0.001f), OTTONE);
                for (int i = 0; i < 6; ++i) { const float w = 1.0472f * static_cast<float>(i); uni(e, caps(q, {0.0130f * std::sin(w), 0.0130f * std::cos(w), 0.300f}, {0.0300f * std::sin(w), 0.0300f * std::cos(w), 0.300f}, 0.0022f, 0.0022f), ACCIAIO); }
                uni(e, scatola(p - s.car - V{-0.0200f, -0.0480f, 0.312f}, {0.0260f, 0.0120f, 0.0120f}, 0.003f), ACCIAIO);
            } else if (k == 12) uni(e, std::max(scatola(p - V{0, -0.0420f, 0.262f}, {0.0290f, 0.0110f, 0.0380f}, 0.005f), -scatola(p - V{0, -0.0500f, 0.262f}, {0.0160f, 0.030f, 0.0235f}, 0.001f)), OTTONE);
            break;
        case 1:                                                                       // P38
            if (k == 0) alette(p, e, 0.160f, 0.204f, 0.0138f, 0.0090f);
            else if (k == 1) cono(p, e, 0.210f, 0.246f, 0.0094f, 0.0170f);
            else if (k == 2) freno(p, e, 0.206f, 0.036f, 0.0118f);
            else if (k == 3) lastra(corre, e, {0, 0.0098f, 0.040f}, {0.0112f, 0.0022f, 0.026f});
            else if (k == 4) for (float z : {0.020f, 0.032f, 0.044f, 0.056f}) uni(e, scatola(corre - V{0, -0.0030f, z}, {0.0150f, 0.0150f, 0.0026f}, 0.004f), CANNA);
            else if (k == 5) telo(corre, e, scatola(corre - V{0, -0.0035f, 0.040f}, {0.0154f, 0.0158f, 0.0200f}, 0.006f), corre.z), uni(e, caps(corre, {-0.012f, 0.011f, 0.040f}, {-0.030f, 0.004f, 0.028f}, 0.0024f, 0.0034f), CORDA);
            else if (k == 6) { const V u = norm(V{0, -0.085f, -0.042f}); spago(e, std::max(caps(p, {0, -0.040f, 0.052f}, {0, -0.128f, 0.009f}, 0.0186f, 0.0202f), std::abs(p.x) - 0.0174f), dot(p, u)); }
            else if (k == 7) guscio(p, e, {-0.010f, -0.062f, 0.058f}, {0.0360f, 0.0420f, 0.0460f});
            else if (k == 8) anello(corre, e, {0, 0.0285f, 0.004f}, 0.0150f);
            else if (k == 9) scala(corre, e, {0, 0.0160f, 0.006f}, 0.0120f);
            else if (k == 10) perla(p, e, {0, 0.0200f, 0.200f}, {0, 0.0180f, 0.002f - 0.034f * s.otturatore});
            else if (k == 11) {                                                       // un caricatore di scorta legato al fusto
                uni(e, scatola(p - V{-0.0215f, -0.0220f, 0.088f}, {0.0072f, 0.0125f, 0.050f}, 0.002f), CANNA), uni(e, scatola(p - V{-0.0215f, -0.0220f, 0.036f}, {0.0095f, 0.0150f, 0.0034f}, 0.001f), ACCIAIO);
                for (float z : {0.066f, 0.112f}) uni(e, scatola(p - V{-0.0150f, -0.0220f, z}, {0.0155f, 0.0140f, 0.0048f}, 0.002f), OTTONE);
            } else { uni(e, scatola(p - V{-0.0170f, -0.0200f, 0.026f}, {0.0040f, 0.0085f, 0.0150f}, 0.002f), OTTONE); for (int i = 0; i < 4; ++i) uni(e, scatola(p - V{-0.0212f, -0.0200f, 0.0155f + 0.0070f * static_cast<float>(i)}, {0.0014f, 0.0080f, 0.0014f}, 0.0004f), CANNA); }
            break;
        case 2: {                                                                     // K98
            if (k == 0) alette(p, e, 0.566f, 0.630f, 0.0162f, 0.0106f);
            else if (k == 1) cono(p, e, 0.656f, 0.716f, 0.0102f, 0.0215f);
            else if (k == 2) freno(p, e, 0.652f, 0.052f, 0.0138f);
            else if (k == 3) { lastra(p, e, {-0.0180f, -0.0020f, 0.118f}, {0.0050f, 0.0085f, 0.066f}); for (float z : {0.196f, 0.272f}) uni(e, cil(p, z - 0.0060f, z + 0.0060f, 0.0188f, 0.001f), CANNA); }
            else if (k == 4) { const V q = p - V{0, 0, -0.088f * s.otturatore}; for (float z : {0.030f, 0.046f, 0.062f}) uni(e, cil(p, z - 0.0048f, z + 0.0048f, 0.0186f, 0.001f), CANNA); uni(e, (cil(q, 0.020f, 0.150f, 0.0136f, 0.001f) + 0.0022f * cl(std::cos(std::atan2(q.x, q.y) * 12.0f) * -2.5f + 0.4f, 0, 1) + (q.x > 0.008f ? 0.004f : 0.0f)) * 0.6f, CANNA); }
            else if (k == 5) { const V q = p - V{0, -0.0040f, 0}; telo(p, e, cil(q, 0.284f, 0.380f, 0.0232f, 0.003f), p.z), telo(p, e, cil(q, 0.428f, 0.500f, 0.0196f, 0.003f), p.z); uni(e, caps(p, {-0.018f, 0.010f, 0.300f}, {-0.044f, -0.012f, 0.280f}, 0.0034f, 0.0046f), CORDA); }
            else if (k == 6) spago(e, std::max(caps(p, {0, -0.0190f, 0.225f}, {0, -0.0180f, 0.262f}, 0.0236f, 0.0230f), std::abs(p.z - 0.242f) - 0.022f), p.z);
            else if (k == 7) disco(p - V{0, -0.0100f, 0}, e, 0.452f, 0.0430f, 0.0160f);
            else if (k == 8) anello(p, e, {0, 0.0350f, 0.206f}, 0.0190f);
            else if (k == 9) scala(p, e, {0, 0.0200f, 0.216f}, 0.0190f);
            else if (k == 10) perla(p, e, {0, 0.0230f, 0.632f}, {0, 0.0285f, 0.213f});
            else if (k == 11) { uni(e, scatola(p - V{-0.004f, -0.0560f, 0.130f}, {0.0215f, 0.0200f, 0.048f}, 0.003f), CANNA), uni(e, scatola(p - V{-0.004f, -0.0370f, 0.130f}, {0.0245f, 0.0034f, 0.051f}, 0.001f), ACCIAIO); for (float z : {0.104f, 0.156f}) uni(e, scatola(p - V{-0.0260f, -0.0560f, z}, {0.0014f, 0.0150f, 0.0060f}, 0.0004f), ACCIAIO); }
            else { for (int i : {-1, 1}) uni(e, scatola(p - V{static_cast<float>(i) * 0.0122f, 0.0215f, 0.078f}, {0.0026f, 0.0110f, 0.0060f}, 0.001f), OTTONE); uni(e, std::max(cil(p, 0.071f, 0.085f, 0.0184f, 0.001f), 0.0110f - p.y), OTTONE); }
            break;
        }
        case 3: {                                                                     // rotante
            const float svasa = 0.0345f - 0.024f * (p.z - 0.13f), r = std::hypot(p.x, p.y);
            if (k == 0) { const float q = std::abs(std::remainder(p.z - 0.392f, 0.0190f)); uni(e, std::max(cil(p, 0.386f, 0.534f, svasa + 0.0150f, 0.001f), std::max(q - 0.0036f, svasa + 0.0040f - r)) * 0.8f, ACCIAIO); }
            else if (k == 1) { const float ra = 0.0400f + 0.28f * cl(p.z - 0.565f, 0, 0.06f); uni(e, std::max(cil(p, 0.556f, 0.620f, ra, 0.001f), ra - 0.0030f - r) * 0.7f, CANNA), uni(e, std::max(cil(p, 0.550f, 0.562f, 0.0425f, 0.001f), 0.0360f - r), OTTONE); }
            else if (k == 2) { float f = std::max(cil(p, 0.560f, 0.606f, 0.0420f, 0.002f), 0.0350f - r); f = std::max(f, 0.0062f - std::hypot(std::remainder(a, 1.0471976f) * 0.040f, (p.z - 0.584f) * 0.6f)); uni(e, f * 0.8f, ACCIAIO); }
            else if (k == 3) { lastra(p, e, {-0.0310f, 0.0400f, 0.092f}, {0.0110f, 0.0060f, 0.034f}), lastra(p, e, {0.0310f, 0.0400f, 0.092f}, {0.0110f, 0.0060f, 0.034f}); uni(e, std::max(cil(p, 0.044f, 0.056f, 0.0530f, 0.001f), 0.040f - r), CANNA); }
            else if (k == 4) uni(e, (std::max(cil(p, 0.050f, 0.130f, 0.0530f, 0.001f), 0.046f - r) + 0.0036f * cl(std::cos(a * 22.0f) * -2.5f + 0.4f, 0, 1)) * 0.6f, CANNA);
            else if (k == 5) telo(p, e, cil(p, -0.012f, 0.036f, 0.0365f, 0.006f), p.z), uni(e, caps(p, {-0.026f, 0.024f, 0.012f}, {-0.058f, 0.010f, 0.000f}, 0.0040f, 0.0056f), CORDA);
            else if (k == 6) spago(e, caps(p, {-0.046f, -0.010f, 0.110f}, {-0.078f, -0.0115f, 0.110f}, 0.0118f, 0.0108f), p.x), spago(e, caps(p, {-0.088f, -0.004f, 0.110f}, {-0.088f, -0.034f, 0.110f}, 0.0160f, 0.0164f), p.y);
            else if (k == 7) { const V q = p - V{-0.0940f, -0.0560f, 0.140f}; uni(e, scatola(q, {0.0420f, 0.0580f, 0.0020f}, 0.0015f), ACCIAIO), uni(e, std::max(scatola(q, {0.0436f, 0.0596f, 0.0034f}, 0.002f), -scatola(q, {0.0390f, 0.0550f, 0.02f}, 0.001f)), CANNA); }
            else if (k == 8) anello(p, e, {0, 0.0720f, 0.060f}, 0.0560f);
            else if (k == 9) scala(p, e, {0, 0.0570f, 0.062f}, 0.0165f);
            else if (k == 10) perla(p, e, {0, 0.0500f, 0.552f}, {0, 0.0680f, 0.060f}), uni(e, scatola(p - V{0, 0.0420f, 0.555f}, {0.0024f, 0.0060f, 0.0040f}, 0.001f), CANNA);
            else if (s.ha_car) {
                const V q = p - s.car - V{0.084f, -0.034f, 0.110f};
                if (k == 11) {                                                        // il nastro che esce e ricade fuori dalla cassa
                    for (int i = 0; i < 9; ++i) { const float u = static_cast<float>(i) / 8.0f * 3.0f; const V b{0.0060f + 0.0290f * (1 - std::cos(u)) * 0.72f, 0.0420f + 0.0230f * std::sin(u) - 0.010f * u, -0.004f}; uni(e, caps(q, b + V{0, 0, -0.020f}, b + V{0, 0, 0.012f}, 0.0056f, 0.0056f), OTTONE), uni(e, caps(q, b + V{0, 0, 0.012f}, b + V{0, 0, 0.026f}, 0.0046f, 0.0014f), CANNA); }
                } else { uni(e, scatola(q - V{0, 0.0340f, -0.0100f}, {0.0300f, 0.0080f, 0.030f}, 0.003f), OTTONE), uni(e, std::max(std::abs(std::hypot(q.x, q.y - 0.0420f) - 0.0170f) - 0.0026f, std::abs(q.z + 0.012f) - 0.0060f), CORDA); }
            }
            break;
        }
        case 6: {                                                                     // doppietta
            const V f{0, 0.0210f, 0.624f};
            if (k <= 2) {
                for (int i : {-1, 1}) {
                    const V q = c - V{static_cast<float>(i) * 0.0119f, 0.0040f, 0};
                    if (k == 0) alette(c - V{static_cast<float>(i) * (0.0140f - 0.004f * (c.z - 0.1f)), 0.0040f, 0}, e, 0.380f, 0.560f, 0.0148f, 0.0150f);
                    else if (k == 1) cono(q - V{static_cast<float>(i) * 0.0060f, 0, 0}, e, 0.630f, 0.690f, 0.0112f, 0.0200f);
                    else freno(q - V{static_cast<float>(i) * 0.0020f, 0, 0}, e, 0.622f, 0.056f, 0.0132f);
                }
            } else if (k == 3) lastra(p, e, {-0.0268f, -0.0100f, 0.062f}, {0.0040f, 0.0180f, 0.042f}), lastra(p, e, {0.0268f, -0.0100f, 0.062f}, {0.0040f, 0.0180f, 0.042f});
            else if (k == 4) for (int i = 0; i < 6; ++i) uni(e, scatola(p - V{0, -0.0090f, 0.030f + 0.0125f * static_cast<float>(i)}, {0.0286f, 0.0226f, 0.0024f}, 0.006f), CANNA);
            else if (k == 5) telo(p, e, scatola(p - V{0, -0.0140f, 0.092f}, {0.0290f, 0.0260f, 0.0130f}, 0.009f), p.z), telo(c, e, scatola(c - V{0, 0.0000f, 0.410f}, {0.0285f, 0.0195f, 0.030f}, 0.009f), c.z), uni(e, caps(p, {-0.024f, 0.006f, 0.092f}, {-0.048f, -0.012f, 0.078f}, 0.0030f, 0.0044f), CORDA);
            else if (k == 6) spago(e, scatola(c - V{0, 0.0002f, 0.160f}, {0.0300f, 0.0190f, 0.020f}, 0.008f), c.z);
            else if (k == 7) disco(c, e, 0.372f, 0.0460f, 0.0120f);
            else if (k == 8) anello(c, e, {0, 0.0320f, 0.132f}, 0.0170f), uni(e, len(c - f) - 0.0040f, OTTONE);
            else if (k == 9) scala(c, e, {0, 0.0185f, 0.140f}, 0.0150f);
            else if (k == 10) perla(c, e, {0, 0.0225f, 0.622f}, {0, 0.0190f, 0.134f});
            else if (k == 11) {                                                       // cartucce di riserva sul fianco della bascula, verso chi guarda
                uni(e, scatola(p - V{-0.0310f, -0.0120f, 0.058f}, {0.0036f, 0.0130f, 0.046f}, 0.002f), BACHELITE);
                for (int i = 0; i < 4; ++i) { const float z = 0.024f + 0.0228f * static_cast<float>(i); uni(e, caps(p, {-0.0385f, -0.022f, z}, {-0.0385f, 0.012f, z}, 0.0088f, 0.0088f), ROSSO), uni(e, cil({p.x + 0.0385f, p.z - z, p.y}, 0.010f, 0.0225f, 0.0098f, 0.001f), OTTONE); }
            } else for (int i : {-1, 1}) { const V q = c - V{static_cast<float>(i) * 0.0140f, 0.0040f, 0}; uni(e, std::max(cil(q, 0.103f, 0.130f, 0.0176f, 0.001f), dentro(q, 0.0120f)), OTTONE); }
            break;
        }
        case 7: {                                                                     // balestra
            constexpr float APERTA = 0.236f;
            const float sforzo = 0.045f + 0.075f * s.corda, xt = APERTA - 0.026f * s.corda, u = std::abs(p.x) / xt, z = 0.436f - sforzo * u * u, pende = 2.0f * sforzo * u / xt;
            const V q{std::abs(p.x) - xt, p.y + 0.0040f, (p.z - z) / std::sqrt(1.0f + pende * pende)};
            if (k == 0) uni(e, std::max(scatola({0, q.y, q.z - 0.0050f}, {1.0f, 0.0150f - 0.0070f * u, 0.0040f}, 0.0015f), std::max(std::abs(p.x) - xt * 0.80f, 0.024f - std::abs(p.x))) * 0.7f, CANNA), uni(e, std::max(scatola({0, q.y, q.z}, {1.0f, 0.0165f, 0.0085f}, 0.002f), std::abs(std::abs(p.x) - xt * 0.52f) - 0.0060f) * 0.7f, OTTONE);
            else if (k == 1) for (float w : {0.34f, 0.62f}) uni(e, std::max(scatola({0, q.y, q.z}, {1.0f, 0.0140f, 0.0095f}, 0.004f), std::abs(std::abs(p.x) - xt * w) - 0.0150f) * 0.6f + 0.6f * spire(p.x, 0.0060f), CORDA);
            else if (k == 2) { const V d = V{std::abs(p.x), p.y, p.z} - V{xt * 0.86f, -0.004f, 0.436f - sforzo * 0.74f}; uni(e, std::max(std::hypot(std::hypot(d.x, d.z), d.y * 0.8f) - 0.0150f, std::abs(d.y) - 0.0150f), OTTONE), uni(e, cil({d.x, d.z, d.y}, 0.012f, 0.0185f, 0.0085f, 0.001f), ACCIAIO); }
            else if (k == 3) { for (int i : {-1, 1}) lastra(p, e, {static_cast<float>(i) * 0.0205f, -0.0060f, 0.290f}, {0.0045f, 0.0066f, 0.070f}); uni(e, scatola(p - V{0, -0.0040f, 0.100f}, {0.0232f, 0.0060f, 0.010f}, 0.002f), CANNA); }
            else if (k == 4) for (int i = 0; i < 7; ++i) uni(e, scatola(p - V{0, -0.0130f, 0.220f + 0.0230f * static_cast<float>(i)}, {0.0236f, 0.0138f, 0.0036f}, 0.003f), CANNA);
            else if (k == 5) telo(p, e, scatola(p - V{0, -0.0170f, 0.345f}, {0.0245f, 0.0170f, 0.036f}, 0.008f), p.z), telo(p, e, scatola(p - V{0, -0.0190f, 0.085f}, {0.0232f, 0.0200f, 0.016f}, 0.008f), p.z), uni(e, caps(p, {-0.022f, -0.004f, 0.330f}, {-0.050f, -0.020f, 0.310f}, 0.0034f, 0.0046f), CORDA);
            else if (k == 6) spago(e, scatola(p - V{0, -0.0190f, 0.212f}, {0.0240f, 0.0194f, 0.018f}, 0.008f), p.z);
            else if (k == 7) disco(p - V{0, -0.0140f, 0}, e, 0.386f, 0.0440f, 0.0130f);
            else if (k == 8) anello(p, e, {0, 0.0350f, 0.112f}, 0.0160f);
            else if (k == 9) scala(p, e, {0, 0.0180f, 0.112f}, 0.0190f);
            else if (k == 10) perla(p, e, {0, 0.0270f, 0.428f}, {0, 0.0290f, 0.114f}), uni(e, caps(p, {0.0090f, 0.006f, 0.430f}, {0, 0.022f, 0.430f}, 0.0026f, 0.0024f), OTTONE), uni(e, caps(p, {-0.0090f, 0.006f, 0.430f}, {0, 0.022f, 0.430f}, 0.0026f, 0.0024f), OTTONE);
            else if (k == 11) {                                                       // faretra corta: due dardi a sinistra
                uni(e, scatola(p - V{-0.0300f, -0.0140f, 0.150f}, {0.0085f, 0.0130f, 0.030f}, 0.004f), BACHELITE), uni(e, scatola(p - V{-0.0300f, -0.0140f, 0.150f}, {0.0098f, 0.0142f, 0.0040f}, 0.002f), OTTONE);
                for (int i : {-1, 1}) { const V d = p - V{-0.0300f + 0.0042f * static_cast<float>(i), -0.0060f + 0.0024f * static_cast<float>(i), 0}; uni(e, cil(d, 0.080f, 0.240f, 0.0028f), LEGNO), uni(e, std::min(scatola(d - V{0, 0, 0.098f}, {0.0085f, 0.0007f, 0.016f}, 0.0002f), scatola(d - V{0, 0, 0.098f}, {0.0007f, 0.0085f, 0.016f}, 0.0002f)) * 0.8f, i < 0 ? CORDA : ROSSO); }
            } else uni(e, std::max(cilx(p - V{0, 0.0040f, 0.176f}, -0.0190f, 0.0190f, 0.0150f), 0.0112f - std::abs(p.x)), OTTONE), uni(e, cilx(p - V{0, 0.0040f, 0.176f}, -0.0212f, 0.0212f, 0.0060f), ACCIAIO);
            break;
        }
        case 8: {                                                                     // pistola lanciarazzi
            if (k == 0) alette(c, e, 0.082f, 0.156f, 0.0258f, 0.0122f);
            else if (k == 1) cono(c, e, 0.170f, 0.216f, 0.0226f, 0.0350f);
            else if (k == 2) { float f = std::max(cil(c, 0.168f, 0.206f, 0.0255f, 0.0015f), dentro(c, 0.0155f)); for (float z : {0.180f, 0.193f}) f = std::max(f, -scatola(c - V{0, 0.0100f, z}, {0.030f, 0.0120f, 0.0026f}, 0.0006f)); uni(e, f, ACCIAIO); }
            else if (k == 3) { for (int i : {-1, 1}) lastra(p, e, {static_cast<float>(i) * 0.0150f, -0.0200f, 0.026f}, {0.0042f, 0.0140f, 0.034f}); uni(e, std::max(cil(c, 0.026f, 0.040f, 0.0236f, 0.001f), dentro(c, 0.0180f)), CANNA); }
            else if (k == 4) uni(e, (std::max(cil(c, 0.062f, 0.150f, 0.0236f, 0.001f), dentro(c, 0.0180f)) + 0.0028f * cl(std::cos(std::atan2(c.x, c.y) * 14.0f) * -2.5f + 0.4f, 0, 1)) * 0.6f, CANNA);
            else if (k == 5) telo(c, e, std::max(cil(c, 0.064f, 0.126f, 0.0246f, 0.002f), dentro(c, 0.0180f)), c.z), uni(e, caps(c, {-0.018f, 0.014f, 0.080f}, {-0.040f, -0.002f, 0.064f}, 0.0030f, 0.0044f), CORDA);
            else if (k == 6) { const V v = norm(V{0, -0.085f, -0.042f}); spago(e, std::max(caps(p, {0, -0.040f, 0.032f}, {0, -0.128f, -0.011f}, 0.0194f, 0.0212f), std::abs(p.x) - 0.0180f), dot(p, v)); }
            else if (k == 7) guscio(p, e, {-0.010f, -0.062f, 0.038f}, {0.0370f, 0.0430f, 0.0480f});
            else if (k == 8) anello(c, e, {0, 0.0420f, 0.012f}, 0.0265f);
            else if (k == 9) scala(c, e, {0, 0.0270f, 0.014f}, 0.0140f);
            else if (k == 10) perla(c, e, {0, 0.0370f, 0.164f}, {0, 0.0300f, 0.012f});
            else if (k == 11) { uni(e, scatola(p - V{-0.0190f, -0.0220f, 0.030f}, {0.0060f, 0.0100f, 0.012f}, 0.002f), ACCIAIO); const V q = p - V{-0.0350f, -0.0200f, 0}; uni(e, cil(q, 0.004f, 0.056f, 0.0136f, 0.001f), AVORIO), uni(e, cil(q, -0.003f, 0.007f, 0.0152f, 0.001f), OTTONE), uni(e, cil(q, -0.0045f, -0.0026f, 0.0046f, 0.0005f), ACCIAIO), uni(e, std::max(cil(q, 0.022f, 0.032f, 0.0152f, 0.001f), dentro(q, 0.012f)), ACCIAIO); }
            else uni(e, std::max(cil(c, -0.002f, 0.014f, 0.0250f, 0.002f), dentro(c, 0.0170f)), OTTONE);
            break;
        }
        default: {                                                                    // lanciafiamme
            const float r = std::hypot(p.x, p.y);
            if (k == 0) { const float q = std::abs(std::remainder(p.z - 0.316f, 0.0176f)); uni(e, std::max(cil(p, 0.310f, 0.446f, 0.0320f, 0.001f), std::max(q - 0.0030f, 0.0225f - r)) * 0.8f, ACCIAIO); }
            else if (k == 1) { const float ra = 0.0205f + 0.34f * cl(p.z - 0.462f, 0, 0.06f); uni(e, std::max(cil(p, 0.448f, 0.512f, ra, 0.001f), ra - 0.0026f - r) * 0.7f, CANNA), uni(e, std::max(cil(p, 0.442f, 0.456f, 0.0275f, 0.001f), 0.0200f - r), OTTONE); }
            else if (k == 2) { const float ra = 0.0262f - 0.26f * cl(p.z - 0.452f, 0, 0.05f); uni(e, std::max(cil(p, 0.444f, 0.502f, ra, 0.001f), 0.0070f - r) * 0.7f, OTTONE), uni(e, std::max(cil(p, 0.438f, 0.452f, 0.0282f, 0.001f), 0.0200f - r), ACCIAIO); }
            else if (k == 3) lastra(p, e, {0, 0.0210f, 0.215f}, {0.0130f, 0.0036f, 0.050f}), uni(e, cil(p, 0.034f, 0.046f, 0.0258f, 0.001f), CANNA), uni(e, cil(p, 0.268f, 0.280f, 0.0258f, 0.001f), CANNA);
            else if (k == 4) uni(e, (cil(p, 0.162f, 0.284f, 0.0252f, 0.001f) + 0.0030f * cl(std::cos(a * 14.0f) * -2.5f + 0.4f, 0, 1)) * 0.6f, CANNA);
            else if (k == 5) telo(p, e, cil(p, 0.162f, 0.284f, 0.0256f, 0.003f), p.z), uni(e, caps(p, {-0.018f, 0.016f, 0.180f}, {-0.046f, -0.004f, 0.160f}, 0.0034f, 0.0050f), CORDA);
            else if (k == 6) spago(e, cil(p, 0.024f, 0.054f, 0.0250f, 0.003f), p.z), spago(e, cil(p, 0.156f, 0.196f, 0.0262f, 0.003f), p.z);
            else if (k == 7) disco(p, e, 0.300f, 0.0480f, 0.0160f);
            else if (k == 8) anello(p, e, {-0.004f, 0.0560f, 0.225f}, 0.0230f);
            else if (k == 9) scala(p, e, {-0.004f, 0.0240f, 0.225f}, 0.0240f);
            else if (k == 10) perla(p, e, {0, 0.0350f, 0.444f}, {-0.004f, 0.0640f, 0.066f}), uni(e, scatola(p - V{0, 0.0280f, 0.446f}, {0.0020f, 0.0050f, 0.0040f}, 0.001f), OTTONE);
            else if (s.ha_car) {
                const V q = p - s.car - V{0.0760f, -0.0300f, 0};
                if (k == 11) { uni(e, cil(q - V{0.020f, 0.046f, 0}, 0.050f, 0.206f, 0.0250f, 0.0120f), FELDGRAU), uni(e, cil(q - V{0.020f, 0.046f, 0}, 0.120f, 0.136f, 0.0256f, 0.0005f), ROSSO), uni(e, cil(q - V{0.020f, 0.046f, 0}, 0.036f, 0.054f, 0.0085f, 0.002f), OTTONE); for (float z : {0.084f, 0.176f}) uni(e, std::max(cil(q - V{0.012f, 0.026f, 0}, z - 0.0040f, z + 0.0040f, 0.0480f, 0.001f), 0.036f - std::hypot(q.x - 0.012f, q.y - 0.026f)), ACCIAIO); }
                else { for (float z : {0.092f, 0.160f}) uni(e, cil(q, z - 0.0044f, z + 0.0044f, 0.0396f, 0.001f), OTTONE); uni(e, caps(q, {-0.012f, 0.034f, 0.092f}, {-0.016f, 0.056f, 0.100f}, 0.0042f, 0.0042f), OTTONE), uni(e, caps(q, {-0.016f, 0.056f, 0.100f}, {-0.016f, 0.056f, 0.152f}, 0.0056f, 0.0056f), ROSSO), uni(e, caps(q, {-0.016f, 0.056f, 0.152f}, {-0.012f, 0.034f, 0.160f}, 0.0042f, 0.0042f), OTTONE); }
            }
            break;
        }
    }
}

// Lo strato dei segni. Per ogni punto dell'arma: zona (0-6, una spanna) * 16 + cella (0-15, una scaglia), più 128 sugli spigoli;
// 240-247 le otto tacche, 248 la fascia dipinta. 255 dove l'arma non c'è o è una mano.
static std::uint8_t segno(const Modello& m, V p, V n, Mat che, float spigolo) {
    if (che == NIENTE || che == PELLE || che == MANICA || che == POLSINO || che == CORDA) return 255;
    const Posa& s = m.s;
    V g = p;                                                                        // ciò che si muove porta con sé i suoi segni
    if (s.tipo == 0 && s.ha_car && p.y - s.car.y < -0.065f) g = p - s.car;
    if (s.tipo == 1) g = p.y > -0.018f ? p - V{0, 0, -0.034f * s.otturatore} : p;
    if (s.tipo == 6) { const V c = attorno(p, PERNO_DOPPIETTA, APRE_DOPPIETTA * s.apri); if (c.z > 0.107f) g = c; }
    if (s.tipo == 8) { const V c = attorno(p, PERNO_RAZZI, APRE_RAZZI * s.apri); if (std::hypot(c.x, c.y) < 0.030f && c.z > 0) g = c; }
    if ((s.tipo == 3 || s.tipo == 9) && s.ha_car && p.x - s.car.x > 0.050f) g = p - s.car;
    // otto tacche affiancate, incise di traverso; la fascia attorno alla canna
    struct Dove { float x, passo, z, alta, y; float f0, f1; };
    constexpr Dove D[] = {{-0.0091f, 0.0026f, 0.078f, 0.0070f, 0.010f, 0.340f, 0.366f}, {-0.0084f, 0.0024f, 0.040f, 0.0050f, 0.004f, 0.164f, 0.180f}, {-0.0098f, 0.0028f, 0.312f, 0.0110f, 0.006f, 0.580f, 0.606f}, {-0.0370f, 0.0036f, 0.092f, 0.0080f, 0.020f, 0.420f, 0.460f},
        {}, {}, {-0.0210f, 0.0024f, 0.215f, 0.0150f, 0.006f, 0.450f, 0.490f}, {-0.0112f, 0.0032f, 0.092f, 0.0090f, -0.006f, 0.392f, 0.404f}, {-0.0196f, 0.0025f, 0.074f, 0.0100f, 0.004f, 0.130f, 0.150f}, {-0.0100f, 0.0032f, 0.222f, 0.0130f, 0.004f, 0.262f, 0.284f}};
    const Dove& d = D[s.tipo];
    if (g.y > d.y && n.y > 0.22f && std::abs(g.z - d.z) < d.alta) {
        const float k = (g.x - d.x) / d.passo, q = std::floor(k + 0.5f);
        if (q >= 0 && q < 8 && std::abs(k - q) < 0.30f) return static_cast<std::uint8_t>(240 + static_cast<int>(q));
    }
    const float largo = s.tipo == 3 ? 0.050f : s.tipo == 6 ? 0.030f : 0.027f;
    if (g.z > d.f0 && g.z < d.f1 && std::hypot(g.x, g.y) < largo) return 248;
    const auto intero = [](float v) { return static_cast<int>(std::floor(v)); };
    const V w = g + V{rumore(g * 70.0f) - 0.5f, rumore(g * 70.0f + V{9, 3, 5}) - 0.5f, rumore(g * 70.0f + V{2, 7, 1}) - 0.5f} * 0.030f;
    const int zona = std::min(6, static_cast<int>(caso(intero(w.x / 0.030f), intero(w.y / 0.030f), intero(w.z / 0.052f)) * 7.0f));
    const V v = g + V{rumore(g * 420.0f) - 0.5f, rumore(g * 420.0f + V{9, 3, 5}) - 0.5f, rumore(g * 420.0f + V{2, 7, 1}) - 0.5f} * 0.0055f;
    const int cella = std::min(15, static_cast<int>(caso(intero(v.x / 0.0050f), intero(v.y / 0.0050f), intero(v.z / 0.0110f)) * 16.0f));
    return static_cast<std::uint8_t>((spigolo > 0.45f ? 128 : 0) + zona * 16 + cella);
}
static void segni(const Posa& posa, std::vector<std::uint8_t>& out, std::atomic<int>& riga) {
    const Modello m(posa);
    for (int y; (y = riga.fetch_add(1)) < A;) for (int x = 0; x < L; ++x) {
        const V d = norm({(static_cast<float>(X0 + x) + 0.5f - 480.0f) / FUOCO, -(static_cast<float>(Y0 + y) + 0.5f - 270.0f) / FUOCO, 1.0f});
        float t = 0.10f;
        Ris c{1, NIENTE};
        for (int k = 0; k < 160 && t < 1.05f; ++k) { c = m.campo(d * t); if (c.d < 0.00012f) break; t += c.d * 0.92f; }
        std::uint8_t& q = out[static_cast<std::size_t>(y * L + x) * 2];
        q = 255;
        if (c.d > 0.0010f || t >= 1.05f) continue;
        const V p = d * t;
        const float h = 0.0004f;
        const V n = norm({m.campo(p + V{h, 0, 0}).d - m.campo(p - V{h, 0, 0}).d, m.campo(p + V{0, h, 0}).d - m.campo(p - V{0, h, 0}).d, m.campo(p + V{0, 0, h}).d - m.campo(p - V{0, 0, h}).d});
        q = segno(m, per(m.r, p - posa.dove), per(m.r, n), c.m, cl((m.campo(p - n * 0.0022f).d + 0.0022f) / 0.0022f, 0, 1));
    }
}
