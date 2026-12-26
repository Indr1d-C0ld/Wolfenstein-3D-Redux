// Le armi viste da chi spara: modelli originali puntati in avanti, resi a tinte piene per la pixel art.
// Tipi: 0 mitra (MP40), 1 pistola (P38), 2 fucile (K98), 3 rotante a sei canne, 4 coltello e 5 granata nella mano sinistra (048).
// Uso: arma043 uscita.raw [fili] [quadro, -1 tutti] [tipo] [veloce]  ->  intestazione "OFA1", larghezza, altezza, numero; poi per ogni quadro materiale e tono (due byte a punto).
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
struct V { float x, y, z; };
static V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len(V a) { return std::sqrt(dot(a, a)); }
static V norm(V a) { return a * (1.0f / std::max(1e-9f, len(a))); }
static float cl(float v, float a, float b) { return std::clamp(v, a, b); }
static float liscio(float a, float b, float t) { t = cl((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
struct M3 { V a, b, c; };                                                           // righe
static V per(const M3& m, V p) { return {dot(m.a, p), dot(m.b, p), dot(m.c, p)}; }
static M3 giro(float imb, float becc, float roll) {                                 // imbardata, beccheggio, rollio
    const float cy = std::cos(imb), sy = std::sin(imb), cp = std::cos(becc), sp = std::sin(becc), cr = std::cos(roll), sr = std::sin(roll);
    const V z{sy * cp, sp, cy * cp}, x0{cy, 0, -sy}, y0{-sy * sp, cp, -cy * sp};
    return {x0 * cr + y0 * sr, y0 * cr - x0 * sr, z};                               // x, y, z del pezzo nello spazio dell'occhio
}
enum Mat : std::uint8_t { NIENTE, ACCIAIO, BACHELITE, PELLE, MANICA, OTTONE, CANNA, POLSINO, LEGNO, TURCHESE, FELDGRAU, LAMA, ROSSO, CORDA, AVORIO, MATERIALI };
struct Ris { float d; Mat m; };
static void uni(Ris& r, float d, Mat m) { if (d < r.d) r = {d, m}; }
static float smin(float a, float b, float k) { const float h = std::max(k - std::abs(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; }
static float scatola(V p, V b, float r) {
    const V q{std::abs(p.x) - b.x + r, std::abs(p.y) - b.y + r, std::abs(p.z) - b.z + r};
    return len({std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r;
}
static float cil(V p, float z0, float z1, float r, float sm = 0.001f) {              // cilindro lungo la canna
    const float a = std::hypot(p.x, p.y) - r + sm, b = std::max(z0 - p.z, p.z - z1) + sm;
    return std::min(std::max(a, b), 0.f) + std::hypot(std::max(a, 0.f), std::max(b, 0.f)) - sm;
}
static float cilx(V p, float x0, float x1, float r) { return cil({p.y, p.z, p.x}, x0, x1, r); }
static float caps(V p, V a, V b, float r0, float r1) {
    const V pa = p - a, ba = b - a;
    const float h = cl(dot(pa, ba) / dot(ba, ba), 0, 1);
    return len(pa - ba * h) - (r0 + (r1 - r0) * h);
}
static float caso(int x, int y, int z) { std::uint32_t h = static_cast<std::uint32_t>(x * 73856093 ^ y * 19349663 ^ z * 83492791); h ^= h >> 13, h *= 0x5bd1e995u, h ^= h >> 15; return static_cast<float>(h & 0xffff) / 65535.0f; }
static float rumore(V p) {
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz);
    float u = p.x - fx, v = p.y - fy, w = p.z - fz;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v), w = w * w * (3 - 2 * w);
    auto l = [](float a, float b, float t) { return a + (b - a) * t; };
    return l(l(l(caso(x, y, z), caso(x + 1, y, z), u), l(caso(x, y + 1, z), caso(x + 1, y + 1, z), u), v),
             l(l(caso(x, y, z + 1), caso(x + 1, y, z + 1), u), l(caso(x, y + 1, z + 1), caso(x + 1, y + 1, z + 1), u), v), w);
}
struct Posa {
    V dove{0.050f, -0.128f, 0.285f};
    float imb = -0.078f, becc = 0.058f, roll = 0.16f;
    float otturatore = 0;                                                           // 0 avanti, 1 tutto indietro
    V car{0, 0, 0};                                                                 // spostamento del caricatore
    bool ha_car = true, pieno = false;
    V mano{0, 0, 0};                                                                // spostamento della mano sinistra
    float mano_giro = 0;                                                            // 0 sul caricatore, 1 sulla manetta
    int tipo = 0;
    bool ha_mano = true;                                                            // la sinistra è in vista
    V destra{0, 0, 0};                                                              // la destra lascia l'impugnatura (otturatore del fucile)
    float leva = 0;                                                                 // manico dell'otturatore: 0 abbassato, 1 alzato
    float gira = 0;                                                                 // canne della rotante, in radianti
    V braccio{-0.150f, -0.190f, -0.170f};                                           // coltello e granata: dal polso al gomito, nello spazio di chi guarda
    float lastrina = -1;                                                            // cinque cartucce: da 1 sopra l'arma a 0 dentro; -1 non c'e'
    // le armi di arsenale054.cpp, e i pezzi montati su tutte
    int pezzo = 0;                                                                  // il modulo da mostrare, con i numeri di Modulo in armi.hpp
    float apri = 0, corda = 1;                                                      // canne basculanti; corda della balestra: 0 a riposo, 1 agganciata
    int gusci = 0;                                                                  // cartucce in culatta: 0 nessuna, 1 sparate, 2 nuove
    V guscio{0, 0, 0};
    bool dardo = true;
};
struct Modello {
#ifdef ARSENALE
    void speciale(V p, Ris& e) const;
    void pezzi(V p, Ris& e) const;
    void fogge(V p, Ris& e) const;                                                  // fogge061.hpp
#endif
    Posa s;
    M3 r;
    explicit Modello(Posa p) : s(p), r(giro(p.imb, p.becc, p.roll)) {}
    // Mano sinistra: palmo a sinistra, dita davanti, pollice verso chi guarda
    void mano(V q, Ris& r0, V a = {-0.0480f, -0.0990f, 0.2150f}, V b = {-0.190f, -0.262f, -0.050f}) const {
        if (s.mano_giro > 0) {                                                      // pugno che tira la manetta
            const float a = s.mano_giro * -0.22f, c = std::cos(a), sn = std::sin(a);
            const V o{-0.020f, -0.075f, 0.262f};
            V t = q - o;
            t = {t.x * c - t.y * sn, t.x * sn + t.y * c, t.z};
            q = o + t;
        }
        const float g = std::min(len(q - V{-0.03f, -0.08f, 0.25f}) - 0.10f, caps(q, a, b, 0.05f, 0.07f));
        if (g > 0.05f) { uni(r0, g, PELLE); return; }
        float d = scatola(q - V{-0.029f, -0.079f, 0.262f}, {0.0135f, 0.040f, 0.030f}, 0.012f);
        d = smin(d, caps(q, {-0.034f, -0.082f, 0.246f}, a + (a - b) * -0.17f, 0.0200f, 0.0215f), 0.022f);
        float p = caps(q, {-0.034f, -0.064f, 0.238f}, {-0.0275f, -0.040f, 0.221f}, 0.0125f, 0.0105f);
        p = smin(p, caps(q, {-0.0275f, -0.040f, 0.221f}, {-0.008f, -0.031f, 0.223f}, 0.0100f, 0.0085f), 0.006f);
        d = smin(d, p, 0.010f);
        for (int i = 0; i < 4; ++i) {
            const float y = -0.047f - 0.0205f * static_cast<float>(i), k = i == 3 ? 0.88f : 1.0f;
            float f = caps(q, {-0.030f, y, 0.284f}, {-0.004f, y - 0.001f, 0.304f}, 0.0108f * k, 0.0102f * k);
            f = std::min(f, caps(q, {-0.004f, y - 0.001f, 0.304f}, {0.0235f, y - 0.002f, 0.288f}, 0.0102f * k, 0.0096f * k));
            f = std::min(f, caps(q, {0.0235f, y - 0.002f, 0.288f}, {0.0235f, y - 0.001f, 0.262f}, 0.0096f * k, 0.0085f * k));
            d = smin(d, f, 0.004f);
        }
        uni(r0, d, PELLE);
        uni(r0, caps(q, {-0.0125f, -0.0292f, 0.2165f}, {-0.0085f, -0.0285f, 0.2175f}, 0.0046f, 0.0040f), PELLE);      // unghia
        const V u = norm(b - a);
        const float h = dot(q - a, u);
        const float pieghe = 0.0030f * std::sin(h * 92.0f + 9.0f * rumore(q * 26.0f)) + 0.0045f * (rumore(q * 38.0f) - 0.5f);
        uni(r0, std::max(caps(q, a, b, 0.0310f, 0.056f) + pieghe * cl(h * 30.0f, 0, 1), -h - 0.002f) * 0.8f, MANICA);
        uni(r0, std::max(std::abs(len(q - a - u * h) - 0.0325f) - 0.0034f, std::abs(h - 0.010f) - 0.011f), POLSINO);
    }
    void mitra(V p, Ris& e) const {
        const float fuori = scatola(p - V{0, -0.050f, 0.260f}, {0.046f, 0.095f, 0.280f}, 0.0f), fc = scatola(p - s.car - V{0, -0.130f, 0.262f}, {0.022f, 0.120f, 0.030f}, 0.0f);
        if (s.ha_car && fc > 0.02f) uni(e, fc, CANNA);
        if (fuori > 0.02f) uni(e, fuori, ACCIAIO); else {
        // castello: tubo con scanalature, tappo zigrinato, finestra della manetta
        const float a = std::atan2(p.x, p.y), rr = std::hypot(p.x, p.y);
        float t = cil(p, 0.012f, 0.235f, 0.0190f);
        if (p.z > 0.045f && p.z < 0.205f && rr > 0.015f) t += 0.0011f * cl(1.0f - std::abs(std::remainder(a - 0.26f, 0.5236f)) * 9.0f, 0, 1);
        t = std::max(t, -scatola(p - V{-0.019f, 0.0035f, 0.128f}, {0.008f, 0.0032f, 0.072f}, 0.001f));
        uni(e, t * 0.9f, ACCIAIO);
        uni(e, cil(p, 0.060f, 0.196f, 0.0140f), CANNA);
        const float zig = 0.0006f * cl(std::sin(a * 24.0f) * 2.0f, -1, 1);
        uni(e, cil(p, -0.006f, 0.014f, 0.0205f + zig, 0.002f) * 0.9f, ACCIAIO);
        uni(e, cil(p, -0.012f, -0.004f, 0.0125f, 0.003f), ACCIAIO);
        uni(e, cil(p, 0.034f, 0.039f, 0.0205f), ACCIAIO);
        // tacca di mira
        uni(e, scatola(p - V{0, 0.0215f, 0.196f}, {0.0085f, 0.0045f, 0.017f}, 0.001f), ACCIAIO);
        uni(e, std::max(scatola(p - V{0, 0.0300f, 0.186f}, {0.0085f, 0.0065f, 0.0016f}, 0.0006f), -scatola(p - V{0, 0.0365f, 0.186f}, {0.0024f, 0.0055f, 0.01f}, 0.0004f)), ACCIAIO);
        for (int k : {-1, 1}) uni(e, cilx(p - V{0, 0.0225f, 0.200f}, static_cast<float>(k) * 0.0085f - 0.0012f, static_cast<float>(k) * 0.0085f + 0.0012f, 0.0028f), CANNA);
        // manetta
        const float zm = 0.178f - 0.108f * s.otturatore;
        uni(e, caps(p, {-0.012f, 0.0035f, zm}, {-0.034f, 0.0055f, zm}, 0.0034f, 0.0034f), ACCIAIO);
        uni(e, caps(p, {-0.034f, 0.0055f, zm}, {-0.041f, 0.0065f, zm - 0.004f}, 0.0056f, 0.0050f), ACCIAIO);
        // bocchettone del caricatore
        uni(e, cil(p, 0.232f, 0.292f, 0.0222f, 0.002f), ACCIAIO);
        uni(e, cil(p, 0.238f, 0.243f, 0.0236f), ACCIAIO);
        uni(e, cil(p, 0.281f, 0.286f, 0.0236f), ACCIAIO);
        float b = scatola(p - V{0, -0.036f, 0.262f}, {0.0190f, 0.027f, 0.0275f}, 0.003f);
        b = std::max(b, -scatola(p - V{0, -0.050f, 0.262f}, {0.0142f, 0.040f, 0.0215f}, 0.001f));
        uni(e, b, ACCIAIO);
        uni(e, scatola(p - V{0, -0.059f, 0.262f}, {0.0205f, 0.0030f, 0.0290f}, 0.001f), ACCIAIO);
        uni(e, scatola(p - V{0.0f, -0.034f, 0.2325f}, {0.0070f, 0.0100f, 0.0030f}, 0.001f), CANNA);                  // sgancio
        // canna, ghiera, mirino protetto, barra di appoggio
        uni(e, cil(p, 0.29f, 0.318f, 0.0150f + 0.0007f * cl(std::cos(a * 6.0f) * 3.0f, -1, 1), 0.001f) * 0.9f, ACCIAIO);
        uni(e, cil(p, 0.318f, 0.330f, 0.0118f), ACCIAIO);
        uni(e, cil(p, 0.32f, 0.515f, 0.0088f - 0.010f * (p.z - 0.32f)), CANNA);
        uni(e, scatola(p - V{0, -0.0125f, 0.42f}, {0.0032f, 0.0038f, 0.085f}, 0.001f), CANNA);
        uni(e, cil(p, 0.468f, 0.496f, 0.0112f), ACCIAIO);
        uni(e, scatola(p - V{0, 0.0135f, 0.482f}, {0.0042f, 0.0050f, 0.0100f}, 0.001f), ACCIAIO);
        const V q = p - V{0, 0.0270f, 0.482f};
        uni(e, std::max(std::abs(std::hypot(q.x, q.y) - 0.0098f) - 0.0014f, std::abs(q.z) - 0.0085f), ACCIAIO);
        uni(e, scatola(p - V{0, 0.0225f, 0.482f}, {0.0011f, 0.0060f, 0.0030f}, 0.0003f), CANNA);
        uni(e, std::max(cil(p, 0.508f, 0.532f, 0.0108f), 0.0046f - rr), ACCIAIO);
        // guscio di bachelite, perni del calcio ripiegato, impugnatura
        uni(e, scatola(p - V{0, -0.0290f, 0.116f}, {0.0140f, 0.0130f, 0.112f}, 0.004f), BACHELITE);
        uni(e, scatola(p - V{0, -0.0290f, 0.116f}, {0.0150f, 0.0030f, 0.106f}, 0.001f), BACHELITE);
        for (int k : {-1, 1}) {
            const float x = static_cast<float>(k) * 0.0185f;
            uni(e, cilx(p - V{0, -0.0290f, 0.022f}, x - 0.004f, x + 0.004f, 0.0135f), ACCIAIO);
            uni(e, cilx(p - V{0, -0.0290f, 0.022f}, x - 0.0062f, x + 0.0062f, 0.0050f), CANNA);
            uni(e, caps(p, {x, -0.0310f, 0.030f}, {x, -0.0450f, 0.220f}, 0.0036f, 0.0036f), ACCIAIO);
        }
        uni(e, caps(p, {0, -0.045f, 0.050f}, {0, -0.130f, 0.008f}, 0.0170f, 0.0185f), BACHELITE);
        }
        // caricatore
        if (s.ha_car && fc <= 0.02f) {
            const V c = p - s.car;
            float m = scatola(c - V{0, -0.130f, 0.262f}, {0.0135f, 0.1060f, 0.0205f}, 0.002f);
            m = std::min(m, scatola(c - V{0, -0.150f, 0.262f}, {0.0146f, 0.0800f, 0.0100f}, 0.001f));
            uni(e, m, CANNA);
            uni(e, scatola(c - V{0, -0.238f, 0.262f}, {0.0160f, 0.0040f, 0.0230f}, 0.001f), ACCIAIO);
            if (s.pieno) uni(e, caps(c, {0.001f, -0.0205f, 0.250f}, {0.001f, -0.0200f, 0.274f}, 0.0050f, 0.0040f), OTTONE);
        }
    }
    // P38: carrello aperto sopra la canna, cane in vista, guance di bachelite rigate
    void pistola(V p, Ris& e) const {
        const float fuori = scatola(p - V{0, -0.045f, 0.095f}, {0.030f, 0.100f, 0.135f}, 0.0f);
        const V as{0, -0.045f, 0.050f}, bs{0, -0.130f, 0.008f}, asse = norm(bs - as);
        if (fuori > 0.02f) uni(e, fuori, ACCIAIO); else {
            const V c = p - V{0, 0, -0.034f * s.otturatore};                        // il carrello
            float t = scatola(c - V{0, -0.0040f, 0.062f}, {0.0132f, 0.0140f, 0.078f}, 0.0060f);
            t = std::max(t, -scatola(c - V{0, 0.0110f, 0.102f}, {0.0098f, 0.0130f, 0.030f}, 0.002f));
            t = std::max(t, -cil(c, 0.120f, 0.160f, 0.0100f));
            for (int k = 0; k < 6; ++k) for (int l : {-1, 1}) t = std::max(t, -scatola(c - V{static_cast<float>(l) * 0.0142f, -0.004f, -0.0085f + 0.0050f * static_cast<float>(k)}, {0.0014f, 0.0115f, 0.0011f}, 0.0004f));
            t = std::max(t, -(len(c - V{0, -0.015f, -0.026f}) - 0.0150f));          // incavo per il cane
            uni(e, t * 0.85f, ACCIAIO);
            uni(e, scatola(c - V{0, 0.0128f, 0.004f}, {0.0085f, 0.0042f, 0.0060f}, 0.001f), ACCIAIO);
            e.d = std::max(e.d, -scatola(c - V{0, 0.0165f, 0.004f}, {0.0022f, 0.0036f, 0.012f}, 0.0004f));                  // tacca
            uni(e, cil(p, 0.030f, 0.214f, 0.0079f), CANNA);                         // canna, volata, mirino
            uni(e, cil(p, 0.146f, 0.158f, 0.0098f, 0.002f), ACCIAIO);
            uni(e, std::max(cil(p, 0.206f, 0.217f, 0.0092f, 0.001f), 0.0045f - std::hypot(p.x, p.y)), ACCIAIO);
            uni(e, std::max(scatola(p - V{0, 0.0120f, 0.203f}, {0.0018f, 0.0060f, 0.0070f}, 0.0006f), (p.y - 0.018f) + (p.z - 0.203f) * 0.5f), CANNA);
            uni(e, scatola(p - V{0, -0.0255f, 0.068f}, {0.0118f, 0.0100f, 0.084f}, 0.003f), CANNA);                          // fusto
            const float ch = -0.60f * s.otturatore, cc = std::cos(ch), sc = std::sin(ch);                                    // cane
            V q = p - V{0, -0.012f, -0.012f};
            q = {q.x, q.y * cc - q.z * sc, q.y * sc + q.z * cc};
            uni(e, scatola(q - V{0, 0.0110f, -0.003f}, {0.0042f, 0.0110f, 0.0040f}, 0.0015f), CANNA);
            uni(e, cilx(q - V{0, 0.0215f, -0.006f}, -0.0050f, 0.0050f, 0.0062f), ACCIAIO);
            uni(e, cilx(p - V{-0.0150f, -0.0040f, 0.002f}, -0.0030f, 0.0030f, 0.0050f), ACCIAIO);                            // sicura
            uni(e, caps(p, {-0.0168f, -0.004f, 0.002f}, {-0.0172f, -0.0095f, 0.014f}, 0.0030f, 0.0024f), ACCIAIO);
            uni(e, std::max(std::abs(std::hypot(p.y + 0.0460f, p.z - 0.078f) - 0.0165f) - 0.0022f, std::abs(p.x) - 0.0042f), CANNA);
            uni(e, caps(p, {0, -0.036f, 0.080f}, {0, -0.055f, 0.074f}, 0.0030f, 0.0026f), ACCIAIO);
            float g = caps(p, as, bs, 0.0165f, 0.0180f);
            g = std::max(g, std::abs(p.x) - 0.0150f);
            const float l = dot(p - as, asse);
            if (std::abs(p.x) > 0.008f && l > 0.012f && l < 0.080f) g += 0.0008f * cl(std::sin(l * 900.0f) * 2.0f, -1, 1);
            uni(e, g * 0.9f, BACHELITE);
            uni(e, cilx(p - V{0, -0.086f, 0.030f}, -0.0162f, 0.0162f, 0.0034f), ACCIAIO);
        }
        if (s.ha_car) {                                                             // caricatore lungo l'asse dell'impugnatura
            const V c = p - s.car;
            const V m = as + asse * dot(c - as, asse);
            const float l = dot(c - as, asse), lx = std::abs(c.x) - 0.0072f, r = len(c - m), z = std::sqrt(std::max(0.0f, r * r - c.x * c.x)) - 0.0115f;
            uni(e, std::max(std::max(lx, z), std::abs(l - 0.052f) - 0.0480f) * 0.9f, CANNA);
            uni(e, std::max(std::max(std::abs(c.x) - 0.0125f, z - 0.0045f), std::abs(l - 0.1015f) - 0.0030f) * 0.9f, ACCIAIO);
            if (s.pieno) uni(e, caps(c, as + asse * 0.0010f + V{0, 0, -0.008f}, as + asse * 0.0010f + V{0, 0, 0.012f}, 0.0046f, 0.0036f), OTTONE);
        }
    }
    // K98: cassa di noce, otturatore girevole con il manico piegato, alzo a quadrante, fascette
    void fucile(V p, Ris& e) const {
        const float fuori = scatola(p - V{0.004f, -0.035f, 0.270f}, {0.050f, 0.075f, 0.460f}, 0.0f);
        if (fuori > 0.02f) { uni(e, fuori, LEGNO); return; }
        float w = caps(p, {0, -0.0190f, 0.120f}, {0, -0.0150f, 0.560f}, 0.0205f, 0.0155f);                                    // cassa e astina
        w = smin(w, scatola(p - V{0, -0.0280f, 0.115f}, {0.0195f, 0.0170f, 0.100f}, 0.008f), 0.012f);
        w = smin(w, caps(p, {0, -0.0400f, 0.050f}, {0, -0.1250f, -0.045f}, 0.0205f, 0.0235f), 0.020f);
        for (int k : {-1, 1}) w = std::max(w, -caps(p, {static_cast<float>(k) * 0.0215f, -0.019f, 0.27f}, {static_cast<float>(k) * 0.0200f, -0.017f, 0.36f}, 0.0040f, 0.0040f));       // scanalature per le dita
        w = std::max(w, -scatola(p - V{0, 0.010f, 0.110f}, {0.0135f, 0.022f, 0.075f}, 0.002f));
        uni(e, w * 0.9f, LEGNO);
        uni(e, std::max(cil(p, 0.268f, 0.392f, 0.0148f, 0.003f), -p.y - 0.002f), LEGNO);                                      // copricanna
        float t = cil(p, 0.020f, 0.205f, 0.0158f, 0.002f);                          // castello, aperto sopra
        t = std::max(t, -scatola(p - V{0.003f, 0.012f, 0.118f}, {0.0115f, 0.0130f, 0.046f}, 0.002f));
        uni(e, t, ACCIAIO);
        uni(e, cil(p, 0.196f, 0.208f, 0.0172f, 0.002f), ACCIAIO);
        uni(e, cil(p, 0.200f, 0.660f, 0.0100f - 0.005f * (p.z - 0.2f)), CANNA);
        // alzo a quadrante
        uni(e, cil(p, 0.212f, 0.262f, 0.0142f, 0.001f), CANNA);
        uni(e, scatola(p - V{0, 0.0165f, 0.236f}, {0.0066f, 0.0036f, 0.026f}, 0.001f), ACCIAIO);
        uni(e, std::max(scatola(p - V{0, 0.0232f, 0.215f}, {0.0074f, 0.0050f, 0.0018f}, 0.0006f), -scatola(p - V{0, 0.0290f, 0.215f}, {0.0020f, 0.0050f, 0.01f}, 0.0004f)), ACCIAIO);
        for (int k : {-1, 1}) uni(e, cilx(p - V{static_cast<float>(k) * 0.0078f, 0.0165f, 0.226f}, -0.0024f, 0.0024f, 0.0036f), CANNA);
        // fascette e mirino protetto
        for (float z : {0.400f, 0.520f}) { const V q{p.x, p.y + 0.0100f * cl((0.60f - z) * 5.0f, 0, 1), p.z}; uni(e, std::max(scatola(q - V{0, -0.004f, z}, {0.0190f, 0.0215f, 0.0065f}, 0.012f), -9.0f), ACCIAIO); }
        uni(e, scatola(p - V{0, 0.0100f, 0.640f}, {0.0040f, 0.0040f, 0.0100f}, 0.001f), ACCIAIO);
        const V m = p - V{0, 0.0210f, 0.640f};
        uni(e, std::max(std::abs(std::hypot(m.x, m.y) - 0.0092f) - 0.0013f, std::abs(m.z) - 0.0100f), ACCIAIO);
        uni(e, scatola(p - V{0, 0.0180f, 0.640f}, {0.0012f, 0.0058f, 0.0030f}, 0.0003f), CANNA);
        uni(e, std::max(cil(p, 0.648f, 0.664f, 0.0098f, 0.001f), 0.0042f - std::hypot(p.x, p.y)), ACCIAIO);
        // otturatore: corpo, bandiera della sicura, manico
        const V c = p - V{0, 0, -0.088f * s.otturatore};
        uni(e, cil(c, 0.010f, 0.172f, 0.0098f, 0.001f), ACCIAIO);
        uni(e, cil(c, -0.022f, 0.016f, 0.0118f, 0.004f), ACCIAIO);
        uni(e, cil(c, -0.034f, -0.018f, 0.0078f, 0.002f), CANNA);
        uni(e, scatola(c - V{0, 0.0150f, -0.004f}, {0.0062f, 0.0050f, 0.0022f}, 0.001f), CANNA);
        const float a = -0.48f + 1.15f * s.leva;
        const V r1{0.0110f * std::cos(a), 0.0110f * std::sin(a), 0.040f}, r2{0.0360f * std::cos(a), 0.0360f * std::sin(a), 0.032f}, r3{0.0470f * std::cos(a), 0.0470f * std::sin(a) - 0.004f, 0.028f};
        uni(e, caps(c, r1, r2, 0.0052f, 0.0042f), ACCIAIO);
        uni(e, len(c - r3) - 0.0092f, ACCIAIO);
        // guardia del grilletto e piastra del serbatoio
        uni(e, scatola(p - V{0, -0.0480f, 0.130f}, {0.0110f, 0.0050f, 0.045f}, 0.002f), CANNA);
        uni(e, std::max(std::abs(std::hypot(p.y + 0.0540f, p.z - 0.066f) - 0.0170f) - 0.0022f, std::abs(p.x) - 0.0042f), CANNA);
        if (s.lastrina >= 0) {                                                      // la lastrina con cinque colpi scende dall'alto
            const float y0 = 0.006f + 0.060f * s.lastrina;
            uni(e, scatola(p - V{0, y0 + 0.022f, 0.078f}, {0.0052f, 0.0300f, 0.0022f}, 0.001f), ACCIAIO);
            for (int k = 0; k < 5; ++k) { const float y = y0 + 0.0105f * static_cast<float>(k); uni(e, caps(p, {0, y, 0.080f}, {0, y, 0.122f}, 0.0050f, 0.0046f), OTTONE), uni(e, caps(p, {0, y, 0.126f}, {0, y, 0.146f}, 0.0036f, 0.0016f), CANNA); }
        }
    }
    // Rotante: sei canne turchesi come nel 1992, testa nera, cassa dei colpi a destra
    void rotante(V p, Ris& e) const {
        const float fuori = scatola(p - V{0.004f, -0.030f, 0.270f}, {0.118f, 0.120f, 0.330f}, 0.0f);
        if (fuori > 0.02f) { uni(e, fuori, TURCHESE); return; }
        const float r = std::hypot(p.x, p.y), a = std::atan2(p.x, p.y) + s.gira, k = std::remainder(a, 1.0471976f), svasa = 0.0345f - 0.024f * (p.z - 0.13f);
        const V q{r * std::sin(k), r * std::cos(k) - svasa, p.z};                   // le canne si stringono verso la volata, come nella figura del 1992
        uni(e, std::max(cil(q, 0.110f, 0.585f, 0.0122f - 0.006f * (p.z - 0.13f), 0.001f), 0.0042f - std::max(0.0f, 0.57f - p.z) - std::hypot(q.x, q.y)) * 0.9f, TURCHESE);
        uni(e, cil(p, 0.180f, 0.560f, 0.0120f), CANNA);
        for (float z : {0.205f, 0.360f, 0.555f}) uni(e, std::max(cil(p, z - 0.0070f, z + 0.0070f, svasa + 0.0135f, 0.002f) + 0.0016f * cl(std::cos(a * 6.0f) * -2.0f, 0, 1), -9.0f) * 0.9f, z > 0.5f ? CANNA : ACCIAIO);
        // corpo: tamburo con nervature, motore dietro, maniglia sopra
        float t = cil(p, 0.040f, 0.140f, 0.0490f, 0.006f);
        if (p.z > 0.062f && p.z < 0.122f) t += 0.0016f * cl(std::sin(p.z * 330.0f) * 2.0f, -1, 1);
        uni(e, t * 0.85f, ACCIAIO);
        uni(e, cil(p, 0.132f, 0.148f, 0.0530f, 0.003f), CANNA);
        uni(e, cil(p, -0.020f, 0.048f, 0.0330f, 0.008f), CANNA);
        for (int i = 0; i < 6; ++i) { const float b = 0.5236f + 1.0471976f * static_cast<float>(i); uni(e, cil(p - V{std::sin(b) * 0.0430f, std::cos(b) * 0.0430f, 0}, 0.034f, 0.042f, 0.0040f, 0.001f), ACCIAIO); }
        uni(e, scatola(p - V{0, 0.0510f, 0.096f}, {0.0055f, 0.0045f, 0.050f}, 0.001f), CANNA);                                 // costa superiore con la tacca
        uni(e, std::max(scatola(p - V{0, 0.0595f, 0.062f}, {0.0085f, 0.0060f, 0.0020f}, 0.0006f), -scatola(p - V{0, 0.0650f, 0.062f}, {0.0024f, 0.0060f, 0.01f}, 0.0004f)), ACCIAIO);
        // impugnatura laterale per la sinistra
        uni(e, caps(p, {-0.040f, -0.010f, 0.110f}, {-0.088f, -0.012f, 0.110f}, 0.0085f, 0.0075f), CANNA);
        uni(e, caps(p, {-0.088f, -0.008f, 0.110f}, {-0.088f, -0.120f, 0.110f}, 0.0135f, 0.0145f), BACHELITE);
        uni(e, cilx({p.y + 0.004f, p.x + 0.088f, p.z - 0.110f}, -0.004f, 0.004f, 0.0170f), ACCIAIO);
        uni(e, caps(p, {0, -0.030f, 0.040f}, {0, -0.130f, 0.008f}, 0.0170f, 0.0185f), BACHELITE);
        // cassa dei colpi e nastro
        if (s.ha_car) {
            const V c = p - s.car - V{0.084f, -0.034f, 0.110f};
            uni(e, scatola(c, {0.0270f, 0.0360f, 0.0520f}, 0.004f), ACCIAIO);
            uni(e, scatola(c - V{0, 0.0300f, 0}, {0.0285f, 0.0050f, 0.0535f}, 0.002f), CANNA);
            uni(e, scatola(c - V{0, -0.004f, -0.0520f}, {0.0060f, 0.0130f, 0.0030f}, 0.001f), CANNA);
            for (int i = 0; i < 5; ++i) { const float u = static_cast<float>(i) / 4.0f; const V b{-0.004f - 0.020f * u, 0.040f + 0.030f * std::sin(u * 2.2f), 0}; uni(e, caps(c, b + V{0, 0, -0.016f}, b + V{0, 0, 0.018f}, 0.0056f, 0.0040f), OTTONE); }
        }
    }
    void destra(V p, Ris& e) const {
        // destra: pugno sull'impugnatura e avambraccio
        const float gd = std::min(len(p - V{0.012f, -0.088f, 0.02f}) - 0.082f, caps(p, {0.047f, -0.113f, -0.042f}, {0.130f, -0.230f, -0.200f}, 0.042f, 0.056f));
        if (gd > 0.02f) uni(e, gd, PELLE); else {
            float d = 1.0f;
            for (int i = 0; i < 4; ++i) {
                const float y = -0.058f - 0.0195f * static_cast<float>(i), z = 0.044f - 0.0080f * static_cast<float>(i);
                float f = caps(p, {0.027f, y, z - 0.012f}, {0.017f, y, z + 0.026f}, 0.0110f, 0.0102f);
                f = std::min(f, caps(p, {0.017f, y, z + 0.026f}, {-0.017f, y, z + 0.022f}, 0.0102f, 0.0094f));
                d = std::min(d, f);
            }
            d = smin(d, scatola(p - V{0.024f, -0.082f, 0.004f}, {0.0150f, 0.036f, 0.026f}, 0.013f), 0.010f);
            d = smin(d, caps(p, {0.022f, -0.058f, -0.010f}, {-0.012f, -0.052f, 0.020f}, 0.0130f, 0.0105f), 0.010f);
            d = smin(d, caps(p, {0.030f, -0.088f, -0.010f}, {0.052f, -0.120f, -0.050f}, 0.0235f, 0.0260f), 0.018f);
            uni(e, d, PELLE);
            const V a1{0.047f, -0.113f, -0.042f}, b1{0.130f, -0.230f, -0.200f}, u = norm(b1 - a1);
            const float h = dot(p - a1, u);
            uni(e, std::max(caps(p, a1, b1, 0.034f, 0.046f) + 0.0030f * std::sin(h * 92.0f + 8.0f * rumore(p * 26.0f)) * cl(h * 30.0f, 0, 1), -h) * 0.8f, MANICA);
        }
    }
    // Coltello da trincea: lama verso l'alto del pugno, filo dalla parte delle dita. Le misure sono in metri, l'asse e' quello del pugno.
    void coltello(V p, Ris& e) const {
        const V c = p - V{-0.002f, 0, 0.262f};
        const float fuori = scatola(c - V{0, 0.010f, 0}, {0.020f, 0.170f, 0.034f}, 0.0f);
        if (fuori > 0.02f) { uni(e, fuori, LAMA); return; }
        float m = caps(c, {0, -0.128f, -0.001f}, {0, -0.036f, 0}, 0.0150f, 0.0135f);
        m = std::max(m, std::abs(c.x) - 0.0105f), m += 0.0009f * cl(std::cos(c.y * 420.0f) * 2.0f, 0, 1);
        uni(e, m * 0.9f, LEGNO);
        for (float y : {-0.118f, -0.046f}) uni(e, cilx(c - V{0, y, 0}, -0.0118f, 0.0118f, 0.0032f), OTTONE);
        uni(e, scatola(c - V{0, -0.1375f, 0}, {0.0110f, 0.0030f, 0.0150f}, 0.002f), ACCIAIO);
        uni(e, caps(c, {0, -0.0290f, -0.021f}, {0, -0.0290f, 0.021f}, 0.0046f, 0.0046f), ACCIAIO), uni(e, len(c - V{0, -0.0275f, 0.0245f}) - 0.0058f, ACCIAIO);
        // lama: dorso dritto, punta tagliata, sguscio lungo il fianco
        const float t = cl((c.y + 0.025f) / 0.180f, 0, 1), dorso = -0.0125f + 0.0150f * cl((t - 0.72f) / 0.28f, 0, 1), filo = 0.0125f - 0.0100f * cl((t - 0.60f) / 0.40f, 0, 1) * cl((t - 0.60f) / 0.40f, 0, 1);
        const float z = cl((c.z - dorso) / std::max(0.001f, filo - dorso), 0, 1), spesso = 0.0026f * (z < 0.55f ? 1.0f : (1.0f - z) / 0.45f) + 0.0002f;
        float l = std::max(std::max(dorso - c.z, c.z - filo), std::max(-0.026f - c.y, c.y - 0.155f));
        l = std::max(l, std::abs(c.x) - spesso);
        l = std::max(l, -caps(c, {0.0030f, -0.010f, -0.0045f}, {0.0030f, 0.080f, -0.0045f}, 0.0016f, 0.0014f)), l = std::max(l, -caps(c, {-0.0030f, -0.010f, -0.0045f}, {-0.0030f, 0.080f, -0.0045f}, 0.0016f, 0.0014f));
        uni(e, l * 0.7f, LAMA);
    }
    // Granata a manico impugnata per il legno, testa in alto
    void granata(V p, Ris& e) const {
        const V c = p - V{-0.002f, 0, 0.262f}, q{c.x, c.z, c.y};                    // z lungo il manico
        const float fuori = cil(q, -0.170f, 0.150f, 0.045f);
        if (fuori > 0.02f) { uni(e, fuori, FELDGRAU); return; }
        uni(e, cil(q, 0.050f, 0.128f, 0.0350f, 0.004f), FELDGRAU);
        for (float z : {0.052f, 0.126f}) uni(e, cil(q, z - 0.0028f, z + 0.0028f, 0.0362f, 0.001f), FELDGRAU);
        uni(e, cil(q, 0.036f, 0.052f, 0.0180f, 0.003f), ACCIAIO);
        uni(e, caps(c, {0, -0.150f, 0}, {0, 0.038f, 0}, 0.0118f, 0.0128f), LEGNO);
        uni(e, cil(q, -0.166f, -0.142f, 0.0165f + 0.0008f * cl(std::sin(std::atan2(q.x, q.y) * 14.0f) * 2.0f, -1, 1), 0.002f) * 0.9f, ACCIAIO);
        uni(e, scatola({std::hypot(q.x, q.y) - 0.0352f, q.z - 0.092f, std::atan2(q.x, -q.y) * 0.035f}, {0.0006f, 0.0200f, 0.0080f}, 0.0002f) * 0.8f, POLSINO);      // la scritta della consegna, ridotta a una fascia
    }
    Ris campo(V o) const {
        const V p = per(r, o - s.dove);                                             // z lungo la canna, da dietro in avanti
        Ris e{1.0f, NIENTE};
        if (s.tipo == 4 || s.tipo == 5) {                                           // il pugno sinistro, e l'avambraccio che torna sempre verso chi guarda
            if (s.tipo == 4) coltello(p, e); else if (s.ha_car) granata(p, e);
            const V polso{-0.050f, -0.098f, 0.222f};
            mano(p, e, polso, polso + per(r, s.braccio));
            return e;
        }
        switch (s.tipo) {
            case 1: pistola(p, e); break;
            case 2: fucile(p, e); break;
            case 3: rotante(p, e); break;
#ifdef ARSENALE
            case 6: case 7: case 8: case 9: speciale(p, e); break;
#endif
            default: mitra(p, e); break;
        }
#ifdef ARSENALE
        if (s.pezzo) pezzi(p, e);
#endif
        const V q = p - s.mano;
        if (s.tipo == 2 || ((s.tipo == 6 || s.tipo == 7) && s.mano_giro == 0)) { if (s.ha_mano) mano({q.x, q.z - 0.404f, 0.231f - q.y}, e, {-0.044f, -0.112f, 0.276f}, {-0.170f, -0.360f, 0.470f}); }     // palmo sotto l'astina, dita che risalgono
        else if (s.ha_mano) mano(q, e);
        destra(p - s.destra, e);
        return e;
    }
};
static int L = 900, A = 340, X0 = 60, Y0 = 230;                           // riquadro dello schermo 960 x 540; coltello e granata ne usano uno piu' alto
constexpr float FUOCO = 700.0f;
static int SU = 2;
static void quadro(const Posa& posa, std::vector<std::uint8_t>& out, std::atomic<int>& riga, const std::vector<std::uint8_t>* dove = nullptr) {      // `dove`: solo quei punti, gli altri restano 255
    const Modello m(posa);
    const V luce = norm({-0.55f, 0.80f, -0.32f}), contro = norm({0.85f, 0.30f, 0.45f});
    for (int y; (y = riga.fetch_add(1)) < A;) for (int x = 0; x < L; ++x) {
        if (dove && !(*dove)[static_cast<std::size_t>(y * L + x)]) { out[static_cast<std::size_t>(y * L + x) * 2] = 255; continue; }
        std::array<float, MATERIALI> peso{}, tono{};
        for (int sy = 0; sy < SU; ++sy) for (int sx = 0; sx < SU; ++sx) {
            const V d = norm({(static_cast<float>(X0 + x) + (static_cast<float>(sx) + 0.5f) / static_cast<float>(SU) - 480.0f) / FUOCO, -(static_cast<float>(Y0 + y) + (static_cast<float>(sy) + 0.5f) / static_cast<float>(SU) - 270.0f) / FUOCO, 1.0f});
            float t = 0.10f;
            Ris c{1, NIENTE};
            for (int k = 0; k < 160 && t < 1.05f; ++k) { c = m.campo(d * t); if (c.d < 0.00012f) break; t += c.d * 0.92f; }
            if (c.d > 0.0010f || t >= 1.05f) { peso[0] += 1; continue; }
            const V p = d * t;
            const float h = 0.0004f;
            const V n = norm({m.campo(p + V{h, 0, 0}).d - m.campo(p - V{h, 0, 0}).d, m.campo(p + V{0, h, 0}).d - m.campo(p - V{0, h, 0}).d, m.campo(p + V{0, 0, h}).d - m.campo(p - V{0, 0, h}).d});
            float buio = 0;                                                         // incavi
            for (int k = 1; k <= 4; ++k) { const float q = 0.0045f * static_cast<float>(k * k) * 0.7f; buio += std::max(0.0f, q - m.campo(p + n * q).d) / q * (0.42f / static_cast<float>(k)); }
            float ombra = 1;
            for (float q = 0.006f; q < 0.16f;) { const float e = m.campo(p + n * 0.0015f + luce * q).d; ombra = std::min(ombra, 9.0f * e / q); if (ombra < 0.02f) break; q += std::max(0.004f, e); }
            ombra = cl(ombra, 0, 1);
            const float spigolo = cl((m.campo(p - n * 0.0022f).d + 0.0022f) / 0.0022f, 0, 1);       // vicino a uno spigolo il pieno è sottile
            const float ld = std::max(0.0f, dot(n, luce)), lc = std::max(0.0f, dot(n, contro)), cielo = 0.5f + 0.5f * n.y;
            const V met = norm(luce - d);
            const float lucido = std::max(0.0f, dot(n, met));
            const V g = per(m.r, p - posa.dove);
            // riflessi netti: una lampada lunga da sinistra e una finestra fredda da destra, come sul metallo brunito vero
            const V gn = per(m.r, n);
            const float giro_n = std::atan2(gn.x, gn.y), piano = std::sqrt(std::max(0.0f, 1.0f - gn.z * gn.z));
            auto banda = [&](float dove, float largo) { return cl((largo - std::abs(giro_n - dove)) / (largo * 0.45f), 0, 1) * piano; };
            const float specchio = 0.34f * banda(-0.62f, 0.15f) * (0.35f + 0.65f * ombra) + 0.17f * banda(0.72f, 0.10f) - 0.13f * banda(0.18f, 0.34f);
            float v = 0;
            switch (c.m) {
                case ACCIAIO: v = 0.07f + 0.30f * ld * ombra + 0.11f * cielo + 0.17f * lc + specchio + 0.30f * std::pow(lucido, 26.0f) * ombra + 0.30f * spigolo + 0.05f * (rumore({g.x * 150, g.y * 150, g.z * 40}) - 0.5f) + (rumore(g * 210.0f) > 0.80f ? 0.10f * spigolo + 0.03f : 0); break;
                case CANNA: v = 0.05f + 0.25f * ld * ombra + 0.09f * cielo + 0.15f * lc + 0.9f * specchio + 0.38f * std::pow(lucido, 34.0f) * ombra + 0.20f * spigolo; break;
                case BACHELITE: v = 0.14f + 0.44f * ld * ombra + 0.12f * cielo + 0.12f * lc + 0.40f * std::pow(lucido, 40.0f) * ombra + 0.10f * spigolo + 0.12f * (rumore({g.x * 90, g.y * 90, g.z * 26}) - 0.5f); break;
                case PELLE: v = 0.20f + 0.50f * ld * (0.25f + 0.75f * ombra) + 0.18f * cielo + 0.10f * lc + 0.07f * std::pow(lucido, 14.0f) + 0.05f * (rumore(g * 95.0f) - 0.5f); break;
                case MANICA: v = 0.13f + 0.50f * ld * (0.2f + 0.8f * ombra) + 0.16f * cielo + 0.10f * lc + 0.07f * (rumore(g * 60.0f) - 0.5f); break;
                case POLSINO: v = 0.10f + 0.46f * ld * (0.2f + 0.8f * ombra) + 0.15f * cielo + 0.10f * lc + 0.10f * spigolo; break;
                case OTTONE: v = 0.30f + 0.45f * ld + 0.5f * std::pow(lucido, 20.0f); break;
                case LEGNO: { const V w = posa.tipo < 4 ? g : V{g.x, g.z, g.y}; const float f = rumore({w.x * 130, w.y * 130, w.z * 9}) + 0.5f * rumore({w.x * 300, w.y * 300, w.z * 20}), vena = std::abs(std::sin(f * 8.0f)); v = 0.13f + 0.44f * ld * (0.15f + 0.85f * ombra) + 0.14f * cielo + 0.11f * lc + 0.26f * std::pow(lucido, 30.0f) * ombra + 0.10f * spigolo + 0.09f * (vena - 0.6f) - (vena < 0.12f ? 0.07f : 0.0f); break; }
                case TURCHESE: v = 0.10f + 0.34f * ld * ombra + 0.12f * cielo + 0.15f * lc + 1.1f * specchio + 0.45f * std::pow(lucido, 26.0f) * ombra + 0.20f * spigolo; break;
                case FELDGRAU: v = 0.20f + 0.42f * ld * ombra + 0.20f * cielo + 0.16f * lc + 0.6f * specchio + 0.28f * std::pow(lucido, 24.0f) * ombra + 0.18f * spigolo + 0.05f * (rumore(g * 160.0f) - 0.5f); if (spigolo > 0.55f && rumore(g * 170.0f) > 0.66f) v += 0.18f; break;
                case LAMA: v = 0.16f + 0.34f * std::abs(dot(n, luce)) + 0.16f * cielo + 0.18f * lc + 0.75f * std::pow(lucido, 9.0f) + 0.14f * spigolo + 0.05f * (rumore({g.x * 60, g.y * 26, g.z * 340}) - 0.5f); break;
                case ROSSO: v = 0.16f + 0.44f * ld * ombra + 0.16f * cielo + 0.12f * lc + 0.30f * std::pow(lucido, 22.0f) * ombra + 0.12f * spigolo; break;
                case CORDA: v = 0.26f + 0.42f * ld * ombra + 0.18f * cielo + 0.12f * lc + 0.10f * std::sin((g.x + g.z * 0.6f) * 1500.0f); break;
                case AVORIO: v = 0.42f + 0.40f * ld * ombra + 0.16f * cielo; break;
                case NIENTE: case MATERIALI: break;
            }
            v *= 1.0f - cl(buio, 0, 0.78f);
            peso[c.m] += 1, tono[c.m] += cl(v, 0, 1);
        }
        int k = 0;
        for (int i = 1; i < MATERIALI; ++i) if (peso[static_cast<std::size_t>(i)] > peso[static_cast<std::size_t>(k)]) k = i;
        if (peso[0] * 2 > static_cast<float>(SU * SU)) k = 0;
        const std::size_t q = static_cast<std::size_t>(y * L + x) * 2, ki = static_cast<std::size_t>(k);
        out[q] = static_cast<std::uint8_t>(k), out[q + 1] = k ? static_cast<std::uint8_t>(tono[ki] / peso[ki] * 255.0f) : 0;
    }
}
// Un gesto della sinistra: dove sta il pugno sullo schermo, a che distanza, e come e' girato
struct Tappa { float t, x, y, z, i, b, r; };
static std::vector<Posa> gesto(int tipo, const std::vector<Tappa>& g, int quadri, float lascia, V braccio) {
    std::vector<Posa> pose;
    for (int n = 0; n < quadri; ++n) {
        const float t = (static_cast<float>(n) + 0.5f) / static_cast<float>(quadri);
        std::size_t k = 0; while (t > g[k + 1].t) ++k;
        const Tappa &a = g[k], &b = g[k + 1]; const float u = liscio(a.t, b.t, t);
        auto l = [&](float x, float y) { return x + (y - x) * u; };
        Posa p; p.tipo = tipo, p.imb = l(a.i, b.i), p.becc = l(a.b, b.b), p.roll = l(a.r, b.r), p.ha_car = t < lascia, p.braccio = braccio;
        const M3 m = giro(p.imb, p.becc, p.roll); const V c{-0.010f, -0.080f, 0.262f}; const float z = l(a.z, b.z);       // il centro del pugno
        p.dove = V{(l(a.x, b.x) - 480) * z / 700.0f, (270 - l(a.y, b.y)) * z / 700.0f, z} - (m.a * c.x + m.b * c.y + m.c * c.z);
        pose.push_back(p);
    }
    return pose;
}
static std::vector<Posa> pose_di(int tipo) {
    std::vector<Posa> pose;
    if (tipo == 0) {
        pose.push_back({});
        for (float k : {1.0f, 0.45f}) { Posa p; p.dove.z -= 0.016f * k, p.dove.y += 0.003f * k, p.becc += 0.022f * k, p.otturatore = k; pose.push_back(p); }
        for (int i = 0; i < 24; ++i) {                                              // ricarica: via il vuoto, dentro il pieno, manetta indietro e avanti
            const float t = (static_cast<float>(i) + 0.5f) / 24.0f;
            Posa p;
            const float su = liscio(0, 0.13f, t) - liscio(0.88f, 1.0f, t), urto = std::max(0.0f, 1.0f - std::abs(t - 0.655f) / 0.04f);
            const float giu = liscio(0.11f, 0.33f, t) - liscio(0.35f, 0.62f, t), tira = liscio(0.70f, 0.77f, t) - liscio(0.90f, 0.985f, t);
            const float dietro = liscio(0.77f, 0.84f, t) - liscio(0.85f, 0.88f, t);
            p.dove = p.dove + V{0.034f * su, 0.034f * su + 0.007f * urto, 0.020f * su};
            p.roll -= 0.80f * su, p.becc += 0.10f * su + 0.02f * urto, p.imb -= 0.04f * su;
            p.car = {0.02f * giu, -0.38f * giu, -0.07f * giu}, p.pieno = t > 0.36f, p.ha_car = giu < 0.985f;
            p.mano = p.car + V{(-0.034f - 0.05f * tira * (1 - tira)) * tira, 0.056f * tira, (-0.086f - 0.108f * dietro) * tira};
            p.mano_giro = tira, p.otturatore = dietro;
            pose.push_back(p);
        }
    } else if (tipo == 1) {
        Posa f;
        f.tipo = 1, f.dove = {0.042f, -0.078f, 0.345f}, f.imb = -0.075f, f.becc = 0.085f, f.roll = 0.07f, f.ha_mano = false;
        pose.push_back(f);
        for (float k : {1.0f, 0.5f}) { Posa p = f; p.dove.z -= 0.014f * k, p.dove.y += 0.008f * k, p.becc += 0.110f * k, p.otturatore = k; pose.push_back(p); }
        for (int i = 0; i < 18; ++i) {                                              // via il vuoto, dentro il pieno, il carrello scatta avanti
            const float t = (static_cast<float>(i) + 0.5f) / 18.0f;
            Posa p = f;
            const float su = liscio(0, 0.15f, t) - liscio(0.86f, 1.0f, t), urto = std::max(0.0f, 1.0f - std::abs(t - 0.66f) / 0.06f), giu = liscio(0.14f, 0.34f, t) - liscio(0.38f, 0.64f, t);
            p.dove = p.dove + V{-0.008f * su, 0.040f * su + 0.008f * urto, 0.020f * su}, p.roll -= 0.62f * su, p.becc += 0.20f * su + 0.03f * urto, p.imb -= 0.10f * su;
            p.car = {-0.01f * giu, -0.26f * giu, -0.11f * giu}, p.ha_car = giu < 0.98f, p.pieno = t > 0.36f;
            const float via = liscio(0.70f, 0.86f, t);                              // la sinistra arriva dal basso e se ne va
            p.ha_mano = t > 0.16f && t < 0.86f, p.mano = p.car + V{0.004f - 0.12f * via, -0.080f - 0.16f * via, -0.262f - 0.02f * via};
            p.otturatore = t < 0.78f ? 1.0f : 1.0f - liscio(0.78f, 0.82f, t);
            pose.push_back(p);
        }
    } else if (tipo == 2) {
        Posa f;
        f.tipo = 2, f.dove = {0.058f, -0.104f, 0.290f}, f.imb = -0.082f, f.becc = 0.052f, f.roll = 0.09f;
        pose.push_back(f);
        for (float k : {1.0f, 0.5f}) { Posa p = f; p.dove.z -= 0.030f * k, p.dove.y += 0.010f * k, p.becc += 0.060f * k; pose.push_back(p); }
        const V manico{0.026f, 0.066f, 0.004f};
        for (int i = 0; i < 12; ++i) {                                              // dopo ogni colpo: manico su, indietro, avanti, giu'
            const float t = (static_cast<float>(i) + 0.5f) / 12.0f;
            Posa p = f;
            const float va = liscio(0, 0.20f, t) - liscio(0.82f, 1.0f, t), alza = liscio(0.18f, 0.32f, t) - liscio(0.70f, 0.84f, t), tira = liscio(0.30f, 0.48f, t) - liscio(0.54f, 0.72f, t);
            p.roll -= 0.16f * va, p.dove = p.dove + V{0, 0.008f * va, 0.004f * va}, p.becc += 0.03f * tira;
            p.leva = alza, p.otturatore = tira, p.destra = manico * va + V{-0.010f * alza, 0.034f * alza, -0.088f * tira};
            pose.push_back(p);
        }
        for (int i = 0; i < 22; ++i) {                                              // ricarica: otturatore aperto, lastrina dall'alto, pollice che spinge
            const float t = (static_cast<float>(i) + 0.5f) / 22.0f;
            Posa p = f;
            const float su = liscio(0, 0.10f, t) - liscio(0.90f, 1.0f, t), va = liscio(0, 0.10f, t) - liscio(0.92f, 1.0f, t), alza = liscio(0.09f, 0.15f, t) - liscio(0.84f, 0.90f, t), tira = liscio(0.14f, 0.23f, t) - liscio(0.75f, 0.84f, t);
            const float porta = liscio(0.25f, 0.36f, t) - liscio(0.66f, 0.76f, t), giu = liscio(0.44f, 0.62f, t);
            p.roll -= 0.30f * su, p.dove = p.dove + V{-0.006f * su, 0.022f * su, 0.012f * su}, p.becc += 0.05f * su - 0.03f * std::max(0.0f, 1.0f - std::abs(t - 0.60f) / 0.06f);
            p.leva = alza, p.otturatore = tira;
            const V presa = manico + V{-0.010f * alza, 0.034f * alza, -0.088f * tira}, sopra{0.034f, 0.150f - 0.058f * giu, 0.046f};
            p.destra = (presa * (1 - porta) + sopra * porta) * va + V{0, -0.10f * std::max(0.0f, 1.0f - std::abs(t - 0.28f) / 0.06f), 0};
            p.lastrina = t > 0.30f && t < 0.66f ? 1.0f - giu : -1.0f;
            pose.push_back(p);
        }
    } else if (tipo == 4) {                                                         // la lama entra da sinistra, taglia verso destra con il filo avanti e se ne va
        return gesto(4, {{0, 170, 650, 0.46f, 0.30f, -0.20f, 0.45f}, {0.20f, 270, 425, 0.48f, 0.45f, -0.35f, 0.50f}, {0.36f, 440, 385, 0.58f, 0.85f, -0.80f, 0.05f}, {0.50f, 600, 400, 0.58f, 1.10f, -0.90f, -0.40f}, {0.72f, 650, 500, 0.52f, 1.00f, -0.65f, -0.45f}, {1.0f, 540, 760, 0.46f, 0.70f, -0.40f, -0.30f}}, 12, 2, {-0.130f, -0.200f, -0.190f});
    } else if (tipo == 5) {                                                         // su accanto alla spalla, giu' in avanti, la mano resta vuota
        return gesto(5, {{0, 200, 720, 0.50f, 0.25f, 0.05f, 0.05f}, {0.22f, 290, 455, 0.52f, 0.25f, 0.10f, 0.12f}, {0.34f, 240, 440, 0.47f, 0.20f, 0.40f, 0.22f}, {0.47f, 400, 330, 0.56f, 0.35f, -0.40f, 0.00f}, {0.60f, 480, 440, 0.62f, 0.45f, -0.95f, -0.10f}, {1.0f, 390, 760, 0.52f, 0.30f, -1.00f, 0}}, 12, 0.46f, {-0.090f, -0.230f, -0.150f});
    } else {
        Posa f;
        f.tipo = 3, f.dove = {0.056f, -0.128f, 0.300f}, f.imb = -0.070f, f.becc = 0.070f, f.roll = 0.05f, f.mano = {-0.090f, 0.012f, -0.152f};
        for (int i = 0; i < 4; ++i) { Posa p = f; p.gira = 0.2617994f * static_cast<float>(i); pose.push_back(p); }
        for (int i = 0; i < 24; ++i) {                                              // la cassa vuota cade, la sinistra porta la piena, si chiude
            const float t = (static_cast<float>(i) + 0.5f) / 24.0f;
            Posa p = f;
            const float su = liscio(0, 0.12f, t) - liscio(0.88f, 1.0f, t), giu = liscio(0.12f, 0.28f, t) - liscio(0.40f, 0.64f, t), urto = std::max(0.0f, 1.0f - std::abs(t - 0.66f) / 0.04f), va = liscio(0.14f, 0.34f, t) - liscio(0.72f, 0.88f, t);
            p.roll -= 0.42f * su, p.becc += 0.09f * su + 0.02f * urto, p.dove = p.dove + V{-0.040f * su, 0.046f * su + 0.006f * urto, 0.045f * su};
            p.car = {0.03f * giu, -0.26f * giu, -0.05f * giu}, p.ha_car = giu < 0.98f;
            p.mano = p.mano + (V{0.176f, -0.052f, 0.000f} + p.car) * va, p.gira = 1.0471976f * liscio(0.72f, 0.86f, t);
            pose.push_back(p);
        }
    }
    return pose;
}
#ifndef ARSENALE
int main(int n, char** v) {
    if (n < 2) return 2;
    const int fili = n > 2 ? std::atoi(v[2]) : 6, solo = n > 3 ? std::atoi(v[3]) : -1, tipo = n > 4 ? std::atoi(v[4]) : 0;
    SU = n > 5 ? 1 : 2;
    if (tipo >= 4) L = 960, A = 460, X0 = 0, Y0 = 80;
    std::vector<Posa> pose = pose_di(tipo);
    FILE* f = std::fopen(v[1], "wb");
    if (!f) return 1;
    if (solo >= 0) pose = {pose[static_cast<std::size_t>(solo)]};
    const std::int32_t t[3] = {L, A, static_cast<std::int32_t>(pose.size())};
    std::fwrite("OFA1", 1, 4, f), std::fwrite(t, 4, 3, f);
    for (const Posa& p : pose) {
        std::vector<std::uint8_t> out(static_cast<std::size_t>(L * A * 2));
        std::atomic<int> riga{0};
        std::vector<std::thread> th;
        for (int i = 0; i < fili; ++i) th.emplace_back([&] { quadro(p, out, riga); });
        for (auto& q : th) q.join();
        std::fwrite(out.data(), 1, out.size(), f);
    }
    // dove sta la volata sullo schermo con l'arma ferma: li' si accende la vampa
    const Posa z = pose_di(tipo).front();
    const M3 r = giro(z.imb, z.becc, z.roll);
    constexpr float BOCCA[] = {0.532f, 0.217f, 0.664f, 0.590f, 0, 0};
    const V b = z.dove + r.c * BOCCA[tipo];
    const std::int32_t bocca[2] = {static_cast<std::int32_t>(480.0f + FUOCO * b.x / b.z), static_cast<std::int32_t>(270.0f - FUOCO * b.y / b.z)};
    std::fwrite(bocca, 4, 2, f);
    return std::fclose(f) ? 1 : 0;
}
#endif
