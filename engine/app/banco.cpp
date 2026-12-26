// Banco di prova senza finestra: immagini da punti di vista fissi, tempi, conteggio dei colori.
//   officina-banco <dati> immagini <cartella> [aspetto]      officina-banco <dati> tempi [fili]
//   officina-banco <dati> arsenale <cartella>                le otto armi: ferme, in azione, in ricarica, con i pezzi montati
//   officina-banco <dati> fogge <cartella> [da]           otto armi per foglio, ognuna da un seme diverso
//   officina-banco <dati> partita [fili]                     in fondo si puo' aggiungere: --mappa <nome o file.map>, oppure --genera <seme>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <ctime>
#include <set>
#include <string>

#include "nucleo/fogge.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
void posa(Mondo& m, const Mappa::Vista& v) {
    m.g.p = v.p, m.g.ang = v.ang, m.g.alzo = v.alzo, m.corrente = v.corrente;
}
}  // namespace

int main(int n, char** a) {
    if (n < 3) return std::puts("uso: officina-banco <dati> immagini <cartella> [aspetto] | tempi [fili] | partita [fili]"), 2;
    const std::string dati = a[1], cosa = a[2];
    using Ora = std::chrono::steady_clock;
    std::string quale = "fonderia";
    bool dal_seme = false;
    if (n > 4 && (std::strcmp(a[n - 2], "--mappa") == 0 || std::strcmp(a[n - 2], "--genera") == 0)) dal_seme = a[n - 2][2] == 'g', quale = a[n - 1], n -= 2;
    const Mappa mappa = dal_seme ? genera({static_cast<std::uint32_t>(std::strtoul(quale.c_str(), nullptr, 10))}) : Mappa::carica(quale.ends_with(".map") ? quale : dati + "/mappe/" + quale + ".map");
    std::vector<Mappa::Vista> viste = mappa.viste;
    auto t0 = Ora::now();
    const int fili = cosa != "immagini" && n > 3 ? std::atoi(a[3]) : 8;
    Scena s(dati, mappa, fili);
    std::printf("avvio %.2f s con %d fili\n", std::chrono::duration<double>(Ora::now() - t0).count(), fili);
    Tela tela;
    if (cosa == "immagini") {
        if (n > 4) s.aspetto(std::atoi(a[4]));
        Mondo m(mappa, 7);
        for (int i = 0; i < 90; ++i) m.tic({}), s.tic(m);
        for (const Mappa::Vista& v : viste) {
            posa(m, v);
            s.disegna(tela, m, 1);
            s.tic(m);
            s.interfaccia(tela, m, true);
            tela.salva_bmp(std::string(a[3]) + "/" + v.nome + ".bmp", s.palette());
        }
        // da vicino: quattro momenti di uno scontro e la ricarica, con le guardie messe in posa
        struct Posa { const char* nome; float lontano, lato, giro; Fase fase; int da_sparo, tempo, mio_sparo, ricarica; };
        const Posa pose[] = {{"mira", 1.6f, 0.30f, 0, Fase::spara, 1000, 20, 1000, 0}, {"fuoco", 1.8f, -0.45f, 0, Fase::spara, 1, 20, 1000, 0}, {"colpito", 1.6f, 0.05f, 0, Fase::dolore, 1000, 3, 1, 0},
                             {"caduto", 1.8f, 0.2f, 0, Fase::morto, 1000, 60, 1000, 66}, {"profilo", 1.5f, -0.4f, 1.57f, Fase::ronda, 1000, 10, 1000, 30}, {"spalle", 1.5f, -0.4f, 3.0f, Fase::ronda, 1000, 10, 1000, 14}};
        const Mappa::Vista* sala = &viste[0];
        for (const Mappa::Vista& v : viste) if (v.nome == "partenza") sala = &v;
        for (const Posa& q : pose) {
            posa(m, *sala);
            const float c = std::cos(m.g.ang), z = std::sin(m.g.ang);
            for (std::size_t i = 0; i < 3; ++i) {
                Guardia& g = m.guardie[i];
                const float d = q.lontano + 1.1f * static_cast<float>(i), l = q.lato * (i == 1 ? -2.2f : i == 2 ? 3.4f : 1.0f);
                g.p = {m.g.p.x + c * d - z * l, m.g.p.y + z * d + c * l, m.g.p.z};
                g.ang = std::atan2(m.g.p.y - g.p.y, m.g.p.x - g.p.x) + q.giro;
                g.tipo = q.nome[0] == 'm' || q.nome[0] == 'p' ? std::array{Tipo::ss, Tipo::ufficiale, Tipo::mutante}[i] : q.nome[0] == 'f' ? std::array{Tipo::ufficiale, Tipo::ss, Tipo::guardia}[i] : std::array{Tipo::mutante, Tipo::cane, Tipo::ss}[i];
                g.fase = q.fase, g.da_sparo = i == 0 ? q.da_sparo : 1000, g.tempo = q.tempo, g.cammina = q.giro != 0, g.passo = 0.24f * static_cast<float>(i);
            }
            m.g.da_sparo = q.mio_sparo, m.g.ricarica = q.ricarica;
            s.tic(m), s.tic(m);
            s.disegna(tela, m, 1), s.interfaccia(tela, m, true);
            tela.salva_bmp(std::string(a[3]) + "/" + q.nome + ".bmp", s.palette());
        }
    } else if (cosa == "fogge" && n > 3) {                  // otto esemplari per ogni arma: chi li ha fatti, di che cosa, quanto sono vissuti
        const std::uint32_t da = n > 4 ? static_cast<std::uint32_t>(std::atoi(a[4])) : 1;
        for (int k = 1; k <= MODELLI; ++k) {
            tela.riempi(s.colore(Scena::fumo));
            for (int j = 0; j < 8; ++j) {
                const auto r = static_cast<Rarita>(j % 4);
                Arma x{static_cast<Modello>(k), r, {}, {}, 0, seme_di_fattura(r, (da + static_cast<std::uint32_t>(j + 8 * k)) * 2654435761u)};
                x.caduti = j * 6;
                const int px = j % 4 * 240, py = j / 4 * 270;
                s.ritratto(tela, x, px + 120, py + 22, 236, 246, true);
                s.piccolo.disegna(tela, px + 6, py + 6, firma_di(x), s.colore(r)), s.piccolo.disegna(tela, px + 6, py + 18, epiteto(x), s.colore(Scena::osso));
            }
            tela.salva_bmp(std::string(a[3]) + "/" + std::to_string(k) + ".bmp", s.palette());
        }
        for (int k = 1; k <= MODELLI; ++k) {                // durante la ricarica le sezioni seguono l'arma
            const Arma x{static_cast<Modello>(k), Rarita::cimelio, {}, {}, 0, seme_di_fattura(Rarita::cimelio, (da + static_cast<std::uint32_t>(k)) * 2654435761u)};
            tela.riempi(s.colore(Scena::fumo));
            for (int j = 0; j < 4; ++j) s.ritratto(tela, s.abito(x, "carica" + std::to_string(1 + 2 * j)), j % 2 * 480 + 240, j / 2 * 270, 478, 268, true);
            tela.salva_bmp(std::string(a[3]) + "/gesto" + std::to_string(k) + ".bmp", s.palette());
        }
        Mondo m(mappa, 7);                                  // l'inventario, la targhetta di un'arma a terra, e quanto costa montare un quadro nuovo
        auto nata = [&](Modello k, Rarita r, std::uint32_t j, int caduti) { Arma x{k, r, {}, {}, 0, seme_di_fattura(r, (da + j) * 2654435761u)}; x.colpi = scheda(x).caricatore, x.caduti = caduti; return x; };
        posa(m, viste[0]), m.g.armi = {nata(Modello::pistola, Rarita::scelto, 3, 12), nata(Modello::mitra, Rarita::cimelio, 11, 37), nata(Modello::doppietta, Rarita::campo, 21, 4)};
        m.g.armi[1].moduli[0] = Modulo::caricatore, m.g.armi[1].tratti[0] = static_cast<Tratto>(1), m.g.mano = m.g.prossima = 1, m.tic({}), s.nuova(), s.tic(m);
        const auto prima = std::chrono::steady_clock::now();
        for (int k = 1; k <= 24; ++k) { Tela q; m.g.armi[1].seme += 16, s.ritratto(q, m.g.armi[1], 480, 0, 960, 540, true); }
        std::printf("un quadro nuovo: %.2f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - prima).count() / 24);
        s.disegna(tela, m, 1), s.zaino(tela, m, 1), tela.salva_bmp(std::string(a[3]) + "/zaino.bmp", s.palette());
        s.disegna(tela, m, 1), s.interfaccia(tela, m, true), tela.salva_bmp(std::string(a[3]) + "/mano.bmp", s.palette());
    } else if (cosa == "arsenale" && n > 3) {               // le otto armi in mano, i pezzi montati, il fuoco e i dardi, in una sala vera
        const Mappa::Vista* sala = &viste[0];
        for (const Mappa::Vista& v : viste) if (v.nome == "partenza") sala = &v;
        auto scatta = [&](Mondo& m, const std::string& nome) { s.disegna(tela, m, 1), s.interfaccia(tela, m, true), tela.salva_bmp(std::string(a[3]) + "/" + nome + ".bmp", s.palette()); };
        auto pronta = [&](Mondo& m, Modello k, std::array<Modulo, 2> pezzi = {}, Rarita r = Rarita::comune) {
            posa(m, *sala);
            Arma x{k, r, pezzi, {}, 0};
            x.colpi = scheda(x).caricatore, m.g.mano = m.g.prossima = k == Modello::pistola ? 0 : 1, m.g.armi[static_cast<std::size_t>(m.g.mano)] = x, m.g.scorta = Corredo::SCORTA_BASE, m.invulnerabile = true;
        };
        auto davanti = [](Mondo& m, std::size_t i, float d, float l, Tipo t) {
            Guardia& g = m.guardie[i];
            const float c = std::cos(m.g.ang), z = std::sin(m.g.ang);
            g.p = {m.g.p.x + c * d - z * l, m.g.p.y + z * d + c * l, m.g.p.z}, g.ang = m.g.ang + 3.1416f, g.tipo = t, g.vita = 90, g.fase = Fase::ronda, g.ronda.clear();
        };
        for (int k = 1; k <= MODELLI; ++k) {
            const auto q = static_cast<Modello>(k);
            const std::string base = std::to_string(k) + "_" + immagine(q);
            {
                Mondo m(mappa, 7);
                pronta(m, q), m.tic({}), s.nuova(), s.tic(m), scatta(m, base + "_ferma");
                davanti(m, 0, 3.2f, 0.3f, Tipo::guardia), davanti(m, 1, 4.0f, -0.9f, Tipo::ss);
                Comandi c;
                c.spara = true;
                for (int i = 0; i < 90 && m.g.da_sparo > 0; ++i) m.tic(c), s.tic(m);
                for (int i = 0; i < (q == Modello::lanciafiamme ? 26 : 1); ++i) m.tic(c), s.tic(m);
                scatta(m, base + "_colpo");
                for (int i = 0; i < (q == Modello::lanciafiamme ? 60 : 8); ++i) m.tic({}), s.tic(m);
                scatta(m, base + "_dopo");
                for (int i = 0; i < 70; ++i) m.tic({}), s.tic(m);
                scatta(m, base + "_poi");
            }
            for (int parte = 1; parte < 4; ++parte) {
                Mondo m(mappa, 7);
                pronta(m, q), m.g.arma().colpi = q == Modello::doppietta ? 0 : m.g.arma().colpi / 2;
                if (scheda(m.g.arma()).caricatore == 1) m.g.arma().colpi = 0;
                Comandi c;
                c.ricarica = true, m.tic(c);
                while (m.g.ricarica > m.g.durata * (4 - parte) / 4) m.tic({});
                s.nuova(), s.tic(m), scatta(m, base + "_carica" + std::to_string(parte));
            }
            std::vector<Modulo> vanno;
            for (int j = 1; j < static_cast<int>(Modulo::QUANTI); ++j) if (adatto(q, static_cast<Modulo>(j))) vanno.push_back(static_cast<Modulo>(j));
            for (std::size_t j = 0; j < vanno.size(); j += 2) {
                Mondo m(mappa, 7);
                pronta(m, q, {vanno[j], j + 1 < vanno.size() ? vanno[j + 1] : Modulo::niente}, j ? Rarita::unico : Rarita::scelto), m.tic({}), s.nuova(), s.tic(m), scatta(m, base + "_pezzi" + std::to_string(j / 2));
            }
        }
    } else if (cosa == "tempi" || cosa == "partita") {       // giro fra le viste, oppure una partita giocata dal pilota simulato
        Mondo m(mappa, 7);
        Pilota pilota(7);
        m.invulnerabile = true;
        std::vector<double> ms;
        std::set<int> colori;
        std::size_t peggio = 0;
        const std::clock_t cpu = std::clock();
        for (int i = 0; i < 600; ++i) {
            Comandi c;
            if (cosa == "partita") {
                c = pilota.decidi(m);
            } else {
                if (i % 50 == 0) posa(m, viste[static_cast<std::size_t>(i / 50) % viste.size()]);
                c.gira = 0.1257f, c.spara = i % 50 > 30, m.g.scorta[0] = 100;
            }
            m.tic(c), s.tic(m);
            const auto a0 = Ora::now();
            s.disegna(tela, m, 1), s.interfaccia(tela, m, true);
            ms.push_back(std::chrono::duration<double, std::milli>(Ora::now() - a0).count());
            if (i % 10 == 0) {
                const std::set<int> q(tela.dati(), tela.dati() + LARGHEZZA_TELA * ALTEZZA_TELA);
                peggio = std::max(peggio, q.size()), colori.insert(q.begin(), q.end());
            }
        }
        std::printf("processore %.2f ms per immagine, su tutti i fili\n", 1000.0 * static_cast<double>(std::clock() - cpu) / CLOCKS_PER_SEC / static_cast<double>(ms.size()));
        std::printf("colori in una sola immagine: al massimo %zu\n", peggio);
        std::sort(ms.begin(), ms.end());
        std::printf("%zu immagini: mediana %.2f ms, 99%% %.2f ms, massimo %.2f ms, oltre 16,7 ms %.1f%%; colori usati in tutto %zu, trasparente %s\n", ms.size(), ms[ms.size() / 2], ms[ms.size() * 99 / 100], ms.back(), 100.0 * static_cast<double>(ms.end() - std::upper_bound(ms.begin(), ms.end(), 16.7)) / static_cast<double>(ms.size()), colori.size(), colori.contains(255) ? "PRESENTE" : "assente");
    }
}
