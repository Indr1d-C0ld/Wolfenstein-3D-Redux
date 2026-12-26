#include "nucleo/fogge.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/regole.hpp"

namespace officina {

namespace {
// Un numero per ogni domanda: rispondere a una non cambia le altre, e aggiungerne non sposta quelle che c'erano
std::uint32_t chiedi(std::uint32_t seme, std::uint32_t che) {
    std::uint32_t h = seme * 0x9e3779b1u ^ (che + 1u) * 0x85ebca77u;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u, h ^= h >> 15;
    return h;
}
int fra(std::uint32_t seme, std::uint32_t che, int n) { return static_cast<int>((static_cast<std::uint64_t>(chiedi(seme, che)) * static_cast<std::uint64_t>(n)) >> 32); }

// Le armi uniche hanno una fattura decisa a mano: sempre la stessa, sempre in parata
constexpr std::array<std::array<std::uint8_t, SEZIONI>, MODELLI> UNICHE{{{2, 2, 1, 3, 2}, {3, 1, 1, 1, 1}, {1, 3, 2, 2, 1}, {2, 2, 2, 3, 1}, {1, 1, 1, 3, 2}, {1, 2, 1, 2, 1}, {3, 1, 2, 3, 1}, {2, 2, 1, 1, 2}}};
constexpr std::array<Casa, MODELLI> DI_CHI{Casa::raske, Casa::kehr, Casa::varn, Casa::grell, Casa::varn, Casa::raske, Casa::kehr, Casa::grell};

constexpr const char* NOMI[MODELLI][FOGGE] = {
    {"Canna alettata", "Cono rompifiamma", "Freno di bocca", "Carrello rinforzato", "Carrello a coste", "Carrello fasciato", "Guance a spago", "Guardamano d'acciaio", "Mirino ad anello", "Alzo lungo", "Perla d'avorio", "Caricatore sul fusto", "Sgancio maggiorato"},
    {"Canna alettata", "Cono rompifiamma", "Freno di bocca", "Castello rinforzato", "Castello a coste", "Castello fasciato", "Guscio a spago", "Paramano a disco", "Mirino ad anello", "Alzo lungo", "Perla d'avorio", "Tamburo", "Bocchettone svasato"},
    {"Canna alettata", "Cono rompifiamma", "Freno di bocca", "Castello rinforzato", "Otturatore a coste", "Cassa fasciata", "Astina a spago", "Fermamano", "Mirino ad anello", "Alzo a scala", "Perla d'avorio", "Serbatoio sporgente", "Guida per lastrine"},
    {"Fascio alettato", "Corona rompifiamma", "Corona frenante", "Tamburo rinforzato", "Tamburo a coste", "Motore fasciato", "Maniglia a spago", "Scudo per la mano", "Mirino ad anello", "Alzo lungo", "Perla d'avorio", "Nastro lungo", "Nastro ripiegato"},
    {"Canne alettate", "Bocche a cono", "Bocche frenate", "Bascula rinforzata", "Bascula a coste", "Bascula fasciata", "Astina a spago", "Fermamano", "Mirino ad anello", "Alzo a foglia", "Perla d'avorio", "Cartucciera a fianco", "Fondelli pesanti"},
    {"Arco a balestrone", "Arco smorzato", "Arco contrappesato", "Teniere rinforzato", "Teniere a coste", "Teniere fasciato", "Fusto a spago", "Fermamano", "Mirino ad anello", "Alzo a scala", "Perla d'avorio", "Faretra corta", "Noce pesante"},
    {"Canna alettata", "Cono rompifiamma", "Freno di bocca", "Bascula rinforzata", "Canna a coste", "Canna fasciata", "Calcio a spago", "Guardamano d'acciaio", "Mirino ad anello", "Alzo lungo", "Perla d'avorio", "Portarazzi", "Fondello pesante"},
    {"Ugello alettato", "Ugello a cono", "Ugello strozzato", "Lancia rinforzata", "Lancia a coste", "Lancia fasciata", "Tubo a spago", "Fermamano", "Mirino ad anello", "Alzo lungo", "Perla d'avorio", "Bombola maggiorata", "Attacco rapido"}};
constexpr const char* EPITETI[FOGGE] = {"da sbarramento", "da notte", "da assalto", "da fortezza", "da officina", "da palude", "da ronda", "da bastione", "da corridoio", "da torre", "da caccia", "da lunga guardia", "da staffetta"};

int scegli(std::uint32_t seme, std::uint32_t che, std::initializer_list<int> pesi) {
    int tutto = 0, k = 0;
    for (int p : pesi) tutto += p;
    int v = fra(seme, che, tutto);
    for (int p : pesi) { if (v < p) return k; v -= p, ++k; }
    return 0;
}
int per_cento(int v, int p) { return p ? static_cast<int>(std::lround(static_cast<double>(v) * (100 + p) / 100.0)) : v; }
float quota(int p) { return 1.0f + 0.01f * static_cast<float>(p); }
}  // namespace

int indice(Sezione s, int variante) {
    int k = variante - 1;
    for (std::size_t q = 0; q < static_cast<std::size_t>(s); ++q) k += VARIANTI[q];
    return k;
}
const char* nome(Sezione s) { constexpr const char* n[] = {"Canna", "Castello", "Presa", "Mira", "Alimentazione"}; return n[static_cast<std::size_t>(s)]; }
const char* chiave(Sezione s) { constexpr const char* n[] = {"canna", "castello", "presa", "mira", "alimentazione"}; return n[static_cast<std::size_t>(s)]; }
const char* nome(Casa c) { constexpr const char* n[] = {"Arsenale Nove", "Grell e Figli", "Cantieri Sund", "Ferrovie Kehr", "Strumenti Raske", "Bottega Varn"}; return n[static_cast<std::size_t>(c)]; }
const char* breve(Casa c) { constexpr const char* n[] = {"Nove", "Grell", "Sund", "Kehr", "Raske", "Varn"}; return n[static_cast<std::size_t>(c)]; }
const char* motto(Casa c) { constexpr const char* n[] = {"equilibrate", "colpo pesante", "ricarica svelta", "rinculo docile", "tiro preciso", "passo leggero"}; return n[static_cast<std::size_t>(c)]; }
const char* stile(Casa c) {
    constexpr const char* n[] = {"Fa quello che dice il manuale, né più né meno.", "Pesta forte e si carica con calma.", "Si carica in fretta e teme poco l'acqua.", "Sta ferma in mano, anche a scapito della mira.", "Precisa come un orologio, e altrettanto nervosa.", "Leggera da portare in giro, corta di gittata."};
    return n[static_cast<std::size_t>(c)];
}
const char* nome_foggia(Modello m, int k) { return m == Modello::niente ? "" : NOMI[static_cast<std::size_t>(m) - 1][static_cast<std::size_t>(std::clamp(k, 0, FOGGE - 1))]; }

std::uint32_t seme_di_fattura(Rarita r, std::uint32_t caso) { return (caso & 0x7ffffff0u) | 8u | static_cast<std::uint32_t>(r); }      // mai zero, e sta in un intero con il segno

Fattura fattura(const Arma& a) {
    Fattura f;
    if (!a.c_e()) return f;
    const std::size_t m = static_cast<std::size_t>(a.modello) - 1;
    if (a.rarita == Rarita::unico) {
        const std::uint32_t s = 0x5eed0000u + static_cast<std::uint32_t>(m);
        f.sezioni = UNICHE[m], f.casa = DI_CHI[m], f.matricola = 1, f.lettera = 'u', f.grana = s;
        f.veste = {7, 4, 2, 0, 0, 1, 0, true};
        return f;
    }
    if (!a.seme) return f;
    const std::uint32_t s = a.seme;
    const int grado = std::min(3, static_cast<int>(s & 7u));
    f.casa = static_cast<Casa>(fra(s, 1, CASE)), f.matricola = 1000 + fra(s, 2, 9000), f.lettera = static_cast<char>('a' + fra(s, 3, 20)), f.grana = chiedi(s, 4);
    // quante sezioni non sono di serie: di solito nessuna in un'arma comune, quasi tutte in un cimelio
    int quante = grado == 0 ? fra(s, 5, 100) < 30 : grado + fra(s, 5, 2);
    std::array<int, SEZIONI> ordine{0, 1, 2, 3, 4};
    for (std::size_t i = SEZIONI - 1; i > 0; --i) std::swap(ordine[i], ordine[static_cast<std::size_t>(fra(s, 10 + static_cast<std::uint32_t>(i), static_cast<int>(i) + 1))]);
    for (std::size_t i = 0; i < SEZIONI && quante > 0; ++i, --quante) {
        const auto q = static_cast<std::size_t>(ordine[i]);
        f.sezioni[q] = static_cast<std::uint8_t>(1 + fra(s, 20 + static_cast<std::uint32_t>(q), VARIANTI[q]));
    }
    // la tara: chi l'ha fatta decide dove, il caso di quanto; ciò che si guadagna da una parte si perde dall'altra
    const int bene = 2 + fra(s, 30, 5), male = std::max(1, bene - fra(s, 31, 2));
    switch (f.casa) {
        case Casa::grell: f.tara.danno = bene, f.tara.ricarica = male; break;
        case Casa::sund: f.tara.ricarica = -bene, f.tara.danno = -(male + 1) / 2; break;
        case Casa::kehr: f.tara.rinculo = -2 * bene, f.tara.cono = 2 * male; break;
        case Casa::raske: f.tara.cono = -2 * bene, f.tara.rinculo = 2 * male; break;
        case Casa::varn: f.tara.moto = -2 * bene, f.tara.portata = -2 * male; break;
        default: fra(s, 32, 2) ? f.tara.portata = bene, f.tara.moto = male : (f.tara.moto = -bene, f.tara.ricarica = male / 2); break;
    }
    Veste& v = f.veste;
    switch (f.casa) {                                       // ogni officina ha i suoi gusti:  serie blu fosf. grigio sabbia bruno nichel nero
        case Casa::arsenale: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {5, 1, 4, 3, 1, 1, 0, 1})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {5, 2, 3, 3, 0, 2, 1, 1})); break;
        case Casa::grell: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {2, 0, 2, 1, 0, 6, 0, 3})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {2, 5, 0, 3, 2, 3, 0, 0})); break;
        case Casa::sund: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {1, 5, 1, 2, 0, 0, 5, 0})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {2, 1, 2, 1, 0, 4, 4, 0})); break;
        case Casa::kehr: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {1, 0, 2, 3, 6, 2, 0, 1})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {1, 1, 3, 2, 0, 3, 1, 4})); break;
        case Casa::raske: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {1, 2, 0, 0, 0, 0, 5, 5})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {1, 2, 0, 1, 5, 0, 4, 0})); break;
        default: v.metallo = static_cast<std::uint8_t>(scegli(s, 40, {4, 5, 0, 0, 0, 3, 1, 1})), v.legno = static_cast<std::uint8_t>(scegli(s, 41, {4, 4, 1, 3, 3, 1, 1, 0})); break;
    }
    v.guance = static_cast<std::uint8_t>(scegli(s, 42, {5, 3, 3, f.casa == Casa::kehr ? 4 : 1, f.casa == Casa::raske || f.casa == Casa::sund ? 4 : grado >= 2 ? 1 : 0}));
    v.ottone = static_cast<std::uint8_t>(scegli(s, 43, {6, f.casa == Casa::grell ? 5 : 2, f.casa == Casa::sund || f.casa == Casa::raske ? 4 : 1}));
    const int chiazze = fra(s, 44, 100);                    // chi ha poco vernicia, chi ha molto lucida
    if (chiazze < (grado == 0 ? 34 : grado == 1 ? 38 : grado == 2 ? 26 : 8)) v.mimetica = static_cast<std::uint8_t>(1 + scegli(s, 45, {4, 3, 2, 3, grado == 0 ? 7 : grado == 1 ? 2 : 0}));
    v.usura = static_cast<std::uint8_t>(grado == 0 ? 1 + scegli(s, 46, {3, 4, 3}) : grado == 1 ? scegli(s, 46, {1, 4, 3, 2}) : grado == 2 ? scegli(s, 46, {3, 4, 2, 0}) : scegli(s, 46, {5, 3, 1, 0}));
    v.fascia = static_cast<std::uint8_t>(scegli(s, 47, {6, 1, 1, 1}));
    v.profilo = grado >= 3 && v.mimetica == 0;
    f.tacche = grado == 3 ? fra(s, 48, 4) : std::max(0, fra(s, 48, 6) - 3);
    return f;
}
int tacche(const Arma& a) { return a.c_e() ? std::min(TACCHE, fattura(a).tacche + a.caduti / PER_TACCA) : 0; }

int in_opera(const Arma& a, const Fattura& f, Sezione s) {
    const bool coperta = s == Sezione::canna ? a.ha(Modulo::canna) || a.ha(Modulo::silenziatore) : s == Sezione::presa ? a.ha(Modulo::calcio) : s == Sezione::mira ? a.ha(Modulo::mirino) : s == Sezione::alimentazione && a.ha(Modulo::caricatore);
    return coperta ? 0 : f.sezioni[static_cast<std::size_t>(s)];
}
std::string epiteto(const Arma& a) {
    const Fattura f = fattura(a);
    if (a.rarita == Rarita::unico || f.di_serie()) return "";
    const int n = f.fuori_serie();
    if (!n) return "";
    int quale = fra(a.seme, 50, n);                         // una delle sue, sempre la stessa: montarci sopra un modulo non le cambia nome
    for (std::size_t k = 0; k < SEZIONI; ++k)
        if (f.sezioni[k] && quale-- == 0) return EPITETI[indice(static_cast<Sezione>(k), f.sezioni[k])];
    return "";
}
std::string firma_di(const Arma& a) {
    const Fattura f = fattura(a);
    if (f.di_serie()) return "";
    if (a.rarita == Rarita::unico) return std::string(nome(f.casa)) + ", pezzo unico";
    return std::string(nome(f.casa)) + ", matricola " + std::to_string(f.matricola) + " " + f.lettera;
}

void applica(const Arma& a, Scheda& s) {
    const Fattura f = fattura(a);
    if (f.di_serie()) return;
    Foggia t = f.tara;
    const auto& fogge = in_vigore().fogge[static_cast<std::size_t>(a.modello)];
    for (std::size_t k = 0; k < SEZIONI; ++k)
        if (const int v = in_opera(a, f, static_cast<Sezione>(k))) t += fogge[static_cast<std::size_t>(indice(static_cast<Sezione>(k), v))];
    s.danno = std::max(1, per_cento(s.danno, t.danno)), s.testa = std::max(1, per_cento(s.testa, t.danno));
    s.ricarica = std::max(20, per_cento(s.ricarica, t.ricarica));
    if (t.colpi) s.caricatore = std::max(1, per_cento(s.caricatore, t.colpi));
    s.cono *= quota(t.cono), s.moto *= quota(t.moto), s.calcio *= quota(t.rinculo), s.apre *= quota(t.rinculo), s.peso *= quota(t.passo), s.rumore *= quota(t.rumore);
    s.cala *= quota(-t.portata), s.gittata *= quota(t.portata);
}
std::vector<Effetto> effetti(const Foggia& f) {
    std::vector<Effetto> v;
    for (const auto& m : Foggia::MISURE)
        if (const int q = f.*m.dove) v.push_back({std::string(m.testo) + (q > 0 ? " +" : " ") + std::to_string(q) + "%", (q > 0) == m.piu});
    return v;
}

}  // namespace officina
