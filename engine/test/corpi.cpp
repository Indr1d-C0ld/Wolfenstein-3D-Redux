// La fisica dentro il gioco: ciò che si spinge, si rovescia, si stacca e si abbatte, e chi ci finisce sotto.
#include <algorithm>
#include <cmath>

#include "doctest/doctest.h"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/regole.hpp"

using namespace officina;

namespace {
Mappa salone(std::initializer_list<Oggetto> cose, std::initializer_list<Posto> chi = {}) {
    Mappa m = Mappa::leggi(R"(
cella # muro lato=pietra alto=pietra
cella . f=0 c=2.2 lato=pietra pav=pavimento
cella T f=0 c=2.2 lato=cemento pav=pavimento tondo
luce 6.5 4.5 1.9 1.0 0.8 0.5 16 elettrica
partenza 2.5 4.5 0
pianta
################
#..............#
#..............#
#..............#
#..............#
#..............#
#........T.T...#
#..............#
################
fine
)");
    m.oggetti.assign(cose), m.posti.assign(chi);
    return m;
}
int trova(const Mondo& m, const std::string& n) { for (std::size_t i = 0; i < m.cose.size(); ++i) if (m.cose[i].presente && m.cose[i].nome == n) return static_cast<int>(i); return -1; }
const Cosa& la(const Mondo& m, const std::string& n) { const int k = trova(m, n); REQUIRE(k >= 0); return m.cose[static_cast<std::size_t>(k)]; }
void aspetta(Mondo& m, int tic, const Comandi& c = {}) { for (int k = 0; k < tic; ++k) m.tic(c); }
void botto(Mondo& m, Punto p) { Bomba b; b.p = p, b.miccia = 1; m.bombe.push_back(b); aspetta(m, 4); }
struct Prova_regole { Regole prima = in_vigore(); ~Prova_regole() { in_vigore(prima); } };
}  // namespace

TEST_SUITE("corpi") {
    TEST_CASE("chi cammina contro una cassetta se la porta avanti, contro una stufa si ferma") {
        for (const char* che : {"cassetta", "stufa"}) {
            Mondo m(salone({{che, {3.6f, 4.5f, 0}}}), 7);
            Comandi c;
            c.avanti = 1;
            aspetta(m, 2 * TIC, c);
            CAPTURE(che);
            const float x = la(m, che).p.x;
            if (std::string(che) == "stufa") { CHECK(x == doctest::Approx(3.6f)); CHECK(m.g.p.x < 3.4f); CHECK(m.g.smossi == 0); }
            else { CHECK(x > 4.2f); CHECK(m.g.smossi >= 1); CHECK(m.g.p.x < x); }
        }
    }
    TEST_CASE("un tavolo si rovescia, e con lo stesso gesto torna in piedi") {
        Mondo m(salone({{"tavolo", {3.35f, 4.5f, 0}}}), 7);
        Comandi c;
        c.usa = true;
        m.tic(c), aspetta(m, 2 * TIC);
        REQUIRE(trova(m, "ribaltato") >= 0);
        const Cosa giu = la(m, "ribaltato");
        CHECK(m.corpo_di(giu)->a.z.z < 0.6f);
        m.g.ang = std::atan2(giu.p.y - m.g.p.y, giu.p.x - m.g.p.x), m.g.p.x = giu.p.x - 0.8f, m.g.p.y = giu.p.y, m.g.ang = 0;
        aspetta(m, 5);
        CHECK(m.maneggio(la(m, "ribaltato")) == Mondo::Maneggio::raddrizza);
        m.tic(c), aspetta(m, 3 * TIC);
        REQUIRE(trova(m, "tavolo") >= 0);
        CHECK(m.corpo_di(la(m, "tavolo"))->a.z.z > 0.95f);
        CHECK(m.g.rialzati == 1);
    }
    TEST_CASE("una pila di cassette sta su da sola, e senza quella sotto viene giù") {
        Mondo m(salone({{"cassetta", {5.5f, 4.5f, 0}}, {"cassetta", {5.52f, 4.49f, 0.36f}}, {"cassetta", {5.49f, 4.51f, 0.72f}}}), 7);
        CHECK(m.catasta() == 3);
        m.fisica.sveglia(m.cose[0].corpo);
        aspetta(m, 5 * TIC);
        CHECK(m.catasta() == 3);
        CHECK(std::all_of(m.fisica.corpi.begin(), m.fisica.corpi.end(), [](const Corpo& b) { return b.dorme; }));
        m.cose[0].presente = false;
        aspetta(m, 3 * TIC);
        CHECK(m.catasta() == 2);
        CHECK(m.cose[1].p.z < 0.05f);
    }
    TEST_CASE("una pila che va in pezzi non lascia monconi per aria") {
        Mondo m(salone({{"cassetta", {6.5f, 4.5f, 0}}, {"cassetta", {6.5f, 4.5f, 0.36f}}, {"cassetta", {6.5f, 4.5f, 0.72f}}}), 7);
        m.g.p = {1.5f, 1.5f, 0}, m.invulnerabile = true;
        botto(m, {6.1f, 4.5f, 0.3f}), aspetta(m, 3 * TIC);
        CHECK(m.rotti >= 2);
        for (const Cosa& c : m.cose) if (!c.presente && c.resti) CHECK(c.p.z < 0.13f);
    }
    TEST_CASE("uno scoppio fa volare ciò che ha intorno; le regole lo possono spegnere") {
        const Prova_regole torna;
        for (const int quanto : {100, 0}) {
            Regole r = in_vigore();
            r.fisica[Regole::spinte] = quanto, in_vigore(r);
            Mondo m(salone({{"rocchio", {6.5f, 4.5f, 0}}}), 7);
            botto(m, {5.4f, 4.5f, 0.1f}), aspetta(m, 3 * TIC);
            CAPTURE(quanto);
            const float x = la(m, "rocchio").p.x;
            if (quanto) CHECK(x > 6.7f); else CHECK(x == doctest::Approx(6.5f).epsilon(0.01));
        }
    }
    TEST_CASE("un lampadario staccato cade su chi ci sta sotto") {
        Mondo m(salone({{"lampadario", {8.5f, 3.5f, 0.55f}}}, {{Tipo::guardia, {8.5f, 3.5f, 0}, 0.0f}}), 7, 1);
        const int prima = m.guardie[0].vita;
        m.invulnerabile = true, m.g.p = {4.5f, 3.5f, 0};
        const Corpo& b = *m.corpo_di(m.cose[0]);
        const Punto o = m.g.occhio(), d = b.centro() - o;
        m.g.ang = std::atan2(d.y, d.x), m.g.alzo = d.z / std::hypot(d.x, d.y);
        Comandi c;
        c.spara = true;
        m.guardie[0].dorme = true;
        for (int k = 0; k < 6 * TIC && m.cose[0].presente; ++k) m.guardie[0].p = {8.5f, 3.5f, 0}, m.g.alzo = d.z / std::hypot(d.x, d.y), m.tic(c);
        CHECK_FALSE(m.cose[0].presente);
        CHECK(m.g.lampadari == 1);
        CHECK(m.guardie[0].vita < prima);
    }
    TEST_CASE("una colonna abbattuta cade dall'altra parte, e può tirarne giù una seconda") {
        int insieme = 0;
        for (const std::uint32_t seme : {1u, 2u, 3u, 4u, 5u, 6u}) {
            Mondo m(salone({}), seme);
            m.g.p = {2.5f, 1.5f, 0}, m.invulnerabile = true;
            for (int k = 0; k < 12 && m.g.colonne == 0; ++k) botto(m, {8.75f, 6.5f, 0.6f});
            REQUIRE(m.g.colonne >= 1);
            aspetta(m, 4 * TIC);
            float media = 0;
            int quanti = 0;
            for (const Cosa& c : m.cose) if (c.nome == "rocchio" && c.presente) media += c.p.x, ++quanti;
            CHECK(quanti >= 5);
            if (m.g.colonne == 1) CHECK(media / static_cast<float>(quanti) > 9.5f);
            CHECK(m.g.catena == m.g.colonne - 1);
            insieme += m.g.catena;
        }
        CHECK(insieme >= 1);
    }
    TEST_CASE("un fusto lanciato sul fianco ne prende più d'uno") {
        Mondo m(salone({{"fusto", {5.0f, 2.5f, 0}}}, {{Tipo::guardia, {7.0f, 2.45f, 0}, 0.0f}, {Tipo::guardia, {8.6f, 2.55f, 0}, 0.0f}}), 7, 2);
        m.invulnerabile = true, m.g.p = {2.5f, 7.5f, 0};
        for (Guardia& a : m.guardie) a.dorme = true;
        Corpo& b = m.fisica.corpi[static_cast<std::size_t>(m.cose[0].corpo)];
        b.q = Verso::attorno({1, 0, 0}, 1.5707963f), b.a = assi(b.q), b.p.z = 0.215f;       // coricato di traverso
        b.v = {6.0f, 0, 0}, b.w = {0, 28, 0}, b.mio = true, m.cose[0].fermo = false, m.fisica.sveglia(m.cose[0].corpo);
        aspetta(m, 3 * TIC);
        CHECK(m.g.birilli == 2);
        CHECK(m.g.centrati == 2);
        CHECK(m.g.schiacciati >= 1);
    }
    TEST_CASE("la stessa partita, con tutto ciò che crolla, finisce due volte nello stesso modo") {
        const Mappa mappa = genera({271828, 1, 1});
        std::uint64_t firme[2];
        for (std::uint64_t& f : firme) {
            Mondo m(mappa, 11, 5);
            m.invulnerabile = true;
            Pilota g(5);
            for (int k = 0; k < 60 * TIC; ++k) {
                if (k % 200 == 100) { Bomba b; b.p = {m.g.p.x, m.g.p.y, m.g.p.z + 0.2f}, b.miccia = 1; m.bombe.push_back(b); }
                m.tic(g.decidi(m));
            }
            f = m.firma();
        }
        CHECK(firme[0] == firme[1]);
    }
}
