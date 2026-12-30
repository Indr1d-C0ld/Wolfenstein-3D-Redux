#include "nucleo/carriera.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <sstream>

#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

namespace {
struct Nome { const char *chiave, *testo; };
constexpr std::array<Nome, static_cast<std::size_t>(Conto::QUANTI)> CONTI{{
    {"notti", "Notti cominciate"}, {"vinte", "Notti finite"}, {"prima_alba", "Finite prima dell'alba"}, {"piani", "Piani superati"}, {"cadute", "Ritirate"}, {"secondi", "Tempo in gioco"}, {"metri", "Metri percorsi"},
    {"guardie", "Guardie"}, {"scelti", "Scelti"}, {"ufficiali", "Ufficiali"}, {"mutanti", "Mutanti"}, {"cani", "Cani"}, {"castellano", "Il Castellano"}, {"primario", "Il Primario"}, {"fonditore", "Il Fonditore"}, {"palombaro", "Il Palombaro"}, {"capostazione", "Il Capostazione"}, {"ricercatori", "Ufficiali che ti cercavano"},
    {"pistola", "Con la pistola"}, {"mitra", "Con il mitra"}, {"fucile", "Con il fucile"}, {"rotante", "Con la rotante"}, {"doppietta", "Con la doppietta"}, {"balestra", "Con la balestra"}, {"segnalatore", "Con la lanciarazzi"}, {"lanciafiamme", "Con il lanciafiamme"}, {"lama", "Con il coltello"}, {"scoppi", "Con uno scoppio"}, {"altrui", "Per mano loro"}, {"ambiente", "Con quel che c'era"},
    {"sparati", "Colpi sparati"}, {"a_segno", "Colpi a segno"}, {"testa", "Alla testa"}, {"silenziose", "In silenzio"}, {"sorprese", "Colti di sorpresa"}, {"lontani", "Tiri lunghi"}, {"disarmati", "Disarmati"}, {"subiti", "Danni subìti"},
    {"segreti", "Segreti trovati"}, {"casse", "Casse aperte"}, {"tesori", "Tesori raccolti"}, {"moneta", "Valore dei tesori"}, {"reperti", "Reperti trovati"}, {"doppioni", "Doppioni venduti"}, {"rotti", "Arredi fatti a pezzi"}, {"studiati", "Caratteri capiti"}, {"perfette", "Ricariche perfette"},
    {"voto_s", "Piani da S"}, {"voto_a", "Piani da A"}, {"voto_b", "Piani da B"}, {"voto_c", "Piani da C"}, {"voto_d", "Piani da D"}, {"disegnate", "Mappe tue e ritoccate"},
    {"incarichi", "Incarichi compiuti"}, {"radio", "Radio messe a tacere"}, {"carte", "Forzieri aperti"}, {"deposito", "Depositi saltati"}, {"prigioniero", "Prigionieri liberati"}, {"dispaccio", "Dispacci presi"}, {"centrale", "Centrali fermate"}, {"colture", "Colture distrutte"},
    {"dardi", "Dardi ripresi"}, {"accesi", "Nemici in fiamme"}, {"abbagliati", "Nemici accecati"}, {"sfondate", "Porte sfondate"},
    {"fulminati", "Fulminati nell'acqua"}, {"pompate", "Comandi delle pompe mossi"},
    {"travolti", "Finiti sotto un treno"}, {"segnalati", "Segnali mossi"}, {"coperti", "Coperti dal fragore"}, {"sfiorato", "Investimenti subiti"},
    {"brecce", "Muri sfondati"}, {"colonne", "Colonne abbattute"}, {"casse_rotte", "Casse sfasciate"}, {"divelte", "Porte divelte"}, {"ribaltati", "Tavoli rovesciati"}, {"lanci", "Cose scagliate"}, {"centrati", "Nemici centrati lanciando"}, {"sepolti", "Rimasti sotto un crollo"}, {"incendi", "Nafta data alle fiamme"}, {"marchi", "Danni fatti, in marchi"},
    {"rientri", "Rientri al Mulino"}, {"risparmi", "Marchi portati a casa"}, {"riportate", "Armi riportate"}, {"lavori", "Lavori al Mulino"}, {"contratti", "Contratti onorati"}, {"giornaliere", "Notti del giorno"}, {"serie_tiro", "Serie al poligono"},
    {"schiacciati", "Travolti da qualcosa di pesante"}, {"catena", "Colonne abbattute da un'altra"}, {"lampadari", "Lampadari staccati"}, {"rialzati", "Tavoli rimessi in piedi"}, {"smossi", "Metri di mobili spinti"},
    {"ascoltate", "Conversazioni ascoltate"}, {"notizie", "Notizie andate a segno"}, {"nel_sonno", "Presi nel sonno"}, {"occupati", "Presi mentre facevano altro"}, {"falene", "Presi mentre riaccendevano"}, {"riaccese", "Lampade riaccese a mano"}}};
constexpr const char* GRADO[] = {"Fuggiasco", "Staffetta", "Esploratore", "Incursore", "Sabotatore", "Cacciatore", "Ombra", "Fantasma", "Flagello", "Leggenda"};
constexpr std::array<Rigore, Carriera::RIGORI> RIGORE{{
    {"Notte serena", "Le regole di sempre."},
    {"Coprifuoco", "Il presidio è più forte di un grado."},
    {"Razioni corte", "Ogni cura rende un quarto in meno."},
    {"Voce di corridoio", "Dal primo piano sanno già come giochi."},
    {"Lunga ritirata", "Ogni caduta costa un'ora, e metà della moneta."},
    {"Stato d'assedio", "Il presidio sale di un altro grado."},
    {"Senza appello", "Chi cade lascia sul posto ciò che indossa."},
}};
}  // namespace

const char* nome(Conto c) { return CONTI[static_cast<std::size_t>(c)].testo; }
const char* chiave(Conto c) { return CONTI[static_cast<std::size_t>(c)].chiave; }
const char* nome_grado(int g) { return GRADO[std::clamp(g, 0, Carriera::GRADI - 1)]; }
const Rigore& rigore(int k) { return RIGORE[static_cast<std::size_t>(std::clamp(k, 0, Carriera::RIGORI - 1))]; }
Vantaggio premio(int s, int& quanto) {
    struct P { Vantaggio che; int quanto; };
    constexpr P PREMI[] = {{Vantaggio::ricarica, 6}, {Vantaggio::passo, 12}, {Vantaggio::esperienza, 8}, {Vantaggio::sconto, 6}, {Vantaggio::fortuna, 25}, {Vantaggio::siero, 35}};
    quanto = PREMI[s].quanto;
    return PREMI[s].che;
}

int Carriera::serve(int l) {                                // una notte media vale 14 mila: sei livelli la prima, il quarantesimo dopo una quarantina, o la metà con i rigori duri
    const int n = std::clamp(l, 1, LIVELLI) - 1;
    return 390 * n * n;
}
int Carriera::livello(int e) {
    int l = 1;
    while (l < LIVELLI && e >= serve(l + 1)) ++l;
    return l;
}
bool Carriera::impara(int k) {
    if (!addestramento.puo(k, liberi())) return false;
    ++addestramento.gradi[static_cast<std::size_t>(k)];
    return true;
}
std::uint32_t Carriera::raccolta() const {
    std::uint32_t v = 0;
    for (int k = 0; k < REPERTI; ++k) if (pezzi[static_cast<std::size_t>(k)] > 0) v |= 1u << k;
    return v;
}
bool Carriera::completa(int s) const { return (raccolta() >> (5 * s) & 31u) == 31u; }
Vantaggi Carriera::vantaggi(int r) const {
    Vantaggi v;
    addestramento.somma(v);
    for (int s = 0; s < SERIE; ++s) if (completa(s)) { int q = 0; const Vantaggio che = premio(s, q); v.aggiungi(che, q); }
    if (r >= 2) v.aggiungi(Vantaggio::cure, -25);
    return v;
}

std::array<std::uint8_t, MODELLI + 1> Carriera::mestiere() const {
    std::array<std::uint8_t, MODELLI + 1> v{};
    for (int k = 1; k <= MODELLI; ++k) v[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(confidenza(static_cast<Modello>(k)));
    return v;
}
int Carriera::fogge_viste() const { int n = 0; for (const std::uint16_t v : fogge) n += std::popcount(v); return n; }
int Carriera::raggiunti() const { return static_cast<int>(std::count_if(obiettivi.begin(), obiettivi.end(), [](int q) { return q != 0; })); }

// I reperti non ci sono: contano solo se si esce vivi
Carriera::Conti Carriera::del_piano(const Mondo& m, int tic) {
    const Giocatore& g = m.g;
    Conti v{};
    auto piu = [&v](Conto c, std::int64_t n) { v[static_cast<std::size_t>(c)] += n; };
    piu(Conto::secondi, tic / TIC), piu(Conto::metri, static_cast<std::int64_t>(2.0f * g.passo));
    for (std::size_t k = 0; k < g.per_tipo.size(); ++k) v[static_cast<std::size_t>(Conto::guardie) + k] += g.per_tipo[k];
    for (std::size_t k = 0; k < g.per_causa.size(); ++k) v[static_cast<std::size_t>(Conto::pistola) + k] += g.per_causa[k];
    piu(Conto::ricercatori, g.meriti[Merito::nemesi]), piu(Conto::sparati, g.sparati), piu(Conto::a_segno, g.a_segno), piu(Conto::testa, g.alla_testa), piu(Conto::silenziose, g.silenziose), piu(Conto::sorprese, g.meriti[Merito::sorpresa]), piu(Conto::lontani, g.meriti[Merito::lontano]);
    piu(Conto::disarmati, g.disarmati), piu(Conto::subiti, g.subiti), piu(Conto::segreti, m.segreti_trovati), piu(Conto::casse, m.casse_aperte), piu(Conto::tesori, g.tesori), piu(Conto::moneta, g.punti);
    piu(Conto::rotti, m.rotti), piu(Conto::studiati, g.meriti[Merito::studio]), piu(Conto::perfette, g.perfette), piu(Conto::doppioni, g.doppioni);
    piu(Conto::dardi, g.ripresi), piu(Conto::accesi, g.accesi), piu(Conto::abbagliati, g.abbagliati), piu(Conto::sfondate, g.sfondate), piu(Conto::fulminati, g.fulminati), piu(Conto::pompate, g.pompate);
    piu(Conto::travolti, g.travolti), piu(Conto::segnalati, g.segnalati), piu(Conto::coperti, g.coperti), piu(Conto::sfiorato, g.sfiorato);
    piu(Conto::brecce, g.brecce), piu(Conto::colonne, g.colonne), piu(Conto::casse_rotte, g.casse_rotte), piu(Conto::divelte, g.divelte), piu(Conto::ribaltati, g.ribaltati), piu(Conto::lanci, g.lanci), piu(Conto::centrati, g.centrati), piu(Conto::sepolti, m.sepolti), piu(Conto::incendi, g.incendi), piu(Conto::marchi, m.danni);
    piu(Conto::schiacciati, g.schiacciati), piu(Conto::catena, g.catena), piu(Conto::lampadari, g.lampadari), piu(Conto::rialzati, g.rialzati), piu(Conto::smossi, g.smossi);
    piu(Conto::ascoltate, g.ascoltate), piu(Conto::notizie, g.notizie), piu(Conto::nel_sonno, g.nel_sonno), piu(Conto::occupati, g.occupati), piu(Conto::falene, g.falene), piu(Conto::riaccese, g.riaccese);
    if (m.compiuto()) piu(Conto::incarichi, 1), piu(static_cast<Conto>(static_cast<int>(Conto::incarichi) + static_cast<int>(m.impegno.quale)), 1);
    return v;
}

bool Carriera::sente(const std::string& sigla) {
    const auto k = std::lower_bound(voci.begin(), voci.end(), sigla);
    if (k != voci.end() && *k == sigla) return false;
    return voci.insert(k, sigla), true;
}

Pagella Carriera::chiudi(const Mondo& m, int tic, int grandezza, int grado_, int rigore_, bool disegnata) {
    const Giocatore& g = m.g;
    Pagella p;
    p.superato = m.esito == Esito::vinta, p.disegnata = disegnata, p.prima = p.dopo = esperienza;
    for (const std::string& v : m.udite) sente(v);

    // quattro parti: quanto si è guardato in giro, come si è lavorato, quanto è costato, quanto si è stati svelti
    auto quota = [](int a, int b) { return b > 0 ? std::min(1.0f, static_cast<float>(a) / static_cast<float>(b)) : 1.0f; };
    const int nemici = static_cast<int>(m.guardie.size()), limite = 75 * grandezza + 5 * nemici, secondi = tic / TIC;
    const float mira = g.sparati ? static_cast<float>(g.a_segno) / static_cast<float>(g.sparati) : 0.0f, teste = quota(g.alla_testa, std::max(1, g.abbattuti)), silenzio = quota(g.silenziose, std::max(1, g.abbattuti));
    const float scoperta = 0.45f * quota(m.segreti_trovati, m.segreti) + 0.30f * quota(g.tesori, m.tesori) + 0.25f * quota(m.casse_aperte, m.casse);
    // chi non si fa vedere lavora bene quanto chi non sbaglia un colpo
    const float mestiere = std::max(m.notato ? 0.0f : 1.0f, std::min(1.0f, std::max(std::min(1.0f, mira / 0.60f) * 0.65f + std::min(1.0f, teste / 0.35f) * 0.35f, std::min(1.0f, silenzio / 0.55f))));
    const float pelle = std::clamp(1.0f - static_cast<float>(g.subiti) / 140.0f, 0.0f, 1.0f), tempo = std::clamp(static_cast<float>(limite) / static_cast<float>(std::max(1, secondi)), 0.0f, 1.0f);
    p.parti = {static_cast<int>(std::lround(30 * scoperta)), static_cast<int>(std::lround(35 * mestiere)), static_cast<int>(std::lround(20 * pelle)), static_cast<int>(std::lround(15 * tempo))};
    for (int v : p.parti) p.punteggio += v;
    if (!p.superato) p.punteggio /= 2;
    p.voto = p.punteggio >= 88 ? 'S' : p.punteggio >= 74 ? 'A' : p.punteggio >= 60 ? 'B' : p.punteggio >= 45 ? 'C' : 'D';

    // ciò che si è fatto
    std::array<int, Merito::QUANTI> resta = g.meriti;
    const int fatti = g.esperienza;
    auto conta = [&](const char* testo, std::initializer_list<int> quali) {
        int n = 0;
        for (int q : quali) n += resta[static_cast<std::size_t>(q)];
        if (n) p.voci.push_back({testo, n, 0});
    };
    conta("Nemici a terra", {Merito::caduto, Merito::comandante}), conta("Colpi alla testa", {Merito::testa}), conta("In silenzio o di sorpresa", {Merito::silenzio, Merito::sorpresa});
    conta("Tiri lunghi, scoppi, colpi di fila", {Merito::lontano, Merito::scoppio, Merito::altrui, Merito::fila}), conta("Con l'arredamento, o attraverso i muri", {Merito::ambiente, Merito::breccia}), conta("Disarmati e capiti", {Merito::disarmato, Merito::studio});
    conta("Segreti, casse e tesori", {Merito::segreto, Merito::cassa, Merito::tesoro}), conta("Reperti", {Merito::reperto});
    if (m.compiuto() && !p.superato) p.voci.push_back({"Incarico compiuto", 1, 0});
    if (m.danni) p.voci.push_back({"Danni fatti, in marchi", m.danni, 0});
    p.voci.insert(p.voci.begin(), {"Azioni", 0, fatti});
    p.grezza = fatti;
    auto premia = [&](bool si, const char* testo, int punti) { if (si) p.voci.push_back({testo, 0, punti}), p.grezza += punti; };
    if (p.superato) {
        premia(true, "Piano superato", 60 * grandezza + 15 * grado_);
        premia(m.compiuto(), "Incarico compiuto", 45 * grandezza + 15 * grado_);
        premia(m.compiuto() && m.impegno.di_nascosto && nemici > 3, "Prima che se ne accorgessero", 40);
        premia(!m.notato && nemici > 3, "Nessuno ti ha visto", 150);
        premia(g.sparati == 0 && nemici > 3, "Senza sparare un colpo", 120);
        premia(g.subiti == 0 && nemici > 3, "Illeso", 100);
        premia(m.segreti > 0 && m.segreti_trovati == m.segreti, "Tutti i segreti", 60);
        premia(m.tesori > 2 && g.tesori >= m.tesori, "Tutti i tesori", 60);
        premia(mira >= 0.6f && g.sparati >= 20, "Mano sicura", 50);
        premia(secondi <= limite, "Svelto", 40);
    }
    if (!disegnata) {                                       // un grado in più con un'arma: si dice, e vale qualcosa
        const Conti v = del_piano(m, tic);
        for (int k = 0; k < MODELLI; ++k) {
            const auto q = static_cast<std::size_t>(static_cast<int>(Conto::pistola) + k);
            if (const int era = officina::confidenza(conti[q]), ora = officina::confidenza(conti[q] + v[q]); ora > era) p.voci.push_back({std::string(nome(static_cast<Modello>(k + 1))) + ": " + nome_confidenza(ora), 0, 40 * ora}), p.grezza += 40 * ora;
        }
    }
    p.per_cento = p.superato ? p.voto == 'S' ? 150 : p.voto == 'A' ? 130 : p.voto == 'B' ? 115 : p.voto == 'C' ? 100 : 90 : 40;
    p.per_cento = p.per_cento * (100 + 15 * rigore_) / 100 * (100 + g.doti[Vantaggio::esperienza]) / 100;
    if (disegnata) p.per_cento /= 4;
    p.totale = p.grezza * p.per_cento / 100;
    if (disegnata) p.totale = std::min(250, p.totale);
    esperienza = std::min(serve(LIVELLI), esperienza + p.totale), p.dopo = esperienza;

    // la raccolta cresce solo se si esce vivi, e mai con ciò che ci si è messi da soli sulla strada
    if (p.superato && !disegnata) {
        std::array<bool, SERIE> gia{};
        for (int s = 0; s < SERIE; ++s) gia[static_cast<std::size_t>(s)] = completa(s);
        for (int k : g.reperti) if (k >= 0 && k < REPERTI) ++pezzi[static_cast<std::size_t>(k)], p.reperti.push_back(k);
        for (int s = 0; s < SERIE; ++s) if (!gia[static_cast<std::size_t>(s)] && completa(s)) p.serie.push_back(s);
    }

    // il catalogo degli armaioli: basta averle impugnate, ma non su una mappa fatta in casa
    if (!disegnata) { for (std::size_t k = 0; k < fogge.size(); ++k) fogge[k] = static_cast<std::uint16_t>(fogge[k] | g.provate[k]); case_viste = static_cast<std::uint8_t>(case_viste | g.case_viste);
        for (const Arma& a : g.armi) if (a.c_e() && a.caduti > compagna.caduti) compagna = {a.modello, a.rarita, {}, {}, 0, a.seme, a.caduti}; }

    // e le statistiche, che non mentono
    auto piu = [this](Conto c, std::int64_t n) { conti[static_cast<std::size_t>(c)] += n; };
    const Conti v = del_piano(m, tic);
    for (std::size_t k = 0; k < v.size(); ++k) conti[k] += v[k], fuori[k] += disegnata ? v[k] : 0;
    piu(Conto::reperti, static_cast<std::int64_t>(p.reperti.size()));
    if (disegnata) piu(Conto::disegnate, 1);
    else if (p.superato) piu(Conto::piani, 1), piu(p.voto == 'S' ? Conto::voto_s : p.voto == 'A' ? Conto::voto_a : p.voto == 'B' ? Conto::voto_b : p.voto == 'C' ? Conto::voto_c : Conto::voto_d, 1);
    else piu(Conto::cadute, 1);
    return p;
}

int Carriera::punti(const Spedizione& s) {
    const bool finita = s.stato == Spedizione::Stato::finita;
    return std::max(0, s.riga * 1000 + s.punti / 10 + s.silenziose * 40 + s.segreti * 120 - s.cadute * 400 + (finita ? 3000 + std::max(0, Spedizione::ALBA - s.minuti) * 15 : 0)) * (100 + 20 * s.rigore) / 100;
}
int Carriera::registra(const Spedizione& s) {
    Impresa i{s.seme, 0, s.rigore, s.riga, s.minuti, s.cadute, livello(), s.stato == Spedizione::Stato::finita};
    if (i.finita) {
        ++conti[static_cast<std::size_t>(Conto::vinte)], rigore_vinto = std::max(rigore_vinto, s.giorno ? std::min(s.rigore, rigore_vinto + 1) : s.rigore);      // la notte del giorno non fa saltare rigori
        if (!s.alba()) ++conti[static_cast<std::size_t>(Conto::prima_alba)];
    }
    i.punti = punti(s);
    if (i.piani == 0) return -1;
    const auto q = std::find_if(albo.begin(), albo.end(), [&](const Impresa& a) { return a.punti < i.punti; });
    const auto k = q - albo.begin();
    if (k >= ALBO) return -1;
    albo.insert(q, i);
    if (albo.size() > ALBO) albo.resize(ALBO);
    return static_cast<int>(k);
}

bool Carriera::rifinisci(Modello m, int k) {
    if (m == Modello::niente || k < 0 || k >= FINITURE || k > confidenza(m)) return false;
    finiture[static_cast<std::size_t>(m)] = static_cast<std::uint8_t>(k);
    return true;
}
bool Carriera::preferisci(Modello m) {
    if (m == Modello::niente || confidenza(m) < PER_COMINCIARE) return false;
    preferita = preferita == m ? Modello::niente : m;
    return true;
}
// La pistola e il mitra ci sono già: chi li preferisce li trova con un pezzo montato. Le altre si aggiungono, con di che usarle
void Carriera::arma_la_notte(Corredo& c) const {
    if (preferita == Modello::niente || confidenza(preferita) < PER_COMINCIARE) return;
    if (preferita == Modello::pistola || preferita == Modello::mitra) {
        c.mano = preferita == Modello::pistola ? 0 : 1;
        Arma& a = c.arma();
        if (compagna.modello == preferita) a.seme = compagna.seme;      // se è la più fedele di tutte, torna proprio lei
        monta(a, preferita == Modello::pistola ? Modulo::silenziatore : Modulo::caricatore), a.colpi = scheda(a).caricatore;
        return;
    }
    Arma a{preferita, Rarita::comune, {}, {}, 0, compagna.modello == preferita ? compagna.seme : 0};
    const Scheda s = scheda(a);
    a.colpi = s.caricatore, c.armi[2] = a, c.mano = 2;
    c.riserva(s.calibro) = std::max(c.riserva(s.calibro), speciale(s.calibro) ? PRIMI[static_cast<std::size_t>(s.calibro)] : DA_BOTTEGA[static_cast<std::size_t>(s.calibro)]);
}

std::string Carriera::scrivi() const {
    std::ostringstream s;
    s << "officina-carriera 1\nesperienza " << esperienza << "\nrigore " << rigore_vinto << "\nperizie";
    for (int g : addestramento.gradi) s << ' ' << g;
    s << "\n";
    for (int k = 0; k < REPERTI; ++k) if (pezzi[static_cast<std::size_t>(k)]) s << "reperto " << reperto(k).sigla << ' ' << pezzi[static_cast<std::size_t>(k)] << "\n";
    for (std::size_t k = 0; k < conti.size(); ++k) if (conti[k]) s << "conto " << CONTI[k].chiave << ' ' << conti[k] << "\n";
    for (std::size_t k = 0; k < fuori.size(); ++k) if (fuori[k]) s << "fuori " << CONTI[k].chiave << ' ' << fuori[k] << "\n";
    for (int k = 0; k < OBIETTIVI; ++k) if (const int q = obiettivi[static_cast<std::size_t>(k)]) s << "obiettivo " << obiettivo(k).sigla << ' ' << q << "\n";
    for (int k = 1; k <= MODELLI; ++k) if (const int q = finiture[static_cast<std::size_t>(k)]) s << "finitura " << immagine(static_cast<Modello>(k)) << ' ' << q << "\n";
    for (int k = 1; k <= MODELLI; ++k) if (const int q = fogge[static_cast<std::size_t>(k)]) s << "fogge " << immagine(static_cast<Modello>(k)) << ' ' << q << "\n";
    if (case_viste) s << "officine " << static_cast<int>(case_viste) << "\n";
    if (compagna.c_e()) s << "compagna " << immagine(compagna.modello) << ' ' << static_cast<int>(compagna.rarita) << ' ' << compagna.seme << ' ' << compagna.caduti << "\n";
    if (preferita != Modello::niente) s << "preferita " << immagine(preferita) << "\n";
    for (const Impresa& i : albo) s << "impresa " << i.seme << ' ' << i.punti << ' ' << i.rigore << ' ' << i.piani << ' ' << i.minuti << ' ' << i.cadute << ' ' << i.livello << ' ' << i.finita << "\n";
    if (addestrato) s << "addestrato 1\n";
    for (const std::string& v : voci) s << "voce " << v << "\n";
    casa.scrivi(s);
    s << "fine\n";
    return s.str();
}
// Le voci che non conosce le salta: un file di una versione più nuova resta leggibile
std::optional<Carriera> Carriera::leggi(const std::string& testo) {
    std::istringstream f(testo);
    std::string riga, parola;
    int versione = 0;
    if (!(f >> parola >> versione) || parola != "officina-carriera" || versione != 1) return {};
    Carriera c;
    bool fine = false;
    while (!fine && std::getline(f, riga)) {
        std::istringstream q(riga);
        if (!(q >> parola)) continue;
        if (parola == "fine") fine = true;
        else if (parola == "esperienza") q >> c.esperienza;
        else if (parola == "rigore") q >> c.rigore_vinto;
        else if (parola == "addestrato") q >> c.addestrato;
        else if (parola == "voce") { std::string v; std::getline(q >> std::ws, v); if (c.voci.size() < 2000 && !v.empty() && v.size() < 80) c.sente(v); }
        else if (parola == "perizie") {
            for (int k = 0, v = 0; k < PERIZIE && q >> v; ++k) c.addestramento.gradi[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(std::clamp(v, 0, perizia(k).gradi));
            q.clear();
        } else if (parola == "reperto") {
            std::string sigla;
            int n = 0;
            if (q >> sigla >> n) if (const int k = reperto_di(sigla); k >= 0) c.pezzi[static_cast<std::size_t>(k)] = std::clamp(n, 0, 1000000);
        } else if (parola == "conto" || parola == "fuori") {
            Conti& v = parola == "conto" ? c.conti : c.fuori;
            std::string quale;
            std::int64_t n = 0;
            if (q >> quale >> n) for (std::size_t k = 0; k < v.size(); ++k) if (quale == CONTI[k].chiave) v[k] = std::max<std::int64_t>(0, n);
        } else if (parola == "obiettivo") {
            std::string sigla;
            int quando = 0;
            if (q >> sigla >> quando) if (const int k = obiettivo_di(sigla.c_str()); k >= 0) c.obiettivi[static_cast<std::size_t>(k)] = std::clamp(quando, 20000101, 99991231);
        } else if (parola == "finitura" || parola == "preferita") {
            std::string quale;
            int n = 0;
            q >> quale;
            if (parola == "finitura") q >> n;
            if (q) for (int k = 1; k <= MODELLI; ++k)
                if (const auto m = static_cast<Modello>(k); quale == immagine(m)) parola == "finitura" ? static_cast<void>(c.finiture[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(std::clamp(n, 0, FINITURE - 1))) : static_cast<void>(c.preferita = m);
        } else if (parola == "fogge") {
            std::string quale;
            int n = 0;
            if (q >> quale >> n) for (int k = 1; k <= MODELLI; ++k) if (quale == immagine(static_cast<Modello>(k))) c.fogge[static_cast<std::size_t>(k)] = static_cast<std::uint16_t>(n & ((1 << FOGGE) - 1));
        } else if (parola == "compagna") {
            std::string quale;
            int r = 0, n = 0;
            std::uint32_t seme = 0;
            if (q >> quale >> r >> seme >> n) for (int k = 1; k <= MODELLI; ++k) if (quale == immagine(static_cast<Modello>(k))) c.compagna = {static_cast<Modello>(k), static_cast<Rarita>(std::clamp(r, 0, 4)), {}, {}, 0, seme, std::max(0, n)};
        } else if (parola == "officine") {
            int n = 0;
            if (q >> n) c.case_viste = static_cast<std::uint8_t>(n & ((1 << CASE) - 1));
        } else if (parola == "impresa") {
            Impresa i;
            if (q >> i.seme >> i.punti >> i.rigore >> i.piani >> i.minuti >> i.cadute >> i.livello >> i.finita && c.albo.size() < ALBO) c.albo.push_back(i);
        } else if (!c.casa.leggi(parola, q)) continue;
        if (!q) return {};
    }
    if (!fine) return {};
    c.esperienza = std::clamp(c.esperienza, 0, serve(LIVELLI)), c.rigore_vinto = std::clamp(c.rigore_vinto, -1, RIGORI - 1);
    for (int k = 1; k <= MODELLI; ++k) c.finiture[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(std::min<int>(c.finiture[static_cast<std::size_t>(k)], c.confidenza(static_cast<Modello>(k))));
    if (c.preferita != Modello::niente && c.confidenza(c.preferita) < PER_COMINCIARE) c.preferita = Modello::niente;
    c.casa.in_regola();
    if (c.liberi() < 0) c.addestramento = {};               // punti che non tornano: si ridistribuiscono
    std::stable_sort(c.albo.begin(), c.albo.end(), [](const Impresa& a, const Impresa& b) { return a.punti > b.punti; });
    return c;
}

}  // namespace officina
