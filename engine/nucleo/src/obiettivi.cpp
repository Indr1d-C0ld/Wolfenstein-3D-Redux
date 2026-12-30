#include "nucleo/obiettivi.hpp"

#include <algorithm>
#include <bit>
#include <cstring>

#include "nucleo/carriera.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/incarichi.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

namespace {
using F = Fatti;
using N = std::int64_t;
constexpr auto FERRO = Metallo::ferro, BRONZO = Metallo::bronzo, ARGENTO = Metallo::argento, ORO = Metallo::oro;
constexpr bool NASCOSTO = true, IN_VISTA = false;
constexpr int POCHI = 3;                                    // un piano con meno nemici di così non fa testo

template <Conto C> N somma(const F& f) { return f.di(C); }
bool pieno(const F& f) { return f.superato() && static_cast<int>(f.mondo->guardie.size()) > POCHI; }
N nemici(const F& f) {
    N n = 0;
    for (int k = static_cast<int>(Conto::guardie); k <= static_cast<int>(Conto::capostazione); ++k) n += f.di(static_cast<Conto>(k));
    return n;
}
N comandanti(const F& f) { return f.di(Conto::castellano) + f.di(Conto::primario) + f.di(Conto::fonditore) + f.di(Conto::palombaro) + f.di(Conto::capostazione); }
template <int R> N vinto(const F& f) { return f.carriera.rigore_vinto >= R; }
N serie_finite(const F& f) {
    N n = 0;
    for (int s = 0; s < SERIE; ++s) n += f.carriera.completa(s);
    return n;
}
template <class P> N indossati(const F& f, P&& vale) {
    const Corredo* c = f.corredo();
    return c ? std::count_if(c->vesti.begin(), c->vesti.end(), [&](const Indumento& a) { return a.c_e() && vale(a); }) : 0;
}
template <class V> N la_migliore(const F& f, V&& vale) {      // fra le armi che si hanno addosso
    N n = 0;
    if (const Corredo* c = f.corredo()) for (const Arma& a : c->armi) if (a.c_e()) n = std::max<N>(n, vale(a));
    return n;
}
template <class P> N rotte(const F& f, P&& quale) { return f.mondo ? std::count_if(f.mondo->cose.begin(), f.mondo->cose.end(), [&](const Cosa& c) { return !c.presente && quale(c); }) : 0; }
bool svolto(const F& f, Incarico i) { return f.mondo && f.mondo->impegno.quale == i && f.mondo->impegno.stato == Impegno::fatto; }
bool disegnata_bene(const F& f) { return f.bozza && f.bozza->buona(); }

bool allagato(const F& f) { return f.superato() && f.mondo->mappa().allagabile(); }
bool ferrato(const F& f) { return f.superato() && !f.mondo->linee.empty(); }
bool di_sund(const F& f) { return allagato(f) && std::any_of(f.mondo->guardie.begin(), f.mondo->guardie.end(), [](const Guardia& a) { return a.tipo == Tipo::palombaro; }); }

constexpr std::array<Obiettivo, OBIETTIVI> TAVOLA{{
    // --- la notte
    {"si_sale", "Si sale", "Supera un piano.", FERRO, IN_VISTA, 1, somma<Conto::piani>},
    {"giro", "Giro di ricognizione", "In una notte sola, supera piani di quattro caratteri diversi, comando a parte.", BRONZO, IN_VISTA, 4, [](const F& f) -> N {
        unsigned visti = 0;
        if (f.notte) for (int r = 0; r < f.notte->riga; ++r) if (const int c = f.notte->strada[static_cast<std::size_t>(r)]; c >= 0) if (const Piano& p = f.notte->piano(r, c); !p.capo()) visti |= 1u << static_cast<int>(p.carattere);
        return std::popcount(visti); }},
    {"aria", "Aria fresca", "Finisci una notte: nove piani, e poi fuori.", BRONZO, IN_VISTA, 1, somma<Conto::vinte>},
    {"quattro", "Prima del lattaio", "Finisci una notte entro le quattro del mattino.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.finita() && f.notte->minuti <= 360; }},
    {"un_fiato", "Tutta d'un fiato", "Finisci una notte senza ritirarti mai.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.finita() && f.notte->cadute == 0; }},
    {"ascensorista", "Ascensorista", "Cinquanta piani superati.", ARGENTO, IN_VISTA, 50, somma<Conto::piani>},
    {"di_casa", "Ormai di casa", "Dieci notti finite.", ORO, IN_VISTA, 10, somma<Conto::vinte>},
    {"giorno", "Occhiali da sole", "Finisci una notte quando il sole è già alto.", BRONZO, NASCOSTO, 1, [](const F& f) -> N { return f.finita() && f.notte->alba(); }},
    // --- i comandanti
    {"castellano", "Canne fredde", "Abbatti il colonnello Varn, il Castellano.", BRONZO, IN_VISTA, 1, somma<Conto::castellano>},
    {"primario", "Fine del turno", "Abbatti il dottor Raske, il Primario.", BRONZO, IN_VISTA, 1, somma<Conto::primario>},
    {"fonditore", "Forno spento", "Abbatti mastro Grell, il Fonditore.", BRONZO, IN_VISTA, 1, somma<Conto::fonditore>},
    {"sospeso", "Conto in sospeso", "Abbatti un comandante che porta ancora i segni del tentativo di prima.", BRONZO, NASCOSTO, 1, [](const F& f) -> N {
        return f.notte && f.notte->stato == Spedizione::Stato::dentro && f.notte->ferite > 0 && f.comando() && f.mondo->comandante() < 0; }},
    {"udienza", "Udienza breve", "Supera un piano di comando in meno di un minuto e mezzo.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.superato() && f.comando() && f.mondo->tempo < 90 * TIC; }},
    {"guanti", "Guanti bianchi", "Supera un piano di comando subendo meno di venti punti di danno.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.superato() && f.comando() && f.mondo->g.subiti < 20; }},
    {"stroncate", "Carriere stroncate", "Cinquanta comandanti abbattuti.", ORO, IN_VISTA, 50, comandanti},
    {"chirurgia", "Chirurgia", "Supera un piano di comando con il comandante a terra, e al massimo altri cinque.", ORO, NASCOSTO, 1, [](const F& f) -> N { return f.superato() && f.comando() && f.mondo->g.abbattuti <= 6; }},
    // --- ombra
    {"zitto", "Zitto", "Elimina qualcuno prima che si accorga di te.", FERRO, IN_VISTA, 1, somma<Conto::silenziose>},
    {"tappeto", "Sotto il tappeto", "Trascina un caduto dalla luce fin dove è buio.", BRONZO, IN_VISTA, 1, [](const F& f) -> N { return f.note && f.note->nascosto; }},
    {"appello", "Appello deserto", "Sei eliminazioni silenziose in un piano solo.", BRONZO, IN_VISTA, 6, [](const F& f) -> N { return f.mondo ? f.mondo->g.silenziose : 0; }},
    {"canna_pulita", "Canna pulita", "Supera un piano senza sparare un colpo.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return pieno(f) && f.mondo->g.sparati == 0; }},
    {"mai_stato", "Mai stato qui", "Supera un piano senza che nessuno si accorga di te.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return pieno(f) && !f.mondo->notato; }},
    {"sospiri", "Cento sospiri", "Cento eliminazioni silenziose.", ARGENTO, IN_VISTA, 100, somma<Conto::silenziose>},
    {"nessuno_sa", "Nessuno sa di te", "Finisci prima dell'alba, senza nessuno che ti cerchi e con un terzo dei caduti presi in silenzio.", ORO, IN_VISTA, 1, [](const F& f) -> N {
        return f.finita() && !f.notte->alba() && f.notte->nemesi.nome.empty() && f.notte->silenziose * 3 >= f.notte->abbattuti; }},
    {"obiettore", "Obiettore", "Supera un piano senza abbattere nessuno.", ORO, NASCOSTO, 1, [](const F& f) -> N { return pieno(f) && f.mondo->g.abbattuti == 0; }},
    // --- assalto
    {"cento", "Cento di meno", "Cento nemici a terra.", BRONZO, IN_VISTA, 100, nemici},
    {"due_con_una", "Due con una", "Una sola esplosione, due nemici a terra.", BRONZO, IN_VISTA, 2, [](const F& f) -> N { return f.note ? f.note->insieme : 0; }},
    {"senza_fiato", "Senza fiato", "Otto nemici di fila, mai più di quattro secondi fra l'uno e l'altro.", ARGENTO, IN_VISTA, 8, [](const F& f) -> N { return f.note ? f.note->fila : 0; }},
    {"colletto", "Sopra il colletto", "Duecento nemici caduti per un colpo alla testa.", ARGENTO, IN_VISTA, 200, somma<Conto::testa>},
    {"piazza_pulita", "Piazza pulita", "Lascia un piano da venti nemici o più senza nessuno in piedi.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.superato() && f.mondo->guardie.size() >= 20 && f.mondo->vive() == 0; }},
    {"registro", "Registro da rifare", "Duemila nemici a terra.", ORO, IN_VISTA, 2000, nemici},
    {"amico", "Fuoco amico", "Fai in modo che uno di loro cada per mano di un altro.", BRONZO, NASCOSTO, 1, somma<Conto::altrui>},
    {"buon_cane", "Bravo cane", "Supera un piano sorvegliato da almeno due cani senza abbatterne nessuno.", BRONZO, NASCOSTO, 1, [](const F& f) -> N {
        if (!f.superato()) return 0;
        const auto& v = f.mondo->guardie;
        return std::count_if(v.begin(), v.end(), [](const Guardia& a) { return a.tipo == Tipo::cane; }) >= 2 && f.mondo->g.per_tipo[static_cast<std::size_t>(Tipo::cane)] == 0; }},
    // --- armi
    {"pistola", "Otto colpi bastano", "Cento nemici con la pistola.", BRONZO, IN_VISTA, 100, somma<Conto::pistola>},
    {"mitra", "Raffiche corte", "Trecento nemici con il mitra.", BRONZO, IN_VISTA, 300, somma<Conto::mitra>},
    {"fucile", "Otturatore caldo", "Cento nemici con il fucile.", BRONZO, IN_VISTA, 100, somma<Conto::fucile>},
    {"perfette", "A tempo", "Cento ricariche al momento giusto.", BRONZO, IN_VISTA, 100, somma<Conto::perfette>},
    {"rotante", "Sei canne", "Cinquecento nemici con la rotante.", ARGENTO, IN_VISTA, 500, somma<Conto::rotante>},
    {"lama", "Lavoro di lama", "Cento nemici con il coltello.", ARGENTO, IN_VISTA, 100, somma<Conto::lama>},
    {"mano_sicura", "Mano sicura", "Supera un piano con almeno venti colpi sparati, quattro su cinque a segno.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return f.superato() && f.mondo->g.sparati >= 20 && f.mondo->g.a_segno * 5 >= f.mondo->g.sparati * 4; }},
    {"nome_proprio", "Tre nomi propri", "Porta tre armi, tutte uniche: di quelle che hanno una storia.", ORO, IN_VISTA, 3, [](const F& f) -> N {
        const Corredo* c = f.corredo();
        return c ? std::count_if(c->armi.begin(), c->armi.end(), [](const Arma& a) { return a.c_e() && a.rarita == Rarita::unico; }) : 0; }},
    // --- materia
    {"pressione", "Sotto pressione", "Fai sfiatare un tubo con un colpo.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return f.note && f.note->vapore; }},
    {"inquilino", "Cattivo inquilino", "Cento fra arredi e lampade fatti a pezzi.", BRONZO, IN_VISTA, 100, somma<Conto::rotti>},
    {"spento", "Chi ha spento?", "Rompi cinque luci in un piano solo.", BRONZO, IN_VISTA, 5, [](const F& f) -> N { return f.mondo ? static_cast<N>(f.mondo->al_buio()) : 0; }},
    {"campionario", "Campionario", "In un piano solo, lascia il segno su dieci materiali diversi.", BRONZO, IN_VISTA, 10, [](const F& f) -> N { return f.note ? std::popcount(f.note->materie) : 0; }},
    {"catena", "Reazione a catena", "Fai saltare quattro barili in un piano solo.", ARGENTO, IN_VISTA, 4, [](const F& f) { return rotte(f, [](const Cosa& c) { return c.tipo == Cosa::barile; }); }},
    {"da_rifare", "Tutto da rifare", "Settecento fra arredi e lampade fatti a pezzi.", ORO, IN_VISTA, 700, somma<Conto::rotti>},
    {"vino", "Che spreco", "Buca una botte di vino.", FERRO, NASCOSTO, 1, [](const F& f) -> N { return f.note && f.note->vino; }},
    {"cavaliere", "Cavaliere inesistente", "Fai a pezzi un'armatura vuota.", BRONZO, NASCOSTO, 1, [](const F& f) { return rotte(f, [](const Cosa& c) { return c.nome == "armatura"; }); }},
    // --- segreti, casse e tesori
    {"spiffero", "Uno spiffero", "Trova un passaggio segreto.", FERRO, IN_VISTA, 1, somma<Conto::segreti>},
    {"pianta", "L'ha persa qualcuno", "Metti le mani sulla pianta di un piano.", BRONZO, IN_VISTA, 1, [](const F& f) -> N { return f.mondo && f.mondo->pianta_trovata; }},
    {"mani_lunghe", "Mani lunghe", "Duecento tesori raccolti.", BRONZO, IN_VISTA, 200, somma<Conto::tesori>},
    {"setaccio", "Al setaccio", "Supera un piano senza lasciare indietro un segreto, una cassa o un tesoro.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N {
        const Mondo* m = f.mondo;
        return f.superato() && m->segreti > 0 && m->casse > 0 && m->tesori > 0 && m->segreti_trovati >= m->segreti && m->casse_aperte >= m->casse && m->g.tesori >= m->tesori; }},
    {"scassinatore", "Piede di porco", "Cento casse aperte.", ARGENTO, IN_VISTA, 100, somma<Conto::casse>},
    {"muri_carta", "Muri di carta", "Settantacinque passaggi segreti trovati.", ORO, IN_VISTA, 75, somma<Conto::segreti>},
    {"tesoreria", "Riserva aurea", "Tesori per un milione.", ORO, IN_VISTA, 1000000, somma<Conto::moneta>},
    {"guardare", "Ho solo guardato", "Supera un Caveau senza raccogliere nemmeno un tesoro.", BRONZO, NASCOSTO, 1, [](const F& f) -> N {
        return f.superato() && f.notte && f.notte->stato == Spedizione::Stato::dentro && f.notte->attuale().carattere == Indole::caveau && f.mondo->tesori >= 3 && f.mondo->g.tesori == 0; }},
    // --- raccolta
    {"conservare", "Da conservare", "Porta fuori il primo reperto.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return std::popcount(f.carriera.raccolta()); }},
    {"giornata", "Giornata buona", "Porta fuori tre reperti nuovi da un piano solo.", BRONZO, IN_VISTA, 3, [](const F& f) -> N { return f.superato() ? static_cast<N>(f.pagella->reperti.size()) : 0; }},
    {"rigattiere", "Banco dei doppioni", "Quindici doppioni venduti.", BRONZO, IN_VISTA, 15, somma<Conto::doppioni>},
    {"cinque_su_cinque", "Cinque su cinque", "Completa una serie della raccolta.", ARGENTO, IN_VISTA, 1, serie_finite},
    {"mezza", "Mezza vetrina", "Quindici reperti diversi.", ARGENTO, IN_VISTA, 15, [](const F& f) -> N { return std::popcount(f.carriera.raccolta()); }},
    {"tre_serie", "Tre teche", "Completa tre serie della raccolta.", ARGENTO, IN_VISTA, 3, serie_finite},
    {"museo", "Il museo è aperto", "Tutti e trenta i reperti.", ORO, IN_VISTA, REPERTI, [](const F& f) -> N { return std::popcount(f.carriera.raccolta()); }},
    {"solo_uno", "Ne esiste uno solo", "Porta fuori un reperto unico.", ORO, NASCOSTO, 1, [](const F& f) {
        N n = 0;
        for (int k = 0; k < REPERTI; ++k) n += reperto(k).rarita == Rarita::unico && f.carriera.pezzi[static_cast<std::size_t>(k)] > 0;
        return n; }},
    // --- guardaroba e bottega
    {"cliente", "Buon cliente", "Compra qualcosa in bottega.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return f.comprato; }},
    {"su_misura", "Su misura", "Indossa un capo in ognuno dei quattro posti.", BRONZO, IN_VISTA, Indumento::POSTI, [](const F& f) { return indossati(f, [](const Indumento&) { return true; }); }},
    {"materasso", "Sotto il materasso", "Tieni in tasca ventimila monete tutte insieme.", BRONZO, IN_VISTA, 20000, [](const F& f) -> N { const Corredo* c = f.corredo(); return c ? c->monete : 0; }},
    {"scaffali", "Scaffali vuoti", "In una sosta sola, compra ogni arma, ogni pezzo e ogni capo sul banco: almeno tre.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N {
        if (!f.notte || !f.notte->vendute || f.notte->stato != Spedizione::Stato::mappa) return 0;
        int presi = 0, restano = 0;
        for (const Offerta& o : f.notte->banco()) if (o.tipo == Offerta::arma || o.tipo == Offerta::modulo || o.tipo == Offerta::veste) ++(o.venduta ? presi : restano);
        return presi >= 3 && restano == 0; }},
    {"sartoria", "Alta sartoria", "Indossa quattro capi, tutti Cimeli o unici.", ARGENTO, IN_VISTA, Indumento::POSTI, [](const F& f) { return indossati(f, [](const Indumento& a) { return a.rarita >= Rarita::cimelio; }); }},
    {"appartenuto", "Di seconda mano", "Indossa un capo unico.", BRONZO, IN_VISTA, 1, [](const F& f) { return indossati(f, [](const Indumento& a) { return a.rarita == Rarita::unico; }); }},
    {"tetto", "Più di così non si può", "Fra abiti, perizie e serie, porta un vantaggio al suo limite.", ORO, IN_VISTA, 1, [](const F& f) -> N {
        const Corredo* c = f.corredo();
        if (c) for (int k = 0; k <= static_cast<int>(Vantaggio::esperienza); ++k) if (const auto q = static_cast<Vantaggio>(k); tetto(q) >= 10 && c->doti[q] >= tetto(q)) return 1;       // fiuto e granate si contano, non si sommano
        return 0; }},
    {"maniche", "In maniche di camicia", "Supera un piano del terzo distretto senza niente addosso.", ARGENTO, NASCOSTO, 1, [](const F& f) -> N {
        return f.superato() && f.notte && f.notte->riga >= 2 * Spedizione::PER_DISTRETTO && indossati(f, [](const Indumento&) { return true; }) == 0; }},
    // --- rigori
    {"duro", "Più difficile, grazie", "Supera un piano sotto un rigore.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return f.superato() && f.notte && f.notte->rigore > 0; }},
    {"coprifuoco", "Dopo il coprifuoco", "Finisci una notte con il Coprifuoco o un rigore più duro.", BRONZO, IN_VISTA, 1, vinto<1>},
    {"razioni", "A stecchetto", "Finisci una notte con le Razioni corte o un rigore più duro.", BRONZO, IN_VISTA, 1, vinto<2>},
    {"voce", "La fama mi precede", "Finisci una notte con la Voce di corridoio o un rigore più duro.", ARGENTO, IN_VISTA, 1, vinto<3>},
    {"ritirata", "Ritirata strategica", "Finisci una notte con la Lunga ritirata o un rigore più duro.", ARGENTO, IN_VISTA, 1, vinto<4>},
    {"assedio", "Rompere l'assedio", "Finisci una notte con lo Stato d'assedio o un rigore più duro.", ORO, IN_VISTA, 1, vinto<5>},
    {"ultima_istanza", "Ultima istanza", "Finisci una notte Senza appello.", ORO, IN_VISTA, 1, vinto<6>},
    {"filo", "Sul filo", "Finisci una notte dalla Lunga ritirata in su senza ritirarti mai.", ORO, IN_VISTA, 1, [](const F& f) -> N { return f.finita() && f.notte->rigore >= 4 && f.notte->cadute == 0; }},
    // --- mestiere
    {"lezione", "Prima lezione", "Spendi un punto perizia.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return f.carriera.addestramento.spesi(); }},
    {"eclettico", "Un po' di tutto", "Impara qualcosa in tutti e cinque i rami.", BRONZO, IN_VISTA, static_cast<N>(Ramo::QUANTI), [](const F& f) {
        N n = 0;
        for (int r = 0; r < static_cast<int>(Ramo::QUANTI); ++r) n += f.carriera.addestramento.spesi(static_cast<Ramo>(r)) > 0;
        return n; }},
    {"fisionomista", "Fisionomista", "Capisci il carattere di cinquecento nemici guardandoli.", BRONZO, IN_VISTA, 500, somma<Conto::studiati>},
    {"maestria", "Capo d'arte", "Impara una maestria, l'ultima voce di un ramo.", ARGENTO, IN_VISTA, 1, [](const F& f) {
        N n = 0;
        for (int k = 0; k < PERIZIE; ++k) n += perizia(k).che >= Vantaggio::clinico && f.carriera.addestramento.gradi[static_cast<std::size_t>(k)] > 0;
        return n; }},
    {"cercavo", "Ti cercavo anch'io", "Abbatti l'ufficiale che ti dà la caccia.", ARGENTO, IN_VISTA, 1, somma<Conto::ricercatori>},
    {"lode", "Dieci e lode", "Chiudi un piano con una S.", ARGENTO, IN_VISTA, 1, somma<Conto::voto_s>},
    {"leggenda", "Leggenda", "Arriva al quarantesimo livello.", ORO, IN_VISTA, Carriera::LIVELLI, [](const F& f) -> N { return f.carriera.livello(); }},
    {"fine_carriera", "Fine di una carriera", "Abbatti chi ti dà la caccia quando è ormai maggiore.", ORO, NASCOSTO, 1, [](const F& f) -> N {
        if (!f.mondo || !f.notte || f.notte->stato != Spedizione::Stato::dentro || f.notte->nemesi.nome.empty() || f.notte->nemesi.grado < 3) return 0;
        const auto& v = f.mondo->guardie;
        return std::any_of(v.begin(), v.end(), [](const Guardia& a) { return !capo(a.tipo) && !a.chi.empty() && !a.viva(); }); }},
    // --- incarichi
    {"gia_che_cero", "Già che c'ero", "Porta a termine un incarico.", FERRO, IN_VISTA, 1, somma<Conto::incarichi>},
    {"linea_muta", "Linea muta", "Fai tacere la radio prima che qualcuno si accorga di te.", BRONZO, IN_VISTA, 1, [](const F& f) -> N { return svolto(f, Incarico::radio) && f.mondo->impegno.di_nascosto; }},
    {"scottatura", "Dita scottate", "Prendi il dispaccio a un ufficiale che lo sta già bruciando.", BRONZO, IN_VISTA, 1, [](const F& f) -> N { return svolto(f, Incarico::dispaccio) && f.mondo->impegno.fuoco >= Impegno::ACCORTO; }},
    {"orecchio", "Orecchio fino", "Apri il forziere d'un fiato, senza avere la combinazione e senza rompere niente.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N {
        return svolto(f, Incarico::carte) && !f.mondo->impegno.combinazione && f.mondo->impegno.d_un_fiato && !f.mondo->impegno.spaccati; }},
    {"mestieri", "Tutti i mestieri", "Porta a termine ognuno dei sette incarichi almeno una volta.", ARGENTO, IN_VISTA, static_cast<N>(Incarico::QUANTI) - 1, [](const F& f) {
        N n = 0;
        for (int k = static_cast<int>(Conto::radio); k <= static_cast<int>(Conto::colture); ++k) n += f.di(static_cast<Conto>(k)) > 0;
        return n; }},
    {"tuttofare", "Tuttofare", "Cinquanta incarichi portati a termine.", ARGENTO, IN_VISTA, 50, somma<Conto::incarichi>},
    {"straordinari", "Straordinari", "Finisci una notte con tutti e sei gli incarichi compiuti, senza ritirarti mai.", ORO, IN_VISTA, 6, [](const F& f) -> N {
        const N n = f.notte ? f.notte->incarichi() : 0;
        return n >= 6 && !(f.finita() && f.notte->cadute == 0) ? 5 : n; }},
    {"miccia", "Con la miccia accesa", "Sali sul montacarichi mentre la carica corre ancora.", BRONZO, NASCOSTO, 1, [](const F& f) -> N { return f.superato() && f.mondo->impegno.innesco >= 0; }},
    // --- arsenale
    {"era_aperto", "Era aperto?", "Spalanca una porta a schioppettate.", FERRO, IN_VISTA, 1, somma<Conto::sfondate>},
    {"niente_sprechi", "Niente sprechi", "Riprendi trenta dardi da dove sono finiti.", BRONZO, IN_VISTA, 30, somma<Conto::dardi>},
    {"sorridete", "Sorridete", "Acceca cinque nemici in un piano solo.", BRONZO, IN_VISTA, 5, [](const F& f) -> N { return f.mondo ? f.mondo->g.abbagliati : 0; }},
    {"legna", "Legna da ardere", "Cento nemici in fiamme.", ARGENTO, IN_VISTA, 100, somma<Conto::accesi>},
    {"mela", "La mela sulla testa", "Otto nemici con la balestra in un piano solo.", ARGENTO, IN_VISTA, 8, [](const F& f) -> N { return f.mondo ? f.mondo->g.per_causa[static_cast<std::size_t>(Causa::balestra)] : 0; }},
    {"parte_della_mano", "Parte della mano", "Porta la confidenza con un'arma fino in fondo: trecento nemici.", ARGENTO, IN_VISTA, SOGLIE_MANO.back(), [](const F& f) {
        N n = 0;
        for (int k = 0; k < MODELLI; ++k) n = std::max(n, f.di(static_cast<Conto>(static_cast<int>(Conto::pistola) + k)));
        return n; }},
    {"armeria", "Rastrelliera piena", "Senti di casa tutte e otto le armi: quaranta nemici con ognuna.", ORO, IN_VISTA, MODELLI, [](const F& f) {
        N n = 0;
        for (int k = 0; k < MODELLI; ++k) n += confidenza(f.di(static_cast<Conto>(static_cast<int>(Conto::pistola) + k))) >= PER_COMINCIARE;
        return n; }},
    {"non_e_un_arma", "Non è un'arma", "Fai cadere qualcuno con la pistola lanciarazzi.", BRONZO, NASCOSTO, 1, somma<Conto::segnalatore>},
    // --- cisterne
    {"rubinetto", "Chi ha aperto?", "Muovi il comando delle pompe.", FERRO, IN_VISTA, 1, somma<Conto::pompate>},
    {"palombaro", "Ultima immersione", "Abbatti il commodoro Sund, il Palombaro.", BRONZO, IN_VISTA, 1, somma<Conto::palombaro>},
    {"contraria", "Corrente contraria", "Lascia che un cavo scoperto fulmini un nemico nell'acqua.", BRONZO, IN_VISTA, 1, somma<Conto::fulminati>},
    {"asciutte", "Scarpe asciutte", "Supera un piano allagato senza mettere un piede nell'acqua.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return allagato(f) && pieno(f) && f.mondo->g.guadi == 0; }},
    {"secca", "In secca", "Supera il piano del Palombaro uscendo con l'acqua al minimo.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return di_sund(f) && f.mondo->livello < f.mondo->mappa().acqua_bassa + 0.03f; }},
    {"bagnino", "Nessun bagnino", "Venticinque nemici fulminati nell'acqua.", ARGENTO, IN_VISTA, 25, somma<Conto::fulminati>},
    {"acqua_in_bocca", "Acqua in bocca", "Supera un piano allagato senza che nessuno si accorga di te.", ORO, IN_VISTA, 1, [](const F& f) -> N { return allagato(f) && pieno(f) && !f.mondo->notato; }},
    {"alta_marea", "Alta marea", "Esci da un piano allagato con le pompe ferme e l'acqua al massimo.", BRONZO, NASCOSTO, 1, [](const F& f) -> N { return allagato(f) && !f.mondo->aspira() && f.mondo->livello > f.mondo->mappa().acqua_alta - 0.01f; }},
    // --- scalo
    {"scambista", "Mano alla leva", "Muovi il comando del segnale.", FERRO, IN_VISTA, 1, somma<Conto::segnalati>},
    {"capolinea", "Capolinea", "Abbatti il capostazione Kehr.", BRONZO, IN_VISTA, 1, somma<Conto::capostazione>},
    {"in_orario", "In perfetto orario", "Lascia che un treno travolga un nemico.", BRONZO, IN_VISTA, 1, somma<Conto::travolti>},
    {"coincidenza", "Coincidenza", "Tre nemici sotto i treni in un piano solo.", ARGENTO, IN_VISTA, 3, [](const F& f) -> N { return f.mondo ? f.mondo->g.travolti : 0; }},
    {"fragore", "Coperto dal fragore", "Dieci nemici presi di sorpresa mentre un treno copre i tuoi spari.", ARGENTO, IN_VISTA, 10, somma<Conto::coperti>},
    {"fischiato", "L'ha chiamato lui", "Supera il piano del Capostazione dopo che un treno ha travolto proprio lui.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N { return ferrato(f) && f.mondo->g.capo_travolto > 0; }},
    {"clandestino", "Viaggio clandestino", "Supera un piano dello Scalo senza che nessuno si accorga di te.", ORO, IN_VISTA, 1, [](const F& f) -> N { return ferrato(f) && pieno(f) && !f.mondo->notato; }},
    {"biglietto", "Senza biglietto", "Fatti investire da un treno e supera il piano lo stesso.", BRONZO, NASCOSTO, 1, [](const F& f) -> N { return ferrato(f) && f.mondo->g.sfiorato > 0; }},
    // --- rovine
    {"breccia", "Porta di servizio", "Butta giù un muro.", FERRO, IN_VISTA, 1, somma<Conto::brecce>},
    {"riparo", "Mobili resistenti", "Rovescia venti tavoli o panche.", BRONZO, IN_VISTA, 20, somma<Conto::ribaltati>},
    {"al_volo", "Al volo", "Colpisci quindici nemici scagliando ciò che capita.", BRONZO, IN_VISTA, 15, somma<Conto::centrati>},
    {"trasloco", "Trasloco", "Sfascia cento casse.", BRONZO, IN_VISTA, 100, somma<Conto::casse_rotte>},
    {"sansone", "Sansone", "Abbatti dieci colonne.", ARGENTO, IN_VISTA, 10, somma<Conto::colonne>},
    {"soffitto", "Soffitto basso", "Dieci nemici rimasti sotto un crollo.", ARGENTO, IN_VISTA, 10, somma<Conto::sepolti>},
    {"conto_danni", "Mandatemi il conto", "Centomila marchi di danni alla proprietà.", ORO, IN_VISTA, 100000, somma<Conto::marchi>},
    {"cantina", "Lume in cantina", "Dai fuoco alla nafta che cola da un fusto.", BRONZO, NASCOSTO, 1, somma<Conto::incendi>},
    // --- armaioli
    {"fuori_serie", "Fuori serie", "Porta un'arma con almeno una sezione che non è di serie.", FERRO, IN_VISTA, 1, [](const F& f) { return la_migliore(f, [](const Arma& a) { return fattura(a).fuori_serie(); }); }},
    {"venti_tacche", "Legno segnato", "Venti nemici con la stessa arma, proprio quella.", BRONZO, IN_VISTA, 20, [](const F& f) { return la_migliore(f, [](const Arma& a) { return a.caduti; }); }},
    {"officine", "Giro delle officine", "Usa armi di tutte e sei le officine.", BRONZO, IN_VISTA, CASE, [](const F& f) -> N { return std::popcount(f.carriera.case_viste); }},
    {"su_ordinazione", "Su ordinazione", "Porta un'arma non unica con quattro sezioni fuori serie.", ARGENTO, IN_VISTA, 4, [](const F& f) { return la_migliore(f, [](const Arma& a) { return a.rarita == Rarita::unico ? 0 : fattura(a).fuori_serie(); }); }},
    {"vecchia_amica", "Vecchia amica", "Centoventi nemici con la stessa arma, in una notte sola.", ARGENTO, IN_VISTA, 120, [](const F& f) { return la_migliore(f, [](const Arma& a) { return a.caduti; }); }},
    {"mezzo_catalogo", "Mezzo catalogo", "Usa cinquantadue sezioni diverse, contando tutte le armi.", ARGENTO, IN_VISTA, FOGGE * MODELLI / 2, [](const F& f) -> N { return f.carriera.fogge_viste(); }},
    {"catalogo", "Catalogo completo", "Usa tutte le centoquattro sezioni che gli armaioli sanno fare.", ORO, IN_VISTA, FOGGE * MODELLI, [](const F& f) -> N { return f.carriera.fogge_viste(); }},
    {"tiene_ancora", "Tiene ancora", "Dieci nemici con la stessa arma mangiata dalla ruggine.", BRONZO, NASCOSTO, 10, [](const F& f) { return la_migliore(f, [](const Arma& a) { return fattura(a).veste.mimetica == 5 ? a.caduti : 0; }); }},
    // --- il Mulino
    {"capriata", "Un tetto", "Rimetti in piedi una stanza del Mulino.", FERRO, IN_VISTA, 1, somma<Conto::lavori>},
    {"a_casa", "Tutte a casa", "Riporta dieci armi alla rastrelliera.", BRONZO, IN_VISTA, 10, somma<Conto::riportate>},
    {"parola", "Parola data", "Onora cinque contratti presi alla radio.", BRONZO, IN_VISTA, 5, somma<Conto::contratti>},
    {"a_tavola", "Tutti a tavola", "Dai un letto a tutti e sei gli amici liberati.", ARGENTO, IN_VISTA, ABITANTI, [](const F& f) -> N { return abitanti(f.carriera); }},
    {"centro", "Nel centro", "Duecentocinquanta punti in una serie al poligono.", BRONZO, IN_VISTA, 250, [](const F& f) -> N { return *std::max_element(f.carriera.casa.tiro.begin(), f.carriera.casa.tiro.end()); }},
    {"calendario", "Sette su sette", "Finisci la notte del giorno per sette giorni di seguito.", ARGENTO, IN_VISTA, 7, [](const F& f) -> N { return f.carriera.casa.fila; }},
    {"fondamenta", "Dalle fondamenta", "Porta a termine tutti i ventuno lavori del Mulino.", ORO, IN_VISTA, STANZE * GRADI_STANZA, [](const F& f) -> N { return f.carriera.casa.fatte(); }},
    {"natura_morta", "Natura morta", "Un ornamento in ognuno dei sei angoli.", BRONZO, NASCOSTO, ANGOLI, [](const F& f) -> N { return std::count_if(f.carriera.casa.angoli.begin(), f.carriera.casa.angoli.end(), [](int q) { return q > 0; }); }},
    // --- pesi e cadute
    {"di_peso", "Di peso", "Spingi o fai rotolare mobili per cinquanta metri.", FERRO, IN_VISTA, 50, somma<Conto::smossi>},
    {"contrordine", "Contrordine", "Rimetti in piedi dieci tavoli o panche.", BRONZO, IN_VISTA, 10, somma<Conto::rialzati>},
    {"luce_piena", "Luce in caduta", "Stacca dieci lampadari dal soffitto.", BRONZO, IN_VISTA, 10, somma<Conto::lampadari>},
    {"catasta", "Magazziniere", "Metti tre cassette una sull'altra, o ritrovale così dopo averne scagliata una.", BRONZO, IN_VISTA, 3, [](const F& f) -> N { return f.mondo && f.mondo->g.lanci > 0 ? f.mondo->catasta() : 0; }},
    {"domino", "Effetto domino", "Abbatti una colonna facendole cadere addosso un'altra colonna.", ARGENTO, IN_VISTA, 1, somma<Conto::catena>},
    {"peso_massimo", "Peso massimo", "Quindici nemici uccisi da qualcosa di pesante che cade o rotola.", ARGENTO, IN_VISTA, 15, somma<Conto::schiacciati>},
    {"birilli", "Birilli", "Prendi tre nemici con lo stesso oggetto, prima che si fermi.", ORO, IN_VISTA, 3, [](const F& f) -> N { return f.mondo ? f.mondo->g.birilli : 0; }},
    {"ritorno", "Ritorno al mittente", "Esci da un piano dopo esserti preso addosso qualcosa che hai mosso tu.", BRONZO, NASCOSTO, 1, [](const F& f) -> N { return f.superato() && f.mondo->g.autogol > 0; }},
    // --- voci e turni
    {"a_portata", "A portata d'orecchio", "Ascolta una conversazione dall'inizio alla fine.", FERRO, IN_VISTA, 1, somma<Conto::ascoltate>},
    {"pettegolo", "Radio fante", "Ascolta venticinque conversazioni.", BRONZO, IN_VISTA, 25, somma<Conto::ascoltate>},
    {"soffiata", "La soffiata", "Arriva cinque volte a ciò che hai saputo ascoltando.", ARGENTO, IN_VISTA, 5, somma<Conto::notizie>},
    {"buonanotte", "Buonanotte", "Tre nemici nel sonno.", BRONZO, IN_VISTA, 3, somma<Conto::nel_sonno>},
    {"bocca_piena", "Con la bocca piena", "Sorprendi quindici nemici mentre fanno altro.", BRONZO, IN_VISTA, 15, somma<Conto::occupati>},
    {"falena", "La falena", "Spegni una lampada e abbatti tre volte chi viene a riaccenderla.", ARGENTO, IN_VISTA, 3, somma<Conto::falene>},
    {"copione", "Tutto il copione", "Ascolta sessanta conversazioni diverse.", ORO, IN_VISTA, 60, [](const F& f) -> N { return static_cast<N>(f.carriera.voci.size()); }},
    {"non_disturbare", "Non disturbare", "Esci da un piano senza essere visto, mentre qualcuno dorme ancora.", BRONZO, NASCOSTO, 1, [](const F& f) -> N {
        return f.superato() && !f.mondo->notato && std::any_of(f.mondo->guardie.begin(), f.mondo->guardie.end(), [](const Guardia& a) { return a.viva() && a.turno.fa == Faccenda::dorme; }); }},
    // --- editor
    {"geometra", "Geometra", "Salva nell'editor una mappa che si può finire.", FERRO, IN_VISTA, 1, [](const F& f) -> N { return disegnata_bene(f); }},
    {"fabbro", "Fabbro", "Disegna una mappa con tre tipi di serratura.", BRONZO, IN_VISTA, 3, [](const F& f) -> N { return disegnata_bene(f) ? f.bozza->serrature : 0; }},
    {"doppi_fondi", "Doppi fondi", "Disegna una mappa con tre passaggi segreti.", BRONZO, IN_VISTA, 3, [](const F& f) -> N { return disegnata_bene(f) ? f.bozza->segreti : 0; }},
    {"affollata", "Casa affollata", "Disegna una mappa con trenta nemici.", BRONZO, IN_VISTA, 30, [](const F& f) -> N { return disegnata_bene(f) ? f.bozza->nemici : 0; }},
    {"arredatore", "Arredatore", "Disegna una mappa con venticinque tipi di oggetti.", ARGENTO, IN_VISTA, 25, [](const F& f) -> N { return disegnata_bene(f) ? f.bozza->tipi : 0; }},
    {"padrone", "Padrone di casa", "Supera una mappa tua, scelta da «Un livello solo», con almeno dieci nemici.", ARGENTO, IN_VISTA, 1, [](const F& f) -> N {
        return f.pagella && f.pagella->superato && f.pagella->disegnata && f.mondo && f.mondo->guardie.size() >= 10; }},
    {"collana", "La collana", "Cinque mappe tue nella cartella.", ARGENTO, IN_VISTA, 5, [](const F& f) -> N { return f.mappe; }},
    {"assemblea", "Assemblea generale", "Disegna una mappa con tre comandanti, e che si possa finire lo stesso.", BRONZO, NASCOSTO, 3, [](const F& f) -> N { return disegnata_bene(f) ? f.bozza->capi : 0; }},
}};
constexpr const char* CAPITOLI[] = {"La notte", "I comandanti", "Ombra", "Assalto", "Armi", "Materia", "Segreti e tesori", "Raccolta", "Guardaroba", "Rigori", "Mestiere", "Incarichi", "Arsenale", "Cisterne", "Scalo", "Rovine", "Armaioli", "Il Mulino", "Pesi e cadute", "Voci e turni", "Editor"};
constexpr const char* METALLI[] = {"Ferro", "Bronzo", "Argento", "Oro"};
static_assert(static_cast<std::size_t>(Conto::QUANTI) <= 104);
}  // namespace

const char* nome(Capitolo c) { return CAPITOLI[static_cast<std::size_t>(c)]; }
const char* nome(Metallo m) { return METALLI[static_cast<std::size_t>(m)]; }
const Obiettivo& obiettivo(int k) { return TAVOLA[static_cast<std::size_t>(std::clamp(k, 0, OBIETTIVI - 1))]; }
int obiettivo_di(const char* sigla) {
    for (int k = 0; k < OBIETTIVI; ++k) if (!std::strcmp(TAVOLA[static_cast<std::size_t>(k)].sigla, sigla)) return k;
    return -1;
}
std::int64_t avanzamento(int k, const Fatti& f) { return std::clamp<std::int64_t>(obiettivo(k).misura(f), 0, obiettivo(k).quanto); }

std::int64_t Fatti::di(Conto c) const {
    const auto k = static_cast<std::size_t>(c);
    return std::max<std::int64_t>(0, carriera.conti[k] - carriera.fuori[k] + vivi[k]);
}
bool Fatti::superato() const { return mondo && pagella && pagella->superato && !pagella->disegnata; }
bool Fatti::finita() const { return notte && notte->stato == Spedizione::Stato::finita; }
bool Fatti::comando() const { return mondo && std::any_of(mondo->guardie.begin(), mondo->guardie.end(), [](const Guardia& a) { return capo(a.tipo); }); }
const Corredo* Fatti::corredo() const { return mondo ? &mondo->g : notte ? &notte->corredo : nullptr; }

bool Taccuino::segna(const Mondo& m) {
    const Taccuino prima = *this;
    int scoppiati = 0;
    for (const Merito& q : m.meriti) {
        if (q.tipo == Merito::caduto || q.tipo == Merito::comandante) seguito_ = m.tempo - ultimo_ < 4 * TIC ? seguito_ + 1 : 1, ultimo_ = m.tempo, fila = std::max(fila, seguito_);
        scoppiati += q.tipo == Merito::scoppio;
    }
    insieme = std::max(insieme, scoppiati);
    if (m.g.da_sparo == 0) {                                // solo i colpi di chi gioca
        for (const Urto& u : m.urti) if (u.che != Materia::carne) materie |= 1u << static_cast<int>(u.che);
        for (const Getto& q : m.getti) vino = vino || (q.che == Materia::vino && q.vita >= 159), vapore = vapore || (q.che == Materia::vapore && q.vita >= 259);       // appena aperti
    }
    if (const int k = m.g.trascina; k < 0) preso_ = -1;
    else {
        const float luce = m.guardie[static_cast<std::size_t>(k)].luce;
        if (preso_ != k) preso_ = k, luce_ = luce;
        nascosto = nascosto || (luce_ >= 0.30f && luce < 0.20f);
    }
    return fila != prima.fila || insieme != prima.insieme || vino != prima.vino || vapore != prima.vapore || nascosto != prima.nascosto || materie != prima.materie;
}

bool Cronista::guarda(const Fatti& f, bool solo_editor) {
    bool uno = false;
    for (int k = solo_editor ? PER_CAPITOLO * static_cast<int>(Capitolo::editor) : 0; k < OBIETTIVI; ++k) {
        int& quando = c_.obiettivi[static_cast<std::size_t>(k)];
        const Obiettivo& o = TAVOLA[static_cast<std::size_t>(k)];
        if (quando || o.misura(f) < o.quanto) continue;
        quando = data_, nuovi.push_back(k), uno = true;
    }
    return uno;
}
Fatti Cronista::fatti(const Mondo* m, const Spedizione* s) const {
    Fatti f{c_};
    f.notte = s;
    if (!m || origine_ > Origine::livello) return f;
    f.mondo = m, f.note = &note_;
    const auto v = Carriera::del_piano(*m, m->tempo);
    std::copy(v.begin(), v.end(), f.vivi.begin());
    return f;
}
bool Cronista::tic(const Mondo& m, const Spedizione* s) {
    if (origine_ > Origine::livello || m.esito == Esito::persa || m.invulnerabile) return false;
    const bool nuovo = note_.segna(m);
    if (!nuovo && m.meriti.empty() && m.tempo % 14 != 0) return false;
    return guarda(fatti(&m, s));
}
bool Cronista::chiude(const Mondo& m, const Pagella& p, const Spedizione* s) {
    if (origine_ == Origine::prova || origine_ == Origine::ritoccata || m.invulnerabile) return false;
    Fatti f{c_};
    f.mondo = &m, f.note = &note_, f.pagella = &p, f.notte = s;
    return guarda(f, origine_ == Origine::propria);
}
bool Cronista::notte(const Spedizione& s, bool comprato) {
    Fatti f{c_};
    f.notte = &s, f.comprato = comprato;
    return guarda(f);
}
bool Cronista::compra() {
    if (origine_ > Origine::livello) return false;
    Fatti f{c_};
    f.comprato = true;
    return guarda(f);
}
bool Cronista::disegna(const Rapporto& r, int mappe) {
    Fatti f{c_};
    f.bozza = &r, f.mappe = mappe;
    return guarda(f, true);
}

}  // namespace officina
