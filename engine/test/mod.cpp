#include <cstring>
#include <filesystem>
#include <fstream>

#include "doctest/doctest.h"
#include "grafica/png.hpp"
#include "mod.hpp"
#include "nucleo/mappa.hpp"
#include "scena.hpp"

using namespace officina;
namespace fs = std::filesystem;

namespace {
const std::string dati = DATI;
struct Cartella {                                           // una cartella tutta sua, tolta alla fine
    fs::path p;
    explicit Cartella(const std::string& nome) : p(fs::temp_directory_path() / ("officina-prova-" + nome)) { fs::remove_all(p), fs::create_directories(p); }
    ~Cartella() { std::error_code e; fs::remove_all(p, e); }
    void metti(const std::string& dove, const std::string& che) const { fs::create_directories((p / dove).parent_path()); std::ofstream(p / dove, std::ios::binary) << che; }
    void metti(const std::string& dove, const std::vector<std::uint8_t>& b) const { metti(dove, std::string(b.begin(), b.end())); }
    std::string s(const std::string& q) const { return (p / q).string(); }
};
Png figura(int w, int h, unsigned seme = 1) {
    Png p{w, h, {}};
    for (int i = 0; i < w * h; ++i) {
        const bool vuoto = i % w < w / 4;
        seme = seme * 1103515245u + 12345u;
        const std::uint8_t c = i % h < h / 2 ? std::uint8_t{90} : static_cast<std::uint8_t>(seme >> 24 & 0xf0);
        for (const int k : {int{c}, c / 2, 40, 255}) p.rgba.push_back(vuoto ? std::uint8_t{0} : static_cast<std::uint8_t>(k));
    }
    return p;
}
bool uguali(const Scheda& a, const Scheda& b) { return a.danno == b.danno && a.cadenza == b.cadenza && a.cono == doctest::Approx(b.cono) && a.peso == doctest::Approx(b.peso) && a.gittata == doctest::Approx(b.gittata) && a.automatica == b.automatica && a.trapassa == b.trapassa && a.pallini == b.pallini; }
bool ha(const Mod& m, const std::string& s) { for (const std::string& g : m.guai) if (g.find(s) != g.npos) return true; return false; }
const Mod& chi(const Officina_mod& o, const std::string& id) { for (const Mod& m : o.tutte()) if (m.id == id) return m; throw std::runtime_error("manca " + id); }
std::size_t posto(const Officina_mod& o, const std::string& id) { return static_cast<std::size_t>(&chi(o, id) - o.tutte().data()); }
}  // namespace

TEST_SUITE_BEGIN("mod");

TEST_CASE("un PNG scritto si rilegge uguale, e uno guasto non fa danni") {
    for (const auto& [w, h] : {std::pair{1, 1}, {7, 3}, {64, 96}, {313, 280}}) {
        const Png p = figura(w, h), q = leggi_png(scrivi_png(p));
        CHECK(q.w == w); CHECK(q.h == h); CHECK(q.rgba == p.rgba);
    }
    CHECK(scrivi_png(Png{256, 256, std::vector<std::uint8_t>(256 * 256 * 4)}).size() < 4000);      // il vuoto non pesa
    const auto b = scrivi_png(figura(40, 30));
    for (std::size_t n = 0; n < b.size(); n += 3) { try { leggi_png({b.begin(), b.begin() + static_cast<std::ptrdiff_t>(n)}); } catch (const std::runtime_error&) {} }
    unsigned r = 7;
    int cadute = 0;
    for (int giro = 0; giro < 4000; ++giro) {
        auto c = b;
        for (int k = 0; k < 3; ++k) r = r * 1103515245u + 12345u, c[(r >> 8) % c.size()] = static_cast<std::uint8_t>(r >> 24);
        try { const Png q = leggi_png(c); CHECK(q.rgba.size() == static_cast<std::size_t>(q.w) * static_cast<std::size_t>(q.h) * 4); } catch (const std::runtime_error&) { ++cadute; }
    }
    CHECK(cadute > 500);
}

TEST_CASE("i PNG degli altri programmi: tavolozza e codici dinamici") {
    std::ifstream f(dati + "/mod/edera/immagini/mattone.png", std::ios::binary);
    const std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    const Png p = leggi_png(b);
    CHECK(p.w == 128); CHECK(p.h == 128);
    int verdi = 0;
    for (std::size_t i = 0; i < p.rgba.size(); i += 4) verdi += p.rgba[i + 1] > p.rgba[i];
    CHECK(verdi > 1500); CHECK(verdi < 9000);
}

TEST_CASE("troppi colori si riducono, il vuoto resta vuoto") {
    std::vector<std::uint8_t> v;
    for (int i = 0; i < 64 * 64; ++i) for (const int k : {i % 256, i / 16, 255 - i % 256, i % 64 ? 255 : 0}) v.push_back(static_cast<std::uint8_t>(k));
    const Risorse::Grezza g = riduci(v, 64, 64);
    CHECK(g.pal.size() <= 750);
    for (std::size_t y = 0; y < 64; ++y) CHECK(g.pix[y] == VUOTO);
    CHECK(g.pix[64] != VUOTO);
}

TEST_CASE("le regole scritte dal gioco si rileggono uguali") {
    Regole r = di_serie();
    r.armi[1].danno = 1, r.nemici[0].vita = 1;
    const Esito_regole e = applica(r, scrivi(di_serie(), false));
    CHECK(e.guai.empty()); CHECK(e.cambiate > 200);
    for (std::size_t k = 1; k < r.armi.size(); ++k) { CHECK(uguali(r.armi[k], di_serie().armi[k])); CHECK(r.nomi[k] == di_serie().nomi[k]); CHECK(r.prezzi[k] == di_serie().prezzi[k]); }
    for (std::size_t k = 0; k < r.nemici.size(); ++k) CHECK(r.nemici[k].vita == di_serie().nemici[k].vita);
    CHECK(applica(r, scrivi(di_serie(), true)).cambiate == 0);          // il modello di una mod nuova non cambia niente
}

TEST_CASE("una regola sbagliata si dice con la sua riga e non cambia niente") {
    Regole r = di_serie();
    const Esito_regole e = applica(r, "danno 3\narma fucile\n danno 9999\n danno sette\n cono 0,2\n boh 3\narma cannone\n danno 40\nnemico ss\r\n vita 110\r\n svelto\narma mitra\n nome Il mitra di zio  ; commento\n");
    CHECK(e.cambiate == 2);
    REQUIRE(e.guai.size() == 8);
    CHECK(e.guai[0].find("riga 1:") != std::string::npos); CHECK(e.guai[1].find("da 1 a 500") != std::string::npos); CHECK(e.guai[3].find("riga 5:") != std::string::npos);
    CHECK(r.armi[3].danno == di_serie().armi[3].danno); CHECK(r.nemici[1].vita == 110); CHECK(r.nomi[2] == "Il mitra di zio");
}

TEST_CASE("in partita valgono le regole in vigore, e poi tornano quelle di serie") {
    Arma a;
    a.modello = Modello::fucile;
    const int prima = scheda(a).danno;
    Regole r = di_serie();
    applica(r, "arma fucile\n danno 130\n nome Il lungo\nnemico guardia\n vita 7\n");
    in_vigore(r);
    CHECK(scheda(a).danno == 130); CHECK(std::string(nome(Modello::fucile)) == "Il lungo"); CHECK(tratti(Tipo::guardia).vita == 7);
    in_vigore(di_serie());
    CHECK(scheda(a).danno == prima);
}

TEST_CASE("le mod del gioco si accendono senza un avviso e cambiano ciò che dicono") {
    Officina_mod o("", dati + "/mod", "", "0.59.0");
    REQUIRE(o.tutte().size() == 3);
    for (std::size_t k = 0; k < 3; ++k) CHECK(o.cambia(k));
    const auto c = o.prepara();
    CHECK(c->figure.size() == 6); CHECK(c->palette.size() == 7); CHECK(c->cambia_regole);
    coperte(c);
    const Mappa m = Mappa::carica(dati + "/mappe/fonderia.map");
    const Scena s(dati, m, 2);
    CHECK(s.guai_mod.empty());
    for (int k = 0; k < 256; ++k) { const auto q = s.palette().rgb(k); CHECK(std::abs(q[0] - q[2]) < 26); }          // tutto grigio
    coperte(nullptr);
    CHECK_FALSE(in_vigore().armi[1].danno == c->regole.armi[1].danno);
    for (const Mod& q : o.tutte()) { INFO(q.id); CHECK(q.guai.empty()); }
}

TEST_CASE("chi sta più in basso copre, l'ordine si ricorda, i guai si dicono") {
    const Cartella c("ordine");
    c.metti("mod/a/mod.txt", "nome La prima\nrichiede b\nstrano 3\n"), c.metti("mod/a/regole.txt", "arma pistola\n danno 31\n");
    c.metti("mod/b/mod.txt", "nome La seconda\n"), c.metti("mod/b/regole.txt", "arma pistola\n danno 32\n");
    c.metti("mod/b/immagini/mattone.png", scrivi_png(figura(64, 64))), c.metti("mod/b/immagini/lampadario.png", scrivi_png(figura(8, 8))), c.metti("mod/b/immagini/cemento.png", std::string("ciao"));
    c.metti("mod/b/immagini/barile.png", scrivi_png(figura(128, 128))), c.metti("mod/b/mappe/rotta.map", "partenza boh\n"), c.metti("mod/b/palette/castello.pal", "corta");
    fs::copy_file(dati + "/mappe/fonderia.map", c.p / "mod/b/mappe/mia.map");
    c.metti("mod/d/regole.txt", ""), c.metti("mod/domani/mod.txt", "nome Domani\ngioco 9.1.0\n");
    Officina_mod o(c.s("mod"), "", c.s("mod.txt"), "0.59.0");
    REQUIRE(o.tutte().size() == 4);
    CHECK(ha(chi(o, "a"), "strano")); CHECK(ha(chi(o, "d"), "manca mod.txt"));
    CHECK_FALSE(o.cambia(posto(o, "domani"))); CHECK(o.cambia(0));
    CHECK(ha(chi(o, "a"), "è spenta")); CHECK(o.cambia(1)); CHECK(ha(chi(o, "a"), "più in alto"));
    CHECK(o.prepara()->regole.armi[1].danno == 32);
    CHECK(o.sposta(0, 1)); CHECK_FALSE(o.sposta(0, -1)); CHECK_FALSE(o.sposta(3, 1)); CHECK_FALSE(ha(chi(o, "a"), "richiede"));
    const auto q = o.prepara();
    CHECK(q->regole.armi[1].danno == 31); CHECK(q->mappe.size() == 1);
    CHECK(ha(chi(o, "b"), "cemento.png: non è un PNG")); CHECK(ha(chi(o, "b"), "rotta.map")); CHECK(ha(chi(o, "b"), "768 byte"));
    coperte(q);
    const Scena s(dati, Mappa::carica(dati + "/mappe/fonderia.map"), 2);
    coperte(nullptr);
    REQUIRE(s.guai_mod.size() == 2);                        // una misura sbagliata e un nome che non c'è
    CHECK(s.guai_mod[1].second.find("128 x 128") != std::string::npos);
    CHECK(o.scrivi());
    const Officina_mod p(c.s("mod"), "", c.s("mod.txt"), "0.59.0");
    CHECK(p.tutte()[0].id == "b"); CHECK(p.tutte()[1].id == "a"); CHECK(p.tutte()[1].accesa); CHECK_FALSE(chi(p, "d").accesa);
}

TEST_CASE("una mod nuova parte pulita, e i materiali copiati vanno bene com'erano") {
    const Cartella c("nuova");
    Officina_mod o(c.s("mod"), "", "", "0.59.0");
    CHECK(o.tutte().empty());
    const std::string d = o.nuova();
    REQUIRE_FALSE(d.empty()); CHECK(o.nuova() != d);
    const auto v = materiali(dati);
    CHECK(v.size() > 100); CHECK(v[0].nome == "suoni"); CHECK(v[0].voci.size() > 100);
    for (const Raccolta_m& g : v) if (g.nome == "mattone" || g.nome == "arma.fucile") CHECK(copia(dati, g, d + "/immagini/") == static_cast<int>(g.voci.size()));
    CHECK_FALSE(fs::exists(d + "/immagini/mattone_scuro.png"));
    o.cerca();
    CHECK_FALSE(o.tutte()[0].regole);                       // il modello è tutto spento
    o.cambia(0);
    const auto q = o.prepara();
    CHECK(o.tutte()[0].guai.empty()); CHECK_FALSE(q->cambia_regole); CHECK_FALSE(q->figure.empty());
    Risorse r;
    for (const char* s : FILE_SERIE) r.leggi(dati + "/serie/" + s);
    for (const auto& f : q->figure) {
        const Risorse::Grezza* g = r.grezza(f.nome);
        REQUIRE(g);
        CHECK(g->ax == f.g.ax); CHECK(g->ay == f.g.ay); CHECK(g->viva == f.g.viva); CHECK(r.copri(f.nome, f.g, f.ancora).empty());
    }
}

TEST_CASE("le versioni si confrontano a numeri") {
    CHECK(prima_di("0.9", "0.10")); CHECK_FALSE(prima_di("0.59.0", "0.59")); CHECK(prima_di("0.59.0", "1")); CHECK_FALSE(prima_di("0.60.1", "0.60.0"));
}

TEST_SUITE_END();
