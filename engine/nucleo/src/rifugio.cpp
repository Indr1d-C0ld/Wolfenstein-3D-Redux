#include "nucleo/rifugio.hpp"

#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

#include "nucleo/carriera.hpp"
#include "nucleo/caso.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {
namespace {
constexpr std::array<Lavoro, STANZE> LAVORI{{
    {"Rastrelliera", "Un magazzino con il tetto giù. Per ora due armi stanno sul tavolo della sala.", {"Posto per quattro armi.", "Posto per otto armi.", "Posto per dodici armi."}},
    {"Banco dell'armaiolo", "Un incudine arrugginita e una morsa bloccata.", {"Smonti e monti i pezzi delle armi. Cassetto da quattro.", "Un cassetto da otto pezzi.", "Un cassetto da dodici pezzi."}},
    {"Poligono", "Il vecchio canale della ruota, pieno di calcinacci.", {"Tre bersagli fermi, trenta secondi.", "I bersagli scorrono sul binario.", "Spuntano e spariscono: bisogna essere svelti."}},
    {"Stanza della radio", "Un'antenna spezzata e una scrivania.", {"Due contratti fra cui scegliere, prima di ogni notte.", "Tre contratti fra cui scegliere.", "Quattro contratti fra cui scegliere."}},
    {"Dispensa", "Scaffali vuoti e topi.", {"Un pacco da portare via, ogni notte.", "Due pacchi per notte.", "Tre pacchi per notte."}},
    {"Sala dei trofei", "Vetri rotti e ragnatele.", {"In mostra i primi dieci reperti.", "In mostra venti reperti.", "Tutti e trenta, e un ricordo di ogni comandante."}},
    {"Dormitorio", "Un solaio dove piove dentro.", {"Due letti per chi hai liberato.", "Quattro letti.", "Sei letti: c'è posto per tutti."}},
}};
constexpr std::array<int, GRADI_STANZA> PREZZI{1200, 3000, 6500};

constexpr std::array<Persona, ABITANTI> PERSONE{{
    {"Ada", "cuoca", "Un pacco della dispensa non si paga.", "ada", 1, {"Siediti, c'è ancora minestra.", "Là sotto mangiavamo rape. Rape.", "Prendi il pane, che la notte è lunga.", "Se torni con del sale, stasera festa."}},
    {"Bruno", "muratore", "I lavori costano il quindici per cento in meno.", "bruno", 3, {"Un muro è onesto: o tiene o non tiene.", "Quelle pareti là sotto le ho tirate su io. So dove cedono.", "Dammi due giorni e un sacco di calce.", "La trave della sala regge altri cent'anni."}},
    {"Elsa", "armaiola", "Portare via un'arma costa la metà.", "elsa", 6, {"Questa l'ha fatta qualcuno che aveva fretta.", "Pulita, oliata, pronta. Riportamela.", "Il numero di matricola non mente mai.", "Un'arma sporca spara lo stesso. Una volta."}},
    {"Tito", "radiotelegrafista", "Un contratto in più da scegliere, e pagano un quinto in più.", "tito", 10, {"Punto, linea, punto. Stanotte parlano tutti.", "Ho sentito il tuo nome su tre frequenze.", "Se la radio là sotto tace, qui si sente meglio.", "C'è qualcuno che ascolta. Noi ascoltiamo lui."}},
    {"Nora", "guida", "Chi lascia una notte a metà riporta a casa l'arma che ha in mano.", "nora", 15, {"Conosco un sentiero che loro non hanno segnato.", "Se va male, torna verso il fiume.", "La neve parla: stanotte non è passato nessuno.", "Non correre. Chi corre si sente."}},
    {"Livio", "rigattiere", "Le armi si vendono a metà prezzo in più.", "livio", 21, {"Non chiedermi a chi la vendo.", "Questo pezzo? Lo piazzo prima dell'alba.", "Un orologio fermo vale più di uno che va male.", "Tutto ha un prezzo. Anche io, una volta."}},
}};
constexpr std::array<Provvista, PACCHI> PROVVISTE{{
    {"Cassetta di cura", "Una in tasca, da usare quando serve.", "cura"},
    {"Siero", "Una fiala in tasca.", "siero"},
    {"Due granate", "In più di quella che hai già.", "granata"},
    {"Scorta di colpi", "Sessanta corti e trenta lunghi.", "cartucce"},
    {"Borsa di monete", "Seicento, per la prima bottega.", "scrigno"},
    {"Capo da campo", "Un abito a sorte, già indosso.", "giubba_tela"},
}};
constexpr std::array<Contratto, CONTRATTI> CONTRATTI_{{
    {"Senza ritirate", "Finisci la notte senza cadere e senza tornare alla sosta.", 900, 0, true},
    {"Prima delle quattro", "Esci dal complesso entro le quattro.", 1400, 360, true},
    {"Mano leggera", "Non più di centodieci nemici in tutta la notte.", 2000, 110, true},
    {"Piazza pulita", "Abbatti almeno nove nemici su dieci.", 1000, 90, false},
    {"Nessuno ha sentito", "Sessanta nemici in silenzio.", 1500, 60, false},
    {"Tutto il lavoro", "Porta a termine cinque incarichi.", 1100, 5, false},
    {"Senza chiudere occhio", "Non riposare mai fra un piano e l'altro.", 700, 0, true},
    {"Filo di lama", "Venticinque nemici con il coltello.", 1300, 25, false},
    {"Niente raffiche", "Nessun nemico con il mitra o con la rotante.", 1500, 0, true},
    {"A mani piene", "Raccogli tre tesori su quattro.", 900, 75, false},
    {"Muri maestri", "Venti nemici con gli scoppi, l'arredamento o i crolli.", 1200, 20, false},
    {"Passaggi dimenticati", "Trova sei segreti su dieci.", 1400, 60, false},
}};
// solo superfici che il gioco distribuisce: chi non ha i file dell'originale vede la stessa casa
constexpr std::array<Pelle, PELLI> PELLI_{{
    {"Calce", Sup::calce, Sup::calce}, {"Graticcio", Sup::graticcio, Sup::graticcio}, {"Tavole", Sup::tavolato, Sup::tavolato}, {"Sasso", Sup::sasso, Sup::sasso},
    {"Cotto", Sup::cotto, Sup::cotto}, {"Tappezzeria", Sup::parato, Sup::calce}, {"Piastrelle", Sup::piastrella, Sup::calce}, {"Maiolica", Sup::maiolica, Sup::calce},
    {"Calcare", Sup::calcare, Sup::calcare}, {"Mattone annerito", Sup::fuliggine, Sup::fuliggine}, {"Lamiera", Sup::lamiera, Sup::rivetti}, {"Cemento", Sup::cemento, Sup::cemento},
}};
constexpr std::array<Suolo, SUOLI> SUOLI_{{{"Assito", Sup::assito}, {"Cotto a spina", Sup::ammattonato}, {"Selciato", Sup::selciato}, {"Lastre", Sup::pavimento}, {"Banchina", Sup::banchina}, {"Piastrelle", Sup::piastrella}}};
constexpr std::array<Chiarore, LUMI> LUMI_{{{"Lampada a olio", 2.3f, 1.75f, 1.0f}, {"Candela", 2.1f, 1.25f, 0.55f}, {"Luce chiara", 2.0f, 2.0f, 1.9f}, {"Verde bottiglia", 1.1f, 2.1f, 1.2f}, {"Azzurra", 1.1f, 1.6f, 2.4f}, {"Rossa", 2.3f, 0.8f, 0.6f}}};
constexpr std::array<Ornamento, ORNAMENTI> ORNAMENTI_{{{"Niente", "", 0}, {"Alberello", "alberello", 60}, {"Vaso", "vaso", 40}, {"Giara", "giara", 40}, {"Spighe", "spighe", 30}, {"Botte", "botte", 80}, {"Piantana", "piantana", 90},
    {"Valigie", "valigie", 70}, {"Remi", "remi", 50}, {"Stendardo", "stendardo", 150}, {"Lance", "lance", 200}, {"Armatura", "armatura", 600}, {"Scafandro", "scafandro", 700}}};

std::uint32_t rimescola(std::uint32_t a, std::uint32_t b) { Caso c(a * 2654435761u ^ (b + 0x9e3779b9u)); return c.intero(); }
int percento(int a, int b) { return b > 0 ? 100 * a / b : 0; }
}  // namespace

const Lavoro& lavoro(Stanza s) { return LAVORI[static_cast<std::size_t>(s)]; }
const Persona& persona(Abitante a) { return PERSONE[static_cast<std::size_t>(a)]; }
const Provvista& provvista(Pacco p) { return PROVVISTE[static_cast<std::size_t>(p)]; }
const Contratto& contratto(int k) { return CONTRATTI_[static_cast<std::size_t>(std::clamp(k, 0, CONTRATTI - 1))]; }
const Pelle& pelle(int k) { return PELLI_[static_cast<std::size_t>(std::clamp(k, 0, PELLI - 1))]; }
const Suolo& suolo(int k) { return SUOLI_[static_cast<std::size_t>(std::clamp(k, 0, SUOLI - 1))]; }
const Chiarore& lume(int k) { return LUMI_[static_cast<std::size_t>(std::clamp(k, 0, LUMI - 1))]; }
const Ornamento& ornamento(int k) { return ORNAMENTI_[static_cast<std::size_t>(std::clamp(k, 0, ORNAMENTI - 1))]; }

Avanzo avanzo(int k, const Spedizione& s) {
    if (k < 0 || k >= CONTRATTI) return {};
    Avanzo a{0, contratto(k).quanto};
    auto con = [&s](Causa c) { int n = 0; for (const Tentativo& t : s.diario) n += t.per_causa[static_cast<std::size_t>(c)]; return n; };
    switch (k) {
        case 0: a.fatto = s.cadute; break;
        case 1: a.fatto = s.minuti; break;
        case 2: a.fatto = s.abbattuti; for (const Tentativo& t : s.diario) if (!t.superato) a.fatto += t.abbattuti; break;      // anche quelli dei piani persi
        case 3: a.fatto = percento(s.abbattuti, s.nemici); break;
        case 4: a.fatto = s.silenziose; break;
        case 5: a.fatto = s.incarichi(); break;
        case 6: a.fatto = s.soste; break;
        case 7: a.fatto = con(Causa::lama); break;
        case 8: a.fatto = con(Causa::mitra) + con(Causa::rotante); break;
        case 9: a.fatto = percento(s.tesori, s.tesori_totali); break;
        case 10: a.fatto = con(Causa::scoppio) + con(Causa::ambiente); break;
        default: a.fatto = percento(s.segreti, s.segreti_totali); break;
    }
    const bool finita = s.stato == Spedizione::Stato::finita;
    if (contratto(k).limite) a.perduto = a.fatto > a.quanto;
    else a.perduto = finita && a.fatto < a.quanto;
    a.onorato = finita && !a.perduto;
    return a;
}

// --- chi c'è ------------------------------------------------------------------------------------------------------------

bool abita(const Carriera& c, Abitante a) { return static_cast<int>(a) < c.casa.letti() && c.conto(Conto::prigioniero) - c.fuori[static_cast<std::size_t>(Conto::prigioniero)] >= persona(a).liberati; }
int abitanti(const Carriera& c) { int n = 0; for (int k = 0; k < ABITANTI; ++k) n += abita(c, static_cast<Abitante>(k)); return n; }
int in_attesa(const Carriera& c) {
    int n = 0;
    for (const Persona& p : PERSONE) n += c.conto(Conto::prigioniero) - c.fuori[static_cast<std::size_t>(Conto::prigioniero)] >= p.liberati;
    return n - abitanti(c);
}

// --- i lavori -----------------------------------------------------------------------------------------------------------

int costo(const Carriera& c, Stanza s) {
    const int g = c.casa.grado(s);
    if (g >= GRADI_STANZA) return 0;
    const int p = PREZZI[static_cast<std::size_t>(g)];
    return abita(c, Abitante::bruno) ? p * 85 / 100 : p;
}
bool costruisci(Carriera& c, Stanza s) {
    const int p = costo(c, s);
    if (!p || c.casa.marchi < p) return false;
    c.casa.marchi -= p, ++c.casa.gradi[static_cast<std::size_t>(s)], ++c.conti[static_cast<std::size_t>(Conto::lavori)];
    return true;
}
bool arreda_angolo(Carriera& c, int angolo, int quale) {
    if (angolo < 0 || angolo >= ANGOLI || quale < 0 || quale >= ORNAMENTI) return false;
    std::uint8_t& q = c.casa.angoli[static_cast<std::size_t>(angolo)];
    const int differenza = ornamento(quale).costo - ornamento(q).costo / 2;
    if (q == quale || c.casa.marchi < differenza) return false;
    c.casa.marchi -= differenza, q = static_cast<std::uint8_t>(quale);
    return true;
}

// --- le armi e i pezzi --------------------------------------------------------------------------------------------------

int stima(const Carriera& c, const Arma& a) {
    const int v = prezzo(a) / 10;
    return abita(c, Abitante::livio) ? v * 3 / 2 : v;
}
int uscita(const Carriera& c, const Arma& a) {
    constexpr std::array<int, 5> PER{80, 160, 320, 640, 960};
    const int v = PER[static_cast<std::size_t>(a.rarita)];
    return abita(c, Abitante::elsa) ? v / 2 : v;
}
bool vendi(Carriera& c, std::size_t k) {
    std::vector<Arma>& v = c.casa.rastrelliera;
    if (k >= v.size()) return false;
    c.casa.marchi += stima(c, v[k]), v.erase(v.begin() + static_cast<std::ptrdiff_t>(k));
    if (c.casa.scelta == static_cast<int>(k)) c.casa.scelta = -1;
    else if (c.casa.scelta > static_cast<int>(k)) --c.casa.scelta;
    return true;
}
bool scegli(Carriera& c, std::size_t k) {
    if (k >= c.casa.rastrelliera.size()) return false;
    c.casa.scelta = c.casa.scelta == static_cast<int>(k) ? -1 : static_cast<int>(k);
    return true;
}
bool smonta(Carriera& c, std::size_t k, int posto) {
    Rifugio& r = c.casa;
    if (k >= r.rastrelliera.size() || posto < 0 || posto > 1 || static_cast<int>(r.cassetto.size()) >= r.cassetti()) return false;
    Arma& a = r.rastrelliera[k];
    Modulo& q = a.moduli[static_cast<std::size_t>(posto)];
    if (q == Modulo::niente || a.rarita == Rarita::unico) return false;                       // le uniche restano come sono
    r.cassetto.push_back(q), q = Modulo::niente;
    if (posto == 0) std::swap(a.moduli[0], a.moduli[1]);
    if (a.rarita < Rarita::cimelio) a.rarita = a.moduli[0] == Modulo::niente ? Rarita::comune : Rarita::campo;
    a.colpi = scheda(a).caricatore;
    return true;
}
bool rimonta(Carriera& c, std::size_t k, std::size_t pezzo) {
    Rifugio& r = c.casa;
    if (k >= r.rastrelliera.size() || pezzo >= r.cassetto.size() || !r.grado(Stanza::banco)) return false;
    Arma& a = r.rastrelliera[k];
    if (a.rarita == Rarita::unico) return false;
    const Montaggio m = monta(a, r.cassetto[pezzo]);
    if (!m.fatto) return false;
    if (m.tolto == Modulo::niente) r.cassetto.erase(r.cassetto.begin() + static_cast<std::ptrdiff_t>(pezzo));
    else r.cassetto[pezzo] = m.tolto;
    a.colpi = scheda(a).caricatore;
    return true;
}

// --- prima di partire ---------------------------------------------------------------------------------------------------

int quanti_pacchi(const Carriera& c) { return c.casa.grado(Stanza::dispensa); }
bool prepara(Carriera& c, Pacco p) {
    const auto segno = static_cast<std::uint8_t>(1u << static_cast<int>(p));
    if (c.casa.ha(p)) { c.casa.pacchi = static_cast<std::uint8_t>(c.casa.pacchi & ~segno); return true; }
    int n = 0;
    for (int k = 0; k < PACCHI; ++k) n += c.casa.ha(static_cast<Pacco>(k));
    if (n >= quanti_pacchi(c)) return false;
    c.casa.pacchi = static_cast<std::uint8_t>(c.casa.pacchi | segno);
    return true;
}
std::vector<int> bacheca(const Carriera& c) {               // cambia con ogni notte cominciata, non con ogni sguardo
    const int g = c.casa.grado(Stanza::radio);
    if (!g) return {};
    std::array<int, CONTRATTI> v{};
    for (int k = 0; k < CONTRATTI; ++k) v[static_cast<std::size_t>(k)] = k;
    Caso q(rimescola(static_cast<std::uint32_t>(c.conto(Conto::notti)), 0x6d756cu));
    for (int k = CONTRATTI - 1; k > 0; --k) std::swap(v[static_cast<std::size_t>(k)], v[static_cast<std::size_t>(q.fino(k + 1))]);
    return {v.begin(), v.begin() + 1 + g + abita(c, Abitante::tito)};
}
bool firma(Carriera& c, int k) {
    const std::vector<int> v = bacheca(c);
    if (std::find(v.begin(), v.end(), k) == v.end()) return false;
    c.casa.contratto = c.casa.contratto == k ? -1 : k;
    return true;
}
int spesa(const Carriera& c) {
    const Rifugio& r = c.casa;
    int v = r.scelta >= 0 && r.scelta < static_cast<int>(r.rastrelliera.size()) ? uscita(c, r.rastrelliera[static_cast<std::size_t>(r.scelta)]) : 0, n = 0;
    for (int k = 0; k < PACCHI; ++k) n += r.ha(static_cast<Pacco>(k));
    return v + COSTO_PACCO * std::max(0, n - abita(c, Abitante::ada));
}
void parti(Carriera& c, Spedizione& s) {
    Rifugio& r = c.casa;
    Corredo& q = s.corredo;
    // ciò che non ci sta sulla rastrelliera se lo prende il primo che passa: prima le meno pregiate, mai quella scelta
    while (static_cast<int>(r.rastrelliera.size()) > r.posti()) {
        std::size_t peggio = r.rastrelliera.size();
        for (std::size_t k = 0; k < r.rastrelliera.size(); ++k)
            if (static_cast<int>(k) != r.scelta && (peggio == r.rastrelliera.size() || pregio(r.rastrelliera[k]) < pregio(r.rastrelliera[peggio]))) peggio = k;
        vendi(c, peggio);
    }
    if (r.scelta >= 0 && r.scelta < static_cast<int>(r.rastrelliera.size())) {
        Arma a = r.rastrelliera[static_cast<std::size_t>(r.scelta)];
        if (const int v = uscita(c, a); r.marchi >= v) {
            r.marchi -= v, r.rastrelliera.erase(r.rastrelliera.begin() + r.scelta);
            const Scheda d = scheda(a);
            a.colpi = d.caricatore, a.caduti = 0;           // le tacche di stanotte si contano da capo: quelle vecchie restano nel legno
            const int k = a.corta() ? 0 : 2;
            q.armi[static_cast<std::size_t>(k)] = a, q.mano = k;
            q.riserva(d.calibro) = std::max(q.riserva(d.calibro), speciale(d.calibro) ? PRIMI[static_cast<std::size_t>(d.calibro)] : DA_BOTTEGA[static_cast<std::size_t>(d.calibro)]);
            if (a.rarita == Rarita::unico) q.uniche = static_cast<std::uint16_t>(q.uniche | 1u << static_cast<int>(a.modello));
        }
        r.scelta = -1;
    }
    Caso caso(rimescola(s.seme, 0x70616363u));
    bool offerto = abita(c, Abitante::ada);
    for (int k = 0; k < PACCHI; ++k) {
        const auto p = static_cast<Pacco>(k);
        if (!r.ha(p)) continue;
        if (!offerto && r.marchi < COSTO_PACCO) continue;
        if (!offerto) r.marchi -= COSTO_PACCO;
        offerto = false;
        switch (p) {
            case Pacco::cassetta: q.intasca({Tasca::cura, Modulo::niente}); break;
            case Pacco::fiala: q.intasca({Tasca::siero, Modulo::niente}); break;
            case Pacco::granate: q.granate = std::min(q.granate_massime(), q.granate + 2); break;
            case Pacco::colpi: q.aggiungi(Calibro::corto, 60), q.aggiungi(Calibro::lungo, 30); break;
            case Pacco::borsa: q.monete += 600; break;
            case Pacco::giubba: q.indossa(cuci(-1, Rarita::campo, caso)); break;
            default: break;
        }
    }
    r.pacchi = 0;
    s.contratto = r.contratto, r.contratto = -1;
    s.arrivo = q;
}

// --- al ritorno ---------------------------------------------------------------------------------------------------------

Rientro rincasa(Carriera& c, const Spedizione& s) {
    Rientro e;
    Rifugio& r = c.casa;
    e.finita = s.stato == Spedizione::Stato::finita, e.del_giorno = s.giorno > 0, e.contratto = s.contratto;
    if (!e.finita && s.riga == 0) return e;                 // chi non ha superato niente non porta niente
    const int parte = e.finita ? 1 : 2;
    e.moneta = std::max(0, s.corredo.monete) / 10 / parte, e.piani = Rifugio::PER_PIANO * s.riga / parte;
    if (s.contratto >= 0 && avanzo(s.contratto, s).onorato) {
        const int k = s.contratto;
        e.onorato = true, e.premio = contratto(k).premio * (abita(c, Abitante::tito) ? 120 : 100) / 100;
        ++r.onorati[static_cast<std::size_t>(k)], ++c.conti[static_cast<std::size_t>(Conto::contratti)];
    }
    // le armi di serie non vale la pena di riportarle; di un'unica ce n'è una sola
    auto riporta = [&](Arma a) {
        if (!a.c_e() || (a.rarita == Rarita::comune && fattura(a).di_serie())) return;
        const bool doppia = a.rarita == Rarita::unico && std::any_of(r.rastrelliera.begin(), r.rastrelliera.end(), [&](const Arma& q) { return q.rarita == Rarita::unico && q.modello == a.modello; });
        if (doppia || static_cast<int>(r.rastrelliera.size()) >= r.posti() + Rifugio::IN_ARRIVO) { e.moneta += stima(c, a); return; }
        a.colpi = scheda(a).caricatore;
        r.rastrelliera.push_back(a), e.armi.push_back(a);
    };
    if (e.finita) for (const Arma& a : s.corredo.armi) riporta(a);
    else if (abita(c, Abitante::nora)) riporta(s.corredo.arma());
    if (e.finita)
        for (const Tasca& t : s.corredo.tasche)
            if (t.tipo == Tasca::modulo && t.quale != Modulo::niente && static_cast<int>(r.cassetto.size()) < r.cassetti()) r.cassetto.push_back(t.quale), ++e.pezzi;
    r.marchi += e.totale();
    auto piu = [&c](Conto k, std::int64_t n) { c.conti[static_cast<std::size_t>(k)] += n; };
    piu(Conto::rientri, 1), piu(Conto::risparmi, e.totale()), piu(Conto::riportate, static_cast<std::int64_t>(e.armi.size()));
    if (e.del_giorno && e.finita && !r.del(s.giorno)) {     // vale la prima
        r.giorni.push_back({s.giorno, c.punti(s)});
        std::sort(r.giorni.begin(), r.giorni.end(), [](const Giornata& a, const Giornata& b) { return a.data < b.data; });
        if (r.giorni.size() > static_cast<std::size_t>(Rifugio::STORICO)) r.giorni.erase(r.giorni.begin());
        piu(Conto::giornaliere, 1), r.fila = std::max(r.fila, r.di_fila(s.giorno));
    }
    return e;
}

// --- la notte del giorno ------------------------------------------------------------------------------------------------

int giorno_numero(int d) {                                  // giorni dal primo marzo dell'anno zero
    const int g = d % 100, m = d / 100 % 100, a = d / 10000 - (m <= 2), era = a / 400, y = a - era * 400;
    return era * 146097 + y * 365 + y / 4 - y / 100 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + g - 1;
}
std::uint32_t seme_del_giorno(int d) { return 1 + rimescola(static_cast<std::uint32_t>(d), 0x67696f72u) % 999999999u; }
int rigore_del_giorno(int d) {                              // di domenica si riposa, il sabato si suda
    constexpr std::array<int, 7> R{0, 1, 0, 2, 1, 3, 4};
    return R[static_cast<std::size_t>((giorno_numero(d) + 3) % 7)];
}
Spedizione notte_del_giorno(int d) {
    Spedizione s(seme_del_giorno(d), rigore_del_giorno(d));
    s.giorno = d;
    return s;
}
const Giornata* Rifugio::del(int data) const {
    const auto k = std::find_if(giorni.begin(), giorni.end(), [data](const Giornata& g) { return g.data == data; });
    return k == giorni.end() ? nullptr : &*k;
}
int Rifugio::di_fila(int oggi) const {
    int n = 0, atteso = giorno_numero(oggi);
    for (auto k = giorni.rbegin(); k != giorni.rend(); ++k) {
        const int q = giorno_numero(k->data);
        if (q > atteso) continue;
        if (n == 0 && q == atteso - 1) atteso = q;          // oggi non l'ha ancora giocata: la striscia non è rotta
        if (q != atteso) break;
        ++n, --atteso;
    }
    return n;
}

// --- il fascicolo -------------------------------------------------------------------------------------------------------

void Rifugio::scrivi(std::ostream& s) const {
    s << "casa " << marchi << ' ' << scelta << ' ' << static_cast<int>(pacchi) << ' ' << contratto << ' ' << fila;
    for (int g : gradi) s << ' ' << g;
    for (int a : angoli) s << ' ' << a;
    s << "\nstile";
    for (const Tinteggio& t : stile) s << ' ' << static_cast<int>(t.muro) << ' ' << static_cast<int>(t.pavimento) << ' ' << static_cast<int>(t.luce);
    s << "\n";
    for (const Arma& a : rastrelliera)
        s << "arma " << immagine(a.modello) << ' ' << static_cast<int>(a.rarita) << ' ' << static_cast<int>(a.moduli[0]) << ' ' << static_cast<int>(a.moduli[1]) << ' ' << static_cast<int>(a.tratti[0]) << ' ' << static_cast<int>(a.tratti[1]) << ' ' << a.seme << ' ' << a.caduti << "\n";
    if (!cassetto.empty()) { s << "cassetto " << cassetto.size(); for (Modulo m : cassetto) s << ' ' << static_cast<int>(m); s << "\n"; }
    s << "onorati"; for (int n : onorati) s << ' ' << n;
    s << "\n";
    for (int k = 1; k <= MODELLI; ++k) if (const int n = tiro[static_cast<std::size_t>(k)]) s << "bersagli " << immagine(static_cast<Modello>(k)) << ' ' << n << "\n";
    for (const Giornata& g : giorni) s << "giorno " << g.data << ' ' << g.punti << "\n";
}
bool Rifugio::leggi(const std::string& parola, std::istream& q) {
    auto n = [&q](int a, int b) { int v = 0; q >> v; return std::clamp(v, a, b); };
    auto modello = [&q] { std::string s; q >> s; for (int k = 1; k <= MODELLI; ++k) if (s == immagine(static_cast<Modello>(k))) return static_cast<Modello>(k); return Modello::niente; };
    if (parola == "casa") {
        marchi = n(0, 99999999), scelta = n(-1, 99), pacchi = static_cast<std::uint8_t>(n(0, (1 << PACCHI) - 1)), contratto = n(-1, CONTRATTI - 1), fila = n(0, 99999);
        for (auto& g : gradi) g = static_cast<std::uint8_t>(n(0, GRADI_STANZA));
        for (auto& a : angoli) a = static_cast<std::uint8_t>(n(0, ORNAMENTI - 1));
    } else if (parola == "stile") {
        for (Tinteggio& t : stile) t.muro = static_cast<std::uint8_t>(n(0, PELLI - 1)), t.pavimento = static_cast<std::uint8_t>(n(0, SUOLI - 1)), t.luce = static_cast<std::uint8_t>(n(0, LUMI - 1));
    } else if (parola == "arma") {
        Arma a;
        a.modello = modello(), a.rarita = static_cast<Rarita>(n(0, 4));
        for (Modulo& m : a.moduli) { m = static_cast<Modulo>(n(0, static_cast<int>(Modulo::QUANTI) - 1)); if (m != Modulo::niente && !adatto(a.modello, m)) m = Modulo::niente; }
        for (Tratto& t : a.tratti) { t = static_cast<Tratto>(n(0, static_cast<int>(Tratto::QUANTI) - 1)); if (t != Tratto::niente && !adatto(a.modello, t)) t = Tratto::niente; }
        q >> a.seme, a.caduti = n(0, 9999999);
        if (q && a.c_e() && rastrelliera.size() < 12 + IN_ARRIVO) a.colpi = scheda(a).caricatore, rastrelliera.push_back(a);
    } else if (parola == "cassetto") {
        for (int k = n(0, 12); k > 0; --k) if (const auto m = static_cast<Modulo>(n(0, static_cast<int>(Modulo::QUANTI) - 1)); m != Modulo::niente) cassetto.push_back(m);
    } else if (parola == "onorati") {
        for (int& v : onorati) v = n(0, 9999999);
    } else if (parola == "bersagli") {
        const Modello m = modello();
        const int v = n(0, 99999);
        if (m != Modello::niente) tiro[static_cast<std::size_t>(m)] = v;
    } else if (parola == "giorno") {
        const Giornata g{n(20000101, 99991231), n(0, 9999999)};
        if (q && !del(g.data) && giorni.size() < static_cast<std::size_t>(STORICO)) giorni.push_back(g);
    } else return false;
    return true;
}
void Rifugio::in_regola() {
    if (scelta >= static_cast<int>(rastrelliera.size())) scelta = -1;
    if (static_cast<int>(cassetto.size()) > cassetti()) cassetto.resize(static_cast<std::size_t>(cassetti()));
    if (!grado(Stanza::radio)) contratto = -1;
    int n = 0;
    for (int k = 0; k < PACCHI; ++k) if (ha(static_cast<Pacco>(k)) && ++n > grado(Stanza::dispensa)) pacchi = static_cast<std::uint8_t>(pacchi & ~(1u << k));
    std::sort(giorni.begin(), giorni.end(), [](const Giornata& a, const Giornata& b) { return a.data < b.data; });
}

// --- il poligono --------------------------------------------------------------------------------------------------------

bool Tiro::adatta(const Arma& a) { if (!a.c_e()) return false; const Scheda::Modo m = scheda(a).modo; return m == Scheda::colpo || m == Scheda::dardo; }
int Tiro::anelli(const Punto& c, const Punto& p) {          // dieci anelli da poco più di due centimetri di cella
    const float d = std::sqrt((p.x - c.x) * (p.x - c.x) + (p.y - c.y) * (p.y - c.y) + (p.z - c.z) * (p.z - c.z));
    return std::max(0, 10 - static_cast<int>(d / 0.026f));
}
bool Tiro::comincia(Mondo& m, const Carriera& c, const Arma& a) {
    if (aperto_ || !adatta(a) || !c.casa.grado(Stanza::poligono)) return false;
    *this = {};
    for (std::size_t k = 0; k < m.cose.size(); ++k) if (m.cose[k].nome == "bersaglio") sagome_.push_back({k, m.cose[k].p});
    if (sagome_.empty()) return false;
    aperto_ = true, resta_ = DURATA + PRONTI, grado_ = c.casa.grado(Stanza::poligono), con_ = a.modello;
    const Scheda s = scheda(a);
    m.g.armi = {}, m.g.mano = m.g.prossima = a.corta() ? 0 : 1;
    m.g.arma() = a, m.g.arma().colpi = s.caricatore, m.g.scorta = {}, m.g.riserva(s.calibro) = 999, m.g.granate = 0;
    m.g.ricarica = m.g.attesa = m.g.cambio = 0;
    m.armato = false;
    sparati_ = m.g.sparati;
    return true;
}
bool Tiro::tic(Mondo& m) {
    if (!aperto_) return false;
    ++tempo_, ++da_ultimo_;
    m.armato = tempo_ > PRONTI;
    for (std::size_t k = 0; k < sagome_.size(); ++k) {      // scorrono di lato; al terzo grado una alla volta sta su
        Cosa& c = m.cose[sagome_[k].cosa];
        const float t = static_cast<float>(tempo_) / static_cast<float>(TIC), fase = static_cast<float>(k) * 2.1f;
        if (grado_ >= 2) c.p.y = sagome_[k].base.y + 0.42f * std::sin(t * (0.9f + 0.25f * static_cast<float>(k)) + fase);
        if (grado_ >= 3) { const int giro = tempo_ / (TIC * 5 / 4), q = static_cast<int>(k); c.presente = q == (giro * 2 + giro / 3) % 3 || (giro * 5 + q * 3) % 4 == 0; }      // almeno una c'è sempre
    }
    const Scheda s = scheda(m.g.arma());
    if (m.armato) {
        colpi_ = m.g.sparati - sparati_;
        for (const Urto& u : m.urti) {
            if (u.che != Materia::legno) continue;
            for (const Sagoma& q : sagome_) {
                const Cosa& c = m.cose[q.cosa];
                if (!c.presente || std::abs(u.p.x - c.p.x) > 0.35f || std::abs(u.p.y - c.p.y) > 0.40f) continue;
                const Punto centro{u.p.x, c.p.y, c.p.z + CENTRO};       // conta quanto si è lontani di lato e in altezza
                ultimo_ = anelli(centro, u.p), da_ultimo_ = 0, punti_ += static_cast<float>(ultimo_) / static_cast<float>(std::max(1, s.pallini));
                break;
            }
        }
    }
    if (--resta_ > 0) return false;
    smetti(m);
    return true;
}
void Tiro::smetti(Mondo& m) {
    if (!aperto_) return;
    aperto_ = false, m.armato = false;
    for (const Sagoma& q : sagome_) m.cose[q.cosa].p = q.base, m.cose[q.cosa].presente = true;
}
bool segna_tiro(Carriera& c, const Tiro& t) {
    if (t.con() == Modello::niente || !t.colpi()) return false;
    ++c.conti[static_cast<std::size_t>(Conto::serie_tiro)];
    int& v = c.casa.tiro[static_cast<std::size_t>(t.con())];
    if (t.punti() <= v) return false;
    v = t.punti();
    return true;
}

}  // namespace officina
