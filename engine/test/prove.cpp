#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <future>
#include <cmath>
#include <set>

#include "doctest/doctest.h"
#include "nucleo/penombra.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
const Mappa& fonderia() { static const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/fonderia.map"); return m; }
const Mappa& quartieri() { static const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/quartieri.map"); return m; }
const char* PICCOLA = R"(cella # muro lato=mattone alto=mattone
cella . f=0 c=2
cella 1 f=0.25 c=2
cella 2 f=0.5 c=2
cella g f=0 c=2 s0=1.0 s1=1.1
cella b f=0 c=0.6
cella o f=0 c=2 tondo
cella r f=0 c=2 ringhiera=e
partenza 1.5 1.5 0
pianta
##########
#...12...#
#..g.....#
#..b..o..#
#....r...#
##########
fine
)";
// Tre sale in fila: porta semplice, porta d'oro, magnetica; una parete segreta in basso
const char* PORTE = R"(cella # muro lato=pietra alto=pietra_alta
cella . f=0 c=1.5
cella p f=0 c=1 lato=porta alto=pietra porta=x
cella o f=0 c=1 lato=porta_oro alto=pietra porta=x serra=oro
cella m f=0 c=1 lato=porta_mag alto=pietra porta=x serra=magnete
cella s f=1 c=1 lato=pietra alto=pietra uso=segreto
cella Q muro lato=pietra alto=pietra pelle_s=quadro,pietra uso=quadro
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 1.5 2.5 0
oggetto chiave_oro 6.5 1.5 0
oggetto corona 1.5 5.5 0
pianta
##########Q########
#....#...#...#....#
#....p...o...m....E
#....#...#...#....#
#s#################
#..################
###################
fine
)";
}  // namespace

TEST_SUITE("nucleo") {
    TEST_CASE("una porta chiusa ferma passi e sguardi, si apre a mano e si richiude da sola") {
        Mondo m(Mappa::leggi(PORTE), 1, 0);
        CHECK(m.mappa().raggio({4.5f, 2.5f, 0.5f}, {1, 0, 0}, 20).t == doctest::Approx(1.0f));                       // il battente e' a meta' cella
        CHECK_FALSE(m.mappa().vede({4.5f, 2.5f, 0.5f}, {7.5f, 2.5f, 0.5f}));
        Comandi c;
        c.avanti = 1;
        for (int i = 0; i < 200; ++i) m.tic(c);
        CHECK(m.g.p.x < 5.0f);
        CHECK(m.davanti() == Uso::porta);
        c.avanti = 0, c.usa = true;
        for (int i = 0; i < 60; ++i) m.tic(c);
        CHECK(m.mappa().at(5, 2).varco == 1.0f);
        CHECK(m.mappa().vede({4.5f, 2.5f, 0.5f}, {7.5f, 2.5f, 0.5f}));
        for (int i = 0; i < 5 * TIC; ++i) m.tic({});
        CHECK(m.mappa().at(5, 2).varco == 0.0f);
        c.usa = false;
        m.tic(c), c.usa = true, m.tic(c), c.usa = false;
        for (int i = 0; i < 60; ++i) m.tic(c);
        c.avanti = 1;
        for (int i = 0; i < 20; ++i) m.tic(c);
        m.g.p = {5.5f, 2.5f, 0}, c.avanti = 0;
        for (int i = 0; i < 9 * TIC; ++i) m.tic(c);
        CHECK(m.mappa().at(5, 2).varco > 0.9f);                                                                   // non si chiude addosso a nessuno
    }
    TEST_CASE("chiavi, corrente e pareti segrete cambiano dove si arriva, e il suono fatica alle porte") {
        Mondo m(Mappa::leggi(PORTE), 1, 0);
        const int qui = m.nodo(m.g.p);
        auto fino_a = [&](int x, int y, Passo chi) { return static_cast<int>(m.distanze(qui, chi)[static_cast<std::size_t>(m.mappa().indice(x, y) * 2)]); };
        CHECK(fino_a(7, 2, Passo::guardie) == 6);
        CHECK(fino_a(7, 2, Passo::suono) == 14);
        CHECK(fino_a(11, 2, Passo::giocatore) < 0);
        CHECK(fino_a(11, 2, Passo::suono) > 0);
        m.g.p = {6.5f, 1.5f, 0};
        m.tic({});
        CHECK(m.g.chiavi == 1);
        CHECK(fino_a(11, 2, Passo::giocatore) == 10);
        CHECK(fino_a(11, 2, Passo::guardie) < 0);
        CHECK(fino_a(16, 2, Passo::giocatore) < 0);
        m.g.p = {10.5f, 1.4f, 0}, m.g.ang = -1.5708f;
        Comandi c;
        c.usa = true;
        m.tic(c);
        CHECK_FALSE(m.corrente);
        CHECK(fino_a(16, 2, Passo::giocatore) > 0);
        CHECK(fino_a(1, 5, Passo::giocatore) < 0);
        m.g.p = {1.5f, 3.5f, 0}, m.g.ang = 1.5708f;
        m.tic({});
        CHECK(m.davanti() == Uso::niente);                                                                        // nessun indizio nell'interfaccia
        m.tic(c);
        for (int i = 0; i < 120; ++i) m.tic({});
        CHECK(m.segreti_trovati == 1);
        CHECK(fino_a(1, 5, Passo::giocatore) == 3);
    }
    TEST_CASE("il pilota prende la chiave, stacca la corrente ed esce") {
        Mondo m(Mappa::leggi(PORTE), 1, 0);
        Pilota p(3);
        for (int t = 0; t < 60 * TIC && m.esito == Esito::in_corso; ++t) m.tic(p.decidi(m));
        CHECK(m.esito == Esito::vinta);
    }
    TEST_CASE("una mappa scritta e riletta resta uguale") {
        for (const Mappa& m : {fonderia(), quartieri(), Mappa::leggi(PORTE)}) {
            const std::string t = m.scrivi();
            CHECK(Mappa::leggi(t).scrivi() == t);
            Mondo a(m, 5), b(Mappa::leggi(t), 5);
            Pilota p(5), q(5);
            for (int i = 0; i < 600; ++i) a.tic(p.decidi(a)), b.tic(q.decidi(b));
            CHECK(std::abs(a.g.p.x - b.g.p.x) < 0.5f);
        }
    }
    TEST_CASE("un raggio incontra muri, gradini, solette, colonne e ringhiere aperte") {
        const Mappa m = Mappa::leggi(PICCOLA);
        CHECK(m.raggio({1.5f, 1.5f, 0.1f}, {1, 0, 0}, 20).t == doctest::Approx(2.5f));      // il primo gradino
        CHECK(m.raggio({1.5f, 1.5f, 0.7f}, {1, 0, 0}, 20).t == doctest::Approx(7.5f));      // sopra i gradini fino al muro
        CHECK(m.raggio({1.5f, 2.5f, 1.05f}, {1, 0, 0}, 20).t == doctest::Approx(1.5f));     // il bordo della soletta
        CHECK(m.raggio({3.5f, 2.5f, 0.5f}, {0, 0, 1}, 20).p.z == doctest::Approx(1.0f));    // da sotto
        CHECK(m.raggio({3.5f, 2.5f, 1.8f}, {0, 0, -1}, 20).p.z == doctest::Approx(1.1f));   // da sopra
        CHECK(m.raggio({1.5f, 3.5f, 0.7f}, {1, 0, 0}, 20).t == doctest::Approx(1.5f));      // il soffitto basso
        CHECK(m.raggio({4.5f, 3.5f, 0.7f}, {1, 0, 0}, 20).t == doctest::Approx(2.0f - COLONNA));
        CHECK(m.raggio({1.5f, 4.5f, 0.2f}, {1, 0, 0}, 20).t == doctest::Approx(7.5f));      // la ringhiera non ferma la vista
    }
    TEST_CASE("la volta è più alta al centro che all'imposta") {
        const Mappa& m = fonderia();
        const Cella& c = m.at(15, 20);
        REQUIRE(c.volta == Cella::lungo_y);
        CHECK(c.mezza == 2.0f);
        CHECK(c.sopra(16.0f, 20.5f) == doctest::Approx(c.c + c.rialzo));
        CHECK(c.sopra(14.0f, 20.5f) == doctest::Approx(c.c));
        CHECK(m.raggio({16.0f, 20.5f, 0.5f}, {0, 0, 1}, 9).p.z == doctest::Approx(c.c + c.rialzo).epsilon(0.001));
    }
    TEST_CASE("si salgono i gradini, non le casse alte, e non si attraversano le ringhiere") {
        Mondo m(Mappa::leggi(PICCOLA), 1, 0);
        Comandi c;
        c.avanti = 1;
        for (int i = 0; i < 200; ++i) m.tic(c);
        CHECK(m.g.p.x > 7.5f);                                                              // salito e ridisceso
        m.g.p = {4.5f, 4.5f, 0}, m.g.ang = 0;
        for (int i = 0; i < 200; ++i) m.tic(c);
        CHECK(m.g.p.x < 6.0f);
        c.salta = true;
        for (int i = 0; i < 60; ++i) m.tic(c), c.salta = !c.salta;
        CHECK(m.g.p.x > 6.0f);                                                              // con un salto si scavalca
    }
    TEST_CASE("chi salta sopra una cassa, un arredo o una ringhiera non ci resta incastrato") {
        const std::string vuota = "cella # muro lato=mattone alto=mattone\ncella . f=0 c=2\npartenza 4.5 4.5 0\npianta\n#########\n#.......#\n#.......#\n#.......#\n#.......#\n#.......#\n#########\nfine\n";
        int provati = 0;
        for (const char* tipo : {"cassa", "cassa2", "botte", "fusto", "tavola", "armatura", "vaso", "lance", "stufa"})
            for (int k = 0; k < 24; ++k) {                                                  // ci cade sopra da ogni lato: in mezzo alla sala, lungo un muro, in un angolo
                Mappa q = Mappa::leggi(vuota);
                const bool largo = k % 3 == 0;
                const Punto o{largo ? 4.5f : 7.5f, k % 3 == 2 ? 1.5f : 3.5f, 0};
                q.oggetti.push_back({tipo, o, 0});
                Mondo m(q, 1, 0);
                if (m.cose.empty() || m.cose.back().raggio <= 0) continue;
                const float a = static_cast<float>(k) * PI / 12, r = m.cose.back().raggio;
                m.g.p = {std::min(7.7f, o.x + 0.12f * std::cos(a)), std::max(1.3f, o.y + 0.12f * std::sin(a)), 0.55f}, m.g.a_terra = false, m.g.vz = 0;
                CAPTURE(k);
                Comandi c;
                for (int i = 0; i < 140; ++i) m.tic(c);                                     // fermo, scivola giù
                if (largo) CHECK(std::hypot(m.g.p.x - o.x, m.g.p.y - o.y) > r + 0.2f);
                c.avanti = 1;
                for (int i = 0; i < 280; ++i) {                                             // poi se ne va verso il fondo della sala, saltando se serve
                    m.g.ang = std::atan2(5.2f - m.g.p.y, 1.8f - m.g.p.x), c.salta = i % 40 == 39;
                    m.tic(c);
                }
                CHECK(std::hypot(m.g.p.x - 1.8f, m.g.p.y - 5.2f) < 0.6f);
                ++provati;
            }
        CHECK(provati > 100);
        Mondo m(Mappa::leggi(PICCOLA), 1, 0);
        m.g.p = {6.02f, 4.5f, 0.46f}, m.g.a_terra = false;
        for (int i = 0; i < 70; ++i) m.tic({});
        CHECK(std::abs(m.g.p.x - 6.0f) > 0.2f);                                             // a cavallo della ringhiera
        m.g.p = {4.5f, 4.5f, 0}, m.g.ang = 0;                                               // e chi cammina non la attraversa
        Comandi c;
        c.avanti = 1;
        for (int i = 0; i < 200; ++i) m.tic(c);
        CHECK(m.g.p.x < 6.0f);
    }
    TEST_CASE("si passa sotto un soffitto basso solo abbassati") {
        Mondo m(Mappa::leggi(PICCOLA), 1, 0);
        m.g.p = {1.5f, 3.5f, 0};
        Comandi c;
        c.avanti = 1;
        for (int i = 0; i < 150; ++i) m.tic(c);
        CHECK(m.g.p.x < 3.0f);
        c.abbassati = true;
        for (int i = 0; i < 90; ++i) m.tic(c);
        CHECK(m.g.p.x > 3.2f);
    }
    TEST_CASE("caricatore, ricarica e riserva tornano") {
        Mondo m(fonderia(), 3, 0);
        Comandi c;
        c.spara = true;
        int t = 0;
        while (m.g.arma().colpi > 0 && t < 400) m.tic(c), ++t;
        REQUIRE(m.g.arma().colpi == 0);
        CHECK(m.g.sparati == 24);
        c.spara = false;
        for (int i = 0; i < 110; ++i) m.tic(c);
        CHECK(m.g.arma().colpi == 24);
        CHECK(m.g.scorta[0] == 48);
    }
    TEST_CASE("la leva è raggiungibile, il montacarichi solo dopo averla tirata") {
        Mondo m(fonderia(), 1, 0);
        const int partenza = m.nodo(m.g.p);
        const auto d = m.distanze(partenza);
        const int leva = m.mappa().indice(12, 3) * 2 + 1, uscita = m.mappa().indice(2, 9) * 2;
        CHECK(d[static_cast<std::size_t>(leva)] > 0);
        CHECK(d[static_cast<std::size_t>(uscita)] < 0);
        m.g.p = {12.5f, 3.5f, 1.25f}, m.g.ang = 0;
        Comandi c;
        m.tic(c);
        CHECK(m.davanti() == Uso::leva);
        c.usa = true;
        for (int i = 0; i < 260; ++i) m.tic(c);
        CHECK(m.leva);
        CHECK(m.distanze(partenza)[static_cast<std::size_t>(uscita)] > 0);
    }
    TEST_CASE("i percorsi girano attorno ai barili, e ci passano quando non ci sono più") {
        Mondo m(fonderia(), 5);
        for (Cosa& k : m.cose) {
            if (k.tipo != Cosa::barile) continue;
            const auto prima = m.distanze(m.nodo(m.g.p));
            CHECK(prima[static_cast<std::size_t>(m.nodo(k.p))] < 0);
            k.presente = false;
            const auto dopo = m.distanze(m.nodo(m.g.p));
            CHECK(dopo[static_cast<std::size_t>(m.nodo(k.p))] >= 0);
        }
    }
    TEST_CASE("chi sta nella cella di un arredo trova la strada per uscirne") {
        Mondo m(fonderia(), 5, 0);
        const int inizio = m.nodo(m.g.p);
        int quanti = 0;
        for (const Cosa& k : m.cose) {
            if (k.raggio <= 0) continue;
            const auto r = m.cammino(m.nodo(k.p), inizio);
            CAPTURE(k.p.x);
            CAPTURE(k.p.y);
            REQUIRE(!r.empty());
            CHECK(r.front() == inizio);
            ++quanti;
        }
        CHECK(quanti > 15);
    }
    TEST_CASE("i posti di guardia e gli oggetti stanno in celle libere e collegate") {
        for (const Mappa* mappa : {&fonderia(), &quartieri()}) {
            Mondo m(*mappa, 1, 0);
            const auto d = m.distanze(m.nodo(m.g.p));
            for (const Posto& p : mappa->posti) {
                CAPTURE(p.p.x);
                CAPTURE(p.p.y);
                const Punto q = m.centro(m.nodo(p.p));
                CHECK(std::abs(q.z - p.p.z) < 0.01f);
                if (p.p.x > 5) CHECK(d[static_cast<std::size_t>(m.nodo(p.p))] >= 0);
                for (const Punto& t : p.ronda) { CAPTURE(t.x); CAPTURE(t.y); CHECK(d[static_cast<std::size_t>(m.nodo(t))] >= 0); }
            }
            for (const Oggetto& o : mappa->oggetti) {        // quelli a mezza quota stanno sulle casse: si prendono saltando
                CAPTURE(o.tipo);
                CAPTURE(o.p.x);
                CAPTURE(o.p.y);
                CHECK(!mappa->at(static_cast<int>(o.p.x), static_cast<int>(o.p.y)).muro);
                if (o.p.z != 0.5f && (o.tipo == "munizioni" || o.tipo == "medicina")) CHECK(d[static_cast<std::size_t>(m.nodo(o.p))] >= 0);
            }
        }
    }
    TEST_CASE("chi non è visto né sentito non dà l'allarme; uno sparo sì") {
        Mondo m(fonderia(), 5, 7);
        m.esposizione(0.0f);
        for (int i = 0; i < 100; ++i) m.tic({});
        CHECK(m.allarme == 0);
        Comandi c;
        c.spara = true;
        m.tic(c);
        for (int i = 0; i < 400; ++i) m.tic({});
        bool sveglia = false;
        for (const Guardia& a : m.guardie) sveglia |= a.allertata || a.sospetto > 0;
        CHECK(sveglia);
    }
}

TEST_SUITE("partite") {
    TEST_CASE("stesso seme e stessi comandi, stessa partita") {
        auto gioca = [](std::uint32_t s) {
            Mondo m(fonderia(), s);
            Pilota p(s);
            for (int i = 0; i < 2500; ++i) m.tic(p.decidi(m));
            return m.firma();
        };
        CHECK(gioca(11) == gioca(11));
        CHECK(gioca(11) != gioca(12));
    }
    TEST_CASE("nelle mappe a mano casse e arredi non chiudono comandi né bottino") {
        for (const Mappa* mappa : {&fonderia(), &quartieri()}) {
            Mondo m(*mappa, 1);
            constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
            for (int y = 1; y < mappa->altezza() - 1; ++y)
                for (int x = 1; x < mappa->larghezza() - 1; ++x) {
                    const Uso u = mappa->at(x, y).uso;
                    if (u != Uso::leva && u != Uso::quadro && u != Uso::uscita) continue;
                    int libere = 0;                         // celle calpestabili da cui ci si arriva con la mano
                    for (int k = 0; k < 4; ++k)
                        if (const int cx = x + DX[k], cy = y + DY[k]; !mappa->at(cx, cy).muro && !mappa->at(cx, cy).chiusa())
                            libere += std::none_of(m.cose.begin(), m.cose.end(), [&](const Cosa& c) { return c.presente && c.raggio > 0 && static_cast<int>(c.p.x) == cx && static_cast<int>(c.p.y) == cy; });
                    CHECK_MESSAGE(libere > 0, "comando murato in ", x, " ", y);
                }
            const auto d = m.distanze(m.nodo(m.g.p), Passo::giocatore);
            for (const Cosa& c : m.cose) {
                if (c.tipo != Cosa::cassa) continue;
                bool ci_si_arriva = false;
                for (int k = 0; k < 4; ++k) {
                    const int n = mappa->indice(static_cast<int>(c.p.x) + DX[k], static_cast<int>(c.p.y) + DY[k]) * 2;
                    ci_si_arriva |= d[static_cast<std::size_t>(n)] >= 0 || d[static_cast<std::size_t>(n + 1)] >= 0;
                }
                CHECK_MESSAGE(ci_si_arriva, "cassa irraggiungibile in ", c.p.x, " ", c.p.y);
            }
        }
    }
    TEST_CASE("le due mappe si completano con semi diversi") {
        for (const Mappa* mappa : {&fonderia(), &quartieri()}) {
        int vinte = 0, perse = 0;
        for (std::uint32_t s = 1; s <= 24; ++s) {
            Mondo m(*mappa, s);
            Pilota p(s);
            int t = 0;
            while (m.esito == Esito::in_corso && t < 240 * TIC) m.tic(p.decidi(m)), ++t;
            MESSAGE(std::string(mappa == &fonderia() ? "fonderia" : "quartieri") << " seme " << s << ": " << (m.esito == Esito::vinta ? "vinta" : m.esito == Esito::persa ? "persa" : "ferma") << " in " << t / TIC << " s, salute " << m.g.salute << ", abbattute " << m.g.abbattuti
                            << " di " << m.guardie.size() << ", colpi " << m.g.sparati << ", pos " << m.g.p.x << " " << m.g.p.y << " " << m.g.p.z);
            CHECK(m.esito != Esito::in_corso);
            vinte += m.esito == Esito::vinta, perse += m.esito == Esito::persa;
        }
        CHECK(vinte >= 4);                                  // né impossibile né scontata per un pilota mediocre
        CHECK(perse >= 1);
        }
    }
}

TEST_SUITE("resa") {
    TEST_CASE("ogni punto è coperto, con al massimo 256 colori e mai l'indice trasparente") {
        // un filo per aspetto: ognuno ha la sua scena, il suo mondo e la sua tela
        std::vector<std::future<std::set<int>>> prove;
        const int quanti = static_cast<int>(Scena(DATI, fonderia(), 1).aspetti().size());
        for (int k = 0; k < quanti; ++k)
            prove.push_back(std::async(std::launch::async, [k] {
                Scena s(DATI, fonderia(), 1);
                Tela t;
                s.aspetto(k);
                Mondo m(fonderia(), 7);
                Pilota p(7);
                std::set<int> c;
                for (int i = 0; i < 1400; ++i) {
                    m.tic(p.decidi(m)), s.tic(m);
                    if (i % 35) continue;
                    s.disegna(t, m, 1), s.interfaccia(t, m, true);
                    c.insert(t.dati(), t.dati() + LARGHEZZA_TELA * ALTEZZA_TELA);
                }
                return c;
            }));
        for (int k = 0; k < quanti; ++k) {
            const std::set<int> c = prove[static_cast<std::size_t>(k)].get();
            CAPTURE(k);
            CHECK(!c.contains(VUOTO));
            CHECK(c.size() > 120);
        }
    }
}

TEST_SUITE("generatore") {
    TEST_CASE("lo stesso seme dà la stessa mappa, semi diversi mappe diverse") {
        const std::string a = genera({42}).scrivi();
        CHECK(a == genera({42}).scrivi());
        CHECK(a != genera({43}).scrivi());
        CHECK(a != genera({42, 1}).scrivi());
        CHECK(Mappa::leggi(a).scrivi() == a);               // e sopravvive alla scrittura su file
    }
    // Le impronte valgono per ogni sistema e ogni compilatore: se cambiano, i semi di chi gioca danno livelli diversi.
    // Se il generatore è cambiato apposta, si riscrivono; altrimenti c'è un ordine o un arrotondamento lasciato al caso
    TEST_CASE("un seme dà lo stesso livello su ogni sistema") {
        struct Impronta { std::uint32_t seme; int grandezza, quartiere; std::uint64_t valore; };
        for (const Impronta& i : {Impronta{314851843, 2, 2, 17381383677900488765ull}, Impronta{7, 1, 0, 14197252011463033979ull}, Impronta{54, 2, 1, 1444802733364529840ull}, Impronta{1992, 3, 2, 16722346167192445185ull}, Impronta{271828, 1, 1, 8406910821127216821ull}, Impronta{8675309, 3, 0, 16849816839074532996ull}}) {
            std::uint64_t h = 1469598103934665603ull;
            for (const char c : genera({i.seme, i.grandezza, i.quartiere}).scrivi()) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
            CAPTURE(i.seme);
            CHECK(h == i.valore);
        }
    }
    TEST_CASE("ogni quartiere e ogni grandezza superano il collaudo") {
        for (int g = 1; g <= 3; ++g)
            for (int q = 0; q < 3; ++q)
                for (std::uint32_t s = 1; s <= 3; ++s) {
                    const Mappa m = genera({s, g, q});
                    const Rapporto r = collauda(m, g);
                    CAPTURE(s); CAPTURE(g); CAPTURE(q);
                    CHECK(r.buona());
                    CHECK(m.palette == nome(static_cast<Quartiere>(q)));
                    CHECK(r.serrature >= 2);
                    CHECK(r.anelli >= g);
                    CHECK(r.vuoto <= 8);
                }
    }
    // Il controllo vale solo se si accorge dei guasti: si prende una mappa buona e la si rompe in un modo per volta
    TEST_CASE("il collaudo scopre una mappa guasta") {
        Mappa buona;
        for (std::uint32_t s = 1;; ++s) {                   // una con entrambe le chiavi
            buona = genera({s});
            const auto ha = [&](const char* che) { return std::any_of(buona.oggetti.begin(), buona.oggetti.end(), [&](const Oggetto& o) { return o.tipo == che; }); };
            if (ha("chiave_oro") && ha("chiave_argento")) break;
        }
        REQUIRE(collauda(buona).buona());
        auto trova = [](const Mappa& m, const std::string& che) {
            const Rapporto r = collauda(m);
            return std::any_of(r.difetti.begin(), r.difetti.end(), [&](const std::string& d) { return d.find(che) != std::string::npos; });
        };
        Mappa m = buona;
        std::erase_if(m.oggetti, [](const Oggetto& o) { return o.tipo == "chiave_oro"; });
        CHECK(trova(m, "l'uscita non si raggiunge"));
        m = buona;                                          // una porta d'oro senza più serratura: la chiave non serve
        for (int y = 0; y < m.altezza(); ++y) for (int x = 0; x < m.larghezza(); ++x) if (m.at(x, y).serra == Serra::oro) m.at(x, y).serra = Serra::nessuna;
        CHECK(collauda(m).serrature == collauda(buona).serrature - 1);
        m = buona;                                          // la chiave d'argento già in tasca all'ingresso, accanto alla partenza
        for (Oggetto& o : m.oggetti) if (o.tipo == "chiave_argento") o.p = m.partenza;
        for (int y = 0; y < m.altezza(); ++y) for (int x = 0; x < m.larghezza(); ++x) if (m.at(x, y).serra == Serra::oro) m.at(x, y).serra = Serra::argento;
        CHECK(!trova(m, "l'uscita non si raggiunge"));
        m = buona;
        const Sala s = *std::find_if(m.sale.begin(), m.sale.end(), [](const Sala& q) { return q.nome == "studio" || q.nome == "magazzino" || q.nome == "caserma"; });
        std::erase_if(m.oggetti, [&](const Oggetto& o) { return o.p.x > static_cast<float>(s.x) && o.p.y > static_cast<float>(s.y) && o.p.x < static_cast<float>(s.x + s.w) && o.p.y < static_cast<float>(s.y + s.h); });
        CHECK(trova(m, "sala spoglia"));
        CHECK(trova(m, "mestiere irriconoscibile"));
        m = buona;
        m.posti.push_back({Tipo::guardia, {m.partenza.x + std::cos(m.partenza_ang), m.partenza.y + std::sin(m.partenza_ang), 0}, 0, {}, false});
        CHECK(trova(m, "troppo vicino alla partenza"));
        m = buona;
        m.posti.resize(4);
        CHECK(trova(m, "pochi nemici"));
        m = buona;
        std::erase_if(m.luci, [&](const Luce& l) { return l.p.x > static_cast<float>(s.x) && l.p.y > static_cast<float>(s.y) && l.p.x < static_cast<float>(s.x + s.w) && l.p.y < static_cast<float>(s.y + s.h); });
        CHECK(trova(m, "sala al buio"));
        m = buona;
        m.oggetti.push_back({"croce", {0.5f, 0.5f, 0}, 0});
        CHECK(trova(m, "oggetto nel muro"));
        m = buona;
        std::erase_if(m.oggetti, [](const Oggetto& o) { return o.tipo == "caricatore"; });
        for (Posto& p : m.posti) p.addosso = {"niente"};
        CHECK(trova(m, "pochi colpi"));
        m = buona;
        std::erase_if(m.oggetti, [](const Oggetto& o) { return o.tipo.starts_with("cassa"); });
        CHECK(trova(m, "meno di due casse"));
    }
    TEST_CASE("menu e messaggi si leggono: le minuscole e gli accenti che mancano si scrivono con le maiuscole") {
        for (const char* f : {"fosforo_5x7", "stampino16", "stampino24"}) {
            const Carattere c = Carattere::carica(std::string(DATI) + "/caratteri/" + f + ".fnt");
            for (const char* t : {"a", "z", "è", "É", "ì", "ò", "ù", "à"}) {
                Tela a, b;
                a.riempi(0), b.riempi(0);
                c.disegna(a, 20, 20, t, 1), c.disegna(b, 20, 20, "?", 1);
                CAPTURE(f); CAPTURE(t);
                CHECK(!std::equal(a.dati(), a.dati() + a.larghezza() * a.altezza(), b.dati()));
            }
        }
    }
}

TEST_SUITE("bottino") {
    // Una stanza sola: l'ufficiale in fondo porta la chiave, la cassa è accanto alla partenza
    const char* STANZA = R"(cella # muro lato=mattone alto=mattone
cella . f=0 c=2
partenza 1.5 1.5 0
oggetto cassa2 2.5 2.5 0 270
nemico ufficiale 8.5 1.5 0 180
addosso serbatoio medaglia chiave_oro mappa
pianta
##########
#........#
#........#
#........#
##########
fine
)";
    TEST_CASE("le cinque rarità escono nelle proporzioni scritte, il posto dà il minimo e la fortuna ricorda") {
        Caso c(41);
        auto conta = [&](Rarita minima, int sfortuna, bool unica) {
            std::array<int, 5> n{};
            for (int k = 0; k < 40000; ++k) ++n[static_cast<std::size_t>(sorteggia(minima, sfortuna, unica, c))];
            return n;
        };
        const auto n = conta(Rarita::comune, 0, true);
        constexpr std::array<int, 5> ATTESI{24000, 9600, 4400, 1600, 400};
        for (std::size_t k = 0; k < 5; ++k) CHECK(std::abs(n[k] - ATTESI[k]) < 120 + ATTESI[k] / 20);
        const auto alto = conta(Rarita::scelto, 0, false), sfortunato = conta(Rarita::comune, 4, true);
        CHECK(alto[0] + alto[1] + alto[4] == 0);            // sotto il minimo del posto non si scende, e l'unica già vista non torna
        CHECK(sfortunato[2] + sfortunato[3] + sfortunato[4] > 2 * (n[2] + n[3] + n[4]));
    }
    TEST_CASE("la rarità dice quanti pezzi e quanti tratti, e i pezzi cambiano davvero l'arma") {
        Caso c(7);
        for (int k = 0; k < 400; ++k) {
            const auto m = static_cast<Modello>(1 + k % 4);
            const auto r = static_cast<Rarita>(k / 4 % 5);
            const Arma a = forgia(m, r, c);
            const auto pezzi = std::count_if(a.moduli.begin(), a.moduli.end(), [](Modulo q) { return q != Modulo::niente; });
            const auto tratti = std::count_if(a.tratti.begin(), a.tratti.end(), [](Tratto q) { return q != Tratto::niente; });
            CHECK(pezzi == std::min(2, static_cast<int>(r)));
            CHECK((tratti > 0) == (r >= Rarita::cimelio));
            CHECK(a.colpi == scheda(a).caricatore);
            for (Modulo q : a.moduli) CHECK((q == Modulo::niente || adatto(m, q)));
            CHECK((a.moduli[0] == Modulo::niente || a.moduli[0] != a.moduli[1]));
        }
        Arma a{Modello::mitra, Rarita::comune, {}, {}, 24};
        const Scheda prima = scheda(a);
        CHECK(monta(a, Modulo::silenziatore).fatto);
        CHECK(a.rarita == Rarita::campo);
        CHECK(scheda(a).rumore < prima.rumore * 0.5f);
        CHECK_FALSE(monta(a, Modulo::silenziatore).fatto);  // due uguali non si montano
        CHECK(monta(a, Modulo::molla).fatto);
        CHECK(scheda(a).ricarica < prima.ricarica);
        CHECK(a.rarita == Rarita::scelto);
        CHECK(monta(a, Modulo::canna).tolto == Modulo::silenziatore);       // esce il più vecchio
        Arma f{Modello::fucile, Rarita::comune, {}, {}, 5};
        CHECK_FALSE(monta(f, Modulo::silenziatore).fatto);
    }
    TEST_CASE("ciò che un nemico porta finisce a terra, chiave compresa") {
        Mondo m(Mappa::leggi(STANZA), 5);
        REQUIRE(m.guardie.size() == 1);
        CHECK(m.guardie[0].chiave() != 0);
        m.invulnerabile = true;
        m.cose.clear();
        Pilota p(3);
        while (m.guardie[0].viva() && m.tempo < 60 * TIC) m.tic(p.decidi(m));
        REQUIRE(!m.guardie[0].viva());
        auto c_e = [&](const char* n) { return std::any_of(m.cose.begin(), m.cose.end(), [n](const Cosa& c) { return c.nome == n; }); };       // anche se già raccolta
        for (const char* n : {"chiave_oro", "mappa", "medaglia", "caricatore"}) CHECK_MESSAGE(c_e(n), n);
        CHECK(m.guardie[0].addosso.empty());
        for (int k = 0; k < 40 * TIC && !(m.g.chiavi && m.pianta_trovata); ++k) {
            Comandi c = p.decidi(m);
            for (const Cosa& q : m.cose) if (q.presente && q.tipo != Cosa::arma) { const float a = std::atan2(q.p.y - m.g.p.y, q.p.x - m.g.p.x) - m.g.ang; c = {}, c.avanti = std::cos(a), c.lato = std::sin(a); break; }
            m.tic(c);
        }
        CHECK(m.g.chiavi != 0);
        CHECK(m.pianta_trovata);
        CHECK(m.g.monete >= 250);                           // la medaglia è moneta
    }
    TEST_CASE("una cassa offre due pezzi e ne dà uno solo") {
        for (std::uint32_t s = 1; s <= 40; ++s) {
            Mondo m(Mappa::leggi(STANZA), s);
            m.guardie.clear(), m.invulnerabile = true;
            m.g.p = {2.5f, 1.55f, 0}, m.g.ang = 1.5708f;
            m.tic({});
            REQUIRE(m.vicina() >= 0);
            Comandi e;
            e.usa = true;
            m.tic(e), m.tic({}), m.tic({});
            CHECK(m.casse_aperte == 1);
            auto offerte = [&] { return std::count_if(m.cose.begin(), m.cose.end(), [](const Cosa& c) { return c.presente && c.gruppo >= 0; }); };
            CHECK(offerte() == 2);
            for (const Cosa& c : m.cose) if (c.gruppo >= 0 && c.tipo == Cosa::arma) CHECK(c.pezzo.rarita >= Rarita::scelto);     // cassa2: Scelto o meglio
            REQUIRE(m.vicina() >= 0);
            const Cosa scelta = m.cose[static_cast<std::size_t>(m.vicina())];
            m.tic(e), m.tic({});
            CHECK(offerte() == 0);
            if (scelta.tipo == Cosa::arma) CHECK(std::count(m.g.armi.begin(), m.g.armi.end(), scelta.pezzo) == 1);
            else CHECK(std::any_of(m.g.tasche.begin(), m.g.tasche.end(), [&](const Tasca& t) { return t.tipo == Tasca::modulo && t.quale == scelta.quale; }));
        }
    }
    TEST_CASE("sei tasche: la settima cosa resta fuori, ciò che si usa libera il posto") {
        Mondo m(Mappa::leggi(STANZA), 2);
        m.guardie.clear();
        for (int k = 0; k < 6; ++k) CHECK(m.g.intasca({k ? Tasca::modulo : Tasca::cura, k ? Modulo::molla : Modulo::niente}));
        CHECK_FALSE(m.g.intasca({Tasca::siero, Modulo::niente}));
        m.g.salute = 100;
        CHECK_FALSE(m.usa_tasca(0));                        // a salute piena la cassetta non si spreca
        m.g.salute = 30;
        CHECK(m.usa_tasca(0));
        CHECK(m.g.salute == 70);
        CHECK(m.g.intasca({Tasca::siero, Modulo::niente}));
        CHECK(m.usa_tasca(1));                              // il pezzo passa sull'arma in mano
        CHECK(m.g.arma().ha(Modulo::molla));
        m.lascia_tasca(2);
        CHECK(m.g.tasche[2].tipo == Tasca::vuota);
        m.lascia_arma(0);
        CHECK(m.g.armi[0].c_e());                           // la pistola non si lascia mai
    }
    TEST_CASE("nessuno riparte a secco, e la bottega fa i conti giusti") {
        Corredo vuoto;
        vuoto.scorta = {0, 0}, vuoto.salute = 3;
        for (Arma& a : vuoto.armi) a.colpi = 0;
        rifornisci(vuoto);
        CHECK(vuoto.scorta[0] >= SCORTA_MINIMA);
        CHECK(vuoto.armi[0].colpi == scheda(vuoto.armi[0]).caricatore);
        CHECK(vuoto.salute >= 60);
        for (std::uint32_t s = 1; s <= 200; ++s) {
            Corredo c;
            c.monete = 3000, c.salute = 50;
            auto v = bottega(c, s);
            CHECK(v.size() >= 6);
            CHECK(std::count_if(v.begin(), v.end(), [&](const Offerta& o) { return !impedimento(c, o); }) >= 3);
            for (Offerta& o : v) {
                const int prima = c.monete, dovuto = o.costo - resto(c, o);
                const bool si = !impedimento(c, o);
                if (o.tipo == Offerta::arma) if (const Arma* g = c.gemella(o.pezzo.modello)) CHECK(pregio(o.pezzo) > pregio(*g));
                CHECK(compra(c, o) == si);
                CHECK(c.monete == (si ? prima - dovuto : prima));
                CHECK(c.monete >= 0);
                const bool unica = o.tipo == Offerta::arma || o.tipo == Offerta::modulo || o.tipo == Offerta::siero || o.tipo == Offerta::veste;
                if (si) CHECK(o.venduta == unica);          // munizioni e cure si ricomprano finché c'è posto
                if (unica) CHECK_FALSE(compra(c, o));
            }
        }
    }
    TEST_CASE("ciò che si porta passa da un livello al seguente") {
        Corredo c;
        c.armi[2] = {Modello::fucile, Rarita::cimelio, {Modulo::mirino, Modulo::canna}, {Tratto::freddo, Tratto::niente}, 5};
        c.monete = 1234, c.livello = 3, c.tasche[1] = {Tasca::siero, Modulo::niente}, c.uniche = 4;
        const Mondo m(Mappa::leggi(STANZA), 9, 7, c);
        CHECK(m.g.armi == c.armi);
        CHECK(m.g.monete == 1234);
        CHECK(m.g.livello == 3);
        CHECK(m.g.tasche[1].tipo == Tasca::siero);
        CHECK(m.g.uniche == 4);
    }
}

// Una sala spoglia con una cassa di legno in mezzo e una stanzetta chiusa da una porta
const char* ARENA = R"(cella # muro lato=pietra alto=pietra_alta
cella . f=0 c=1.6
cella K muro lato=cassa alto=cassa
cella P muro lato=pietra alto=pietra_alta
cella p f=0 c=1 lato=porta alto=pietra porta=x
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 2.5 5.5 0
pianta
########################
#...............#......#
#...............#......#
#...............#......#
#...............#......#
#...............p......E
#...............#......#
#.......K.......#......#
#.......P.......#......#
#...............#......#
########################
fine
)";
Mondo arena(std::initializer_list<Posto> chi, std::uint32_t seme = 5) {
    Mappa m = Mappa::leggi(ARENA);
    m.posti.assign(chi);
    return Mondo(m, seme, static_cast<int>(chi.size()));
}
void guarda(Mondo& m, const Punto& q) {                      // gira la testa del giocatore verso un punto, senza passare dai comandi
    const Punto o = m.g.occhio();
    m.g.ang = std::atan2(q.y - o.y, q.x - o.x), m.g.alzo = (q.z - o.z) / std::max(0.1f, std::hypot(q.x - o.x, q.y - o.y));
}
Arma ferro(Modello k) { Arma a{k, Rarita::comune, {}, {}, 0}; a.colpi = scheda(a).caricatore; return a; }
void in_mano(Mondo& m, const Arma& a) { const int k = a.corta() ? 0 : 1; m.g.armi[static_cast<std::size_t>(k)] = a, m.g.mano = m.g.prossima = k, m.g.scorta = {120, 90}; }

TEST_SUITE("scontro") {
    TEST_CASE("colpito alle spalle si cade in avanti, di fronte sulla schiena") {
        for (const bool dietro : {false, true}) {
            Mondo m = arena({{Tipo::guardia, {5.5f, 5.5f, 0}, 0}});
            Guardia& a = m.guardie[0];
            m.invulnerabile = true, in_mano(m, ferro(Modello::pistola));
            guarda(m, {5.5f, 5.5f, 0.80f});
            a.ang = m.g.ang + (dietro ? 0.0f : PI);
            Comandi c;
            c.spara = true, m.tic(c);
            REQUIRE(!a.viva());
            CHECK(a.bocconi == dietro);
        }
    }
    TEST_CASE("testa, braccio e gamba hanno ciascuno il suo effetto") {
        struct Prova { float z, lato; Parte parte; };
        for (const Prova& q : {Prova{0.80f, 0, Parte::testa}, Prova{0.55f, 0, Parte::corpo}, Prova{0.55f, 0.19f, Parte::braccio}, Prova{0.15f, 0.02f, Parte::gamba}}) {
            Mondo m = arena({{Tipo::ss, {5.5f, 5.5f, 0}, 0}});
            m.invulnerabile = true;
            in_mano(m, ferro(Modello::pistola));
            guarda(m, {5.5f, 5.5f + q.lato, q.z});
            Comandi c;
            c.spara = true, m.tic(c);
            REQUIRE(m.g.a_segno == 1);
            CHECK(m.g.parte == q.parte);
            CHECK((q.parte == Parte::testa) == !m.guardie[0].viva());
            CHECK(m.guardie[0].gamba == (q.parte == Parte::gamba));
            CHECK((m.guardie[0].braccio > 0) == (q.parte == Parte::braccio));
        }
    }
    TEST_CASE("al secondo colpo al braccio l'arma cade, e dopo un po' esce quella di riserva") {
        Mondo m = arena({{Tipo::ss, {5.5f, 5.5f, 0}, 0}});
        m.invulnerabile = true;
        in_mano(m, ferro(Modello::pistola));
        m.guardie[0].vita = 500;
        for (int k = 0; k < 900 && m.guardie[0].braccio < 2; ++k) {
            const Guardia& a = m.guardie[0];
            const float v = std::atan2(a.p.y - m.g.p.y, a.p.x - m.g.p.x);
            guarda(m, {a.p.x - std::sin(v) * 0.19f, a.p.y + std::cos(v) * 0.19f, a.p.z + 0.55f});
            Comandi c;
            c.spara = k % 20 == 0, m.tic(c);
        }
        REQUIRE(m.guardie[0].braccio == 2);
        CHECK(m.guardie[0].colpi == 0);
        CHECK(m.g.disarmati == 1);
        CHECK(std::any_of(m.cose.begin(), m.cose.end(), [](const Cosa& c) { return c.presente && c.tipo == Cosa::arma && c.pezzo.modello == Modello::mitra; }));
        for (int k = 0; k < 20 * TIC && m.guardie[0].braccio == 2; ++k) m.tic({});
        CHECK(m.guardie[0].braccio == 1);
        CHECK(m.guardie[0].arma.modello == Modello::pistola);
    }
    TEST_CASE("il fucile passa il legno, non la pietra; la pistola nessuno dei due") {
        auto ferita = [](Modello k, float y) {
            Mondo m = arena({{Tipo::ss, {11.5f, y, 0}, 0}});
            m.g.p = {5.5f, y, 0};
            in_mano(m, ferro(k));
            guarda(m, {11.5f, y, 0.55f});
            Comandi c;
            c.spara = true, m.tic(c);
            return 80 - m.guardie[0].vita;
        };
        CHECK(ferita(Modello::fucile, 7.5f) > 30);
        CHECK(ferita(Modello::pistola, 7.5f) == 0);
        CHECK(ferita(Modello::fucile, 8.5f) == 0);
    }
    TEST_CASE("una raffica vicina fa abbassare la testa a chi ragiona, non al mutante") {
        for (const Tipo t : {Tipo::guardia, Tipo::ss, Tipo::mutante}) {
            Mondo m = arena({{t, {11.5f, 3.5f, 0}, 3.14159265f}});
            m.invulnerabile = true;
            in_mano(m, ferro(Modello::mitra));
            m.guardie[0].allertata = true, m.guardie[0].vita = 5000;
            float alta = 0;
            for (int k = 0; k < 70; ++k) {
                const Guardia& a = m.guardie[0];
                guarda(m, {a.p.x, a.p.y + 0.55f, a.p.z + 0.6f});
                Comandi c;
                c.spara = true, m.tic(c);
                alta = std::max(alta, a.pressione);
            }
            if (t == Tipo::mutante) CHECK(alta == 0);
            else CHECK(alta > GIU_LA_TESTA);
        }
    }
    TEST_CASE("ricarica attiva: al momento giusto si accorcia, a quello sbagliato si allunga") {
        for (const Modello k : {Modello::pistola, Modello::mitra, Modello::fucile, Modello::rotante}) {
            auto quanto = [k](float quando) {
                Mondo m = arena({});
                in_mano(m, ferro(k));
                m.g.arma().colpi = 1;
                Comandi c;
                c.ricarica = true, m.tic(c);
                const int durata = m.g.durata;
                int t = 0;
                for (; m.g.ricarica > 0 && t < 2000; ++t) c.ricarica = quando > 0 && t == static_cast<int>(quando * static_cast<float>(durata)), m.tic(c);
                CHECK(m.g.arma().colpi == scheda(m.g.arma()).caricatore);
                return t;
            };
            const float giusto = scheda(ferro(k)).finestra + scheda(ferro(k)).larga * 0.5f;
            const int normale = quanto(0);
            CHECK(quanto(giusto) < normale * 3 / 4);
            CHECK(quanto(0.34f) > normale * 5 / 4);
        }
    }
    TEST_CASE("alle spalle si elimina in silenzio, di fronte no") {
        for (const bool dietro : {true, false}) {
            Mondo m = arena({{Tipo::guardia, {3.4f, 5.5f, 0}, dietro ? 0.0f : 3.14159265f}, {Tipo::guardia, {6.5f, 3.5f, 0}, 0}});
            const std::size_t vicino = m.guardie[0].p.x < 5 ? 0 : 1;
            guarda(m, {3.4f, 5.5f, 0.6f});
            m.tic({});
            CHECK((m.preda() == static_cast<int>(vicino)) == dietro);
            Comandi c;
            c.coltello = true;
            for (int k = 0; k < LAMA; ++k) m.tic(c);
            CHECK(m.g.silenziose == (dietro ? 1 : 0));
            CHECK((m.guardie[1 - vicino].sospetto > 0) == !dietro);          // il compagno poco lontano sente solo la seconda
            if (dietro) { CHECK(m.allarmi == 0); CHECK_FALSE(m.guardie[vicino].viva()); }
        }
    }
    TEST_CASE("un caduto alla luce si nota da lontano, al buio no; e si può portare via") {
        for (const float luce : {0.9f, 0.05f}) {
            Mondo m = arena({{Tipo::guardia, {3.3f, 5.5f, 0}, 0}, {Tipo::guardia, {10.5f, 5.5f, 0}, 3.14159265f}});
            const std::size_t mio = m.guardie[0].p.x < 5 ? 0 : 1;
            m.esposizione(0), m.g.basso = true;
            Guardia& caduto = m.guardie[mio];
            caduto.fase = Fase::morto, caduto.tempo = 200, caduto.luce = luce;
            m.g.p = {3.5f, 9.5f, 0};
            Comandi c;
            c.abbassati = true;
            for (int k = 0; k < 40; ++k) m.tic(c);
            CHECK(caduto.trovato == (luce > 0.5f));
        }
        Mondo m = arena({{Tipo::guardia, {3.3f, 5.5f, 0}, 0}});
        m.guardie[0].fase = Fase::morto, m.guardie[0].tempo = 200;
        guarda(m, {3.3f, 5.5f, 0.1f});
        REQUIRE(m.corpo() == 0);
        Comandi c;
        c.trascina = true, m.tic(c);
        REQUIRE(m.g.trascina == 0);
        c.trascina = false, c.avanti = -1, c.corri = true, m.g.ang = 3.14159265f / 2;
        for (int k = 0; k < 2 * TIC; ++k) m.tic(c);
        CHECK(std::hypot(m.guardie[0].p.x - m.g.p.x, m.guardie[0].p.y - m.g.p.y) < 0.9f);
        CHECK(m.guardie[0].p.y < 4.0f);
        c.trascina = true, m.tic(c);
        CHECK(m.g.trascina < 0);
    }
    TEST_CASE("dalla granata si scappa; il mutante resta dov'è") {
        for (const Tipo t : {Tipo::guardia, Tipo::mutante}) {
            Mondo m = arena({{t, {9.5f, 3.5f, 0}, 3.14159265f}});
            m.invulnerabile = true, m.g.granate = 1;
            m.guardie[0].vita = 5000;
            m.g.p = {4.5f, 3.5f, 0}, m.g.ang = 0, m.g.alzo = 0;
            Comandi c;
            c.granata = true;
            for (int k = 0; k < LANCIO; ++k) m.tic(c);
            CHECK(m.g.granate == 0);
            REQUIRE(m.bombe.size() == 1);
            bool fugge = false;
            Punto dove;
            for (int k = 0; k < 4 * TIC && !m.bombe.empty(); ++k) dove = m.bombe[0].p, m.tic({}), fugge |= m.guardie[0].fuga > 0;
            CHECK(m.bombe.empty());
            CHECK(fugge == (t == Tipo::guardia));
            CHECK(dove.z < 0.3f);
            CHECK(dove.x > 6.5f);
            if (t == Tipo::guardia) CHECK(std::hypot(m.guardie[0].p.x - dove.x, m.guardie[0].p.y - dove.y) > 2.2f);
        }
    }
    TEST_CASE("chi ha una granata stana chi si nasconde") {
        int tirate = 0;
        for (std::uint32_t s = 1; s <= 8; ++s) {
            Mondo m = arena({{Tipo::ss, {13.5f, 4.5f, 0}, 3.14159265f, {}, false, {"granata"}}}, s);
            m.invulnerabile = true;
            m.g.p = {6.5f, 5.5f, 0};
            m.guardie[0].allertata = true, m.guardie[0].ultimo = m.g.p;
            for (int k = 0; k < 40; ++k) m.tic({});
            m.g.p = {8.5f, 9.4f, 0}, m.g.basso = true;       // dietro il pilastro
            Comandi c;
            c.abbassati = true;
            for (int k = 0; k < 10 * TIC; ++k) if (m.tic(c); !m.bombe.empty()) { ++tirate; break; }
        }
        CHECK(tirate >= 2);
    }
    TEST_CASE("finché l'ufficiale vive la squadra copre e aggira; caduto lui si scompone") {
        Mondo m = arena({{Tipo::ufficiale, {13.5f, 2.5f, 0}, 3.14159265f}, {Tipo::guardia, {12.5f, 4.5f, 0}, 3.14159265f}, {Tipo::ss, {13.5f, 6.5f, 0}, 3.14159265f}});
        m.invulnerabile = true;
        for (const Guardia& a : m.guardie) CHECK(a.squadra == m.guardie[0].squadra);
        for (Guardia& a : m.guardie) a.vita = 5000, a.allertata = true, a.ultimo = m.g.p;
        bool copre = false, aggira = false;
        for (int k = 0; k < 12 * TIC; ++k) {
            m.tic({});
            for (const Guardia& a : m.guardie) copre |= a.compito == Compito::copre, aggira |= a.compito == Compito::aggira || a.fianco;
        }
        CHECK(copre);
        CHECK(aggira);
        for (Guardia& a : m.guardie) if (a.tipo == Tipo::ufficiale) {
            a.vita = 1, a.p = {5.5f, 5.5f, 0}, a.cammino.clear();
            in_mano(m, ferro(Modello::fucile)), m.g.p = {2.5f, 5.5f, 0}, guarda(m, {5.5f, 5.5f, 0.55f});
        }
        Comandi c;
        c.spara = true, m.tic(c);
        for (const Guardia& a : m.guardie)
            if (a.tipo == Tipo::ufficiale) CHECK_FALSE(a.viva());
            else { CHECK(a.smarrito > 0); CHECK(a.compito == Compito::libero); }
    }
    TEST_CASE("il cane fiuta, corre e morde, ma una porta lo ferma") {
        Mondo m = arena({{Tipo::cane, {6.5f, 3.5f, 0}, 0}});
        m.esposizione(0);
        for (int k = 0; k < 8 * TIC && m.g.salute == 100; ++k) m.tic({});
        CHECK(m.guardie[0].allertata);
        CHECK(m.g.salute < 100);
        Mondo n = arena({{Tipo::cane, {19.5f, 5.5f, 0}, 3.14159265f}});
        n.guardie[0].allertata = true, n.guardie[0].ultimo = n.g.p, n.guardie[0].da_vista = 0;
        for (int k = 0; k < 12 * TIC; ++k) n.tic({});
        CHECK(n.g.salute == 100);
        CHECK(n.guardie[0].p.x > 16.5f);
    }
    TEST_CASE("fra una colonna e uno spigolo non si resta incastrati") {
        Mappa a = Mappa::leggi(ARENA);
        a.oggetti.push_back({"colonna", {7.5f, 6.5f, 0}, 0});
        for (float verso : {0.0f, -0.785f, -1.571f}) {       // due punti di contatto: est, nord e la diagonale devono portare fuori
            Mondo m(a, 5, 0);
            m.g.p = {7.86776f, 6.82392f, 0}, m.g.ang = verso;
            Comandi c;
            c.avanti = 1.0f, c.corri = true;
            for (int k = 0; k < TIC; ++k) m.tic(c);
            CAPTURE(verso);
            CHECK(std::hypot(m.g.p.x - 7.86776f, m.g.p.y - 6.82392f) > 0.5f);
        }
    }
    TEST_CASE("chi cade su un tavolo lascia la chiave dove si può prendere") {
        Mappa a = Mappa::leggi(ARENA);
        a.oggetti.push_back({"tavolo", {5.5f, 5.5f, 0}, 0});
        Posto u{Tipo::ufficiale, {5.5f, 5.54f, 0}, 0};
        u.addosso = {"chiave_oro"};
        a.posti = {u};
        for (std::uint32_t s = 1; s <= 12; ++s) {
            Mondo m(a, s, 1);
            m.invulnerabile = true;
            in_mano(m, ferro(Modello::pistola));
            guarda(m, {5.5f, 5.54f, 0.80f});
            Comandi c;
            c.spara = true, m.tic(c);
            REQUIRE_FALSE(m.guardie[0].viva());
            const auto k = std::find_if(m.cose.begin(), m.cose.end(), [](const Cosa& q) { return q.tipo == Cosa::chiave; });
            REQUIRE(k != m.cose.end());
            const Punto q = k->p;
            CAPTURE(s);
            CHECK(std::hypot(q.x - 5.5f, q.y - 5.5f) > 0.35f);
            m.g.p = {q.x + (q.x < 5.5f ? -1.5f : 1.5f), q.y, 0};
            c = {}, c.avanti = 1.0f;
            for (int t = 0; t < 3 * TIC && !m.g.chiavi; ++t) guarda(m, q), m.tic(c);
            CHECK(m.g.chiavi == 1);
        }
    }
    TEST_CASE("chi ti cerca si ferma al bordo del tavolo, non ci entra") {
        Mappa a = Mappa::leggi(ARENA);
        a.oggetti.push_back({"tavolo", {5.5f, 5.5f, 0}, 0});
        a.posti = {Posto{Tipo::ss, {12.5f, 3.5f, 0}, 3.14f}};
        Mondo m(a, 5, 1);
        m.g.p = {20.5f, 2.5f, 0};
        Guardia& g = m.guardie[0];
        g.fase = Fase::indaga, g.tempo = 0, g.ultimo = {5.2f, 5.9f, 0}, g.da_vista = 30;
        float meno = 99.0f;
        for (int t = 0; t < 10 * TIC; ++t) m.tic({}), meno = std::min(meno, std::hypot(g.p.x - 5.5f, g.p.y - 5.5f));
        CHECK(meno < 1.6f);                                  // ci è andato davvero
        CHECK(meno > 0.35f);
    }
}

TEST_SUITE("livelli") {
    TEST_CASE("il pilota gioca livelli mai visti e non resta mai bloccato") {
        int vinte = 0;
        for (std::uint32_t s = 1; s <= 6; ++s) {
            Mondo m(genera({s, 1 + static_cast<int>(s % 2)}), s);
            Pilota p(s);
            while (m.tempo < 20 * 60 * TIC && m.esito == Esito::in_corso) m.tic(p.decidi(m));
            CAPTURE(s);
            CHECK(m.esito != Esito::in_corso);
            vinte += m.esito == Esito::vinta;
        }
        CHECK(vinte >= 1);
        MESSAGE("livelli generati: " << vinte << " vinti su 6");
    }
}

TEST_SUITE("stili") {
    // il criterio della tappa: due armi diverse portano a due modi diversi di vincere, sugli stessi livelli
    struct Conto { int vinte = 0, ferme = 0, allarmi = 0, zitte = 0, sparati = 0; };
    Conto conta(Stile stile, std::uint32_t primo, std::uint32_t quanti) {
        std::vector<std::future<Conto>> giri;
        for (std::uint32_t k = 0; k < quanti; ++k)
            giri.push_back(std::async(std::launch::async, [stile, s = primo + k] {
                Corredo c;
                if (stile == Stile::ombra) c.armi = {Arma{Modello::pistola, Rarita::scelto, {Modulo::silenziatore, Modulo::mirino}, {}, 8}, Arma{}, Arma{}}, c.mano = 0;
                else c.armi[1] = {Modello::rotante, Rarita::comune, {}, {}, 60}, c.scorta[1] = 90, c.granate = 3;
                Mondo m(genera({s, 1, -1}), s, 7, c);
                Pilota p(s, 0.045f, 20, stile);
                Penombra luce(m.mappa());
                while (m.tempo < 8 * 60 * TIC && m.esito == Esito::in_corso) {
                    m.esposizione(luce.in(m.mappa(), m.g.p, m.corrente));
                    if (m.tempo % 20 == 0) for (Guardia& a : m.guardie) if (!a.viva()) a.luce = luce.in(m.mappa(), a.p, m.corrente);
                    m.tic(p.decidi(m));
                }
                if (m.esito != Esito::vinta) return Conto{0, m.esito == Esito::in_corso, 0, 0, 0};
                return Conto{1, 0, m.allarmi, m.g.silenziose, m.g.sparati};
            }));
        Conto t;
        for (auto& f : giri) { const Conto c = f.get(); t.vinte += c.vinte, t.ferme += c.ferme, t.allarmi += c.allarmi, t.zitte += c.zitte, t.sparati += c.sparati; }
        return t;
    }
    TEST_CASE("P38 silenziata e rotante vincono in due modi diversi") {
        const Conto o = conta(Stile::ombra, 1, 24), a = conta(Stile::assalto, 1, 24);
        MESSAGE("ombra: vinte " << o.vinte << " su 24, allarmi " << o.allarmi << ", silenziose " << o.zitte << ", colpi " << o.sparati);
        MESSAGE("assalto: vinte " << a.vinte << " su 24, allarmi " << a.allarmi << ", silenziose " << a.zitte << ", colpi " << a.sparati);
        CHECK(o.ferme + a.ferme == 0);
        CHECK(o.vinte >= 12);
        CHECK(a.vinte >= 12);
        CHECK(o.allarmi * a.vinte * 10 < a.allarmi * o.vinte * 7);                          // per partita vinta, meno del settanta per cento degli allarmi
        CHECK(o.sparati * a.vinte * 10 < a.sparati * o.vinte * 8);
        CHECK(o.zitte > 0);
        CHECK(a.zitte == 0);
    }
}
