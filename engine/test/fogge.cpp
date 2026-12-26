// Le armi per pezzi: un seme dice tutto, le differenze si compensano, i salvataggi e le mod le ritrovano, il disegno le mostra.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <sstream>

#include "doctest/doctest.h"
#include "grafica/palette.hpp"
#include "grafica/risorse.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
Arma nata(Modello m, Rarita r, std::uint32_t caso) { Arma a{m, r, {}, {}, 0, r == Rarita::unico ? 0 : seme_di_fattura(r, caso * 2654435761u)}; return a; }
double forza(const Arma& a) {                              // quanto male fa in un minuto di fuoco, ricariche comprese, contando la mira
    const Scheda s = scheda(a);
    const double colpi = s.caricatore, tempo = colpi * s.cadenza + s.ricarica;
    return (s.danno + s.sorte / 2.0) * s.pallini * colpi / tempo * std::pow(static_cast<double>(s.cono) + 0.004, -0.25);
}
}  // namespace

TEST_SUITE("fogge") {
    TEST_CASE("un seme, un'arma: sempre la stessa, e quasi mai uguale a un'altra") {
        for (int k = 1; k <= MODELLI; ++k) {
            const auto m = static_cast<Modello>(k);
            std::set<std::string> viste;
            for (std::uint32_t n = 1; n <= 1000; ++n) {
                const Arma a = nata(m, static_cast<Rarita>(n % 4), n);
                const Fattura f = fattura(a), g = fattura(a);
                REQUIRE(f.sezioni == g.sezioni);
                REQUIRE((f.veste == g.veste && f.grana == g.grana && f.matricola == g.matricola));
                for (std::size_t q = 0; q < SEZIONI; ++q) REQUIRE(f.sezioni[q] <= VARIANTI[q]);
                std::ostringstream s;
                for (int q : f.sezioni) s << q;
                const Veste& v = f.veste;
                s << '-' << int(v.metallo) << int(v.legno) << int(v.guance) << int(v.ottone) << int(v.mimetica) << int(v.usura) << int(v.fascia) << v.profilo << '-' << f.grana;
                viste.insert(s.str());
            }
            CHECK(viste.size() >= 998);
        }
    }
    TEST_CASE("la rarità dice quanto si allontana dal modello") {
        std::array<double, 4> quante{};
        for (int r = 0; r < 4; ++r) for (std::uint32_t n = 1; n <= 2000; ++n) quante[static_cast<std::size_t>(r)] += fattura(nata(Modello::mitra, static_cast<Rarita>(r), n)).fuori_serie() / 2000.0;
        for (std::size_t r = 1; r < 4; ++r) CHECK(quante[r] > quante[r - 1] + 0.5);
        CHECK(quante[0] < 0.6);
        CHECK(fattura(Arma{Modello::mitra, Rarita::comune, {}, {}, 0}).di_serie());       // senza seme è quella di sempre
    }
    TEST_CASE("ogni variante esce, ogni officina lavora, ogni sezione ha un nome suo e un effetto con due facce") {
        for (int k = 1; k <= MODELLI; ++k) {
            const auto m = static_cast<Modello>(k);
            std::set<int> pezzi, officine, metalli;
            std::set<std::string> nomi;
            for (std::uint32_t n = 1; n <= 1500; ++n) {
                const Fattura f = fattura(nata(m, static_cast<Rarita>(n % 4), n));
                officine.insert(static_cast<int>(f.casa)), metalli.insert(f.veste.metallo);
                for (std::size_t q = 0; q < SEZIONI; ++q) if (f.sezioni[q]) pezzi.insert(indice(static_cast<Sezione>(q), f.sezioni[q]));
            }
            CHECK(pezzi.size() == static_cast<std::size_t>(FOGGE));
            CHECK(officine.size() == static_cast<std::size_t>(CASE));
            CHECK(metalli.size() == 8);
            for (int q = 0; q < FOGGE; ++q) {
                nomi.insert(nome_foggia(m, q));
                CHECK(std::string(nome_foggia(m, q)).size() <= 21);              // nel catalogo ce ne stanno venti, e un accento ne vale due
                const auto e = effetti(in_vigore().fogge[static_cast<std::size_t>(k)][static_cast<std::size_t>(q)]);
                CAPTURE(nome_foggia(m, q));
                CHECK(e.size() >= 2);
                CHECK(std::any_of(e.begin(), e.end(), [](const Effetto& x) { return x.meglio; }));
                CHECK(std::any_of(e.begin(), e.end(), [](const Effetto& x) { return !x.meglio; }));
            }
            CHECK(nomi.size() == static_cast<std::size_t>(FOGGE));
        }
    }
    TEST_CASE("le differenze si compensano: nessuna arma ne vale due, e in media valgono quella di serie") {
        for (int k = 1; k <= MODELLI; ++k) {
            const auto m = static_cast<Modello>(k);
            CAPTURE(nome(m));
            for (int r = 0; r < 4; ++r) {
                const double serie = forza(Arma{m, static_cast<Rarita>(r), {}, {}, 0});
                double somma = 0, minimo = 1e9, massimo = 0;
                for (std::uint32_t n = 1; n <= 1200; ++n) {
                    const double v = forza(nata(m, static_cast<Rarita>(r), n)) / serie;
                    somma += v / 1200, minimo = std::min(minimo, v), massimo = std::max(massimo, v);
                }
                CHECK(somma > 0.96);
                CHECK(somma < 1.06);
                CHECK(minimo > 0.88);
                CHECK(massimo < 1.26);
            }
        }
    }
    TEST_CASE("un modulo prende il posto della sezione, e quella non conta più") {
        for (std::uint32_t n = 1; n < 400; ++n) {
            Arma a = nata(Modello::fucile, Rarita::cimelio, n);
            const Fattura f = fattura(a);
            if (!f.sezioni[static_cast<std::size_t>(Sezione::mira)]) continue;
            CHECK(in_opera(a, f, Sezione::mira) > 0);
            const std::string e = epiteto(a);
            a.moduli[0] = Modulo::mirino;
            CHECK(in_opera(a, f, Sezione::mira) == 0);
            CHECK(epiteto(a) == e);                         // il nome resta suo
        }
    }
    TEST_CASE("la notte si salva con le sue armi, e una scritta prima si legge ancora") {
        Spedizione s(7);
        s.corredo.armi[1] = nata(Modello::mitra, Rarita::cimelio, 12), s.corredo.armi[1].caduti = 23, s.corredo.armi[1].colpi = scheda(s.corredo.armi[1]).caricatore;
        s.stato = Spedizione::Stato::mappa;
        const std::string testo = s.scrivi();
        const auto t = Spedizione::leggi(testo);
        REQUIRE(t);
        CHECK(t->corredo.armi[1].seme == s.corredo.armi[1].seme);
        CHECK(t->corredo.armi[1].caduti == 23);
        CHECK(t->corredo.armi[1].colpi == s.corredo.armi[1].colpi);
        CHECK(t->scrivi() == testo);
    }
    TEST_CASE("la carriera ricorda sezioni e officine") {
        Carriera c;
        c.fogge[2] = 0b1000000000101, c.case_viste = 0b101001, c.compagna = nata(Modello::balestra, Rarita::scelto, 9), c.compagna.caduti = 31;
        const auto d = Carriera::leggi(c.scrivi());
        REQUIRE(d);
        CHECK(d->fogge == c.fogge);
        CHECK(d->case_viste == c.case_viste);
        CHECK(d->fogge_viste() == 3);
        CHECK((d->compagna.modello == Modello::balestra && d->compagna.seme == c.compagna.seme && d->compagna.caduti == 31));
    }
    TEST_CASE("una mod ritocca una sezione, e l'arma che la porta cambia misura") {
        Arma a;
        for (std::uint32_t n = 1; !fattura(a).sezioni[0]; ++n) a = nata(Modello::mitra, Rarita::cimelio, n);
        const int quale = fattura(a).sezioni[0], prima = scheda(a).danno;
        Regole r = di_serie();
        const std::string capo = "foggia mitra.canna." + std::to_string(quale);
        const Esito_regole e = applica(r, capo + "\n danno 60\n");
        CHECK(e.guai.empty());
        CHECK(e.cambiate == 1);
        in_vigore(r);
        CHECK(scheda(a).danno > prima * 14 / 10);
        in_vigore(di_serie());
        CHECK(scheda(a).danno == prima);
        CHECK(applica(r, "foggia mitra.canna.4\n danno 5\n").guai.size() >= 1);
        CHECK(applica(r, capo + "\n danno 900\n").guai.size() == 1);
    }
    TEST_CASE("il segno di chi l'ha usata: una tacca ogni cinque, fino a otto") {
        Arma a = nata(Modello::mitra, Rarita::comune, 5);
        const int sue = fattura(a).tacche;
        a.caduti = 4;
        CHECK(tacche(a) == sue);
        a.caduti = 5;
        CHECK(tacche(a) == sue + 1);
        a.caduti = 500;
        CHECK(tacche(a) == TACCHE);
    }
    TEST_CASE("ogni arma ha tutti i suoi pezzi disegnati, in tutti i suoi quadri, e il montaggio li mostra") {
        const std::string qui = std::string(DATI) + "/serie/";
        Risorse r;
        for (const char* n : {"originale.pak", "arsenale.pak", "fogge.pak"}) r.leggi(qui + n);
        r.colora(Palette::carica(std::string(DATI) + "/palette/castello.pal"));
        constexpr const char* ARMI[] = {"pistola", "mitra", "fucile", "rotante", "doppietta", "balestra", "segnale", "fiamme"};
        for (int k = 0; k < MODELLI; ++k) {
            const std::string arma = ARMI[k];
            CAPTURE(arma);
            Abito nudo{arma, "ferma", {}, 0, {}, 0, 0};
            const Immagine base = r.vestita(nudo);
            const Immagine* serie = r.trova("arma." + arma + ".ferma");
            REQUIRE(serie);
            CHECK(base.pix == serie->pix);                  // senza niente addosso è proprio quella
            std::set<std::string> diverse;
            for (int q = 0; q < FOGGE; ++q) {
                CAPTURE(q);
                REQUIRE(r.trova("sz." + arma + "." + std::to_string(q) + ".ferma"));
                Abito a = nudo;
                a.strati = {"sz." + arma + "." + std::to_string(q)};
                const Immagine& im = r.vestita(a);
                diverse.insert(std::string(im.pix.begin(), im.pix.end()));
                int cambiati = 0;
                for (int x = 0; x < base.w; ++x) for (int y = 0; y < base.h; ++y) {
                    const int u = x - base.ax + im.ax, w = y - base.ay + im.ay;
                    cambiati += u < 0 || w < 0 || u >= im.w || w >= im.h || im.pix[static_cast<std::size_t>(u * im.h + w)] != base.pix[static_cast<std::size_t>(x * base.h + y)];
                }
                for (int x = 0; x < im.w; ++x) for (int y = 0; y < im.h; ++y) {       // e ciò che spunta fuori dalla sagoma
                    const int u = x - im.ax + base.ax, w = y - im.ay + base.ay;
                    cambiati += im.pix[static_cast<std::size_t>(x * im.h + y)] != VUOTO && (u < 0 || w < 0 || u >= base.w || w >= base.h);
                }
                CHECK(cambiati >= 60);
            }
            CHECK(diverse.size() == static_cast<std::size_t>(FOGGE));
            Abito usata = nudo;
            usata.veste.usura = 3, usata.grana = 77;
            CHECK(r.vestita(usata).pix != base.pix);
            usata.veste.usura = 0, usata.tacche = 8;
            CHECK(r.vestita(usata).pix != base.pix);
            usata.tacche = 0, usata.veste.mimetica = 1;
            CHECK(r.vestita(usata).pix != base.pix);
        }
    }
}
