// Lo Scalo: i treni che passano da soli, chi li sente e chi no, il segnale che li ferma e li chiama, il Capostazione.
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
// Un binario in mezzo alla sala, da una galleria all'altra; il segnale sta sulla parete di sinistra, l'uscita su quella di destra
Mappa scalo(bool ferma = false, int treni = 5) {
    Mappa m = Mappa::leggi(R"(cella # muro lato=maiolica alto=maiolica
cella . f=0 c=1.6 lato=banchina pav=banchina
cella r f=-0.25 c=1.6 lato=banchina pav=rotaie_x
cella G muro lato=galleria alto=maiolica
cella P muro lato=segnale alto=maiolica uso=segnale
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 1.5 5.5 180
pianta
####################
#..................#
#..................#
GrrrrrrrrrrrrrrrrrrG
#..................#
P..................E
####################
fine
)");
    m.linea_ferma = ferma, m.treni = treni;
    return m;
}
Mondo mondo(bool ferma = false, std::initializer_list<Posto> chi = {}, std::initializer_list<Oggetto> cose = {}) {
    Mappa m = scalo(ferma);
    m.posti.assign(chi), m.oggetti.assign(cose);
    return Mondo(m, 5, static_cast<int>(chi.size()));
}
bool sentito(const Mondo& m, Suono s) { return std::any_of(m.eventi.begin(), m.eventi.end(), [s](const Evento& e) { return e.suono == s; }); }
template <class F> int finche(Mondo& m, int massimo, F&& f) { for (int k = 0; k < massimo; ++k) { m.tic({}); if (f()) return k; } return -1; }
int in_vista(const Mondo& m) { return static_cast<int>(std::count_if(m.linee[0].carri.begin(), m.linee[0].carri.end(), [&](int k) { return m.cose[static_cast<std::size_t>(k)].presente; })); }
}  // namespace

TEST_SUITE("scalo") {
    TEST_CASE("i treni si scrivono e si rileggono con la mappa; una mappa senza binari non ne parla") {
        const Mappa m = scalo(true, 40), r = Mappa::leggi(m.scrivi());
        CHECK(r.linea_ferma);
        CHECK(r.treni == 40);
        CHECK(r.scrivi() == m.scrivi());
        CHECK(genera({4, 1, 0}).scrivi().find("\ntreni") == std::string::npos);
        CHECK(Mondo(genera({4, 1, 0}), 1, 0).linee.empty());
    }
    TEST_CASE("un binario è una linea solo se va da un muro all'altro") {
        Mondo m = mondo();
        REQUIRE(m.linee.size() == 1);
        CHECK(m.linee[0].lungo_x);
        CHECK(m.linee[0].da == doctest::Approx(1));
        CHECK(m.linee[0].a == doctest::Approx(19));
        CHECK(m.linee[0].carri.size() >= 3);
        CHECK(in_vista(m) == 0);
        Mappa corta = scalo();
        corta.at(9, 3).pav = Sup::banchina;
        CHECK(Mondo(corta, 5, 0).linee.empty());
    }
    TEST_CASE("prima suona la campana per tre secondi, poi il treno attraversa la sala e se ne va; il prossimo torna indietro") {
        Mondo m = mondo();
        const int avviso = finche(m, 60 * TIC, [&] { return sentito(m, Suono::campana); });
        REQUIRE(avviso >= 0);
        const int parte = finche(m, 10 * TIC, [&] { return m.linee[0].stato == Mondo::Linea::corre; });
        CHECK(std::abs(parte + 1 - Mondo::PREAVVISO) <= 2);
        const int verso = m.linee[0].verso;
        bool intero = false;
        REQUIRE(finche(m, 30 * TIC, [&] { intero |= in_vista(m) == static_cast<int>(m.linee[0].carri.size()); return m.linee[0].stato == Mondo::Linea::attesa; }) > 0);
        CHECK(intero);
        CHECK(in_vista(m) == 0);
        CHECK(m.linee[0].verso == -verso);
        CHECK(m.g.salute == 100);
        CHECK(finche(m, 9 * TIC, [&] { return m.linee[0].stato == Mondo::Linea::avviso; }) > 0);
    }
    TEST_CASE("il treno prende chi resta sui binari, una volta per passaggio; sulla banchina non succede niente") {
        for (const bool sotto : {true, false}) {
            Mondo m = mondo();
            finche(m, 60 * TIC, [&] { m.g.p = {9.5f, sotto ? 3.5f : 4.5f, sotto ? -0.25f : 0.0f}, m.g.vx = m.g.vy = 0; return m.linee[0].stato == Mondo::Linea::corre; });
            finche(m, 30 * TIC, [&] { if (m.g.salute == 100) m.g.p = {9.5f, sotto ? 3.5f : 4.5f, sotto ? -0.25f : 0.0f}; return m.linee[0].stato == Mondo::Linea::attesa; });
            CHECK((m.g.salute < 100) == sotto);
            CHECK(m.g.sfiorato == (sotto ? 1 : 0));
            CHECK(m.g.salute > 0);
            if (sotto) CHECK(m.g.colpa == Colpa::treno);
        }
    }
    TEST_CASE("alla campana una guardia si toglie; un mutante resta, e conta fra quelli che non hai toccato") {
        Mondo m = mondo(false, {{Tipo::guardia, {6.5f, 3.5f, -0.25f}, 0}, {Tipo::mutante, {12.5f, 3.5f, -0.25f}, 0}});
        m.g.p = {1.5f, 1.5f, 0};
        finche(m, 60 * TIC, [&] { m.guardie[1].p = {12.5f, 3.5f, -0.25f}; if (m.linee[0].stato == Mondo::Linea::attesa) m.guardie[0].p = {6.5f, 3.5f, -0.25f}; return m.linee[0].stato == Mondo::Linea::corre; });
        finche(m, 30 * TIC, [&] { return m.linee[0].stato == Mondo::Linea::attesa; });
        CHECK(m.guardie[0].viva());
        CHECK(std::abs(m.guardie[0].p.y - 3.5f) > 0.5f);
        CHECK_FALSE(m.guardie[1].viva());
        CHECK(m.g.travolti == 1);
        CHECK(m.g.per_causa[static_cast<std::size_t>(Causa::altrui)] == 1);
    }
    TEST_CASE("il segnale chiude la linea e, riaprendola, chiama il treno subito") {
        Mondo m = mondo();
        m.tic({});
        REQUIRE(m.davanti() == Uso::segnale);
        Comandi e;
        e.usa = true;
        m.tic(e);
        CHECK_FALSE(m.via_libera);
        CHECK(finche(m, 60 * TIC, [&] { return m.linee[0].stato != Mondo::Linea::attesa; }) == -1);
        m.tic(e);
        CHECK(m.via_libera);
        CHECK(m.g.segnalati == 2);
        const int via = finche(m, 60 * TIC, [&] { return m.linee[0].stato == Mondo::Linea::avviso; });
        CHECK(via >= 0);
        CHECK(via < 2 * TIC);
        CHECK(mondo(true).via_libera == false);
    }
    TEST_CASE("il treno in corsa toglie la vista e copre i rumori") {
        Mondo m = mondo();
        const Punto qui{9.5f, 1.5f, 0.5f}, la{9.5f, 5.5f, 0.5f};
        CHECK_FALSE(m.in_mezzo(qui, la));
        CHECK(m.fragore(qui) == 0);
        bool coperto = false;
        float forte = 0;
        finche(m, 60 * TIC, [&] { return m.linee[0].stato == Mondo::Linea::corre; });
        finche(m, 30 * TIC, [&] { coperto |= m.in_mezzo(qui, la), forte = std::max(forte, m.fragore(qui)); return m.linee[0].stato == Mondo::Linea::attesa; });
        CHECK(coperto);
        CHECK(forte == doctest::Approx(1));
        CHECK_FALSE(m.in_mezzo(qui, la));
    }
    TEST_CASE("chi insegue aspetta sul marciapiede che il treno sia passato") {
        Mondo m = mondo(false, {{Tipo::guardia, {9.5f, 1.5f, 0}, PI / 2}, {Tipo::ss, {11.5f, 1.5f, 0}, PI / 2}});
        m.g.p = {9.5f, 5.5f, 0};
        for (Guardia& a : m.guardie) a.allertata = true;
        for (int k = 0; k < 40 * TIC; ++k) m.g.salute = 100, m.tic({});
        CHECK(std::all_of(m.guardie.begin(), m.guardie.end(), [](const Guardia& a) { return a.viva(); }));
    }
    TEST_CASE("il Capostazione fischia e il treno arriva; se ci finisce sotto resta scoperto") {
        Mondo m = mondo(false, {{Tipo::capostazione, {9.5f, 1.5f, 0}, PI / 2}});
        Guardia& a = m.guardie[0];
        a.allertata = true, a.fase = Fase::agguato, a.tempo = 0;
        m.linee[0].tempo = 9999;
        CHECK(finche(m, 20, [&] { return m.linee[0].stato == Mondo::Linea::avviso; }) > 0);
        const int prima = a.vita;
        finche(m, 20 * TIC, [&] { m.g.salute = 100; if (!m.g.capo_travolto) a.p = {9.5f, 3.5f, -0.25f}; return m.g.capo_travolto > 0; });
        CHECK(m.g.capo_travolto == 1);
        CHECK(a.vita < prima);
        CHECK(a.viva());
        CHECK(a.fase == Fase::ricarica);
        CHECK(std::abs(a.p.y - 3.5f) > 0.6f);
        // ferito, ridà via libera
        m.via_libera = false, a.vita = a.massima * 2 / 3 + 1;
        m.colpisci(a, 40, {3.5f, 3.5f, 0}, Parte::corpo, 2);
        m.tic({}), m.tic({});
        CHECK(a.stadio == 1);
        CHECK(m.via_libera);
    }
    TEST_CASE("la lanterna si rompe dove tocca, e brucia") {
        Mondo m = mondo(true, {{Tipo::capostazione, {9.5f, 1.5f, 0}, PI / 2}});
        m.g.p = {9.5f, 5.5f, 0};
        Guardia& a = m.guardie[0];
        a.allertata = true, a.fase = Fase::lancia, a.tempo = 0;
        bool vetro = false, volata = false;
        finche(m, 3 * TIC, [&] { vetro |= sentito(m, Suono::vetro), volata |= std::any_of(m.bombe.begin(), m.bombe.end(), [](const Bomba& b) { return b.lanterna; }); return vetro; });
        CHECK(volata);
        CHECK(vetro);
        CHECK(m.fuochi.size() >= 2);
        CHECK(m.nubi.empty());
        finche(m, 2 * TIC, [&] { m.g.p = m.fuochi.empty() ? m.g.p : m.fuochi[0].p; return m.g.salute < 100; });
        CHECK(m.g.salute < 100);
    }
    TEST_CASE("abbattuto, vale quanto gli altri comandanti") {
        Mondo m = mondo(true, {{Tipo::capostazione, {9.5f, 1.5f, 0}, 0}});
        m.guardie[0].allertata = true;
        for (int k = 0; k < 200 && m.guardie[0].viva(); ++k) m.colpisci(m.guardie[0], 200, {3.5f, 1.5f, 0}, Parte::corpo, 2);
        REQUIRE_FALSE(m.guardie[0].viva());
        CHECK(m.g.esperienza == 500);
        for (int k = 0; k < 2 * TIC; ++k) m.tic({});
        for (const Cosa::Tipo che : {Cosa::veste, Cosa::reperto}) CHECK(std::count_if(m.cose.begin(), m.cose.end(), [che](const Cosa& c) { return c.tipo == che; }) == 1);
    }
    TEST_CASE("ogni piano dello Scalo ha i suoi treni, un segnale raggiungibile e le sue sale") {
        std::set<std::string> cose, ruoli;
        for (std::uint32_t s = 1; s <= 12; ++s) {
            Richiesta q{s, 1 + static_cast<int>(s % 3), 4};
            if (s % 4 == 0) q.carattere = Indole::comando, q.capo = comandante(Quartiere::scalo).nome;
            const Mappa m = genera(q);
            CAPTURE(s);
            CHECK(m.palette == "scalo");
            CHECK(collauda(m, q.grandezza).difetti.empty());
            CHECK_FALSE(Mondo(m, s, 0).linee.empty());
            for (const Oggetto& o : m.oggetti) cose.insert(o.tipo);
            for (const Sala& r : m.sale) ruoli.insert(r.nome);
            if (s % 4 == 0) CHECK(std::count_if(m.posti.begin(), m.posti.end(), [](const Posto& p) { return p.tipo == Tipo::capostazione; }) == 1);
        }
        for (const char* n : {"panca", "carrello", "valigie", "semaforo", "campana", "respingente", "gru_idrica", "lampione"}) CHECK_MESSAGE(cose.contains(n), n);
        CHECK(ruoli.contains("stazione"));
        CHECK(ruoli.contains("rimessa"));
    }
    TEST_CASE("l'editor conosce i binari: il segnale si posa, e ridimensionando treni e linea restano") {
        Bozza b(scalo(true, 40));
        CHECK(b.comando(0, 2, Uso::segnale, 1));
        CHECK(b.mappa().at(0, 2).pelle[1] == Sup::segnale);
        REQUIRE(b.ridimensiona(24, 24, 1, 1));
        CHECK(b.mappa().linea_ferma);
        CHECK(b.mappa().treni == 40);
        CHECK(b.mappa().at(1, 3).uso == Uso::segnale);
    }
    TEST_CASE("due partite uguali restano uguali anche coi treni") {
        const Mappa m = genera({9, 1, 4});
        Mondo a(m, 9), b(m, 9);
        Pilota p(9), q(9);
        for (int k = 0; k < 60 * TIC; ++k) {
            a.tic(p.decidi(a)), b.tic(q.decidi(b));
            if (k % 350 == 0) REQUIRE(a.firma() == b.firma());
        }
    }
    TEST_CASE("ogni superficie e ogni arredo nuovo ha la sua immagine, da ogni lato") {
        Risorse r;
        r.leggi(std::string(DATI) + "/serie/scalo.pak"), r.colora(Palette::carica(std::string(DATI) + "/palette/scalo.pal"));
        for (const char* n : {"fuliggine", "fuliggine.v2", "maiolica", "maiolica.v1", "banchina", "rotaie_x", "rotaie_y", "galleria", "segnale.0", "segnale.1", "tabellone.8"}) CHECK_MESSAGE(r.trova(n), n);
        for (int k = 0; k < 8; ++k) {
            CHECK(r.trova("orologio." + std::to_string(k)));
            CHECK(r.trova("tabellone." + std::to_string(k)));
        }
        for (int k = 0; k < 16; ++k)
            for (const char* n : {"panca", "valigie", "carrello", "respingente", "gru_idrica", "lampione", "semaforo", "semaforo_b", "semaforo_c", "campana", "locomotiva", "locomotiva_b", "vagone", "pianale", "lanterna"}) CHECK_MESSAGE(r.trova("oggetto." + std::string(n) + "." + std::to_string(k)), n);
    }
}
