// Il mescolatore vero, senza altoparlanti: prove su riprese, eco e gesti; con una cartella come secondo argomento scrive le scene da ascoltare.
// ascolto <suoni> [<cartella> [asciutto]]   «asciutto»: come suonava prima della 063, un file solo per arma e niente eco
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>

#include "../app/gesti.hpp"
#include "nucleo/regole.hpp"
#include "piattaforma/audio.hpp"

using namespace officina;
namespace {
int guai = 0;
void prova(bool bene, const char* che) { if (!bene) ++guai, std::printf("NO  %s\n", che); }
constexpr int F = 32000, BLOCCO = 457;                      // un settantesimo di secondo: un tic
using Traccia = std::vector<float>;
double forza(const Traccia& t, double da, double a) { double s = 0; std::size_t i = static_cast<std::size_t>(da * F) * 2, j = std::min(t.size(), static_cast<std::size_t>(a * F) * 2), n = std::max<std::size_t>(1, j - i); for (; i < j; ++i) s += t[i] * t[i]; return std::sqrt(s / static_cast<double>(n)); }
Traccia rendi(Audio& a, double secondi, const std::function<void(int)>& tic) {
    Traccia t;
    float b[BLOCCO * 2];
    for (int k = 0; k < static_cast<int>(secondi * 70); ++k) { if (tic) tic(k); a.mescola(b, BLOCCO); t.insert(t.end(), b, b + BLOCCO * 2); }
    return t;
}
void scrivi(const std::string& p, const Traccia& t) {
    std::ofstream o(p, std::ios::binary);
    auto n = [&](std::uint32_t v, int q) { for (int k = 0; k < q; ++k) o.put(static_cast<char>(v >> (8 * k))); };
    o << "RIFF", n(static_cast<std::uint32_t>(36 + t.size() * 2), 4), o << "WAVEfmt ", n(16, 4), n(1, 2), n(2, 2), n(F, 4), n(F * 4, 4), n(4, 2), n(16, 2), o << "data", n(static_cast<std::uint32_t>(t.size() * 2), 4);
    for (const float x : t) n(static_cast<std::uint32_t>(static_cast<std::int32_t>(std::clamp(x, -1.0f, 1.0f) * 32767.0f)) & 0xffff, 2);
}
Giocatore con(Modello m) { Giocatore g; g.arma().modello = m; return g; }
}  // namespace

int main(int n, char** v) {
    if (n < 2) return 2;
    std::srand(7);
    const std::string suoni = v[1];
    const bool asciutto = n > 3;
    Audio a(suoni);
    Audio::Livelli l; l.musica = 0, l.tutto = 0.8f, l.eco = asciutto ? 0.0f : 1.0f;
    a.livelli(l);
    if (!asciutto) {
        for (int m = 1; m <= MODELLI; ++m) {                // ogni ricarica dice tutti i suoi gesti una volta sola, in ordine
            Giocatore g = con(static_cast<Modello>(m));
            const auto v_ = gesti_ricarica(g.arma().modello);
            prova(v_.size() >= 3, "ogni arma ha la sua ricarica");
            Mani mani;
            std::vector<const Gesto*> detti;
            auto segna = [&](const Gesto& q) { detti.push_back(&q); };
            for (int giro = 0; giro < 2; ++giro) {
                g.durata = 150;
                for (g.ricarica = 150; g.ricarica > 0; --g.ricarica) mani.tic(g, segna);
                g.da_sparo = 9999, mani.tic(g, segna);
                prova(detti.size() == v_.size() * static_cast<std::size_t>(giro + 1), "un gesto manca o si ripete");
            }
            for (std::size_t k = 1; k < detti.size() / 2; ++k) prova(detti[k]->quando > detti[k - 1]->quando, "gesti fuori ordine");
            for (const Gesto& q : v_) prova(a.c_e(q.suono), q.suono);
            detti.clear(), g.ricarica = 150;                // interrotta a un terzo cambiando arma: il resto tace
            for (int k = 0; k < 50; ++k, --g.ricarica) mani.tic(g, segna);
            const std::size_t finora = detti.size();
            g.ricarica = 0, g.cambio = 20, mani.tic(g, segna);
            prova(detti.size() == finora, "una ricarica interrotta continua a suonare");
        }
        for (const Gesto& q : gesti_otturatore()) prova(a.c_e(q.suono), q.suono);
        for (const char* q : {"sparo_pistola", "sparo", "sparo_fucile", "sparo_rotante", "sparo_doppietta", "smorzato", "nemico_pistola", "nemico_mitra", "nemico_fucile"}) prova(a.c_e(std::string(q) + "~1") && a.c_e(std::string(q) + "~2"), q);
        // due colpi di fila non sono mai la stessa ripresa
        a.stanza(0.3f, 0, 0.3f);
        Traccia prima;
        for (int k = 0; k < 12; ++k) {
            a.nel_mondo("sparo", 0.4f);
            Traccia t = rendi(a, 1.0, nullptr);
            prova(t != prima, "la stessa ripresa due volte di fila"), prima = std::move(t);
        }
        // l'eco si sente, si spegne, e una sala dura piu' di uno stanzino
        auto coda = [&](float dura, float quanto) { a.stanza(dura, quanto, 0.35f), rendi(a, 3, nullptr); a.nel_mondo("mec_innesto", 0.8f); return rendi(a, 6, nullptr); };
        const Traccia no = coda(0.4f, 0), poco = coda(0.4f, 0.3f), tanto = coda(2.0f, 0.3f);
        prova(forza(no, 0.6, 1.0) < 1e-5, "senza eco resta qualcosa"), prova(forza(tanto, 0.6, 1.0) > 4 * forza(poco, 0.6, 1.0), "la sala non dura di piu'");
        prova(forza(tanto, 5, 6) < 1e-4, "l'eco non si spegne");
        for (const float x : tanto) if (!std::isfinite(x)) { prova(false, "numeri guasti"); break; }
        // una mod che copre uno sparo lo copre tutto
        a.copri({{"sparo", suoni + "/vuoto.wav"}, {"sparo_nemico", suoni + "/vuoto.wav"}});
        prova(a.coperto("sparo") && !a.c_e("sparo~1") && a.c_e("sparo_fucile~1") && !a.c_e("nemico_mitra") && !a.c_e("nemico_fucile.lontano"), "la mod non copre le riprese");
        a.copri({});
        prova(a.c_e("sparo~1") && !a.coperto("sparo"), "togliendo la mod non torna tutto");
    }
    if (n > 2) {
        const std::string via = v[2];
        std::filesystem::create_directories(via);
        struct Arma_ { Modello m; const char *nome, *suono; int colpi; };
        for (const Arma_& q : {Arma_{Modello::pistola, "pistola", "sparo_pistola", 4}, {Modello::mitra, "mitra", "sparo", 12}, {Modello::fucile, "fucile", "sparo_fucile", 2}, {Modello::rotante, "rotante", "sparo_rotante", 22},
                               {Modello::doppietta, "doppietta", "sparo_doppietta", 2}, {Modello::balestra, "balestra", "corda", 1}, {Modello::segnalatore, "razzo", "sparo_razzo", 1}, {Modello::lanciafiamme, "fiamme", "getto", 20}}) {
            Giocatore g = con(q.m);
            const Scheda s = g.mia();
            a.zitto(), a.stanza(0.75f, 0.24f, 0.4f), rendi(a, 1, nullptr);
            Mani mani;
            int sparati = 0, attesa = 14, dopo = -1;
            g.da_sparo = 9999, g.ricarica = 0;
            const int passo = q.m == Modello::pistola ? 26 : std::max(2, s.cadenza);
            const double dura = (14 + q.colpi * passo + 70 + s.ricarica) / 70.0 + 0.8;
            const Traccia t = rendi(a, dura, [&](int) {
                ++g.da_sparo;
                if (sparati < q.colpi && --attesa <= 0) {
                    a.nel_mondo(q.suono, 0.62f, 0, 0, 0.97f + 0.06f * static_cast<float>(std::rand() % 100) / 100.0f), g.da_sparo = 0, attesa = passo;
                    if (asciutto && q.m == Modello::fucile) a.nel_mondo("otturatore", 0.62f);
                    if (++sparati == q.colpi) dopo = passo + 50;
                } else if (dopo > 0 && --dopo == 0) { g.ricarica = g.durata = s.ricarica; if (asciutto) a.nel_mondo("ricarica", 1.0f); }
                else if (g.ricarica > 0) --g.ricarica;
                if (!asciutto) mani.tic(g, [&](const Gesto& w) { a.nel_mondo(w.suono, 0.55f * w.forza, 0.12f, 0, w.tono); });
            });
            scrivi(via + "/" + q.nome + ".wav", t);
        }
        for (const char* q : {"nemico_pistola", "nemico_mitra", "nemico_fucile"}) {        // tre colpi vicini, tre da lontano
            a.zitto(), rendi(a, 1, nullptr);
            scrivi(via + "/" + q + ".wav", rendi(a, 5.5, [&](int k) {
                if (k % 60 != 10 || k > 350) return;
                const bool lungi = k > 180;
                const float vol = (lungi ? 0.35f : 0.85f) * 0.62f;
                if (asciutto) a.nel_mondo("sparo_nemico", vol, 0.3f, lungi ? 0.45f : 0.1f);
                else if (lungi) a.nel_mondo(std::string(q) + ".lontano", vol * 0.95f, 0.3f, 0.3f), a.nel_mondo(q, vol * 0.3f, 0.3f, 0.45f);
                else a.nel_mondo(q, vol, 0.3f, 0.1f);
            }));
        }
        a.zitto(), rendi(a, 1, nullptr);
        scrivi(via + "/silenziata.wav", rendi(a, 3, [&](int k) { if (k % 40 == 10 && k < 170) a.nel_mondo("smorzato", 0.62f); }));
        const float STANZE[][3] = {{0.45f, 0.21f, 0.32f}, {1.6f, 0.30f, 0.5f}, {0.6f, 0.06f, 0.55f}};
        for (int k = 0; k < 3 && !asciutto; ++k) {
            a.zitto(), a.stanza(STANZE[k][0], STANZE[k][1], STANZE[k][2]), rendi(a, 2, nullptr);
            scrivi(via + "/stanza" + std::to_string(k) + ".wav", rendi(a, 3.5, [&](int t) { if (t == 10 || t == 100) a.nel_mondo("sparo_fucile", 0.62f); }));
        }
    }
    std::printf(guai ? "%d guai\n" : "tutto a posto\n", guai);
    return guai ? 1 : 0;
}
