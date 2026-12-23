// Mappe dal seme, senza finestra:
//   officina-genera scrivi <seme> <uscita.map> [grandezza] [quartiere]    una mappa, con le sue misure
//   officina-genera lotto <primo> <quanti> [grandezza] [quartiere]        tante mappe in parallelo: difetti, tentativi e misure
//   officina-genera gioca <primo> <quante> [grandezza] [quartiere]        una partita simulata per mappa; dopo il quartiere (-1 a sorte) lo stile: 0 misto, 1 ombra, 2 assalto
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>

#include "nucleo/penombra.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"

using namespace officina;

namespace {
template <class F> void insieme(int quanti, F&& f) {
    std::atomic<int> prossimo{0};
    std::vector<std::thread> fili;
    const char* v = std::getenv("FILI");
    const int n = v ? std::max(1, std::atoi(v)) : std::max(1, static_cast<int>(std::thread::hardware_concurrency()) / 2);
    for (int k = 0; k < n; ++k) fili.emplace_back([&] { for (int i; (i = prossimo++) < quanti;) f(i); });
    for (std::thread& t : fili) t.join();
}
struct Misura {
    std::vector<float> v;
    void stampa(const char* che) {
        if (v.empty()) return;
        std::sort(v.begin(), v.end());
        float s = 0;
        for (float q : v) s += q;
        std::printf("  %-26s min %7.1f   media %7.1f   mediana %7.1f   max %7.1f\n", che, static_cast<double>(v.front()), static_cast<double>(s / static_cast<float>(v.size())), static_cast<double>(v[v.size() / 2]), static_cast<double>(v.back()));
    }
};
}  // namespace

int main(int n, char** a) {
    if (n < 4) return std::fprintf(stderr, "uso: officina-genera scrivi|lotto|gioca ...\n"), 1;
    const std::string che = a[1];
    const auto primo = static_cast<std::uint32_t>(std::strtoul(a[2], nullptr, 10));
    const int grandezza = n > 4 ? std::atoi(a[4]) : 2, quartiere = n > 5 ? std::atoi(a[5]) : -1;
    if (che == "scrivi") {
        std::vector<std::string> scarti;
        int prove = 0;
        const Mappa m = genera({primo, grandezza, quartiere}, &prove, &scarti);
        std::ofstream(a[3]) << m.scrivi();
        const Rapporto r = collauda(m, grandezza);
        std::printf("%s: %dx%d, %d tentativi, %d sale, %d celle, %d oggetti di %d tipi, %d mestieri, %d famiglie, %d serrature, %d anelli, %d nemici, %d segreti, %d tesori, percorso %d\n", m.titolo.c_str(), m.larghezza(), m.altezza(), prove, r.sale, r.celle, r.oggetti, r.tipi, r.ruoli,
                    r.famiglie, r.serrature, r.anelli, r.nemici, r.segreti, r.tesori, r.percorso);
        for (const std::string& s : scarti) std::printf("  scartata: %s\n", s.c_str());
        return 0;
    }
    const int quanti = std::atoi(a[3]);
    std::mutex chiave;
    if (che == "lotto") {
        std::map<std::string, Misura> misure;
        std::map<std::string, int> motivi;
        std::atomic<int> falliti{0};
        insieme(quanti, [&](int i) {
            const Richiesta q{primo + static_cast<std::uint32_t>(i), grandezza, quartiere};
            std::vector<std::string> scarti;
            int prove = 0;
            const auto t0 = std::chrono::steady_clock::now();
            try {
                const Mappa m = genera(q, &prove, &scarti);
                const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
                const Rapporto r = collauda(m, grandezza);
                const bool uguale = Mappa::leggi(m.scrivi()).scrivi() == m.scrivi();
                const std::lock_guard g(chiave);
                if (!r.buona() || !uguale) ++falliti, std::printf("seme %u: %s\n", q.seme, uguale ? r.difetti.front().c_str() : "riletta diversa");
                for (const auto& [k, v] : std::map<std::string, float>{{"tentativi", prove}, {"millisecondi", ms}, {"sale e corridoi", r.sale}, {"celle", r.celle}, {"oggetti", r.oggetti}, {"tipi di oggetti", r.tipi}, {"mestieri", r.ruoli}, {"famiglie di muri", r.famiglie}, {"serrature", r.serrature},
                                                                       {"anelli", r.anelli}, {"nemici", r.nemici}, {"percorso minimo", r.percorso}, {"celle per nemico", static_cast<float>(r.celle) / static_cast<float>(r.nemici)}, {"celle per oggetto, peggiore", r.densita}, {"tratto vuoto", r.vuoto}, {"segreti", r.segreti}, {"tesori", r.tesori}, {"colpi a terra", r.munizioni}, {"casse", r.casse}, {"scelte", r.scelte}})
                    misure[k].v.push_back(v);
            } catch (const std::exception& e) {
                const std::lock_guard g(chiave);
                ++falliti, std::printf("%s\n", e.what());
            }
            const std::lock_guard g(chiave);
            for (std::string s : scarti) {
                if (const auto k = s.find(" in "); k != std::string::npos) s.resize(k);
                ++motivi[s];
            }
        });
        std::printf("%d semi, %d non validi\n", quanti, falliti.load());
        for (auto& [k, v] : misure) v.stampa(k.c_str());
        std::vector<std::pair<int, std::string>> ordine;
        for (const auto& [k, v] : motivi) ordine.emplace_back(-v, k);
        std::sort(ordine.begin(), ordine.end());
        for (std::size_t i = 0; i < ordine.size() && i < 25; ++i) std::printf("  scarto %5d  %s\n", -ordine[i].first, ordine[i].second.c_str());
        return falliti ? 1 : 0;
    }
    if (che == "gioca") {
        std::map<std::string, Misura> misure;
        int vinte = 0, perse = 0, ferme = 0;
        insieme(quanti, [&](int i) {
            const Richiesta q{primo + static_cast<std::uint32_t>(i), grandezza, quartiere};
            // stile: 0 di mezzo con l'MP40, 1 ombra con la P38 silenziata, 2 assalto con la rotante
            const auto stile = static_cast<Stile>(n > 6 ? std::atoi(a[6]) : 0);
            Corredo cor;
            if (stile == Stile::ombra) cor.armi = {Arma{Modello::pistola, Rarita::scelto, {Modulo::silenziatore, Modulo::mirino}, {}, 8}, Arma{}, Arma{}}, cor.mano = 0;
            if (stile == Stile::assalto) cor.armi[1] = {Modello::rotante, Rarita::comune, {}, {}, 60}, cor.scorta[1] = 90, cor.granate = 3;
            Mondo m(genera(q), q.seme, 7, cor);
            Pilota p(q.seme, 0.045f, 20, stile);
            const int limite = 20 * 60 * TIC;
            // con la luce di ogni punto: chi gioca di nascosto ha bisogno del buio, e i caduti si vedono secondo dove stanno
            Penombra luce(m.mappa());
            while (m.tempo < limite && m.esito == Esito::in_corso) {
                m.esposizione(luce.in(m.mappa(), m.g.p, m.corrente));
                for (Guardia& chi : m.guardie) if (!chi.viva() && (chi.tempo == 1 || m.tempo % 20 == 0)) chi.luce = luce.in(m.mappa(), chi.p, m.corrente);
                m.tic(p.decidi(m));
            }
            const std::lock_guard g(chiave);
            (m.esito == Esito::vinta ? vinte : m.esito == Esito::persa ? perse : ferme)++;
            if (m.esito == Esito::in_corso) std::printf("seme %u: fermo in %.1f,%.1f,%.2f chiavi %d leva %d corrente %d\n", q.seme, static_cast<double>(m.g.p.x), static_cast<double>(m.g.p.y), static_cast<double>(m.g.p.z), m.g.chiavi, m.leva, m.corrente);
            if (m.esito == Esito::vinta) misure["vinte: secondi"].v.push_back(static_cast<float>(m.tempo) / TIC), misure["vinte: salute"].v.push_back(static_cast<float>(m.g.salute)), misure["vinte: colpi rimasti"].v.push_back(static_cast<float>(m.g.arma().colpi + m.g.scorta[0])), misure["vinte: monete"].v.push_back(static_cast<float>(m.g.monete)), misure["vinte: casse aperte"].v.push_back(static_cast<float>(m.casse_aperte));
            misure["arma alla fine, pregio"].v.push_back(static_cast<float>(std::max({pregio(m.g.armi[0]), pregio(m.g.armi[1]), pregio(m.g.armi[2])})));
            misure["colpi sparati a testa"].v.push_back(static_cast<float>(m.g.sparati) / static_cast<float>(std::max(1, m.g.abbattuti)));
            for (const auto& [k, v] : std::map<std::string, int>{{"eliminazioni silenziose", m.g.silenziose}, {"allarmi", m.allarmi}, {"disarmati", m.g.disarmati}, {"colpi sparati", m.g.sparati}})
                misure[(m.esito == Esito::vinta ? "vinte: " : "perse: ") + k].v.push_back(static_cast<float>(v));
            if (m.esito == Esito::persa) misure["perse: secondi"].v.push_back(static_cast<float>(m.tempo) / TIC);
            misure["nemici abbattuti %"].v.push_back(100.0f * static_cast<float>(m.g.abbattuti) / static_cast<float>(std::max<std::size_t>(1, m.guardie.size())));
        });
        std::printf("%d partite: %d vinte, %d perse, %d ferme\n", quanti, vinte, perse, ferme);
        for (auto& [k, v] : misure) v.stampa(k.c_str());
        return ferme ? 1 : 0;
    }
    return 1;
}
