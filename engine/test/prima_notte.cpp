// La prima notte: la mappa si finisce, ogni lezione riconosce il suo gesto, chi cade riprende da dov'era; e il riepilogo di una notte.
#include <algorithm>
#include <cmath>

#include "doctest/doctest.h"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/lezioni.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
const Mappa& scuola() { static const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/addestramento.map"); return m; }
int quale(const char* titolo) { for (int k = 0; k < LEZIONI; ++k) if (std::string(lezione(k).titolo) == titolo) return k; return -1; }
void porta(Mondo& m, const char* sala) { for (const Sala& s : m.mappa().sale) if (s.nome == sala) m.g.p = {static_cast<float>(s.x) + 1.0f, static_cast<float>(s.y) + 3.0f, 0}; }
}  // namespace

TEST_SUITE("prima_notte") {
    TEST_CASE("la mappa si può finire, e ogni lezione ha la sua stanza") {
        const Rapporto r = esamina(scuola());
        for (const auto& s : r.difetti) MESSAGE(s);
        for (const auto& s : r.avvisi) MESSAGE("avviso: ", s);
        CHECK(r.buona());
        CHECK(scuola().presidio == static_cast<int>(scuola().posti.size()));
        int prima = -1;
        for (int k = 0; k < LEZIONI; ++k) {
            const auto& v = scuola().sale;
            const auto s = std::find_if(v.begin(), v.end(), [&](const Sala& q) { return q.nome == lezione(k).sala; });
            REQUIRE(s != v.end());
            CHECK(static_cast<int>(s - v.begin()) >= prima);
            prima = static_cast<int>(s - v.begin());
            CHECK(std::string(lezione(k).testo).size() < 130);
        }
        CHECK(Mappa::leggi(scuola().scrivi()).scrivi() == scuola().scrivi());
    }
    TEST_CASE("le lezioni avanzano una alla volta, e chi va avanti le salta") {
        Mondo m(scuola(), 1, 7, Istruttore::corredo());
        CHECK(m.guardie.size() == scuola().posti.size());
        Istruttore i;
        i.tic(m);
        CHECK(i.attuale() == 0);
        i.girato = 2, m.g.passo = 3;
        CHECK(i.tic(m));
        CHECK(i.stato(0) == Istruttore::fatta);
        CHECK(i.appena() == 0);
        CHECK(i.attuale() == 1);
        porta(m, "infermeria");
        i.tic(m);
        CHECK(i.stato(quale("Ricarica a tempo")) == Istruttore::saltata);
        CHECK(i.attuale() == quale("Curati"));
        m.g.perfette = 1;                                   // fatta più tardi: vale lo stesso
        CHECK(i.tic(m));
        CHECK(i.stato(quale("Ricarica a tempo")) == Istruttore::fatta);
        CHECK(i.attuale() == quale("Curati"));
        porta(m, "cantina");                                // tornare indietro non cambia la lezione
        i.tic(m);
        CHECK(i.attuale() == quale("Curati"));
    }
    TEST_CASE("la cassetta raccolta finisce in tasca, e H la usa") {
        Mondo m(scuola(), 1, 7, Istruttore::corredo());
        Istruttore i;
        porta(m, "infermeria"), i.tic(m);
        const auto c = std::find_if(m.cose.begin(), m.cose.end(), [](const Cosa& q) { return q.tipo == Cosa::medicina && q.quanto >= 30 && q.p.x < 24; });
        REQUIRE(c != m.cose.end());
        m.g.p.x = c->p.x, m.g.p.y = c->p.y, m.tic({}), i.tic(m);
        CHECK(m.g.salute == 75);
        CHECK(m.g.tasche[0].tipo == Tasca::cura);
        CHECK(i.stato(quale("Curati")) == Istruttore::da_fare);
        Comandi h;
        h.cura = true, m.tic(h);
        CHECK(i.tic(m));
        CHECK(i.stato(quale("Curati")) == Istruttore::fatta);
    }
    TEST_CASE("chi cade riprende dalla stanza in cui era, con ciò che aveva") {
        Mondo m(scuola(), 1, 7, Istruttore::corredo());
        Istruttore i;
        i.tic(m), porta(m, "armeria"), m.g.salute = 12, m.g.monete = 777, i.tic(m);
        const Mondo n = i.riprende(scuola(), 9);
        CHECK(n.g.monete == 777);
        CHECK(n.g.salute == 60);
        CHECK(n.g.p.x == doctest::Approx(m.g.p.x));
        CHECK(n.guardie.size() == 3);
        CHECK(Istruttore().riprende(scuola(), 9).guardie.size() == scuola().posti.size());
    }
    TEST_CASE("i gesti riescono davvero, nelle stanze in cui si insegnano") {
        Istruttore i;
        auto gira = [&](Mondo& m, Comandi c, int tic) { for (int k = 0; k < tic; ++k) m.tic(c), i.tic(m), c.coltello = c.trascina = c.granata = c.spara = c.usa = c.ricarica = false; };
        auto fatta = [&](const char* t) { return i.stato(quale(t)) == Istruttore::fatta; };
        Mondo m(scuola(), 3, 7, Istruttore::corredo());
        porta(m, "poligono"), i.tic(m);                     // la ricarica al momento giusto
        m.g.arma().colpi = 5;
        Comandi r;
        r.ricarica = true;
        bool buona = false;
        for (int quando = 10; quando < 90 && !buona; ++quando) {
            Mondo p = m;
            Istruttore j = i;
            p.tic(r);
            for (int k = 0; k < quando; ++k) p.tic({});
            p.tic(r), j.tic(p), buona = j.stato(quale("Ricarica a tempo")) == Istruttore::fatta;
        }
        CHECK(buona);
        const auto d = std::find_if(m.guardie.begin(), m.guardie.end(), [](const Guardia& a) { return a.dorme; });
        REQUIRE(d != m.guardie.end());
        m.g.p = {d->p.x - 0.8f, d->p.y, 0}, m.g.ang = 0;     // alle spalle
        Comandi c;
        c.abbassati = true, m.esposizione(0.1f), gira(m, c, 5);
        CHECK(fatta("Resta al buio"));
        CHECK(m.preda() >= 0);
        c.coltello = true, gira(m, c, 60);
        CHECK(fatta("Alle spalle"));
        c.trascina = true, gira(m, c, 30);
        CHECK(fatta("Sposta il corpo"));
        c.trascina = true, gira(m, c, 5);
        CHECK(m.g.trascina < 0);
        m.g.p = {29.5f, 9.6f, 0}, m.g.ang = 1.2f, c = {}, gira(m, c, 40), c.granata = true, gira(m, c, 40);
        CHECK(fatta("Lancia una granata"));
        for (Guardia& a : m.guardie) if (a.p.x > 25) a.vita = 0, a.fase = Fase::morto;
        gira(m, {}, 2);
        CHECK(fatta("Finisci il lavoro"));
        m.g.salute = 100, m.g.p = {21.9f, 10.35f, 0}, m.g.ang = -1.5708f, c = {};
        for (int k = 0; k < 8 * TIC; ++k) c.usa = true, m.tic(c), i.tic(m);
        CHECK(fatta("Un incarico"));
        m.g.p = {15.4f, 13.5f, 0}, m.g.ang = 1.5708f, m.g.alzo = -0.5f, gira(m, {}, 2), c = {}, c.usa = true, gira(m, c, 90);
        CHECK(fatta("Prendi la doppietta"));
        m.g.p = {13.7f, 13.5f, 0}, m.g.ang = 3.1416f, m.g.alzo = 0, c = {}, gira(m, c, 60), c.spara = true, gira(m, c, 10);
        CHECK(fatta("Bussa forte"));
    }
    TEST_CASE("nella guardiola il buio basta per nascondersi, altrove no") {
        Scena s(DATI, scuola(), 8);
        s.aspetto(0);
        Mondo m(scuola(), 1, 7);
        for (int k = 0; k < 10; ++k) m.tic({}), s.tic(m);
        int buie = 0, tutte = 0;
        for (const Sala& q : scuola().sale) {
            if (q.nome != "guardiola") continue;
            for (int y = q.y; y < q.y + q.h; ++y) { std::string r; for (int x = q.x; x < q.x + q.w; ++x) { const float e = s.esposizione(m, {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 0}); r += std::to_string(static_cast<int>(100 * e)) + " "; ++tutte, buie += e < 0.30f; } MESSAGE(r); }
        }
        CHECK(buie * 3 > tutte);
        CHECK(s.esposizione(m, {21, 3.5f, 0}) > 0.4f);
    }
    TEST_CASE("il pilota la porta in fondo, anche ripartendo") {
        int finite = 0, cadute = 0;
        std::array<int, LEZIONI> fatte{};
        for (std::uint32_t s = 1; s <= 24; ++s) {
            Mondo m(scuola(), s, 7, Istruttore::corredo());
            Istruttore i;
            for (int giro = 0; giro < 8 && m.esito != Esito::vinta; ++giro) {
                if (giro) m = i.riprende(scuola(), s * 100 + static_cast<std::uint32_t>(giro)), ++cadute;
                Pilota p(s + static_cast<std::uint32_t>(giro));
                for (int k = 0; k < 6 * 60 * TIC && m.esito == Esito::in_corso; ++k) m.tic(p.decidi(m)), i.tic(m);
                if (m.esito == Esito::in_corso) { MESSAGE("seme ", s, " fermo in ", m.g.p.x, " ", m.g.p.y); break; }
            }
            finite += m.esito == Esito::vinta;
            for (int k = 0; k < LEZIONI; ++k) fatte[static_cast<std::size_t>(k)] += i.stato(k) == Istruttore::fatta;
        }
        std::string s;
        for (int k = 0; k < LEZIONI; ++k) s += std::string(lezione(k).titolo) + " " + std::to_string(fatte[static_cast<std::size_t>(k)]) + ", ";
        MESSAGE("finite ", finite, " su 24, cadute ", cadute, "; ", s);
        CHECK(finite == 24);
        CHECK(cadute <= 24);
    }
    TEST_CASE("il riepilogo racconta la notte, si salva con lei e non dice chi gioca") {
        Spedizione s(77);
        for (int k = 0; k < 4; ++k) {
            int c = 0;
            while (!s.aperto(c)) ++c;
            s.entra(c);
            Mondo m(scuola(), 1, 7);
            m.g.abbattuti = 5, m.g.sparati = 40, m.g.a_segno = 20, m.g.per_causa[static_cast<std::size_t>(Causa::doppietta)] = 5;
            if (k == 1) m.esito = Esito::persa, m.g.colpa = Colpa::cane, s.caduto(m), s.vota('D');
            else if (k == 2) s.caduto(m);
            else m.esito = Esito::vinta, s.superato(m, 125 * TIC), s.vota('B');
        }
        REQUIRE(s.diario.size() == 4);
        const auto l = Spedizione::leggi(s.scrivi());
        REQUIRE(l);
        CHECK(l->diario == s.diario);
        const std::string t = riepilogo(*l, {"0.55.0", 3});
        MESSAGE(t);
        for (const char* q : {"Officina 0.55.0", "Seme 77", "superato in 2:05, voto B", "per colpa di: un cane", "lasciato dopo", "mira 50% su 40 colpi", "doppietta 20", "2 cadute"}) CHECK_MESSAGE(t.find(q) != std::string::npos, q);
        std::string vecchia = s.scrivi();                   // una notte salvata dalla 054
        for (auto p = vecchia.find("tentativo"); p != std::string::npos; p = vecchia.find("tentativo")) vecchia.erase(p, vecchia.find('\n', p) - p + 1);
        const auto v = Spedizione::leggi(vecchia);
        REQUIRE(v);
        CHECK(v->diario.empty());
        CHECK(v->riga == s.riga);
        Carriera c;
        c.addestrato = true;
        CHECK(Carriera::leggi(c.scrivi())->addestrato);
        CHECK_FALSE(Carriera::leggi(Carriera{}.scrivi())->addestrato);
    }
    TEST_CASE("si sa sempre chi ha ferito") {
        Mondo m(scuola(), 1, 7);
        porta(m, "deposito");
        for (int k = 0; k < 60 * TIC && m.esito == Esito::in_corso; ++k) m.tic({});
        CHECK(m.esito == Esito::persa);
        CHECK(m.g.colpa == Colpa::guardia);
    }
}
