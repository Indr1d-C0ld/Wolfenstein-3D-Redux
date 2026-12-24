// Gli incarichi: ognuno si compie in un modo suo, si può sbagliare o lasciare, e cambia il piano dopo.
#include <algorithm>
#include <cmath>
#include <future>
#include <set>

#include "doctest/doctest.h"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
const char* SALA = R"(cella # muro lato=pietra alto=pietra_alta
cella . f=0 c=1.6
cella p f=0 c=1 lato=porta alto=pietra porta=x
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 2.5 3.5 0
pianta
####################
#...........#......#
#...........#......#
#...........p......E
#...........#......#
#...........#......#
####################
fine
)";
constexpr std::array TUTTI{Incarico::radio, Incarico::carte, Incarico::deposito, Incarico::prigioniero, Incarico::dispaccio, Incarico::centrale, Incarico::colture};
// Chi gioca sta a un passo dall'oggetto e lo guarda
Mondo davanti(const std::string& che, std::initializer_list<Oggetto> altri = {}, std::initializer_list<Posto> chi = {}) {
    Mappa m = Mappa::leggi(SALA);
    if (!che.empty()) m.oggetti.push_back({che, {3.45f, 3.5f, 0}});
    m.oggetti.insert(m.oggetti.end(), altri);
    m.posti.assign(chi);
    Mondo w(m, 5, static_cast<int>(chi.size()));
    w.g.ang = 0;
    return w;
}
int tieni(Mondo& m, int tic) {                              // E premuto; restituisce dopo quanti tic l'incarico è cambiato
    Comandi c;
    c.usa = true;
    const auto prima = m.impegno.stato;
    const int fatti = m.impegno.fatti, innesco = m.impegno.innesco;
    for (int k = 1; k <= tic; ++k) if (m.tic(c); m.impegno.stato != prima || m.impegno.fatti != fatti || (innesco < 0 && m.impegno.innesco >= 0)) return k;
    return -1;
}
void aspetta(Mondo& m, int tic) { for (int k = 0; k < tic; ++k) m.tic({}); }
void granata(Mondo& m, const Punto& p) { Bomba b; b.p = p, b.miccia = 1; m.bombe.push_back(b); m.tic({}); }
int quanti(const Mondo& m, Tipo t) { return static_cast<int>(std::count_if(m.guardie.begin(), m.guardie.end(), [t](const Guardia& a) { return a.tipo == t; })); }
}  // namespace

TEST_SUITE("incarichi") {
    TEST_CASE("la tavola è completa, e una mappa senza quegli oggetti non ha incarichi") {
        std::set<std::string> visti;
        for (Incarico i : TUTTI) {
            const Mansione& m = mansione(i);
            for (const char* t : {m.titolo, m.come, m.dono, m.dopo}) CHECK(visti.insert(t).second);
            CHECK(m.quanti >= 1);
            CHECK((m.oggetto == nullptr) == (i == Incarico::dispaccio));
            if (m.oggetto) {
                CHECK(incarico_di(std::string(m.oggetto)) == i);
                CHECK(incarico_di(std::string(m.finito)) == Incarico::nessuno);
                CHECK(ingombro(m.oggetto) > 0);
                CHECK_FALSE(std::string(m.oggetto).starts_with("cassa"));          // il collaudo le riconosce dal nome
            }
        }
        CHECK(davanti("").impegno.stato == Impegno::nessuno);
        CHECK(davanti("vaso").impegno.quale == Incarico::nessuno);
    }
    TEST_CASE("con E tenuto premuto si compie nel suo tempo, non prima; chi lascia a metà perde terreno") {
        for (Incarico i : {Incarico::radio, Incarico::carte, Incarico::prigioniero, Incarico::centrale, Incarico::colture}) {
            CAPTURE(nome(i));
            const Mansione& q = mansione(i);
            Mondo m = davanti(q.oggetto);
            REQUIRE(m.impegno.quale == i);
            REQUIRE(m.impegno.serve == 1);
            CHECK(tieni(m, q.durata * 2) == q.durata);
            CHECK(m.impegno.stato == Impegno::fatto);
            CHECK(m.compiuto());
            CHECK(m.impegno.di_nascosto);
            CHECK(m.impegno.d_un_fiato);
            CHECK(m.g.meriti[Merito::incarico] == 1);
            CHECK(m.cose[0].nome == q.finito);
            CHECK(tieni(m, q.durata * 2) == -1);            // una volta sola
            Mondo n = davanti(q.oggetto);
            CHECK(tieni(n, q.durata - 10) == -1);
            aspetta(n, 400);
            CHECK(n.impegno.gesto == 0);
            CHECK(tieni(n, q.durata * 2) == q.durata);
            CHECK_FALSE(n.impegno.d_un_fiato);
        }
    }
    TEST_CASE("con più pezzi servono tutti, e lontano o di spalle non si lavora") {
        Mondo m = davanti("coltura", {{"coltura", {2.5f, 2.6f, 0}}});
        REQUIRE(m.impegno.serve == 2);
        CHECK(tieni(m, 300) == mansione(Incarico::colture).durata);
        CHECK(m.impegno.in_corso());
        CHECK(tieni(m, 300) == -1);
        aspetta(m, 5), m.g.ang = -PI / 2;
        CHECK(tieni(m, 300) == mansione(Incarico::colture).durata);
        CHECK(m.impegno.stato == Impegno::fatto);
        Mondo n = davanti("radio");
        n.g.ang = PI;
        CHECK(tieni(n, 400) == -1);
        n.g.ang = 0, n.g.p = {1.5f, 3.5f, 0};
        CHECK(tieni(n, 400) == -1);
    }
    TEST_CASE("radio, generatori e colture vanno bene anche rotti; dai cilindri esce ciò che c'era dentro") {
        for (Incarico i : {Incarico::radio, Incarico::centrale, Incarico::colture}) {
            CAPTURE(nome(i));
            Mondo m = davanti(mansione(i).oggetto);
            m.invulnerabile = true, m.g.p = {1.5f, 3.5f, 0}, m.g.armi[1] = {Modello::mitra, Rarita::comune, {}, {}, 32}, m.g.mano = m.g.prossima = 1;
            const Punto o = m.g.occhio();
            m.g.alzo = (0.55f - o.z) / (3.45f - o.x);
            Comandi c;
            c.spara = true;
            for (int k = 0; k < 400 && m.impegno.in_corso(); ++k) m.g.rinculo = 0, m.g.arma().colpi = 32, m.tic(c);
            CHECK(m.impegno.stato == Impegno::fatto);
            CHECK(m.impegno.spaccati == 1);
            CHECK(m.nubi.size() == (i == Incarico::colture ? 1u : 0u));
            CHECK(m.cose[0].presente);                      // resta lì, rotto
            CHECK(m.cose[0].nome == mansione(i).finito);
            CHECK(m.corrente == (i != Incarico::centrale));
        }
    }
    TEST_CASE("il deposito vuole la carica, dà trenta secondi e fa sul serio; una granata non aspetta") {
        Mondo m = davanti("munizionamento", {{"carica", {10.5f, 1.5f, 0}}});
        CHECK(tieni(m, 300) == -1);                         // a mani vuote non succede niente
        aspetta(m, 2);
        m.g.p = {10.5f, 1.5f, 0}, m.tic({});
        CHECK(m.impegno.carica);
        m.g.p = {2.5f, 3.5f, 0}, m.g.ang = 0;
        CHECK(tieni(m, 300) == mansione(Incarico::deposito).durata);
        CHECK(m.impegno.innesco == Impegno::INNESCO);
        CHECK(m.impegno.in_corso());
        CHECK_FALSE(m.compiuto());
        Mondo sale = m, resta = m;                          // tre modi di finire la stessa cosa
        sale.esito = Esito::vinta;
        CHECK(sale.compiuto());
        m.g.p = {18.0f, 1.5f, 0};
        aspetta(m, Impegno::INNESCO + 60);
        CHECK(m.impegno.stato == Impegno::fatto);
        CHECK(m.g.salute == 100);
        CHECK_FALSE(m.cose[0].presente);
        aspetta(resta, Impegno::INNESCO + 60);
        CHECK(resta.impegno.stato == Impegno::fatto);
        CHECK(resta.esito == Esito::persa);
        Mondo g = davanti("munizionamento");
        g.g.p = {18.0f, 1.5f, 0};
        granata(g, {4.4f, 3.5f, 0.1f});
        CHECK(g.impegno.innesco > 0);
        CHECK(g.impegno.innesco <= 2 * TIC);
        aspetta(g, 3 * TIC);
        CHECK(g.impegno.stato == Impegno::fatto);
    }
    TEST_CASE("il forziere: la combinazione fa presto, l'esplosivo brucia le carte, i colpi non gli fanno niente") {
        Mondo m = davanti("forziere", {{"combinazione", {2.6f, 3.5f, 0}}});
        m.tic({});
        REQUIRE(m.impegno.combinazione);
        CHECK(tieni(m, 600) == TIC);
        Mondo n = davanti("forziere");
        n.invulnerabile = true;
        granata(n, {4.3f, 3.5f, 0.1f});
        CHECK(n.impegno.stato == Impegno::mancato);
        CHECK_FALSE(n.compiuto());
        CHECK(n.cose[0].aperta);
        CHECK(n.g.meriti[Merito::incarico] == 0);
        CHECK(tieni(n, 900) == -1);                         // andata: non si ripete
        CHECK(fibra("forziere")->regge == 0);
    }
    TEST_CASE("l'ufficiale brucia il dispaccio se sa di te e lo lasci fare; se no gli cade di tasca") {
        const Posto lui{Tipo::ufficiale, {15.5f, 1.5f, 0}, 0, {}, false, {"dispaccio"}};
        Mondo m = davanti("", {}, {lui});
        REQUIRE(m.impegno.quale == Incarico::dispaccio);
        REQUIRE(m.ufficiale_col_dispaccio() == 0);
        aspetta(m, Impegno::FUOCO);
        CHECK(m.impegno.in_corso());                        // finché non sospetta niente lo porta in giro
        Mondo b = davanti("", {}, {lui});
        b.guardie[0].fase = Fase::morto, b.guardie[0].vita = 0;
        CHECK(b.ufficiale_col_dispaccio() == -1);
        int quando = 0;
        for (; quando < 60 * TIC && m.impegno.in_corso(); ++quando) m.guardie[0].allertata = true, m.guardie[0].p = lui.p, m.tic({});
        CHECK(m.impegno.stato == Impegno::mancato);
        CHECK(quando >= Impegno::FUOCO / 2);
        CHECK(quando <= Impegno::FUOCO + 10 * TIC);
        CHECK(m.ufficiale_col_dispaccio() == -1);
        // una lama alle spalle, e si raccoglie
        Mondo n = davanti("", {}, {{Tipo::ufficiale, {3.3f, 3.5f, 0}, 0, {}, false, {"dispaccio"}}});
        Comandi c;
        c.coltello = true;
        n.tic(c);
        for (int k = 0; k < 60; ++k) n.tic({});
        REQUIRE_FALSE(n.guardie[0].viva());
        for (int k = 0; k < 40 && n.impegno.in_corso(); ++k)
            for (const Cosa& q : n.cose) if (q.presente && q.nome == "dispaccio") { n.g.p.x = q.p.x, n.g.p.y = q.p.y; n.tic({}); break; }
        CHECK(n.impegno.stato == Impegno::fatto);
        CHECK(n.impegno.di_nascosto);
    }
    TEST_CASE("ciò che si è fatto sotto si sente sopra") {
        const std::initializer_list<Posto> chi{{Tipo::ufficiale, {15.5f, 1.5f, 0}, 0, {}, false, {"granata", "medaglia"}}, {Tipo::mutante, {16.5f, 2.5f, 0}}, {Tipo::guardia, {17.5f, 1.5f, 0}, 0, {}, false, {"granata"}}, {Tipo::ss, {15.5f, 4.5f, 0}, 0, {}, false, {"chiave_oro"}},
                                               {Tipo::guardia, {16.5f, 4.5f, 0}}, {Tipo::guardia, {17.5f, 4.5f, 0}}, {Tipo::ufficiale, {14.5f, 4.5f, 0}, 0, {}, false, {"serbatoio"}, "Il capitano Prova", 2}};
        auto dopo = [&](Incarico i) { Mondo m = davanti("", {}, chi); m.frutta(i); return m; };
        CHECK(dopo(Incarico::nessuno).firma() == davanti("", {}, chi).firma());
        CHECK(dopo(Incarico::radio).muta);
        CHECK(dopo(Incarico::carte).pianta_trovata);
        CHECK(dopo(Incarico::carte).segreti_noti);
        const Mondo d = dopo(Incarico::deposito);
        CHECK(d.guardie.size() == chi.size() - 1);
        CHECK(std::any_of(d.guardie.begin(), d.guardie.end(), [](const Guardia& a) { return a.chiave() == 1; }));
        CHECK(std::none_of(d.guardie.begin(), d.guardie.end(), [](const Guardia& a) { return std::count(a.addosso.begin(), a.addosso.end(), "granata"); }));
        const Mondo o = dopo(Incarico::dispaccio);
        CHECK(quanti(o, Tipo::ufficiale) == 1);             // resta solo chi ha un nome
        const Mondo c = dopo(Incarico::colture);
        for (const Guardia& a : c.guardie) CHECK(a.dorme == (a.tipo == Tipo::mutante));
        CHECK(c.sordi);
    }
    TEST_CASE("dopo le colture lo stesso rumore arriva a metà strada") {
        for (bool colture : {false, true}) {                // un colpo silenziato contro il muro, cinque celle alle spalle di chi guarda altrove
            Mondo m = davanti("", {}, {{Tipo::guardia, {7.5f, 3.5f, 0}}});
            if (colture) m.frutta(Incarico::colture);
            m.g.mano = 0, m.g.armi[0].moduli[0] = Modulo::silenziatore, m.g.ang = PI / 2;
            const int prima = m.g.armi[0].colpi;
            Comandi c;
            c.spara = true, m.tic(c);
            CHECK(m.g.armi[0].colpi == prima - 1);
            CAPTURE(m.guardie[0].sospetto);
            CAPTURE(m.guardie[0].allertata);
            CHECK((m.guardie[0].fase == Fase::sospetto) == !colture);
        }
    }
    TEST_CASE("sulla mappa della notte: uno per piano, diversi nella stessa riga, nessuno dove si comanda") {
        std::set<Incarico> visti;
        for (std::uint32_t seme = 1; seme <= 60; ++seme) {
            const Spedizione s(seme);
            for (int r = 0; r < Spedizione::RIGHE; ++r) {
                std::set<Incarico> fila;
                for (const Piano& p : s.piani[static_cast<std::size_t>(r)]) {
                    CHECK((p.incarico == Incarico::nessuno) == p.capo());
                    CHECK(fila.insert(p.incarico).second);
                    if (p.incarico == Incarico::prigioniero) CHECK(r % Spedizione::PER_DISTRETTO == 0);
                    visti.insert(p.incarico);
                }
            }
        }
        CHECK(visti.size() == TUTTI.size() + 1);
    }
    TEST_CASE("la notte ricorda ciò che si è fatto, lo applica una volta sola e lo salva") {
        for (Incarico i : TUTTI) {
            CAPTURE(nome(i));
            Spedizione s(3);
            s.entra(0);
            Mondo m = davanti("", {}, {{Tipo::ufficiale, {15.5f, 1.5f, 0}}});
            m.guardie[0].conosce = true, m.ora.appostato = 1.0f, m.g.salute = 50;
            m.impegno.quale = i, m.impegno.stato = Impegno::fatto, m.esito = Esito::vinta;
            Mondo senza = m;
            senza.impegno.stato = Impegno::mancato;
            Spedizione t = s;
            s.superato(m, 100), t.superato(senza, 100);
            CHECK(s.dono() == i);
            CHECK(s.incarichi() == 1);
            CHECK(t.dono() == Incarico::nessuno);
            CHECK(t.nemesi.nome.empty() == false);
            CHECK(s.nemesi.nome.empty() == (i == Incarico::radio));
            CHECK((s.corredo.salute > t.corredo.salute) == (i == Incarico::prigioniero));
            const int larga = static_cast<int>(s.piani[1].size());
            int aperte = 0;
            for (int k = 0; k < larga; ++k) aperte += s.aperto(k);
            if (i == Incarico::prigioniero) CHECK(aperte == larga);
            CHECK(s.richiesta(s.piano(1, 0)).al_buio == (i == Incarico::centrale));
            CHECK_FALSE(s.richiesta(s.piano(2, 0)).al_buio);
            // chi l'ha fatto davvero in quel piano si può salvare e riaprire; un incarico di un altro piano no
            s.compiuti[0] = s.piano(0, 0).incarico;
            const auto letta = Spedizione::leggi(s.scrivi());
            REQUIRE(letta.has_value());
            CHECK(letta->scrivi() == s.scrivi());
            CHECK(letta->dono() == s.dono());
            s.compiuti[0] = s.piano(0, 0).incarico == Incarico::radio ? Incarico::carte : Incarico::radio;
            CHECK_FALSE(Spedizione::leggi(s.scrivi()).has_value());
        }
        // una notte cominciata prima degli incarichi si apre lo stesso
        std::string vecchia = Spedizione(9).scrivi();
        const auto da = vecchia.find("\nincarichi");
        REQUIRE(da != std::string::npos);
        vecchia.erase(da, vecchia.find('\n', da + 1) - da);
        CHECK(Spedizione::leggi(vecchia).has_value());
    }
    TEST_CASE("chi passa dai muri può saltare una colonna, e il salvataggio lo sa") {
        for (std::uint32_t seme = 1; seme < 200; ++seme) {
            Spedizione s(seme);
            const auto& prima = s.piani[0];
            const auto k = std::find_if(prima.begin(), prima.end(), [&](const Piano& p) { return p.incarico == Incarico::prigioniero && p.seguenti.size() < s.piani[1].size(); });
            if (k == prima.end()) continue;
            int lontana = 0;
            while (std::find(k->seguenti.begin(), k->seguenti.end(), lontana) != k->seguenti.end()) ++lontana;
            s.strada[0] = k->colonna, s.riga = 1;
            CHECK_FALSE(s.aperto(lontana));
            s.compiuti[0] = Incarico::prigioniero;
            CHECK(s.aperto(lontana));
            s.entra(lontana);
            CHECK(Spedizione::leggi(s.scrivi()).has_value());
            s.compiuti[0] = Incarico::nessuno;
            CHECK_FALSE(Spedizione::leggi(s.scrivi()).has_value());
            return;
        }
        FAIL("nessuna notte adatta");
    }
    TEST_CASE("il generatore aggiunge l'incarico senza spostare il resto, e il collaudo lo trova dove si arriva") {
        std::vector<std::future<std::string>> v;
        for (Incarico i : TUTTI)
            for (int q = 0; q < 3; ++q)
                v.push_back(std::async(std::launch::async, [i, q] {
                    Richiesta r{static_cast<std::uint32_t>(700 + 31 * q + static_cast<int>(i)), 1 + q % 3, q};
                    int prima = 0, dopo = 0;
                    const Mappa base = genera(r, &prima);
                    r.incarico = i;
                    const Mappa m = genera(r, &dopo);
                    const Rapporto k = collauda(m, r.grandezza);
                    std::string guai = std::string(nome(i)) + ": ";
                    const std::size_t inizio = guai.size();
                    for (const std::string& d : k.difetti) guai += d + "; ";
                    if (k.incarico != i) guai += "non riconosciuto; ";
                    const int attesi = mansione(i).quanti - (mansione(i).quanti > 1 && r.grandezza == 1);
                    if (posati(m, i) != attesi) guai += "quanti: " + std::to_string(posati(m, i)) + "; ";
                    if (prima == dopo) {                    // stesso tentativo: stessi muri, stesse sale, stessi posti
                        if (base.posti.size() != m.posti.size()) guai += "posti cambiati; ";
                        for (std::size_t n = 0; n < std::min(base.posti.size(), m.posti.size()); ++n) if (base.posti[n].p.x != m.posti[n].p.x || base.posti[n].p.y != m.posti[n].p.y) { guai += "posto spostato; "; break; }
                        for (int y = 0; y < m.altezza(); ++y) for (int x = 0; x < m.larghezza(); ++x) if (base.at(x, y).muro != m.at(x, y).muro || base.at(x, y).uso != m.at(x, y).uso) guai += "muro spostato; ";
                        int persi = 0;
                        for (const Oggetto& o : base.oggetti) persi += std::none_of(m.oggetti.begin(), m.oggetti.end(), [&](const Oggetto& n) { return n.tipo == o.tipo && n.p.x == o.p.x && n.p.y == o.p.y; });
                        if (persi > attesi) guai += "oggetti persi: " + std::to_string(persi);
                    }
                    if (Mappa::leggi(m.scrivi()).scrivi() != m.scrivi()) guai += "riletta diversa";
                    return guai.size() == inizio ? std::string() : guai;
                }));
        for (auto& f : v) CHECK(f.get() == "");
    }
    TEST_CASE("il pilota porta a termine ogni incarico ed esce, sempre allo stesso modo") {
        std::vector<std::future<std::string>> v;
        for (Incarico i : TUTTI)
            v.push_back(std::async(std::launch::async, [i] {
                Richiesta r{static_cast<std::uint32_t>(40 + static_cast<int>(i)), 1};
                r.incarico = i;
                const Mappa mappa = genera(r);
                std::uint64_t firme[2]{};
                std::string guai;
                for (std::uint64_t& f : firme) {
                    Mondo m(mappa, r.seme);
                    m.invulnerabile = true;
                    Pilota p(r.seme);
                    while (m.tempo < 15 * 60 * TIC && m.esito == Esito::in_corso) m.tic(p.decidi(m));
                    f = m.firma();
                    if (m.esito != Esito::vinta || !m.compiuto()) guai = std::string(nome(i)) + ": esito " + std::to_string(static_cast<int>(m.esito)) + ", stato " + std::to_string(m.impegno.stato);
                }
                return firme[0] == firme[1] ? guai : std::string(nome(i)) + ": due partite diverse";
            }));
        for (auto& f : v) CHECK(f.get() == "");
    }
    TEST_CASE("un incarico compiuto si vede in pagella e nelle statistiche") {
        Carriera con, senza;
        Mondo m = davanti("radio");
        m.esito = Esito::vinta;
        const int poco = senza.chiudi(m, 100, 1, 0, 0, false).totale;
        m.impegno.stato = Impegno::fatto;
        const Pagella p = con.chiudi(m, 100, 1, 0, 0, false);
        CHECK(p.totale > poco);
        CHECK(con.conto(Conto::incarichi) == 1);
        CHECK(con.conto(Conto::radio) == 1);
        CHECK(senza.conto(Conto::incarichi) == 0);
        CHECK(std::string(chiave(Conto::colture)) == "colture");
        const auto letta = Carriera::leggi(con.scrivi());
        REQUIRE(letta.has_value());
        CHECK(*letta == con);
    }
}
