// Il Mulino: soldi, lavori, armi che tornano, contratti, notte del giorno, salvataggi, la casa da percorrere, il poligono.
#include <cmath>
#include <queue>
#include <set>
#include <sstream>

#include "casa.hpp"
#include "doctest/doctest.h"
#include "grafica/risorse.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"
#include "nucleo/rifugio.hpp"
#include "nucleo/spedizione.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
Carriera con(int grado, int marchi = 100000) {
    Carriera c;
    c.casa.marchi = marchi;
    for (auto& g : c.casa.gradi) g = static_cast<std::uint8_t>(grado);
    return c;
}
void libera(Carriera& c, int n) { c.conti[static_cast<std::size_t>(Conto::prigioniero)] = n; }
Arma arma(Modello m, Rarita r = Rarita::cimelio, std::uint32_t seme = 4711) { Arma a{m, r, {}, {}, 0}; a.seme = seme; return a; }
Spedizione finita(std::uint32_t seme = 7) { Spedizione s(seme); s.riga = Spedizione::RIGHE, s.stato = Spedizione::Stato::finita; return s; }
void preme(Pannello& p, Carriera& c, std::initializer_list<Pannello::Tasto> v) { for (auto t : v) p.tasto(t, c); }
}  // namespace

TEST_SUITE("rifugio") {
    TEST_CASE("I lavori si pagano, un grado alla volta") {
        Carriera c = con(0, 1200);
        CHECK(costo(c, Stanza::banco) == 1200);
        CHECK(costruisci(c, Stanza::banco));
        CHECK(c.casa.marchi == 0);
        CHECK(c.casa.grado(Stanza::banco) == 1);
        CHECK_FALSE(costruisci(c, Stanza::radio));
        CHECK(c.conto(Conto::lavori) == 1);
        c = con(GRADI_STANZA);
        for (int k = 0; k < STANZE; ++k) { CHECK(costo(c, static_cast<Stanza>(k)) == 0); CHECK_FALSE(costruisci(c, static_cast<Stanza>(k))); }
        CHECK(c.casa.fatte() == STANZE * GRADI_STANZA);
        // un ornamento cambiato rende metà del vecchio, mai di più
        const int prima = c.casa.marchi;
        CHECK(arreda_angolo(c, 0, 11));
        CHECK(arreda_angolo(c, 0, 0));
        CHECK(c.casa.marchi == prima - ornamento(11).costo / 2);
        CHECK_FALSE(arreda_angolo(c, 0, 0));
        CHECK_FALSE(arreda_angolo(c, ANGOLI, 1));
    }

    TEST_CASE("Chi si libera viene ad abitare, se c'è un letto") {
        Carriera c = con(0);
        libera(c, 1000);
        CHECK(abitanti(c) == 0);
        CHECK(in_attesa(c) == ABITANTI);
        for (int g = 1; g <= 3; ++g) { c.casa.gradi[static_cast<std::size_t>(Stanza::dormitorio)] = static_cast<std::uint8_t>(g); CHECK(abitanti(c) == 2 * g); CHECK(in_attesa(c) == ABITANTI - 2 * g); }
        libera(c, 0);
        CHECK(abitanti(c) == 0);
        CHECK(in_attesa(c) == 0);
    }

    TEST_CASE("Le armi tornano a casa quando la notte finisce, e non quando si lascia") {
        Carriera c = con(1);
        Spedizione s = finita();
        s.corredo.armi = {arma(Modello::pistola, Rarita::cimelio), Arma{Modello::mitra, Rarita::comune, {}, {}, 0}, arma(Modello::fucile, Rarita::scelto)};
        s.corredo.monete = 5000;
        const int prima = c.casa.marchi;
        const Rientro e = rincasa(c, s);
        CHECK(e.finita);
        CHECK(e.armi.size() == 2);                          // quella di serie no
        CHECK(c.casa.rastrelliera.size() == 2);
        CHECK(e.moneta == 500);
        CHECK(e.piani == 100 * Spedizione::RIGHE);
        CHECK(c.casa.marchi == prima + e.totale());
        for (const Arma& a : c.casa.rastrelliera) CHECK(a.colpi == scheda(a).caricatore);

        Carriera d = con(1);
        Spedizione m(9);
        CHECK(rincasa(d, m).totale() == 0);                 // appena cominciata: niente
        CHECK(d.conto(Conto::rientri) == 0);
        m.riga = 4, m.corredo.armi[0] = arma(Modello::pistola), m.corredo.monete = 1000;
        const Rientro q = rincasa(d, m);
        CHECK_FALSE(q.finita);
        CHECK(q.armi.empty());
        CHECK(q.moneta == 50);
        CHECK(q.piani == 200);
    }

    TEST_CASE("Un'unica doppia si vende da sola, e la rastrelliera non trabocca") {
        Carriera c = con(3);
        Spedizione s = finita();
        s.corredo.armi = {arma(Modello::mitra, Rarita::unico), Arma{}, Arma{}};
        CHECK(rincasa(c, s).armi.size() == 1);
        const Rientro due = rincasa(c, s);
        CHECK(due.armi.empty());
        CHECK(due.moneta > s.corredo.monete / 10);
        for (int k = 0; k < 20; ++k) { s.corredo.armi[0] = arma(Modello::pistola, Rarita::cimelio, 100u + static_cast<unsigned>(k)); rincasa(c, s); }
        CHECK(static_cast<int>(c.casa.rastrelliera.size()) <= c.casa.posti() + Rifugio::IN_ARRIVO);
        c.casa.scelta = 3;
        const Arma cara = c.casa.rastrelliera[3];
        Spedizione n(11);
        parti(c, n);
        CHECK(static_cast<int>(c.casa.rastrelliera.size()) <= c.casa.posti());
        CHECK(n.corredo.arma().modello == cara.modello);    // proprio quella scelta
        CHECK(n.corredo.arma().seme == cara.seme);
        CHECK(n.arrivo.arma().seme == cara.seme);           // e la sosta la ricorda
        CHECK(c.casa.scelta == -1);
    }

    TEST_CASE("Si porta via solo ciò che si può pagare") {
        Carriera c = con(3, 0);
        c.casa.rastrelliera = {arma(Modello::fucile)}, c.casa.scelta = 0, c.casa.pacchi = 0b111;
        Spedizione s(5);
        const Corredo prima = s.corredo;
        parti(c, s);
        CHECK(c.casa.marchi == 0);
        CHECK(c.casa.rastrelliera.size() == 1);
        CHECK(s.corredo.granate == prima.granate);
        CHECK(s.corredo.arma().modello == prima.arma().modello);
        c = con(3, 5000), c.casa.pacchi = 0b111111;
        c.casa.in_regola();
        int n = 0;
        for (int k = 0; k < PACCHI; ++k) n += c.casa.ha(static_cast<Pacco>(k));
        CHECK(n == 3);
        CHECK(spesa(c) == 3 * COSTO_PACCO);
        libera(c, 1000);
        CHECK(spesa(c) == 2 * COSTO_PACCO);                 // il primo lo offre Ada
        const int marchi = c.casa.marchi;
        Spedizione q(6);
        parti(c, q);
        CHECK(c.casa.marchi == marchi - 2 * COSTO_PACCO);
        CHECK(c.casa.pacchi == 0);
        CHECK(q.corredo.granate > prima.granate);
    }

    TEST_CASE("Al banco i pezzi passano da un'arma all'altra senza moltiplicarsi") {
        Carriera c = con(1);
        Arma a = arma(Modello::mitra, Rarita::cimelio);
        a.moduli = {Modulo::niente, Modulo::niente};
        int montati = 0;
        for (int m = 1; m < static_cast<int>(Modulo::QUANTI); ++m) if (adatto(Modello::mitra, static_cast<Modulo>(m)) && montati < 2) montati += monta(a, static_cast<Modulo>(m)).fatto;
        REQUIRE(montati >= 1);
        c.casa.rastrelliera = {a, arma(Modello::mitra, Rarita::cimelio, 5), arma(Modello::pistola, Rarita::unico)};
        auto pezzi = [&c] { int n = static_cast<int>(c.casa.cassetto.size()); for (const Arma& q : c.casa.rastrelliera) if (q.rarita != Rarita::unico) for (Modulo m : q.moduli) n += m != Modulo::niente; return n; };
        const int tutti = pezzi();
        CHECK(smonta(c, 0, 0));
        CHECK(pezzi() == tutti);
        CHECK(c.casa.cassetto.size() == 1);
        CHECK(rimonta(c, 1, 0));
        CHECK(pezzi() == tutti);
        CHECK_FALSE(smonta(c, 2, 0));                       // le uniche non si toccano
        CHECK_FALSE(rimonta(c, 0, 5));
    }

    TEST_CASE("I contratti: la bacheca, l'impegno, il premio") {
        Carriera c = con(3);
        libera(c, 1000);
        const auto v = bacheca(c);
        CHECK(v.size() == 5);
        CHECK(std::set<int>(v.begin(), v.end()).size() == v.size());
        CHECK(bacheca(c) == v);                             // guardarla non la cambia
        ++c.conti[static_cast<std::size_t>(Conto::notti)];
        CHECK(bacheca(c) != v);
        CHECK(firma(c, bacheca(c)[0]));
        CHECK(firma(c, bacheca(c)[0]));                     // la seconda volta si lascia
        CHECK(c.casa.contratto == -1);
        for (int k = 0; k < CONTRATTI; ++k) {               // una notte vuota: solo i limiti sono rispettati
            CAPTURE(contratto(k).nome);
            Spedizione s = finita();
            s.nemici = 100, s.segreti_totali = 10, s.tesori_totali = 10, s.contratto = k;
            CHECK(avanzo(k, s).onorato == contratto(k).limite);
            Spedizione aperta(3);
            CHECK_FALSE(avanzo(k, aperta).onorato);         // prima della fine non si paga nessuno
            const Rientro e = rincasa(c, s);
            CHECK(e.onorato == contratto(k).limite);
            CHECK((e.premio > 0) == e.onorato);
        }
        Spedizione s = finita();
        s.abbattuti = 111, s.cadute = 1, s.minuti = 361;
        for (int k : {0, 1, 2}) { CHECK_FALSE(avanzo(k, s).onorato); CHECK(avanzo(k, s).perduto); }
    }

    TEST_CASE("La notte del giorno è uguale per tutti e vale una volta") {
        CHECK(giorno_numero(20270101) - giorno_numero(20261231) == 1);
        CHECK(giorno_numero(20280301) - giorno_numero(20280228) == 2);       // bisestile
        CHECK(rigore_del_giorno(20261227) == rigore_del_giorno(20270103));   // stesso giorno della settimana
        std::set<std::uint32_t> semi;
        for (int d = 20261201; d <= 20261231; ++d) semi.insert(seme_del_giorno(d));
        CHECK(semi.size() == 31);
        CHECK(seme_del_giorno(20261226) == seme_del_giorno(20261226));
        const Spedizione a = notte_del_giorno(20261226), b = notte_del_giorno(20261226);
        CHECK(a.seme == b.seme);
        CHECK(a.contratto == -1);
        Carriera c = con(0);
        for (int d : {20261229, 20261230, 20261231, 20270101}) { Spedizione s = finita(); s.giorno = d; CHECK(rincasa(c, s).del_giorno); }
        CHECK(c.casa.fila == 4);
        CHECK(c.casa.di_fila(20270101) == 4);
        CHECK(c.casa.di_fila(20270102) == 4);               // oggi si può ancora giocare
        CHECK(c.casa.di_fila(20270103) == 0);
        Spedizione s = finita();
        s.giorno = 20270101;
        rincasa(c, s);
        CHECK(c.casa.giorni.size() == 4);
        CHECK(c.conto(Conto::giornaliere) == 4);
    }

    TEST_CASE("Si salva e si rilegge tale e quale, e i profili di prima restano buoni") {
        Carriera c = con(3, 12345);
        c.casa.gradi[2] = 1, c.casa.rastrelliera = {arma(Modello::mitra, Rarita::unico, 40503), arma(Modello::balestra, Rarita::campo, 9)}, c.casa.rastrelliera[0].caduti = 77;
        for (Arma& a : c.casa.rastrelliera) a.colpi = scheda(a).caricatore;
        c.casa.cassetto = {static_cast<Modulo>(1), static_cast<Modulo>(3)}, c.casa.scelta = 1, c.casa.pacchi = 0b101, c.casa.contratto = 4, c.casa.angoli = {1, 2, 3, 4, 5, 6};
        c.casa.stile[7] = {5, 1, 4}, c.casa.onorati[3] = 8, c.casa.tiro[2] = 199, c.casa.giorni = {{20261225, 100}, {20261226, 5000}}, c.casa.fila = 9;
        const auto d = Carriera::leggi(c.scrivi());
        REQUIRE(d);
        CHECK(d->casa == c.casa);
        const auto vecchio = Carriera::leggi("officina-carriera 1\nesperienza 9000\nrigore 1\nfine\n");
        REQUIRE(vecchio);
        CHECK(vecchio->casa == Rifugio{});
        const auto guasto = Carriera::leggi("officina-carriera 1\ncasa 500 99 255 11 0 9 9 9 9 9 9 9 99 99 99 99 99 99\narma cannone 1 0 0 0 0 1 0\ncassetto 3 1 1 1\nfine\n");
        REQUIRE(guasto);
        const Rifugio r = guasto->casa;
        CHECK(r.scelta == -1);
        CHECK(r.rastrelliera.empty());
        for (int g : r.gradi) CHECK(g <= GRADI_STANZA);
        Spedizione s = notte_del_giorno(20261226);
        s.contratto = 6;
        const auto t = Spedizione::leggi(s.scrivi());
        REQUIRE(t);
        CHECK(t->giorno == 20261226);
        CHECK(t->contratto == 6);
        CHECK(Spedizione(3).scrivi().find("contratto") == std::string::npos);
    }

    TEST_CASE("La casa si percorre tutta, in ogni stato, e a ogni cosa si arriva davanti") {
        for (int g = 0; g <= GRADI_STANZA; ++g)
            for (int gente : {0, 1000}) {
                CAPTURE(g); CAPTURE(gente);
                Carriera c = con(g);
                libera(c, gente);
                for (auto& p : c.pezzi) p = 1;
                for (int k = 0; k < 5; ++k) c.conti[static_cast<std::size_t>(Conto::castellano) + static_cast<std::size_t>(k)] = 1;
                for (int k = 0; k < c.casa.posti(); ++k) c.casa.rastrelliera.push_back(arma(static_cast<Modello>(1 + k % MODELLI), Rarita::cimelio, 50u + static_cast<unsigned>(k)));
                for (int k = 0; k < ANGOLI; ++k) c.casa.angoli[static_cast<std::size_t>(k)] = static_cast<std::uint8_t>(12 - k);
                const Mappa pianta = mulino(c);
                Mondo m(pianta, 1, 7);
                arreda(m, c);
                CHECK(m.guardie.empty());
                CHECK(m.impegno.quale == Incarico::nessuno);
                int armi = 0;
                for (const Cosa& q : m.cose) armi += q.tipo == Cosa::arma;
                CHECK(armi == static_cast<int>(c.casa.rastrelliera.size()));
                // a passi di un quinto di cella, col corpo di chi gioca; le porte si aprono
                constexpr int N = 5;
                const Mappa& a = m.mappa();
                auto chiuso = [&](float x, float y) {
                    for (float dx : {-0.2f, 0.2f}) for (float dy : {-0.2f, 0.2f}) if (a.at(static_cast<int>(x + dx), static_cast<int>(y + dy)).muro) return true;
                    for (const Cosa& q : m.cose) if (q.presente && ingombro(q.nome) > 0 && std::hypot(q.p.x - x, q.p.y - y) < ingombro(q.nome) + 0.2f) return true;
                    return false;
                };
                std::vector<char> visto(static_cast<std::size_t>(a.larghezza() * N * a.altezza() * N));
                std::queue<std::pair<int, int>> coda;
                auto apri = [&](int x, int y) {
                    if (x < 0 || y < 0 || x >= a.larghezza() * N || y >= a.altezza() * N || visto[static_cast<std::size_t>(y * a.larghezza() * N + x)]) return;
                    if (chiuso((static_cast<float>(x) + 0.5f) / N, (static_cast<float>(y) + 0.5f) / N)) return;
                    visto[static_cast<std::size_t>(y * a.larghezza() * N + x)] = 1, coda.push({x, y});
                };
                apri(static_cast<int>(m.g.p.x * N), static_cast<int>(m.g.p.y * N));
                REQUIRE(!coda.empty());
                const auto luoghi = postazioni(c);
                std::set<int> arrivati;
                std::set<int> stanze;
                while (!coda.empty()) {
                    const auto [x, y] = coda.front();
                    coda.pop();
                    const Punto p{(static_cast<float>(x) + 0.5f) / N, (static_cast<float>(y) + 0.5f) / N, 0};
                    stanze.insert(static_cast<int>(stanza_di(p)));
                    for (std::size_t k = 0; k < luoghi.size(); ++k)
                        if (!arrivati.contains(static_cast<int>(k)) && davanti(luoghi, p, std::atan2(luoghi[k].p.y - p.y, luoghi[k].p.x - p.x)) == static_cast<int>(k)) arrivati.insert(static_cast<int>(k));
                    apri(x + 1, y), apri(x - 1, y), apri(x, y + 1), apri(x, y - 1);
                }
                CHECK(stanze.size() == static_cast<std::size_t>(STANZE + 1));
                for (std::size_t k = 0; k < luoghi.size(); ++k) CHECK_MESSAGE(arrivati.contains(static_cast<int>(k)), "postazione ", static_cast<int>(luoghi[k].che), " ", luoghi[k].quale);
            }
    }

    TEST_CASE("In casa non si spara e non si muore; al poligono si tira, e i colpi al centro contano") {
        Carriera c = con(1);
        const Mappa pianta = mulino(c);
                Mondo m(pianta, 1, 7);
        arreda(m, c);
        Comandi q;
        q.spara = true;
        const int prima = m.g.sparati;
        for (int k = 0; k < 200; ++k) m.tic(q);
        CHECK(m.g.sparati == prima);
        Tiro t;
        REQUIRE(t.comincia(m, c, Arma{Modello::pistola, Rarita::comune, {}, {}, 0}));
        CHECK_FALSE(t.comincia(m, c, Arma{Modello::pistola, Rarita::comune, {}, {}, 0}));
        m.g.p = {13.5f, 17.5f, 0}, m.g.ang = 3.1415927f;
        for (const Cosa& b : m.cose) if (b.nome == "bersaglio" && std::abs(b.p.y - 17.0f) < 0.1f) m.g.p.y = b.p.y;
        int tic = 0;
        bool fine = false;
        while (!fine && tic < Tiro::DURATA + Tiro::PRONTI + 5) {
            q.spara = tic % 40 == 0;                        // un colpo alla volta, col rinculo che torna
            m.g.alzo = 0, m.g.ang = 3.1415927f;             // chi tira riporta giù la canna dopo ogni colpo
            m.tic(q), fine = t.tic(m), ++tic;
        }
        CHECK(fine);
        CHECK(t.colpi() > 10);
        MESSAGE("pistola: " << t.punti() << " punti con " << t.colpi() << " colpi");
        CHECK(t.punti() > 3 * t.colpi());
        CHECK(t.punti() <= 10 * t.colpi());
        CHECK_FALSE(m.armato);
        CHECK(segna_tiro(c, t));
        CHECK_FALSE(segna_tiro(c, t));
        CHECK(c.conto(Conto::serie_tiro) == 2);
        CHECK(Tiro::anelli({0, 0, 0}, {0, 0, 0}) == 10);
        CHECK(Tiro::anelli({0, 0, 0}, {0, 0.5f, 0}) == 0);
        CHECK_FALSE(Tiro::adatta(Arma{Modello::lanciafiamme, Rarita::comune, {}, {}, 0}));
    }

    TEST_CASE("I pannelli: ogni scelta si raggiunge dai tasti, e nessuno resta chiuso dentro") {
        using P = Pannello;
        Carriera c = con(3);
        libera(c, 1000);
        c.casa.rastrelliera = {arma(Modello::mitra), arma(Modello::pistola, Rarita::unico)};
        for (int che = P::partenza; che <= P::rientro; ++che) {
            CAPTURE(che);
            P p;
            p.oggi = 20261226, p.tornato = Rientro{};
            p.apri(static_cast<P::Che>(che));
            Caso caso(static_cast<std::uint32_t>(che) * 77u);
            for (int k = 0; k < 4000; ++k) {                // tasti a caso: gli indici restano dentro, i conti mai sotto zero
                p.tasto(static_cast<P::Tasto>(caso.fino(8)), c);
                CHECK(c.casa.marchi >= 0);
                if (p.che == P::nessuno) p.apri(static_cast<P::Che>(che));
            }
            preme(p, c, {P::indietro, P::indietro});
            CHECK(p.che == P::nessuno);
        }
        Carriera d = con(0, 1200);
        P p;
        p.apri(P::lavori, 0);
        preme(p, d, {P::conferma});
        CHECK(p.destra);
        CHECK(p.tasto(P::conferma, d) == P::speso);
        CHECK(d.casa.grado(Stanza::rastrelliera) == 1);
        CHECK(p.rifai);
        CHECK(p.tasto(P::conferma, d) == P::negato);        // finiti i soldi
        p.aperta = p.preziosa = true, p.apri(P::partenza);
        CHECK(p.tasto(P::conferma, d) == P::continua);
        p.tasto(P::giu, d);
        CHECK(p.tasto(P::conferma, d) == P::scatto);        // prima chiede
        CHECK(p.tasto(P::conferma, d) == P::parte);
    }

    TEST_CASE("Le immagini di casa ci sono tutte, anche senza i file dell'originale") {
        const std::string dati = DATI;
        Risorse r;
        for (const char* s : FILE_SERIE) r.leggi(dati + "/serie/" + s);
        r.colora(Palette::carica(dati + "/palette/castello.pal"));
        for (int k = 0; k < PELLI; ++k) for (Sup s : {pelle(k).lato, pelle(k).alto}) CHECK_MESSAGE(r.trova(nome(s)), pelle(k).nome);
        for (int k = 0; k < SUOLI; ++k) CHECK_MESSAGE(r.trova(nome(suolo(k).pav)), suolo(k).nome);
        for (Sup s : {Sup::uscio, Sup::solaio}) CHECK(r.trova(nome(s)));
        for (int k = 0; k < PACCHI; ++k) CHECK_MESSAGE((r.trova(provvista(static_cast<Pacco>(k)).immagine) || r.trova(std::string("oggetto.") + provvista(static_cast<Pacco>(k)).immagine + ".0")), provvista(static_cast<Pacco>(k)).nome);
        for (int k = 0; k < ABITANTI; ++k) for (int v = 0; v < 16; ++v) CHECK(r.trova(std::string("oggetto.") + persona(static_cast<Abitante>(k)).figura + "." + std::to_string(v)));
        for (const char* n : {"bersaglio", "banco_arm", "scaffale", "carte", "progetti", "macina", "mensola"}) for (int v = 0; v < 16; ++v) CHECK_MESSAGE(r.trova(std::string("oggetto.") + n + "." + std::to_string(v)), n);
    }
}
