// I file sbagliati: mappe scritte male, salvataggi che non si leggono, mod che fanno cadere il gioco
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "doctest/doctest.h"
#include "archivio.hpp"
#include "cartella.hpp"
#include "grafica/squadra.hpp"
#include "impostazioni.hpp"
#include "mod.hpp"
#include "nucleo/angoli.hpp"
#include "nucleo/bozza.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mappa.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
const std::string dati = DATI;
const std::string SANA =
    "titolo Prova\n"                                        // 1
    "cella # muro lato=mattone alto=mattone\n"              // 2
    "cella . f=0 c=1.5 pav=pavimento sof=soffitto\n"        // 3
    "partenza 2.5 2.5 0\n"                                  // 4
    "luce 2.5 2.5 0.9 1 1 1 5 fissa\n"                      // 5
    "oggetto barile 4.5 4.5 0 90\n"                         // 6
    "nemico guardia 5.5 5.5 0 180 6.5 5.5 0 5.5 6.5 0\n"    // 7
    "chi 1 Otto\n"                                          // 8
    "sala cucina 1 1 6 6\n"                                 // 9
    "vista prima 2.5 2.5 0 0 0\n"                           // 10
    "presidio 3\n"                                          // 11
    "pianta\n"                                              // 12
    "########\n#......#\n#......#\n#......#\n#......#\n#......#\n#......#\n########\nfine\n";
std::string con(std::string t, const std::string& a, const std::string& b) {
    const auto k = t.find(a);
    if (k == t.npos) throw std::logic_error("manca " + a);
    return t.replace(k, a.size(), b);
}
std::string perche(const std::string& t) { try { Mappa::leggi(t); } catch (const std::runtime_error& e) { return e.what(); } return ""; }
std::string testo_di(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
}  // namespace

TEST_SUITE_BEGIN("guasti");

TEST_CASE("una mappa guasta si rifiuta, e si dice a che riga") {
    REQUIRE(perche(SANA) == "");
    struct Caso { const char *a, *b; int riga; const char* dice; };
    for (const Caso& c : {
             Caso{"cella # muro lato=mattone alto=mattone", "cella", 2, "sigla"}, {"f=0", "f=ciao", 3, "numero"}, {"f=0", "f=0,5", 3, "punto"}, {"c=1.5", "c=inf", 3, "numero"}, {"c=1.5", "c=nan", 3, "numero"}, {"c=1.5", "c=1e30", 3, "misura"},
             {"c=1.5", "c=1.5 volta=z rialzo=0.3", 3, "x o y"}, {"c=1.5", "c=1.5 ringhiera=q", 3, "ringhiera"}, {"partenza 2.5 2.5 0", "partenza 500 500 0", 4, "fuori"}, {"partenza 2.5 2.5 0", "partenza -1 2.5 0", 4, "fuori"},
             {"partenza 2.5 2.5 0", "partenza 2.5", 4, "manca"}, {"partenza 2.5 2.5 0", "partenza 2.5 2.5 1e30", 4, "misura"}, {"1 1 1 5 fissa", "1 1 1 1e9 fissa", 5, "misura"}, {"1 1 1 5 fissa", "1 1 1 5", 5, "manca"},
             {"barile 4.5 4.5", "barile 4.5 8", 6, "fuori"}, {"barile 4.5 4.5 0 90", "barile 4.5", 6, "manca"}, {"guardia 5.5 5.5", "guardia 900 900", 7, "fuori"}, {"6.5 5.5 0 5.5 6.5 0", "6.5 5.5 0 5.5", 7, "manca"},
             {"6.5 5.5 0 5.5 6.5 0", "6.5 5.5 0 5.5 -6.5 0", 7, "ronda"}, {"nemico guardia", "nemico drago", 7, "drago"}, {"chi 1", "chi 2000000000", 8, "grado"}, {"chi 1", "chi -5", 8, "grado"}, {"vista prima 2.5 2.5", "vista prima 2.5 99", 10, "vista"},
             {"presidio 3", "presidio 2147483647", 11, "presidio"}, {"presidio 3", "presidio 99999999999999", 11, "presidio"}, {"presidio 3", "presidio 2.5", 11, "intero"}, {"presidio 3", "presidi 3", 11, "sconosciuta"},
             {"#......#\n", "\n", 14, "larga"}, {"#......#\n", "#.....#\n", 14, "larga"}, {"#......#\n", "#..?...#\n", 14, "legenda"}, {"pianta\n########\n", "pianta\n\n", 13, "128"}}) {
        CAPTURE(c.a); CAPTURE(c.b);
        const std::string s = perche(con(SANA, c.a, c.b));
        CAPTURE(s);
        CHECK(s.starts_with("riga " + std::to_string(c.riga) + ": "));
        CHECK(s.find(c.dice) != s.npos);
    }
    CHECK(perche("").find("pianta") != std::string::npos);
    CHECK(perche(con(SANA, "partenza 2.5 2.5 0\n", "")).find("partenza") != std::string::npos);
    const std::string testa = SANA.substr(0, SANA.find("titolo")) + "cella # muro\ncella . c=1\npartenza 1.5 1.5\npianta\n", riga(129, '.');
    CHECK(perche(testa + "##\n##\n##\nfine\n").find("128") != std::string::npos);
    CHECK(perche(testa + riga + "\n" + riga + "\n" + riga + "\nfine\n").find("128") != std::string::npos);
    std::string alta = testa;
    for (int k = 0; k < 129; ++k) alta += "....\n";
    CHECK(perche(alta + "fine\n").find("128") != std::string::npos);
    std::string tanti;
    for (int k = 0; k < 10001; ++k) tanti += "oggetto barile 4.5 4.5 0\n";
    CHECK(perche(con(SANA, "presidio 3\n", tanti)).find("troppe") != std::string::npos);
}

TEST_CASE("ciò che è scritto in modo strano ma si capisce si legge") {
    const std::string buona = Mappa::leggi(SANA).scrivi();
    std::string finestre;                                   // il Blocco note: segno d'inizio e fine riga di Windows
    for (const char c : SANA) { if (c == '\n') finestre += '\r'; finestre += c; }
    CHECK(Mappa::leggi(finestre).scrivi() == buona);
    CHECK(Mappa::leggi("\xef\xbb\xbf" + finestre).scrivi() == buona);
    CHECK(Mappa::leggi(con(SANA, "2.5 2.5 0\n", "+2.5 2.5 +0\n")).scrivi() == buona);
    CHECK(Mappa::leggi(con(SANA, "barile 4.5 4.5 0 90", "barile 4.5 4.5 0 3690")).oggetti[0].ang == doctest::Approx(1.5708f));      // tanti giri interi sono un giro solo
    CHECK(Mappa::leggi(con(SANA, "barile 4.5 4.5 0 90", "barile 4.5 4.5 0")).oggetti[0].ang == 0);
    const Mappa piana = Mappa::leggi(con(SANA, "c=1.5", "c=1.5 volta=x"));      // un arco che non sale: niente divisioni per zero
    CHECK(piana.at(2, 2).volta == Cella::piana);
    CHECK(Mappa::leggi(con(SANA, "luce 2.5 2.5", "luce -4 90")).luci.size() == 1);      // una luce fuori dalla pianta non fa danni a nessuno
    CHECK(Mappa::leggi(con(SANA, "vista prima 2.5 2.5 0 0 0", "vista prima 2.5 2.5 0")).viste.size() == 1);
    const Mappa taglio = Mappa::leggi(con(SANA, "cucina 1 1 6 6", "cucina -3 5 40 40"));      // una sala a cavallo del bordo
    REQUIRE(taglio.sale.size() == 1);
    CHECK(taglio.sale[0].x == 0); CHECK(taglio.sale[0].y == 5); CHECK(taglio.sale[0].w == 8); CHECK(taglio.sale[0].h == 3);
}

TEST_CASE("le mappe del gioco, quelle generate e le più grandi dell'editor si rileggono uguali") {
    int lette = 0;
    for (const fs::path& dove : {fs::path(dati) / "mappe", fs::path(dati) / "mod"})
        for (const auto& q : fs::recursive_directory_iterator(dove))
            if (q.path().extension() == ".map") {
                CAPTURE(q.path().string());
                const std::string s = Mappa::carica(q.path().string()).scrivi();
                CHECK(Mappa::leggi(s).scrivi() == s);
                ++lette;
            }
    CHECK(lette >= 3);
    for (std::uint32_t seme = 1; seme <= 10; ++seme) {
        const std::string s = genera({seme, 1 + static_cast<int>(seme % 3), static_cast<int>(seme % 5)}).scrivi();
        CHECK(Mappa::leggi(s).scrivi() == s);
    }
    Bozza b(Bozza::MASSIMO, Bozza::MASSIMO);
    b.scava({1, 1, Bozza::MASSIMO - 2, Bozza::MASSIMO - 2}, Materiale{});
    CHECK(Mappa::leggi(b.mappa().scrivi()).scrivi() == b.mappa().scrivi());
}

TEST_CASE("righe cambiate a caso: la mappa si rifiuta oppure si gioca, senza cadere e senza fermarsi") {
    std::vector<std::string> righe;
    { std::istringstream f(testo_di(dati + "/mappe/addestramento.map")); for (std::string r; std::getline(f, r);) righe.push_back(r); }
    const auto pianta = static_cast<std::uint32_t>(std::find(righe.begin(), righe.end(), "pianta") - righe.begin());
    REQUIRE(pianta < righe.size());
    std::uint32_t r = 11;
    auto caso = [&r](std::size_t n) { r = r * 1103515245u + 12345u; return (r >> 8) % static_cast<std::uint32_t>(n); };
    constexpr const char* STRANI[] = {"1e30", "-1", "0", "900", "nan", "inf", "2147483647", "-2147483648", "0.0001", "99999", "x", ""};
    int rifiutate = 0, giocate = 0;
    for (int giro = 0; giro < 240; ++giro) {
        std::vector<std::string> v = righe;
        for (std::uint32_t k = 0; k <= caso(2); ++k) {
            std::string& s = v[caso(pianta)];
            if (caso(8) == 0) { s = s.substr(0, caso(s.size() + 1)); continue; }
            std::vector<std::size_t> inizi;
            for (std::size_t i = 0; i < s.size(); ++i) if (s[i] == ' ' || s[i] == '=') inizi.push_back(i + 1);
            if (inizi.empty()) continue;
            const std::size_t da = inizi[caso(inizi.size())], a = std::min(s.find(' ', da), s.size());
            s.replace(da, a - da, STRANI[caso(std::size(STRANI))]);
        }
        std::string t;
        for (const std::string& s : v) t += s + "\n";
        try {
            Mondo m(Mappa::leggi(t), 3);
            Pilota p(5);
            for (int k = 0; k < 40; ++k) m.tic(p.decidi(m));
            CHECK(std::isfinite(m.g.p.x));
            ++giocate;
        } catch (const std::runtime_error&) { ++rifiutate; }
    }
    CHECK(rifiutate > 40);
    CHECK(giocate > 20);
}

TEST_CASE("un angolo smisurato torna fra -PI e PI, e subito") {
    constexpr float PI = 3.14159265358979f;
    for (const float a : {1e30f, -1e30f, 1e9f, 64.0f, -64.0f, 100.0f, 3.2f, -3.2f, 0.0f}) { CAPTURE(a); CHECK(std::abs(giro(a)) <= PI + 1e-5f); }
    CHECK(giro(100.0f) == doctest::Approx(100.0f - 32 * PI).epsilon(0.001));
    CHECK(giro(1.25f) == 1.25f);
    CHECK(giro(std::numeric_limits<float>::infinity()) == 0);
    CHECK(giro(std::numeric_limits<float>::quiet_NaN()) == 0);
}

TEST_CASE("un salvataggio che non si legge si mette da parte, e non si copre mai") {
    const Cartella c("archivio");
    const std::string file = c.s("notte.txt");
    std::optional<Spedizione> notte;
    auto capisce = [&](const std::string& s) { return (notte = Spedizione::leggi(s)).has_value(); };
    Archivio a;
    CHECK(a.leggi(file, capisce) == Archivio::Esito::manca);
    const std::string buona = Spedizione(77).scrivi(), rotta = buona.substr(0, 300), futura = con(buona, "officina-spedizione ", "officina-spedizione 9");
    CHECK(a.scrivi(file, buona) == "");
    CHECK(a.leggi(file, capisce) == Archivio::Esito::letto);
    CHECK(notte->seme == 77);
    int k = 0;
    for (const std::string& s : {rotta, futura, std::string()}) {      // troncata, di una versione che verrà, vuota
        c.metti("notte.txt", s);
        CHECK(a.leggi(file, capisce) == Archivio::Esito::da_parte);
        CHECK(!fs::exists(file));
        CHECK(testo_di(file + ".illeggibile" + (++k > 1 ? "-" + std::to_string(k) : "")) == s);
        CHECK(a.scrivi(file, buona) == "");
        CHECK(testo_di(file) == buona);
    }
    CHECK(testo_di(file + ".illeggibile") == rotta);        // la prima è ancora lì
    // un lettore che lancia un'eccezione non ferma l'avvio
    CHECK(a.leggi(file, [](const std::string&) -> bool { throw std::runtime_error("no"); }) == Archivio::Esito::da_parte);
    // la carriera segue la stessa strada
    c.metti("profilo.txt", "officina-carriera 1\nesperienza 5\n");
    CHECK(a.leggi(c.s("profilo.txt"), [](const std::string& s) { return Carriera::leggi(s).has_value(); }) == Archivio::Esito::da_parte);
    CHECK(testo_di(c.s("profilo.txt.illeggibile")).starts_with("officina-carriera"));
}

TEST_CASE("un salvataggio che c'è ma non si apre resta dov'è finché non c'è da scrivere") {
    const Cartella c("chiuso");
    const auto mai = [](const std::string&) { return false; };
    const std::string file = c.s("notte.txt");
    fs::create_directories(file);                           // una cartella con quel nome: esiste, e non si legge su nessun sistema
    Archivio a;
    CHECK(a.leggi(file, mai) == Archivio::Esito::chiuso);
    CHECK(fs::is_directory(file));
    a.togli(file);
    CHECK(fs::is_directory(file));
    CHECK(a.scrivi(file, "nuova") == "");
    CHECK(testo_di(file) == "nuova");
    CHECK(fs::is_directory(file + ".illeggibile"));
    // non si riesce a spostarlo: allora non si scrive, e lo si dice
    const std::string pieno = c.s("pieno.txt");
    c.metti("pieno.txt", "preziosa"), c.metti("pieno.txt.illeggibile", "");
    for (int k = 2; k <= 999; ++k) c.metti("pieno.txt.illeggibile-" + std::to_string(k), "");
    CHECK(a.leggi(pieno, mai) == Archivio::Esito::chiuso);
    CHECK(a.scrivi(pieno, "nuova") != "");
    a.togli(pieno);
    CHECK(testo_di(pieno) == "preziosa");
    fs::remove(c.p / "pieno.txt.illeggibile-500");          // appena c'è posto, si sposta e si scrive
    CHECK(a.scrivi(pieno, "nuova") == "");
    CHECK(testo_di(pieno) == "nuova");
    CHECK(testo_di(pieno + ".illeggibile-500") == "preziosa");
    // chi guarda soltanto non tocca niente
    c.metti("altra.txt", "rotta");
    Archivio fermo(false);
    CHECK(fermo.leggi(c.s("altra.txt"), mai) == Archivio::Esito::chiuso);
    CHECK(fermo.scrivi(c.s("altra.txt"), "nuova") == "");
    fermo.togli(c.s("altra.txt"));
    CHECK(testo_di(c.s("altra.txt")) == "rotta");
    CHECK(!fs::exists(c.s("altra.txt.illeggibile")));
}

TEST_CASE("il segno d'avvio resta se il gioco cade, e se ne va se si chiude bene") {
    const Cartella c("segno");
    const std::string file = c.s("avvio.txt");
    {
        Segno_avvio s(file);
        CHECK(s.rimasto().niente());
        s.metti({{"una"}, ""});
        CHECK(fs::exists(file)); CHECK(s.messo());
    }
    CHECK(!fs::exists(file));
    try { Segno_avvio s(file); s.metti({{"una mod", "due"}, "/mappe/mia prova.map"}); throw std::runtime_error("giù"); } catch (const std::runtime_error&) {}
    REQUIRE(fs::exists(file));
    {
        Segno_avvio s(file);
        CHECK(s.rimasto().mod == std::vector<std::string>{"una mod", "due"});
        CHECK(s.rimasto().mappa == "/mappe/mia prova.map");
        s.metti({});                                        // niente di acceso: non serve
        CHECK(!fs::exists(file)); CHECK(!s.messo());
    }
    Segno_avvio muto("");
    muto.metti({{"una"}, ""});
    CHECK(!muto.messo());
}

TEST_CASE("la mod che ha fatto cadere l'avvio si spegne, resta spenta e dice perché") {
    const Cartella c("caduta");
    c.metti("mod/buona/mod.txt", "nome La buona\n"), c.metti("mod/rotta/mod.txt", "nome La rotta\n"), c.metti("mod/rotta/mappe/a.map", "cella\n"), c.metti("mod.txt", "+ buona\n+ rotta\n");
    auto apri = [&] { return Officina_mod(c.s("mod"), "", c.s("mod.txt"), "9.9"); };
    Officina_mod o = apri();
    CHECK(o.chi_accese() == std::vector<std::string>{"buona", "rotta"});
    std::vector<std::string> lette;
    o.prepara([&](const std::string& id) { lette.push_back(id); });
    CHECK(lette == std::vector<std::string>{"buona", "rotta"});
    REQUIRE(!o.tutte()[1].guai.empty());                    // la mappa guasta ha il suo avviso, con la riga
    CHECK(o.tutte()[1].guai[0].find("mappe/a.map: riga 1") != std::string::npos);
    Officina_mod q = apri();
    CHECK(q.spegni({"rotta", "sparita"}) == std::vector<std::string>{"La rotta"});
    CHECK(q.spegni({"rotta"}).empty());                     // era già spenta
    REQUIRE(q.tutte()[1].guai.size() == 1);
    CHECK(q.scrivi());
    CHECK(apri().chi_accese() == std::vector<std::string>{"buona"});
    CHECK(q.cambia(1));
    CHECK(q.tutte()[1].guai.empty());
    CHECK(q.chi_accese().size() == 2);
}

TEST_CASE("una riga storta nelle impostazioni non si porta via quelle dopo") {
    Impostazioni i;
    int sue = 0;
    leggi_righe("fov cento\r\n  luce   120  \r\n\nmira\ngamma 99999999999999999999\nvelocita 1x\nmia una mappa mia\na_musica 35", [&](const std::string& n, const std::string& s) {
        int v = 0;
        if (n == "mia") CHECK(s == "una mappa mia");
        if (numero(s, v) && i.leggi(n, v)) ++sue;
    });
    CHECK(sue == 3); CHECK(i.fov == Impostazioni{}.fov); CHECK(i.velocita == 100); CHECK(i.luce == 120); CHECK(i.musica == 35);
    CHECK(i.gamma == 200);                                  // fuori misura: si ferma al massimo della sua regola
    int v = 7;
    CHECK(!numero("", v)); CHECK(!numero("-", v)); CHECK(!numero("3.5", v)); CHECK(v == 7);
    CHECK(numero("-12", v)); CHECK(v == -12);
}

TEST_CASE("il quaderno di bordo tiene l'avvio in corso e quello prima") {
    const Cartella c("quaderno");
    auto testo = [&](const char* n) { std::ifstream f(c.p / n); return std::string(std::istreambuf_iterator<char>(f), {}); };
    { Registro r(c.s("officina.log")); r.nota("uno"), r.nota("uno"), r.nota("due"); }
    const std::string a = testo("officina.log");
    CHECK(std::count(a.begin(), a.end(), '\n') == 2); CHECK(a.find("due") != std::string::npos);
    { Registro r(c.s("officina.log")); r.nota("tre"); }
    CHECK(testo("officina-prima.log") == a); CHECK(testo("officina.log").find("uno") == std::string::npos);
    Registro niente("");
    niente.nota("non scrive da nessuna parte");
}

TEST_CASE("un guaio in un filo arriva a chi aveva diviso il lavoro") {
    Squadra s(4);
    std::atomic<int> fatti{0};
    CHECK_THROWS_AS(s.dividi(64, [&](int k) { if (k % 9 == 3) throw std::runtime_error("no"); ++fatti; }), std::runtime_error);
    CHECK(fatti == 64 - 7);                                 // gli altri pezzi si fanno lo stesso
    fatti = 0;
    s.dividi(32, [&](int) { ++fatti; });                     // e la squadra lavora ancora
    CHECK(fatti == 32);
}

TEST_SUITE_END();
