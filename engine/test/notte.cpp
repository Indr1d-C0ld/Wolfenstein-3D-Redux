// Ciò che dura più di un livello e ciò che si disegna da soli: la notte, chi comanda, il carattere, gli effetti dei colpi,
// la carriera, la raccolta, le mappe fatte a mano. L'editor si prova muovendo un mouse finto.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <random>
#include <set>

#include "doctest/doctest.h"
#include "editor.hpp"
#include "grafica/luci.hpp"
#include "notte.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/musica.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
// Una sala, una stanzetta dietro una porta, l'uscita in fondo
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
Mondo sala(std::initializer_list<Posto> chi = {}, std::uint32_t seme = 5, const Corredo& c = {}) {
    Mappa m = Mappa::leggi(SALA);
    m.posti.assign(chi);
    return Mondo(m, seme, static_cast<int>(chi.size()), c);
}
void mira(Mondo& m, const Punto& q) {
    const Punto o = m.g.occhio();
    m.g.ang = std::atan2(q.y - o.y, q.x - o.x), m.g.alzo = (q.z - o.z) / std::max(0.1f, std::hypot(q.x - o.x, q.y - o.y));
}
int divario(const std::string& a, const std::string& b) { return a == b ? 0 : 1; }
}  // namespace

TEST_SUITE("spedizione") {
    TEST_CASE("la mappa della notte si percorre tutta: tre distretti diversi, un comandante in fondo a ciascuno, nessun vicolo cieco") {
        for (std::uint32_t s = 1; s <= 400; ++s) {
            const Spedizione n(s);
            CAPTURE(s);
            CHECK(n.piani == Spedizione(s).piani);
            std::set<Quartiere> visti;
            for (int r = 0; r < Spedizione::RIGHE; ++r) {
                const auto& riga = n.piani[static_cast<std::size_t>(r)];
                const bool capo = r % Spedizione::PER_DISTRETTO == Spedizione::PER_DISTRETTO - 1;
                CHECK(riga.size() == (capo ? 1u : std::clamp<std::size_t>(riga.size(), 2, 3)));
                visti.insert(n.distretto(r));
                std::set<int> raggiunte;
                for (const Piano& p : riga) {
                    CHECK(p.capo() == capo);
                    CHECK(p.quartiere == n.distretto(r));
                    CHECK(p.seguenti.empty() == (r + 1 == Spedizione::RIGHE));
                    raggiunte.insert(p.seguenti.begin(), p.seguenti.end());
                }
                if (r + 1 < Spedizione::RIGHE) {
                    CHECK(raggiunte.size() == n.piani[static_cast<std::size_t>(r + 1)].size());        // a ogni piano ci si può arrivare
                    CHECK(*raggiunte.rbegin() < static_cast<int>(n.piani[static_cast<std::size_t>(r + 1)].size()));
                }
                if (!capo) CHECK(std::set<Indole>{riga[0].carattere, riga[1].carattere}.size() == 2);   // un bivio con due strade uguali non è un bivio
            }
            CHECK(visti.size() == 3);
        }
    }
    TEST_CASE("salvare e riaprire dà la stessa notte, e un file rovinato si rifiuta") {
        for (std::uint32_t s = 1; s <= 12; ++s) {
            Spedizione n(s, static_cast<int>(s % 7));
            Caso c(s);
            n.corredo.vesti[1] = cuci(1, Rarita::cimelio, c), n.corredo.monete = 900, n.corredo.armi[2] = forgia(Modello::fucile, Rarita::scelto, c);
            n.arrivo = n.corredo;
            for (int r = 0; r < static_cast<int>(s) % 6; ++r) {
                for (int k = 0; k < 3; ++k) if (n.stato == Spedizione::Stato::mappa) n.entra(k);
                REQUIRE(n.stato == Spedizione::Stato::dentro);
                Mondo m = sala({}, s, n.corredo);
                m.esito = Esito::vinta;
                n.superato(m, 60 * TIC);
            }
            if (s % 2) for (int k = 0; k < 3; ++k) if (n.stato == Spedizione::Stato::mappa) n.entra(k);
            n.fama.irruento = 0.37f, n.ferite = 20;
            const std::string testo = n.scrivi();
            const auto r = Spedizione::leggi(testo);
            REQUIRE(r.has_value());
            CHECK(r->scrivi() == testo);
            CHECK(r->riga == n.riga);
            CHECK(r->corredo.vesti == n.corredo.vesti);
            CHECK(r->rigore == n.rigore);
            // tagliato in un punto qualunque, o con un numero che non sta né in cielo né in terra
            for (std::size_t k = 0; k + 6 < testo.size(); k += 23) CHECK_FALSE(Spedizione::leggi(testo.substr(0, k)).has_value());
            std::string storto = testo;
            storto.replace(storto.find("\nriga "), 7, "\nriga 77");
            CHECK_FALSE(Spedizione::leggi(storto).has_value());
        }
        CHECK_FALSE(Spedizione::leggi("").has_value());
        CHECK_FALSE(Spedizione::leggi("officina-spedizione 999\n").has_value());
    }
    TEST_CASE("ogni carattere di piano, arena compresa, supera il collaudo in ogni quartiere") {
        std::vector<std::future<std::string>> v;
        for (int q = 0; q < 4; ++q)
            for (int k = 0; k < static_cast<int>(Indole::QUANTI); ++k)
                v.push_back(std::async(std::launch::async, [q, k] {
                    Richiesta r{static_cast<std::uint32_t>(100 + 17 * q + k), 2, q};
                    r.carattere = static_cast<Indole>(k), r.grado = k;
                    if (r.carattere == Indole::comando) r.capo = comandante(static_cast<Quartiere>(q)).nome;
                    const Mappa m = genera(r);
                    std::string guai;
                    for (const std::string& d : collauda(m, 2).difetti) guai += d + "; ";
                    const auto capi = std::count_if(m.posti.begin(), m.posti.end(), [](const Posto& p) { return capo(p.tipo); });
                    if (capi != (r.carattere == Indole::comando ? 1 : 0)) guai += "comandanti: " + std::to_string(capi);
                    return guai;
                }));
        for (auto& f : v) CHECK(f.get() == "");
    }
    TEST_CASE("finché chi comanda è vivo il montacarichi non parte; caduto lui, si esce") {
        for (const Tipo t : {Tipo::castellano, Tipo::primario, Tipo::fonditore, Tipo::palombaro, Tipo::capostazione}) {
            Mondo m = sala({{t, {5.5f, 1.5f, 0}, 0}}, 3);
            REQUIRE(m.comandante() == 0);
            m.invulnerabile = true, m.g.p = {18.4f, 3.5f, 0}, m.g.ang = 0;
            Comandi e;
            e.usa = true;
            m.tic({}), m.tic(e), m.tic({});
            CHECK(m.esito == Esito::in_corso);
            m.guardie[0].fase = Fase::morto, m.guardie[0].vita = 0;
            m.tic(e), m.tic({});
            CHECK(m.esito == Esito::vinta);
        }
    }
    TEST_CASE("un piano perduto costa tempo, non la notte; e chi comanda resta ferito, ma mai oltre la metà") {
        Spedizione n(4);
        for (int k = 0; k < 3 && n.stato == Spedizione::Stato::mappa; ++k) n.entra(k);
        const int prima = n.minuti;
        for (int k = 0; k < 6; ++k) {
            Mondo m = sala({{Tipo::castellano, {8.5f, 3.5f, 0}, PI}}, 3, n.corredo);
            n.prepara(m);
            CHECK(m.guardie[0].vita == doctest::Approx(m.guardie[0].massima * (100 - n.ferite) / 100).epsilon(0.02));
            m.guardie[0].vita = std::max(1, m.guardie[0].vita / 4), m.esito = Esito::persa;
            const int ferite = n.ferite;
            n.caduto(m);
            CHECK(n.stato == Spedizione::Stato::mappa);
            CHECK(n.ferite >= ferite);
            CHECK(n.ferite <= Spedizione::FERITE_MASSIME);
            CHECK(n.riga == 0);
            for (int c = 0; c < 3 && n.stato == Spedizione::Stato::mappa; ++c) n.entra(c);
        }
        CHECK(n.cadute == 6);
        CHECK(n.minuti == prima + 6 * Spedizione::RITIRATA);
        CHECK(n.ferite > 30);
    }
    TEST_CASE("chi comanda ha una figura per ogni gesto e per ogni lato, e sulla mappa ogni quartiere ha la sua palette") {
        Risorse r;
        r.leggi(std::string(DATI) + "/serie/soldati.pak"), r.leggi(std::string(DATI) + "/serie/capi.pak"), r.leggi(std::string(DATI) + "/serie/cisterne.pak"), r.leggi(std::string(DATI) + "/serie/scalo.pak");
        r.colora(Palette::carica(std::string(DATI) + "/palette/fonderia.pal"));
        std::set<std::string> fatte;
        for (const Tipo t : {Tipo::castellano, Tipo::primario, Tipo::fonditore, Tipo::palombaro, Tipo::capostazione})
            for (int f = 0; f <= static_cast<int>(Fase::morto); ++f)
                for (int casi = 0; casi < 12; ++casi)
                    for (const int tempo : {0, 6, 14, 30, 60, 200}) {
                        Guardia a;
                        if (t == Tipo::castellano && f == static_cast<int>(Fase::lancia)) continue;       // lui non lancia niente
                        a.tipo = t, a.fase = static_cast<Fase>(f), a.cammina = casi & 1, a.bocconi = casi & 2, a.stadio = casi / 4, a.tempo = tempo, a.da_sparo = tempo, a.passo = static_cast<float>(tempo) * 0.13f, a.allertata = true;
                        for (int v = 0; v < 16; ++v) {
                            const Aspetto_nemico q = figura_nemico(a, 0, false, v);
                            const std::string n = q.nome + "." + std::to_string(v), meta = q.nome + "." + std::to_string((v + 1) / 2 % 8 * 2);
                            CAPTURE(n);
                            CHECK((r.trova(n) || r.trova(meta)));
                            CHECK(n.size() <= 24);
                            fatte.insert(n);
                        }
                    }
        CHECK(fatte.size() > 500);
        CHECK(std::filesystem::exists(std::string(DATI) + "/palette/notte.pal"));
    }
    TEST_CASE("ogni suono chiesto dai menu ha il suo file") {          // un nome sbagliato non dà errori: semplicemente non si sente niente
        int chiesti = 0;
        for (const auto& e : std::filesystem::directory_iterator(std::string(DATI) + "/../engine/app")) {
            if (e.path().extension() != ".cpp") continue;
            std::ifstream f(e.path());
            for (std::string riga; std::getline(f, riga);)
                for (const std::string che : {"suona(", "continuo("})
                    for (std::size_t k = riga.find(che); k != std::string::npos; k = riga.find(che, k + 1)) {
                        const std::string q = riga.substr(k, riga.find(", 0.", k) - k);        // fino al volume: può esserci una scelta fra due nomi
                        for (std::size_t a = q.find('"'), b = 0; a != std::string::npos && (b = q.find('"', a + 1)) != std::string::npos; a = q.find('"', b + 1)) {
                            const std::string n = q.substr(a + 1, b - a - 1), p = std::string(DATI) + "/suoni/" + n;
                            CHECK_MESSAGE((std::filesystem::exists(p + ".wav") || std::filesystem::exists(p + "0.wav")), n);
                            ++chiesti;
                        }
                    }
        }
        CHECK(chiesti > 20);
    }
    TEST_CASE("la musica non gracchia: nessun brano satura, la tensione la riempie, e dagli stessi comandi esce uguale") {
        std::vector<std::future<void>> v;
        for (int b = 1; b < static_cast<int>(Brano::QUANTI); ++b) {
            Musica una, due;
            una.suona(static_cast<Brano>(b)), due.suona(static_cast<Brano>(b));
            double calma = 0, assalto = 0;
            for (int k = 0; k < 160; ++k) {                 // venti secondi: metà in calma, metà all'assalto
                std::vector<float> p(8000, 0.0f), q(8000, 0.0f);
                una.tensione(k < 80 ? 0 : 3), due.tensione(k < 80 ? 0 : 3);
                una.rendi(p.data(), 4000, 0.6f), due.rendi(q.data(), 4000, 0.6f);
                REQUIRE(p == q);
                for (float x : p) { REQUIRE(std::isfinite(x)); REQUIRE(std::abs(x) < 1.0f); (k < 80 ? calma : assalto) += static_cast<double>(x) * static_cast<double>(x); }
            }
            CAPTURE(nome(static_cast<Brano>(b)));
            CHECK(assalto > 1.0);                           // si sente
            if (b >= static_cast<int>(Brano::castello) && b <= static_cast<int>(Brano::scalo)) CHECK(assalto > calma);
        }
    }
}

TEST_SUITE("carattere") {
    TEST_CASE("chi va a vedere un rumore gira intorno al muro, non ci entra") {
        // la leva sta nel muro fra due stanze: chi porta la chiave è dall'altra parte, e la porta è lontana
        Mappa mappa = Mappa::leggi(R"(cella # muro lato=pietra alto=pietra_alta
cella . f=0 c=1.6
cella p f=0 c=1 lato=porta alto=pietra porta=y
cella L muro lato=pietra alto=pietra_alta uso=leva pelle_n=leva,pietra_alta
partenza 3.5 3.5 90
pianta
################
#..............#
#..............#
#..............#
###L########p###
#..............#
#..............#
#..............#
################
fine
)");
        Posto chi;
        chi.tipo = Tipo::ufficiale, chi.p = {3.5f, 6.5f, 0}, chi.addosso = {"chiave_argento"};
        mappa.posti = {chi};
        for (std::uint32_t s = 1; s <= 12; ++s) {
            Mondo m(mappa, s, 1);
            m.invulnerabile = true;
            CAPTURE(s);
            REQUIRE(m.guardie.size() == 1);
            mira(m, {3.5f, 4.0f, 0.55f});
            Comandi c;
            m.tic(c), c.usa = true, m.tic(c), c.usa = false;
            REQUIRE(m.leva);
            bool arriva = false;
            for (int t = 0; t < 60 * TIC && m.guardie[0].viva(); ++t) {
                m.tic(c);
                const Punto q = m.guardie[0].p;
                REQUIRE_FALSE(m.piena(m.nodo(q)));
                arriva |= q.y < 4.0f;
            }
            CHECK(arriva);
        }
    }
    TEST_CASE("chi si appoggia a una colonna tonda non sparisce: i nemici lo raggiungono") {
        Mappa mappa = Mappa::leggi(R"(cella # muro lato=pietra alto=pietra_alta
cella . f=0 c=1.6
cella O f=0 c=1.6 lato=pietra alto=pietra tondo
partenza 9.08 4.08 180
pianta
################
#..............#
#..............#
#..............#
#........O.....#
#..............#
#..............#
#..............#
################
fine
)");
        Posto chi;
        chi.tipo = Tipo::cane, chi.p = {2.5f, 2.5f, 0};
        mappa.posti = {chi};
        Mondo m(mappa, 3, 1);
        REQUIRE(m.piena(m.nodo(m.g.p)));                    // l'angolo libero di una cella con la colonna
        CHECK(m.fuori(m.g.p).x + m.fuori(m.g.p).y < 13.1f);  // davanti a chi si appoggia, non dietro la colonna
        const int prima = m.g.salute;
        for (int t = 0; t < 20 * TIC && m.g.salute == prima; ++t) m.tic({});
        CHECK(m.g.salute < prima);
    }
    TEST_CASE("un piano dove la chiave finiva nel muro ora si completa con tutte le mani") {
        const Spedizione n(819324);
        const auto& riga = n.piani[1];
        const auto p = std::find_if(riga.begin(), riga.end(), [&](const Piano& q) { return n.richiesta(q).seme == 914936516u; });
        REQUIRE(p != riga.end());
        const Richiesta q = n.richiesta(*p);
        const Mappa mappa = genera(q);
        std::vector<std::future<int>> mani;
        for (std::uint32_t k : {0u, 3u, 4u, 9u, 14u, 15u}) mani.push_back(std::async(std::launch::async, [&, k] {
            Mondo m(mappa, q.seme + k * 7919u, 7, n.corredo);
            m.invulnerabile = true;
            Pilota g(733 + 31 * k);
            int murati = 0;
            while (m.esito == Esito::in_corso && m.tempo < 10 * 60 * TIC) {
                m.tic(g.decidi(m));
                if (m.tempo % 10 == 0) for (const Guardia& a : m.guardie) murati += a.viva() && m.mappa().at(static_cast<int>(a.p.x), static_cast<int>(a.p.y)).muro;
            }
            return m.esito == Esito::vinta ? murati : -1;
        }));
        for (auto& f : mani) CHECK(f.get() == 0);
    }
    TEST_CASE("ogni dote resta nel recinto della classe, e dentro lo stesso recinto nascono caratteri diversi") {
        Caso c(9);
        for (int t = 0; t <= static_cast<int>(Tipo::cane); ++t) {
            const Tipo tipo = static_cast<Tipo>(t);
            const Recinto& r = recinto(tipo);
            std::map<Tempra, int> viste;
            std::array<float, Animo::DOTI> meno, piu;
            meno.fill(2), piu.fill(-1);
            for (int k = 0; k < 3000; ++k) {
                const Tempra q = tempra(tipo, c);
                const Animo a = animo(tipo, q, k % 7, c);
                ++viste[q];
                for (int d = 0; d < Animo::DOTI; ++d) {
                    const auto i = static_cast<std::size_t>(d);
                    CHECK(a.dote(d) >= r.da[i] - 1e-4f);
                    CHECK(a.dote(d) <= r.a[i] + 1e-4f);
                    meno[i] = std::min(meno[i], a.dote(d)), piu[i] = std::max(piu[i], a.dote(d));
                }
                CHECK(std::string(descrivi(tipo, q).nome).size() > 2);
            }
            CAPTURE(nome(tipo));
            CHECK(viste.size() >= (tipo == Tipo::mutante || tipo == Tipo::cane ? 2u : 4u));
            int larghe = 0;
            for (std::size_t i = 0; i < meno.size(); ++i) larghe += piu[i] - meno[i] > 0.2f;
            CHECK(larghe >= 3);                             // non sono copie con un nome diverso
        }
        // la classe conta: il più prudente dei mutanti lo è meno di un ufficiale qualunque
        CHECK(recinto(Tipo::mutante).a[2] <= recinto(Tipo::ufficiale).da[2] + 0.2f);
    }
    TEST_CASE("lo stesso seme dà le stesse persone; il presidio impara come si gioca e ne parla") {
        const Mappa mappa = genera({12, 1, 0});
        const Mondo a(mappa, 3), b(mappa, 3), z(mappa, 4);
        int diversi = 0;
        for (std::size_t k = 0; k < a.guardie.size(); ++k) {
            CHECK(a.guardie[k].cognome == b.guardie[k].cognome);
            CHECK(a.guardie[k].tempra == b.guardie[k].tempra);
            diversi += k < z.guardie.size() && a.guardie[k].cognome != z.guardie[k].cognome;
        }
        CHECK(diversi > 0);
        CHECK(dicono(Condotta{}) == "");
        Condotta c;
        c.granate = 0.9f;
        CHECK(dicono(c) != "");
        Mondo m(mappa, 3);
        m.impara(c);
        std::set<float> quanto;
        for (const Guardia& g : m.guardie) quanto.insert(m.sa(g, 4));
        CHECK(*quanto.rbegin() > 0);                        // chi ha acume ne approfitta più di chi non ne ha
        CHECK(quanto.size() > 1);
    }
}

TEST_SUITE("effetti") {
    TEST_CASE("ogni materia ha il suo sbuffo, le sue schegge e il suo suono") {
        Risorse r;
        r.leggi(std::string(DATI) + "/serie/effetti.pak");
        r.leggi(std::string(DATI) + "/serie/rovine.pak");
        r.colora(Palette::carica(std::string(DATI) + "/palette/fonderia.pal"));
        for (int m = 0; m < static_cast<int>(Materia::QUANTE); ++m)
            for (int k = 0; k < (m == static_cast<int>(Materia::vapore) ? 7 : 8); ++k) CHECK_MESSAGE(r.trova("urto." + std::string(nome(static_cast<Materia>(m))) + "." + std::to_string(k)) != nullptr, nome(static_cast<Materia>(m)));
        for (const Materia m : {Materia::pietra, Materia::mattone, Materia::intonaco, Materia::legno, Materia::ferro, Materia::vetro, Materia::stoffa, Materia::coccio, Materia::foglia, Materia::terra, Materia::osso})
            for (int k = 0; k < 6; ++k) CHECK(r.trova("pezzo." + std::string(nome(m)) + "." + std::to_string(k)) != nullptr);
        for (int s = 0; s < static_cast<int>(Suono::QUANTI); ++s) {
            if (static_cast<Suono>(s) == Suono::fuoco_vivo) continue;       // nessuno lo suona
            const std::string n = nome(static_cast<Suono>(s)), p = std::string(DATI) + "/suoni/" + n;
            CHECK_MESSAGE((std::filesystem::exists(p + ".wav") || std::filesystem::exists(p + "0.wav")), n);
        }
    }
    TEST_CASE("un vaso va in cocci e la lampada rotta si spegne; una colonna no") {
        Mappa q = Mappa::leggi(SALA);
        q.posti.clear();
        q.oggetti.push_back({"vaso", {6.5f, 3.5f, 0}, 0}), q.oggetti.push_back({"colonna", {6.5f, 1.5f, 0}, 0}), q.oggetti.push_back({"piantana", {6.5f, 5.5f, 0}, 0});
        q.luci.push_back({{6.5f, 5.5f, 0.9f}, 1, 0.9f, 0.7f, 5, Gruppo::fissa});
        Mondo m(q, 2, 0);
        Comandi fuoco;
        fuoco.spara = true;
        auto spara_a = [&](const char* n, float z) {
            const auto k = std::find_if(m.cose.begin(), m.cose.end(), [n](const Cosa& c) { return c.nome == n; });
            REQUIRE(k != m.cose.end());
            std::set<Materia> urti;
            for (int i = 0; i < 260 && k->presente && !k->rotta; ++i) {
                m.g.p = {k->p.x - 2.5f, k->p.y, 0}, mira(m, {k->p.x, k->p.y, z}), m.g.arma().colpi = 20;
                m.tic(i % 2 ? fuoco : Comandi{});
                for (const Urto& u : m.urti) urti.insert(u.che);
            }
            return urti;
        };
        CHECK(spara_a("vaso", 0.3f).count(Materia::coccio));
        CHECK(m.rotti == 1);
        CHECK(m.buie.empty());
        CHECK(spara_a("colonna", 0.5f).count(Materia::pietra));
        CHECK(m.rotti == 1);                                // si scheggia e resta in piedi
        CHECK(spara_a("piantana", 0.5f).count(Materia::vetro));
        CHECK(m.rotti == 2);
        REQUIRE(m.buie.size() == 1);
        CHECK(m.buie[0] == 0);
    }
    TEST_CASE("una lampada in meno cambia la luce solo lì intorno, e ricominciando torna tutto com'era") {
        const Mappa m = genera({41, 1, 1});
        Squadra s(4);
        Luci l;
        l.cuoci(m, s);
        auto somma = [&](const Punto& p) { int n = 0; for (int k = 0; k < 25; ++k) n += l.volume({p.x + static_cast<float>(k % 5 - 2) * 0.4f, p.y + static_cast<float>(k / 5 - 2) * 0.4f, 0.6f}, true).livello; return n; };
        std::vector<int> prima;
        for (const Luce& q : m.luci) prima.push_back(somma(q.p));
        std::vector<Luci::Toppa> toppe;
        std::vector<int> rotte;
        int calate = 0;
        for (std::size_t k = 0; k < m.luci.size() && rotte.size() < 4; k += std::max<std::size_t>(1, m.luci.size() / 6)) {
            if (m.luci[k].gruppo == Gruppo::emergenza) continue;       // con la corrente accesa sono già spente
            rotte.push_back(static_cast<int>(k));
            toppe.push_back(l.senza(rotte)), l.cuci(toppe.back());
            calate += somma(m.luci[k].p) < prima[k];
        }
        CHECK(calate >= 3);
        l.ripristina(toppe);
        for (std::size_t k = 0; k < m.luci.size(); ++k) CHECK(somma(m.luci[k].p) == prima[k]);
    }
    TEST_CASE("la scena disegna ogni momento di uno scontro, arene comprese, senza chiedere immagini che non ci sono") {
        std::vector<std::future<std::string>> v;
        for (int q = 0; q < 4; ++q)
            v.push_back(std::async(std::launch::async, [q]() -> std::string {
                try {
                    Richiesta r{static_cast<std::uint32_t>(70 + q), 1, q};
                    r.carattere = Indole::comando, r.capo = "Prova", r.grado = 3;
                    Mondo m(genera(r), 5);
                    Scena s(DATI, m.mappa(), 2);
                    Tela t;
                    m.invulnerabile = true;
                    Pilota p(static_cast<std::uint32_t>(q + 1));
                    while (m.esito == Esito::in_corso && m.tempo < 70 * TIC) {
                        Comandi c = p.decidi(m);
                        if (m.tempo % 90 == 0) m.g.granate = 2, m.g.ang = static_cast<float>(m.tempo / 90 % 13 - 6), c = {}, c.granata = true;       // da ogni parte, anche verso angoli negativi
                        m.tic(c), s.tic(m);
                        if (m.tempo % 11 == 0) s.disegna(t, m, 0.5f), s.interfaccia(t, m, true);
                    }
                    return "";
                } catch (const std::exception& e) { return e.what(); }
            }));
        for (auto& f : v) CHECK(f.get() == "");
    }
    TEST_CASE("una granata a terra lascia bruciature e fumo, e il sangue non arriva a chi non ne ha") {
        Mondo m = sala({{Tipo::guardia, {8.5f, 3.5f, 0}, PI}}, 5);
        m.invulnerabile = true;
        Comandi g;
        g.granata = true;
        mira(m, {8.0f, 3.5f, 0.2f});
        bool bruciato = false, fumo = false, scoppio = false;
        for (int k = 0; k < 6 * TIC; ++k) {
            m.tic(k == 2 ? g : Comandi{});
            for (const Segno& s : m.segni) bruciato |= s.tipo == Segno::bruciatura;
            for (const Particella& p : m.grani) fumo |= p.tipo == Grana::fumo;
            for (const Evento& e : m.eventi) scoppio |= e.suono == Suono::scoppio;
        }
        CHECK(scoppio);
        CHECK(bruciato);
        CHECK(fumo);
    }
}

TEST_SUITE("carriera") {
    TEST_CASE("senza vantaggi il gioco è quello di sempre; con i vantaggi al massimo nessun numero scappa") {
        const Arma a{Modello::mitra, Rarita::campo, {Modulo::molla, Modulo::niente}, {}, 24};
        CHECK(scheda(a).danno == scheda(a, Vantaggi{}).danno);
        CHECK(scheda(a).ricarica == scheda(a, Vantaggi{}).ricarica);
        CHECK(scheda(a).rumore == scheda(a, Vantaggi{}).rumore);
        Vantaggi v;
        for (int k = 0; k < static_cast<int>(Vantaggio::QUANTI); ++k) v.aggiungi(static_cast<Vantaggio>(k), 1000);
        for (int k = 0; k < static_cast<int>(Vantaggio::QUANTI); ++k) {
            const auto q = static_cast<Vantaggio>(k);
            CHECK(v[q] == tetto(q));
            CHECK(scritto(q, v[q]).size() > 2);
        }
        const Scheda s = scheda(a, v);
        CHECK(s.ricarica > 0);
        CHECK(s.danno < 3 * scheda(a).danno);
        Corredo c;
        c.innati = v, c.rivesti(), c.salute = 10;
        CHECK(c.cura(40) >= 0);
        CHECK(c.salute <= 100);
        CHECK(c.massima(Calibro::corto) >= Corredo::SCORTA_BASE[0]);
    }
    TEST_CASE("i livelli costano sempre di più, i gradi arrivano in ordine, le perizie si pagano e si restituiscono") {
        CHECK(Carriera::serve(1) == 0);
        for (int l = 2; l <= Carriera::LIVELLI; ++l) {
            CHECK(Carriera::serve(l) > Carriera::serve(l - 1));
            if (l > 2) CHECK(Carriera::serve(l) - Carriera::serve(l - 1) >= Carriera::serve(l - 1) - Carriera::serve(l - 2));
            CHECK(Carriera::livello(Carriera::serve(l)) == l);
            CHECK(Carriera::livello(Carriera::serve(l) - 1) == l - 1);
        }
        Carriera c;
        std::set<std::string> gradi;
        for (int l = 1; l <= Carriera::LIVELLI; ++l) c.esperienza = Carriera::serve(l), gradi.insert(nome_grado(c.grado()));
        CHECK(gradi.size() == static_cast<std::size_t>(Carriera::GRADI));
        CHECK(c.liberi() == Carriera::LIVELLI - 1);
        for (int giro = 0; giro < 60; ++giro) for (int k = 0; k < PERIZIE; ++k) c.impara(k);
        CHECK(c.liberi() == 0);
        int massimo = 0;
        for (int k = 0; k < PERIZIE; ++k) { CHECK(c.addestramento.gradi[static_cast<std::size_t>(k)] <= perizia(k).gradi); massimo += perizia(k).gradi; }
        CHECK(massimo > Carriera::LIVELLI);                 // non si può avere tutto: si sceglie
        c.dimentica();
        CHECK(c.liberi() == Carriera::LIVELLI - 1);
        CHECK(c.vantaggi() == Vantaggi{});
        Carriera nuova;
        CHECK_FALSE(nuova.impara(0));
        nuova.esperienza = Carriera::serve(2);
        for (int k = 0; k < PERIZIE; ++k) if (perizia(k).soglia > 0) CHECK_FALSE(nuova.impara(k));      // prima le basi
        CHECK(nuova.impara(0));
        CHECK_FALSE(nuova.impara(0));
    }
    TEST_CASE("la carriera salvata si riapre uguale, e un file rovinato non passa per buono") {
        Carriera c;
        c.esperienza = Carriera::serve(17) + 40, c.rigore_vinto = 2, c.pezzi[3] = 2, c.pezzi[29] = 1;
        for (int k = 0; k < 9; ++k) c.impara(k % PERIZIE);
        for (std::size_t k = 0; k < c.conti.size(); ++k) c.conti[k] = static_cast<std::int64_t>(k * k + 1);
        c.albo.push_back({77, 1234, 1, 9, 400, 2, 17, true});
        const std::string t = c.scrivi();
        const auto r = Carriera::leggi(t);
        REQUIRE(r.has_value());
        CHECK(*r == c);
        for (std::size_t k = 0; k + 6 < t.size(); k += 31) { const auto q = Carriera::leggi(t.substr(0, k)); CHECK_FALSE(q.has_value()); }
        CHECK_FALSE(Carriera::leggi("altro 1\n").has_value());
    }
    TEST_CASE("la pagella premia chi lavora bene; una mappa propria rende poco e non riempie la raccolta") {
        auto piano = [](bool bene) {
            Mondo m = sala({{Tipo::guardia, {8.5f, 1.5f, 0}, 0}}, 5);
            m.esito = Esito::vinta, m.g.esperienza = 300, m.g.reperti = {4};
            if (!bene) m.g.subiti = 160, m.g.sparati = 100, m.g.a_segno = 8, m.notato = true;
            return m;
        };
        Carriera a, b, d;
        const Pagella pa = a.chiudi(piano(true), 40 * TIC, 1, 0, 0, false), pb = b.chiudi(piano(false), 900 * TIC, 1, 0, 0, false), pd = d.chiudi(piano(true), 40 * TIC, 3, 6, 6, true);
        CHECK(pa.punteggio > pb.punteggio);
        CHECK(pa.voto < pb.voto + (pa.voto == 'S' ? 26 : 0));
        CHECK(pa.totale > pb.totale);
        CHECK(a.pezzi[4] == 1);
        CHECK(a.conto(Conto::piani) == 1);
        CHECK(pd.totale <= 250);
        CHECK(d.pezzi[4] == 0);
        CHECK(d.conto(Conto::piani) == 0);
        CHECK(d.conto(Conto::disegnate) == 1);
        Carriera duro;
        CHECK(duro.chiudi(piano(true), 40 * TIC, 1, 0, 6, false).totale > pa.totale);       // il rigore si paga e paga
    }
    TEST_CASE("una notte vinta apre il rigore seguente; ogni rigore ha il suo prezzo") {
        Carriera c;
        CHECK(c.aperti() == 1);
        Spedizione n(3);
        n.stato = Spedizione::Stato::finita, n.riga = Spedizione::RIGHE, n.punti = 5000;
        CHECK(c.registra(n) == 0);
        CHECK(c.aperti() == 2);
        CHECK(c.conto(Conto::vinte) == 1);
        std::set<std::string> testi;
        for (int k = 0; k < Carriera::RIGORI; ++k) testi.insert(rigore(k).nome), testi.insert(rigore(k).testo);
        CHECK(testi.size() == 2u * Carriera::RIGORI);
        for (std::uint32_t k = 0; k < 30; ++k) { Spedizione q(k + 10); q.riga = 3, q.punti = static_cast<int>(k) * 100; c.registra(q); }
        CHECK(c.albo.size() == static_cast<std::size_t>(Carriera::ALBO));
        CHECK(std::is_sorted(c.albo.begin(), c.albo.end(), [](const Impresa& x, const Impresa& y) { return x.punti > y.punti; }));
    }
    TEST_CASE("abiti e reperti: tutti hanno nome, prezzo, testo e figura; la rarità sale con il valore") {
        Risorse r;
        for (const char* p : {"oggetti", "reperti"}) r.leggi(std::string(DATI) + "/serie/" + p + ".pak");
        r.colora(Palette::carica(std::string(DATI) + "/palette/fonderia.pal"));
        auto figura = [&](const std::string& n) { return r.trova("oggetto." + n) || r.trova("oggetto." + n + ".0") || r.trova(n); };
        std::set<std::string> nomi;
        for (int k = 0; k < REPERTI; ++k) {
            const Reperto& q = reperto(k);
            CHECK_MESSAGE(figura(std::string("r_") + q.sigla), q.sigla);
            CHECK(reperto_di(q.sigla) == k);
            CHECK(q.valore > 0);
            nomi.insert(q.nome);
        }
        CHECK(nomi.size() == static_cast<std::size_t>(REPERTI));
        CHECK(reperto_di("sedia") == -1);
        for (int s = 0; s < SERIE; ++s) { int quanto = 0; premio(s, quanto); CHECK(quanto > 0); }
        Caso c(3);
        std::array<double, 5> costo{};
        std::array<int, 5> quanti{};
        std::set<int> modelli;
        for (int k = 0; k < 4000; ++k) {
            const auto ra = static_cast<Rarita>(k % 5);
            const Indumento a = cuci(-1, ra, c);
            REQUIRE(a.c_e());
            CHECK_MESSAGE(figura(immagine(a)), immagine(a));
            CHECK_FALSE(nome(a).empty());
            CHECK_FALSE(effetti(a).empty());
            modelli.insert(a.modello), costo[static_cast<std::size_t>(a.rarita)] += prezzo(a), ++quanti[static_cast<std::size_t>(a.rarita)];
        }
        CHECK(modelli.size() == static_cast<std::size_t>(Indumento::MODELLI));
        for (std::size_t k = 1; k < 5; ++k) CHECK(costo[k] / quanti[k] > costo[k - 1] / quanti[k - 1]);
    }
}

TEST_SUITE("bozza") {
    TEST_CASE("ogni gesto si annulla e si ripete fino in fondo") {
        Bozza b(30, 24);
        std::vector<std::string> storia{b.mappa().scrivi()};
        auto segna = [&] { b.posa_penna(), storia.push_back(b.mappa().scrivi()); };
        Materiale m;
        b.gesto("scava"); CHECK(b.scava({3, 3, 8, 6}, m) == 48); segna();
        b.gesto("scava"), b.scava({12, 3, 8, 6}, m), segna();
        b.gesto("porta"); CHECK(b.passaggio(11, 5, Passaggio::porta)); segna();
        b.gesto("uscita"); CHECK(b.comando(20, 5, Uso::uscita)); segna();
        b.gesto("posa"); CHECK(b.posa("tavolo", 6.5f, 5.5f, 0) >= 0); segna();
        b.gesto("nemico"); CHECK(b.nemico({Tipo::ss, {15.5f, 5.5f, 0}, PI}) >= 0); segna();
        b.gesto("partenza"); CHECK(b.partenza(4.5f, 4.5f, 0)); segna();
        b.gesto("scala"); CHECK(b.scala({13, 7, 4, 1}, 1, 0.0f, 0.25f) > 0); segna();
        for (std::size_t k = storia.size() - 1; k-- > 0;) { REQUIRE(b.annulla()); CHECK(divario(b.mappa().scrivi(), storia[k]) == 0); }
        CHECK_FALSE(b.annulla());
        CHECK_FALSE(b.cambiata());                          // tornati all'inizio non c'è niente da salvare
        for (std::size_t k = 1; k < storia.size(); ++k) { REQUIRE(b.ripeti()); CHECK(divario(b.mappa().scrivi(), storia[k]) == 0); }
        CHECK_FALSE(b.ripeti());
        const Rapporto r = esamina(b.mappa());
        CHECK_MESSAGE(r.buona(), (r.difetti.empty() ? "" : r.difetti[0]));
    }
    TEST_CASE("quattro quarti di giro e due specchi riportano tutto dov'era") {
        const Mappa m = genera({42, 1, 0});
        const Bozza b(m);
        const Bozza::Ritaglio r = b.copia({2, 2, 18, 13});
        auto uguali = [](const Bozza::Ritaglio& x, const Bozza::Ritaglio& y) {
            if (x.w != y.w || x.h != y.h || x.celle != y.celle || x.oggetti.size() != y.oggetti.size() || x.posti.size() != y.posti.size() || x.luci.size() != y.luci.size()) return false;
            for (std::size_t k = 0; k < x.oggetti.size(); ++k) if (x.oggetti[k].tipo != y.oggetti[k].tipo || std::abs(x.oggetti[k].p.x - y.oggetti[k].p.x) + std::abs(x.oggetti[k].p.y - y.oggetti[k].p.y) + std::abs(std::remainder(x.oggetti[k].ang - y.oggetti[k].ang, 2 * PI)) > 0.01f) return false;
            return true;
        };
        CHECK(uguali(Bozza::ruota(Bozza::ruota(Bozza::ruota(Bozza::ruota(r)))), r));
        CHECK(uguali(Bozza::specchia(Bozza::specchia(r)), r));
        CHECK_FALSE(uguali(Bozza::ruota(r), r));
        CHECK(Bozza::ruota(r).w == r.h);
    }
    TEST_CASE("i gesti impossibili dicono perché e non toccano niente") {
        Bozza b(20, 16);
        const std::string prima = b.mappa().scrivi();
        CHECK_FALSE(b.passaggio(5, 5, Passaggio::porta));
        CHECK_FALSE(b.perche().empty());
        CHECK_FALSE(b.partenza(5.5f, 5.5f, 0));             // dentro la roccia
        CHECK(b.posa("tavolo", 5.5f, 5.5f, 0) < 0);
        CHECK(b.nemico({Tipo::guardia, {5.5f, 5.5f, 0}}) < 0);
        CHECK_FALSE(b.ridimensiona(20, 16, 0, 0));
        CHECK(b.mappa().scrivi() == prima);
        CHECK_FALSE(esamina(b.mappa()).buona());
        CHECK(b.ridimensiona(500, 3, 0, 0));                // fuori misura si ferma al limite
        CHECK(b.mappa().larghezza() == Bozza::MASSIMO);
        CHECK(b.mappa().altezza() == Bozza::MINIMO);
    }
    TEST_CASE("le dosi si sentono, e riempire una sala disegnata a mano dà una mappa che si gioca") {
        auto conta = [](int nemici, int tesori) {
            std::size_t n = 0, t = 0;
            for (std::uint32_t s = 1; s <= 4; ++s) {
                Richiesta r{s, 1, 0};
                r.dosi.nemici = nemici, r.dosi.tesori = tesori;
                const Mappa m = genera(r);
                n += m.posti.size();
                const Mondo w(m, 1);
                t += static_cast<std::size_t>(w.tesori);
            }
            return std::pair{n, t};
        };
        auto poco = std::async(std::launch::async, conta, 40, 40), giusto = std::async(std::launch::async, conta, 100, 100), tanto = std::async(std::launch::async, conta, 220, 260);
        const auto p = poco.get(), g = giusto.get(), t = tanto.get();
        CHECK(p.first < g.first);
        CHECK(g.first < t.first);
        CHECK(p.second <= g.second);
        CHECK(g.second < t.second);

        Bozza b(36, 26);
        Materiale m;
        b.scava({3, 3, 12, 9}, m), b.scava({16, 3, 14, 9}, m), b.scava({3, 13, 27, 4}, m);
        CHECK(b.passaggio(15, 7, Passaggio::porta));
        CHECK(b.passaggio(8, 12, Passaggio::porta));
        CHECK(b.passaggio(24, 12, Passaggio::arco));
        CHECK(b.comando(30, 14, Uso::uscita));
        CHECK(b.partenza(4.5f, 14.5f, 0));
        for (std::uint32_t s = 1; s <= 6; ++s) {
            Mappa q = b.mappa();
            REQUIRE(riempi(q, {s, -1, -1, static_cast<int>(s % 3), 2}));
            const Rapporto r = esamina(q);
            CAPTURE(s);
            CHECK_MESSAGE(r.buona(), (r.difetti.empty() ? "" : r.difetti[0]));
            CHECK(q.oggetti.size() > 25);
            CHECK(q.posti.size() > 2);
            Mondo w(q, s);
            w.invulnerabile = true;
            Pilota pil(s);
            while (w.esito == Esito::in_corso && w.tempo < 240 * TIC) w.tic(pil.decidi(w));
            CHECK(w.esito == Esito::vinta);
        }
    }
}

// Il mouse finto: preme, trascina, lascia, come farebbe una mano
struct Mano {
    Editor& e;
    const Scena& s;
    Tela& t;
    double ora = 0;
    int x = 400, y = 250;
    Editor::Chiede ultimo = Editor::Chiede::niente;
    void giro(Ingresso in) { in.x = x, in.y = y, ora += 0.05; const auto q = e.giro(t, s, in, ora); if (q != Editor::Chiede::niente) ultimo = q; }
    void fermo(int n) { for (int k = 0; k < n; ++k) giro({}); }
    void va(int a, int b) { x = a, y = b, giro({}); }
    void tira(int a, int b, int c, int d) {
        va(a, b);
        Ingresso i;
        i.sin = i.preme = true, giro(i), i.preme = false;
        for (int k = 1; k <= 6; ++k) x = a + (c - a) * k / 6, y = b + (d - b) * k / 6, giro(i);
        i.sin = false, i.lascia = true, giro(i), giro({});
    }
    void clic(int a, int b) { tira(a, b, a, b); }
    void tasto(int k, bool ctrl = false, bool maiusc = false) { Ingresso i; i.tasti.push_back(k), i.ctrl = ctrl, i.maiusc = maiusc, giro(std::move(i)); }
};

TEST_SUITE("editor") {
    TEST_CASE("col mouse si disegna una mappa intera, la si salva, la si riapre e la si gioca") {
        const std::string dir = (std::filesystem::temp_directory_path() / ("officina-prova-" + std::to_string(std::random_device{}()))).string();
        std::filesystem::create_directories(dir);
        const Scena s(DATI, Editor::prima(), 4);
        Tela t;
        Editor e(dir);
        CHECK_MESSAGE(esamina(Editor::prima()).buona(), "la mappa con cui si comincia si deve poter finire");
        e.comincia(Bozza(40, 32).mappa());
        Mano q{e, s, t};
        q.fermo(1);
        auto X = [](int c) { return 40 + c * 16 - (40 * 16 / 2 - 344) + 8; };
        auto Y = [](int c) { return 24 + c * 16 - (32 * 16 / 2 - 248) + 8; };
        e.strumento(Editor::sala);
        q.tira(X(3), Y(3), X(12), Y(9)), q.tira(X(14), Y(3), X(24), Y(9)), q.tira(X(3), Y(11), X(24), Y(13));
        CHECK_FALSE(e.bozza().mappa().at(5, 5).muro);
        CHECK(e.bozza().mappa().at(13, 5).muro);
        q.tasto('p'), q.clic(X(13), Y(6)), q.clic(X(7), Y(10)), q.clic(X(20), Y(10));
        CHECK_FALSE(e.bozza().mappa().at(13, 6).muro);
        q.tasto('k'), q.clic(X(25), Y(12));
        q.tasto('o'), q.clic(X(6), Y(6));
        q.tasto('n'), q.tira(X(20), Y(5), X(18), Y(5));
        q.tasto('b'), q.tira(X(5), Y(12), X(8), Y(12));
        CHECK(e.bozza().mappa().oggetti.size() == 1);
        REQUIRE(e.bozza().mappa().posti.size() == 1);
        CHECK(std::abs(std::remainder(e.bozza().mappa().posti[0].ang - PI, 2 * PI)) < 0.3f);       // guarda dove si è trascinato
        CHECK(esamina(e.bozza().mappa()).buona());
        const std::string intera = e.bozza().mappa().scrivi();
        for (int k = 0; k < 3; ++k) q.tasto('z', true);
        CHECK(e.bozza().mappa().scrivi() != intera);
        for (int k = 0; k < 3; ++k) q.tasto('y', true);
        CHECK(e.bozza().mappa().scrivi() == intera);

        CHECK(e.bozza().cambiata());
        q.tasto('s', true);
        CHECK_FALSE(e.bozza().cambiata());
        const std::string file = e.file();
        REQUIRE_FALSE(file.empty());
        CHECK(disegnate(dir).size() == 1);
        // un'altra mappa con lo stesso titolo non copre la prima
        e.comincia(e.bozza().mappa());
        CHECK(e.salva());
        CHECK(e.file() != file);
        CHECK(disegnate(dir).size() == 2);
        CHECK(e.apri(file));
        CHECK(e.bozza().mappa().scrivi() == intera);
        CHECK_FALSE(e.apri("non-esiste"));
        CHECK(e.bozza().mappa().scrivi() == intera);        // un'apertura fallita non porta via il lavoro

        q.tasto(t_f5);
        CHECK(q.ultimo == Editor::Chiede::prova);
        q.tasto(t_f6);
        CHECK(q.ultimo == Editor::Chiede::giro);
        Mondo m(Mappa::carica(dir + "/" + file + ".map"), 3);
        m.invulnerabile = true;
        Pilota p(3);
        while (m.esito == Esito::in_corso && m.tempo < 180 * TIC) m.tic(p.decidi(m));
        CHECK(m.esito == Esito::vinta);
        std::filesystem::remove_all(dir);
    }
    TEST_CASE("mani a caso su una mappa vera: niente si rompe, e annullando tutto si torna all'inizio") {
        const Mappa m = genera({8, 1, 2});
        const Scena s(DATI, m, 4);
        Tela t;
        for (std::uint32_t seme = 1; seme <= 3; ++seme) {
            Editor e("");
            e.comincia(m);
            Mano q{e, s, t};
            Caso c(seme);
            const std::string prima = e.bozza().mappa().scrivi();
            for (int k = 0; k < 160; ++k) {
                e.strumento(static_cast<Editor::Strumento>(c.fino(Editor::STRUMENTI)));
                const int a = 44 + c.fino(680), b = 30 + c.fino(480);
                if (c.fino(3)) q.tira(a, b, std::clamp(a + c.fino(160) - 80, 44, 720), std::clamp(b + c.fino(160) - 80, 30, 510)); else q.clic(740 + c.fino(210), 50 + c.fino(380));
                if (c.fino(6) == 0) q.tasto("xrcv"[c.fino(4)], c.fino(2) != 0);
                if (k % 40 == 0) e.scala(8 << c.fino(3));
            }
            const std::string dopo = e.bozza().mappa().scrivi();
            CHECK(dopo != prima);
            CHECK(Mappa::leggi(dopo).scrivi() == dopo);     // ciò che esce dall'editor si può sempre rileggere
            const Mondo w(e.bozza().mappa(), seme);
            CHECK(w.esito == Esito::in_corso);
            Bozza b = e.bozza();
            int passi = 0;
            while (b.annulla()) ++passi;
            CHECK(passi > 20);
            if (passi < 200) CHECK(b.mappa().scrivi() == prima);
        }
    }
}
