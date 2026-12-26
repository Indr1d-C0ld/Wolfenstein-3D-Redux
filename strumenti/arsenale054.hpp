// I pezzi montati, visti sull'arma. Dal modulo giusto si riconosce l'arma da lontano; le misure sono quelle dei modelli in arma043.cpp e arsenale054.cpp.
// Uno per modulo: caricatore, calcio, mirino, silenziatore, canna, molla.
#pragma once
static void tubo_ottico(V p, Ris& e, float z0, float z1, float r) {                   // cannocchiale: due campane, un tubo, le torrette, due attacchi
    uni(e, cil(p, z0, z1, r * 0.72f, 0.001f), CANNA);
    uni(e, cil(p, z0, z0 + 0.030f, r, 0.002f), CANNA);
    uni(e, cil(p, z1 - 0.036f, z1, r * 1.12f, 0.002f), CANNA);
    uni(e, cil(p, z0 - 0.0015f, z0 + 0.004f, r * 1.08f, 0.001f) + std::max(0.0f, r * 0.80f - std::hypot(p.x, p.y)), ACCIAIO);
    uni(e, cil(p, z0 - 0.0005f, z0 + 0.002f, r * 0.84f, 0.0003f), TURCHESE);
    const float m = (z0 + z1) * 0.5f;
    uni(e, cil({p.x, p.z - m, p.y}, 0.0f, r * 1.40f, r * 0.46f, 0.001f), ACCIAIO);
    uni(e, cilx(p - V{0, 0, m}, 0.0f, r * 1.40f, r * 0.46f), ACCIAIO);
    for (float z : {m - 0.026f, m + 0.026f}) uni(e, scatola(p - V{0, -r * 0.55f, z}, {r * 0.62f, r * 0.95f, 0.0055f}, 0.001f), ACCIAIO);
}
static void riflesso(V p, Ris& e, float largo) {                                      // mirino a riflessione: una cornice con il vetro, e il punto acceso
    uni(e, scatola(p - V{0, 0.0030f, 0}, {largo * 0.80f, 0.0050f, 0.0140f}, 0.002f), CANNA);
    const V q = p - V{0, 0.0080f + largo, 0.006f};
    uni(e, std::max(scatola(q, {largo, largo, 0.0026f}, 0.002f), -scatola(q, {largo - 0.0026f, largo - 0.0026f, 0.02f}, 0.002f)), CANNA);
    uni(e, len(q - V{0, 0, 0}) - 0.0013f, ROSSO);
    uni(e, cilx(p - V{0, 0.0040f, -0.006f}, largo * 0.80f, largo * 0.80f + 0.0060f, 0.0050f), ACCIAIO);
}
static void linguetta(V p, Ris& e, V a, V b) {                                        // molla tarata: una linguetta rossa per tirare più in fretta
    uni(e, scatola(p - (a + b) * 0.5f, {std::abs(a.x - b.x) * 0.5f + 0.0032f, std::abs(a.y - b.y) * 0.5f + 0.0012f, std::abs(a.z - b.z) * 0.5f + 0.0042f}, 0.0010f), ROSSO);
    uni(e, len(p - a) - 0.0040f, OTTONE);
}
static void silenziatore(V p, Ris& e, float z0, float z1, float r) {
    const float a = std::atan2(p.x, p.y);
    float t = cil(p, z0 + 0.012f, z1, r, 0.002f);
    for (float z : {0.34f, 0.67f}) { const float q = z0 + (z1 - z0) * z; if (std::abs(p.z - q) < 0.004f) t += 0.0009f * cl((0.0026f - std::abs(p.z - q)) * 1200.0f, 0, 1); }
    uni(e, t, CANNA);
    uni(e, cil(p, z0, z0 + 0.016f, r * 0.90f + 0.0007f * cl(std::cos(a * 12.0f) * 3.0f, -1, 1), 0.001f) * 0.9f, ACCIAIO);
    uni(e, std::max(cil(p, z1 - 0.005f, z1 + 0.002f, r * 0.94f, 0.001f), 0.0050f - std::hypot(p.x, p.y)), ACCIAIO);
}
static void manicotto(V p, Ris& e, float z0, float z1, float r, bool freno) {         // canna pesante: manicotto forato e freno di bocca
    const float a = std::atan2(p.x, p.y), rr = std::hypot(p.x, p.y);
    float m = cil(p, z0, z1, r, 0.001f);
    const int giri = std::max(2, static_cast<int>((z1 - z0) / 0.026f));
    for (int g = 0; g < giri; ++g) {
        const float z = z0 + (z1 - z0) * (static_cast<float>(g) + 0.5f) / static_cast<float>(giri), k = std::remainder(a, 1.0471976f);
        m = std::max(m, 0.0046f - std::hypot(k * r, (p.z - z) * 0.62f) - (rr < r - 0.0028f ? 1.0f : 0.0f));
    }
    uni(e, m * 0.85f, ACCIAIO);
    if (freno) {
        float f = std::max(cil(p, z1, z1 + 0.034f, r * 0.98f, 0.0015f), 0.0045f - rr);
        for (float z : {0.011f, 0.022f}) f = std::max(f, -scatola(p - V{0, 0, z1 + z}, {0.03f, r * 0.55f, 0.0024f}, 0.0004f));
        uni(e, f, ACCIAIO);
    }
}
static void calza(V p, Ris& e, float x, V a, V b, bool grigia) {                      // cartucciera di cuoio con quattro colpi, sul fianco
    const V c = (a + b) * 0.5f, u = b - a;
    uni(e, scatola(p - V{x, c.y, c.z}, {0.0030f, std::abs(u.y) * 0.5f + 0.0110f, std::abs(u.z) * 0.5f + 0.0100f}, 0.002f), BACHELITE);
    for (int i = 0; i < 4; ++i) {
        const V q = a + u * ((static_cast<float>(i) + 0.5f) / 4.0f);
        const float fuori = x < 0 ? -0.0052f : 0.0052f;
        uni(e, caps(p, {x + fuori, q.y - 0.0150f, q.z}, {x + fuori, q.y + 0.0140f, q.z}, 0.0056f, 0.0056f), grigia ? ROSSO : OTTONE);
        uni(e, caps(p, {x + fuori, q.y + 0.0140f, q.z}, {x + fuori, q.y + 0.0250f, q.z}, 0.0050f, 0.0020f), grigia ? OTTONE : CANNA);
        uni(e, scatola(p - V{x + fuori * 1.05f, q.y, q.z}, {0.0062f, 0.0050f, 0.0074f}, 0.002f), BACHELITE);
    }
}
static void fascia(V p, Ris& e, V a, V b, float r) {                                  // calcio: impugnatura fasciata di cuoio, con le spire
    const V u = norm(b - a);
    const float h = dot(p - a, u);
    uni(e, (caps(p, a, b, r, r * 1.06f) + 0.0011f * cl(std::sin(h * 520.0f) * 2.0f, -1, 1)) * 0.8f, BACHELITE);
}
void Modello::pezzi(V p, Ris& e) const {
#ifdef FOGGE
    if (s.pezzo >= 10) { fogge(p, e); return; }
#endif
    const int m = s.pezzo;
    const V scorre = p - V{0, 0, -0.034f * s.otturatore};                            // il carrello della pistola
    switch (s.tipo) {
        case 0:                                                                       // MP40
            if (m == 1 && s.ha_car) {                                                 // due caricatori affiancati, come nelle prove del 1942
                const V c = p - s.car;
                for (int k : {-1, 1}) uni(e, scatola(c - V{static_cast<float>(k) * 0.0190f, -0.138f, 0.262f}, {0.0135f, 0.1080f, 0.0215f}, 0.002f), CANNA), uni(e, scatola(c - V{static_cast<float>(k) * 0.0190f, -0.247f, 0.262f}, {0.0160f, 0.0040f, 0.0235f}, 0.001f), ACCIAIO);
                uni(e, scatola(c - V{0, -0.0480f, 0.262f}, {0.0370f, 0.0130f, 0.0300f}, 0.002f), ACCIAIO);
            } else if (m == 2) {                                                      // calcio aperto: due aste che tornano verso la spalla, e la cinghia con la fibbia
                uni(e, cil(p, 0.050f, 0.074f, 0.0212f, 0.001f), BACHELITE), uni(e, scatola(p - V{-0.0040f, 0.0212f, 0.062f}, {0.0060f, 0.0016f, 0.0080f}, 0.0006f), OTTONE);
                uni(e, caps(p, {-0.0205f, -0.004f, 0.062f}, {-0.0440f, -0.0900f, 0.050f}, 0.0042f, 0.0042f), BACHELITE);
                for (int k : {-1, 1}) { const float x = static_cast<float>(k) * 0.0235f; uni(e, caps(p, {x, -0.0200f, 0.052f}, {x, -0.0360f, -0.170f}, 0.0060f, 0.0060f), ACCIAIO), uni(e, cilx(p - V{0, -0.0205f, 0.046f}, x - 0.0050f, x + 0.0050f, 0.0150f), CANNA), uni(e, cilx(p - V{0, -0.0205f, 0.046f}, x - 0.0066f, x + 0.0066f, 0.0060f), OTTONE); }
            } else if (m == 3) riflesso(p - V{0, 0.0200f, 0.142f}, e, 0.0170f);
            else if (m == 4) silenziatore(p, e, 0.500f, 0.660f, 0.0185f);
            else if (m == 5) manicotto(p, e, 0.330f, 0.462f, 0.0150f, false), uni(e, std::max(cil(p, 0.500f, 0.536f, 0.0140f, 0.002f), 0.0046f - std::hypot(p.x, p.y)), ACCIAIO);
            else if (m == 6) { const float z = 0.174f - 0.108f * s.otturatore; linguetta(p, e, {-0.0440f, 0.0065f, z}, {-0.0560f, -0.0060f, z}); }
            break;
        case 1:                                                                       // P38
            if (m == 1 && s.ha_car) {                                                 // chiocciola sotto l'impugnatura
                const V as{0, -0.045f, 0.050f}, asse = norm(V{0, -0.130f, 0.008f} - as), c = p - s.car, k = c - (as + asse * 0.128f) - V{0, 0, 0.016f};
                uni(e, cilx(k, -0.0150f, 0.0150f, 0.0420f), CANNA), uni(e, cilx(k, -0.0165f, 0.0165f, 0.0240f), ACCIAIO), uni(e, cilx(k, -0.0180f, 0.0180f, 0.0060f), OTTONE);
            } else if (m == 3) riflesso(scorre - V{0, 0.0085f, 0.036f}, e, 0.0130f);
            else if (m == 4) silenziatore(p, e, 0.205f, 0.329f, 0.0150f);
            else if (m == 5) {
                uni(e, cil(p, 0.150f, 0.214f, 0.0112f, 0.001f), ACCIAIO);
                float f = std::max(cil(p, 0.210f, 0.247f, 0.0128f, 0.0015f), 0.0045f - std::hypot(p.x, p.y));
                for (float z : {0.222f, 0.233f}) f = std::max(f, -scatola(p - V{0, 0.0110f, z}, {0.0080f, 0.0060f, 0.0024f}, 0.0004f));
                uni(e, f, ACCIAIO), uni(e, scatola(p - V{0, 0.0150f, 0.241f}, {0.0018f, 0.0070f, 0.0040f}, 0.0006f), CANNA);
            } else if (m == 6) linguetta(scorre, e, {0, 0.0150f, -0.0080f}, {0, 0.0160f, -0.0240f});
            break;
        case 2:                                                                       // K98
            if (m == 1) calza(p, e, -0.0225f, {0, -0.0230f, 0.030f}, {0, -0.0210f, 0.130f}, false);
            else if (m == 2) fascia(p, e, {0, -0.0220f, 0.170f}, {0, -0.0195f, 0.290f}, 0.0224f);
            else if (m == 3) tubo_ottico(p - V{0, 0.0420f, 0}, e, 0.012f, 0.232f, 0.0150f);
            else if (m == 5) manicotto(p, e, 0.550f, 0.632f, 0.0140f, false), manicotto(p, e, 0.655f, 0.668f, 0.0135f, true);
            else if (m == 6) { const float a = -0.48f + 1.15f * s.leva; const V c = p - V{0, 0, -0.088f * s.otturatore}, r3{0.0470f * std::cos(a), 0.0470f * std::sin(a) - 0.004f, 0.028f}; uni(e, len(c - r3) - 0.0120f, ROSSO); }
            break;
        case 3:                                                                       // rotante
            if (m == 1 && s.ha_car) {                                                 // una seconda cassa sopra la prima
                const V c = p - s.car - V{0.092f, 0.0220f, 0.110f};
                uni(e, scatola(c, {0.0320f, 0.0230f, 0.0580f}, 0.004f), FELDGRAU), uni(e, scatola(c - V{0, 0.0220f, 0}, {0.0335f, 0.0040f, 0.0600f}, 0.002f), CANNA), uni(e, scatola(c - V{0, 0.0020f, -0.0590f}, {0.0080f, 0.0100f, 0.0030f}, 0.001f), OTTONE);
                for (int i = 0; i < 4; ++i) { const float u = static_cast<float>(i) / 3.0f; const V b{-0.034f - 0.018f * u, 0.0120f - 0.026f * u * u, 0}; uni(e, caps(c, b + V{0, 0, -0.016f}, b + V{0, 0, 0.018f}, 0.0058f, 0.0040f), OTTONE); }
            } else if (m == 2) {                                                      // piastra e tracolla dietro il motore
                uni(e, scatola(p - V{0, 0.0300f, -0.004f}, {0.0300f, 0.0100f, 0.0150f}, 0.004f), BACHELITE);
                for (int k : {-1, 1}) uni(e, caps(p, {static_cast<float>(k) * 0.0330f, 0.0220f, 0.018f}, {static_cast<float>(k) * 0.0300f, 0.0360f, -0.090f}, 0.0060f, 0.0070f), BACHELITE), uni(e, len(p - V{static_cast<float>(k) * 0.0330f, 0.0230f, 0.016f}) - 0.0085f, OTTONE);
            } else if (m == 5) {                                                      // due anelli di rinforzo e la bocca svasata
                const float r = std::hypot(p.x, p.y);
                for (float z : {0.440f, 0.500f}) uni(e, std::max(cil(p, z - 0.010f, z + 0.010f, 0.0405f, 0.003f), 0.0335f - r) * 0.9f, OTTONE);
                uni(e, std::max(cil(p, 0.560f, 0.600f, 0.0400f + 0.20f * cl(p.z - 0.565f, 0, 0.04f), 0.002f), 0.0345f - r) * 0.8f, ACCIAIO);
            } else if (m == 6) linguetta(p, e, {-0.0420f, 0.0240f, 0.060f}, {-0.0540f, 0.0140f, 0.050f});
            break;
        case 6: {                                                                     // doppietta
            const V c = attorno(p, PERNO_DOPPIETTA, APRE_DOPPIETTA * s.apri);
            if (m == 2) uni(e, (scatola(c - V{0, 0.0010f, 0.216f}, {0.0292f, 0.0176f, 0.026f}, 0.006f) + 0.0009f * cl(std::sin(c.z * 520.0f) * 2.0f, -1, 1)) * 0.8f, BACHELITE), uni(e, scatola(c - V{0.0100f, 0.0190f, 0.216f}, {0.0060f, 0.0014f, 0.0080f}, 0.0006f), OTTONE);
            else if (m == 3) {                                                        // bindella ventilata, tacca e perla grossa
                uni(e, scatola(c - V{0, 0.0230f, 0.372f}, {0.0052f, 0.0014f, 0.262f}, 0.0006f), CANNA);
                for (int i = 0; i < 9; ++i) uni(e, scatola(c - V{0, 0.0185f, 0.125f + 0.0615f * static_cast<float>(i)}, {0.0036f, 0.0040f, 0.0060f}, 0.001f), CANNA);
                uni(e, len(c - V{0, 0.0290f, 0.626f}) - 0.0056f, AVORIO);
                uni(e, std::max(scatola(c - V{0, 0.0280f, 0.140f}, {0.0110f, 0.0070f, 0.0020f}, 0.0006f), -scatola(c - V{0, 0.0340f, 0.140f}, {0.0030f, 0.0070f, 0.01f}, 0.0004f)), ACCIAIO);
            } else if (m == 5) {                                                      // strozzature avvitate, con la fascia d'ottone
                for (int k : {-1, 1}) { const V q = c - V{static_cast<float>(k) * 0.0118f, 0.0040f, 0}; uni(e, std::max(cil(q, 0.560f, 0.652f, 0.0128f, 0.001f), 0.0074f - std::hypot(q.x, q.y)), ACCIAIO), uni(e, cil(q, 0.568f, 0.578f, 0.0138f, 0.001f), OTTONE); }
            } else if (m == 6) { const float x = 0.022f * s.leva; linguetta(p, e, {x, 0.0190f, 0.026f}, {x, 0.0190f, 0.006f}); }
            break;
        }
        case 7:                                                                       // balestra
            if (m == 1) {                                                             // faretra sul fianco: quattro dardi con le penne in vista
                uni(e, scatola(p - V{-0.0330f, -0.0120f, 0.200f}, {0.0100f, 0.0220f, 0.060f}, 0.004f), BACHELITE);
                for (float z : {0.160f, 0.236f}) uni(e, scatola(p - V{-0.0330f, -0.0120f, z}, {0.0112f, 0.0232f, 0.0040f}, 0.002f), ACCIAIO);
                for (int i = 0; i < 4; ++i) {
                    const V q = p - V{-0.0330f + (i % 2 ? 0.0044f : -0.0044f), -0.0010f + 0.0100f * static_cast<float>(i / 2), 0};
                    uni(e, cil(q, 0.100f, 0.340f, 0.0030f), LEGNO);
                    uni(e, std::min(scatola(q - V{0, 0, 0.115f}, {0.0085f, 0.0007f, 0.022f}, 0.0002f), scatola(q - V{0, 0, 0.115f}, {0.0007f, 0.0085f, 0.022f}, 0.0002f)) * 0.8f, i % 2 ? AVORIO : ROSSO);
                }
            } else if (m == 2) uni(e, (scatola(p - V{0, -0.0238f, 0.062f}, {0.0226f, 0.0216f, 0.034f}, 0.008f) + 0.0010f * cl(std::sin(p.z * 520.0f) * 2.0f, -1, 1)) * 0.8f, BACHELITE), uni(e, scatola(p - V{0.0130f, -0.0016f, 0.062f}, {0.0050f, 0.0016f, 0.0090f}, 0.0006f), OTTONE);
            else if (m == 3) tubo_ottico(p - V{0, 0.0420f, 0}, e, 0.036f, 0.196f, 0.0135f);
            else if (m == 6) { for (int k : {-1, 1}) uni(e, cilx(p - V{0, -0.0040f, 0.422f}, static_cast<float>(k) * 0.0500f - 0.0070f, static_cast<float>(k) * 0.0500f + 0.0070f, 0.0135f), ROSSO); linguetta(p, e, {0.0190f, 0.0040f, 0.176f}, {0.0300f, 0.0000f, 0.170f}); }
            break;
        case 8: {                                                                     // pistola lanciarazzi
            const V c = attorno(p, PERNO_RAZZI, APRE_RAZZI * s.apri);
            if (m == 1) {                                                             // due cartucce di riserva sul fianco della canna
                for (int i = 0; i < 2; ++i) { const V q = c - V{-0.0310f, 0.0120f - 0.0290f * static_cast<float>(i), 0.030f}; uni(e, cil(q, 0.006f, 0.060f, 0.0128f, 0.001f), i ? AVORIO : ROSSO), uni(e, cil(q, -0.002f, 0.008f, 0.0142f, 0.001f), OTTONE), uni(e, cil(q, -0.0035f, -0.0018f, 0.0045f, 0.0005f), ACCIAIO); }
                uni(e, scatola(c - V{-0.0270f, -0.0025f, 0.064f}, {0.0150f, 0.0300f, 0.0050f}, 0.003f), ACCIAIO);
            } else if (m == 3) riflesso(c - V{0, 0.0230f, 0.060f}, e, 0.0145f);
            else if (m == 6) linguetta(p, e, {-0.0150f, -0.0060f, 0.004f}, {-0.0250f, -0.0120f, -0.006f});
            break;
        }
        case 9:                                                                       // lanciafiamme
            if (m == 1) {                                                             // seconda bombola, a sinistra
                const V c = p - s.car * 0.0f - V{-0.0640f, -0.0320f, 0};
                uni(e, cil(c, 0.040f, 0.216f, 0.0300f, 0.0140f), FELDGRAU), uni(e, cil(c, 0.112f, 0.136f, 0.0305f, 0.0005f), ROSSO), uni(e, cil(c, 0.022f, 0.044f, 0.0100f, 0.002f), OTTONE);
                for (float z : {0.078f, 0.176f}) uni(e, cil(c, z - 0.0050f, z + 0.0050f, 0.0312f, 0.001f), ACCIAIO), uni(e, scatola(p - V{-0.0300f, -0.0180f, z}, {0.0140f, 0.0045f, 0.0060f}, 0.001f), ACCIAIO);
                uni(e, caps(p, {-0.0640f, -0.0320f, 0.024f}, {-0.0120f, -0.0080f, 0.012f}, 0.0046f, 0.0046f), OTTONE);
            } else if (m == 5) {                                                      // ugello lungo con la tromba d'ottone
                const float r = std::hypot(p.x, p.y);
                uni(e, std::max(cil(p, 0.448f, 0.516f, 0.0225f + 0.16f * cl(p.z - 0.462f, 0, 0.06f), 0.0015f), 0.0175f + 0.15f * cl(p.z - 0.462f, 0, 0.06f) - r) * 0.8f, OTTONE);
                uni(e, cil(p, 0.440f, 0.454f, 0.0268f, 0.001f), ACCIAIO);
            } else if (m == 6) { const V v = p - V{0.0215f, 0.0220f, 0.215f}; uni(e, std::hypot(std::hypot(v.x * 0.72f - v.y * 0.72f, v.z) - 0.0165f, v.x * 0.72f + v.y * 0.72f) - 0.0042f, ROSSO); }
            break;
        default: break;
    }
}
