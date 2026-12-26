// L'arsenale: quattro armi nuove viste da chi spara, e i pezzi montati su tutte e otto. Il motore di resa e le mani sono di arma043.cpp.
// Tipi: 6 doppietta, 7 balestra, 8 pistola lanciarazzi, 9 lanciafiamme. Pezzi: i numeri di Modulo in armi.hpp (1 caricatore, 2 calcio, 3 mirino, 4 silenziatore, 5 canna, 6 molla).
// Uso: arsenale054 uscita.raw fili tipo pezzo [quadro, -1 tutti] [veloce]. Con un pezzo si rendono solo i punti che cambia: gli altri hanno materiale 255.
#define ARSENALE
#include "arma043.cpp"

#include <cstring>

// Ruota attorno a un perno orizzontale: le canne basculanti si aprono verso il basso
static V attorno(V p, V perno, float a) {
    const float c = std::cos(a), s = std::sin(a);
    const V q = p - perno;
    return perno + V{q.x, q.y * c + q.z * s, q.z * c - q.y * s};
}
constexpr V PERNO_DOPPIETTA{0, -0.034f, 0.150f}, PERNO_RAZZI{0, -0.024f, 0.062f};
constexpr float APRE_DOPPIETTA = 0.52f, APRE_RAZZI = 0.80f;

// Doppietta da caccia a cani esterni: due canne affiancate, bascula incisa, astina di noce. Si apre sul perno e si caricano due cartucce rosse
static void doppietta(const Posa& s, V p, Ris& e) {
    const float fuori = s.apri > 0 || s.gusci ? scatola(p - V{0, -0.120f, 0.250f}, {0.062f, 0.270f, 0.420f}, 0) : scatola(p - V{0, -0.040f, 0.270f}, {0.050f, 0.085f, 0.400f}, 0);
    if (fuori > 0.02f) { uni(e, fuori, CANNA); return; }
    float w = caps(p, {0, -0.0300f, 0.022f}, {0, -0.1080f, -0.070f}, 0.0205f, 0.0245f);                                    // impugnatura all'inglese
    w = smin(w, scatola(p - V{0, -0.0230f, 0.006f}, {0.0210f, 0.0170f, 0.030f}, 0.009f), 0.012f);
    if (p.y < -0.040f && p.z < 0.012f) w += 0.0007f * cl(std::cos((p.y + p.z) * 620.0f) * 2.0f, 0, 1) + 0.0007f * cl(std::cos((p.y - p.z) * 620.0f) * 2.0f, 0, 1);       // zigrinatura
    uni(e, w * 0.9f, LEGNO);
    // bascula, con la chiave di apertura e la tavola su cui poggiano le canne
    float b = scatola(p - V{0, -0.0110f, 0.062f}, {0.0265f, 0.0225f, 0.044f}, 0.0065f);
    b = std::min(b, scatola(p - V{0, -0.0290f, 0.128f}, {0.0225f, 0.0055f, 0.034f}, 0.002f));
    for (int k : {-1, 1}) {
        const float x = static_cast<float>(k) * 0.0136f;
        b = smin(b, len(p - V{x, 0.0045f, 0.0930f}) - 0.0145f, 0.004f);
        b = std::max(b, -(std::abs(len(p - V{static_cast<float>(k) * 0.0275f, -0.012f, 0.058f}) - 0.0160f) - 0.0007f));                      // incisione a cerchio sui fianchi
    }
    b = std::max(b, -scatola(p - V{0, 0.0118f, 0.060f}, {0.0300f, 0.0006f, 0.040f}, 0.0002f));
    uni(e, b * 0.9f, ACCIAIO);
    const float ch = 0.022f * s.leva;                                                // la chiave gira di lato quando si apre
    uni(e, caps(p, {0, 0.0135f, 0.078f}, {ch, 0.0150f, 0.022f}, 0.0046f, 0.0060f), ACCIAIO);
    // cani esterni: indietro quando sono armati, avanti dopo lo sparo
    for (int k : {-1, 1}) {
        const float x = static_cast<float>(k) * 0.0215f, giu = s.otturatore > 0 ? 1.0f : 0.0f;
        const V n{x, -0.002f, 0.050f}, m{x * 0.86f, 0.0230f, 0.030f + 0.034f * giu}, c{x * 0.90f, 0.0300f - 0.004f * giu, 0.012f + 0.030f * giu};
        uni(e, cilx(p - V{0, n.y, n.z}, x - 0.0042f, x + 0.0042f, 0.0078f), CANNA);
        uni(e, caps(p, n, m, 0.0050f, 0.0044f), ACCIAIO);
        uni(e, caps(p, m, c, 0.0044f, 0.0030f), ACCIAIO);
        uni(e, caps(p, m, {x * 0.72f, 0.0190f, m.z + 0.014f}, 0.0042f, 0.0034f), ACCIAIO);
        uni(e, len(p - V{static_cast<float>(k) * 0.0268f, -0.0110f, 0.066f}) - 0.0036f, OTTONE);
    }
    uni(e, std::max(std::abs(std::hypot(p.y + 0.0500f, p.z - 0.050f) - 0.0185f) - 0.0022f, std::abs(p.x) - 0.0045f), CANNA);
    // le canne, l'astina e la bindella con il mirino d'ottone
    const V c = attorno(p, PERNO_DOPPIETTA, APRE_DOPPIETTA * s.apri);
    for (int k : {-1, 1}) {
        const V q = c - V{static_cast<float>(k) * (0.0140f - 0.004f * (c.z - 0.1f)), 0.0040f, 0};
        const float a = 0.0140f - 0.0075f * cl(c.z - 0.10f, 0, 0.54f), canna = cil(q, 0.107f, 0.640f, a, 0.0008f);
        uni(e, std::max(canna, 0.0092f - 0.004f * cl(c.z - 0.2f, 0, 0.4f) - std::hypot(q.x, q.y) - (c.z > 0.180f && c.z < 0.600f ? 1.0f : 0.0f)), CANNA);
        uni(e, cil(q, 0.107f, 0.122f, 0.0152f, 0.001f) + std::max(0.0f, 0.0104f - std::hypot(q.x, q.y)), ACCIAIO);
        if (s.gusci) {
            const V g = q - s.guscio;
            uni(e, cil(g, 0.112f, 0.165f, 0.0098f, 0.001f), ROSSO);
            uni(e, cil(g, 0.1030f, 0.1120f, 0.0116f, 0.001f), OTTONE);
            uni(e, cil(g, 0.1015f, 0.1035f, 0.0040f, 0.0005f), s.gusci == 1 ? CANNA : ACCIAIO);
        }
    }
    uni(e, scatola(c - V{0, 0.0135f, 0.372f}, {0.0046f, 0.0024f, 0.262f}, 0.0008f), ACCIAIO);
    uni(e, len(c - V{0, 0.0175f, 0.628f}) - 0.0034f, OTTONE);
    float l = scatola(c - V{0, -0.0150f, 0.262f}, {0.0245f, 0.0135f, 0.092f}, 0.0110f);
    l = smin(l, caps(c, {0, -0.0190f, 0.200f}, {0, -0.0140f, 0.352f}, 0.0190f, 0.0135f), 0.010f);
    if (std::abs(c.z - 0.262f) < 0.060f && c.y < -0.012f) l += 0.0006f * cl(std::cos((c.y + c.z) * 620.0f) * 2.0f, 0, 1);
    uni(e, l * 0.9f, LEGNO);
    uni(e, scatola(c - V{0, -0.0200f, 0.358f}, {0.0110f, 0.0070f, 0.0070f}, 0.003f), ACCIAIO);
}

// Balestra: teniere di noce, arco d'acciaio legato con la corda, staffa davanti, dardo impennato di rosso
static void arco(const Posa& s, V p, Ris& e) {
    constexpr float APERTA = 0.236f;
    const float sforzo = 0.045f + 0.075f * s.corda, xt = APERTA - 0.026f * s.corda, u = std::abs(p.x) / xt, z = 0.436f - sforzo * u * u, pende = 2.0f * sforzo * u / xt;
    const float alto = 0.0098f - 0.0040f * u, spesso = 0.0046f - 0.0014f * u;
    const V q{std::abs(p.x) - xt, p.y + 0.0040f, (p.z - z) / std::sqrt(1.0f + pende * pende)};
    uni(e, std::max(scatola({0, q.y, q.z}, {1.0f, alto, spesso}, 0.0015f), q.x) * 0.8f, ACCIAIO);
    const V punta{xt - 0.004f, -0.0010f, 0.436f - sforzo - 0.002f};
    const V d{std::abs(p.x), p.y, p.z};
    uni(e, scatola(d - punta, {0.0036f, 0.0085f, 0.0070f}, 0.002f), CANNA);          // le cocche
    const float zn = 0.436f - sforzo - 0.004f - (0.255f - 0.075f - 0.004f) * s.corda;
    uni(e, caps(d, punta, {0.0060f, 0.0075f * s.corda + 0.0010f, zn}, 0.0021f, 0.0024f), CORDA);
    uni(e, caps(d, {0, 0.0075f * s.corda + 0.0010f, zn}, {0.0200f, 0.0070f * s.corda + 0.0010f, zn + 0.018f * s.corda}, 0.0034f, 0.0030f), POLSINO);
}
static void balestra(const Posa& s, V p, Ris& e) {
    const float fuori = scatola(p - V{0, -0.040f, 0.250f}, {0.250f, 0.090f, 0.290f}, 0);
    if (fuori > 0.02f) { uni(e, fuori, LEGNO); return; }
    float w = caps(p, {0, -0.0230f, 0.060f}, {0, -0.0190f, 0.424f}, 0.0215f, 0.0165f);
    w = smin(w, scatola(p - V{0, -0.0230f, 0.050f}, {0.0205f, 0.0190f, 0.095f}, 0.008f), 0.012f);
    w = std::max(w, p.y - 0.0010f);
    w = smin(w, caps(p, {0, -0.0400f, 0.040f}, {0, -0.1200f, -0.040f}, 0.0205f, 0.0235f), 0.018f);
    for (int k : {-1, 1}) w = std::max(w, -caps(p, {static_cast<float>(k) * 0.0225f, -0.020f, 0.23f}, {static_cast<float>(k) * 0.0205f, -0.019f, 0.37f}, 0.0036f, 0.0036f));
    uni(e, w * 0.9f, LEGNO);
    // guida del dardo, con la scanalatura; davanti una piastrina d'osso
    float g = scatola(p - V{0, 0.0015f, 0.300f}, {0.0098f, 0.0040f, 0.130f}, 0.001f);
    g = std::max(g, -cil(p - V{0, 0.0080f, 0}, 0.10f, 0.50f, 0.0046f));
    uni(e, g, CANNA);
    uni(e, std::max(scatola(p - V{0, 0.0015f, 0.418f}, {0.0125f, 0.0050f, 0.0080f}, 0.001f), 0.0046f - std::hypot(p.x, p.y - 0.008f)), AVORIO);
    // cassa della noce e noce
    uni(e, scatola(p - V{0, 0.0000f, 0.150f}, {0.0170f, 0.0085f, 0.040f}, 0.002f), ACCIAIO);
    for (float z : {0.122f, 0.180f}) for (int k : {-1, 1}) uni(e, len(p - V{static_cast<float>(k) * 0.0115f, 0.0085f, z}) - 0.0028f, OTTONE);
    uni(e, std::max(cilx(p - V{0, 0.0040f, 0.176f}, -0.0100f, 0.0100f, 0.0112f), -scatola(p - V{0, 0.0140f, 0.176f}, {0.0040f, 0.0100f, 0.02f}, 0.001f)), AVORIO);
    uni(e, std::max(scatola(p - V{0, 0.0185f, 0.118f}, {0.0100f, 0.0110f, 0.0018f}, 0.0006f), -scatola(p - V{0, 0.0270f, 0.118f}, {0.0024f, 0.0070f, 0.01f}, 0.0004f)), ACCIAIO);       // tacca di mira
    arco(s, p, e);
    uni(e, scatola(p - V{0, -0.0060f, 0.432f}, {0.0215f, 0.0135f, 0.0130f}, 0.004f), CANNA);                              // sella dell'arco e legatura
    for (int k : {-1, 1}) uni(e, caps(p, {static_cast<float>(k) * 0.0200f, -0.0180f, 0.405f}, {static_cast<float>(k) * 0.0205f, 0.0080f, 0.444f}, 0.0036f, 0.0036f), CORDA), uni(e, caps(p, {static_cast<float>(k) * 0.0205f, 0.0080f, 0.420f}, {static_cast<float>(k) * 0.0200f, -0.0180f, 0.448f}, 0.0036f, 0.0036f), CORDA);
    const V st = p - V{0, -0.0130f, 0.474f};                                         // staffa
    uni(e, std::max(std::hypot(std::hypot(st.x * 0.86f, st.z) - 0.0270f, st.y) - 0.0036f, -st.z - 0.022f) * 0.85f, ACCIAIO);
    uni(e, std::max(std::abs(std::hypot(p.y + 0.0500f, p.z - 0.060f) - 0.0170f) - 0.0022f, std::abs(p.x) - 0.0042f), CANNA);
    if (s.dardo) {
        const V d = p - s.guscio - V{0, 0.0080f, 0};
        uni(e, cil(d, 0.178f, 0.462f, 0.0034f, 0.001f), LEGNO);
        uni(e, caps(d, {0, 0, 0.458f}, {0, 0, 0.498f}, 0.0062f, 0.0008f), LAMA);
        const float t = cl((d.z - 0.190f) / 0.060f, 0, 1), lungo = 0.0150f * (1 - t) + 0.003f;
        float k = std::min(scatola(d - V{0, 0, 0.220f}, {lungo, 0.0007f, 0.030f}, 0.0002f), scatola(d - V{0, lungo * 0.5f, 0.220f}, {0.0007f, lungo * 0.5f, 0.030f}, 0.0002f));
        uni(e, k * 0.8f, ROSSO);
    }
}

// Pistola lanciarazzi: canna corta e grossa, basculante; la cartuccia ha la testa rossa
static void segnalatore(const Posa& s, V p, Ris& e) {
    const float fuori = scatola(p - V{0, -0.050f, 0.080f}, {0.032f, 0.170f, 0.170f}, 0);
    if (fuori > 0.02f) { uni(e, fuori, FELDGRAU); return; }
    const V as{0, -0.045f, 0.030f}, bs{0, -0.130f, -0.012f}, asse = norm(bs - as);
    float t = scatola(p - V{0, -0.0230f, 0.024f}, {0.0130f, 0.0130f, 0.048f}, 0.004f);
    t = std::min(t, cil(p, -0.016f, -0.003f, 0.0212f, 0.004f));                      // culatta: il disco che chiude la canna
    t = smin(t, scatola(p - V{0, -0.0100f, -0.010f}, {0.0115f, 0.0180f, 0.010f}, 0.004f), 0.004f);
    uni(e, t, ACCIAIO);
    const float ch = -0.55f * s.otturatore;
    V q = p - V{0, 0.0080f, -0.017f};
    q = {q.x, q.y * std::cos(ch) - q.z * std::sin(ch), q.y * std::sin(ch) + q.z * std::cos(ch)};
    uni(e, caps(q, {0, -0.004f, 0}, {0, 0.0160f, -0.010f}, 0.0052f, 0.0044f), CANNA);
    uni(e, cilx(q - V{0, 0.0190f, -0.013f}, -0.0058f, 0.0058f, 0.0054f + 0.0006f * cl(std::sin(std::atan2(q.y - 0.019f, q.z + 0.013f) * 12.0f) * 2.0f, -1, 1)), ACCIAIO);
    uni(e, cilx(p - PERNO_RAZZI, -0.0165f, 0.0165f, 0.0062f), OTTONE);
    uni(e, std::max(std::abs(std::hypot(p.y + 0.0500f, p.z - 0.058f) - 0.0175f) - 0.0024f, std::abs(p.x) - 0.0046f), ACCIAIO);
    uni(e, caps(p, {0, -0.036f, 0.062f}, {0, -0.058f, 0.054f}, 0.0032f, 0.0026f), CANNA);
    float g = std::max(caps(p, as, bs, 0.0172f, 0.0190f), std::abs(p.x) - 0.0155f);
    const float l = dot(p - as, asse);
    if (std::abs(p.x) > 0.008f && l > 0.010f && l < 0.082f) g += 0.0008f * cl(std::sin(l * 760.0f) * 2.0f, -1, 1);
    uni(e, g * 0.9f, LEGNO);
    uni(e, cilx(p - V{0, -0.086f, 0.010f}, -0.0168f, 0.0168f, 0.0036f), ACCIAIO);
    const V c = attorno(p, PERNO_RAZZI, APRE_RAZZI * s.apri);
    const float rr = std::hypot(c.x, c.y);
    uni(e, std::max(cil(c, 0.000f, 0.172f, 0.0200f, 0.001f), 0.0150f - rr - (c.z > 0.075f && c.z < 0.128f ? 1.0f : 0.0f)), FELDGRAU);
    uni(e, std::max(cil(c, 0.160f, 0.178f, 0.0224f, 0.002f), 0.0150f - rr), ACCIAIO);
    uni(e, cil(c, 0.050f, 0.058f, 0.0216f, 0.001f) + std::max(0.0f, 0.0160f - rr), ACCIAIO);
    uni(e, cil(c, 0.000f, 0.010f, 0.0216f, 0.001f) + std::max(0.0f, 0.0160f - rr), ACCIAIO);
    uni(e, scatola(c - V{0, 0.0215f, 0.092f}, {0.0032f, 0.0030f, 0.070f}, 0.001f), FELDGRAU);                                // costa di mira
    uni(e, std::max(scatola(c - V{0, 0.0285f, 0.168f}, {0.0018f, 0.0075f, 0.0070f}, 0.0006f), (c.y - 0.036f) + (c.z - 0.168f) * 0.5f), CANNA);
    uni(e, std::max(scatola(c - V{0, 0.0262f, 0.012f}, {0.0085f, 0.0045f, 0.0026f}, 0.0006f), -scatola(c - V{0, 0.0310f, 0.012f}, {0.0022f, 0.0050f, 0.01f}, 0.0004f)), ACCIAIO);
    uni(e, scatola(c - V{0, -0.0230f, 0.085f}, {0.0085f, 0.0060f, 0.040f}, 0.003f), FELDGRAU);
    if (s.gusci) {
        const V z = c - s.guscio;
        uni(e, cil(z, 0.004f, 0.062f, 0.0142f, 0.001f), s.gusci == 1 ? CORDA : ROSSO);
        uni(e, cil(z, -0.0030f, 0.0045f, 0.0166f, 0.001f), OTTONE);
        uni(e, cil(z, -0.0045f, -0.0028f, 0.0050f, 0.0005f), s.gusci == 1 ? CANNA : ACCIAIO);
    }
}

// Lanciafiamme: lancia smaltata, manicotto forato attorno all'ugello, bombola a lato, manometro rivolto a chi spara
constexpr V QUADRANTE{-0.004f, 0.0400f, 0.070f};
static void lanciafiamme(const Posa& s, V p, Ris& e) {
    const float fuori = scatola(p - V{0.030f, -0.060f, 0.230f}, {0.100f, 0.130f, 0.270f}, 0);
    if (fuori > 0.02f) { uni(e, fuori, FELDGRAU); return; }
    const float a = std::atan2(p.x, p.y), rr = std::hypot(p.x, p.y);
    uni(e, cil(p, 0.000f, 0.300f, 0.0215f, 0.002f), FELDGRAU);
    for (float z : {0.018f, 0.150f, 0.292f}) uni(e, cil(p, z - 0.007f, z + 0.007f, 0.0240f, 0.002f), ACCIAIO);
    for (int i = 0; i < 6; ++i) { const float b = 0.5236f + 1.0471976f * static_cast<float>(i); uni(e, len(p - V{std::sin(b) * 0.0240f, std::cos(b) * 0.0240f, 0.150f}) - 0.0030f, CANNA); }
    uni(e, cil(p, -0.016f, 0.002f, 0.0180f + 0.0008f * cl(std::sin(a * 14.0f) * 2.0f, -1, 1), 0.003f) * 0.9f, OTTONE);       // tappo dietro
    // manicotto con tre giri di fori, e dentro l'ugello d'ottone
    float m = std::max(cil(p, 0.300f, 0.452f, 0.0245f, 0.001f), 0.0215f - rr);
    for (int g = 0; g < 4; ++g) {
        const float z = 0.322f + 0.033f * static_cast<float>(g), k = std::remainder(a + (g % 2 ? 0.3927f : 0.0f), 0.7854f);
        m = std::max(m, 0.0092f - std::hypot(k * 0.0235f, p.z - z) - (rr < 0.012f ? 1.0f : 0.0f));
    }
    uni(e, m * 0.85f, ACCIAIO);
    uni(e, cil(p, 0.296f, 0.420f, 0.0105f), CANNA);
    uni(e, std::max(cil(p, 0.415f, 0.472f, 0.0125f + 0.10f * cl(p.z - 0.445f, 0, 0.03f), 0.001f), 0.0070f - rr) * 0.9f, OTTONE);
    // il fuoco d'innesco sta sotto l'ugello, con il suo tubicino
    uni(e, caps(p, {-0.0190f, 0.0160f, 0.045f}, {-0.0180f, 0.0170f, 0.285f}, 0.0048f, 0.0048f), OTTONE);
    uni(e, caps(p, {-0.0180f, 0.0170f, 0.285f}, {-0.0215f, 0.0205f, 0.470f}, 0.0048f, 0.0040f), OTTONE);
    uni(e, std::max(cil(p - V{-0.0218f, 0.0208f, 0}, 0.452f, 0.480f, 0.0074f, 0.001f), 0.0040f - std::hypot(p.x + 0.0218f, p.y - 0.0208f)), ACCIAIO);
    // manometro: cassa, ghiera, quadrante chiaro; la lancetta la disegna il gioco, secondo quanta miscela resta
    const V q = p - QUADRANTE;
    uni(e, caps(p, {0, 0.018f, QUADRANTE.z + 0.006f}, {QUADRANTE.x, 0.032f, QUADRANTE.z + 0.006f}, 0.0062f, 0.0062f), OTTONE);
    uni(e, cil(q, 0.000f, 0.014f, 0.0190f, 0.003f), CANNA);
    uni(e, std::max(cil(q, -0.0035f, 0.0035f, 0.0205f, 0.001f), 0.0168f - std::hypot(q.x, q.y)), OTTONE);
    uni(e, cil(q, -0.0010f, 0.0020f, 0.0172f, 0.0003f), AVORIO);
    for (int i = 0; i < 7; ++i) {                                                    // le tacche; le prime due, a secco, sono rosse
        const float b = -2.1f + 0.7f * static_cast<float>(i), sb = std::sin(b), cb = std::cos(b);
        uni(e, scatola({q.x * cb - q.y * sb, q.x * sb + q.y * cb - 0.0132f, q.z + 0.0012f}, {0.0009f, 0.0024f, 0.0009f}, 0.0002f), i < 2 ? ROSSO : CANNA);
    }
    // rubinetto a volantino
    const V v = p - V{0.0215f, 0.0220f, 0.215f};
    uni(e, caps(p, {0.010f, 0.010f, 0.215f}, {0.0215f, 0.0220f, 0.215f}, 0.0046f, 0.0040f), OTTONE);
    uni(e, std::hypot(std::hypot(v.x * 0.72f - v.y * 0.72f, v.z) - 0.0125f, v.x * 0.72f + v.y * 0.72f) - 0.0032f, ROSSO);
    // impugnature
    uni(e, caps(p, {0, -0.022f, 0.262f}, {0, -0.135f, 0.256f}, 0.0150f, 0.0165f), BACHELITE);
    uni(e, scatola(p - V{0, -0.0240f, 0.262f}, {0.0170f, 0.0060f, 0.0200f}, 0.002f), ACCIAIO);
    uni(e, caps(p, {0, -0.030f, 0.040f}, {0, -0.130f, 0.008f}, 0.0170f, 0.0185f), BACHELITE);
    uni(e, std::max(std::abs(std::hypot(p.y + 0.0420f, p.z - 0.082f) - 0.0190f) - 0.0024f, std::abs(p.x) - 0.0046f), ACCIAIO);
    // bombola
    uni(e, caps(p, {0.018f, -0.012f, 0.030f}, {0.050f, -0.024f, 0.016f}, 0.0050f, 0.0050f), CANNA);
    for (float z : {0.075f, 0.185f}) uni(e, scatola(p - V{0.040f, -0.024f, z}, {0.0200f, 0.0050f, 0.0070f}, 0.001f), ACCIAIO);
    if (s.ha_car) {
        const V c = p - s.car - V{0.0760f, -0.0300f, 0};
        uni(e, cil(c, 0.032f, 0.232f, 0.0365f, 0.0160f), FELDGRAU);
        for (float z : {0.075f, 0.185f}) uni(e, cil(c, z - 0.0060f, z + 0.0060f, 0.0378f, 0.001f), ACCIAIO);
        uni(e, cil(c, 0.112f, 0.140f, 0.0370f, 0.0005f), ROSSO);
        uni(e, cil(c, 0.018f, 0.036f, 0.0120f, 0.002f), OTTONE);
        uni(e, cil(c, 0.004f, 0.020f, 0.0085f, 0.001f), OTTONE);
        uni(e, caps(c, {-0.0130f, 0.004f, 0.010f}, {0.0130f, 0.004f, 0.010f}, 0.0036f, 0.0036f), ACCIAIO);
    }
}
void Modello::speciale(V p, Ris& e) const {
    switch (s.tipo) {
        case 6: doppietta(s, p, e); break;
        case 7: balestra(s, p, e); break;
        case 8: segnalatore(s, p, e); break;
        default: lanciafiamme(s, p, e); break;
    }
}
#include "arsenale054.hpp"
#ifdef FOGGE
#include "fogge061.hpp"
#endif

// Quadri della ricarica: gli stessi numeri stanno in Scena::arma
static std::vector<Posa> pose_nuove(int tipo) {
    std::vector<Posa> pose;
    Posa f;
    f.tipo = tipo;
    auto rampa = [](float t, float a, float b, float c, float d) { return liscio(a, b, t) - liscio(c, d, t); };
    auto urto = [](float t, float dove, float largo) { return std::max(0.0f, 1.0f - std::abs(t - dove) / largo); };
    if (tipo == 6) {
        f.dove = {0.056f, -0.108f, 0.285f}, f.imb = -0.082f, f.becc = 0.054f, f.roll = 0.07f, f.mano = {0, -0.004f, -0.046f};
        pose.push_back(f);
        for (float k : {1.0f, 0.5f}) { Posa p = f; p.dove.z -= 0.034f * k, p.dove.y += 0.013f * k, p.becc += 0.085f * k, p.roll += 0.02f * k, p.otturatore = 1; pose.push_back(p); }
        for (int i = 0; i < 24; ++i) {                                              // chiave, canne giu', via le vuote, due nuove, si richiude
            const float t = (static_cast<float>(i) + 0.5f) / 24.0f;
            Posa p = f;
            const float su = rampa(t, 0, 0.12f, 0.88f, 1.0f), via = rampa(t, 0.10f, 0.26f, 0.68f, 0.80f), porta = rampa(t, 0.30f, 0.46f, 0.58f, 0.70f);
            p.apri = rampa(t, 0.09f, 0.22f, 0.74f, 0.84f), p.leva = rampa(t, 0.02f, 0.09f, 0.80f, 0.86f), p.otturatore = t < 0.16f ? 1.0f : 0.0f;
            p.dove = p.dove + V{-0.012f * su, 0.034f * su + 0.006f * urto(t, 0.84f, 0.05f), 0.030f * su}, p.roll -= 0.26f * su, p.becc += 0.10f * su - 0.05f * urto(t, 0.22f, 0.06f) + 0.05f * urto(t, 0.85f, 0.05f);
            if (t < 0.32f) p.gusci = 1, p.guscio = V{0, 0.010f, -0.075f} * liscio(0.18f, 0.23f, t) + V{0, 0.080f, -0.080f} * liscio(0.23f, 0.32f, t);
            else if (t > 0.40f) p.gusci = 2, p.guscio = V{0, 0.006f, -0.070f} * (1.0f - liscio(0.50f, 0.60f, t));
            // la sinistra: segue l'astina che scende, lascia, torna con le cartucce alla culatta, riprende l'astina
            const V astina{0, -0.075f * p.apri, -0.018f * p.apri}, fuori{-0.030f, -0.260f, -0.060f}, culatta{-0.004f, -0.030f + 0.012f * liscio(0.50f, 0.60f, t), -0.215f + 0.035f * liscio(0.50f, 0.60f, t)};
            const V giu = f.mano + astina;
            p.mano = giu * (1 - via) + (fuori * (1 - porta) + (f.mano + culatta) * porta) * via;
            pose.push_back(p);
        }
    } else if (tipo == 7) {
        f.dove = {0.052f, -0.110f, 0.300f}, f.imb = -0.080f, f.becc = 0.040f, f.roll = 0.06f, f.mano = {0, -0.004f, 0.006f};
        pose.push_back(f);
        for (float k : {1.0f, 0.4f}) { Posa p = f; p.dove.z -= 0.010f * k, p.dove.y -= 0.004f * k, p.becc -= 0.018f * k, p.corda = k > 0.9f ? -0.12f : 0.0f, p.dardo = false; pose.push_back(p); }
        { Posa p = f; p.corda = 0, p.dardo = false, pose.push_back(p); }            // scarica: la corda è a riposo
        for (int i = 0; i < 24; ++i) {                                              // la sinistra tira la corda fino alla noce, poi posa il dardo
            const float t = (static_cast<float>(i) + 0.5f) / 24.0f;
            Posa p = f;
            const float su = rampa(t, 0, 0.12f, 0.88f, 1.0f), tira = liscio(0.18f, 0.44f, t), prende = rampa(t, 0.02f, 0.16f, 0.48f, 0.56f), posa = liscio(0.68f, 0.78f, t), via = rampa(t, 0.50f, 0.60f, 0.82f, 0.94f);
            p.corda = t < 0.18f ? 0.0f : tira, p.dardo = t > 0.60f, p.guscio = V{-0.030f, 0.055f, -0.020f} * (1 - posa);
            p.dove = p.dove + V{-0.014f * su, 0.026f * su + 0.004f * urto(t, 0.44f, 0.04f), 0.036f * su}, p.becc += 0.09f * su + 0.03f * std::sin(tira * 3.1416f), p.roll -= 0.12f * su;
            if (t < 0.52f && t > 0.06f) {                                           // il pugno sulla corda
                const float sforzo = 0.045f + 0.075f * p.corda, zn = 0.432f - sforzo - 0.176f * p.corda;
                p.mano_giro = 1, p.mano = V{0.004f, 0.082f, zn - 0.292f} + V{-0.060f, -0.170f, 0.040f} * (1 - prende);
            } else if (t >= 0.52f && t < 0.90f) {
                p.mano_giro = 1, p.mano = V{-0.020f, 0.084f, -0.030f} + V{-0.010f, 0.040f, -0.020f} * (1 - posa) + V{-0.060f, -0.230f, 0} * (1 - via);
            } else p.mano = f.mano + V{-0.050f, -0.150f, 0} * (t < 0.5f ? liscio(0, 0.06f, t) : 1.0f - liscio(0.90f, 0.98f, t));
            pose.push_back(p);
        }
    } else if (tipo == 8) {
        f.dove = {0.040f, -0.076f, 0.350f}, f.imb = -0.085f, f.becc = 0.085f, f.roll = 0.07f, f.ha_mano = false, f.otturatore = 1;
        pose.push_back(f);
        for (float k : {1.0f, 0.5f}) { Posa p = f; p.dove.z -= 0.020f * k, p.dove.y += 0.012f * k, p.becc += 0.170f * k, p.otturatore = 0; pose.push_back(p); }
        { Posa p = f; p.otturatore = 0, pose.push_back(p); }
        for (int i = 0; i < 20; ++i) {
            const float t = (static_cast<float>(i) + 0.5f) / 20.0f;
            Posa p = f;
            const float su = rampa(t, 0, 0.14f, 0.86f, 1.0f), porta = rampa(t, 0.30f, 0.50f, 0.66f, 0.82f), dentro = liscio(0.52f, 0.62f, t);
            p.apri = rampa(t, 0.10f, 0.24f, 0.72f, 0.82f), p.otturatore = t < 0.84f ? 0.0f : liscio(0.84f, 0.92f, t);
            p.dove = p.dove + V{-0.012f * su, 0.040f * su + 0.008f * urto(t, 0.82f, 0.05f), 0.020f * su}, p.roll -= 0.45f * su, p.becc += 0.22f * su - 0.06f * urto(t, 0.24f, 0.06f), p.imb -= 0.08f * su;
            if (t < 0.36f) p.gusci = 1, p.guscio = V{0, 0.014f, -0.060f} * liscio(0.18f, 0.24f, t) + V{0.020f, 0.110f, -0.060f} * liscio(0.24f, 0.36f, t);
            else if (t > 0.34f) p.gusci = 2, p.guscio = V{-0.004f, 0.020f, -0.070f} * (1 - dentro) + V{-0.060f, -0.180f, 0} * (1 - liscio(0.34f, 0.50f, t));
            p.ha_mano = t > 0.30f && t < 0.84f, p.mano = V{-0.004f, 0.078f, -0.330f} + V{-0.004f, 0.014f, -0.040f} * (1 - dentro) + V{-0.070f, -0.200f, 0} * (1 - porta);
            pose.push_back(p);
        }
    } else {
        f.dove = {0.060f, -0.130f, 0.300f}, f.imb = -0.075f, f.becc = 0.066f, f.roll = 0.06f;
        pose.push_back(f);
        for (float k : {1.0f, 0.5f}) { Posa p = f; p.dove.z -= 0.007f * k, p.dove.y += 0.003f * k, p.dove.x += 0.002f * (1 - k), p.becc += 0.010f * k; pose.push_back(p); }
        for (int i = 0; i < 24; ++i) {                                              // la bombola vuota si stacca, la sinistra porta la piena e apre il rubinetto
            const float t = (static_cast<float>(i) + 0.5f) / 24.0f;
            Posa p = f;
            const float su = rampa(t, 0, 0.12f, 0.88f, 1.0f), giu = rampa(t, 0.10f, 0.28f, 0.40f, 0.62f), va = rampa(t, 0.14f, 0.34f, 0.76f, 0.90f);
            p.roll -= 0.40f * su, p.becc += 0.08f * su + 0.02f * urto(t, 0.64f, 0.04f), p.dove = p.dove + V{-0.044f * su, 0.050f * su + 0.006f * urto(t, 0.64f, 0.04f), 0.045f * su};
            p.car = V{0.030f, -0.260f, -0.060f} * giu, p.ha_car = giu < 0.98f;
            p.mano = (V{0.086f, 0.004f, -0.130f} + p.car) * va;
            pose.push_back(p);
        }
    }
    return pose;
}
// Dove esce il colpo, lungo la canna; con il silenziatore o la canna pesante cambia
static V bocca(int tipo, int pezzo) {
    constexpr float Z[] = {0.532f, 0.217f, 0.664f, 0.590f, 0, 0, 0.640f, 0.470f, 0.178f, 0.476f};
    float z = Z[tipo];
    if (pezzo == 11) z += tipo == 1 || tipo == 9 ? 0.034f : tipo == 7 ? 0.0f : 0.048f;       // cono e freno
    if (pezzo == 12) z += tipo == 7 ? 0.0f : 0.028f;
    if (pezzo == 4) z += tipo == 0 ? 0.128f : 0.112f;
    if (pezzo == 5) z += tipo == 0 ? 0.004f : tipo == 1 ? 0.030f : tipo == 2 ? 0.036f : tipo == 9 ? 0.040f : 0.008f;
    return {0, tipo == 6 ? 0.004f : tipo == 7 ? 0.008f : 0.0f, z};
}
int main(int n, char** v) {
    if (n < 5) return 2;
    const int fili = std::atoi(v[2]), tipo = std::atoi(v[3]), pezzo = std::atoi(v[4]), solo = n > 5 ? std::atoi(v[5]) : -1;       // pezzo: da 10 le sezioni di fogge061.hpp, -1 lo strato dei segni
    SU = n > 6 ? 1 : 2, A = 420, Y0 = 120;                                          // più alto del riquadro di arma043: canne aperte e cannocchiali salgono
    std::vector<Posa> pose = tipo < 6 ? pose_di(tipo) : pose_nuove(tipo);
    const Posa ferma = pose.front();
    if (solo >= 0) pose = {pose[static_cast<std::size_t>(solo)]};
    FILE* f = std::fopen(v[1], "wb");
    if (!f) return 1;
    const std::int32_t t[3] = {L, A, static_cast<std::int32_t>(pose.size())};
    std::fwrite("OFA1", 1, 4, f), std::fwrite(t, 4, 3, f);
    auto squadra = [&](auto&& fai) { std::atomic<int> riga{0}; std::vector<std::thread> th; for (int i = 0; i < fili; ++i) th.emplace_back([&] { fai(riga); }); for (auto& q : th) q.join(); };
    for (Posa& p : pose) {
        p.pezzo = std::max(0, pezzo);
        std::vector<std::uint8_t> out(static_cast<std::size_t>(L * A * 2)), dove;
#ifdef FOGGE
        if (pezzo < 0) { squadra([&](std::atomic<int>& riga) { segni(p, out, riga); }), std::fwrite(out.data(), 1, out.size(), f); continue; }
#endif
        if (pezzo) {                                                                // prima si cerca dove il pezzo si vede, poi si rende solo lì
            std::vector<std::uint8_t> vista(static_cast<std::size_t>(L * A));
            const Modello m(p);
            squadra([&](std::atomic<int>& riga) {
                for (int y; (y = riga.fetch_add(1)) < A;) for (int x = 0; x < L; ++x) {
                    const V d = norm({(static_cast<float>(X0 + x) + 0.5f - 480.0f) / FUOCO, -(static_cast<float>(Y0 + y) + 0.5f - 270.0f) / FUOCO, 1.0f});
                    float q = 0.10f;
                    for (int k = 0; k < 120 && q < 1.05f; ++k) { Ris e{1.0f, NIENTE}; m.pezzi(per(m.r, d * q - p.dove), e); if (e.d < 0.0025f) { vista[static_cast<std::size_t>(y * L + x)] = 1; break; } q += e.d * 0.9f; }
                }
            });
            dove.assign(vista.size(), 0);
            for (int y = 2; y < A - 2; ++y) for (int x = 2; x < L - 2; ++x) if (vista[static_cast<std::size_t>(y * L + x)]) for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) dove[static_cast<std::size_t>((y + j) * L + x + i)] = 1;
        }
        squadra([&](std::atomic<int>& riga) { quadro(p, out, riga, pezzo ? &dove : nullptr); });
        std::fwrite(out.data(), 1, out.size(), f);
    }
    // due punti sullo schermo, ad arma ferma: la volata, e per il lanciafiamme il centro del manometro
    const M3 r = giro(ferma.imb, ferma.becc, ferma.roll);
    for (V q : {bocca(tipo, pezzo), tipo == 9 ? QUADRANTE : V{}}) {
        const V b = ferma.dove + r.a * q.x + r.b * q.y + r.c * q.z;
        const std::int32_t k[2] = {static_cast<std::int32_t>(480.0f + FUOCO * b.x / b.z), static_cast<std::int32_t>(270.0f - FUOCO * b.y / b.z)};
        std::fwrite(k, 4, 2, f);
    }
    return std::fclose(f) ? 1 : 0;
}
