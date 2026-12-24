// L'arsenale: quattro armi che non sparano una palla sola, il fuoco che resta, i dardi che si riprendono, la mano che si fa.
#include <algorithm>
#include <cmath>

#include "doctest/doctest.h"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
const char* SALA = R"(cella # muro lato=pietra alto=pietra_alta
cella W muro lato=legno
cella . f=0 c=1.6
cella _ f=0 c=1.6 bagnato
cella p f=0 c=1 lato=porta alto=pietra porta=x
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 2.5 5.5 0
pianta
########################
#..............#.......#
#..............#.......#
#..............#.......#
#..............W.......#
#..............p.......E
#..............#.......#
#..............#.......#
#..............#.......#
########################
fine
)";
constexpr std::array NUOVE{Modello::doppietta, Modello::balestra, Modello::segnalatore, Modello::lanciafiamme};
Mondo sala(std::initializer_list<Posto> chi, std::initializer_list<Oggetto> cose = {}, std::uint32_t seme = 5) {
    Mappa m = Mappa::leggi(SALA);
    m.oggetti.insert(m.oggetti.end(), cose);
    m.posti.assign(chi);
    return Mondo(m, seme, static_cast<int>(chi.size()));
}
Arma ferro(Modello k) { Arma a{k, Rarita::comune, {}, {}, 0}; a.colpi = scheda(a).caricatore; return a; }
void in_mano(Mondo& m, Modello k) { m.g.armi[1] = ferro(k), m.g.mano = m.g.prossima = 1, m.g.scorta = Corredo::SCORTA_BASE, m.g.cambio = 0; }
void guarda(Mondo& m, const Punto& q) {
    const Punto o = m.g.occhio();
    m.g.ang = std::atan2(q.y - o.y, q.x - o.x), m.g.alzo = (q.z - o.z) / std::max(0.1f, std::hypot(q.x - o.x, q.y - o.y));
}
void spara(Mondo& m) { Comandi c; c.spara = true, m.tic(c), m.tic({}); }
void aspetta(Mondo& m, int tic) { for (int k = 0; k < tic; ++k) m.tic({}); }
int a_terra(const Mondo& m, const std::string& che) { return static_cast<int>(std::count_if(m.cose.begin(), m.cose.end(), [&](const Cosa& c) { return c.presente && c.nome == che; })); }
bool suonato(Mondo& m, Suono s, int tic) { for (int k = 0; k < tic; ++k) { m.tic({}); for (const Evento& e : m.eventi) if (e.suono == s) return true; } return false; }
}  // namespace

TEST_SUITE("arsenale") {
    TEST_CASE("ogni arma nuova ha tutto ciò che hanno le altre") {
        std::vector<std::string> visti;
        for (int k = 1; k <= MODELLI; ++k) {
            const auto m = static_cast<Modello>(k);
            const Scheda s = scheda(ferro(m));
            CHECK(s.danno > 0);
            CHECK(s.caricatore > 0);
            CHECK(std::string(nome(m)).size() > 3);
            CHECK(std::find(visti.begin(), visti.end(), immagine(m)) == visti.end());
            visti.emplace_back(immagine(m));
            Caso c(3);
            const Arma u = forgia(m, Rarita::unico, c);
            CHECK(std::string(storia(u)).size() > 8);
            for (Modulo q : u.moduli) CHECK(adatto(m, q));
            for (Tratto t : u.tratti) CHECK(adatto(m, t));
            int pezzi = 0;
            for (int q = 1; q < static_cast<int>(Modulo::QUANTI); ++q) pezzi += adatto(m, static_cast<Modulo>(q));
            CHECK(pezzi >= 3);
            for (int r = 0; r < 200; ++r) { const Arma a = forgia(m, Rarita::cimelio, c); CHECK((adatto(m, a.moduli[0]) && adatto(m, a.moduli[1]) && adatto(m, a.tratti[0]))); }
        }
    }
    TEST_CASE("la doppietta: da vicino stende, da lontano solletica") {
        auto danno = [](float x) {
            int v = 0;
            for (std::uint32_t s = 0; s < 12; ++s) {
                Mondo m = sala({{Tipo::ss, {x, 5.5f, 0}, 0}}, {}, 5 + s);
                m.guardie[0].vita = 5000, m.guardie[0].allertata = true, in_mano(m, Modello::doppietta);
                guarda(m, {x, 5.5f, 0.6f}), spara(m);
                v += 5000 - m.guardie[0].vita;
                if (x < 4.5f) CHECK(m.guardie[0].fase == Fase::dolore);
                CHECK(m.g.sparati == 1);
                CHECK(m.g.a_segno <= 1);
            }
            return v / 12;
        };
        const int vicino = danno(4.0f), medio = danno(8.0f), lontano = danno(13.5f);
        MESSAGE("doppietta: " << vicino << " a una casella e mezza, " << medio << " a cinque, " << lontano << " a undici");
        CHECK(vicino > 90);
        CHECK(medio < vicino * 3 / 4);
        CHECK(lontano < 15);
    }
    TEST_CASE("la doppietta spalanca una porta e stende chi le sta dietro") {
        Mondo m = sala({{Tipo::guardia, {16.4f, 5.5f, 0}, 0}});
        m.g.p = {14.0f, 5.5f, 0}, in_mano(m, Modello::doppietta), guarda(m, {15.5f, 5.5f, 0.5f});
        spara(m);
        CHECK(m.porte[0].stato == Porta::aperta);
        CHECK(m.g.sfondate == 1);
        CHECK((m.guardie[0].fase == Fase::dolore || !m.guardie[0].viva()));
    }
    TEST_CASE("il dardo cala, non fa rumore, uccide chi non se l'aspetta e si riprende") {
        Mondo m = sala({{Tipo::ss, {11.5f, 5.5f, 0}, 0}, {Tipo::guardia, {12.5f, 1.5f, 0}, 0}});
        in_mano(m, Modello::balestra);
        const float d = 9.0f;
        guarda(m, {11.5f, 5.5f, 0.62f + 1.2f * d * d / 900.0f});
        spara(m);
        CHECK(m.voli.size() == 1);
        CHECK(m.guardie[0].viva());                         // ci mette il suo tempo
        for (int k = 0; k < 60 && m.guardie[0].viva(); ++k) m.tic({});
        CHECK(!m.guardie[0].viva());
        CHECK(m.g.silenziose == 1);
        CHECK(!m.guardie[1].allertata);
        CHECK(m.g.per_causa[static_cast<std::size_t>(Causa::balestra)] == 1);
        // su trenta dardi nel legno, tutti si riprendono; nella pietra qualcuno si spezza
        int legno = 0, pietra = 0;
        for (std::uint32_t s = 0; s < 30; ++s)
            for (const bool nel_legno : {true, false}) {
                Mondo q = sala({}, {}, 100 + s);
                in_mano(q, Modello::balestra), q.g.riserva(Calibro::dardi) = 0;
                q.g.p = {12.5f, nel_legno ? 4.5f : 7.5f, 0}, guarda(q, {15.0f, nel_legno ? 4.5f : 7.5f, 0.7f});
                spara(q), aspetta(q, 30);
                (nel_legno ? legno : pietra) += a_terra(q, "dardo");
                if (!nel_legno || s) continue;
                q.g.p = {14.4f, 4.5f, 0}, aspetta(q, 2);
                CHECK(q.g.riserva(Calibro::dardi) == 1);
                CHECK(q.g.ripresi == 1);
            }
        CHECK(legno == 30);
        CHECK(pietra > 12);
        CHECK(pietra < 27);
    }
    TEST_CASE("il razzo acceca chi guarda, resta acceso e incendia") {
        Mondo m = sala({{Tipo::ss, {12.5f, 4.0f, 0}, PI}, {Tipo::ss, {12.5f, 7.0f, 0}, 0}});
        in_mano(m, Modello::segnalatore), m.invulnerabile = true;
        guarda(m, {14.9f, 5.5f, 0.6f}), spara(m);
        m.guardie[0].ang = std::atan2(1.5f, 2.4f), m.guardie[1].ang = PI;       // uno guarda dove cade, l'altro dà le spalle
        for (int k = 0; k < 100 && (m.voli.empty() || !m.voli[0].fermo); ++k) m.tic({});
        REQUIRE(!m.voli.empty());
        CHECK(m.voli[0].fermo);
        CHECK(m.guardie[0].abbagliato > TIC);
        CHECK(m.guardie[1].abbagliato == 0);
        CHECK(m.g.abbagliati == 1);
        aspetta(m, 5 * TIC);
        CHECK(!m.voli.empty());
        aspetta(m, 8 * TIC);
        CHECK(m.voli.empty());

        Mondo q = sala({{Tipo::guardia, {8.5f, 5.5f, 0}, 0}});
        in_mano(q, Modello::segnalatore), guarda(q, {8.5f, 5.5f, 0.65f}), spara(q);
        aspetta(q, 40);
        CHECK(q.g.accesi == 1);
        aspetta(q, 3 * TIC);
        CHECK(!q.guardie[0].viva());
        CHECK(q.g.per_causa[static_cast<std::size_t>(Causa::segnalatore)] == 1);
    }
    TEST_CASE("chi non vede non spara, e gli si può arrivare addosso") {
        auto colpi = [](int cieco) {
            Mondo m = sala({{Tipo::ss, {9.5f, 5.5f, 0}, PI}});
            m.guardie[0].allertata = true, m.guardie[0].abbagliato = cieco, m.invulnerabile = true;
            m.guardie[0].fase = Fase::dolore, m.guardie[0].attesa = 20;
            const int prima = m.guardie[0].colpi;
            aspetta(m, 2 * TIC);
            return prima - m.guardie[0].colpi;
        };
        CHECK(colpi(0) > 0);
        CHECK(colpi(3 * TIC) == 0);
    }
    TEST_CASE("il lanciafiamme arriva a quattro caselle, incendia chi tocca, e chi brucia corre") {
        for (const float x : {5.0f, 9.0f}) {
            Mondo m = sala({{Tipo::ss, {x, 5.5f, 0}, PI}});
            m.invulnerabile = true, in_mano(m, Modello::lanciafiamme), guarda(m, {x, 5.5f, 0.55f});
            m.guardie[0].vita = 400;
            Comandi c;
            c.spara = true;
            for (int k = 0; k < 40; ++k) m.tic(c);
            if (x > 8) { CHECK(m.guardie[0].brucia == 0); CHECK(m.guardie[0].vita == 400); continue; }
            CHECK(m.guardie[0].brucia > 0);
            CHECK(m.g.accesi == 1);
            CHECK(!m.fuochi.empty());
            const Punto prima = m.guardie[0].p;
            float lontano = 0;
            const int vita = m.guardie[0].vita, colpi = m.guardie[0].colpi;
            for (int k = 0; k < 2 * TIC; ++k) m.tic({}), lontano = std::max(lontano, std::hypot(m.guardie[0].p.x - prima.x, m.guardie[0].p.y - prima.y));
            CHECK(lontano > 1.0f);
            CHECK(m.guardie[0].vita < vita - 20);
            CHECK(m.guardie[0].colpi == colpi);
            aspetta(m, 9 * TIC);
            CHECK(m.fuochi.empty());
            CHECK(m.guardie[0].brucia == 0);
        }
    }
    TEST_CASE("nel fuoco ci si scotta, chi ragiona ci gira intorno, il legno brucia") {
        Mondo m = sala({{Tipo::guardia, {10.5f, 5.5f, 0}, PI}}, {{"tavolo", {5.5f, 2.5f, 0}}});
        m.fuochi.push_back({{2.5f, 5.5f, 0}, 0.42f, 60, 60, Causa::lanciafiamme, 0});
        const int salute = m.g.salute;
        aspetta(m, 30);
        CHECK(m.g.salute < salute);
        // una fila di fiamme attraverso la sala: nessuno la passa finché arde
        Mondo q = sala({{Tipo::guardia, {12.5f, 5.5f, 0}, PI}});
        q.invulnerabile = true;
        for (int k = 0; k < 10; ++k) q.fuochi.push_back({{8.5f, 1.2f + 0.8f * static_cast<float>(k), 0}, 0.42f, 900, 900, Causa::lanciafiamme, 0});
        q.guardie[0].allertata = true, q.guardie[0].ultimo = q.g.p;
        for (int k = 0; k < 800; ++k) { q.tic({}); CHECK(q.guardie[0].p.x > 8.5f); CHECK(q.guardie[0].brucia == 0); }
        const auto tavolo = [](const Mondo& w) { return std::find_if(w.cose.begin(), w.cose.end(), [](const Cosa& c) { return c.nome == "tavolo"; }); };
        REQUIRE(tavolo(m) != m.cose.end());
        m.g.p = {12.5f, 7.5f, 0};
        m.fuochi.push_back({{5.5f, 2.9f, 0}, 0.42f, 4 * TIC, 4 * TIC, Causa::lanciafiamme, 0});
        for (int k = 0; k < 12 * TIC && tavolo(m)->presente; ++k) m.tic({});
        CHECK(!tavolo(m)->presente);
    }
    TEST_CASE("i colpi speciali arrivano con quelli di tutti, ma solo a chi ha l'arma") {
        Mondo m = sala({}, {{"munizioni", {4.5f, 5.5f, 0}}, {"munizioni", {6.5f, 5.5f, 0}}});
        m.g.scorta = {20, 0, 0, 0, 0, 0};
        m.g.p = {4.5f, 5.5f, 0}, aspetta(m, 2);
        CHECK(m.g.riserva(Calibro::dardi) == 0);
        m.g.armi[2] = ferro(Modello::balestra);
        m.g.p = {6.5f, 5.5f, 0}, aspetta(m, 2);
        CHECK(m.g.riserva(Calibro::dardi) == DA_SCATOLA[static_cast<std::size_t>(Calibro::dardi)]);
        CHECK(m.g.riserva(Calibro::miscela) == 0);
        // la bottega vende i colpi di ciò che si porta, e nessuno riparte a mani vuote
        Corredo c;
        c.armi[2] = ferro(Modello::lanciafiamme), c.monete = 50000;
        rifornisci(c);
        CHECK(c.riserva(Calibro::miscela) >= MINIMI[static_cast<std::size_t>(Calibro::miscela)]);
        auto banco = bottega(c, 9);
        const auto k = std::find_if(banco.begin(), banco.end(), [](const Offerta& o) { return o.tipo == Offerta::speciali; });
        REQUIRE(k != banco.end());
        const int prima = c.riserva(Calibro::miscela);
        CHECK(compra(c, *k));
        CHECK(c.riserva(Calibro::miscela) == prima + DA_BOTTEGA[static_cast<std::size_t>(Calibro::miscela)]);
    }
    TEST_CASE("un'arma speciale si trova con di che usarla, una volta sola") {
        Mondo m = sala({});
        m.g.scorta = {72, 0, 0, 0, 0, 0}, m.g.armi[1] = ferro(Modello::mitra), m.g.armi[2] = {};
        Cosa c;
        c.tipo = Cosa::arma, c.p = {3.3f, 5.5f, 0};
        c.pezzo = ferro(Modello::doppietta), c.nome = "doppietta", c.quanto = PRIMI[static_cast<std::size_t>(Calibro::pallettoni)];
        m.cose.push_back(c);
        Comandi e;
        e.usa = true;
        for (int k = 0; k < 30; ++k) e.usa = k % 4 == 0, m.tic(e);
        REQUIRE(m.g.usa(Calibro::pallettoni));
        CHECK(m.g.riserva(Calibro::pallettoni) == c.quanto);
        m.lascia_arma(2);
        for (int k = 0; k < 60; ++k) e.usa = k % 4 == 0, m.tic(e);
        CHECK(m.g.riserva(Calibro::pallettoni) + (m.g.usa(Calibro::pallettoni) ? m.g.armi[2].colpi : 0) <= c.quanto + 2);
    }
    TEST_CASE("la mano si fa con l'uso, e una notte salvata prima dell'arsenale si legge ancora") {
        CHECK(confidenza(0) == 0);
        CHECK(confidenza(SOGLIE_MANO[0]) == 1);
        CHECK(confidenza(SOGLIE_MANO[3] + 50) == 4);
        Corredo c;
        const Scheda prima = c.mia();
        c.mestiere[static_cast<std::size_t>(Modello::mitra)] = 4;
        const Scheda dopo = c.mia();
        CHECK(dopo.ricarica < prima.ricarica);
        CHECK(dopo.moto < prima.moto);
        CHECK(dopo.danno > prima.danno);
        CHECK(dopo.larga > prima.larga);
        Carriera v;
        v.conti[static_cast<std::size_t>(Conto::balestra)] = 45;
        CHECK(v.mestiere()[static_cast<std::size_t>(Modello::balestra)] == 2);
        CHECK(v.confidenza(Modello::pistola) == 0);
        const auto r = Carriera::leggi(v.scrivi());
        REQUIRE(r);
        CHECK(*r == v);

        Spedizione s(11);
        s.corredo.armi[2] = ferro(Modello::balestra), s.corredo.scorta = {60, 10, 0, 7, 3, 0};
        const auto q = Spedizione::leggi(s.scrivi());
        REQUIRE(q);
        CHECK(q->corredo.scorta == s.corredo.scorta);
        CHECK(q->corredo.armi == s.corredo.armi);
        // la riga di prima finiva con le vesti: si tolgono i quattro numeri nuovi
        std::string testo = Spedizione(11).scrivi();
        for (const char* quale : {"\ncorredo", "\narrivo"}) {
            const auto fine = testo.find('\n', testo.find(quale) + 1);
            auto da = fine;
            for (int k = 0; k < 4; ++k) da = testo.rfind(' ', da - 1);
            testo.erase(da, fine - da);
        }
        const auto vecchia = Spedizione::leggi(testo);
        REQUIRE(vecchia);
        CHECK(vecchia->corredo.scorta == Corredo{}.scorta);
    }
    TEST_CASE("le finiture si guadagnano, e con l'arma di casa si comincia la notte") {
        Carriera v;
        CHECK_FALSE(v.rifinisci(Modello::balestra, 1));
        CHECK_FALSE(v.preferisci(Modello::balestra));
        v.conti[static_cast<std::size_t>(Conto::balestra)] = SOGLIE_MANO[0];
        CHECK(v.rifinisci(Modello::balestra, 1));
        CHECK_FALSE(v.rifinisci(Modello::balestra, 2));
        CHECK_FALSE(v.preferisci(Modello::balestra));
        v.conti[static_cast<std::size_t>(Conto::balestra)] = SOGLIE_MANO[1];
        CHECK(v.preferisci(Modello::balestra));
        const auto letta = Carriera::leggi(v.scrivi());
        REQUIRE(letta);
        CHECK(*letta == v);
        std::string finto = v.scrivi();                     // un file che promette più di quanto si è fatto
        finto.replace(finto.find("finitura balestra 1"), 19, "finitura balestra 4");
        const auto troppo = Carriera::leggi(finto);
        REQUIRE(troppo);
        CHECK(troppo->finiture[static_cast<std::size_t>(Modello::balestra)] == 2);
        CHECK(v.preferisci(Modello::balestra));             // la stessa due volte: nessuna
        CHECK(v.preferita == Modello::niente);

        for (int k = 1; k <= MODELLI; ++k) {
            const auto m = static_cast<Modello>(k);
            CAPTURE(std::string(nome(m)));
            Carriera w;
            w.conti[static_cast<std::size_t>(Conto::pistola) + static_cast<std::size_t>(k - 1)] = 50;
            REQUIRE(w.preferisci(m));
            Corredo c;
            w.arma_la_notte(c);
            CHECK(c.arma().modello == m);
            CHECK(c.arma().colpi == scheda(c.arma()).caricatore);
            CHECK(c.riserva() > 0);
            CHECK((c.armi[0].c_e() && c.armi[1].c_e()));    // il resto del corredo non si tocca
            CHECK(c.scorta[0] == Corredo{}.scorta[0]);
        }
    }
    TEST_CASE("un grado in più con un'arma si legge sulla pagella, e una mappa disegnata non lo dà") {
        for (const bool mia : {false, true}) {
            Mondo m = sala({});
            m.esito = Esito::vinta, m.g.per_causa[static_cast<std::size_t>(Causa::doppietta)] = SOGLIE_MANO[0];
            Carriera v;
            const Pagella p = v.chiudi(m, 60 * TIC, 1, 0, 0, mia);
            CHECK(std::any_of(p.voci.begin(), p.voci.end(), [](const Pagella::Voce& q) { return q.testo.find(nome_confidenza(1)) != std::string::npos; }) == !mia);
        }
    }
    TEST_CASE("un barile vicino al fuoco salta, un getto contro il muro torna indietro") {
        Mondo m = sala({}, {{"barile", {8.5f, 5.5f, 0}}});
        in_mano(m, Modello::segnalatore), guarda(m, {8.5f, 5.5f, 0.35f}), spara(m);
        CHECK(suonato(m, Suono::scoppio, 80));
        Mondo q = sala({});
        in_mano(q, Modello::lanciafiamme), q.g.p = {14.3f, 7.5f, 0}, guarda(q, {15.0f, 7.5f, 0.7f});
        Comandi c;
        c.spara = true;
        const int salute = q.g.salute;
        for (int k = 0; k < 60; ++k) q.tic(c);
        CHECK(q.g.salute < salute - 6);
    }
    TEST_CASE("il pilota vince con ognuna, e la stessa partita resta la stessa") {
        for (const Modello k : NUOVE) {
            int vinte = 0, con_quella = 0;
            for (std::uint32_t s = 0; s < 4; ++s) {
                Richiesta o;
                o.seme = 700 + s, o.grandezza = 1;
                const Mappa p = genera(o);
                auto gioca = [&] {
                    Corredo c;
                    c.armi[2] = ferro(k), c.scorta = Corredo::SCORTA_BASE;
                    Mondo m(p, s, 7, c);
                    Pilota pilota(s, 0.045f, 20, k == Modello::balestra ? Stile::ombra : k == Modello::lanciafiamme ? Stile::assalto : Stile::misto);
                    for (int t = 0; t < 14 * 60 * TIC && m.esito == Esito::in_corso; ++t) m.tic(pilota.decidi(m));
                    return m;
                };
                const Mondo m = gioca();
                vinte += m.esito == Esito::vinta, con_quella += m.g.per_causa[static_cast<std::size_t>(causa_di(k))];
                if (s == 0) CHECK(gioca().firma() == m.firma());
            }
            MESSAGE(std::string(nome(k)) << ": " << vinte << " su 4, " << con_quella << " abbattuti");
            CHECK(vinte >= 2);
            if (k != Modello::segnalatore) CHECK(con_quella > 0);
        }
    }
}
