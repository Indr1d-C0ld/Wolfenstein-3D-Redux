// La vita del complesso: chi mangia, chi dorme, chi parla; ciò che si sente e ciò che se ne ricava; il copione, anche quello delle mod.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>

#include "doctest/doctest.h"
#include "cartella.hpp"
#include "mod.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
const std::string dati = DATI;
std::string testo(const std::string& f) { std::ifstream i(f, std::ios::binary); std::ostringstream s; s << i.rdbuf(); return s.str(); }
struct Col_copione { Copione prima = copione(); Col_copione() { Copione c; leggi_voci(testo(dati + "/voci.txt"), c); copione(std::move(c)); } ~Col_copione() { copione(prima); } };
// Una mensa, e una stanzetta accanto senza porta: chi entra sta dietro il muro
Mappa mensa(bool quieta = false) {
    return Mappa::leggi(std::string(quieta ? "quieta\n" : "") + R"(cella # muro lato=mattone alto=mattone
cella . f=0 c=1.4 lato=mattone pav=pavimento
sala mensa 8 1 12 8
sala deposito 1 1 6 8
partenza 2.5 2.5 0
pianta
#####################
#......#............#
#......#............#
#......#............#
#......#............#
#......#............#
#...................#
#......#............#
#......#............#
#####################
fine
)");
}
Mondo mondo(std::initializer_list<Oggetto> cose, std::initializer_list<Posto> chi, bool quieta = false) {
    Mappa m = mensa(quieta);
    m.oggetti.assign(cose), m.posti.assign(chi);
    Mondo w(m, 7, static_cast<int>(chi.size()));
    w.invulnerabile = true;
    return w;
}
void aspetta(Mondo& m, int tic) { for (int k = 0; k < tic; ++k) m.tic({}); }
int trova(const Mondo& m, const std::string& n) { for (std::size_t i = 0; i < m.cose.size(); ++i) if (m.cose[i].nome == n) return static_cast<int>(i); return -1; }
float lontano(const Punto& a, const Punto& b) { return std::hypot(a.x - b.x, a.y - b.y); }
int quanti_occupati(const Mondo& m) { return static_cast<int>(std::count_if(m.guardie.begin(), m.guardie.end(), [](const Guardia& a) { return a.turno.fa != Faccenda::nessuna; })); }
// Due di guardia che si mettono a parlare adesso, uno davanti all'altro
Mondo coppia() {
    Mondo m = mondo({}, {{Tipo::guardia, {8.6f, 7.6f, 0}, 0}, {Tipo::guardia, {9.4f, 7.6f, 0}, 3.14f}});
    m.tic({});
    m.colloqui.clear();
    for (int k = 0; k < 2; ++k) {
        Turno& t = m.guardie[static_cast<std::size_t>(k)].turno;
        t = {}, t.attivo = true, t.fa = Faccenda::parla, t.con = 1 - k, t.resta = 300 * TIC, t.posto = m.guardie[static_cast<std::size_t>(k)].p, t.guardia = t.posto, t.verso = k ? 3.14f : 0;
    }
    m.colloqui.push_back({0, 1, -1, {}, 0, 0, 0, false, -1, {}, false});
    return m;
}
}  // namespace

TEST_SUITE("vita") {
    TEST_CASE("i dialoghi d'esempio delle due guide si leggono senza avvisi") {
        for (const char* guida : {"MOD.md", "MODDING.md"}) {
            const std::string g = testo(dati + "/../docs/" + guida);
            const auto da = g.find("[ozio caffe]"), a = g.find("~~~", da);
            REQUIRE(da != g.npos);
            Copione c;
            CHECK(leggi_voci(g.substr(da, a - da), c).empty());
            CHECK(c.dialoghi.size() == 2);
        }
    }
    TEST_CASE("il copione del gioco si legge senza un avviso, ha tutti gli argomenti, e ogni riga sta nei sottotitoli") {
        Copione c;
        const auto guai = leggi_voci(testo(dati + "/voci.txt"), c);
        CAPTURE(guai.empty() ? "" : guai.front());
        CHECK(guai.empty());
        CHECK(c.dialoghi.size() == 104);
        std::set<std::string> sigle;
        const std::vector<std::pair<std::string, std::string>> cose = {{"chi", "Schwarzenberger"}, {"colore", "d'argento"}, {"dove", "nel laboratorio di chimica"}, {"capo", "il primario Weissmann"}, {"quale", "Il documento"}, {"ora", "le tre e mezza"}};
        for (const Dialogo& d : c.dialoghi) {
            CAPTURE(d.sigla);
            CHECK(sigle.insert(d.sigla).second);
            CHECK(!d.righe.empty());
            CHECK(std::any_of(d.righe.begin(), d.righe.end(), [](const Dialogo::Riga& r) { return r.svela; }) == notizia(d.di));
            for (const Dialogo::Riga& r : d.righe) {
                const std::string s = riempi(r.testo, cose);
                CHECK(s.find('{') == s.npos);               // nessun segnaposto che non esiste
                CHECK(s.size() < 170);
                CHECK(durata(s) >= TIC);
            }
        }
        for (int a = 0; a < static_cast<int>(Argomento::QUANTI); ++a) CHECK_MESSAGE(c.quanti(static_cast<Argomento>(a)) >= 3, nome(static_cast<Argomento>(a)));
    }
    TEST_CASE("un copione sbagliato si legge lo stesso, e ogni riga che non va viene detta") {
        Copione c;
        const auto g = leggi_voci("[ozio uno]\nA: Freddo.\nB: Sì.\n[pippo due]\nA: niente\n[chiave tre]\nA: Una chiave.\n[ozio quattro]\nC: chi sono?\n[ozio uno]\nA: Caldo.\n", c, "mia/voci.txt");
        CHECK(g.size() >= 3);
        for (const std::string& s : g) CHECK(s.rfind("mia/voci.txt, riga ", 0) == 0);
        REQUIRE(c.quale("ozio uno") >= 0);
        CHECK(c.dialoghi[static_cast<std::size_t>(c.quale("ozio uno"))].righe.size() == 1);       // l'ultimo con quella sigla vince
        CHECK(c.quale("chiave tre") == -1);
        // e byte a caso non fanno danni
        unsigned r = 11;
        const std::string buono = testo(dati + "/voci.txt");
        for (int giro = 0; giro < 60; ++giro) {
            std::string s = buono.substr(0, 6000);
            for (int k = 0; k < 40; ++k) r = r * 1103515245u + 12345u, s[(r >> 8) % s.size()] = static_cast<char>(r >> 24);
            Copione q;
            CHECK(leggi_voci(s, q).size() <= 13);
        }
    }
    TEST_CASE("in un piano vero c'è chi fa altro: nessuno sopra un altro, nessuno in un muro, e la stessa notte è sempre la stessa") {
        int visti = 0;
        std::set<Faccenda> quali;
        for (const std::uint32_t seme : {3u, 14u, 27u, 41u}) {
            const Mappa q = genera({seme, 2, 1});
            Mondo a(q, seme, 7), b(q, seme, 7);
            for (int s = 0; s < 40; ++s) {
                aspetta(a, TIC), aspetta(b, TIC);
                visti += quanti_occupati(a);
                for (std::size_t i = 0; i < a.guardie.size(); ++i) {
                    const Guardia& x = a.guardie[i];
                    CHECK(x.p.x == b.guardie[i].p.x); CHECK(x.turno.fa == b.guardie[i].turno.fa);
                    if (x.turno.fa == Faccenda::nessuna || !x.viva()) continue;
                    quali.insert(x.turno.fa);
                    CHECK_FALSE(a.mappa().at(static_cast<int>(x.p.x), static_cast<int>(x.p.y)).muro);
                    for (std::size_t k = 0; k < i; ++k) if (a.guardie[k].viva() && a.guardie[k].turno.fa != Faccenda::nessuna && std::abs(a.guardie[k].p.z - x.p.z) < 0.4f) CHECK(lontano(a.guardie[k].p, x.p) > 0.25f);
                }
            }
        }
        CHECK(visti > 200);
        CHECK(quali.size() >= 6);
    }
    TEST_CASE("senza sale, o con «quieta», ognuno resta al suo posto; e «quieta» si scrive e si rilegge") {
        const Mappa q = mensa(true);
        CHECK(q.quieta);
        CHECK(Mappa::leggi(q.scrivi()).quieta);
        CHECK(mensa().scrivi().find("quieta") == std::string::npos);
        Mondo m = mondo({{"tavola", {14.5f, 3.5f, 0}, 0}, {"branda", {18.5f, 2.5f, 0}, 0}}, {{Tipo::guardia, {12.5f, 7.5f, 0}, 0}, {Tipo::guardia, {16.5f, 7.5f, 0}, 0}}, true);
        for (int s = 0; s < 60; ++s) { aspetta(m, TIC); CHECK(quanti_occupati(m) == 0); }
        const Regole prima = in_vigore();
        Regole r = prima;
        r.vita[Regole::pause] = 0;
        in_vigore(r);
        Mondo n = mondo({{"tavola", {14.5f, 3.5f, 0}, 0}}, {{Tipo::guardia, {12.5f, 7.5f, 0}, 0}, {Tipo::guardia, {16.5f, 7.5f, 0}, 0}});
        for (int s = 0; s < 60; ++s) { aspetta(n, TIC); CHECK(quanti_occupati(n) == 0); }
        in_vigore(prima);
    }
    TEST_CASE("le regole distinguono la vita del complesso da quella di un nemico, e si riscrivono uguali") {
        Regole r = in_vigore();
        const Regole prima = r;
        const auto e = applica(r, "nemico guardia\n  vita 45\nvita\n  pause 70\n  sonno 200\nnemico ss\n  vita 90\n");
        CHECK(e.guai.empty());
        CHECK(e.cambiate >= 4);
        CHECK(r.nemici[0].vita == 45);
        CHECK(r.nemici[1].vita == 90);
        CHECK(r.vita[Regole::pause] == 70);
        CHECK(r.vita[Regole::sonno] == 200);
        CHECK(r.vita[Regole::parole] == prima.vita[Regole::parole]);
        CHECK_FALSE(applica(r, "vita\n  pause 91\n").guai.empty());
    }
    TEST_CASE("due parlano, chi si avvicina non visto sente tutto, impara la notizia e il fascicolo se ne ricorda") {
        const Col_copione col;
        int imparate = 0;
        for (std::uint32_t giro = 0; giro < 6; ++giro) {
            Mondo m = coppia();
            m.g.p = {5.5f, 7.6f, 0}, m.g.ang = 0;           // dietro il muro
            for (std::uint32_t k = 0; k < giro * 5; ++k) m.tic({});
            for (int k = 0; k < 90 * TIC && m.g.ascoltate == 0; ++k) m.tic({});
            CHECK(m.g.ascoltate == 1);
            REQUIRE(m.udite.size() == 1);
            CHECK(copione().quale(m.udite[0]) >= 0);
            CHECK(m.g.meriti[Merito::ascolto] >= 1);
            imparate += static_cast<int>(m.note.size());
            Carriera c;
            Pagella p = c.chiudi(m, m.tempo, 1, 0, 0, false);
            CHECK(c.voci == m.udite);
            CHECK(c.conto(Conto::ascoltate) == 1);
            CHECK_FALSE(c.sente(m.udite[0]));
            const auto r = Carriera::leggi(c.scrivi());
            REQUIRE(r.has_value());
            CHECK(r->voci == c.voci);
        }
        CHECK(imparate == 0);                               // qui non c'è niente di vero da dire: né chiavi, né casse, né segreti
    }
    TEST_CASE("chi è lontano, o chi li mette in allarme, non sente niente") {
        const Col_copione col;
        Mondo m = coppia();
        m.g.p = {1.5f, 1.5f, 0};                            // a più di nove passi
        aspetta(m, 20 * TIC);
        CHECK(m.ascoltato() == nullptr);
        CHECK(m.g.ascoltate == 0);
        m.g.p = {5.5f, 7.6f, 0};
        for (int k = 0; k < 20 * TIC && !m.ascoltato(); ++k) m.tic({});
        REQUIRE(m.ascoltato() != nullptr);
        for (Guardia& a : m.guardie) a.allertata = true, a.fase = Fase::indaga;
        aspetta(m, 3);
        CHECK(m.ascoltato() == nullptr);
        CHECK(m.colloqui.empty());
        CHECK(m.g.ascoltate == 0);
    }
    TEST_CASE("una lampada spenta a mano: qualcuno viene a riaccenderla, e torna la luce di prima") {
        Mappa q = mensa();
        q.oggetti = {{"piantana", {14.5f, 4.5f, 0}, 0}};
        q.posti = {{Tipo::guardia, {11.5f, 2.5f, 0}, 0}};
        q.luci.push_back({{14.5f, 4.5f, 1.0f}, 1, 0.9f, 0.7f, 6, Gruppo::fissa});
        Mondo m(q, 7, 1);
        m.invulnerabile = true;
        m.tic({});
        const int k = trova(m, "piantana");
        REQUIRE(k >= 0);
        const float era = m.mappa().luci[0].r;
        Turno& t = m.guardie[0].turno;
        t.fa = t.va = Faccenda::nessuna, t.cosa = -1, t.servizio = 999 * TIC;
        m.g.p = {14.0f, 4.5f, 0}, m.g.ang = 0;
        Comandi e;
        e.usa = true;
        m.tic(e);
        REQUIRE(m.cose[static_cast<std::size_t>(k)].rotta);
        CHECK(m.spenta_a_mano(static_cast<std::size_t>(k)));
        CHECK(m.mappa().luci[0].r < era);
        CHECK(m.al_buio() == 1);
        m.g.p = {2.5f, 1.5f, 0};                            // e ci si nasconde nell'altra stanza
        for (Guardia& a : m.guardie) a.allertata = false, a.sospetto = 0, a.fase = Fase::ronda;
        bool visto = false;
        for (int q_ = 0; q_ < 60 * TIC && m.cose[static_cast<std::size_t>(k)].rotta; ++q_) m.tic({}), visto = visto || m.guardie[0].turno.fa == Faccenda::riaccende;
        CHECK(visto);
        CHECK_FALSE(m.cose[static_cast<std::size_t>(k)].rotta);
        CHECK_FALSE(m.spenta_a_mano(static_cast<std::size_t>(k)));
        CHECK(m.mappa().luci[0].r == doctest::Approx(era));
        CHECK(m.al_buio() == 0);
    }
    TEST_CASE("ogni gesto ha la sua figura, per tutti e in tutte le viste") {
        Risorse r;
        for (const char* s : FILE_SERIE) r.leggi(dati + "/serie/" + s);
        std::set<std::string> nomi;
        for (const std::string& n : r.nomi()) nomi.insert(n);
        for (const Tipo tipo : {Tipo::guardia, Tipo::ss, Tipo::ufficiale})
            for (const char* cosa : {"", "tavola", "tavolo", "panca", "branda"})
                for (int f = 1; f < static_cast<int>(Faccenda::QUANTE); ++f) {
                    if ((f == static_cast<int>(Faccenda::dorme)) != (std::string(cosa) == "branda")) continue;
                    Mondo m = *cosa ? mondo({{cosa, {14.5f, 4.5f, 0}, 0}}, {{tipo, {11.5f, 2.5f, 0}, 0}}) : mondo({}, {{tipo, {11.5f, 2.5f, 0}, 0}});
                    Guardia& a = m.guardie[0];
                    a.turno.fa = static_cast<Faccenda>(f), a.turno.cosa = *cosa ? trova(m, cosa) : -1;
                    for (int t = 0; t < 2000; t += 37) {
                        m.tempo = t;
                        const std::string n = figura_faccenda(m, 0);
                        if (n.empty() || n.ends_with("fermo")) continue;
                        CAPTURE(n);
                        const int viste = n.find("letto") != n.npos ? 16 : 8;
                        for (int v = 0; v < 16; v += 16 / viste) REQUIRE(nomi.contains(n + "." + std::to_string(v)));
                    }
                }
        for (const char* n : {"oggetto.tavola0", "oggetto.tavola1", "oggetto.tavola2", "oggetto.cane_cuccia0", "oggetto.cane_cuccia1"})
            CHECK_MESSAGE(std::any_of(nomi.begin(), nomi.end(), [&](const std::string& s) { return s.rfind(n, 0) == 0; }), n);
    }
    TEST_CASE("i sottotitoli e la pagina delle voci si disegnano, vuoti e pieni") {
        const Col_copione col;
        Mondo m = coppia();
        m.g.p = {5.5f, 7.6f, 0};
        for (int k = 0; k < 30 * TIC && !m.ascoltato(); ++k) m.tic({});
        REQUIRE(m.ascoltato() != nullptr);
        Scena s(dati, m.mappa(), 2);
        Carriera c;
        CHECK(Scena::raccolte(c).empty());
        { Tela t; s.fascicolo(t, c, Scena::fg_voci, 0, false); }
        for (const Dialogo& d : copione().dialoghi) CHECK(c.sente(d.sigla));
        CHECK(c.sente("ozio di una mod che non c'è più"));  // resta nel profilo, ma non si mostra
        const auto v = Scena::raccolte(c);
        CHECK(v.size() == copione().dialoghi.size());
        CHECK(std::set<int>(v.begin(), v.end()).size() == v.size());
        for (int k = 0; k < static_cast<int>(v.size()); k += 9) { Tela t; s.fascicolo(t, c, Scena::fg_voci, k, false); }
        { Tela t; s.fascicolo(t, c, Scena::fg_voci, static_cast<int>(v.size()) - 1, false); }
    }
    TEST_CASE("una mod aggiunge dialoghi e ne cambia; quelli sbagliati si dicono, e spenta la mod torna tutto com'era") {
        const Copione prima = copione();
        const Cartella c("voci");
        c.metti("mod/ciarle/mod.txt", std::string("nome Ciarle\n"));
        c.metti("mod/ciarle/voci.txt", std::string("[ozio mia]\nA: Prova.\nB: Riuscita.\n[leva cigola]\nA: E la leva?\nB* {dove}, credo.\n[boh]\nA: no\n"));
        Officina_mod o(c.s("mod"), "", c.s("mod.txt"), "9.9");
        REQUIRE(o.tutte().size() == 1);
        CHECK(o.tutte()[0].voci == 3);
        CHECK_FALSE(o.tutte()[0].rotta);
        if (!o.tutte()[0].accesa) REQUIRE(o.cambia(0));
        const auto q = o.prepara();
        CHECK_FALSE(q->cambia_regole);                      // le parole non sono regole: la carriera resta quella
        CHECK(q->voci.dialoghi.size() == 2);
        CHECK(!o.tutte()[0].guai.empty());
        CHECK(usa_voci(dati, *q).empty());
        CHECK(copione().quale("ozio mia") >= 0);
        CHECK(copione().dialoghi.size() == 105);
        CHECK(usa_voci(dati, Coperte{}).empty());
        CHECK(copione().dialoghi.size() == 104);
        CHECK(copione().quale("ozio mia") == -1);
        CHECK(usa_voci(c.s("vuota"), Coperte{}).size() == 1);         // senza il file del gioco si va avanti
        CHECK(!copione().dialoghi.empty());
        copione(prima);
        const auto g = materiali(dati);
        const auto k = std::find_if(g.begin(), g.end(), [](const Raccolta_m& r) { return r.nome == "voci"; });
        REQUIRE(k != g.end());
        CHECK(copia(dati, *k, c.s("copiate")) == 1);
        CHECK(testo(c.s("copiate/voci.txt")) == testo(dati + "/voci.txt"));
    }
}
