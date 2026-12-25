#include "nucleo/musica.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace officina {

namespace {
constexpr float DUE_PI = 6.28318530718f;
using S = Musica::Strumento;
//                     modula indice retro onda  attacco cala  tiene smorza  cala_i resto_i  vol   lato
constexpr S TAPPETO{   1.003f, 1.1f, 0.10f, 0,   0.60f, 1.50f, 0.75f, 0.90f,  2.0f,  0.60f,  0.10f, -0.35f};      // archi lontani
constexpr S BASSO{     1.0f,   2.6f, 0.25f, 0,   0.004f,0.35f, 0.45f, 0.08f,  0.16f, 0.25f,  0.30f,  0.0f};
constexpr S PULSA{     2.0f,   1.9f, 0.10f, 0,   0.003f,0.12f, 0.10f, 0.05f,  0.07f, 0.15f,  0.20f,  0.10f};       // basso corto, per il sospetto
constexpr S CAMPANA{   3.5f,   1.6f, 0.0f,  0,   0.002f,1.60f, 0.0f,  0.60f,  0.60f, 0.10f,  0.13f,  0.30f};
constexpr S CLAVI{     4.0f,   1.9f, 0.15f, 1,   0.002f,0.45f, 0.08f, 0.12f,  0.20f, 0.20f,  0.12f, -0.25f};       // corda pizzicata
constexpr S OTTONE_{   1.0f,   2.2f, 0.30f, 0,   0.030f,0.40f, 0.65f, 0.12f,  0.50f, 0.55f,  0.15f,  0.22f};
constexpr S ORGANO{    2.0f,   0.9f, 0.05f, 2,   0.020f,0.30f, 0.85f, 0.15f,  0.80f, 0.80f,  0.08f, -0.20f};
constexpr S SOLISTA{   1.0f,   1.7f, 0.40f, 1,   0.008f,0.30f, 0.70f, 0.10f,  0.40f, 0.60f,  0.15f, -0.10f};
constexpr S VIBRA{     4.0f,   0.7f, 0.0f,  0,   0.003f,1.10f, 0.0f,  0.40f,  0.25f, 0.10f,  0.16f,  0.20f};
constexpr S CASSA{     0.5f,   1.2f, 0.0f,  0,   0.001f,0.20f, 0.0f,  0.05f,  0.05f, 0.0f,   0.50f,  0.0f};
constexpr S RULLANTE{  1.6f,   2.0f, 0.5f,  0,   0.001f,0.15f, 0.0f,  0.04f,  0.08f, 0.2f,   0.22f,  0.08f};
constexpr S PIATTO{    1.0f,   0.0f, 0.0f,  0,   0.001f,0.045f,0.0f,  0.02f,  0.05f, 0.0f,   0.085f, 0.35f};
constexpr S LAMIERA{   2.76f,  3.2f, 0.2f,  2,   0.001f,0.28f, 0.0f,  0.10f,  0.12f, 0.1f,   0.15f, -0.40f};       // un colpo di martello

struct Accordo { int radice; bool maggiore; };              // semitoni sopra la tonica
constexpr Accordo i_{0, false}, III{3, true}, iv{5, false}, v_{7, false}, V{7, true}, VI{8, true}, VII{10, true}, II{1, true}, I{0, true}, IV{5, true}, ii{2, false}, vi{9, false};

// Note di melodia come gradi della scala: 1-7, a-g all'ottava sopra, L e l la sensibile, . tiene, - tace. Otto per battuta.
// Bassi, arpeggi e colpi hanno sedici segni per battuta: 1 3 5 dell'accordo, 8 l'ottava, x un colpo, o uno piano, . niente.
struct Partitura {
    float battiti;                                          // al minuto
    int tonica;                                             // nota MIDI della tonica, all'ottava del basso
    bool minore;
    std::array<Accordo, 8> accordi;
    std::array<std::string_view, 8> tema, risposta;         // il canto calmo e quello dello scontro
    std::string_view basso, basso_teso, basso_forte, arpeggio, cassa, rullante, piatto, lamiera, ottoni;
    const S *canto, *arpa;
};
constexpr Partitura PARTITURE[] = {
    {},
    // titolo: il tema, lento
    {72, 38, true, {i_, VI, iv, V, i_, III, iv, V},
     {"5...a.g.", "f...3...", "4...6.5.", "L.....5.", "5...a.b.", "c...b.a.", "g.f.6.4.", "5......."}, {"", "", "", "", "", "", "", ""},
     "1.......5.......", "", "", "1...5...8...5...", "x...............", "", "", "", "", &SOLISTA, &CLAVI},
    // mappa: si ragiona sul tavolo, a luce bassa
    {92, 38, true, {i_, iv, VII, III, VI, iv, V, V},
     {"--5.a.5.", "4..6--4.", "--b.g.4.", "3...5...", "--6.a.f.", "4...6.a.", "L..2..5.", "--------"}, {"", "", "", "", "", "", "", ""},
     "1...3...5...3...", "", "", "", "o.......o.....o.", "", "....x.......x..o", "", "", &VIBRA, &CLAVI},
    // castello: marcia scura di clavicembalo e organo
    {88, 38, true, {i_, i_, VI, V, i_, VII, iv, V},
     {"a...5...", "--3.5...", "f...3.6.", "5...L...", "a...c...", "b...g...", "6.4.f.6.", "5......."}, {"a.ab.a5.", "a.5.3.5.", "f.fg.f3.", "5.L.2.5.", "c.cd.ca.", "b.g.4.g.", "f.6.4.6.", "5.6.L.l."},
     "1...........5...", "1..1..1.1..1..1.", "1.11..111.1158.5", "1.5.8.5.3.5.8.5.", "x.....x.x.......", "....x.......x..x", "x.x.x.x.x.x.x.x.", "", "x.....x.........", &CLAVI, &CLAVI},
    // bunker: freddo, quasi fermo; poi un battito che non smette
    {80, 40, true, {i_, i_, II, i_, VI, i_, II, V},
     {"--5.....", "----3...", "--2.....", "--1.....", "--3...6.", "----5...", "--2...4.", "L......."}, {"5.5.6.5.", "3.5.a.5.", "2.4.6.4.", "5...3...", "6.6.a.6.", "5.a.c.a.", "b.6.4.2.", "L.2.5.L."},
     "1...............", "1...1...1...1...", "1.1.1.1.1.1.1.18", "8.....5.....3...", "x...x...x...x...", "........x.......", "..x...x...x...x.", "", "x...............", &CAMPANA, &CAMPANA},
    // officine: il ritmo lo tengono i martelli
    {108, 43, true, {i_, i_, VI, VII, i_, III, iv, V},
     {"1..3..5.", "--4.3...", "1..3..6.", "--7.5...", "a..5..3.", "--b.a...", "4..6..a.", "L...5..."}, {"a.aa.b.a", "5.3.5...", "f.ff.g.f", "g.b.d...", "e.ed.c.a", "c.b.a.5.", "a.6.a.d.", "l...e.b."},
     "1.....1...5.....", "1..1..1...1..5..", "1.81.18.1.81.158", "", "x..x....x..x....", "....x.......x...", "x.xxx.xxx.xxx.xx", "x.....x...x.....", "x..x..x.........", &OTTONE_, &CLAVI},
    // cisterne: gocce lontane in una volta; poi le pompe, che non sanno andare piano
    {84, 41, true, {i_, iv, i_, VI, i_, II, iv, V},
     {"--a...5.", "----6...", "--5.3...", "----1...", "--a...c.", "----b...", "--6.4...", "L......."}, {"a...c.b.", "a.6.4...", "5.6.5.3.", "1...3...", "a.c.e.c.", "b...6.4.", "4.6.a.b.", "L.d.L.5."},
     "1.........1.....", "1.1...1.5.1...1.", "1.115.1.1.118.5.", "8..5..3...5.....", "x..x......x.....", "....x.......x...", "x..xx..xx..xx.x.", "....x.........x.", "x.......x.......", &VIBRA, &CAMPANA},
    // scalo: le ruote sui giunti dei binari, e un fischio lontano
    {100, 40, true, {i_, i_, iv, i_, VI, III, V, i_},
     {"5.....3.", "--1.....", "6.....4.", "--5.....", "a...6.5.", "3...5...", "L...2...", "1......."}, {"5.a.b.a.", "5.3.1.3.", "6.a.d.a.", "5.6.5.3.", "a.c.f.c.", "b.g.5.3.", "L.2.4.5.", "a...5.5."},
     "1.....1.5.....5.", "1..1.1..5..5.5..", "1.111.11515.5151", "8...5...3...5...", "x..x....x..x....", "....x.......x..x", "x.oxx.oxx.oxx.ox", "", "x.....x.x.......", &OTTONE_, &VIBRA},
    // comando: chi comanda ti sta davanti
    {140, 33, true, {i_, i_, VI, VII, i_, II, iv, V},
     {"a.....b.", "c...a...", "f.....g.", "b...4...", "e.....d.", "b...6...", "d.c.b.a.", "l...5..."}, {"a.ab.c.b", "a.5.a.c.", "f.fg.a.g", "b.g.b.d.", "e.ed.e.g", "f.d.b.6.", "d.c.b.a.", "l.b.d.f."},
     "1.1.1.1.1.1.1.1.", "1.111.111.111.11", "1111811115118115", "1.5.8.5.3.5.8.5.", "x...x...x...x.x.", "....x.......x..x", "x.x.x.x.x.x.x.x.", "x...............", "x..x..x...x.....", &OTTONE_, &ORGANO},
    // uscita: fuori, all'aria
    {74, 38, false, {I, vi, IV, V, I, vi, ii, V},
     {"3...5...", "a...5.6.", "6...4...", "5...2...", "3...5...", "a...b.c.", "b...a.6.", "5......."}, {"", "", "", "", "", "", "", ""},
     "1.......5.......", "", "", "1.3.5.8.5.3.5.8.", "", "", "", "", "", &SOLISTA, &VIBRA}};
static_assert(std::size(PARTITURE) == static_cast<std::size_t>(Brano::QUANTI));

// Una tavola corta e letta senza interpolare: e' la grana di quei chip
struct Tavola {
    std::array<std::array<float, 1024>, 4> onda;
    Tavola() {
        for (std::size_t k = 0; k < 1024; ++k) {
            const float s = std::sin(DUE_PI * (static_cast<float>(k) + 0.5f) / 1024.0f);
            onda[0][k] = s, onda[1][k] = s > 0 ? s : 0, onda[2][k] = std::abs(s), onda[3][k] = k % 512 < 256 ? std::abs(s) : 0;
        }
    }
};
const Tavola& tavola() { static const Tavola t; return t; }
float leggi(int onda, float fase) {
    const float f = fase - std::floor(fase);
    return tavola().onda[static_cast<std::size_t>(onda)][static_cast<std::size_t>(f * 1024.0f) & 1023u];
}
int semitono(char c, bool minore) {                         // dal grado della scala ai semitoni sopra la tonica, o -100
    constexpr int MIN[] = {0, 2, 3, 5, 7, 8, 10}, MAG[] = {0, 2, 4, 5, 7, 9, 11};
    if (c == 'L') return 11;
    if (c == 'l') return 23;
    const int g = c >= '1' && c <= '7' ? c - '1' : c >= 'a' && c <= 'g' ? c - 'a' + 7 : -1;
    return g < 0 ? -100 : (minore ? MIN : MAG)[g % 7] + 12 * (g / 7);
}
int voce_di(char c, const Accordo& a) { return c == '1' ? a.radice : c == '3' ? a.radice + (a.maggiore ? 4 : 3) : c == '5' ? a.radice + 7 : c == '8' ? a.radice + 12 : -100; }
char segno(std::string_view s, int k) { return s.empty() ? '.' : s[static_cast<std::size_t>(k) % s.size()]; }
}  // namespace

const char* nome(Brano b) {
    constexpr const char* n[] = {"silenzio", "titolo", "mappa", "castello", "bunker", "officine", "cisterne", "scalo", "comando", "uscita"};
    return n[static_cast<std::size_t>(b)];
}

Musica::Musica(int frequenza) : hz_(static_cast<float>(frequenza)) { tavola(); }

void Musica::suona(Brano b) { prossimo_ = b; }

void Musica::nota(const Strumento& s, int semitoni, float dura, float forza, int strato, float scivola, int rumore) {
    Voce* v = &voci_[0];
    for (Voce& q : voci_) {                                 // una libera, oppure la piu' vecchia
        if (!q.s) { v = &q; break; }
        if (q.eta > v->eta) v = &q;
    }
    *v = {};
    v->s = &s, v->passo = 440.0f * std::exp2(static_cast<float>(semitoni - 69) / 12.0f) / hz_, v->dura = dura, v->forza = forza, v->strato = strato, v->scivola = scivola, v->rumore = rumore;
}

void Musica::scatto() {
    const Partitura& p = PARTITURE[static_cast<std::size_t>(brano_)];
    const int k = passo_ % 16, bat = passo_ / 16 % 8, giro_ = passo_ / 128;
    if (k == 0) attuale_ = voluta_;                         // gli strati cambiano solo qui
    const float sedicesimo = 15.0f / p.battiti;
    const Accordo& a = p.accordi[static_cast<std::size_t>(bat)];
    if (k == 0) {                                           // il tappeto tiene l'accordo; ogni due giri lascia un poco d'aria
        const int alto = p.tonica + 24;
        if (giro_ % 4 != 3 || attuale_ > 0) for (int s : {a.radice, a.radice + (a.maggiore ? 4 : 3), a.radice + 7}) nota(TAPPETO, alto + (s > 9 ? s - 12 : s), sedicesimo * 15.5f, 1.0f, 0);
    }
    if (const int s = voce_di(segno(p.basso, k), a); s > -100) nota(BASSO, p.tonica + (s > 9 ? s - 12 : s), sedicesimo * 3.0f, 0.85f, 0);
    if (const int s = voce_di(segno(p.basso_teso, k), a); s > -100) nota(PULSA, p.tonica + 12 + (s > 9 ? s - 12 : s), sedicesimo * 0.9f, k % 4 ? 0.7f : 1.0f, 1);
    if (const int s = voce_di(segno(p.basso_forte, k), a); s > -100) nota(BASSO, p.tonica + (s > 14 ? s - 12 : s), sedicesimo * 0.9f, k % 4 ? 0.8f : 1.0f, 2);
    if (const int s = voce_di(segno(p.arpeggio, k), a); s > -100) nota(*p.arpa, p.tonica + 24 + s, sedicesimo * 1.5f, (giro_ + bat) % 2 ? 0.45f : 0.6f, brano_ == Brano::castello ? 1 : 0);
    if (k % 2 == 0) {
        auto canta = [&](const std::array<std::string_view, 8>& t, const Strumento& s, int ottava, int strato, float forza) {
            const std::string_view q = t[static_cast<std::size_t>(bat)];
            const int j = k / 2, n = semitono(segno(q, j), p.minore);
            if (q.empty() || n == -100) return;
            int lunga = 1;
            while (j + lunga < 8 && q[static_cast<std::size_t>(j + lunga)] == '.') ++lunga;
            nota(s, p.tonica + ottava + n, sedicesimo * (2.0f * static_cast<float>(lunga) - 0.4f), forza, strato);
        };
        if (giro_ % 3 != 2 || brano_ == Brano::comando || brano_ == Brano::titolo) canta(p.tema, *p.canto, 24, 0, 0.9f);        // un giro su tre senza canto: la calma respira
        canta(p.risposta, SOLISTA, 24, 3, 0.8f);
    }
    const bool stacco = bat == 7 && k >= 12;                // in fondo al giro i tamburi annunciano il successivo
    if (const char c = segno(p.cassa, k); c == 'x' || c == 'o') nota(CASSA, 36, sedicesimo, c == 'x' ? 1.0f : 0.5f, brano_ == Brano::mappa || brano_ == Brano::titolo ? 0 : 2, 3.0f);
    if (const char c = segno(p.rullante, k); c == 'x' || stacco) if (!p.rullante.empty()) nota(RULLANTE, 55, sedicesimo, c == 'x' ? 1.0f : 0.7f, 2, 0.5f, 1);
    if (const char c = segno(p.piatto, k); c == 'x' || c == 'o') nota(PIATTO, 100, sedicesimo * 0.5f, k % 4 == 2 ? 1.0f : 0.6f, brano_ == Brano::mappa ? 0 : 1, 0, 2);
    if (segno(p.lamiera, k) == 'x') nota(LAMIERA, p.tonica + 43, sedicesimo, 0.8f, brano_ == Brano::officine ? 1 : 2, 0, 3);
    if (segno(p.ottoni, k) == 'x') for (int s : {a.radice, a.radice + 7, a.radice + 12}) nota(OTTONE_, p.tonica + 12 + s, sedicesimo * 1.8f, 0.7f, 2);
    ++passo_;
}

void Musica::rendi(float* fuori, int quadri, float volume) {
    if (brano_ == Brano::silenzio && prossimo_ == Brano::silenzio) return;
    const float dt = 1.0f / hz_;
    const bool sempre = brano_ == Brano::titolo || brano_ == Brano::mappa || brano_ == Brano::uscita;
    for (int i = 0; i < quadri; ++i) {
        if (prossimo_ != brano_) {                          // mezzo secondo per uscire, poi si attacca da capo
            sfuma_ -= dt * 2.0f;
            if (sfuma_ <= 0 || brano_ == Brano::silenzio) {
                brano_ = prossimo_, passo_ = 0, conta_ = 0, sfuma_ = 1, guadagno_ = {1, 0, 0, 0}, attuale_ = voluta_;
                for (Voce& v : voci_) v.s = nullptr;
                if (brano_ == Brano::silenzio) return;
            }
        }
        if (brano_ == Brano::silenzio) return;
        conta_ -= dt;
        if (conta_ <= 0) scatto(), conta_ += 15.0f / PARTITURE[static_cast<std::size_t>(brano_)].battiti;
        for (std::size_t s = 0; s < 4; ++s) {               // la calma arretra un poco quando si combatte
            const int t = sempre ? 0 : attuale_;
            const float meta = s == 0 ? (t >= 2 ? 0.75f : 1.0f) : static_cast<int>(s) <= t ? 1.0f : 0.0f;
            guadagno_[s] += (meta - guadagno_[s]) * dt * (meta > guadagno_[s] ? 9.0f : 1.6f);
        }
        float sx = 0, dx = 0;
        for (Voce& v : voci_) {
            if (!v.s) continue;
            const Strumento& s = *v.s;
            float livello = v.eta < s.attacco ? v.eta / s.attacco : s.tiene + (1.0f - s.tiene) * std::exp(-(v.eta - s.attacco) * 3.0f / s.cala);
            if (v.eta > v.dura && (s.tiene > 0 || s.cala > 0.3f)) livello *= std::max(0.0f, 1.0f - (v.eta - v.dura) / s.smorza);
            if ((v.eta > v.dura + s.smorza && (s.tiene > 0 || s.cala > 0.3f)) || (s.tiene == 0 && v.eta > s.cala * 2.5f)) { v.s = nullptr; continue; }
            float x = 0;
            const float g = guadagno_[static_cast<std::size_t>(v.strato)];
            if (g > 0.002f) {
                const float indice = s.indice * (s.resto_indice + (1.0f - s.resto_indice) * std::exp(-v.eta * 3.0f / s.cala_indice));
                const float m = leggi(0, v.modulo + v.prima * s.retro);
                v.prima = m;
                x = leggi(s.onda, v.fase + m * indice * 0.159f * 1.6f) - (s.onda == 1 ? 0.318f : s.onda == 2 ? 0.637f : s.onda == 3 ? 0.318f : 0.0f);
                if (v.rumore) {
                    grana_ ^= grana_ << 13, grana_ ^= grana_ >> 17, grana_ ^= grana_ << 5;
                    const float r = static_cast<float>(grana_ & 0xffff) / 32768.0f - 1.0f, alto = r - v.uscita;
                    v.uscita = r;
                    x = v.rumore == 1 ? x * 0.5f + r * 0.6f : v.rumore == 2 ? alto * 0.6f : x * 0.85f + alto * 0.12f;
                }
                x *= livello * v.forza * s.volume * g;
            }
            const float tono = v.scivola > 0 ? 1.0f + v.scivola * std::exp(-v.eta * 38.0f) : 1.0f;
            v.fase += v.passo * tono, v.modulo += v.passo * s.modula * tono;
            if (v.fase > 1024.0f) v.fase -= 1024.0f;
            if (v.modulo > 1024.0f) v.modulo -= 1024.0f;
            v.eta += dt;
            sx += x * (1.0f - std::max(0.0f, s.lato)), dx += x * (1.0f + std::min(0.0f, s.lato));
        }
        // una stanza piccola: un'eco corta che incrocia i due lati
        const float torna = eco_[(dove_ + 1) & 4095u];
        eco_[dove_ & 4095u] = (sx + dx) * 0.30f + torna * 0.35f, ++dove_;
        sx += torna * 0.35f, dx += eco_[(dove_ + 1400) & 4095u] * 0.35f;
        basso_s_ += (sx - basso_s_) * 0.62f, basso_d_ += (dx - basso_d_) * 0.62f;         // toglie l'asprezza sopra gli 8 kHz
        const float v = volume * std::max(0.0f, sfuma_);
        fuori[2 * i] += basso_s_ * v, fuori[2 * i + 1] += basso_d_ * v;
    }
}

}  // namespace officina
