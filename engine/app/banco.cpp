// Banco di prova senza finestra: immagini da punti di vista fissi, tempi, conteggio dei colori.
//   officina-banco <dati> immagini <cartella> [aspetto]      officina-banco <dati> tempi [fili]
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
