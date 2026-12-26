// L'ambiente che si rompe: muri che cedono e aprono un varco, casse, porte e colonne; arredi che si rovesciano e si scagliano; la nafta; la luce che si adegua.
#include <algorithm>
#include <cmath>

#include "doctest/doctest.h"
#include "grafica/luci.hpp"
#include "grafica/risorse.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/regole.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
// Due stanze divise da un muro sottile, con una porta in basso; a destra il muro dell'uscita, che non si tocca
Mappa stanze(const char* muro = "mattone", bool porta = true) {
    std::string t = std::string("cella # muro lato=") + muro + " alto=" + muro + R"(
cella . f=0 c=1.4 lato=mattone pav=pavimento
cella T f=0 c=1.4 lato=cemento pav=pavimento tondo
cella C f=1.0 c=1.4 lato=cassa pav=cassa
cella D f=0 c=1.0 lato=rivetti pav=pavimento porta=x uso=porta
cella E muro lato=uscita alto=rivetti uso=uscita
luce 2.5 2.5 1.2 1.0 0.8 0.5 14 elettrica
partenza 2.5 4.5 0
pianta
################
#......#.......#
#......#.......#
#......#..T....#
#......#.......#
#......#...C...#
#......D.......E
################
fine
)";
    if (!porta) t[t.rfind("#......D") + 7] = '#';           // le due stanze restano separate
    return Mappa::leggi(t);
}
Mondo mondo(std::initializer_list<Oggetto> cose = {}, std::initializer_list<Posto> chi = {}, const char* muro = "mattone") {
    Mappa m = stanze(muro);
    m.oggetti.assign(cose), m.posti.assign(chi);
    return Mondo(m, 7, static_cast<int>(chi.size()));
}
void botto(Mondo& m, Punto p) {
    Bomba b;
    b.p = p, b.miccia = 1;
    m.bombe.push_back(b);
    for (int k = 0; k < 4; ++k) m.tic({});
}
void aspetta(Mondo& m, int tic) { for (int k = 0; k < tic; ++k) m.tic({}); }
int trova(const Mondo& m, const std::string& n) { for (std::size_t i = 0; i < m.cose.size(); ++i) if (m.cose[i].nome == n) return static_cast<int>(i); return -1; }
struct Prova_regole { Regole prima = in_vigore(); ~Prova_regole() { in_vigore(prima); } };
}  // namespace

TEST_SUITE("rovine") {
    TEST_CASE("cedono i muri sottili fra due stanze; il perimetro, il ferro e ciò che regge una porta no") {
        const Mondo m = mondo();
        CHECK(m.tenuta(7, 3) > 0);
        CHECK(m.tenuta(0, 3) == 0);
        CHECK(m.tenuta(3, 0) == 0);
        CHECK(m.tenuta(7, 5) == 0);                         // accanto alla porta
        CHECK(m.tenuta(15, 6) == 0);
        CHECK(m.tenuta(10, 3) > 0);
        CHECK(m.tenuta(11, 5) > 0);
        CHECK(m.tenuta(7, 6) > 0);
        CHECK(m.tenuta(3, 3) == 0);
        CHECK(mondo({}, {}, "lamiera").tenuta(7, 3) == 0);
        CHECK(mondo({}, {}, "cassa").tenuta(7, 3) < m.tenuta(7, 3));
    }
    TEST_CASE("due granate aprono un varco: ci si passa, ci si vede, e il pavimento è quello delle stanze") {
        Mondo m = mondo();
        const Punto a{5.5f, 3.5f, 0.6f}, b{9.0f, 2.5f, 0.6f};
        CHECK_FALSE(m.mappa().vede({6.5f, 2.5f, 0.6f}, {8.5f, 2.5f, 0.6f}));
        int quante = 0;
        while (quante < 8 && m.mappa().at(7, 2).muro) botto(m, {6.6f, 2.5f, 0.1f}), ++quante;
        CHECK(quante >= 1);
        CHECK(quante <= 3);
        REQUIRE_FALSE(m.mappa().at(7, 2).muro);
        const Cella& c = m.mappa().at(7, 2);
        CHECK(c.f == doctest::Approx(0));
        CHECK(c.breccia == 1);
        CHECK(c.pav == Sup::calcinacci);
        CHECK(m.mappa().vede({6.5f, 2.5f, 0.6f}, {8.5f, 2.5f, 0.6f}));
        CHECK(m.cambiate.size() >= 1);
        CHECK(m.g.brecce >= 1);
        CHECK(m.danni >= 400);
        CHECK(a.x < b.x);
        m.g.p = {5.5f, 2.5f, 0}, m.g.ang = 0, m.g.vx = m.g.vy = 0;
        Comandi k;
        k.avanti = 1, k.corri = true;
        for (int i = 0; i < 3 * TIC; ++i) m.tic(k);
        CHECK(m.g.p.x > 8.3f);
    }
    TEST_CASE("anche i nemici passano dal varco, quando è la sola strada") {
        for (const bool aperto : {false, true}) {
            Mappa a = stanze("mattone", false);
            a.posti = {{Tipo::guardia, {12.5f, 4.5f, 0}, 0.0f}};
            Mondo m(a, 7, 1);
            m.g.p = {1.5f, 5.5f, 0};
            for (int k = 0; aperto && k < 8 && m.mappa().at(7, 2).muro; ++k) m.guardie[0].p = {12.5f, 4.5f, 0}, m.guardie[0].vita = 45, botto(m, {6.4f, 2.5f, 0.1f});
            CHECK(m.mappa().at(7, 2).muro != aperto);
            bool di_qua = false;
            for (int k = 0; k < 40 * TIC && !di_qua; ++k) {
                Comandi c;
                c.spara = k % (4 * TIC) < 3;                // un colpo ogni tanto, per farsi cercare
                m.g.ang = 3.14f, m.g.salute = 100, m.tic(c);
                di_qua = m.guardie[0].viva() && m.guardie[0].p.x < 6.8f;
            }
            CHECK(di_qua == aperto);
        }
    }
    TEST_CASE("prima di cedere il muro avverte: la ferita cresce e lascia uno squarcio") {
        Mondo m = mondo();
        botto(m, {5.7f, 2.5f, 0.1f});
        CHECK(m.mappa().at(7, 2).muro);
        CHECK(m.ferita(7, 2) > 0);
        CHECK(m.ferita(7, 2) < 1);
    }
    TEST_CASE("le regole dicono quanto tiene: a zero non cede niente, a metà basta meno") {
        Prova_regole prima;
        const int intera = mondo().tenuta(7, 3);
        Regole r = in_vigore();
        r.ambiente[Regole::muri] = 50, in_vigore(r);
        CHECK(mondo().tenuta(7, 3) == intera / 2);
        r.ambiente[Regole::muri] = 0, in_vigore(r);
        CHECK(mondo().tenuta(7, 3) == 0);
        Mondo m = mondo();
        for (int k = 0; k < 6; ++k) botto(m, {6.6f, 2.5f, 0.1f});
        CHECK(m.mappa().at(7, 2).muro);
    }
    TEST_CASE("una cassa alta diventa bassa e poi sparisce; una colonna lascia il passo") {
        Mondo m = mondo();
        botto(m, {11.5f, 4.6f, 0.1f});
        CHECK(m.mappa().at(11, 5).f == doctest::Approx(0.5f));
        botto(m, {11.5f, 4.6f, 0.1f});
        CHECK(m.mappa().at(11, 5).f == doctest::Approx(0));
        CHECK(m.g.casse_rotte == 2);
        for (int k = 0; k < 8 && m.mappa().at(10, 3).tondo; ++k) botto(m, {9.8f, 3.5f, 0.1f});
        CHECK_FALSE(m.mappa().at(10, 3).tondo);
        CHECK(m.g.colonne == 1);
    }
    TEST_CASE("una porta divelta non si chiude più, e l'anta resta a terra") {
        Mondo m = mondo();
        for (int k = 0; k < 4 && m.mappa().at(7, 6).porta != Cella::piana; ++k) botto(m, {6.6f, 6.5f, 0.1f});
        REQUIRE(m.mappa().at(7, 6).porta == Cella::piana);
        CHECK(m.g.divelte == 1);
        CHECK(trova(m, "anta") >= 0);
        aspetta(m, 5 * TIC);
        CHECK_FALSE(m.mappa().at(7, 6).chiusa());
        CHECK(m.mappa().vede({6.5f, 6.5f, 0.5f}, {8.5f, 6.5f, 0.5f}));
    }
    TEST_CASE("un vaso si raccoglie, si scaglia e fa male a chi lo prende") {
        Mondo m = mondo({{"vaso", {3.1f, 4.5f, 0}, 0}}, {{Tipo::guardia, {5.6f, 4.5f, 0}, 0}});
        m.g.p = {2.5f, 4.5f, 0}, m.g.ang = 0;
        const int vita = m.guardie[0].vita;
        Comandi k;
        k.trascina = true, m.tic(k);
        REQUIRE(m.g.tiene == trova(m, "vaso"));
        aspetta(m, 20);
        CHECK(m.g.tiene >= 0);
        k = {}, k.spara = true, m.tic(k);
        CHECK(m.g.tiene < 0);
        CHECK(m.g.lanci == 1);
        for (int i = 0; i < 2 * TIC; ++i) m.guardie[0].p = {5.6f, 4.5f, 0}, m.tic({});
        CHECK(m.guardie[0].vita < vita);
        CHECK(m.g.centrati == 1);
        CHECK_FALSE(m.cose[static_cast<std::size_t>(trova(m, "vaso"))].presente);       // un coccio non sopravvive
        CHECK(m.g.per_causa[static_cast<std::size_t>(Causa::pistola)] == 0);
    }
    TEST_CASE("un tavolo si rovescia con E e diventa un riparo; una lampada si spegne a mano") {
        Mondo m = mondo({{"tavolo", {3.2f, 4.5f, 0}, 0}, {"piantana", {2.5f, 2.2f, 0}, 0}});
        m.g.p = {2.45f, 4.5f, 0}, m.g.ang = 0;
        Comandi k;
        k.usa = true, m.tic(k);
        CHECK(trova(m, "ribaltato") >= 0);
        CHECK(m.g.ribaltati == 1);
        aspetta(m, 10);
        m.g.p = {2.5f, 2.95f, 0}, m.g.ang = -3.14159265f / 2;
        m.tic(k);
        CHECK(m.g.spente == 1);
        CHECK(m.buie.size() == 1);
        CHECK(m.cose[static_cast<std::size_t>(trova(m, "piantana"))].rotta);
    }
    TEST_CASE("il fusto bucato fa una pozza; una fiamma la accende e risale fino al fusto") {
        Mondo m = mondo({{"fusto", {4.5f, 2.5f, 0}, 0}});
        m.g.p = {2.5f, 2.5f, 0}, m.g.ang = 0, m.g.alzo = -0.14f;
        const auto i = static_cast<std::size_t>(trova(m, "fusto"));
        for (int k = 0; k < 40 && m.macchie.empty(); ++k) {
            Comandi c;
            c.spara = k % 2 == 0;
            for (int j = 0; j < 14; ++j) m.tic(c);
        }
        REQUIRE_FALSE(m.macchie.empty());
        m.g.p = {1.5f, 6.5f, 0};
        aspetta(m, 5 * TIC);
        CHECK(m.macchie[0].raggio > 0.6f);
        const Punto p = m.macchie[0].p;
        botto(m, {p.x, p.y + 0.9f, 0.1f});
        CHECK((m.macchie.empty() || m.fuochi.size() > 0));
        aspetta(m, 3 * TIC);
        CHECK(m.g.incendi == 1);
        CHECK_FALSE(m.cose[i].presente);
    }
    TEST_CASE("la stessa partita con le stesse mosse finisce uguale, rovine comprese") {
        auto gioca = [] {
            Mondo m = mondo({{"vaso", {3.1f, 4.5f, 0}, 0}, {"tavolo", {5.0f, 3.0f, 0}, 0}}, {{Tipo::guardia, {12.5f, 2.5f, 0}, 3}});
            for (int k = 0; k < 4; ++k) botto(m, {6.6f, 2.5f, 0.1f});
            aspetta(m, 3 * TIC);
            return m.firma();
        };
        CHECK(gioca() == gioca());
    }
    TEST_CASE("la luce: il varco si illumina come se ci fosse sempre stato, e ricominciando torna il muro") {
        const Mappa prima = stanze();
        Mappa dopo = prima;
        Cella c = dopo.at(7, 2);
        c.muro = false, c.f = 0, c.c = 0.94f, c.pav = Sup::calcinacci, c.sof = Sup::breccia, c.breccia = 1;
        dopo.at(7, 2) = c;
        Squadra s(4);
        Luci a, b;
        a.cuoci(prima, s), b.cuoci(dopo, s);
        const std::size_t era = a.blocchi();
        const int ovest = prima.indice(8, 2);
        const Punto oltre{8.5f, 2.5f, 0.5f};
        const int buio = a.volume(oltre, true).livello;
        std::vector<Luci::Toppa> toppe;
        toppe.push_back(a.senza({}, {{prima.indice(7, 2), c}}));
        a.cuci(toppe.back());
        CHECK(a.blocco(prima.indice(7, 2), 4, 0) >= 0);
        CHECK(a.volume(oltre, true).livello > buio + 1);
        int diversi = 0, visti = 0;
        for (int y = 0; y < prima.altezza(); ++y)
            for (int x = 0; x < prima.larghezza(); ++x)
                for (int f = 4; f < 6; ++f) {
                    const int p = a.blocco(prima.indice(x, y), f, 0), q = b.blocco(prima.indice(x, y), f, 0);
                    CHECK((p < 0) == (q < 0));
                    if (p < 0 || q < 0) continue;
                    for (int k = 0; k < 1024; k += 33) ++visti, diversi += std::abs(a.mappa(p, true)[k].livello - b.mappa(q, true)[k].livello) > 5;
                }
        CHECK(diversi * 20 < visti);
        a.ripristina(toppe);
        CHECK(a.blocchi() == era);
        CHECK(a.blocco(prima.indice(7, 2), 4, 0) < 0);
        CHECK(a.volume(oltre, true).livello == buio);
        CHECK(ovest > 0);
    }
    TEST_CASE("le figure rovinate: più colpi, meno pezzi; il moncone è basso; girandoci intorno non cambia misura") {
        Risorse r;
        r.leggi(std::string(DATI) + "/serie/oggetti.pak");
        r.colora(Palette::carica(std::string(DATI) + "/palette/fonderia.pal"));
        auto pieni = [](const Immagine& im) { return std::count_if(im.pix.begin(), im.pix.end(), [](std::uint8_t p) { return p != VUOTO; }); };
        const std::string n = "oggetto.vaso";
        const auto intero = pieni(r.prendi(n));
        CHECK(&r.rovinata(n, 0, 0, 0) == &r.prendi(n));
        CHECK(&r.rovinata(n, 2, 1, 3) == &r.rovinata(n, 2, 1, 3));
        long uno = 0, due = 0;
        for (int v = 0; v < 16; ++v) uno += pieni(r.rovinata(n, 1, 1, v)), due += pieni(r.rovinata(n, 2, 1, v));
        CHECK(uno <= 16 * intero);
        CHECK(due < uno);
        CHECK(due > 16 * intero * 7 / 10);
        CHECK(pieni(r.rovinata(n, 3, 1, 0)) < intero / 2);
        CHECK(pieni(r.rovinata("oggetto.lampadario", 4, 0, 0)) > 100);
    }
    TEST_CASE("una notte salvata prima delle rovine si riapre, e non dà la colpa al vapore") {
        Spedizione s(12, 2, 5);
        std::string t = s.scrivi();
        t.replace(t.find("spedizione 5"), 12, "spedizione 4");
        t.insert(t.find("corredo"), "tentativo 0 0 1 65 60 5 9 0 20 10 0 80 17 0 1 2 3 4 5 6 7 8 9 10 11\n");
        const auto r = Spedizione::leggi(t);
        REQUIRE(r.has_value());
        REQUIRE(r->diario.size() == 1);
        CHECK(r->diario[0].colpa == Colpa::QUANTE);
        CHECK(r->diario[0].per_causa[static_cast<std::size_t>(Causa::altrui)] == 11);
        CHECK(r->diario[0].per_causa[static_cast<std::size_t>(Causa::ambiente)] == 0);
        CHECK(Spedizione::leggi(r->scrivi())->scrivi() == r->scrivi());
    }
    TEST_CASE("sotto le bombe: trenta scoppi a caso nei cinque quartieri, e la partita resta sana") {
        for (int q = 0; q < 5; ++q) {
            const Mappa a = genera({static_cast<std::uint32_t>(31 + q), 1, q});
            Mondo m(a, 9, 6);
            Pilota p(5);
            std::uint32_t n = 77u + static_cast<std::uint32_t>(q);
            auto uno = [&] { n = n * 1664525u + 1013904223u; return static_cast<float>(n >> 8) / 16777216.0f; };
            int cambiate = 0;
            for (int k = 0; k < 30; ++k) {
                Punto v;
                do v = {1 + uno() * static_cast<float>(a.larghezza() - 2), 1 + uno() * static_cast<float>(a.altezza() - 2), 0}; while (m.mappa().at(static_cast<int>(v.x), static_cast<int>(v.y)).muro);
                v.z = m.mappa().at(static_cast<int>(v.x), static_cast<int>(v.y)).f + 0.1f;
                Bomba b;
                b.p = v, b.miccia = 1, m.bombe.push_back(b);
                for (int t = 0; t < 40; ++t) m.g.salute = 100, m.tic(p.decidi(m));
            }
            cambiate = static_cast<int>(m.cambiate.size());
            INFO("quartiere " << q << ", celle cambiate " << cambiate);
            CHECK(cambiate > 0);
            CHECK(std::isfinite(m.g.p.x));
            CHECK_FALSE(m.mappa().at(static_cast<int>(m.g.p.x), static_cast<int>(m.g.p.y)).muro);
            for (const Guardia& g : m.guardie) CHECK_FALSE(m.mappa().at(static_cast<int>(g.p.x), static_cast<int>(g.p.y)).muro);
            for (const Cosa& c : m.cose) CHECK(std::isfinite(c.p.z));
            for (int x = 0; x < a.larghezza(); ++x) CHECK((m.mappa().at(x, 0).muro == a.at(x, 0).muro && m.mappa().at(x, a.altezza() - 1).muro == a.at(x, a.altezza() - 1).muro));
        }
    }
}
