// Le figure dei nemici: ogni gesto da ogni lato, e girato dalla parte giusta. Si leggono i pacchetti veri.
#include <fstream>
#include <set>

#include "doctest/doctest.h"
#include "scena.hpp"

using namespace officina;

namespace {
constexpr float PI = 3.14159265f;
const std::string PALETTE = "fonderia";

// Da che parte guarda una figura vista di lato: i punti di pelle del viso stanno davanti al centro della testa
float muso(const Immagine& q, const Palette& p) {
    const int fine = q.h * 17 / 100;
    float viso = 0, testa = 0;
    int n = 0, t = 0;
    for (int x = 0; x < q.w; ++x)
        for (int y = 0; y < fine; ++y) {
            const std::uint8_t c = q.colonna(x)[y];
            if (c == VUOTO) continue;
            testa += static_cast<float>(x), ++t;
            const Rgb k = p.rgb(c);
            if (k[0] > 120 && k[0] > k[1] + 25 && k[1] > k[2] + 15 && k[0] < k[2] * 3) viso += static_cast<float>(x), ++n;
        }
    return n && t ? viso / static_cast<float>(n) - testa / static_cast<float>(t) : 0;
}
}  // namespace

TEST_SUITE("figure") {
    constexpr Tipo TUTTI[] = {Tipo::guardia, Tipo::ss, Tipo::ufficiale, Tipo::mutante, Tipo::cane};
    // il nome dell'immagine che il motore disegna, con la stessa ricerca della scena
    std::string quadro(const Risorse& r, const Aspetto_nemico& f, int v16) {
        const int v8 = (v16 + 1) / 2 % 8;
        const std::string pieno = f.nome + "." + std::to_string(f.vecchia ? v8 : v16);
        if (r.trova(pieno)) return pieno;
        return f.vecchia ? f.nome : f.nome + "." + std::to_string(v8 * 2);
    }
    TEST_CASE("ogni gesto esiste da ogni lato, e chi non ci sta di fronte non guarda in camera") {
        const std::string dati = DATI;
        const bool locale = std::ifstream(dati + "/locale/cast.pak").good() && std::ifstream(dati + "/locale/guardia.pak").good();
        Risorse r;
        r.leggi(dati + "/serie/oggetti.pak"), r.leggi(dati + "/serie/soldati.pak");
        if (locale) r.leggi(dati + "/locale/guardia.pak"), r.leggi(dati + "/locale/cast.pak");
        r.colora(Palette::carica(dati + "/palette/" + PALETTE + ".pal"));
        std::set<std::string> fatte;                         // una figura si controlla una volta per lato, non per ogni caso che la chiama
        for (const bool classica : {false, true}) {
            if (classica && !locale) continue;
            for (const Tipo tipo : TUTTI)
                for (int fase = 0; fase <= static_cast<int>(Fase::morto); ++fase)
                    for (int casi = 0; casi < 96; ++casi) {
                        Guardia a;
                        a.tipo = tipo, a.fase = static_cast<Fase>(fase), a.allertata = a.fase != Fase::ronda;
                        a.cammina = casi & 1, a.gamba = casi & 2, a.bocconi = casi & 4, a.braccio = casi / 8 % 3, a.arma.modello = casi / 24 % 2 ? Modello::pistola : Modello::mitra;
                        for (const int tempo : {0, 3, 8, 17, 30, 40, 200}) {
                            a.tempo = tempo, a.da_sparo = a.fase == Fase::spara ? tempo : casi / 48 ? 1000 : 60, a.passo = static_cast<float>(tempo) * 0.11f;
                            for (int v = 0; v < 16; ++v) {
                                const Aspetto_nemico f = figura_nemico(a, static_cast<std::size_t>(casi), classica, v);
                                if (!fatte.insert(f.nome + (f.vecchia ? "/" : ":") + std::to_string(v)).second) continue;
                                const std::string n = quadro(r, f, v), fine = n.substr(n.find_last_of('.') + 1);
                                CAPTURE(n);
                                CAPTURE(v);
                                REQUIRE(r.trova(n) != nullptr);
                                if (v == 0) continue;
                                CHECK(fine.find_first_not_of("0123456789") == std::string::npos);        // senza numero è quella frontale: solo per chi ci sta davanti
                                if (v >= 2 && v <= 14) CHECK(fine != "0");
                                const Immagine &q = r.prendi(n), &davanti = r.prendi(quadro(r, figura_nemico(a, static_cast<std::size_t>(casi), classica, 0), 0));
                                if (v >= 2 && v <= 14) CHECK((q.w != davanti.w || q.h != davanti.h || q.pix != davanti.pix));
                            }
                        }
                    }
        }
        CHECK(fatte.size() > 2000);
    }
    TEST_CASE("di lato si guarda dalla parte giusta: vista a un quarto di giro, il viso è a sinistra") {
        const std::string dati = DATI;
        const Palette p = Palette::carica(dati + "/palette/" + PALETTE + ".pal");
        Risorse r;
        r.leggi(dati + "/serie/soldati.pak"), r.colora(p);
        auto specchio = [&](const std::string& sinistra, const std::string& destra) { return muso(r.prendi(destra), p) - muso(r.prendi(sinistra), p); };
        for (const std::string chi : {"guardia", "ss", "ufficiale"}) {
            CAPTURE(chi);
            CHECK(specchio("n." + chi + ".fermo.4", "n." + chi + ".fermo.12") > 1.0f);
        }
        for (const std::string chi : {"guardia", "ss", "ufficiale", "mutante"}) {           // la fiammata esce dalla stessa parte
            const Immagine &a = r.prendi("n." + chi + ".fuoco0.4"), &b = r.prendi("n." + chi + ".fuoco0.12");
            CAPTURE(chi);
            CHECK(a.ax > a.w - a.ax + 20);
            CHECK(b.ax < b.w - b.ax - 20);
        }
        if (!std::ifstream(dati + "/locale/cast.pak").good() || !std::ifstream(dati + "/locale/guardia.pak").good()) return;
        r.leggi(dati + "/locale/guardia.pak"), r.leggi(dati + "/locale/cast.pak"), r.colora(p);
        for (const std::string chi : {"guardia", "ss", "ufficiale"}) {
            CAPTURE(chi);
            CHECK(specchio(chi + ".fermo.2", chi + ".fermo.6") > 1.0f);
        }
    }
    TEST_CASE("la vista scelta gira con chi guarda: chi punta alla destra dello schermo si vede a tre quarti di giro") {
        const Punto occhio{0, 0, 0}, p{5, 0, 0};             // si guarda verso est: la destra dello schermo è il sud, +y
        CHECK(vista_di(PI, p, occhio, 16) == 0);
        CHECK(vista_di(0, p, occhio, 16) == 8);
        CHECK(vista_di(PI / 2, p, occhio, 16) == 12);
        CHECK(vista_di(-PI / 2, p, occhio, 16) == 4);
    }
}
