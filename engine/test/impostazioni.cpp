// Schermo, impostazioni, tasti e mira col cannocchiale
#include <cmath>
#include <set>
#include <sstream>

#include "doctest/doctest.h"
#include "grafica/schermo.hpp"
#include "impostazioni.hpp"
#include "nucleo/mondo.hpp"
#include "scena.hpp"

using namespace officina;

TEST_SUITE_BEGIN("impostazioni");

TEST_CASE("la tela riempie lo schermo e resta 16:9") {
    const Riquadro a = riquadro(Schermo::mantieni, 1920, 1040);      // una finestra ingrandita: barra e pannello tolgono qualche riga
    CHECK(a.h == 1040); CHECK(a.w == 1849); CHECK(a.x == 35);
    CHECK(riquadro(Schermo::interi, 1920, 1040).w == 960);
    const Riquadro b = riquadro(Schermo::stira, 1280, 1024);
    CHECK(b.w == 1280); CHECK(b.h == 1024);
    CHECK(riquadro(Schermo::mantieni, 1920, 1080).w == 1920);
    CHECK(riquadro(Schermo::interi, 800, 450).w == 800);              // più piccola della tela: non può restare fuori
}

TEST_CASE("i ritocchi del colore, di serie, non cambiano niente") {
    Schermo s;
    CHECK(ritocca(0xff123456u, s) == 0xff123456u);
    s.colore = 0;
    const std::uint32_t g = ritocca(0xffc04020u, s);
    CHECK((g >> 16 & 255) == (g & 255));
    s.colore = 100, s.gamma = 160;
    CHECK((ritocca(0xff202020u, s) & 255) > 0x20); CHECK(ritocca(0xffffffffu, s) == 0xffffffffu); CHECK(ritocca(0xff000000u, s) == 0xff000000u);
}

TEST_CASE("ogni voce si legge come si scrive, e sta nei suoi limiti") {
    std::set<std::string> chiavi;
    const Impostazioni serie;
    for (const Regola& r : regole()) {
        CAPTURE(r.chiave);
        CHECK(chiavi.insert(r.chiave).second);
        CHECK(serie.*r.quale >= r.minimo); CHECK(serie.*r.quale <= r.massimo);
        CHECK((r.quale == &Impostazioni::aspetto || !valore(r, serie).empty())); CHECK(std::string(r.testo).size() > 10);
        Impostazioni i;
        for (int k = 0; k < 500; ++k) { cambia(r, i, 1); CHECK(i.*r.quale <= r.massimo); }
        for (int k = 0; k < 501; ++k) { cambia(r, i, -1); CHECK(i.*r.quale >= r.minimo); }
    }
    Impostazioni i, j;
    int n = 0;
    for (const Regola& r : regole()) cambia(r, i, ++n % 2 ? 1 : -1);
    i.assegna(Azione::spara, 0, 44), i.assegna(Azione::mira, 2, 7);
    std::stringstream f;
    i.scrivi(f);
    std::string c;
    for (int v; f >> c >> v;) CHECK(j.leggi(c, v));
    CHECK(i == j);
}

TEST_CASE("le opzioni della 0.57 valgono ancora") {
    Impostazioni i;
    CHECK(i.leggi("volume", 5)); CHECK(i.leggi("musica", 6)); CHECK(i.leggi("mouse", 12)); CHECK(i.leggi("fov", 90)); CHECK(i.leggi("aspetto", 1));
    CHECK(i.tutto == 50); CHECK(i.musica == 60); CHECK(i.mouse_x == 120); CHECK(i.mouse_y == 120); CHECK(i.fov == 90); CHECK(i.aspetto == 1);
    CHECK_FALSE(i.leggi("seme", 4));
    CHECK(i.leggi("fov", 9000)); CHECK(i.fov == 110);
}

TEST_CASE("un tasto fa una cosa sola") {
    Impostazioni i;
    std::set<int> visti, pad;
    for (const Tasti& t : i.tasti) {
        for (int c : {t.primo, t.secondo}) if (c) { CHECK(visti.insert(c).second); CHECK(!nome_tasto(c).empty()); }
        if (t.pad) { CHECK(pad.insert(t.pad).second); CHECK(!nome_pad(t.pad).empty()); }
    }
    CHECK(i.senza() == -1);
    CHECK(i.di_chi(tasto::MOUSE + 3, false) == static_cast<int>(Azione::coltello));       // il tasto destro resta il coltello
    CHECK(i.di_chi(29, false) == static_cast<int>(Azione::mira));
    i.assegna(Azione::ricarica, 0, 44);                      // lo spazio era del salto
    CHECK(i.di_chi(44, false) == static_cast<int>(Azione::ricarica));
    CHECK(i.senza() == static_cast<int>(Azione::salta));
}

TEST_CASE("gli inviti dicono il tasto scelto") {
    Legenda l;
    CHECK(l.frase("E  Apri", false) == "E  Apri");           // finché nessuno la riempie
    Impostazioni i;
    l.aggiorna(i);
    CHECK(l.frase("E  Apri", false) == "E  Apri"); CHECK(l.frase("E  Apri", true) == "Y  Apri");
    i.assegna(Azione::usa, 0, 14), l.aggiorna(i);
    CHECK(l.frase("E  Apri", false) == "K  Apri"); CHECK(l.frase("Serve la chiave d'oro", false) == "Serve la chiave d'oro");
    CHECK(l.segno_pad("SU") == "CROCE SU"); CHECK(l.segno_pad("LEVE") == "LEVE");
}

namespace {
Mondo col_fucile(const Mappa& m, bool cannocchiale) {
    Corredo c;
    c.armi[1] = Arma{Modello::fucile, Rarita::scelto, {cannocchiale ? Modulo::mirino : Modulo::niente}, {}, 5};
    c.mano = 1;
    Mondo w(m, 7, 0, c);
    w.g.prossima = 1;
    return w;
}
}  // namespace

TEST_CASE("con il cannocchiale si vede più da vicino e si tira più stretto") {
    const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/fonderia.map");
    Mondo w = col_fucile(m, true);
    Comandi c;
    CHECK(w.g.zoom() == 1.0f); CHECK(w.g.ferma() == 1.0f);
    c.mira = true;
    for (int k = 0; k < 20; ++k) w.tic(c);
    CHECK(w.g.ottica == 1.0f); CHECK(w.g.zoom() == doctest::Approx(2.5f)); CHECK(w.g.ferma() < 0.3f);
    c.lente = 1, w.tic(c);
    CHECK(w.g.zoom() == doctest::Approx(4.0f));
    w.tic(c), w.tic(c), w.tic(c);
    CHECK(w.g.zoom() == doctest::Approx(6.0f));
    c.lente = 0;
    float largo = 0, fermo = 0;
    for (int k = 0; k < 210; ++k) w.tic(c), largo = std::max(largo, std::abs(w.g.onda_x));
    c.trattiene = true;
    for (int k = 0; k < 60; ++k) w.tic(c);
    for (int k = 0; k < 150; ++k) w.tic(c), fermo = std::max(fermo, std::abs(w.g.onda_x));
    CHECK(largo > 0.001f); CHECK(fermo < largo * 0.35f);
    for (int k = 0; k < Giocatore::FIATO; ++k) w.tic(c);
    CHECK(w.g.affanno);                                      // il fiato finisce, e non torna finché non si respira
    c.ricarica = true, w.g.arma().colpi = 2, w.g.scorta[1] = 20;
    for (int k = 0; k < 12; ++k) w.tic(c);
    CHECK(w.g.ricarica > 0); CHECK(w.g.ottica == 0.0f); CHECK(w.g.onda_x == 0.0f);
}

TEST_CASE("senza cannocchiale si mira sulle tacche, e le altre armi restano al fianco") {
    const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/fonderia.map");
    Mondo w = col_fucile(m, false);
    Comandi c;
    c.mira = true;
    for (int k = 0; k < 20; ++k) w.tic(c);
    CHECK(w.g.zoom() == doctest::Approx(1.45f)); CHECK(w.g.onda_x == 0.0f);
    c.coltello = true, w.tic(c), c.coltello = false;         // il coltello interrompe la mira e parte lo stesso
    for (int k = 0; k < 10; ++k) w.tic(c);
    CHECK(w.g.lama > 0); CHECK(w.g.ottica == 0.0f);
    Mondo z(m, 7, 0);
    for (int k = 0; k < 20; ++k) z.tic(c);
    CHECK(z.g.ottica == 0.0f);
}

TEST_CASE("chi non mira gioca la stessa partita di prima") {
    const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/fonderia.map");
    Mondo a = col_fucile(m, true), b = col_fucile(m, true);
    b.g.lente = 2;
    Comandi c;
    for (int k = 0; k < 400; ++k) c.spara = k % 100 == 0, c.avanti = 1, a.tic(c), b.tic(c);
    CHECK(a.g.p.x == b.g.p.x); CHECK(a.g.ang == b.g.ang); CHECK(a.g.colpa == b.g.colpa);
}

TEST_CASE("ogni pagina delle impostazioni si disegna e risponde al mouse") {
    const Mappa m = Mappa::carica(std::string(DATI) + "/mappe/fonderia.map");
    Scena s(DATI, m, 2);
    s.aspetto(0);
    Tela t;
    const Impostazioni i;
    for (int c = 0; c < static_cast<int>(Capitolo_i::QUANTI); ++c) {
        t.riempi(0);
        s.impostazioni(t, i, c, s.voci_i(c) - 1, 0, std::max(0, s.voci_i(c) - Scena::RIGHE_I), false, "", {});
        s.impostazioni(t, i, c, 0, 0, 0, false, "", {});
        const auto q = s.sotto_i(i, c, 0, 300, c == static_cast<int>(Capitolo_i::comandi) ? 102 : 82);
        CHECK(q.voce == 0); CHECK(q.capitolo == -1);
        CHECK(s.sotto_i(i, c, 0, 60, 80 + 30 * c).capitolo == c);
        for (const Regola* r : regole(static_cast<Capitolo_i>(c))) {      // nome e valore non si toccano
            CAPTURE(r->chiave);
            CHECK(s.piccolo.misura(r->nome) < 300);
            Impostazioni j;
            if (r->tipo == Regola::scelta && r->quale != &Impostazioni::aspetto) for (int k = 0; k <= r->massimo - r->minimo; ++k) { CHECK(s.piccolo.misura(valore(*r, j)) < 320); cambia(*r, j, 1); }
        }
    }
    for (int k = 0; k < AZIONI; ++k) CHECK(s.piccolo.misura(nome(static_cast<Azione>(k))) < 228);
}

TEST_SUITE_END();
