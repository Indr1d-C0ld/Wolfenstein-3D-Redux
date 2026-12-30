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
#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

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
    const int coda = che == "gioca" ? 7 : 6;                // in fondo, se si vuole: carattere del piano (0-5) e grado (0-6)
    const auto carattere = static_cast<Indole>(n > coda ? std::clamp(std::atoi(a[coda]), 0, 5) : 0);
    const int incarico = n > coda + 2 ? std::clamp(std::atoi(a[coda + 2]), -1, static_cast<int>(Incarico::QUANTI) - 1) : 0;      // -1: uno per seme
    const int grado = n > coda + 1 ? std::atoi(a[coda + 1]) : 0;
    auto richiesta = [&](std::uint32_t seme) { Richiesta r{seme, grandezza, quartiere}; r.carattere = carattere, r.grado = grado, r.capo = "Comandante", r.incarico = static_cast<Incarico>(incarico < 0 ? 1 + seme % 7 : static_cast<std::uint32_t>(incarico)); return r; };
    if (che == "scrivi") {
        std::vector<std::string> scarti;
        int prove = 0;
        const Mappa m = genera(richiesta(primo), &prove, &scarti);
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
            const Richiesta q = richiesta(primo + static_cast<std::uint32_t>(i));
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
            const Richiesta q = richiesta(primo + static_cast<std::uint32_t>(i));
            // stile: 0 di mezzo con l'MP40, 1 ombra con la P38 silenziata, 2 assalto con la rotante
            const auto stile = static_cast<Stile>(n > 6 ? std::atoi(a[6]) : 0);
            Corredo cor;
            if (stile == Stile::ombra) cor.armi = {Arma{Modello::pistola, Rarita::scelto, {Modulo::silenziatore, Modulo::mirino}, {}, 8}, Arma{}, Arma{}}, cor.mano = 0;
            if (stile == Stile::assalto) cor.armi[1] = {Modello::rotante, Rarita::comune, {}, {}, 60}, cor.scorta[1] = 90, cor.granate = 3;
            Mondo m(genera(q), q.seme, 7, cor);
            if (std::getenv("SENZAVITA")) m.faccende = false;       // per confronto: tutti ai loro posti
            if (std::getenv("NEUTRI")) for (Guardia& chi : m.guardie) chi.animo = {}, chi.tempra = Tempra::ligio;       // per confronto: tutti uguali
            Pilota p(q.seme, 0.045f, 20, stile);
            p.svolge(!std::getenv("PIGRO"));                 // per confronto: tira dritto verso l'uscita
            const int limite = 20 * 60 * TIC;
            // con la luce di ogni punto: chi gioca di nascosto ha bisogno del buio, e i caduti si vedono secondo dove stanno
            Penombra luce(m.mappa());
            std::size_t buie = 0;
            while (m.tempo < limite && m.esito == Esito::in_corso) {
                if (m.buie.size() != buie) buie = m.buie.size(), luce.scorda();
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
            if (m.impegno.quale != Incarico::nessuno) {
                const std::string che_ = std::string("incarico ") + nome(m.impegno.quale);
                if (m.esito == Esito::vinta) misure[che_ + ", vinte: fatto %"].v.push_back(m.compiuto() ? 100.0f : 0.0f), misure[che_ + ", vinte: mancato %"].v.push_back(m.impegno.stato == Impegno::mancato ? 100.0f : 0.0f);
                misure[che_ + ": vinte %"].v.push_back(m.esito == Esito::vinta ? 100.0f : 0.0f);
                if (m.impegno.stato == Impegno::fatto) misure[che_ + ": secondi"].v.push_back(static_cast<float>(m.impegno.quando) / TIC), misure[che_ + ": di nascosto %"].v.push_back(m.impegno.di_nascosto ? 100.0f : 0.0f), misure[che_ + ": rotti"].v.push_back(static_cast<float>(m.impegno.spaccati));
            }
            if (m.esito == Esito::persa) misure["perse: secondi"].v.push_back(static_cast<float>(m.tempo) / TIC);
            constexpr const char* GESTI[] = {"assalti", "giri di lato", "attese al varco", "fughe", "nascondigli frugati", "ire"};
            for (std::size_t k = 0; k < m.gesti.size(); ++k) misure[std::string("carattere: ") + GESTI[k]].v.push_back(static_cast<float>(m.gesti[k]));
            misure["nemici abbattuti %"].v.push_back(100.0f * static_cast<float>(m.g.abbattuti) / static_cast<float>(std::max<std::size_t>(1, m.guardie.size())));
        });
        std::printf("%d partite: %d vinte, %d perse, %d ferme\n", quanti, vinte, perse, ferme);
        for (auto& [k, v] : misure) v.stampa(k.c_str());
        return ferme ? 1 : 0;
    }
    if (che == "vita") {                                    // vita primo quanti [grandezza] [quartiere]: che cosa fanno i soldati in sei minuti, se nessuno li disturba
        std::map<std::string, Misura> misure;
        insieme(quanti, [&](int i) {
            const Richiesta q = richiesta(primo + static_cast<std::uint32_t>(i));
            Mondo m(genera(q), q.seme);
            if (std::getenv("SENZAVITA")) m.faccende = false;
            Penombra luce(m.mappa());
            std::map<std::string, float> v;
            std::vector<Faccenda> prima(m.guardie.size()), andava(m.guardie.size());
            int attivi = 0, passi = 0, muri = 0, sovrapposti = 0;
            float occupati = 0;
            const int limite = 6 * 60 * TIC;
            while (m.tempo < limite && m.esito == Esito::in_corso) {
                m.esposizione(0), m.tic({});
                if (m.tempo == 1) for (const Guardia& b : m.guardie) attivi += b.turno.attivo, v["all'arrivo, occupati %"] += b.turno.fa != Faccenda::nessuna;
                for (const Colloquio& c : m.colloqui) v["dialoghi"] += c.riga == 0 && c.tempo == 1 && !c.righe.empty(), v["brusii"] += c.righe.empty() && c.tempo == 1;
                for (std::size_t k = 0; k < m.guardie.size(); ++k) {
                    const Turno& t = m.guardie[k].turno;
                    if (t.fa != prima[k] && t.fa != Faccenda::nessuna) v[std::string("fa: ") + nome(t.fa)] += 1;
                    if (andava[k] != Faccenda::nessuna && t.va == Faccenda::nessuna && t.fa == Faccenda::nessuna) v["rinunce"] += 1;
                    prima[k] = t.fa, andava[k] = t.va;
                }
                if (m.tempo % TIC) continue;
                ++passi;
                for (std::size_t k = 0; k < m.guardie.size(); ++k) {
                    const Guardia& b = m.guardie[k];
                    occupati += b.turno.fa != Faccenda::nessuna, muri += b.viva() && m.mappa().at(static_cast<int>(b.p.x), static_cast<int>(b.p.y)).muro;
                    v["allertati"] = std::max(v["allertati"], static_cast<float>(m.allarmi));
                    for (std::size_t j = 0; j < k; ++j)
                        if (const Guardia& c = m.guardie[j]; b.viva() && c.viva() && std::hypot(b.p.x - c.p.x, b.p.y - c.p.y) < 0.2f && std::abs(b.p.z - c.p.z) < 0.5f && ++sovrapposti % 20 == 1 && std::getenv("PARLA"))
                            std::printf("seme %u, secondo %d: %s «%s» va «%s» sopra %s «%s» va «%s» in %.1f %.1f\n", q.seme, m.tempo / TIC, nome(b.tipo), nome(b.turno.fa), nome(b.turno.va), nome(c.tipo), nome(c.turno.fa), nome(c.turno.va), static_cast<double>(b.p.x), static_cast<double>(b.p.y));
                }
            }
            v["all'arrivo, occupati %"] *= 100.0f / static_cast<float>(std::max(1, attivi)), v["in media, occupati %"] = 100.0f * occupati / static_cast<float>(std::max(1, attivi * passi));
            v["dentro un muro"] = static_cast<float>(muri), v["uno sull'altro"] = static_cast<float>(sovrapposti);
            const std::lock_guard g(chiave);
            for (const auto& [k, x] : v) misure[k].v.push_back(x);
        });
        for (auto& [k, v] : misure) v.stampa(k.c_str());
        return 0;
    }
    if (che == "notte") {                                   // notte primo quanti [stile] [di fila]: spedizioni intere, dalle dieci all'uscita; di fila: più notti con la stessa carriera
        const int fila = n > 5 ? std::clamp(std::atoi(a[5]), 1, 40) : 0;
        const auto stile = static_cast<Stile>(n > 4 ? std::clamp(std::atoi(a[4]), 0, 2) : 0);
        std::map<std::string, Misura> misure;
        int finite = 0, prima_dell_alba = 0, guasti = 0;
        insieme(quanti, [&](int i) {
            Carriera vita;
            Cronista cronista(vita);                        // la data è il numero della notte: si legge quando arriva ciascun obiettivo
            std::string cammino;
            bool finito = false;
            for (int turno = 0; turno < std::max(1, fila); ++turno) {
            Spedizione s(primo + static_cast<std::uint32_t>(i + 1000 * turno));
            Caso d(s.seme ^ 0x3c6ef372u);
            auto istruisci = [&](Corredo& c) { if (fila) c.innati = vita.vantaggi(s.rigore), c.raccolta = vita.raccolta(), c.mestiere = vita.mestiere(), c.rivesti(); };
            if (fila) for (int giro = 0; giro < 40 && vita.liberi() > 0; ++giro) vita.impara(d.fino(PERIZIE));       // a caso: chi gioca sceglie meglio
            if (fila) {                                     // si comincia con quella che si conosce meglio, pistola e mitra a parte
                vita.preferita = Modello::niente;
                Modello mia = Modello::niente;
                for (int k = static_cast<int>(Modello::fucile); k <= MODELLI; ++k) if (const auto q = static_cast<Modello>(k); vita.confidenza(q) >= std::max(PER_COMINCIARE, mia == Modello::niente ? 0 : vita.confidenza(mia))) mia = q;
                vita.preferisci(mia), vita.arma_la_notte(s.corredo), vita.arma_la_notte(s.arrivo);
                Rifugio& r = vita.casa;                     // e con ciò che offre il Mulino: l'arma migliore, un pacco, un contratto a caso
                for (std::size_t k = 0; k < r.rastrelliera.size(); ++k) if (r.scelta < 0 || pregio(r.rastrelliera[k]) > pregio(r.rastrelliera[static_cast<std::size_t>(r.scelta)])) r.scelta = static_cast<int>(k);
                for (int k = 0; k < quanti_pacchi(vita); ++k) prepara(vita, static_cast<Pacco>(k));
                if (const auto v = bacheca(vita); !v.empty()) firma(vita, v[static_cast<std::size_t>(d.fino(static_cast<int>(v.size())))]);
                ++vita.conti[static_cast<std::size_t>(Conto::notti)], parti(vita, s);
            }
            istruisci(s.corredo), istruisci(s.arrivo);
            cronista.data(turno + 1), cronista.carriera();
            const int esperienza = vita.esperienza;
            std::string diario;
            int tentativi = 0, guasto = 0, comandanti = 0, murati = 0;
            std::array<int, 3> prove_capo{};
            while (s.stato != Spedizione::Stato::finita && !guasto) {
                if (s.stato == Spedizione::Stato::mappa) {
                    // in bottega: prima ciò che tiene in vita, poi le armi
                    auto banco = s.banco();
                    for (std::size_t k = 0; k < banco.size(); ++k)
                        if (const auto t = banco[k].tipo; (t == Offerta::medico && s.corredo.salute < 80) || (t == Offerta::modulo && s.corredo.monete > 4000) || (t == Offerta::cura && s.corredo.monete > 1500) || t == Offerta::arma || (t == Offerta::corti && s.corredo.scorta[0] < 80) || (t == Offerta::granata && s.corredo.monete > 3000)) if (s.acquista(banco, k) && fila) cronista.notte(s, true);
                    if (s.corredo.salute < 65 && s.minuti + Spedizione::RIPOSO < Spedizione::ALBA - 60) s.riposa();
                    std::vector<int> aperte;
                    for (int k = 0; k < static_cast<int>(s.piani[static_cast<std::size_t>(s.riga)].size()); ++k) if (s.aperto(k)) aperte.push_back(k);
                    if (aperte.empty()) { guasto = 1; break; }
                    // chiudere e riaprire il gioco non deve cambiare niente
                    const auto letta = Spedizione::leggi(s.scrivi());
                    if (!letta || letta->scrivi() != s.scrivi()) { guasto = 2; break; }
                    s = *letta, istruisci(s.corredo), istruisci(s.arrivo);           // perizie e raccolta stanno nel profilo, non nella notte
                    s.entra(aperte[static_cast<std::size_t>(d.fino(static_cast<int>(aperte.size())))]);
                }
                const Piano p = s.attuale();
                const Richiesta q = s.richiesta(p);
                Mondo m(genera(q), q.seme + static_cast<std::uint32_t>(tentativi) * 7919u, 7, s.corredo);
                s.prepara(m), cronista.comincia(Origine::notte);
                Pilota pilota(q.seme + static_cast<std::uint32_t>(tentativi), 0.045f, 20, stile);
                pilota.svolge(!std::getenv("PIGRO"));
                Penombra luce(m.mappa());
                std::size_t buie = 0;
                while (m.tempo < 20 * 60 * TIC && m.esito == Esito::in_corso) {
                    if (m.buie.size() != buie) buie = m.buie.size(), luce.scorda();
                    m.esposizione(luce.in(m.mappa(), m.g.p, m.corrente));
                    for (Guardia& chi : m.guardie) if (!chi.viva() && (chi.tempo == 1 || m.tempo % 20 == 0)) chi.luce = luce.in(m.mappa(), chi.p, m.corrente);
                    m.tic(pilota.decidi(m));
                    if (fila) cronista.tic(m, &s);
                    if (m.tempo % 20 == 0) for (const Guardia& chi : m.guardie) murati += chi.viva() && m.mappa().at(static_cast<int>(chi.p.x), static_cast<int>(chi.p.y)).muro;
                }
                if (murati) { guasto = 6, diario += " guardia nel muro, seme " + std::to_string(q.seme); break; }
                if (fila) cronista.chiude(m, vita.chiudi(m, m.tempo, p.grandezza, q.grado, s.rigore, false), &s), istruisci(m.g);
                if (m.esito == Esito::vinta) {
                    if (p.capo()) prove_capo[static_cast<std::size_t>(comandanti++)] = tentativi + 1;
                    if (p.capo() && m.comandante() >= 0) { guasto = 3; break; }
                    diario += std::string(" ") + nome(p.carattere)[0] + std::to_string(p.grandezza) + (tentativi ? "x" + std::to_string(tentativi + 1) : "");
                    s.superato(m, m.tempo), tentativi = 0;
                } else if (m.esito == Esito::in_corso) {
                    guasto = 4, diario += " fermo nel seme " + std::to_string(q.seme) + " misura " + std::to_string(q.grandezza) + " carattere " + nome(q.carattere);
                    char r[220];
                    const int capo_ = m.comandante();
                    std::snprintf(r, sizeof r, " in %.1f %.1f %.1f, %d vivi, arma %d con %d colpi, scorte %d e %d, salute %d", m.g.p.x, m.g.p.y, m.g.p.z, m.vive(), static_cast<int>(m.g.arma().modello), m.g.arma().colpi, m.g.scorta[0], m.g.scorta[1], m.g.salute), diario += r;
                    if (capo_ >= 0) { const Guardia& c = m.guardie[static_cast<std::size_t>(capo_)]; std::snprintf(r, sizeof r, ", comandante in %.1f %.1f con %d su %d, fase %d da %d tic, cammina %d", c.p.x, c.p.y, c.vita, c.massima, static_cast<int>(c.fase), c.tempo, c.cammina), diario += r; }
                } else {
                    s.caduto(m);
                    if (++tentativi > 25) guasto = 5;
                }
            }
            const std::lock_guard g(chiave);
            if (guasto) { ++guasti, std::printf("notte %u: guasto %d alla riga %d,%s\n", s.seme, guasto, s.riga, diario.c_str()); return; }
            ++finite, prima_dell_alba += !s.alba();
            if (fila) {
                const Rientro e = rincasa(vita, s);
                for (bool fatto = true; fatto;) {           // subito il lavoro che costa meno, dal dormitorio in su
                    fatto = false;
                    int meno = -1;
                    for (int k = STANZE - 1; k >= 0; --k) if (const int q = costo(vita, static_cast<Stanza>(k)); q && (meno < 0 || q < costo(vita, static_cast<Stanza>(meno)))) meno = k;
                    if (meno >= 0) fatto = costruisci(vita, static_cast<Stanza>(meno));
                }
                misure["casa, marchi a notte"].v.push_back(static_cast<float>(e.totale())), misure["casa, armi a notte"].v.push_back(static_cast<float>(e.armi.size()));
                if (s.contratto >= 0) misure["casa, contratti onorati su cento"].v.push_back(e.onorato ? 100.0f : 0.0f);
                if (vita.casa.fatte() == STANZE * GRADI_STANZA && !finito) finito = true, misure["casa, notti per finirla"].v.push_back(static_cast<float>(turno + 1));
            }
            if (fila) vita.registra(s), cronista.notte(s), cammino += " " + std::to_string(vita.esperienza - esperienza) + "/L" + std::to_string(vita.livello());
            if (fila && turno + 1 == fila) {
                std::printf("carriera %d: esperienza e livello notte per notte%s | %d reperti diversi su %d, livelli di perizia %d, voti S %d A %d B %d C %d D %d, %d cadute\n", i, cammino.c_str(), static_cast<int>(std::count_if(vita.pezzi.begin(), vita.pezzi.end(), [](int k) { return k > 0; })), static_cast<int>(vita.conto(Conto::reperti) + vita.conto(Conto::doppioni)), vita.addestramento.spesi(), static_cast<int>(vita.conto(Conto::voto_s)), static_cast<int>(vita.conto(Conto::voto_a)), static_cast<int>(vita.conto(Conto::voto_b)), static_cast<int>(vita.conto(Conto::voto_c)), static_cast<int>(vita.conto(Conto::voto_d)), static_cast<int>(vita.conto(Conto::cadute)));
                std::printf("  %d obiettivi, notte per notte:", vita.raggiunti());
                for (int sera = 1; sera <= fila; ++sera) {
                    std::printf(" [%d]", sera);
                    for (int k = 0; k < OBIETTIVI; ++k) if (vita.obiettivi[static_cast<std::size_t>(k)] == sera) std::printf(" %s", obiettivo(k).sigla);
                }
                std::printf("\n ");
                for (std::size_t k = 0; k < vita.conti.size(); ++k) std::printf(" %s %lld", officina::chiave(static_cast<Conto>(k)), static_cast<long long>(vita.conti[k]));
                std::printf("\n");
            }
            if (!fila) std::printf("notte %u: fuori alle %s, %d cadute,%s | %s\n", s.seme, s.ora().c_str(), s.cadute, diario.c_str(), finale(s).titolo.c_str());
            for (const auto& [k, v] : std::map<std::string, int>{{"cadute", s.cadute}, {"incarichi compiuti", s.incarichi()}, {"soste", s.soste}, {"minuti sull'orologio", s.minuti}, {"minuti di gioco", s.tempo / 60}, {"abbattuti", s.abbattuti}, {"segreti", s.segreti}, {"moneta alla fine", s.corredo.monete}, {"ufficiali che tornavano, caduti", s.traditi},
                                                                 {"prove, primo comandante", prove_capo[0]}, {"prove, secondo comandante", prove_capo[1]}, {"prove, terzo comandante", prove_capo[2]}, {"arma alla fine, pregio", std::max({pregio(s.corredo.armi[0]), pregio(s.corredo.armi[1]), pregio(s.corredo.armi[2])})}})
                misure[k].v.push_back(static_cast<float>(v));
            }
        });
        std::printf("%d notti: %d finite, %d prima dell'alba, %d guaste\n", quanti, finite, prima_dell_alba, guasti);
        for (auto& [k, v] : misure) v.stampa(k.c_str());
        return guasti ? 1 : 0;
    }
    return 1;
}
