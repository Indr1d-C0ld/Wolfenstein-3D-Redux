#include "nucleo/pregi.hpp"

#include <algorithm>
#include <cstdlib>
#include <string_view>

namespace officina {

namespace {
using enum Vantaggio;
struct Voce { const char* testo; int tetto; char segno; };      // segno: + o - per cento, 'n' un numero, 'x' senza numero
constexpr std::array<Voce, static_cast<std::size_t>(QUANTI)> VOCI{{
    {"dispersione dei colpi", 60, '-'}, {"rinculo", 60, '-'}, {"tempo di ricarica", 45, '-'}, {"danno alla testa", 80, '+'}, {"danno dei colpi corti", 40, '+'}, {"danno dei colpi lunghi", 40, '+'},
    {"rapidità del coltello", 80, '+'}, {"danno a chi non ti ha visto", 120, '+'}, {"rumore dei passi", 80, '-'}, {"visibilità", 50, '-'}, {"velocità", 18, '+'}, {"danno subìto", 45, '-'},
    {"effetto delle cure", 100, '+'}, {"durata del siero", 150, '+'}, {"danno da scoppi, fuoco e vapori", 75, '-'}, {"colpi in tasca", 100, '+'}, {"granate alla cintura", 4, 'n'}, {"forza delle granate", 80, '+'},
    {"moneta dai tesori", 100, '+'}, {"prezzi della bottega", 40, '-'}, {"fortuna nelle casse", 200, '+'}, {"fiuto", 2, 'n'}, {"esperienza", 50, '+'},
    {"Conoscere il carattere di un nemico vale un quarto di danno in più", 1, 'x'}, {"Da abbassati non fai alcun rumore", 1, 'x'}, {"Una volta per piano, il colpo che ti ucciderebbe ti lascia in piedi", 1, 'x'},
    {"Una granata su tre resta in tasca", 1, 'x'}, {"Le casse offrono tre pezzi", 1, 'x'}}};

constexpr std::array<Perizia, PERIZIE> VOCI_PERIZIE{{
    {Ramo::tiratore, "Mano ferma", mira, 8, 3, 0, "I colpi si allargano meno, fermi o in corsa."},
    {Ramo::tiratore, "Spalla salda", rinculo, 10, 3, 0, "L'arma sale meno e torna prima al suo posto."},
    {Ramo::tiratore, "Dita svelte", ricarica, 7, 3, 2, "Ogni ricarica dura meno, la finestra buona resta."},
    {Ramo::tiratore, "Punto debole", testa, 10, 3, 4, "Sopra il colletto si fa più male."},
    {Ramo::tiratore, "Occhio clinico", clinico, 1, 1, 7, "Chi hai osservato abbastanza da capirne il carattere non ha più segreti: un quarto di danno in più."},
    {Ramo::ombra, "Passo leggero", passo, 15, 3, 0, "Chi è di ronda ti sente da meno lontano."},
    {Ramo::ombra, "Penombra", Vantaggio::ombra, 8, 3, 0, "La stessa luce ti scopre un poco meno."},
    {Ramo::ombra, "Filo", lama, 15, 3, 2, "Il coltello parte e torna più in fretta."},
    {Ramo::ombra, "Agguato", agguato, 20, 3, 4, "Il primo colpo su chi non sospetta vale di più."},
    {Ramo::ombra, "Felpato", felpato, 1, 1, 7, "Abbassati non si fa più rumore, nemmeno sulle grate."},
    {Ramo::tempra, "Scorza", scorza, 5, 3, 0, "Ogni ferita pesa un poco meno."},
    {Ramo::tempra, "Fiato", corsa, 3, 3, 0, "Si corre di più, e si cammina più svelti in silenzio."},
    {Ramo::tempra, "Medicazioni", cure, 15, 3, 2, "Una cassetta, un pasto e un medico rendono di più."},
    {Ramo::tempra, "Sangue saldo", siero, 25, 3, 4, "Il siero dura più a lungo."},
    {Ramo::tempra, "Ultimo fiato", fiato, 1, 1, 7, "Una volta per piano il colpo di troppo ti lascia in piedi, per un soffio."},
    {Ramo::artificiere, "Giberne", scorta, 15, 3, 0, "Più colpi in tasca, corti e lunghi."},
    {Ramo::artificiere, "Pelle dura", ignifugo, 15, 3, 0, "Scoppi, colate e vapori fanno meno danno."},
    {Ramo::artificiere, "Gancio in più", granate, 1, 2, 2, "Una granata in più alla cintura."},
    {Ramo::artificiere, "Carica piena", scoppio, 12, 3, 4, "Le tue granate arrivano più lontano e più forte."},
    {Ramo::artificiere, "Parsimonia", parsimonia, 1, 1, 7, "Una granata su tre non si consuma."},
    {Ramo::rigattiere, "Mano lunga", moneta, 10, 3, 0, "Ogni tesoro rende di più."},
    {Ramo::rigattiere, "Contrattare", sconto, 7, 3, 0, "La bottega chiede meno."},
    {Ramo::rigattiere, "Fiuto", fiuto, 1, 2, 2, "La pianta segna le casse; al secondo grado anche reperti ed equipaggiamento."},
    {Ramo::rigattiere, "Buona stella", fortuna, 20, 3, 4, "Dalle casse esce più spesso qualcosa di buono."},
    {Ramo::rigattiere, "Terza scelta", terza, 1, 1, 7, "Ogni cassa mette sul bordo un pezzo in più."},
}};

// Che cosa fa un capo già da comune; i pregi si aggiungono
struct Capo { const char *nome, *figura; std::array<Indumento::Pregio, 2> suoi; };
constexpr std::array<Capo, Indumento::MODELLI> CAPI{{
    {"Giacca di tela", "giubba_tela", {{{scorza, 5}, {scorta, 8}}}}, {"Giubba imbottita", "giubba_imbot", {{{scorza, 12}, {corsa, -3}}}}, {"Cappotto scuro", "giubba_scura", {{{Vantaggio::ombra, 12}, {}}}}, {"Grembiule da fonditore", "giubba_cuoio", {{{ignifugo, 30}, {scorza, 4}}}},
    {"Scarponi chiodati", "stivali_chiod", {{{corsa, 6}, {passo, -15}}}}, {"Stivali di feltro", "stivali_felt", {{{passo, 28}, {}}}}, {"Stivali da sella", "stivali_sella", {{{corsa, 4}, {}}}}, {"Scarpe di corda", "stivali_corda", {{{passo, 14}, {lama, 12}}}},
    {"Cinturone", "cintura_cuoio", {{{scorta, 25}, {}}}}, {"Cintura da geniere", "cintura_gen", {{{granate, 1}, {}}}}, {"Tracolla medica", "cintura_med", {{{cure, 25}, {}}}}, {"Bandoliera", "cintura_band", {{{ricarica, 9}, {}}}},
    {"Moneta forata", "amuleto_mon", {{{moneta, 15}, {}}}}, {"Dente di lupo", "amuleto_dente", {{{agguato, 25}, {}}}}, {"Ferro di cavallo", "amuleto_ferro", {{{fortuna, 30}, {}}}}, {"Bussola ferma", "amuleto_buss", {{{fiuto, 1}, {}}}},
}};
// Pregi possibili per posto, con il minimo e il massimo a rarità bassa; crescono di metà a ogni gradino
struct Sorte { Vantaggio che; int da, a; };
const std::vector<Sorte>& sorte(int posto) {
    static const std::array<std::vector<Sorte>, 4> S{{
        {{scorza, 3, 5}, {Vantaggio::ombra, 4, 7}, {ignifugo, 8, 14}, {siero, 12, 20}, {cure, 8, 14}, {scorta, 6, 12}, {esperienza, 3, 5}},
        {{corsa, 2, 3}, {passo, 8, 13}, {Vantaggio::ombra, 3, 6}, {ignifugo, 6, 12}, {agguato, 8, 14}, {lama, 8, 14}},
        {{scorta, 8, 15}, {ricarica, 4, 6}, {scoppio, 7, 12}, {rinculo, 5, 9}, {cure, 8, 14}, {corti, 3, 5}, {lunghi, 3, 5}, {granate, 1, 1}},
        {{fortuna, 10, 18}, {moneta, 6, 11}, {sconto, 3, 5}, {testa, 6, 10}, {mira, 5, 8}, {esperienza, 3, 6}, {agguato, 8, 14}}}};
    return S[static_cast<std::size_t>(posto)];
}
struct Unico { int modello; const char *nome, *storia; std::array<Indumento::Pregio, 3> pregi; };
constexpr std::array<Unico, 8> UNICI{{
    {2, "La giubba del disertore", "Dentro la fodera c'è un nome cancellato tre volte.", {{{scorza, 10}, {corsa, 5}, {fiato, 1}}}},
    {3, "Mezzanotte", "Nessuno ricorda chi lo portava. È questo il punto.", {{{Vantaggio::ombra, 16}, {agguato, 30}, {passo, 15}}}},
    {6, "I passi di nessuno", "Il ciabattino li ha fatti per una scommessa e l'ha vinta.", {{{felpato, 1}, {passo, 20}, {corsa, 4}}}},
    {7, "Sette leghe", "La suola è nuova. Le strade che ha fatto, no.", {{{corsa, 9}, {siero, 40}, {ignifugo, 15}}}},
    {10, "La santabarbara", "C'è posto per una in più. C'è sempre posto per una in più.", {{{granate, 2}, {scoppio, 25}, {ignifugo, 20}}}},
    {12, "Il conto alla rovescia", "Ogni tasca è numerata. Manca il numero uno.", {{{ricarica, 14}, {scorta, 25}, {corti, 10}}}},
    {13, "Il resto del re", "La moneta che non ha mai voluto dietro.", {{{moneta, 35}, {sconto, 12}, {fortuna, 40}}}},
    {16, "La bussola del cartografo", "Non segna il nord. Segna quello che cerchi.", {{{fiuto, 2}, {terza, 1}, {esperienza, 10}}}},
}};
const Unico& unico(int modello) { return *std::find_if(UNICI.begin(), UNICI.end(), [modello](const Unico& u) { return u.modello == modello; }); }
bool ha_unico(int modello) { return std::any_of(UNICI.begin(), UNICI.end(), [modello](const Unico& u) { return u.modello == modello; }); }
// "Stivali di feltro del gatto": il pregio più forte dà il nome
const char* detto(Vantaggio q) {
    switch (q) {
        case mira: return "del cecchino"; case rinculo: return "della roccia"; case ricarica: return "del prestigiatore"; case testa: return "del boia"; case corti: return "del pistolero"; case lunghi: return "del cacciatore";
        case lama: return "del macellaio"; case agguato: return "della vipera"; case passo: return "del gatto"; case Vantaggio::ombra: return "della nebbia"; case corsa: return "della lepre"; case scorza: return "dell'orso";
        case cure: return "del medico"; case siero: return "dell'alchimista"; case ignifugo: return "del pompiere"; case scorta: return "del mulo"; case granate: case scoppio: return "del dinamitardo"; case moneta: return "dell'usuraio";
        case sconto: return "del mercante"; case fortuna: return "del baro"; case esperienza: return "del vecchio"; default: return "";
    }
}

constexpr std::array<Reperto, REPERTI> TUTTI{{
    // il tempo
    {"clessidra", "Clessidra da tavolo", "La sabbia scende ancora. Misura quattro minuti, non tre.", Rarita::comune, 180},
    {"sveglia", "Sveglia da campo", "Suona alle cinque, sempre, anche senza corda.", Rarita::campo, 320},
    {"orologio", "Orologio da tasca", "Sul coperchio, due iniziali e una data che non è ancora arrivata.", Rarita::scelto, 800},
    {"metronomo", "Metronomo di palissandro", "Batte più lento quando qualcuno ascolta.", Rarita::campo, 420},
    {"astrolabio", "Astrolabio d'ottone", "Le stelle incise non sono le nostre.", Rarita::cimelio, 2200},
    // la musica
    {"armonica", "Armonica ammaccata", "Manca una sola nota. Chi la suonava ha imparato a farne a meno.", Rarita::comune, 150},
    {"campanella", "Campanella di bronzo", "Serviva a chiamare a tavola duecento uomini.", Rarita::comune, 200},
    {"tromba", "Tromba da segnali", "Conosce un solo ordine: tornare a casa.", Rarita::campo, 450},
    {"carillon", "Carillon smaltato", "Una ninna nanna che nessuno del presidio ammette di riconoscere.", Rarita::scelto, 900},
    {"violino", "Violino del liutaio cieco", "La vernice è rossa come il giorno in cui è stato finito.", Rarita::cimelio, 2600},
    // lo scrittoio
    {"calamaio", "Calamaio d'argento", "L'inchiostro è secco dal giorno dell'ultima lettera.", Rarita::comune, 220},
    {"sigillo", "Sigillo e ceralacca", "Con questo si aprono più porte che con una chiave.", Rarita::campo, 380},
    {"lente", "Lente da filatelico", "Ingrandisce tutto, tranne le bugie.", Rarita::campo, 340},
    {"globo", "Mappamondo tascabile", "Tre isole non esistono. Una sì, ma nessuno l'ha più trovata.", Rarita::scelto, 950},
    {"cifrario", "Disco cifrante", "Due alfabeti che girano uno dentro l'altro. Uno è inventato.", Rarita::cimelio, 2400},
    // il guardaroba
    {"anello", "Anello con castone", "Troppo piccolo per un generale, troppo grande per una bugia.", Rarita::campo, 500},
    {"spilla", "Spilla a libellula", "Le ali sono smalto a giorno: la luce ci passa attraverso.", Rarita::scelto, 850},
    {"ventaglio", "Ventaglio di madreperla", "Dipinto da due mani diverse che non si sono mai incontrate.", Rarita::comune, 240},
    {"pettine", "Pettine d'avorio", "Ventidue denti. Il ventitreesimo è una lima.", Rarita::campo, 360},
    {"diadema", "Diadema della contessa", "Assicurato per una cifra che il castello non vale.", Rarita::unico, 6000},
    // gli scavi
    {"lucerna", "Lucerna di terracotta", "Ha ancora il segno del pollice di chi l'ha fatta.", Rarita::comune, 160},
    {"anfora", "Anforetta da profumo", "Tappata da duemila anni. Meglio lasciarla così.", Rarita::campo, 400},
    {"statuetta", "Statuetta votiva", "Sorride. Nella fotografia dell'archivio non sorrideva.", Rarita::scelto, 1000},
    {"maschera", "Maschera di bronzo", "Gli occhi sono vuoti, eppure ti seguono fino alla porta.", Rarita::cimelio, 2800},
    {"scarabeo", "Scarabeo di lapislazzuli", "Sul ventre, una riga di segni che nessuno ha voluto tradurre.", Rarita::unico, 5200},
    // il laboratorio
    {"valvola", "Valvola al tungsteno", "Fredda da anni. Il filamento, però, è ancora arancione.", Rarita::comune, 190},
    {"bilancina", "Bilancina da speziale", "Pende sempre un poco a sinistra. Conviene saperlo.", Rarita::campo, 430},
    {"microscopio", "Microscopio d'ottone", "Sul vetrino è rimasto qualcosa che si muove.", Rarita::scelto, 980},
    {"prisma", "Prisma di cristallo", "Scompone la luce in otto colori.", Rarita::cimelio, 2500},
    {"meteorite", "Scheggia di meteorite", "Pesa come una mela e scalda come una mano.", Rarita::unico, 5600},
}};
}  // namespace

const char* nome(Rarita r) { constexpr const char* n[] = {"Comune", "Da campo", "Scelto", "Cimelio", "Unico"}; return n[static_cast<std::size_t>(r)]; }
int tetto(Vantaggio q) { return VOCI[static_cast<std::size_t>(q)].tetto; }
std::string scritto(Vantaggio q, int quanto) {
    if (q == QUANTI) return "";
    const Voce& v = VOCI[static_cast<std::size_t>(q)];
    if (q == fiuto) return quanto > 1 ? "Casse, reperti ed equipaggiamento sulla pianta" : "Casse sulla pianta";
    if (v.segno == 'x') return v.testo;
    const bool su = v.segno == '-' ? quanto < 0 : quanto >= 0;
    return std::string(su ? "+" : "-") + std::to_string(std::abs(quanto)) + (v.segno == 'n' ? " " : "% ") + v.testo;
}

const char* nome(Ramo r) { constexpr const char* n[] = {"Tiratore", "Ombra", "Tempra", "Artificiere", "Rigattiere"}; return n[static_cast<std::size_t>(r)]; }
const char* motto(Ramo r) { constexpr const char* n[] = {"Un colpo, una risposta.", "Chi non c'è non si ferisce.", "Ancora in piedi.", "Si conta, poi si lancia.", "Tutto ha un prezzo."}; return n[static_cast<std::size_t>(r)]; }
const Perizia& perizia(int k) { return VOCI_PERIZIE[static_cast<std::size_t>(k)]; }

int Addestramento::spesi() const { int s = 0; for (const std::uint8_t g : gradi) s += g; return s; }
int Addestramento::spesi(Ramo r) const { int s = 0; for (int k = 0; k < PERIZIE; ++k) if (perizia(k).ramo == r) s += gradi[static_cast<std::size_t>(k)]; return s; }
bool Addestramento::puo(int k, int liberi) const {
    if (k < 0 || k >= PERIZIE || liberi < 1) return false;
    const Perizia& p = perizia(k);
    return gradi[static_cast<std::size_t>(k)] < p.gradi && spesi(p.ramo) >= p.soglia;
}
void Addestramento::somma(Vantaggi& v) const { for (int k = 0; k < PERIZIE; ++k) v.aggiungi(perizia(k).che, perizia(k).quanto * gradi[static_cast<std::size_t>(k)]); }

const char* nome(Indumento::Posto p) { constexpr const char* n[] = {"Giubba", "Stivali", "Cintura", "Portafortuna"}; return n[p]; }
void Indumento::somma(Vantaggi& v) const {
    if (!c_e()) return;
    for (const Pregio& p : CAPI[modello - 1u].suoi) if (p.che != QUANTI) v.aggiungi(p.che, p.quanto);
    for (const Pregio& p : pregi) if (p.che != QUANTI) v.aggiungi(p.che, p.quanto);
}
std::string nome(const Indumento& a) {
    if (!a.c_e()) return "";
    if (a.rarita == Rarita::unico) return unico(a.modello).nome;
    std::string s = CAPI[a.modello - 1u].nome;
    int forte = 0;
    Vantaggio q = QUANTI;
    for (const Indumento::Pregio& p : a.pregi) if (p.che != QUANTI && p.quanto * 100 / tetto(p.che) > forte) forte = p.quanto * 100 / tetto(p.che), q = p.che;
    return q == QUANTI ? s : s + " " + detto(q);
}
const char* storia(const Indumento& a) { return a.c_e() && a.rarita == Rarita::unico ? unico(a.modello).storia : ""; }
const char* immagine(const Indumento& a) { return a.c_e() ? CAPI[a.modello - 1u].figura : ""; }
std::size_t propri(const Indumento& a) { return a.c_e() ? static_cast<std::size_t>(std::count_if(CAPI[a.modello - 1u].suoi.begin(), CAPI[a.modello - 1u].suoi.end(), [](const auto& p) { return p.che != QUANTI; })) : 0; }
std::vector<std::string> effetti(const Indumento& a) {
    std::vector<std::string> v;
    if (!a.c_e()) return v;
    for (const auto& p : CAPI[a.modello - 1u].suoi) if (p.che != QUANTI) v.push_back(scritto(p.che, p.quanto));
    for (const auto& p : a.pregi) if (p.che != QUANTI) v.push_back(scritto(p.che, p.quanto));
    return v;
}
int pregio(const Indumento& a) {
    if (!a.c_e()) return 0;
    int v = 20 + 12 * static_cast<int>(a.rarita);
    for (const auto& p : a.pregi) if (p.che != QUANTI) v += 100 * p.quanto / tetto(p.che);
    return v;
}
int prezzo(const Indumento& a) {
    if (!a.c_e()) return 0;
    constexpr int BASE[] = {500, 1100, 2200, 4200, 8000};
    return (BASE[static_cast<std::size_t>(a.rarita)] + 12 * pregio(a)) / 100 * 100;
}
Indumento cuci(int posto, Rarita r, Caso& c) {
    Indumento a;
    const int p = posto < 0 ? c.fino(Indumento::POSTI) : posto;
    a.modello = static_cast<std::uint8_t>(p * 4 + 1 + c.fino(4)), a.rarita = r;
    if (r == Rarita::unico) {
        while (!ha_unico(a.modello)) a.modello = static_cast<std::uint8_t>(p * 4 + 1 + c.fino(4));
        a.pregi = unico(a.modello).pregi;
        return a;
    }
    const auto& s = sorte(p);
    const int quanti = std::min(3, static_cast<int>(r));
    for (int k = 0; k < quanti;) {
        const Sorte& q = s[static_cast<std::size_t>(c.fino(static_cast<int>(s.size())))];
        if (std::any_of(a.pregi.begin(), a.pregi.end(), [&q](const auto& g) { return g.che == q.che; })) continue;
        const float cresce = q.a == 1 ? 1.0f : 1.0f + 0.5f * static_cast<float>(static_cast<int>(r) - 1);
        a.pregi[static_cast<std::size_t>(k++)] = {q.che, static_cast<std::int8_t>(static_cast<float>(q.da + c.fino(q.a - q.da + 1)) * cresce)};
    }
    return a;
}

const Reperto& reperto(int k) { return TUTTI[static_cast<std::size_t>(k)]; }
const char* serie(int k) { constexpr const char* n[] = {"Il tempo", "La musica", "Lo scrittoio", "Il guardaroba", "Gli scavi", "Il laboratorio"}; return n[k]; }
int reperto_di(const std::string& sigla) {
    for (int k = 0; k < REPERTI; ++k) if (sigla == reperto(k).sigla) return k;
    return -1;
}
int reperto_a_sorte(Rarita minima, int buona, Caso& c) {
    constexpr float PESO[] = {50, 26, 13, 3.5f, 0.8f};         // una raccolta intera chiede una ventina di notti
    std::array<float, REPERTI> p{};
    float somma = 0;
    std::array<int, 5> quanti{};
    for (const Reperto& r : TUTTI) ++quanti[static_cast<std::size_t>(r.rarita)];
    for (std::size_t k = 0; k < p.size(); ++k) {
        const auto r = static_cast<std::size_t>(TUTTI[k].rarita);
        p[k] = TUTTI[k].rarita < minima ? 0.0f : PESO[r] / static_cast<float>(quanti[r]) * (r >= 2 ? 1.0f + 0.01f * static_cast<float>(buona) : 1.0f);
        somma += p[k];
    }
    float v = c.uno() * somma;
    for (std::size_t k = 0; k < p.size(); ++k) if (p[k] > 0 && (v -= p[k]) < 0) return static_cast<int>(k);
    return REPERTI - 1;
}

}  // namespace officina
