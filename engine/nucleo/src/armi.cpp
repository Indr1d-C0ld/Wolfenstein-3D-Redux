#include "nucleo/armi.hpp"

#include <algorithm>

namespace officina {

namespace {
struct Unica { Modello modello; const char *nome, *storia; std::array<Modulo, 2> moduli; std::array<Tratto, 2> tratti; };
constexpr std::array<Unica, 4> UNICHE{{
    {Modello::pistola, "La Muta", "Il guardiano la portava scarica. Diceva che bastava il silenzio.", {Modulo::silenziatore, Modulo::mirino}, {Tratto::imboscata, Tratto::recupero}},
    {Modello::mitra, "Turno di notte", "Sul calcio ci sono otto tacche. La nona è rimasta a metà.", {Modulo::caricatore, Modulo::calcio}, {Tratto::recupero, Tratto::lesta}},
    {Modello::fucile, "Ultima parola", "Finora nessuno ha risposto.", {Modulo::mirino, Modulo::canna}, {Tratto::ultimo, Tratto::freddo}},
    {Modello::rotante, "La Sirena", "Canta prima di sparare. Chi la sa, scappa.", {Modulo::caricatore, Modulo::molla}, {Tratto::freddo, Tratto::recupero}},
}};
const Unica& unica(Modello m) { return UNICHE[static_cast<std::size_t>(m) - 1]; }
}  // namespace

const char* nome(Modello m) { constexpr const char* n[] = {"", "Pistola P38", "MP40", "Fucile K98", "Rotante"}; return n[static_cast<std::size_t>(m)]; }
const char* nome(Modulo m) { constexpr const char* n[] = {"", "Caricatore lungo", "Calcio", "Mirino", "Silenziatore", "Canna pesante", "Molla tarata"}; return n[static_cast<std::size_t>(m)]; }
const char* nome(Tratto t) { constexpr const char* n[] = {"", "Ultimo colpo", "Mano lesta", "Imboscata", "Recupero", "Sangue freddo"}; return n[static_cast<std::size_t>(t)]; }
const char* immagine(Modello m) { constexpr const char* n[] = {"", "pistola", "mitra", "fucile", "rotante"}; return n[static_cast<std::size_t>(m)]; }
const char* spiega(Modulo m) {
    constexpr const char* n[] = {"", "metà colpi in più nel caricatore", "il rinculo cala di un terzo", "tiro più stretto da fermi", "lo sparo si sente da vicino soltanto", "più danno, anche da lontano", "ricarica più rapida di un quarto"};
    return n[static_cast<std::size_t>(m)];
}
const char* spiega(Tratto t) {
    constexpr const char* n[] = {"", "l'ultimo colpo trapassa e vale doppio", "ricarica dimezzata se resta un colpo in canna", "danno triplo a chi non ti ha visto", "ogni caduto rende tre colpi", "sotto 40 di salute mira ferma e più danno"};
    return n[static_cast<std::size_t>(t)];
}
std::string nome(const Arma& a) { return a.rarita == Rarita::unico ? unica(a.modello).nome : nome(a.modello); }
const char* storia(const Arma& a) { return a.rarita == Rarita::unico ? unica(a.modello).storia : ""; }

bool adatto(Modello m, Modulo q) {
    if (m == Modello::niente || q == Modulo::niente) return false;
    if (m == Modello::pistola) return q != Modulo::calcio;
    if (m == Modello::fucile) return q != Modulo::silenziatore;
    if (m == Modello::rotante) return q != Modulo::silenziatore && q != Modulo::mirino;
    return true;
}

Scheda scheda(const Arma& a) {
    Scheda s;
    switch (a.modello) {
        case Modello::pistola: s = {26, 10, 78, 13, 8, 62, 0, 0.006f, 0.004f, 0.035f, 1.5f, 24.0f, 1.04f, 0.024f, false, false, Calibro::corto, 12, 0.46f}; break;
        case Modello::mitra: s = {15, 9, 48, 8, 24, 84, 0, 0.010f, 0.006f, 0.055f, 1.0f, 30.0f, 1.0f, 0.020f, true, false, Calibro::corto, 20, 0.50f}; break;
        case Modello::fucile: s = {82, 20, 190, 66, 5, 126, 0, 0.0025f, 0.012f, 0.040f, 3.4f, 36.0f, 0.96f, 0.004f, false, true, Calibro::lungo, 45, 0.54f}; break;
        case Modello::rotante: s = {15, 8, 40, 5, 60, 170, 22, 0.018f, 0.007f, 0.040f, 0.55f, 36.0f, 0.74f, 0.016f, true, false, Calibro::lungo, 16, 0.56f}; break;
        default: s.danno = 0; return s;
    }
    if (a.ha(Modulo::caricatore)) s.caricatore += (s.caricatore + 1) / 2;
    if (a.ha(Modulo::calcio)) s.calcio *= 0.66f, s.apre *= 0.66f;
    if (a.ha(Modulo::mirino)) s.cono *= 0.55f, s.moto *= 0.8f;
    if (a.ha(Modulo::silenziatore)) s.rumore = 8.0f;
    if (a.ha(Modulo::canna)) s.danno = s.danno * 6 / 5, s.testa = s.testa * 6 / 5, s.cala *= 0.4f;
    if (a.ha(Modulo::molla)) s.ricarica = s.ricarica * 3 / 4;
    if (a.rarita >= Rarita::cimelio) s.danno = s.danno * 11 / 10;
    return s;
}

Scheda scheda(const Arma& a, const Vantaggi& v) {
    using enum Vantaggio;
    Scheda s = scheda(a);
    s.cono *= v.meno(mira), s.moto *= v.meno(mira);
    s.calcio *= v.meno(rinculo), s.apre *= v.meno(rinculo);
    s.ricarica = std::max(20, v.meno(ricarica, s.ricarica));
    s.testa = v.piu(testa, s.testa), s.danno = v.piu(s.calibro == Calibro::corto ? corti : lunghi, s.danno);
    return s;
}

int pregio(const Arma& a) {
    constexpr int BASE[] = {0, 55, 100, 104, 122};
    int v = BASE[static_cast<std::size_t>(a.modello)] + 14 * static_cast<int>(a.rarita);
    for (Modulo m : a.moduli) v += m != Modulo::niente ? 10 : 0;
    return v;
}
int prezzo(const Arma& a) {
    constexpr int BASE[] = {0, 1200, 2000, 2600, 3600};
    constexpr float PER[] = {0.5f, 1.0f, 1.8f, 3.6f, 6.0f};
    return static_cast<int>(static_cast<float>(BASE[static_cast<std::size_t>(a.modello)]) * PER[static_cast<std::size_t>(a.rarita)]) / 100 * 100;
}

Arma forgia(Modello m, Rarita r, Caso& c) {
    Arma a{m, r, {}, {}, 0};
    if (r == Rarita::unico) {
        a.moduli = unica(m).moduli, a.tratti = unica(m).tratti;
    } else {
        const int quanti = std::min(2, static_cast<int>(r));
        for (int k = 0; k < quanti;) {
            const auto q = static_cast<Modulo>(1 + c.fino(static_cast<int>(Modulo::QUANTI) - 1));
            if (adatto(m, q) && !a.ha(q)) a.moduli[static_cast<std::size_t>(k++)] = q;
        }
        if (r == Rarita::cimelio) a.tratti[0] = static_cast<Tratto>(1 + c.fino(static_cast<int>(Tratto::QUANTI) - 1));
    }
    a.colpi = scheda(a).caricatore;
    return a;
}

Montaggio monta(Arma& a, Modulo q) {
    if (!adatto(a.modello, q) || a.ha(q)) return {};
    Montaggio r{true, Modulo::niente};
    if (a.moduli[0] == Modulo::niente) a.moduli[0] = q;
    else if (a.moduli[1] == Modulo::niente) a.moduli[1] = q;
    else r.tolto = a.moduli[0], a.moduli = {a.moduli[1], q};
    if (a.rarita < Rarita::cimelio) a.rarita = a.moduli[1] != Modulo::niente ? Rarita::scelto : Rarita::campo;
    return r;
}

int Corredo::aggiungi(Calibro c, int quanti) {
    int& v = riserva(c);
    const int entrano = std::clamp(massima(c) - v, 0, quanti);
    v += entrano;
    return entrano;
}
int Corredo::cura(int quanto) {
    const int prima = salute;
    salute = std::min(100, salute + doti.piu(Vantaggio::cure, quanto));
    return salute - prima;
}
bool Corredo::intasca(Tasca t) {
    const auto q = std::find_if(tasche.begin(), tasche.end(), [](const Tasca& k) { return k.tipo == Tasca::vuota; });
    if (q == tasche.end()) return false;
    *q = t;
    return true;
}
int Corredo::posto(const Arma& a) const {
    if (a.corta()) return 0;
    return !armi[1].c_e() ? 1 : !armi[2].c_e() ? 2 : std::max(1, mano);
}
const Arma* Corredo::gemella(Modello m) const {
    const Arma* r = nullptr;
    for (const Arma& a : armi) if (a.modello == m && (!r || pregio(a) > pregio(*r))) r = &a;
    return r;
}

int Corredo::cede(const Arma& a) const {
    const int k = posto(a);
    return k == 0 || !armi[static_cast<std::size_t>(k)].c_e() ? k : pregio(armi[2]) < pregio(armi[1]) ? 2 : 1;
}
void rifornisci(Corredo& c) {
    if (!c.armi[0].c_e()) c.armi[0] = {Modello::pistola, Rarita::comune, {}, {}, 0};
    for (Arma& a : c.armi)
        if (a.c_e()) {
            const Scheda s = scheda(a);
            const int presi = std::min(s.caricatore - a.colpi, c.riserva(s.calibro));
            a.colpi += presi, c.riserva(s.calibro) -= presi;
        }
    c.armi[0].colpi = scheda(c.armi[0]).caricatore;
    c.riserva(Calibro::corto) = std::max(SCORTA_MINIMA, c.riserva(Calibro::corto));
    c.salute = std::max(60, c.salute);
    c.granate = std::max(1, c.granate);
}

Rarita sorteggia(Rarita minima, int sfortuna, bool unica_possibile, Caso& c, int fortuna) {
    std::array<float, 5> peso{60, 24, 11, 4, 1};
    for (std::size_t k = 0; k < peso.size(); ++k) {
        if (k < static_cast<std::size_t>(minima)) peso[k] = 0;
        if (k >= 2) peso[k] *= (1.0f + 0.7f * static_cast<float>(sfortuna)) * (1.0f + 0.01f * static_cast<float>(fortuna));
    }
    if (minima == Rarita::cimelio) peso[4] *= 2.0f;
    if (!unica_possibile) peso[4] = 0;
    float v = c.uno() * (peso[0] + peso[1] + peso[2] + peso[3] + peso[4]);
    for (std::size_t k = 0; k < peso.size(); ++k) if (peso[k] > 0 && (v -= peso[k]) < 0) return static_cast<Rarita>(k);
    return unica_possibile ? Rarita::unico : Rarita::cimelio;
}

// --- bottega ----------------------------------------------------------------------------------------------------------

std::vector<Offerta> bottega(const Corredo& c, std::uint32_t seme) {
    Caso d(seme ^ 0x7a31c5e9u);
    std::vector<Offerta> v;
    // un'arma che non sia peggiore di quella che si ha già, due moduli adatti a ciò che si porta, scorte e cure
    for (int prove = 0; prove < 12 && v.empty(); ++prove) {
        const Arma a = forgia(static_cast<Modello>(1 + d.fino(4)), sorteggia(Rarita::campo, c.sfortuna, false, d, c.doti[Vantaggio::fortuna]), d);
        if (const Arma* g = c.gemella(a.modello); !g || pregio(a) > pregio(*g)) v.push_back({Offerta::arma, a, Modulo::niente, prezzo(a), false, {}});
    }
    std::array<bool, static_cast<std::size_t>(Modulo::QUANTI)> visto{};
    for (int prove = 0, messi = 0; prove < 40 && messi < 2; ++prove) {
        const auto q = static_cast<Modulo>(1 + d.fino(static_cast<int>(Modulo::QUANTI) - 1));
        if (visto[static_cast<std::size_t>(q)] || std::none_of(c.armi.begin(), c.armi.end(), [q](const Arma& a) { return adatto(a.modello, q) && !a.ha(q); })) continue;
        visto[static_cast<std::size_t>(q)] = true, ++messi, v.push_back({Offerta::modulo, {}, q, 1600 + 200 * d.fino(4), false, {}});
    }
    // un capo che non sia peggiore di quello che si indossa in quel posto
    Caso e(seme ^ 0x3c6ef372u);
    for (int prove = 0; prove < 16; ++prove) {
        const Indumento a = cuci(-1, sorteggia(Rarita::campo, c.sfortuna, false, e, c.doti[Vantaggio::fortuna]), e);
        if (pregio(a) > pregio(c.vesti[a.posto()])) { v.push_back({Offerta::veste, {}, Modulo::niente, prezzo(a), false, a}); break; }
    }
    v.push_back({Offerta::corti, {}, Modulo::niente, 500, false, {}});
    v.push_back({Offerta::lunghi, {}, Modulo::niente, 800, false, {}});
    v.push_back({Offerta::granata, {}, Modulo::niente, 600, false, {}});
    v.push_back({Offerta::cura, {}, Modulo::niente, 900, false, {}});
    if (d.fino(100) < 50) v.push_back({Offerta::siero, {}, Modulo::niente, 1100, false, {}});
    v.push_back({Offerta::medico, {}, Modulo::niente, 700, false, {}});
    for (Offerta& o : v) o.costo = c.doti.meno(Vantaggio::sconto, o.costo) / 10 * 10;
    return v;
}
int resto(const Corredo& c, const Offerta& o) {
    if (o.tipo == Offerta::veste) return prezzo(c.vesti[o.capo.posto()]) * 3 / 1000 * 100;
    if (o.tipo != Offerta::arma) return 0;
    const Arma& v = c.armi[static_cast<std::size_t>(c.cede(o.pezzo))];
    return v.c_e() ? prezzo(v) * 3 / 1000 * 100 : 0;
}
const char* impedimento(const Corredo& c, const Offerta& o) {
    if (o.venduta) return "Già presa";
    if ((o.tipo == Offerta::cura || o.tipo == Offerta::siero || o.tipo == Offerta::modulo) && std::none_of(c.tasche.begin(), c.tasche.end(), [](const Tasca& t) { return t.tipo == Tasca::vuota; })) return "Tasche piene";
    if (o.tipo == Offerta::medico && c.salute >= 100) return "Stai già bene";
    if (o.tipo == Offerta::corti && c.riserva(Calibro::corto) >= c.massima(Calibro::corto)) return "Scorta piena";
    if (o.tipo == Offerta::lunghi && c.riserva(Calibro::lungo) >= c.massima(Calibro::lungo)) return "Scorta piena";
    if (o.tipo == Offerta::granata && c.granate >= c.granate_massime()) return "Cintura piena";
    return c.monete + resto(c, o) < o.costo ? "Non basta" : nullptr;
}
bool compra(Corredo& c, Offerta& o) {
    if (impedimento(c, o)) return false;
    c.monete += resto(c, o) - o.costo;
    switch (o.tipo) {
        case Offerta::arma: {
            const int k = c.cede(o.pezzo);
            c.armi[static_cast<std::size_t>(k)] = o.pezzo, c.mano = k;
            const Scheda s = scheda(o.pezzo);
            c.aggiungi(s.calibro, s.caricatore);
            break;
        }
        case Offerta::modulo: c.intasca({Tasca::modulo, o.quale}); break;
        case Offerta::cura: c.intasca({Tasca::cura, Modulo::niente}); break;
        case Offerta::siero: c.intasca({Tasca::siero, Modulo::niente}); break;
        case Offerta::corti: c.aggiungi(Calibro::corto, 48); break;
        case Offerta::lunghi: c.aggiungi(Calibro::lungo, 30); break;
        case Offerta::medico: c.salute = 100; break;
        case Offerta::granata: ++c.granate; break;
        case Offerta::veste: c.indossa(o.capo); break;
    }
    o.venduta = o.tipo == Offerta::arma || o.tipo == Offerta::modulo || o.tipo == Offerta::siero || o.tipo == Offerta::veste;
    return true;
}

}  // namespace officina
