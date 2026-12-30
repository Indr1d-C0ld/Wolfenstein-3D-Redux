#include "nucleo/spedizione.hpp"
#include "nucleo/rifugio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr int VERSIONE = 5;                                 // fino alla 4 nessuno cadeva per mano dell'arredamento; la 2 pescava fra tre quartieri, la 3 fra quattro: si leggono ancora

std::uint32_t mescola(std::uint32_t a, std::uint32_t b) {
    std::uint32_t h = a * 0x9e3779b1u ^ (b + 1u) * 0x85ebca77u;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 13;
    return h;
}
int tra(int v, int a, int b) { return std::clamp(v, a, b); }

// Un corredo su una riga: tre armi, sei tasche, e il resto
void scrivi_corredo(std::ostream& s, const Corredo& c) {
    for (const Arma& a : c.armi)
        for (int v : {static_cast<int>(a.modello), static_cast<int>(a.rarita), static_cast<int>(a.moduli[0]), static_cast<int>(a.moduli[1]), static_cast<int>(a.tratti[0]), static_cast<int>(a.tratti[1]), a.colpi}) s << ' ' << v;
    for (const Tasca& t : c.tasche) s << ' ' << static_cast<int>(t.tipo) << ' ' << static_cast<int>(t.quale);
    for (int v : {c.mano, c.scorta[0], c.scorta[1], c.salute, c.monete, c.granate, c.sfortuna, static_cast<int>(c.uniche), c.livello, static_cast<int>(c.unici)}) s << ' ' << v;
    for (const Indumento& a : c.vesti) {
        s << ' ' << static_cast<int>(a.modello) << ' ' << static_cast<int>(a.rarita);
        for (const auto& p : a.pregi) s << ' ' << static_cast<int>(p.che) << ' ' << static_cast<int>(p.quanto);
    }
    for (std::size_t k = 2; k < CALIBRI; ++k) s << ' ' << c.scorta[k];
    for (const Arma& a : c.armi) s << ' ' << a.seme << ' ' << a.caduti;
}
// Tutto ciò che si legge si riporta nei limiti del gioco: un file toccato a mano non deve rompere niente
bool leggi_corredo(std::istream& s, Corredo& c) {
    auto n = [&s](int a, int b) { int v = 0; s >> v; return tra(v, a, b); };
    for (Arma& a : c.armi) {
        a.modello = static_cast<Modello>(n(0, static_cast<int>(Modello::QUANTI) - 1)), a.rarita = static_cast<Rarita>(n(0, 4));
        for (Modulo& m : a.moduli) m = static_cast<Modulo>(n(0, static_cast<int>(Modulo::QUANTI) - 1));
        for (Tratto& t : a.tratti) t = static_cast<Tratto>(n(0, static_cast<int>(Tratto::QUANTI) - 1));
        a.colpi = n(0, 999);
    }
    for (Tasca& t : c.tasche) t.tipo = static_cast<Tasca::Tipo>(n(0, 3)), t.quale = static_cast<Modulo>(n(0, static_cast<int>(Modulo::QUANTI) - 1));
    c.mano = n(0, 2), c.scorta[0] = n(0, 2 * Corredo::SCORTA_BASE[0]), c.scorta[1] = n(0, 2 * Corredo::SCORTA_BASE[1]), c.salute = n(1, 100), c.monete = n(0, 9999999), c.granate = n(0, Corredo::GRANATE_BASE + tetto(Vantaggio::granate)), c.sfortuna = n(0, 99);
    c.uniche = static_cast<std::uint16_t>(n(0, 65535)), c.livello = n(1, Spedizione::RIGHE + 1), c.unici = static_cast<std::uint16_t>(n(0, 65535));
    for (std::size_t k = 0; k < c.vesti.size(); ++k) {
        Indumento& a = c.vesti[k];
        a.modello = static_cast<std::uint8_t>(n(0, Indumento::MODELLI)), a.rarita = static_cast<Rarita>(n(0, 3 + (a.modello > 0)));
        for (auto& p : a.pregi) p.che = static_cast<Vantaggio>(n(0, static_cast<int>(Vantaggio::QUANTI))), p.quanto = static_cast<std::int8_t>(n(-50, p.che == Vantaggio::QUANTI ? 0 : std::min(100, tetto(p.che))));
        if (a.c_e() && a.posto() != static_cast<int>(k)) a = {};
    }
    c.rivesti();
    if (!s) return false;
    for (std::size_t k = 2; k < CALIBRI; ++k) c.scorta[k] = n(0, 2 * Corredo::SCORTA_BASE[k]);        // le notti di prima non ne hanno: la riga finisce qui, e restano a zero
    for (Arma& a : c.armi) a.seme = static_cast<std::uint32_t>(n(0, 0x7fffffff)), a.caduti = n(0, 99999), a.colpi = std::min(a.colpi, a.c_e() ? scheda(a).caricatore : 0);      // e le loro armi restano di serie
    s.clear();
    if (!c.arma().c_e()) c.mano = c.seguente(1);
    return c.arma().c_e();
}
}  // namespace

int Piano::durata() const {
    constexpr int M[] = {30, 45, 65};
    return capo() ? 45 : M[static_cast<std::size_t>(tra(grandezza, 1, 3) - 1)];
}
std::string Nemesi::intero() const {
    constexpr const char* G[] = {"Il tenente ", "Il capitano ", "Il maggiore "};
    return nome.empty() ? "" : G[static_cast<std::size_t>(tra(grado, 1, 3) - 1)] + nome;
}

const Comandante& comandante(Quartiere q) {
    constexpr static Comandante c[] = {
        {Tipo::castellano, "Il colonnello Varn", "il Castellano", "Due rotanti e una corazza che regge davanti. Quando le canne fumano è scoperto."},
        {Tipo::primario, "Il dottor Raske", "il Primario", "Lancia fiale che avvelenano l'aria. Quelli in piedi lungo i muri dormono: per ora."},
        {Tipo::fonditore, "Mastro Grell", "il Fonditore", "Granate a parabola e un martello. Quando lo alza, salta."},
        {Tipo::palombaro, "Il commodoro Sund", "il Palombaro", "Apre le chiuse e dà la scossa all'acqua. Sta' all'asciutto, o rimetti in moto le pompe."},
        {Tipo::capostazione, "Il capostazione Kehr", "il Capostazione", "Lanterne che incendiano e un fischio che chiama il treno. Aspettalo oltre i binari, e lascia che ti insegua."}};
    return c[static_cast<std::size_t>(q)];
}
const char* titolo(Indole c) {
    constexpr const char* t[] = {"Guarnigione", "Arsenale", "Corsia", "Caveau", "Luci spente", "Comando"};
    return t[static_cast<std::size_t>(c)];
}
const char* rischio(Indole c) {
    constexpr const char* t[] = {"Un presidio come tanti, senza sorprese.", "Truppe scelte, più armate del solito.", "Meno uomini, più di quelli che non sentono i colpi.", "Gli ufficiali tengono le chiavi, e contano le monete.",
                                 "Si vede poco. Vale per te e per loro.", "In fondo c'è chi comanda, e il montacarichi risponde a lui."};
    return t[static_cast<std::size_t>(c)];
}
const char* guadagno(Indole c) {
    constexpr const char* t[] = {"Due casse e quello che capita.", "Tre casse, munizioni e granate.", "Cure e sieri, forse una vita.", "Scrigni, calici e una corona per la bottega.", "Il buio nasconde anche te: si passa in silenzio.", "Un'arma con una storia."};
    return t[static_cast<std::size_t>(c)];
}

Spedizione::Spedizione(std::uint32_t s, int r_, int q_) : seme(s), quartieri(tra(q_, 3, QUARTIERI)), rigore(tra(r_, 0, 6)) {
    if (rigore >= 3) for (int k = 0; k < Condotta::ABITUDINI; ++k) fama.voce(k) = 0.4f;
    strada.fill(-1);
    Caso d(mescola(seme, 0x51ed270bu));
    std::array<int, 3> ordine{0, 1, 2};                     // i tre distretti cambiano posto da una notte all'altra
    for (std::size_t i = 2; i > 0; --i) std::swap(ordine[i], ordine[static_cast<std::size_t>(d.fino(static_cast<int>(i) + 1))]);
    if (Caso c(mescola(seme, 0x3c6ef372u)); quartieri > 3 && c.fino(4) > 0) ordine[static_cast<std::size_t>(c.fino(3))] = static_cast<int>(Quartiere::cisterne);       // tre notti su quattro prendono il posto di uno degli altri
    if (Caso c(mescola(seme, 0x9b05688cu)); quartieri > 4 && c.fino(4) > 0) ordine[static_cast<std::size_t>(c.fino(3))] = static_cast<int>(Quartiere::scalo);
    int di_fila = 0;
    for (int r = 0; r < RIGHE; ++r) {
        auto& fila = piani[static_cast<std::size_t>(r)];
        const auto q = static_cast<Quartiere>(ordine[static_cast<std::size_t>(r / PER_DISTRETTO)]);
        const bool comando = r % PER_DISTRETTO == PER_DISTRETTO - 1;
        const int quanti = comando ? 1 : di_fila == 1 ? 3 : 2 + d.fino(2);          // mai due file strette di seguito
        di_fila = comando ? 0 : quanti == 2 ? 1 : 0;
        std::array<Indole, 5> v{Indole::guarnigione, Indole::arsenale, Indole::corsia, Indole::caveau, Indole::buio};
        for (std::size_t i = 4; i > 0; --i) std::swap(v[i], v[static_cast<std::size_t>(d.fino(static_cast<int>(i) + 1))]);
        for (int k = 0; k < quanti; ++k) {
            Piano p;
            p.riga = r, p.colonna = k, p.quartiere = q, p.carattere = comando ? Indole::comando : v[static_cast<std::size_t>(k)];
            const int g = d.fino(100);
            p.grandezza = comando ? (r < PER_DISTRETTO ? 1 : 2) : g < (r == 0 ? 60 : 38) ? 1 : g < 88 || r == 0 ? 2 : 3;
            p.seme = 1 + mescola(seme, static_cast<std::uint32_t>(r * 16 + k + 100)) % 999999999u;
            fila.push_back(p);
        }
        if (!comando && std::all_of(fila.begin(), fila.end(), [&](const Piano& p) { return p.grandezza == fila[0].grandezza; })) fila.back().grandezza = fila[0].grandezza == 1 ? 2 : 1;       // c'è sempre un piano più breve
    }
    // un incarico per piano, tutti diversi nella stessa riga e, se si può, da quelli della riga prima. Un caso a parte: la mappa non cambia
    Caso e(mescola(seme, 0x1f83d9abu));
    std::vector<Incarico> prima;
    for (int r = 0; r < RIGHE; ++r) {
        auto& fila = piani[static_cast<std::size_t>(r)];
        if (fila[0].capo()) continue;
        std::vector<Incarico> v;
        for (int k = 1; k < static_cast<int>(Incarico::QUANTI); ++k) {
            const auto i = static_cast<Incarico>(k);
            if (i == Incarico::prigioniero && r % PER_DISTRETTO != 0) continue;      // sotto un comando la strada è una sola: un amico che ne apre altre non servirebbe
            v.push_back(i);
        }
        for (std::size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[static_cast<std::size_t>(e.fino(static_cast<int>(i)))]);
        std::stable_partition(v.begin(), v.end(), [&](Incarico i) { return std::find(prima.begin(), prima.end(), i) == prima.end(); });
        prima.clear();
        for (std::size_t k = 0; k < fila.size(); ++k) fila[k].incarico = v[k], prima.push_back(v[k]);
    }
    // ogni piano porta a uno o due di quelli dopo, senza incroci; nessuno resta senza entrata
    for (int r = 0; r + 1 < RIGHE; ++r) {
        auto &a = piani[static_cast<std::size_t>(r)], &b = piani[static_cast<std::size_t>(r + 1)];
        const int na = static_cast<int>(a.size()), nb = static_cast<int>(b.size());
        for (int i = 0, j = 0;;) {                          // una scala dall'angolo in alto a quello in basso
            a[static_cast<std::size_t>(i)].seguenti.push_back(j);
            if (i == na - 1 && j == nb - 1) break;
            const int resta_a = na - 1 - i, resta_b = nb - 1 - j;
            if (!resta_a) ++j;
            else if (!resta_b) ++i;
            else if (const int k = d.fino(5); k == 0) ++i;
            else if (k == 1) ++j;
            else ++i, ++j;
        }
    }
}

bool Spedizione::aperto(int colonna) const {
    if (stato != Stato::mappa || riga >= RIGHE || colonna < 0 || colonna >= static_cast<int>(piani[static_cast<std::size_t>(riga)].size())) return false;
    if (riga == 0 || dono() == Incarico::prigioniero) return true;
    const auto& s = piano(riga - 1, strada[static_cast<std::size_t>(riga - 1)]).seguenti;
    return std::find(s.begin(), s.end(), colonna) != s.end();
}
int Spedizione::incarichi() const { return static_cast<int>(std::count_if(compiuti.begin(), compiuti.end(), [](Incarico i) { return i != Incarico::nessuno; })); }
int Spedizione::grado(const Piano& p) const {
    constexpr int DI_RIGA[] = {0, 0, 1, 1, 2, 2, 3, 3, 4};
    return tra(DI_RIGA[static_cast<std::size_t>(p.riga)] + (p.carattere == Indole::arsenale) + (alba() ? 1 : 0) + (rigore >= 1) + (rigore >= 5), 0, 6);
}
std::string Spedizione::ora(int fra) const {
    const int m = (22 * 60 + minuti + fra) % (24 * 60);
    char t[8];
    std::snprintf(t, sizeof t, "%02d:%02d", m / 60, m % 60);
    return t;
}
Richiesta Spedizione::richiesta(const Piano& p) const {
    Richiesta r{p.seme, p.grandezza, static_cast<int>(p.quartiere)};
    r.carattere = p.carattere, r.grado = grado(p);
    if (!nemesi.nome.empty()) r.nemesi = nemesi.intero(), r.nemesi_grado = nemesi.grado;
    if (p.capo()) r.capo = comandante(p.quartiere).nome;
    r.incarico = p.incarico, r.al_buio = p.riga == riga && dono() == Incarico::centrale;
    return r;
}

void Spedizione::entra(int colonna) {
    if (!aperto(colonna)) return;
    rifornisci(corredo);
    strada[static_cast<std::size_t>(riga)] = colonna, stato = Stato::dentro;
}
void Spedizione::prepara(Mondo& m) const {
    if (ferite > 0) m.gia_ferito(ferite);
    if (!nemesi.nome.empty()) m.riconosci(nemesi.nome, nemesi.tempra);
    m.impara(fama), m.frutta(dono()), m.orario = minuti % ALBA;
}
void Spedizione::annota(const Mondo& m, int tic) {
    if (diario.size() >= DIARIO) return;
    const Giocatore& g = m.g;
    Tentativo t;
    t.riga = riga, t.colonna = strada[static_cast<std::size_t>(riga)], t.superato = m.esito == Esito::vinta, t.secondi = tic / TIC;
    t.abbattuti = g.abbattuti, t.nemici = static_cast<int>(m.guardie.size()), t.silenziose = g.silenziose, t.sparati = g.sparati, t.a_segno = g.a_segno, t.subiti = g.subiti, t.salute = std::max(0, g.salute);
    if (m.esito == Esito::persa) t.colpa = g.colpa;         // chi si ritira da solo non dà la colpa a nessuno
    if (m.compiuto()) t.fatto = m.impegno.quale;
    t.per_causa = g.per_causa;
    diario.push_back(t);
}
void Spedizione::superato(const Mondo& m, int tic) {
    if (stato != Stato::dentro) return;
    annota(m, tic), minuti += attuale().durata();
    tempo += tic / TIC, abbattuti += m.g.abbattuti, nemici += static_cast<int>(m.guardie.size()), segreti += m.segreti_trovati, segreti_totali += m.segreti, tesori += m.g.tesori, tesori_totali += m.tesori, punti += m.g.punti, silenziose += m.g.silenziose;
    const bool muta = m.compiuto() && m.impegno.quale == Incarico::radio;           // senza radio chi ti ha visto non fa rapporto a nessuno
    // l'ufficiale che ti cercava: se è vivo sale di grado, se no se ne fa avanti un altro
    if (!nemesi.nome.empty())
        for (const Guardia& a : m.guardie)
            if (!capo(a.tipo) && !a.chi.empty()) {
                if (a.viva()) { if (a.conosce && !muta) nemesi.grado = std::min(3, nemesi.grado + 1); }
                else ++traditi, nemesi = {};
                break;
            }
    if (nemesi.nome.empty() && riga + 1 < RIGHE && !muta)
        for (const Guardia& a : m.guardie)
            if (a.tipo == Tipo::ufficiale && a.viva() && a.conosce && a.chi.empty()) { nemesi = {a.cognome, 1, a.tempra}; break; }
    corredo = m.g, fama = m.eredita();
    if (muta) for (int k = 0; k < Condotta::ABITUDINI; ++k) fama.voce(k) *= 0.5f;
    if (m.compiuto()) {
        compiuti[static_cast<std::size_t>(riga)] = m.impegno.quale;
        if (m.impegno.quale == Incarico::prigioniero) corredo.cura(CURA_AMICO);
    }
    corredo.livello = riga + 2, arrivo = corredo;
    vendute = 0, ferite = 0;
    stato = ++riga >= RIGHE ? Stato::finita : Stato::mappa;
}
void Spedizione::caduto(const Mondo& m) {
    if (stato != Stato::dentro) return;
    annota(m, m.tempo), ++cadute, minuti += rigore >= 4 ? 2 * RITIRATA : RITIRATA, fama = m.eredita();
    if (rigore >= 4) corredo.monete /= 2;
    if (rigore >= 6) corredo.vesti = {}, corredo.rivesti();
    // un comandante guarisce solo a metà: ogni tentativo serve a quello dopo
    if (const int k = m.comandante(); k >= 0) {
        const Guardia& a = m.guardie[static_cast<std::size_t>(k)];
        const int manca = 100 - 100 * a.vita / std::max(1, a.massima);
        ferite = tra(ferite + (manca - ferite) / 2, ferite, FERITE_MASSIME);
    }
    // mezz'ora serve anche a rimettersi in piedi: chi ritenta non riparte mai peggio di prima
    corredo.cura(25), corredo.granate = std::max(2, corredo.granate);
    corredo.riserva(Calibro::corto) = std::max(96, corredo.riserva(Calibro::corto));
    if (std::any_of(corredo.armi.begin(), corredo.armi.end(), [](const Arma& a) { return a.c_e() && scheda(a).calibro == Calibro::lungo; })) corredo.riserva(Calibro::lungo) = std::max(30, corredo.riserva(Calibro::lungo));
    for (std::size_t k = 0; k < CALIBRI; ++k) corredo.minimo(static_cast<Calibro>(k));
    strada[static_cast<std::size_t>(riga)] = -1, stato = Stato::mappa;
}
bool Spedizione::riposa() {
    if (stato != Stato::mappa || corredo.salute >= 100) return false;
    corredo.cura(CURA_RIPOSO), minuti += RIPOSO, ++soste;
    return true;
}
std::vector<Offerta> Spedizione::banco() const {
    // le offerte si decidono con ciò che si aveva arrivando: comprare non deve cambiare lo scaffale
    std::vector<Offerta> v = bottega(arrivo, mescola(seme, static_cast<std::uint32_t>(riga * 31 + 7)));
    for (std::size_t k = 0; k < v.size(); ++k) v[k].venduta = vendute >> k & 1;
    return v;
}
bool Spedizione::acquista(std::vector<Offerta>& banco_, std::size_t k) {
    if (k >= banco_.size() || !compra(corredo, banco_[k])) return false;
    if (banco_[k].venduta) vendute = static_cast<std::uint16_t>(vendute | 1u << k);
    return true;
}

// --- salvataggio: righe "voce valori", leggibili; la mappa non si scrive perché nasce dal seme --------------------------

std::string Spedizione::scrivi() const {
    std::ostringstream s;
    s << "officina-spedizione " << VERSIONE << "\nseme " << seme << ' ' << rigore << ' ' << quartieri << "\nstato " << static_cast<int>(stato) << "\nriga " << riga << "\nstrada";
    for (int c : strada) s << ' ' << c;
    s << "\nincarichi";
    for (Incarico i : compiuti) s << ' ' << static_cast<int>(i);
    s << "\nminuti " << minuti << "\nconti " << ferite << ' ' << cadute << ' ' << soste << ' ' << tempo << ' ' << abbattuti << ' ' << nemici << ' ' << segreti << ' ' << segreti_totali << ' ' << tesori << ' ' << tesori_totali << ' ' << punti << ' ' << silenziose << ' ' << traditi;
    s << "\nvendute " << vendute << "\n";
    if (!nemesi.nome.empty()) s << "nemesi " << nemesi.grado << ' ' << static_cast<int>(nemesi.tempra) << ' ' << nemesi.nome << "\n";
    s << "fama";
    for (int k = 0; k < Condotta::ABITUDINI; ++k) s << ' ' << static_cast<int>(std::lround(100.0f * fama.voce(k)));
    s << "\n";
    for (const Tentativo& t : diario) {                     // le notti di prima non ne hanno
        s << "tentativo";
        for (int v : {t.riga, t.colonna, static_cast<int>(t.superato), static_cast<int>(t.voto), t.secondi, t.abbattuti, t.nemici, t.silenziose, t.sparati, t.a_segno, t.subiti, t.salute, static_cast<int>(t.colpa), static_cast<int>(t.fatto)}) s << ' ' << v;
        for (int v : t.per_causa) s << ' ' << v;
        s << "\n";
    }
    if (giorno) s << "giorno " << giorno << "\n";
    if (contratto >= 0) s << "contratto " << contratto << "\n";
    s << "corredo", scrivi_corredo(s, corredo), s << "\narrivo", scrivi_corredo(s, arrivo), s << "\nfine\n";
    return s.str();
}

std::optional<Spedizione> Spedizione::leggi(const std::string& testo) {
    std::istringstream f(testo);
    std::string parola;
    int versione = 0;
    if (!(f >> parola >> versione) || parola != "officina-spedizione" || versione < 2 || versione > VERSIONE) return {};
    std::uint32_t s = 0;
    int duro = 0, luoghi = 3;
    if (!(f >> parola >> s >> duro) || parola != "seme" || (versione > 2 && !(f >> luoghi))) return {};
    Spedizione r(s, duro, luoghi);
    bool fine = false;
    int corredi = 0;
    for (std::string riga_; std::getline(f, riga_) && !fine;) {
        std::istringstream q(riga_);
        if (!(q >> parola)) continue;
        if (parola == "stato") { int v = 0; q >> v; r.stato = static_cast<Stato>(tra(v, 0, 2)); }
        else if (parola == "riga") q >> r.riga;
        else if (parola == "strada") { for (int& c : r.strada) q >> c; }
        else if (parola == "incarichi") { for (Incarico& i : r.compiuti) { int v = 0; q >> v; i = static_cast<Incarico>(tra(v, 0, static_cast<int>(Incarico::QUANTI) - 1)); } }      // le notti di prima non ne hanno
        else if (parola == "minuti") q >> r.minuti;
        else if (parola == "conti") q >> r.ferite >> r.cadute >> r.soste >> r.tempo >> r.abbattuti >> r.nemici >> r.segreti >> r.segreti_totali >> r.tesori >> r.tesori_totali >> r.punti >> r.silenziose >> r.traditi;
        else if (parola == "vendute") q >> r.vendute;
        else if (parola == "giorno") q >> r.giorno, r.giorno = tra(r.giorno, 0, 99991231);
        else if (parola == "contratto") q >> r.contratto, r.contratto = tra(r.contratto, -1, CONTRATTI - 1);
        else if (parola == "nemesi") { int t = 0; q >> r.nemesi.grado >> t >> r.nemesi.nome, r.nemesi.grado = tra(r.nemesi.grado, 1, 3), r.nemesi.tempra = static_cast<Tempra>(tra(t, 0, static_cast<int>(Tempra::QUANTE) - 1)); }
        else if (parola == "fama") { for (int k = 0; k < Condotta::ABITUDINI; ++k) { int v = 0; q >> v; r.fama.voce(k) = static_cast<float>(tra(v, 0, 100)) / 100.0f; } }
        else if (parola == "corredo" || parola == "arrivo") {
            if (!leggi_corredo(q, parola == "corredo" ? r.corredo : r.arrivo)) return {};
            ++corredi;
        } else if (parola == "tentativo") {
            Tentativo t;
            auto n = [&q](int a, int b) { int v = 0; q >> v; return tra(v, a, b); };
            t.riga = n(0, RIGHE - 1), t.colonna = n(0, 2), t.superato = n(0, 1), t.voto = static_cast<char>(n('-', 'Z'));
            for (int* v : {&t.secondi, &t.abbattuti, &t.nemici, &t.silenziose, &t.sparati, &t.a_segno, &t.subiti, &t.salute}) *v = n(0, 9999999);
            t.colpa = static_cast<Colpa>(n(0, static_cast<int>(Colpa::QUANTE))), t.fatto = static_cast<Incarico>(n(0, static_cast<int>(Incarico::QUANTI) - 1));
            if ((versione == 2 && t.colpa == Colpa::palombaro) || (versione == 3 && t.colpa == Colpa::capostazione) || (versione == 4 && t.colpa == Colpa::vapore)) t.colpa = Colpa::QUANTE;       // quel numero voleva dire nessuno
            for (std::size_t k = 0; k < t.per_causa.size() - (versione < 5); ++k) t.per_causa[k] = n(0, 9999);
            if (q && r.diario.size() < DIARIO && t.colonna < static_cast<int>(r.piani[static_cast<std::size_t>(t.riga)].size())) r.diario.push_back(t);
        } else if (parola == "fine") { fine = true; continue; }
        else return {};
        if (!q) return {};
    }
    r.ferite = tra(r.ferite, 0, FERITE_MASSIME);
    if (!fine || corredi != 2 || r.riga < 0 || r.riga > RIGHE || r.minuti < 0) return {};
    if ((r.riga == RIGHE) != (r.stato == Stato::finita)) return {};
    // la strada percorsa deve esistere davvero sulla mappa di quel seme
    const int fatte = r.riga + (r.stato == Stato::dentro);
    for (int k = 0; k < RIGHE; ++k) {
        const int c = r.strada[static_cast<std::size_t>(k)];
        if (k >= fatte) { if (c != -1) return {}; continue; }
        if (c < 0 || c >= static_cast<int>(r.piani[static_cast<std::size_t>(k)].size())) return {};
        if (const Incarico i = r.compiuti[static_cast<std::size_t>(k)]; k < r.riga ? i != Incarico::nessuno && i != r.piano(k, c).incarico : i != Incarico::nessuno) return {};
        if (k > 0 && r.compiuti[static_cast<std::size_t>(k - 1)] != Incarico::prigioniero) if (const auto& s0 = r.piano(k - 1, r.strada[static_cast<std::size_t>(k - 1)]).seguenti; std::find(s0.begin(), s0.end(), c) == s0.end()) return {};
    }
    return r;
}

std::string riepilogo(const Spedizione& s, const Contorno& c) {
    constexpr const char* LUOGO[] = {"castello", "bunker", "officine", "cisterne", "scalo"};
    constexpr const char* MISURA[] = {"piccolo", "medio", "grande"};
    constexpr const char* CON[] = {"pistola", "mitra", "fucile", "rotante", "doppietta", "balestra", "lanciarazzi", "lanciafiamme", "coltello", "scoppi", "fuoco amico", "arredamento e crolli"};
    static_assert(std::size(CON) == static_cast<std::size_t>(Causa::QUANTE));
    auto ore = [](int sec) { char t[16]; std::snprintf(t, sizeof t, "%d:%02d", sec / 60, sec % 60); return std::string(t); };
    auto quanti = [](int n, const char* uno, const char* tanti) { return std::to_string(n) + " " + (n == 1 ? uno : tanti); };
    std::ostringstream o;
    o << "Officina " << c.versione << ", riepilogo di una notte\n";
    o << "Seme " << s.seme << ", rigore " << s.rigore << ", livello " << c.livello << "\n";
    o << (s.stato == Spedizione::Stato::finita ? "Finita alle " : "In corso, sono le ") << s.ora() << ": " << s.riga << " piani su " << Spedizione::RIGHE << ", " << quanti(s.cadute, "caduta", "cadute") << ", " << quanti(s.soste, "sosta", "soste") << ", " << quanti(s.incarichi(), "incarico", "incarichi") << "\n\n";
    std::array<int, static_cast<std::size_t>(Causa::QUANTE)> tutto{};
    int secondi = 0;
    for (const Tentativo& t : s.diario) {
        const Piano& p = s.piano(t.riga, t.colonna);
        o << "Piano " << t.riga + 1 << ", " << titolo(p.carattere) << ", " << LUOGO[static_cast<std::size_t>(p.quartiere)] << ", " << MISURA[static_cast<std::size_t>(tra(p.grandezza, 1, 3) - 1)] << ": ";
        if (t.superato) o << "superato in " << ore(t.secondi) << ", voto " << t.voto;
        else if (t.colpa == Colpa::QUANTE) o << "lasciato dopo " << ore(t.secondi);
        else o << "caduta dopo " << ore(t.secondi) << ", per colpa di: " << nome(t.colpa);
        o << "\n  nemici " << t.abbattuti << " su " << t.nemici << " (" << t.silenziose << " in silenzio), mira " << (t.sparati ? 100 * t.a_segno / t.sparati : 0) << "% su " << quanti(t.sparati, "colpo", "colpi") << ", danni " << t.subiti << ", salute " << t.salute;
        if (p.incarico != Incarico::nessuno) o << ", incarico " << nome(p.incarico) << (t.fatto != Incarico::nessuno ? " fatto" : " no");
        std::string armi;
        for (std::size_t k = 0; k < t.per_causa.size(); ++k) if (t.per_causa[k]) armi += (armi.empty() ? "" : ", ") + std::string(CON[k]) + " " + std::to_string(t.per_causa[k]), tutto[k] += t.per_causa[k];
        if (!armi.empty()) o << "\n  con: " << armi;
        o << "\n", secondi += t.secondi;
    }
    if (s.diario.empty()) o << "Nessun piano giocato finora.\n";
    o << "\nIn tutto " << ore(secondi) << " di gioco";
    for (std::size_t k = 0; k < tutto.size(); ++k) if (tutto[k]) o << ", " << CON[k] << " " << tutto[k];
    o << "\nLe tue impressioni: \n";
    return o.str();
}

Finale finale(const Spedizione& s) {
    if (s.alba()) return {"ALLA LUCE DEL GIORNO", s.nemesi.nome.empty() ? "Il sole è già alto sui tetti quando esci dal montacarichi. Nessuno, là sotto, può più dare l'allarme."
                                                                       : "Il sole è già alto. " + s.nemesi.intero() + " ti guarda dal ballatoio e non spara: ha imparato la tua faccia."};
    if (!s.nemesi.nome.empty()) return {"PRIMA DELL'ALBA", "È ancora buio quando raggiungi il bosco. Dietro di te si accende una torcia: " + s.nemesi.intero() + " ha chiesto il permesso di cercarti."};
    if (s.silenziose * 3 >= s.abbattuti) return {"NESSUNO SA CHE ERI QUI", "La neve copre le impronte prima che faccia giorno. Al cambio della guardia troveranno le porte aperte e nessuno a cui chiedere."};
    return {"PRIMA DELL'ALBA", "È ancora buio quando raggiungi il bosco. Alle tue spalle le sirene suonano per un complesso senza più comandanti."};
}

}  // namespace officina
