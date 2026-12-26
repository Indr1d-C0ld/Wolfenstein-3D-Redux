// Le Cisterne: un solo pelo d'acqua che sale e scende con le pompe, chi ci cammina dentro, i cavi scoperti, il Palombaro.
#include <algorithm>
#include <cmath>
#include <set>

#include "doctest/doctest.h"
#include "grafica/risorse.hpp"
#include "nucleo/bozza.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
// A sinistra l'asciutto, in mezzo il gradino e il fondo, a destra di nuovo l'asciutto; il comando delle pompe sta sulla parete di sinistra
Mappa vasca(bool ferma = false, float bassa = -0.42f) {
    Mappa m = Mappa::leggi(R"(cella # muro lato=calcare alto=calcare
cella . f=0 c=1.6
cella g f=-0.25 c=1.6 lato=vasca pav=fondo
cella f f=-0.5 c=1.6 lato=vasca pav=fondo
cella P muro lato=pompa alto=calcare uso=pompa
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 1.5 3.5 180
pianta
####################
#...ggggffffgggg...#
#...ggggffffgggg...#
P...ggggffffgggg...E
#...ggggffffgggg...#
#...ggggffffgggg...#
####################
fine
)");
    m.acqua_bassa = bassa, m.acqua_alta = -0.06f, m.acqua_ferma = ferma;
    return m;
}
Mondo mondo(bool ferma = false, std::initializer_list<Posto> chi = {}, std::initializer_list<Oggetto> cose = {}) {
    Mappa m = vasca(ferma);
    m.posti.assign(chi), m.oggetti.assign(cose);
    return Mondo(m, 5, static_cast<int>(chi.size()));
}
void aspetta(Mondo& m, int tic) { for (int k = 0; k < tic; ++k) m.tic({}); }
bool sentito(const Mondo& m, Suono s) { return std::any_of(m.eventi.begin(), m.eventi.end(), [s](const Evento& e) { return e.suono == s; }); }
float strada(Mondo& m, float x) {                           // quanto si cammina in un secondo e mezzo partendo da lì, verso l'alto della pianta
    m.g.p = {x, 5.5f, m.mappa().at(static_cast<int>(x), 5).f}, m.g.ang = -PI / 2;
    aspetta(m, 20);
    Comandi c;
    c.avanti = 1;
    const float y = m.g.p.y;
    for (int k = 0; k < 60; ++k) m.tic(c);
    return y - m.g.p.y;
}
}  // namespace

TEST_SUITE("cisterne") {
    TEST_CASE("l'acqua si scrive e si rilegge con la mappa; una mappa senz'acqua non ne parla") {
        const Mappa m = vasca(true), r = Mappa::leggi(m.scrivi());
        CHECK(r.allagabile());
        CHECK(r.acqua_ferma);
        CHECK(r.acqua_bassa == doctest::Approx(-0.42f));
        CHECK(r.scrivi() == m.scrivi());
        CHECK(genera({4, 1, 0}).scrivi().find("\nacqua") == std::string::npos);
        CHECK_THROWS(Mappa::leggi("acqua 0 -1\ncella . f=0 c=1\npartenza 0.5 0.5 0\npianta\n.\nfine\n"));
    }
    TEST_CASE("il comando ferma e riavvia le pompe: l'acqua ci mette mezzo minuto, e senza corrente sale comunque") {
        Mondo m = mondo();
        CHECK(m.livello == doctest::Approx(-0.42f));
        m.tic({});
        REQUIRE(m.davanti() == Uso::pompa);
        Comandi e;
        e.usa = true;
        m.tic(e);
        CHECK_FALSE(m.pompe);
        CHECK(m.g.pompate == 1);
        aspetta(m, 10 * TIC);
        CHECK(m.livello > -0.40f);
        CHECK(m.livello < -0.15f);
        aspetta(m, 20 * TIC);
        CHECK(m.livello == doctest::Approx(-0.06f));
        m.tic(e);
        CHECK(m.aspira());
        aspetta(m, 30 * TIC);
        CHECK(m.livello == doctest::Approx(-0.42f));
        m.corrente = false;
        aspetta(m, 30 * TIC);
        CHECK(m.pompe);
        CHECK(m.livello == doctest::Approx(-0.06f));
    }
    TEST_CASE("nell'acqua si va piano, si sente il guazzo e la testa resta fuori; abbassati si dà meno nell'occhio") {
        Mondo asciutto = mondo(), alto = mondo(true);
        CHECK(strada(alto, 9.5f) < 0.80f * strada(asciutto, 2.5f));
        CHECK(alto.g.guadi > 0);
        CHECK(asciutto.g.guadi == 0);
        Comandi c;
        c.avanti = 1;
        bool guazzo = false;
        for (int k = 0; k < 90; ++k) alto.g.p.y = 3.5f, alto.tic(c), guazzo |= sentito(alto, Suono::guazzo);
        CHECK(guazzo);
        Comandi giu;
        giu.abbassati = true;
        alto.g.p.x = 9.5f;
        for (int k = 0; k < 90; ++k) alto.tic(giu);
        CHECK(alto.g.p.z == doctest::Approx(-0.5f));
        CHECK(alto.g.occhio().z > alto.livello + 0.05f);
        alto.esposizione(1.0f);
        const float sotto = alto.visto();
        alto.g.p.x = 2.5f, alto.g.p.z = 0;
        CHECK(sotto < 0.6f * alto.visto());
    }
    TEST_CASE("un cavo scoperto avvisa, poi fulmina chi sta nell'acqua, da qualunque parte stia; all'asciutto non succede niente") {
        const Oggetto cavo{"cavo", {5.5f, 3.5f, -0.25f}};
        Mondo m = mondo(true, {{Tipo::guardia, {6.5f, 1.5f, -0.25f}, 0}, {Tipo::guardia, {2.5f, 1.5f, 0}, 0}}, {cavo});
        REQUIRE(m.cavi.size() == 1);
        m.g.p = {6.8f, 4.5f, -0.25f};
        int avviso = -1, colpo = -1;
        for (int k = 0; k < 2 * Mondo::GIRO && colpo < 0; ++k) {
            m.guardie[0].p = {6.5f, 1.5f, -0.25f}, m.guardie[1].p = {2.5f, 1.5f, 0};
            m.tic({});
            if (sentito(m, Suono::sfrigola) && avviso < 0) avviso = k;
            if (sentito(m, Suono::scossa)) colpo = k;
        }
        REQUIRE(colpo > 0);
        CHECK(colpo - avviso == Mondo::SCARICA - Mondo::AVVISO);
        CHECK(m.g.salute < 100);
        CHECK(m.g.colpa == Colpa::scossa);
        CHECK(m.guardie[0].vita < m.guardie[0].massima);
        CHECK(m.guardie[1].vita == m.guardie[1].massima);
        // sul bordo, o con l'acqua bassa, o senza corrente: niente
        Mondo salvo = mondo(true, {}, {cavo});
        aspetta(salvo, 2 * Mondo::GIRO);
        CHECK(salvo.g.salute == 100);
        Mondo secca = mondo(false, {}, {cavo}), spenta = mondo(true, {}, {cavo});
        spenta.corrente = false;
        for (Mondo* q : {&secca, &spenta}) {
            q->g.p = {6.8f, 4.5f, -0.25f};
            for (int k = 0; k < 2 * Mondo::GIRO; ++k) { q->tic({}); REQUIRE_FALSE(sentito(*q, Suono::scossa)); }
            CHECK(q->g.salute == 100);
        }
    }
    TEST_CASE("chi cade fulminato conta fra quelli che non hai toccato") {
        Mondo m = mondo(true, {{Tipo::guardia, {6.5f, 3.5f, -0.25f}, 0}}, {{"cavo", {5.5f, 3.5f, -0.25f}}});
        m.guardie[0].vita = 5;
        for (int k = 0; k < 2 * Mondo::GIRO && m.guardie[0].viva(); ++k) m.guardie[0].p = {6.5f, 3.5f, -0.25f}, m.tic({});
        CHECK_FALSE(m.guardie[0].viva());
        CHECK(m.g.fulminati == 1);
        CHECK(m.g.per_causa[static_cast<std::size_t>(Causa::altrui)] == 1);
    }
    TEST_CASE("l'acqua spegne il fuoco e fa galleggiare barche e boe") {
        Mondo m = mondo(true, {}, {{"barca", {9.5f, 3.5f, -0.5f}}, {"boa", {10.5f, 1.5f, -0.5f}}, {"vaso", {6.5f, 1.5f, -0.25f}}});
        m.tic({});
        CHECK(m.cose[0].p.z > -0.2f);
        CHECK(m.cose[1].p.z > -0.2f);
        CHECK(m.cose[2].p.z == doctest::Approx(-0.25f));
        Fuoco f{};
        f.p = {9.5f, 2.5f, -0.5f}, f.vita = f.durata = 400, f.raggio = 0.5f, m.fuochi.push_back(f);
        f.p = {2.5f, 2.5f, 0}, m.fuochi.push_back(f);
        m.tic({});
        REQUIRE(m.fuochi.size() == 1);
        CHECK(m.fuochi[0].p.x == doctest::Approx(2.5f));
        m.pompe = true;
        aspetta(m, 30 * TIC);
        CHECK(m.cose[0].p.z == doctest::Approx(-0.49f).epsilon(0.05));
    }
    TEST_CASE("il Palombaro: l'elmo devia, le bombole no; ferito apre le chiuse; la sua scarica prende solo chi sta nell'acqua") {
        auto danno = [](Parte parte, bool davanti) {
            Mondo m = mondo(true, {{Tipo::palombaro, {9.5f, 3.5f, -0.5f}, 0}});
            m.guardie[0].allertata = true;
            const int prima = m.guardie[0].vita;
            m.colpisci(m.guardie[0], 60, {davanti ? 14.5f : 3.5f, 3.5f, 0}, parte, 2);
            return prima - m.guardie[0].vita;
        };
        CHECK(danno(Parte::testa, true) < danno(Parte::corpo, true));
        CHECK(danno(Parte::corpo, false) > 3 * danno(Parte::corpo, true) / 2);
        Mondo m = mondo(false, {{Tipo::palombaro, {9.5f, 3.5f, -0.5f}, 0}});
        Guardia& a = m.guardie[0];
        a.allertata = true;
        CHECK(m.pompe);
        a.vita = a.massima * 2 / 3 + 1;
        m.colpisci(a, 40, {3.5f, 3.5f, 0}, Parte::corpo, 2);
        aspetta(m, 2);
        CHECK(a.stadio == 1);
        CHECK_FALSE(m.pompe);
        for (const bool dentro : {true, false}) {
            Mondo d = mondo(true, {{Tipo::palombaro, {9.5f, 3.5f, -0.5f}, PI}});
            d.guardie[0].allertata = true, d.guardie[0].fase = Fase::lancia, d.guardie[0].tempo = 0;
            for (int k = 0; k < 70; ++k) d.g.p = {dentro ? 6.5f : 3.4f, 3.5f, dentro ? -0.25f : 0.0f}, d.tic({});
            CHECK((d.g.salute < 100) == dentro);
            if (dentro) CHECK(d.g.colpa == Colpa::palombaro);
            aspetta(d, 6);
            CHECK(d.guardie[0].fase == Fase::ricarica);     // e poi è scoperto
        }
    }
    TEST_CASE("il Palombaro abbattuto vale quanto gli altri comandanti e lascia un capo di vestiario e un reperto") {
        for (const Tipo chi : {Tipo::castellano, Tipo::primario, Tipo::fonditore, Tipo::palombaro}) {
            CAPTURE(nome(chi));
            Mondo m = mondo(true, {{chi, {9.5f, 3.5f, -0.5f}, 0}});
            m.guardie[0].allertata = true;
            for (int k = 0; k < 200 && m.guardie[0].viva(); ++k) m.colpisci(m.guardie[0], 200, {3.5f, 3.5f, 0}, Parte::corpo, 2);
            REQUIRE_FALSE(m.guardie[0].viva());
            CHECK(m.g.esperienza == 500);
            aspetta(m, 2 * TIC);
            for (const Cosa::Tipo che : {Cosa::veste, Cosa::reperto}) CHECK(std::count_if(m.cose.begin(), m.cose.end(), [che](const Cosa& c) { return c.tipo == che; }) == 1);
        }
    }
    TEST_CASE("ogni piano delle Cisterne ha acqua, un comando raggiungibile e le sue sale; le altre non cambiano") {
        std::set<std::string> cose, ruoli;
        for (std::uint32_t s = 1; s <= 12; ++s) {
            Richiesta q{s, 1 + static_cast<int>(s % 3), 3};
            if (s % 4 == 0) q.carattere = Indole::comando, q.capo = comandante(Quartiere::cisterne).nome;
            const Mappa m = genera(q);
            CAPTURE(s);
            CHECK(m.palette == "cisterne");
            CHECK(m.allagabile());
            CHECK(collauda(m, q.grandezza).difetti.empty());
            int bagnate = 0;
            for (int y = 0; y < m.altezza(); ++y) for (int x = 0; x < m.larghezza(); ++x) bagnate += !m.at(x, y).muro && m.at(x, y).f < m.acqua_alta;
            CHECK(bagnate > 8);
            for (const Oggetto& o : m.oggetti) cose.insert(o.tipo);
            for (const Sala& r : m.sale) ruoli.insert(r.nome);
            if (s % 4 == 0) CHECK(std::count_if(m.posti.begin(), m.posti.end(), [](const Posto& p) { return p.tipo == Tipo::palombaro; }) == 1);
        }
        for (const char* n : {"idrovora", "valvola", "bombole", "scafandro", "barca", "cima", "boa", "cavo", "remi"}) CHECK_MESSAGE(cose.contains(n), n);
        CHECK(ruoli.contains("cisterna"));
        CHECK(ruoli.contains("pompe"));
    }
    TEST_CASE("l'editor conosce l'acqua: il comando delle pompe si posa, e ridimensionando le quote restano") {
        Bozza b(vasca(true));
        CHECK(b.comando(0, 2, Uso::pompa, 1));
        CHECK(b.mappa().at(0, 2).uso == Uso::pompa);
        CHECK(b.mappa().at(0, 2).pelle[1] == Sup::pompa);
        REQUIRE(b.ridimensiona(24, 24, 1, 1));
        CHECK(b.mappa().allagabile());
        CHECK(b.mappa().acqua_alta == doctest::Approx(-0.06f));
        CHECK(b.mappa().acqua_ferma);
        CHECK(b.mappa().at(1, 3).uso == Uso::pompa);
    }
    TEST_CASE("due partite uguali restano uguali anche quando l'acqua si muove") {
        const Mappa m = genera({9, 1, 3});
        Mondo a(m, 9), b(m, 9);
        Pilota p(9), q(9);
        for (int k = 0; k < 60 * TIC; ++k) {
            if (k % 900 == 300) a.pompe = !a.pompe, b.pompe = !b.pompe;
            a.tic(p.decidi(a)), b.tic(q.decidi(b));
            if (k % 350 == 0) REQUIRE(a.firma() == b.firma());
        }
    }
    TEST_CASE("la notte tocca tre luoghi su cinque; una cominciata prima delle Cisterne, o dello Scalo, resta com'era") {
        std::array<int, 5> volte{};
        for (std::uint32_t s = 1; s <= 400; ++s) {
            const Spedizione n(s), vecchia(s, 0, 3), prima(s, 0, 4);
            std::set<Quartiere> v;
            for (int d = 0; d < 3; ++d) {
                v.insert(n.distretto(3 * d)), ++volte[static_cast<std::size_t>(n.distretto(3 * d))];
                CHECK(vecchia.distretto(3 * d) != Quartiere::cisterne);
                CHECK(prima.distretto(3 * d) != Quartiere::scalo);
            }
            CHECK(v.size() == 3);
        }
        for (int q : volte) CHECK(q > 180);
        Spedizione s(12, 2, 3);
        std::string t = s.scrivi();
        t.replace(t.find("spedizione 5"), 12, "spedizione 2");
        t.replace(t.find("seme 12 2 3"), 11, "seme 12 2");
        t.replace(t.find("corredo"), 0, "tentativo 0 0 1 65 60 5 9 0 20 10 0 80 13 0 0 0 0 0 0 0 0 0 0 0 0\n");
        const auto r = Spedizione::leggi(t);
        REQUIRE(r.has_value());
        CHECK(r->piani == s.piani);
        CHECK(r->quartieri == 3);
        REQUIRE(r->diario.size() == 1);
        CHECK(r->diario[0].colpa == Colpa::QUANTE);         // il 13 di allora voleva dire nessuno
        const auto riletta = Spedizione::leggi(r->scrivi());
        REQUIRE(riletta.has_value());
        CHECK(riletta->piani == s.piani);
    }
    TEST_CASE("ogni superficie e ogni arredo nuovo ha la sua immagine, da ogni lato") {
        Risorse r;
        r.leggi(std::string(DATI) + "/serie/cisterne.pak"), r.colora(Palette::carica(std::string(DATI) + "/palette/cisterne.pal"));
        for (const char* n : {"piastrella", "piastrella.v1", "calcare", "calcare.v2", "vasca", "fondo", "condotta", "manometri", "pompa.0", "pompa.1"}) CHECK_MESSAGE(r.trova(n), n);
        for (int k = 0; k < 8; ++k) CHECK(r.trova("oblo." + std::to_string(k)));
        for (int k = 0; k < 16; ++k) {
            CHECK(r.trova("acqua." + std::to_string(k)));
            for (const char* n : {"idrovora", "idrovora_b", "valvola", "bombole", "scafandro", "barca", "cima", "boa", "boa_b", "cavo", "cavo_b", "remi"}) CHECK_MESSAGE(r.trova("oggetto." + std::string(n) + "." + std::to_string(k)), n);
        }
    }
}
