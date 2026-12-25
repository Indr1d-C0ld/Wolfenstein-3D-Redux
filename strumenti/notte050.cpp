// I cinque distretti come plastici tagliati a meta': sopra gli edifici sotto la luna, sotto le sale accese. Per la mappa della spedizione.
// Un'unita' = 4 punti; ogni plastico e' largo 80 unita' e ai due bordi terreno, strati e galleria sono uguali, cosi' si accostano in ogni ordine.
// Uso: notte050 uscita.raw fili cosa(0 castello, 1 bunker, 2 officine, 3 cisterne, 4 scalo, 5 le targhe dei piani)      scrive coppie materiale e tono; +64 = alla luce calda
#include "solidi.hpp"
constexpr int L = 320, A = 400, SOTTO = 100, TARGA = 40, TARGHE = 7; constexpr float Q = 4.0f, SUOLO = 27.0f, TAGLIO = 13.0f, CHINO = 0.16f;
enum Roba : std::uint8_t { VIA, SASSO, ROCCIA, TERRENO, CEMENTO_, MATTONE_, TEGOLA, METALLO, LEGNO, NEVE, VETRO, FUSO, VERDE_, ABETE, SCURO, RAME_, PORTA, SMALTO, PANNO_, SPENTO, DENARO, ACQUA_ };
static float onda(float x, float y, float k) { const float a = 2 * PI * x / 80.0f; return rumore({std::cos(a) * k + 9.0f, y, std::sin(a) * k + 9.0f}); }          // torna uguale ai bordi
struct Q3 : S {
    void u(float q, Roba k) { S::u(q, static_cast<Mat>(k)); }
    Q3 giro(V c, float g) const { Q3 r; const V q = p - c; const float cs = std::cos(g), sn = std::sin(g); r.p = {q.x * cs - q.z * sn, q.y, q.x * sn + q.z * cs}; return r; }
    void merli(V c, V h, float passo, Roba k) {                                     // muretto coi merli sul bordo di un tetto piano
        const float bordo = std::max(cassa(c, {h.x + 0.7f, 1.3f, h.z + 0.7f}, 0.05f), -cassa(c, {h.x - 0.6f, 3.0f, h.z - 0.6f}, 0.05f));
        const float taglio = std::max(0.55f - std::abs(std::remainder(p.x - c.x, passo)), 0.55f - std::abs(std::remainder(p.z - c.z, passo)));
        u(std::max(bordo, std::min(taglio, p.y - c.y) - 0.05f) * 0.8f, k);
    }
    void torre(V b, float r, float alto, bool cono) {                               // tonda, col ballatoio sporgente
        u(cily({b.x, b.y + alto * 0.5f, b.z}, alto * 0.5f, r - 0.03f * (p.y - b.y) + 0.4f, 0.1f), SASSO);
        u(cily({b.x, b.y + alto + 0.7f, b.z}, 0.8f, r + 0.6f, 0.1f), SASSO);
        const float a = std::atan2(p.x - b.x, p.z - b.z), d = rho_(b);
        u(std::max(std::max(std::abs(d - r - 0.1f) - 0.55f, std::abs(p.y - b.y - alto - 2.2f) - 1.2f), (0.17f - std::abs(std::remainder(a, 0.70f))) * r * (p.y > b.y + alto + 1.8f ? 1.0f : -9.0f)) * 0.8f, SASSO);
        if (cono) { const float y = p.y - b.y - alto - 1.4f; u(std::max((d - (r + 0.2f) * (1.0f - y / (r * 2.6f))) * 0.90f, -y), TEGOLA), u(asta({b.x, b.y + alto + r * 2.4f, b.z}, {b.x, b.y + alto + r * 3.3f, b.z}, 0.18f), METALLO), u(palla({b.x, b.y + alto + r * 3.0f, b.z}, 0.45f), RAME_); }
    }
    float rho_(V c) const { return std::hypot(p.x - c.x, p.z - c.z); }
    void abete(V b, float h) {
        const float y = p.y - b.y, d = rho_(b), a = std::atan2(p.x - b.x, p.z - b.z);
        const float strato = std::fmod(y + 40.0f, h * 0.22f) / (h * 0.22f), r = h * 0.30f * (1.0f - y / h) * (1.15f - 0.55f * strato) + 0.25f * std::sin(a * 7.0f + y * 2.0f);
        u(std::max((d - r) * 0.6f, std::max(-y + h * 0.12f, y - h)), ABETE), u(asta(b, {b.x, b.y + h * 0.2f, b.z}, h * 0.04f), LEGNO);
    }
    void botte(V c, float r) { S q; q.p = p - c; u(q.tornio({{0, 0}, {r * 0.82f, 0}, {r, r * 1.2f}, {r * 0.82f, r * 2.4f}, {0, r * 2.4f}}), LEGNO); for (float y : {0.45f, 1.95f}) u(cily({c.x, c.y + r * y, c.z}, 0.16f, r * 0.97f, 0.05f), METALLO); }
};
static float altezza(float x, float z, int quale) {
    const float dentro = cl((36.0f - std::abs(x)) / 9.0f, 0, 1);                    // ai bordi il suolo e' alla stessa quota per tutti
    float h = SUOLO + 1.1f * (onda(x, 0, 3) - 0.5f) + 0.6f * (rumore({x * 0.4f, 2, z * 0.4f}) - 0.5f) * dentro;
    if (quale == 0) h += dentro * (8.5f * std::exp(-std::pow((x + 3.0f) / 21.0f, 4.0f)) + 2.2f * (rumore({x * 0.22f, 7, z * 0.22f}) - 0.5f));
    if (quale == 1) h += dentro * (6.5f * std::exp(-std::pow((x - 5.0f) / 24.0f, 4.0f)) * cl((9.0f - z) / 9.0f, 0, 1));
    return h;
}
struct Sala { float x0, x1, y0, y1; bool volta; Roba muro; };
constexpr Sala SALE[5][4] = {{{-31, -11, 5.5f, 17, true, SASSO}, {-4, 29, 4, 15.5f, true, SASSO}, {-50, 50, 7, 11.5f, false, SASSO}, {-9.5f, -5.5f, 7, 40, false, SASSO}},
    {{-33, -5, 5.5f, 17.5f, false, CEMENTO_}, {3, 32, 4, 17, false, CEMENTO_}, {-50, 50, 7, 11.5f, false, SASSO}, {-2.5f, 1.0f, 7, 34, false, CEMENTO_}},
    {{-33, -3, 3.5f, 17.5f, false, MATTONE_}, {8, 31, 5, 16, true, MATTONE_}, {-50, 50, 7, 11.5f, false, SASSO}, {1.0f, 4.6f, 7, 30, false, METALLO}},
    {{-34, -6, 3.0f, 18, true, SASSO}, {4, 32, 4, 16, false, MATTONE_}, {-50, 50, 7, 11.5f, false, SASSO}, {-3.6f, 0.4f, 7, 34, false, MATTONE_}},
    {{-34, -6, 3.0f, 18, true, MATTONE_}, {4, 32, 4, 16, true, MATTONE_}, {-50, 50, 7, 11.5f, false, SASSO}, {-3.6f, 0.4f, 7, 34, false, METALLO}}};
static void trenino(Q3& s, V c, float k) {                                          // una locomotiva di profilo, col muso a sinistra; c sta sul binario
    if (s.cassa(c + V{0, 4.0f * k, 0}, {6.4f * k, 5.0f * k, 2.4f * k}) > 2.0f) { s.d = std::min(s.d, s.cassa(c + V{0, 4.0f * k, 0}, {6.4f * k, 5.0f * k, 2.4f * k}) - 0.6f); return; }
    Q3 b; b.p = (s.p - c) * (1.0f / k); b.d = 1e6f; b.m = NIENTE;
    b.u(b.cassa({0, 1.9f, 0}, {5.6f, 0.35f, 1.5f}, 0.05f), SCURO), b.u(b.cilx({-1.4f, 3.7f, 0}, 3.6f, 1.55f, 0.1f), PORTA), b.u(b.cilx({-4.6f, 3.7f, 0}, 0.8f, 1.7f, 0.2f), SCURO), b.u(b.cilx({1.0f, 3.7f, 0}, 0.2f, 1.7f, 0.05f), RAME_), b.u(b.cilx({-2.2f, 3.7f, 0}, 0.2f, 1.7f, 0.05f), RAME_);
    b.u(b.cily({-4.4f, 6.0f, 0}, 1.1f, 0.55f, 0.1f), SCURO), b.u(b.cily({-4.4f, 7.1f, 0}, 0.25f, 0.85f, 0.1f), RAME_), b.u(b.uovo({-1.0f, 5.2f, 0}, {0.8f, 0.9f, 0.8f}), RAME_);
    b.u(b.cassa({3.8f, 4.4f, 0}, {1.7f, 2.4f, 1.8f}, 0.1f), PORTA), b.u(b.cassa({3.8f, 7.0f, 0}, {2.1f, 0.25f, 2.1f}, 0.1f), SCURO), b.u(b.cassa({3.8f, 5.4f, 1.8f}, {0.8f, 0.7f, 0.15f}, 0.05f), VETRO), b.u(b.cassa({0.6f, 3.0f, 1.7f}, {1.5f, 1.0f, 0.4f}, 0.1f), PORTA);
    for (float x : {-3.4f, -0.4f, 2.6f}) for (float z : {-1.6f, 1.6f}) b.u(b.cilz({x, 1.15f, z}, 0.25f, 1.15f, 0.05f), PANNO_), b.u(b.cilz({x, 1.15f, z * 1.2f}, 0.15f, 0.35f, 0.05f), RAME_); b.u(b.cassa({-0.4f, 0.9f, 2.0f}, {3.4f, 0.16f, 0.1f}, 0.02f), METALLO);
    b.u(b.palla({-5.6f, 5.0f, 0}, 0.55f), VETRO); s.u(b.d * k, static_cast<Roba>(b.m));
}
static void carrozza(Q3& s, V c, float k) {
    if (s.cassa(c + V{0, 4.0f * k, 0}, {6.2f * k, 4.4f * k, 2.4f * k}) > 2.0f) { s.d = std::min(s.d, s.cassa(c + V{0, 4.0f * k, 0}, {6.2f * k, 4.4f * k, 2.4f * k}) - 0.6f); return; }
    Q3 b; b.p = (s.p - c) * (1.0f / k); b.d = 1e6f; b.m = NIENTE;
    b.u(b.cassa({0, 4.2f, 0}, {5.6f, 2.2f, 1.8f}, 0.2f), PORTA), b.u(std::max(std::hypot(b.p.y - 4.6f, b.p.z) - 2.5f, std::max(5.8f - b.p.y, std::abs(b.p.x) - 5.8f)), SCURO), b.u(b.cassa({0, 1.8f, 0}, {5.4f, 0.3f, 1.4f}, 0.05f), SCURO), b.u(b.cassa({0, 3.6f, 1.8f}, {5.5f, 0.14f, 0.12f}, 0.02f), RAME_);
    for (int i = 0; i < 5; ++i) b.u(b.cassa({-4.2f + 2.1f * static_cast<float>(i), 4.9f, 1.8f}, {0.7f, 0.7f, 0.12f}, 0.05f), VETRO); for (float x : {-3.8f, 3.8f}) for (float z : {-1.5f, 1.5f}) b.u(b.cilz({x, 0.9f, z}, 0.25f, 0.9f, 0.05f), METALLO);
    s.u(b.d * k, static_cast<Roba>(b.m));
}
static Q3 mondo(V p, int quale) {
    Q3 s; s.p = p;
    const float suolo = p.y - altezza(p.x, p.z, quale), rupe = quale == 0 && p.y > 22.0f ? 1.1f * (rumore(p * 0.55f) - 0.5f) + 0.6f * (rumore(p * 1.3f) - 0.5f) : 0.0f;
    s.u(std::max(suolo * 0.6f, p.z - TAGLIO) - rupe * 0.5f, quale == 0 && p.y > SUOLO + 0.8f ? ROCCIA : TERRENO);
    // sale e galleria: prima il rivestimento, poi il vuoto
    float vuoto = 1e6f, guscio = 1e6f; Roba muro = SASSO;
    for (const Sala& q : SALE[quale]) {
        const float cx = (q.x0 + q.x1) * 0.5f, hx = (q.x1 - q.x0) * 0.5f, cy = (q.y0 + q.y1) * 0.5f, hy = (q.y1 - q.y0) * 0.5f;
        float d = s.cassa({cx, cy, 6.0f}, {hx, hy, 14.0f}, 0.05f);
        if (q.volta) { const float r = hx * 1.25f; d = std::max(d, std::hypot(p.x - cx, p.y - (q.y1 - r)) - r); }
        if (d < guscio) guscio = d, muro = q.muro;
        vuoto = std::min(vuoto, d);
    }
    if (p.y < altezza(p.x, p.z, quale) - 0.3f) s.u(std::max(guscio - 1.0f, p.z - TAGLIO - 0.25f), muro);
    s.via(std::max(vuoto, p.y - altezza(p.x, p.z, quale) - 1.0f));
    auto lampada = [&](float x, float y) { s.u(s.asta({x, y, 5}, {x, y - 1.8f, 5}, 0.12f), METALLO), s.u(s.uovo({x, y - 2.3f, 5}, {0.75f, 0.55f, 0.75f}), VETRO); };
    if (p.y < 20.0f) {
        if (quale == 0) {
            for (int k = 0; k < 4; ++k) s.botte({-28.5f + 4.6f * static_cast<float>(k), 5.5f, 3.0f + (k % 2) * 3.0f}, 1.75f); s.botte({-26.4f, 9.7f, 2.4f}, 1.6f);
            for (float x : {5.0f, 13.0f, 21.0f}) { s.u(s.cily({x, 9.0f, 2.0f}, 5.5f, 1.05f, 0.1f), SASSO), s.u(s.cassa({x, 13.2f, 2.0f}, {1.7f, 0.7f, 1.7f}, 0.2f), SASSO), s.u(s.cassa({x, 4.6f, 2.0f}, {1.6f, 0.7f, 1.6f}, 0.2f), SASSO); }
            s.u(s.cassa({9.0f, 5.6f, 6.5f}, {2.7f, 1.5f, 1.3f}, 0.2f), SASSO), s.u(s.cassa({9.0f, 7.4f, 6.5f}, {3.0f, 0.4f, 1.6f}, 0.15f), SASSO), s.u(s.cassa({17.2f, 5.6f, 6.5f}, {2.7f, 1.5f, 1.3f}, 0.2f), SASSO), s.u(s.cassa({17.6f, 7.4f, 6.7f}, {3.0f, 0.4f, 1.6f}, 0.15f), SASSO);
            lampada(-21, 16.5f), lampada(9, 15), lampada(17, 15), lampada(26.5f, 13.5f);
        } else if (quale == 1) {
            for (int k = 0; k < 4; ++k) { const float x = -29.0f + 4.9f * static_cast<float>(k); s.u(s.cily({x, 9.9f, 3.5f}, 3.3f, 1.55f, 0.3f), VERDE_), s.u(s.cily({x, 6.1f, 3.5f}, 0.7f, 1.95f, 0.15f), METALLO), s.u(s.cily({x, 13.8f, 3.5f}, 0.7f, 1.95f, 0.15f), METALLO), s.u(s.asta({x, 14.2f, 3.5f}, {x, 18, 3.5f}, 0.35f), RAME_); }
            s.u(s.cassa({-8.6f, 7.2f, 4.0f}, {2.0f, 0.3f, 1.8f}, 0.1f), METALLO), s.u(s.cassa({-8.6f, 6.2f, 4.0f}, {1.6f, 0.8f, 1.4f}, 0.1f), LEGNO);
            s.u(s.cilx({15.5f, 8.2f, 3.0f}, 6.2f, 3.3f, 0.4f), METALLO), s.u(s.cilx({15.5f, 8.2f, 3.0f}, 1.0f, 3.9f, 0.2f), RAME_), s.u(s.cilx({22.8f, 8.2f, 3.0f}, 1.6f, 2.2f, 0.3f), METALLO), s.u(s.cassa({15.5f, 4.8f, 3.0f}, {8.0f, 0.9f, 3.0f}, 0.1f), CEMENTO_);
            for (float x : {6.5f, 28.5f}) s.u(s.cassa({x, 8.0f, 0.5f}, {1.7f, 3.9f, 1.2f}, 0.15f), METALLO); s.u(s.asta({10.0f, 11.0f, 2.0f}, {10.0f, 18.0f, 2.0f}, 0.65f), RAME_);
            lampada(-19, 17), lampada(-9, 17), lampada(16, 16.5f), lampada(26, 16.5f);
        } else if (quale == 3) {
            s.u(s.cassa({-20.0f, 4.6f, 5.0f}, {13.6f, 1.7f + 0.10f * std::sin(p.x * 1.7f), 7.9f}, 0.05f), ACQUA_);        // la vasca, i pilastri, la barca
            for (float x : {-28.5f, -20.0f, -11.5f}) s.u(s.cily({x, 9.6f, 1.5f}, 7.2f, 1.25f, 0.1f), SASSO), s.u(s.cassa({x, 14.2f, 1.5f}, {2.0f, 0.8f, 2.0f}, 0.2f), SASSO);
            { Q3 b = s.giro({-24.4f, 6.5f, 8.0f}, 0.25f); b.d = 1e6f; b.m = NIENTE; b.u(std::max(std::max(b.uovo({0, 0.9f, 0}, {3.0f, 1.5f, 1.3f}), b.p.y - 0.9f), -b.uovo({0, 1.2f, 0}, {2.5f, 1.1f, 0.9f})), LEGNO); s.u(b.d, static_cast<Roba>(b.m)); }
            s.u(s.cassa({-15.6f, 7.4f, 9.0f}, {3.0f, 0.25f, 1.6f}, 0.05f), METALLO); for (float x : {-18.0f, -13.4f}) s.u(s.cassa({x, 5.4f, 10.0f}, {0.2f, 2.2f, 0.2f}, 0.05f), METALLO);
            for (float x : {11.0f, 22.5f}) {                                        // le due idrovore, coi tubi che salgono
                s.u(s.cilz({x, 7.6f, 4.0f}, 1.7f, 3.1f, 0.4f), METALLO), s.u(s.cilz({x, 7.6f, 6.0f}, 0.5f, 1.3f, 0.2f), RAME_), s.u(s.cilx({x + 4.6f, 7.2f, 4.0f}, 2.0f, 2.0f, 0.3f), RAME_), s.u(s.cassa({x + 2.0f, 4.6f, 4.0f}, {5.2f, 0.7f, 2.8f}, 0.1f), CEMENTO_);
                s.u(s.cily({x - 1.6f, 12.6f, 3.4f}, 4.2f, 0.95f, 0.1f), METALLO); for (float y : {10.8f, 13.6f}) s.u(s.cily({x - 1.6f, y, 3.4f}, 0.35f, 1.35f, 0.1f), RAME_);
            }
            s.u(s.cilx({18.0f, 14.4f, 2.0f}, 14.0f, 0.75f, 0.1f), RAME_);
            lampada(-24, 16.5f), lampada(-16, 16.5f), lampada(16.5f, 15.4f), lampada(29.0f, 15.4f);
        } else if (quale == 4) {
            // a sinistra una banchina col treno fermo sotto la volta, a destra la rimessa: una locomotiva sulla fossa, il paranco
            s.u(s.cassa({-20.0f, 3.4f, -1.0f}, {13.6f, 2.2f, 4.0f}, 0.1f), SASSO), s.u(s.cassa({-20.0f, 5.7f, 2.6f}, {13.6f, 0.2f, 0.5f}, 0.05f), SMALTO);
            for (float z : {4.6f, 9.6f}) s.u(s.cassa({-20.0f, 3.5f, z}, {13.8f, 0.25f, 0.25f}, 0.05f), METALLO); for (int i = 0; i < 9; ++i) s.u(s.cassa({-32.0f + 3.0f * static_cast<float>(i), 3.1f, 7.1f}, {0.6f, 0.25f, 3.6f}, 0.05f), LEGNO);
            trenino(s, {-26.0f, 3.7f, 7.1f}, 0.92f); carrozza(s, {-14.2f, 3.7f, 7.1f}, 0.92f);
            for (float x : {-29.0f, -20.0f, -11.0f}) s.u(s.cily({x, 10.4f, 0.0f}, 5.0f, 0.55f, 0.1f), METALLO), s.u(s.cily({x, 15.0f, 0.0f}, 0.5f, 1.2f, 0.1f), METALLO); s.u(s.cilz({-20.0f, 13.4f, 2.0f}, 0.4f, 1.9f, 0.1f), SMALTO), s.u(s.anelloz({-20.0f, 13.4f, 2.4f}, 1.9f, 0.28f), RAME_), s.u(s.asta({-20.0f, 13.4f, 2.6f}, {-20.6f, 14.6f, 2.6f}, 0.16f), SCURO), s.u(s.asta({-20.0f, 13.4f, 2.6f}, {-20.0f, 14.9f, 2.6f}, 0.14f), SCURO);
            for (float z : {4.0f, 9.0f}) s.u(s.cassa({18.0f, 4.6f, z}, {13.6f, 0.25f, 0.25f}, 0.05f), METALLO); s.via(s.cassa({18.0f, 3.4f, 6.5f}, {8.0f, 1.6f, 1.9f}, 0.1f)); trenino(s, {15.6f, 4.8f, 6.5f}, 1.05f);
            s.u(s.cassa({18.0f, 14.4f, 5.0f}, {14.0f, 0.4f, 0.5f}, 0.05f), METALLO), s.u(s.asta({24.6f, 14.0f, 5.0f}, {24.6f, 10.6f, 5.0f}, 0.14f), METALLO), s.u(s.cassa({24.6f, 10.0f, 5.0f}, {1.0f, 0.7f, 0.7f}, 0.1f), RAME_), s.botte({28.6f, 4.0f, 8.0f}, 1.3f);
            s.u(s.cassa({28.8f, 6.4f, 0.0f}, {2.2f, 2.4f, 1.6f}, 0.1f), LEGNO);
            lampada(-24.5f, 17.0f), lampada(-15.5f, 17.0f), lampada(12.0f, 15.4f), lampada(29.0f, 15.0f);
        } else {
            s.u(s.cassa({-18.0f, 3.9f, 5.0f}, {10.5f, 0.35f, 1.6f}, 0.1f), FUSO), s.u(s.cassa({-18.0f, 3.9f, 5.0f}, {11.2f, 0.75f, 2.3f}, 0.1f), MATTONE_);
            { S q; q.p = p - V{-23.0f, 7.6f, 3.5f}; s.u(std::max(q.tornio({{0, 0}, {2.5f, 0}, {3.1f, 5.2f}, {0, 5.2f}}), -q.tornio({{0, 3.8f}, {2.55f, 3.8f}, {2.8f, 7}, {0, 7}})), METALLO), s.u(q.cily({0, 3.6f, 0}, 0.3f, 2.6f, 0.05f), FUSO); }
            s.u(std::min(s.asta({-26.2f, 11.6f, 3.5f}, {-23.0f, 17.5f, 3.5f}, 0.3f), s.asta({-19.8f, 11.6f, 3.5f}, {-23.0f, 17.5f, 3.5f}, 0.3f)), METALLO), s.u(s.asta({-20.0f, 11.2f, 4.2f}, {-15.6f, 5.0f, 5.0f}, 0.42f), FUSO);
            s.u(s.cassa({-9.0f, 6.9f, 1.0f}, {2.6f, 2.8f, 2.2f}, 0.2f), METALLO), s.u(s.cassa({-9.0f, 10.4f, 1.0f}, {1.6f, 0.8f, 1.5f}, 0.2f), METALLO), s.u(s.cily({-9.0f, 13.5f, 1.0f}, 3.0f, 0.7f, 0.1f), RAME_);
            s.u(s.cassa({17.0f, 7.6f, 5.0f}, {3.4f, 1.5f, 2.0f}, 0.3f), RAME_), s.u(s.uovo({17.0f, 9.2f, 5.0f}, {3.0f, 1.2f, 1.7f}) + 0.5f * (rumore(p * 1.6f) - 0.5f), SCURO); for (float x : {15.0f, 19.0f}) s.u(s.cilz({x, 5.9f, 6.6f}, 0.35f, 0.85f, 0.1f), METALLO); s.u(s.cassa({19.5f, 5.15f, 6.0f}, {11.0f, 0.15f, 0.25f}, 0.05f), METALLO);
            s.u(s.uovo({26.5f, 5.2f, 2.5f}, {3.8f, 3.2f, 3.0f}) + 0.9f * (rumore(p * 1.3f) - 0.5f), SCURO); lampada(13, 15), lampada(24, 14.8f);
        }
        return s;
    }
    // --- sopra
    const float g = SUOLO;
    if (quale == 0) {
        const float r = g + 8.0f;
        Q3 m = s.giro({-3, r, 0}, 0.42f); m.d = 1e6f; m.m = NIENTE;                 // il mastio, girato di tre quarti
        m.u(m.cassa({0, 9.5f, 0}, {8.0f, 10.0f, 6.5f}, 0.1f), SASSO), m.merli({0, 20.4f, 0}, {8.0f, 0, 6.5f}, 2.6f, SASSO); m.u(m.cassa({0, 19.2f, 0}, {8.6f, 0.5f, 7.1f}, 0.1f), SASSO);
        m.u(m.cassa({4.6f, 25.0f, -1.5f}, {3.0f, 7.0f, 3.0f}, 0.1f), SASSO), m.merli({4.6f, 32.8f, -1.5f}, {3.0f, 0, 3.0f}, 2.2f, SASSO);
        { const V q = m.p - V{-3.4f, 20.0f, -0.5f}; m.u(std::max((std::abs(q.x) * 0.80f + q.y * 0.60f) - 4.3f, std::max(std::abs(q.z) - 4.6f, -q.y)), TEGOLA); }
        for (float x : {-8.0f, 8.0f}) m.u(std::max(m.cassa({x, 6.0f, 6.2f}, {1.1f, 7.0f - 0.0f, 1.6f}, 0.1f), 0.0f + (m.p.z - 7.6f) * 0.8f + (m.p.y - 6.0f) * 0.22f), SASSO);       // contrafforti
        s.u(m.d, static_cast<Roba>(m.m));
        s.torre({-19.0f, r - 3.0f, 3.0f}, 4.6f, 17.0f, true), s.torre({14.5f, r - 3.0f, 2.0f}, 3.7f, 24.0f, true), s.torre({-10.5f, r + 14.0f, -4.0f}, 2.3f, 14.0f, true);
        s.u(s.cassa({-8.0f, r + 2.0f, 6.6f}, {10.0f, 5.0f, 1.1f}, 0.1f), SASSO), s.merli({-8.0f, r + 7.8f, 6.6f}, {10.0f, 0, 1.1f}, 2.2f, SASSO);           // cinta davanti, con la porta
        s.u(s.cassa({5.5f, r + 2.6f, 6.0f}, {4.4f, 7.2f, 2.6f}, 0.1f), SASSO), s.merli({5.5f, r + 10.6f, 6.0f}, {4.4f, 0, 2.6f}, 2.2f, SASSO);
        s.via(std::max(std::min(s.cassa({5.5f, r - 0.6f, 8.0f}, {2.0f, 2.6f, 2.2f}, 0.05f), std::max(std::hypot(p.x - 5.5f, p.y - r - 2.0f) - 2.0f, std::abs(p.z - 8.0f) - 2.2f)), -9.0f)); s.u(s.cassa({5.5f, r + 0.4f, 6.0f}, {2.1f, 4.0f, 0.3f}, 0.05f), PORTA);
        s.u(s.cassa({22.5f, r - 4.2f, 5.0f}, {9.5f, 0.6f, 1.7f}, 0.1f), SASSO); for (float x : {19.0f, 25.5f}) s.u(s.cassa({x, r - 9.0f, 5.0f}, {1.0f, 5.0f, 1.4f}, 0.1f), SASSO); s.merli({22.5f, r - 2.9f, 5.0f}, {9.5f, 0, 1.7f}, 2.4f, SASSO);        // il ponte verso valle
        s.abete({-31.0f, g, 4.0f}, 11.0f), s.abete({-35.0f, g, -3.0f}, 14.0f), s.abete({35.5f, g, 0.0f}, 12.0f), s.abete({31.5f, g, 7.0f}, 8.0f), s.abete({-27.0f, g + 1.0f, 9.0f}, 6.5f);
    } else if (quale == 1) {
        auto casamatta = [&](V c, V h, float gir) {                                 // cemento a gradoni, feritoia larga
            Q3 m = s.giro(c, gir); m.d = 1e6f; m.m = NIENTE;
            float d = m.cassa({0, h.y, 0}, h, 1.4f); d = std::min(d, m.cassa({0, h.y * 2.0f + 0.5f, -0.6f}, {h.x + 1.0f, 1.0f, h.z + 0.4f}, 0.7f));
            for (int k = 0; k < 3; ++k) { const float q = static_cast<float>(k); d = std::max(d, -m.cassa({0, h.y * 1.18f, h.z + 0.8f - q * 0.9f}, {h.x * (0.80f - 0.16f * q), 1.75f - 0.45f * q, 0.9f}, 0.05f)); }
            m.u(d, CEMENTO_), m.u(m.cassa({0, h.y * 1.18f, h.z - 2.3f}, {h.x * 0.5f, 0.75f, 0.3f}, 0.05f), VETRO), m.u(m.cilz({0, h.y * 1.18f, h.z + 0.4f}, 2.6f, 0.45f, 0.1f), METALLO);
            s.u(m.d, static_cast<Roba>(m.m));
        };
        casamatta({-20.0f, g + 0.5f, 3.0f}, {8.0f, 4.4f, 6.0f}, 0.30f), casamatta({19.0f, g + 5.0f, 0.0f}, {7.0f, 3.8f, 5.0f}, -0.25f);
        s.u(s.cassa({0.0f, g + 6.0f, 2.0f}, {8.5f, 7.0f, 5.0f}, 0.6f), CEMENTO_), s.u(s.cassa({0.0f, g + 13.6f, 2.0f}, {9.6f, 0.9f, 6.0f}, 0.4f), CEMENTO_);     // il portale blindato
        s.via(s.cassa({0, g + 4.4f, 7.5f}, {4.7f, 5.2f, 2.2f}, 0.05f)), s.u(s.cassa({0, g + 4.4f, 5.4f}, {4.8f, 5.2f, 0.5f}, 0.1f), PORTA); s.u(s.cassa({0, g + 4.4f, 6.0f}, {0.35f, 5.2f, 0.3f}, 0.1f), METALLO);
        for (float x : {-4.0f, 4.0f}) for (float y : {2.0f, 7.4f}) s.u(s.cassa({x, g + y, 6.0f}, {0.9f, 0.5f, 0.4f}, 0.1f), METALLO);
        // cupola d'osservazione, traliccio con le antenne, prese d'aria
        s.u(std::max(s.uovo({3.0f, g + 14.4f, -2.0f}, {5.2f, 4.6f, 5.0f}), g + 14.0f - p.y), CEMENTO_), s.u(std::max(std::abs(s.uovo({3.0f, g + 14.4f, -2.0f}, {5.4f, 4.8f, 5.2f})) - 0.2f, std::abs(p.y - g - 16.6f) - 0.45f), VETRO);
        { const float y = p.y - g - 14.0f, w = 2.2f - 0.052f * y; Q3 m = s.giro({-7.5f, 0, -3.0f}, 0.5f); float d = 1e6f;
          for (float x : {-1.0f, 1.0f}) for (float z : {-1.0f, 1.0f}) d = std::min(d, std::hypot(m.p.x - x * w, m.p.z - z * w) - 0.17f);
          const float yy = std::remainder(y, 3.4f), dia = std::min(std::hypot(std::abs(m.p.z) - w, (std::abs(m.p.x) - std::abs(yy) * w / 1.7f) * 0.8f), std::hypot(std::abs(m.p.x) - w, (std::abs(m.p.z) - std::abs(yy) * w / 1.7f) * 0.8f)) - 0.14f;
          s.u(std::max(std::min(d, std::max(dia, std::max(std::abs(m.p.x), std::abs(m.p.z)) - w - 0.2f)), std::max(-y, y - 29.0f)) * 0.7f, METALLO);
          for (float a : {17.0f, 21.5f, 26.0f}) s.u(s.asta({-12.5f + 0.1f * a, g + 14.0f + a, -3.0f}, {-2.5f - 0.1f * a, g + 14.0f + a, -3.0f}, 0.22f), METALLO); s.u(s.palla({-7.5f, g + 43.6f, -3.0f}, 0.7f), FUSO); }
        for (float x : {27.5f, 31.0f}) { s.u(s.cily({x, g + 3.0f, 4.0f}, 3.0f, 0.95f, 0.1f), METALLO), s.u(s.cily({x, g + 6.3f, 4.0f}, 0.6f, 1.7f, 0.2f), METALLO); }
        for (int k = 0; k < 12; ++k) { const float x = -33.0f + 1.9f * static_cast<float>(k); if (k < 9) s.u(s.uovo({x, g + 0.9f, 10.6f}, {1.15f, 0.62f, 0.8f}), LEGNO), s.u(s.uovo({x + 0.9f, g + 2.0f, 10.5f}, {1.15f, 0.62f, 0.8f}), LEGNO); }      // sacchi
        s.abete({-36.0f, g, 0.0f}, 12.0f), s.abete({35.5f, g, 5.0f}, 10.0f), s.abete({-31.0f, g, -6.0f}, 15.0f);
    } else if (quale == 3) {
        // la casa delle pompe: due ali di mattone, in mezzo la rotonda con la cupola
        s.u(s.cassa({-4.0f, g + 4.4f, 0.0f}, {15.5f, 5.0f, 5.4f}, 0.1f), MATTONE_), s.u(s.cassa({-4.0f, g + 9.5f, 0.0f}, {16.1f, 0.5f, 6.0f}, 0.1f), SASSO); { const float y = p.y - g - 10.0f; s.u(std::max(std::max(std::abs(p.z) * 0.62f + y * 0.78f - 3.6f, -y), std::abs(p.x + 4.0f) - 15.4f), TEGOLA); }
        s.u(s.cily({-4.0f, g + 7.0f, 1.5f}, 7.5f, 7.0f, 0.1f), MATTONE_), s.u(s.cily({-4.0f, g + 14.8f, 1.5f}, 0.6f, 7.7f, 0.1f), SASSO), s.u(std::max(s.uovo({-4.0f, g + 15.2f, 1.5f}, {6.8f, 6.4f, 6.8f}), g + 15.2f - p.y), TEGOLA);
        s.u(s.cily({-4.0f, g + 22.4f, 1.5f}, 1.4f, 1.5f, 0.1f), VETRO), s.u(s.cily({-4.0f, g + 24.0f, 1.5f}, 0.3f, 2.0f, 0.1f), SASSO), s.u(s.asta({-4.0f, g + 24.0f, 1.5f}, {-4.0f, g + 28.5f, 1.5f}, 0.2f), METALLO);
        for (int k = -1; k < 2; ++k) { const float a = 0.72f * static_cast<float>(k), x = -4.0f + 6.9f * std::sin(a), z = 1.5f + 6.9f * std::cos(a); Q3 m = s.giro({x, g + 9.6f, z}, a); s.u(std::max(std::hypot(m.p.x, m.p.y) - 1.75f, std::abs(m.p.z) - 0.45f), SASSO), s.u(std::max(std::hypot(m.p.x, m.p.y) - 1.35f, std::abs(m.p.z) - 0.6f), VETRO), s.u(std::max(std::min(std::abs(m.p.x), std::abs(m.p.y)) - 0.12f, std::max(std::hypot(m.p.x, m.p.y) - 1.4f, std::abs(m.p.z) - 0.7f)), SCURO); }
        for (float x : {-16.6f, -13.2f, 5.2f, 8.6f}) s.u(s.cassa({x, g + 5.0f, 5.3f}, {0.95f, 2.4f, 0.35f}, 0.05f), VETRO), s.u(s.cassa({x, g + 2.2f, 5.6f}, {1.3f, 0.3f, 0.5f}, 0.05f), SASSO), s.u(s.cassa({x, g + 5.0f, 5.6f}, {0.12f, 2.4f, 0.2f}, 0.02f), SCURO);
        s.u(s.cassa({-4.0f, g + 2.8f, 8.4f}, {1.7f, 3.0f, 0.5f}, 0.05f), PORTA);
        { S q; q.p = p - V{25.0f, g, 0.0f};                                         // la torre dell'acqua sulle sue gambe
          for (float x : {-1.0f, 1.0f}) for (float z : {-1.0f, 1.0f}) s.u(q.asta({x * 5.0f, 0, z * 4.0f}, {x * 3.6f, 19.0f, z * 3.0f}, 0.42f), METALLO);
          for (float y : {6.0f, 12.5f}) for (float z : {-1.0f, 1.0f}) { const float w = 5.0f - 0.074f * y; s.u(q.cassa({0, y, z * (4.0f - 0.05f * y)}, {w, 0.25f, 0.25f}, 0.05f), METALLO); s.u(q.asta({-w, y - 6.0f, z * 3.8f}, {w - 0.4f, y, z * 3.6f}, 0.16f), METALLO); }
          s.u(q.tornio({{0, 17.2f}, {3.0f, 17.8f}, {5.6f, 20.0f}, {5.6f, 29.0f}, {0, 29.0f}}), METALLO), s.u(q.tornio({{0, 28.8f}, {6.3f, 28.8f}, {0, 33.6f}}), TEGOLA); for (float y : {20.6f, 24.6f, 28.2f}) s.u(q.cily({0, y, 0}, 0.3f, 5.8f, 0.1f), RAME_);
          s.u(q.cily({0, 9.0f, 0}, 9.0f, 0.8f, 0.1f), RAME_), s.u(q.asta({6.2f, 0, 2.4f}, {5.8f, 28.0f, 2.4f}, 0.18f), METALLO); s.u(q.palla({0, 34.0f, 0}, 0.5f), FUSO); }
        s.u(std::min(s.asta({12.0f, g + 2.6f, 4.0f}, {21.0f, g + 2.6f, 2.0f}, 1.0f), s.asta({21.0f, g + 2.6f, 2.0f}, {25.0f, g + 2.6f, 0.0f}, 1.0f)), RAME_); s.u(s.cilx({16.0f, g + 2.6f, 3.1f}, 0.35f, 1.5f, 0.1f), METALLO);
        s.u(s.cassa({-28.5f, g + 2.6f, 5.0f}, {7.5f, 4.6f, 2.2f}, 0.1f), SASSO), s.merli({-28.5f, g + 7.8f, 5.0f}, {7.5f, 0, 2.2f}, 2.4f, SASSO);       // la chiusa con le sue due paratoie
        for (float x : {-31.6f, -25.4f}) s.via(s.cassa({x, g + 1.8f, 7.4f}, {1.9f, 2.9f, 1.6f}, 0.05f)), s.u(s.cassa({x, g + 2.6f, 6.0f}, {1.9f, 2.2f, 0.25f}, 0.05f), METALLO), s.u(s.asta({x, g + 5.0f, 7.4f}, {x, g + 10.6f, 7.4f}, 0.22f), METALLO), s.u(s.anelloz({x, g + 9.8f, 7.5f}, 1.2f, 0.28f), RAME_);
        s.abete({-37.0f, g, 0.0f}, 11.0f), s.abete({36.5f, g, 3.0f}, 9.5f), s.abete({-21.0f, g, -7.0f}, 14.0f);
    } else if (quale == 4) {
        // la stazione: il fabbricato con la torre dell'orologio, la grande tettoia di ferro e vetro, un treno che sbuffa sul binario davanti
        s.u(s.cassa({-22.0f, g + 5.0f, -1.0f}, {12.0f, 5.6f, 4.6f}, 0.1f), MATTONE_), s.u(s.cassa({-22.0f, g + 10.8f, -1.0f}, {12.7f, 0.5f, 5.2f}, 0.1f), SASSO); { const float y = p.y - g - 11.2f; s.u(std::max(std::max(std::abs(p.z + 1.0f) * 0.62f + y * 0.78f - 3.3f, -y), std::abs(p.x + 22.0f) - 12.0f), TEGOLA); }
        for (int i = 0; i < 5; ++i) { const float x = -31.6f + 4.0f * static_cast<float>(i) + (i > 2 ? 3.2f : 0.0f); for (float y : {3.4f, 8.0f}) s.u(s.cassa({x, g + y, 3.6f}, {0.95f, 1.35f, 0.35f}, 0.05f), VETRO), s.u(s.cassa({x, g + y - 1.7f, 3.8f}, {1.3f, 0.25f, 0.5f}, 0.05f), SASSO), s.u(s.cassa({x, g + y, 3.95f}, {0.12f, 1.3f, 0.12f}, 0.02f), SCURO); }
        s.u(s.cassa({-19.4f, g + 11.0f, 1.0f}, {3.5f, 11.6f, 3.5f}, 0.1f), MATTONE_), s.u(s.cassa({-19.4f, g + 22.8f, 1.0f}, {4.2f, 0.6f, 4.2f}, 0.1f), SASSO), s.u(s.cassa({-19.4f, g + 13.4f, 1.0f}, {3.9f, 0.4f, 3.9f}, 0.1f), SASSO); { const V q = p - V{-19.4f, g + 23.4f, 1.0f}; s.u(std::max((std::max(std::abs(q.x), std::abs(q.z)) + q.y * 0.42f - 3.9f) * 0.85f, -q.y), TEGOLA); }
        s.u(s.asta({-19.4f, g + 32.0f, 1.0f}, {-19.4f, g + 36.0f, 1.0f}, 0.18f), METALLO), s.u(s.palla({-19.4f, g + 33.2f, 1.0f}, 0.5f), RAME_);
        s.u(s.cilz({-19.4f, g + 18.4f, 4.5f}, 0.3f, 2.5f, 0.05f), SMALTO), s.u(s.anelloz({-19.4f, g + 18.4f, 4.8f}, 2.6f, 0.32f), RAME_), s.u(s.asta({-19.4f, g + 18.4f, 4.95f}, {-20.2f, g + 20.1f, 4.95f}, 0.20f), SCURO), s.u(s.asta({-19.4f, g + 18.4f, 4.95f}, {-19.4f, g + 19.7f, 4.95f}, 0.24f), SCURO);
        s.u(s.cassa({-19.4f, g + 2.8f, 4.6f}, {1.6f, 3.0f, 0.4f}, 0.05f), PORTA);
        { const V c{8.0f, g + 1.6f, -2.0f}; const float r = std::hypot(p.x - c.x, (p.y - c.y) * 1.18f), arco = std::abs(std::remainder(p.z, 3.4f));      // la tettoia: un arco di vetri fra costole di ferro, aperta davanti
          s.u(std::max(std::max(std::abs(r - 16.0f) - 0.35f, std::abs(p.z + 2.0f) - 7.0f), c.y - p.y) * 0.8f, std::abs(std::remainder(std::atan2(p.y - c.y, p.x - c.x), 0.26f)) * 16.0f < 0.30f || arco < 0.3f ? METALLO : ACQUA_);
          for (float z : {-9.0f, 5.0f}) s.u(std::max(std::max(std::abs(r - 16.0f) - 0.7f, std::abs(p.z - z) - 0.4f), c.y - p.y) * 0.8f, METALLO);
          s.u(std::max(std::max(r - 15.6f, std::abs(p.z + 8.6f) - 0.25f), c.y + 5.0f - p.y) * 0.8f, std::abs(std::remainder(p.x, 2.6f)) < 0.18f || std::abs(std::remainder(p.y, 2.4f)) < 0.15f ? SCURO : VETRO);      // il finestrone in fondo, illuminato
          for (float x : {-8.0f, 24.0f}) s.u(s.cassa({x, g + 1.4f, -2.0f}, {0.9f, 2.2f, 7.2f}, 0.1f), SASSO);
          for (int i = 0; i < 5; ++i) { const float a = 0.52f + 0.52f * static_cast<float>(i); s.u(s.asta({c.x, c.y + 5.0f, 5.0f}, {c.x + 15.8f * std::cos(a), c.y + 13.3f * std::sin(a), 5.0f}, 0.18f), METALLO); } s.u(s.asta({c.x - 14.6f, c.y + 5.0f, 5.0f}, {c.x + 14.6f, c.y + 5.0f, 5.0f}, 0.24f), METALLO); }
        s.u(s.cassa({10.0f, g + 0.4f, 1.0f}, {24.0f, 1.0f, 2.6f}, 0.1f), SASSO); for (float z : {6.4f, 9.8f}) s.u(s.cassa({0.0f, g + 0.7f, z}, {60.0f, 0.2f, 0.2f}, 0.05f), METALLO); s.u(s.cassa({std::round(p.x / 2.2f) * 2.2f, g + 0.3f, 8.1f}, {0.5f, 0.3f, 2.7f}, 0.05f), LEGNO);
        trenino(s, {4.0f, g + 0.9f, 8.1f}, 1.0f); carrozza(s, {17.0f, g + 0.9f, 8.1f}, 1.0f); carrozza(s, {29.0f, g + 0.9f, 8.1f}, 1.0f);
        for (int i = 0; i < 6; ++i) { const float k = static_cast<float>(i); s.u((s.palla({0.4f + 1.3f * k + 0.5f * std::sin(k * 2.0f), g + 10.4f + 1.9f * k, 8.1f - 0.4f * k}, 0.8f + 0.34f * k) - 0.5f * (rumore(p * 0.9f) - 0.5f)) * 0.8f, NEVE); }
        s.u(s.asta({-9.4f, g, 9.0f}, {-9.4f, g + 11.0f, 9.0f}, 0.25f), METALLO), s.u(s.cassa({-9.4f, g + 11.0f, 9.0f}, {0.9f, 1.7f, 0.4f}, 0.2f), SCURO), s.u(s.palla({-9.4f, g + 10.2f, 9.3f}, 0.55f), FUSO);
        s.abete({-37.0f, g, -1.0f}, 12.0f), s.abete({38.0f, g, -3.0f}, 13.0f), s.abete({33.5f, g, -7.0f}, 10.0f);
    } else {
        for (int k = 0; k < 4; ++k) {                                               // capannone a shed: il lato vetrato e' acceso
            const float x = -28.0f + 7.4f * static_cast<float>(k), y = p.y - g - 11.0f, q = p.x - x;
            s.u(std::max(std::max(std::abs(q) - 3.75f, std::abs(p.z + 0.5f) - 7.5f), std::max(-y - 0.5f, (y - 5.6f + (q + 3.75f) * 0.74f) * 0.80f)), TEGOLA), s.u(s.cassa({x - 3.72f, g + 13.6f, -0.5f}, {0.22f, 1.9f, 6.8f}, 0.05f), VETRO);
        }
        s.u(s.cassa({-17.0f, g + 5.4f, -0.5f}, {15.0f, 5.9f, 7.6f}, 0.1f), MATTONE_), s.u(s.cassa({-17.0f, g + 11.0f, -0.5f}, {15.5f, 0.5f, 8.1f}, 0.1f), SASSO);
        for (int k = 0; k < 7; ++k) s.u(s.cassa({-31.0f + 4.65f * static_cast<float>(k), g + 5.4f, 7.2f}, {0.6f, 5.9f, 0.7f}, 0.1f), MATTONE_);          // lesene
        s.via(s.cassa({-10.0f, g + 2.8f, 8.0f}, {2.0f, 3.8f, 1.6f}, 0.05f)), s.u(s.cassa({-10.0f, g + 3.0f, 5.9f}, {2.0f, 3.8f, 0.4f}, 0.05f), FUSO);
        for (const V c : {V{6.0f, 38.0f, -4.0f}, V{13.0f, 32.0f, -2.0f}}) {         // ciminiere
            const float y = p.y - g; s.u(std::max(std::hypot(p.x - c.x, p.z - c.z) - (2.9f - 0.036f * y), std::max(-y, y - c.y)) * 0.95f, MATTONE_);
            for (float q : {0.80f, 0.97f}) s.u(s.cily({c.x, g + c.y * q, c.z}, 0.7f, 2.95f - 0.036f * c.y * q, 0.15f), SASSO); s.u(s.cily({c.x, g + c.y + 0.2f, c.z}, 0.3f, 1.1f, 0.1f), FUSO); s.u(s.cassa({c.x, g + 2.0f, c.z}, {3.4f, 2.4f, 3.4f}, 0.2f), MATTONE_);
        }
        { S q; q.p = p - V{24.0f, g, 1.0f}; s.u(q.tornio({{0, 0}, {5.0f, 0}, {5.6f, 7.0f}, {4.2f, 9.5f}, {3.2f, 19.0f}, {3.9f, 21.0f}, {2.2f, 23.0f}, {0, 23.0f}}), METALLO); for (float y : {3.0f, 7.2f, 11.5f, 16.0f}) s.u(q.cily({0, y, 0}, 0.35f, (y < 8 ? 5.7f : 4.6f - 0.06f * y), 0.1f), RAME_);      // altoforno
          s.u(std::min(q.asta({2.0f, 22.0f, 0}, {8.5f, 17.0f, 0}, 0.9f), q.asta({8.5f, 17.0f, 0}, {8.5f, 3.0f, 0}, 0.9f)), METALLO), s.u(q.cily({8.5f, 4.0f, 0}, 4.5f, 2.1f, 0.3f), METALLO), s.u(q.asta({-3.0f, 20.0f, 1.0f}, {-14.0f, 11.0f, 3.0f}, 0.75f), RAME_); s.u(q.cassa({0, 1.6f, 5.0f}, {1.5f, 1.4f, 0.9f}, 0.1f), FUSO); }
        s.abete({-36.0f, g, 2.0f}, 9.0f), s.abete({36.0f, g, -2.0f}, 11.0f);
    }
    return s;
}
// finestre accese sul castello, porte, e' tutto dipinto: colori e giunti secondo la faccia
static void dipingi(int quale, V p, V n, int& m, float& v, bool& caldo) {
    const bool lato = std::abs(n.x) > std::abs(n.z); const float u = lato ? p.z : p.x; const bool sopra = p.y > altezza(p.x, p.z, quale) - 1.0f;
    auto conci = [&](float w, float h, float giunto, float vario) {
        const float r = std::floor(p.y / h), x = u / w + 0.5f * std::fmod(std::abs(r), 2.0f), k = caso(static_cast<int>(std::floor(x)), static_cast<int>(r), lato ? 5 : 2);
        v *= 1.0f + vario * (k - 0.5f); if (p.y / h - r < giunto || (x - std::floor(x)) * w / h < giunto) v *= 0.66f; else if (p.y / h - r > 1.0f - giunto) v *= 1.14f;
    };
    if (m == SASSO && n.y < 0.75f) conci(1.75f, 1.0f, 0.24f, 0.42f);
    if (m == MATTONE_ && n.y < 0.75f) conci(1.25f, 0.62f, 0.38f, 0.45f);
    if (m == CEMENTO_) { if (std::abs(std::remainder(p.y, 1.9f)) < 0.13f) v *= 0.80f; const float c = rumore({u * 0.35f, p.y * 0.12f, 4}); if (c > 0.64f && n.y < 0.5f) v *= 0.80f; if (rumore(p * 0.8f) > 0.80f) v *= 0.72f; }
    if (m == TEGOLA) { const float r = std::floor(p.y / 0.8f); if (p.y / 0.8f - r < 0.28f) v *= 0.62f; v *= 0.85f + 0.3f * caso(static_cast<int>(std::floor(u / 0.8f + 0.5f * std::fmod(std::abs(r), 2.0f))), static_cast<int>(r), 3); }
    if (m == METALLO && std::abs(std::remainder(p.y, 2.4f)) < 0.13f) v *= 0.72f;
    if (m == LEGNO && std::abs(std::remainder(u, 0.7f)) < 0.11f) v *= 0.70f;
    if (m == PORTA) { if (quale == 1) { const bool giallo = std::fmod(p.x + p.y + 200.0f, 3.2f) < 1.6f && (p.y < SUOLO + 2.0f || p.y > SUOLO + 7.2f); m = giallo ? RAME_ : METALLO; if (std::abs(std::remainder(p.x, 2.0f)) < 0.13f) v *= 0.7f; } else { m = LEGNO; if (std::abs(std::remainder(p.x, 0.8f)) < 0.12f || std::abs(std::remainder(p.y, 2.0f)) < 0.2f) v *= 0.55f; } }
    if (m == TERRENO) {
        if (p.z > TAGLIO - 0.4f && n.z > 0.5f) {                                    // la faccia del taglio: strati, sassi, radici
            const float y = p.y + 2.2f * (onda(p.x, 3, 4) - 0.5f), prof = altezza(p.x, p.z, quale) - y; v = 0.50f;
            if (prof < 1.3f) v = 0.30f; else if (prof < 6.0f) v = 0.46f; else if (prof < 12.0f) v = 0.40f, m = prof > 9.5f ? ROCCIA : TERRENO; else m = ROCCIA, v = 0.34f;
            if (p.y < 1.0f) v *= std::max(0.42f, 1.0f + (p.y - 1.0f) * 0.045f);
            if (std::abs(prof - 1.3f) < 0.16f || std::abs(prof - 6.0f) < 0.16f || std::abs(prof - 9.5f) < 0.16f) v *= 0.55f;
            const float s = rumore({p.x * 0.55f, p.y * 0.8f, 11}); if (s > 0.76f) v *= 1.45f; else if (s > 0.71f) v *= 0.62f;
            const float g = std::abs(p.x) > 33.0f ? 0.5f : rumore({p.x * 0.25f, p.y * 1.5f, 5}); if (g > 0.70f) v *= 0.80f;
            if (prof < 5.0f && prof > 0.8f && std::abs(std::remainder(p.x + 0.8f * std::sin(p.y * 1.3f), 7.3f)) < 0.13f) v *= 0.55f;
        } else if (n.y > 0.55f) m = NEVE;
    }
    if (m == ROCCIA && sopra && n.y < 0.72f) { const float r = rumore({p.x * 0.5f + p.y * 0.3f, p.y * 0.22f, p.z * 0.5f}); v *= r > 0.62f ? 1.22f : r < 0.36f ? 0.66f : 1.0f; }
    if (sopra && n.y > 0.72f && p.y > SUOLO - 1.0f && (m == SASSO || m == ROCCIA || m == CEMENTO_ || m == TEGOLA || m == MATTONE_ || m == LEGNO) ) m = NEVE, v += 0.10f;
    if (sopra && m == TEGOLA && rumore({p.x * 0.4f, p.y * 0.5f, p.z * 0.4f}) > 0.60f) m = NEVE, v = v * 0.8f + 0.1f;
    if (m == ABETE && n.y > 0.25f && rumore(p * 1.2f) > 0.46f) m = NEVE, v = v * 0.7f + 0.1f;
    if (quale == 0 && m == SASSO && sopra && n.y < 0.4f) {                          // finestre ad arco: alcune accese
        const float gx = std::floor(u / 3.6f), gy = std::floor((p.y - SUOLO - 10.0f) / 5.2f), fx = u / 3.6f - gx - 0.5f, fy = (p.y - SUOLO - 10.0f) / 5.2f - gy - 0.45f; const float sorte = caso(static_cast<int>(gx), static_cast<int>(gy), lato ? 3 : 8);
        if (gy >= 0 && sorte > 0.42f && n.z + n.x > 0.2f) { const float x = fx * 3.6f, y = fy * 5.2f, w = 0.52f; const bool dentro = std::abs(x) < w && y > -1.1f && y < 0.7f + std::sqrt(std::max(0.0f, w * w - x * x)); const bool telaio = std::abs(x) < w + 0.34f && y > -1.45f && y < 1.05f + std::sqrt(std::max(0.0f, (w + 0.3f) * (w + 0.3f) - x * x));
            if (dentro) { if (sorte > 0.60f) m = VETRO, v = std::abs(x) < 0.12f || std::abs(y - 0.1f) < 0.12f ? 0.35f : 0.62f + 0.25f * (0.5f - fy); else m = SCURO, v = 0.10f; } else if (telaio) v = v * 0.9f + 0.16f; else if (sorte > 0.60f && std::hypot(x, y * 0.8f) < 1.15f && y < 0.3f) caldo = true; }
    }
    if (quale == 2 && m == MATTONE_ && sopra && n.z > 0.5f && p.x < -2.0f && p.y < SUOLO + 10.0f) {      // finestroni del capannone
        const float x = std::remainder(p.x + 28.7f, 4.65f), y = p.y - SUOLO - 5.6f; if (std::abs(x) < 1.35f && std::abs(y) < 2.7f && std::abs(p.x + 10.0f) > 2.6f) { const bool ferro = std::abs(std::remainder(x, 0.9f)) < 0.10f || std::abs(std::remainder(y, 1.35f)) < 0.11f; m = ferro ? SCURO : VETRO; v = ferro ? 0.2f : 0.45f + 0.5f * caso(static_cast<int>(std::floor(p.x / 0.9f)), static_cast<int>(std::floor(y / 1.35f)), 6); }
    }
}
static bool sala(V p, int quale) { for (const Sala& q : SALE[quale]) if (p.x > q.x0 - 0.2f && p.x < q.x1 + 0.2f && p.y > q.y0 - 0.2f && p.y < q.y1 + 0.2f && p.y < altezza(p.x, p.z, quale) - 0.5f && p.z < TAGLIO - 0.1f) return true; return false; }
static void riga(int quale, int y, std::vector<std::uint8_t>& out) {
    const V avanti{0, -std::sin(CHINO), -std::cos(CHINO)}, su{0, std::cos(CHINO), -std::sin(CHINO)}, luce = norm({-0.62f, 0.62f, 0.48f});
    for (int x = 0; x < L; ++x) {
        std::array<float, 128> peso{}, tono{};
        for (int g = 0; g < 4; ++g) {
            const float px = (static_cast<float>(x) + 0.25f + 0.5f * static_cast<float>(g & 1) - L * 0.5f) / Q, py = (static_cast<float>(A - SOTTO - y) - 0.25f - 0.5f * static_cast<float>(g >> 1)) / Q;
            // al piano del taglio le ordinate valgono quelle vere
            const V o = V{px, 0, 0} + su * (py * std::cos(CHINO) - TAGLIO * std::sin(CHINO) * -1.0f * 0.0f) + V{0, py * std::sin(CHINO) * std::sin(CHINO), 0} + V{0, 0, TAGLIO} - avanti * 40.0f + V{0, 0, py * std::sin(CHINO) * std::cos(CHINO)};
            float t = 0; Q3 c; bool preso = false;
            for (int i = 0; i < 220 && t < 110.0f; ++i) { c = mondo(o + avanti * t, quale); if (c.d < 0.02f) { preso = true; break; } t += std::max(0.02f, c.d * 0.8f); }
            const V p = o + avanti * t; if (!preso) { peso[0] += 1; continue; }
            const float h = 0.06f; const auto f = [&](V q) { return mondo(q, quale).d; };
            const V n = norm({f(p + V{h, 0, 0}) - f(p - V{h, 0, 0}), f(p + V{0, h, 0}) - f(p - V{0, h, 0}), f(p + V{0, 0, h}) - f(p - V{0, 0, h})});
            int m = c.m; bool caldo = false; const bool dentro = sala(p, quale); float buio = 0, v;
            for (int i = 1; i <= 4; ++i) { const float q = 0.45f * static_cast<float>(i * i); buio += std::max(0.0f, q - f(p + n * q)) / q * (0.42f / static_cast<float>(i)); }
            if (dentro) {                                                           // sotto terra la luce viene dalle lampade, o dal metallo fuso
                static constexpr float LAMPADE[5][4] = {{-21, 9, 17, 26.5f}, {-19, -9, 16, 26}, {13, 24, -18, -23}, {-24, -16, 16.5f, 29}, {-24.5f, -15.5f, 12, 29}}; float l = 0;
                for (int i = 0; i < 4; ++i) { const float lx = LAMPADE[quale][i]; const V q{lx, quale == 2 && i > 1 ? 5.5f : 13.4f, 5}; const V d = q - p; const float r = len(d); l += (0.35f + 0.65f * std::max(0.0f, dot(n, d * (1.0f / std::max(0.1f, r))))) * 1.0f / (1.0f + r * r * 0.018f); }
                v = 0.10f + 0.62f * l, caldo = true;
            } else {
                float ombra = 1; for (float q = 0.6f; q < 40.0f;) { const float e = f(p + n * 0.12f + luce * q); ombra = std::min(ombra, 7.0f * e / q); if (ombra < 0.02f) break; q += std::max(0.4f, e); }
                v = 0.10f + 0.62f * std::max(0.0f, dot(n, luce)) * (0.15f + 0.85f * cl(ombra, 0, 1)) + 0.15f * (0.5f + 0.5f * n.y);
            }
            v *= 1.0f - cl(buio, 0, 0.7f);
            if (m == VETRO) v = 0.72f + 0.2f * n.z; if (m == FUSO) v = 0.62f + 0.35f * rumore(p * 1.4f); if (m == VERDE_) v = 0.35f + 0.5f * std::max(0.0f, n.z) - 0.2f * std::abs(n.x) + 0.15f * (rumore(p * 1.1f) - 0.5f);
            if (m == ACQUA_) v = n.y > 0.6f ? 0.78f + 0.3f * (rumore({p.x * 0.9f, 1, p.z * 2.4f}) - 0.5f) : 0.46f + 0.05f * (p.y - 4.6f) + (rumore({p.x * 0.5f, p.y * 1.8f, 3}) > 0.66f ? 0.10f : 0.0f);
            dipingi(quale, p, n, m, v, caldo);
            if (quale == 2 && !dentro && m != VETRO && m != FUSO) { const float r = std::min(std::hypot(p.x + 10.0f, (p.y - SUOLO - 1.0f) * 1.6f), std::hypot(p.x - 24.0f, (p.y - SUOLO - 1.5f) * 1.4f)); if (r < 5.0f && p.z > 4.0f) caldo = true, v = v * 0.8f + 0.42f * (1.0f - r / 5.0f); }
            if (m == VETRO || m == FUSO || m == VERDE_ || m == ACQUA_) caldo = false;
            const std::size_t k = static_cast<std::size_t>(m + (caldo ? 64 : 0)); peso[k] += 1, tono[k] += cl(v, 0, 1);
        }
        std::size_t w = 0; for (std::size_t i = 1; i < 128; ++i) if (peso[i] > peso[w]) w = i; if (!w || peso[0] >= 3) continue;
        const std::size_t q = static_cast<std::size_t>(y * L + x) * 2; out[q] = static_cast<std::uint8_t>(w), out[q + 1] = static_cast<std::uint8_t>(tono[w] / peso[w] * 255.0f);
    }
}
// Le insegne dei piani: un oggetto ciascuna, visto di tre quarti
static Q3 insegna(V p, int k) {
    Q3 s; s.p = p;
    if (k == 0) {                                                                   // guarnigione: un elmetto
        const float y = p.y + 0.6f; const float r = std::hypot(p.x * 0.96f, p.z);
        s.u(std::max(std::abs(s.uovo({0, -0.6f, 0}, {3.5f, 3.7f, 3.9f})) - 0.18f, -y - 0.9f - 0.25f * std::cos(std::atan2(p.x, p.z) * 2.0f)), PANNO_);
        s.u(std::max(std::abs(r - 4.0f + y * 0.45f) - 0.35f, std::abs(y + 1.0f + 0.35f * std::cos(std::atan2(p.x, p.z) * 2.0f)) - 0.28f), PANNO_);
        for (float x : {-3.3f, 3.3f}) s.u(s.palla({x, 0.3f, 0.9f}, 0.32f), METALLO); s.u(s.asta({-3.1f, -1.4f, 0.5f}, {-1.2f, -4.2f, 1.6f}, 0.22f), LEGNO), s.u(s.asta({3.1f, -1.4f, 0.5f}, {-1.2f, -4.2f, 1.6f}, 0.22f), LEGNO);
    } else if (k == 1) {                                                            // arsenale: tre colpi in piedi
        for (int i = 0; i < 3; ++i) { S q; q.p = p - V{-2.7f + 2.7f * static_cast<float>(i), -4.4f, i == 1 ? 1.2f : 0.0f}; s.u(q.tornio({{0, 0}, {1.25f, 0}, {1.25f, 0.5f}, {1.0f, 0.7f}, {1.15f, 1.0f}, {1.05f, 5.2f}, {0.72f, 6.0f}, {0, 6.0f}}), DENARO), s.u(q.tornio({{0, 5.8f}, {0.70f, 5.8f}, {0.66f, 7.0f}, {0.30f, 8.4f}, {0, 8.7f}}), RAME_); }
    } else if (k == 2) {                                                            // corsia: la cassetta
        s.u(s.cassa({0, -0.6f, 0}, {4.0f, 3.0f, 1.8f}, 0.35f), SMALTO), s.u(s.cassa({0, -0.4f, 1.8f}, {0.62f, 1.9f, 0.12f}, 0.02f), VERDE_), s.u(s.cassa({0, -0.4f, 1.8f}, {1.9f, 0.62f, 0.12f}, 0.02f), VERDE_);
        s.u(std::max(std::abs(std::hypot(p.x, p.y - 2.6f) - 1.3f) - 0.28f, std::max(std::abs(p.z) - 0.35f, 2.4f - p.y)), METALLO); for (float x : {-2.6f, 2.6f}) s.u(s.cassa({x, 1.7f, 1.85f}, {0.45f, 0.6f, 0.15f}, 0.05f), METALLO);
    } else if (k == 3) {                                                            // caveau: la cassaforte socchiusa
        s.u(s.cassa({0, 0, 0}, {3.8f, 4.0f, 2.6f}, 0.3f), METALLO), s.u(s.cassa({0, 0, 2.6f}, {3.1f, 3.3f, 0.3f}, 0.15f), SPENTO);
        s.u(s.cilz({0.4f, 0.2f, 3.1f}, 0.35f, 1.25f, 0.1f), METALLO); for (int i = 0; i < 3; ++i) { const float a = 0.4f + static_cast<float>(i) * PI / 3; s.u(s.asta({0.4f + 1.9f * std::cos(a), 0.2f + 1.9f * std::sin(a), 3.4f}, {0.4f - 1.9f * std::cos(a), 0.2f - 1.9f * std::sin(a), 3.4f}, 0.2f), DENARO); }
        s.u(s.palla({0.4f, 0.2f, 3.5f}, 0.55f), DENARO); for (float y : {-2.4f, 2.4f}) s.u(s.cily({-3.3f, y, 2.9f}, 0.7f, 0.35f, 0.05f), DENARO); for (float x : {-2.9f, 2.9f}) s.u(s.cassa({x, -4.3f, 0.8f}, {0.7f, 0.5f, 1.4f}, 0.1f), SCURO);
    } else if (k == 4) {                                                            // luci spente: la lampadina
        S q; q.p = p - V{0, -4.4f, 0}; s.u(q.tornio({{0, 0}, {1.6f, 0.5f}, {2.75f, 2.0f}, {2.9f, 3.4f}, {2.3f, 4.8f}, {1.25f, 6.1f}, {1.15f, 6.6f}, {0, 6.6f}}), SPENTO);
        s.u(q.cily({0, 7.4f, 0}, 0.9f, 1.25f + 0.14f * std::sin(p.y * 7.0f), 0.1f), DENARO), s.u(q.cily({0, 8.5f, 0}, 0.3f, 0.7f, 0.1f), SCURO);
    } else if (k == 5) {                                                            // comando: un berretto con la visiera
        const float g = p.y * 0.97f + p.z * 0.24f, z = p.z * 0.97f - p.y * 0.24f; const float r = std::hypot(p.x * 0.92f, z);
        s.u(std::max(r - 3.1f, std::abs(g + 0.6f) - 1.1f) , SCURO), s.u(std::hypot(std::max(0.0f, r - 3.6f), (g - 1.7f - 0.25f * std::max(0.0f, z)) * 0.9f) - 0.85f, PANNO_), s.u(std::max(r - 3.25f, std::abs(g - 0.55f) - 0.16f), DENARO);
        s.u(std::max(std::hypot(p.x, z - 1.3f) - 3.3f, std::max(std::abs(g + 1.5f + (z - 2.0f) * 0.35f) - 0.2f, 1.6f - z)), SCURO); 
        { const float a = std::abs(std::hypot(p.x, z) - 3.2f) - 0.22f; s.u(std::max(a, std::max(std::abs(g + 1.05f) - 0.2f, 1.0f - z)), DENARO); } s.u(s.palla({0, 0.55f - 0.7f, 3.35f}, 0.5f), DENARO);
    } else {                                                                        // bottega: monete
        for (int i = 0; i < 6; ++i) s.u(s.cily({-1.6f + 0.18f * std::sin(static_cast<float>(i) * 2.0f), -3.8f + 1.05f * static_cast<float>(i), 0.12f * std::cos(static_cast<float>(i) * 3.0f)}, 0.42f, 2.2f, 0.12f), DENARO);
        for (int i = 0; i < 3; ++i) s.u(s.cily({2.5f + 0.15f * std::sin(static_cast<float>(i) * 4.0f), -3.8f + 1.05f * static_cast<float>(i), 1.4f}, 0.42f, 2.1f, 0.12f), DENARO); { const float a = 0.5f; const V q{p.x - 2.4f, (p.y - 0.8f) * std::cos(a) + (p.z - 1.2f) * std::sin(a), (p.z - 1.2f) * std::cos(a) - (p.y - 0.8f) * std::sin(a)}; s.u(std::max(std::hypot(q.x, q.y) - 2.0f, std::abs(q.z) - 0.35f), DENARO); }
    }
    return s;
}
static void riga_insegne(int y, std::vector<std::uint8_t>& out) {
    const float gx = -0.45f, gy = 0.34f; const V avanti = norm({-std::sin(gx) * -1.0f * std::cos(gy), -std::sin(gy), -std::cos(gx) * std::cos(gy)}), dx = norm({-avanti.z, 0, avanti.x}), su{dx.y * avanti.z - dx.z * avanti.y, dx.z * avanti.x - dx.x * avanti.z, dx.x * avanti.y - dx.y * avanti.x};
    const V luce = norm(dx * -0.55f + su * 0.72f - avanti * 0.55f); const int k = y / TARGA;
    for (int x = 0; x < TARGA; ++x) {
        std::array<float, 128> peso{}, tono{};
        for (int g = 0; g < 9; ++g) {
            const float px = (static_cast<float>(x) + (static_cast<float>(g % 3) + 0.5f) / 3.0f - TARGA * 0.5f) / 3.75f, py = (TARGA * 0.5f - static_cast<float>(y % TARGA) - (static_cast<float>(g / 3) + 0.5f) / 3.0f) / 3.75f;
            const V o = dx * px + su * py - avanti * 20.0f; float t = 0; Q3 c; bool preso = false;
            for (int i = 0; i < 160 && t < 40.0f; ++i) { c = insegna(o + avanti * t, k); if (c.d < 0.01f) { preso = true; break; } t += std::max(0.01f, c.d * 0.7f); }
            if (!preso) { peso[0] += 1; continue; }
            const V p = o + avanti * t; const float h = 0.04f; const auto f = [&](V q) { return insegna(q, k).d; };
            const V n = norm({f(p + V{h, 0, 0}) - f(p - V{h, 0, 0}), f(p + V{0, h, 0}) - f(p - V{0, h, 0}), f(p + V{0, 0, h}) - f(p - V{0, 0, h})}); float buio = 0; for (int i = 1; i <= 3; ++i) { const float q = 0.3f * static_cast<float>(i * i); buio += std::max(0.0f, q - f(p + n * q)) / q * (0.45f / static_cast<float>(i)); }
            const float sp = std::pow(std::max(0.0f, dot(n, norm(luce - avanti))), 24.0f); float v = (0.16f + 0.72f * std::max(0.0f, dot(n, luce)) + 0.10f * n.y) * (1.0f - cl(buio, 0, 0.7f)); if (c.m == DENARO || c.m == METALLO || c.m == SPENTO || c.m == RAME_ || c.m == SCURO) v += 0.55f * sp;
            if (static_cast<int>(c.m) == SPENTO && k == 4) v = 0.12f + 0.5f * std::pow(1.0f - std::abs(dot(n, avanti)), 1.6f) + 0.8f * sp + (std::abs(p.y + 1.4f - 0.5f * std::sin(p.x * 5.0f)) < 0.2f && std::abs(p.x) < 1.2f ? 0.25f : 0.0f);
            const std::size_t m = static_cast<std::size_t>(c.m); peso[m] += 1, tono[m] += cl(v, 0, 1);
        }
        std::size_t w = 0; for (std::size_t i = 1; i < 128; ++i) if (peso[i] > peso[w]) w = i; if (!w || peso[0] >= 5) continue;
        const std::size_t q = static_cast<std::size_t>(y * TARGA + x) * 2; out[q] = static_cast<std::uint8_t>(w), out[q + 1] = static_cast<std::uint8_t>(tono[w] / peso[w] * 255.0f);
    }
}
int main(int n, char** v) {
    if (n < 4) return 2; const int quale = std::atoi(v[3]), righe = quale == 5 ? TARGA * TARGHE : A; std::vector<std::uint8_t> out(static_cast<std::size_t>((quale == 5 ? TARGA : L) * righe * 2)); std::atomic<int> k{0}; std::vector<std::thread> th;
    for (int i = 0; i < std::atoi(v[2]); ++i) th.emplace_back([&] { for (int y; (y = k++) < righe;) if (quale == 5) riga_insegne(y, out); else riga(quale, y, out); }); for (auto& t : th) t.join();
    FILE* f = std::fopen(v[1], "wb"); if (!f) return 1; std::fwrite(out.data(), 1, out.size(), f); return std::fclose(f) ? 1 : 0;
}
