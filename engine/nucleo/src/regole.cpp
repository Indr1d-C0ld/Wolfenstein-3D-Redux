#include "nucleo/regole.hpp"

#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace officina {

namespace {
// Una misura: come si chiama, dove sta, fra quali limiti
struct Misura { const char* nome; int Scheda::*intera; float Scheda::*reale; bool Scheda::*si; float minimo, massimo; };
constexpr Misura ARMI[] = {
    {"danno", &Scheda::danno, nullptr, nullptr, 1, 500}, {"sorte", &Scheda::sorte, nullptr, nullptr, 1, 200}, {"testa", &Scheda::testa, nullptr, nullptr, 1, 999},
    {"cadenza", &Scheda::cadenza, nullptr, nullptr, 2, 300}, {"caricatore", &Scheda::caricatore, nullptr, nullptr, 1, 200}, {"ricarica", &Scheda::ricarica, nullptr, nullptr, 20, 600}, {"avvio", &Scheda::avvio, nullptr, nullptr, 0, 120},
    {"cono", nullptr, &Scheda::cono, nullptr, 0, 0.3f}, {"moto", nullptr, &Scheda::moto, nullptr, 0, 0.3f}, {"apre", nullptr, &Scheda::apre, nullptr, 0, 0.3f}, {"calcio", nullptr, &Scheda::calcio, nullptr, 0, 8},
    {"rumore", nullptr, &Scheda::rumore, nullptr, 0, 60}, {"peso", nullptr, &Scheda::peso, nullptr, 0.4f, 1.4f}, {"cala", nullptr, &Scheda::cala, nullptr, 0, 0.3f}, {"gittata", nullptr, &Scheda::gittata, nullptr, 2, 80},
    {"pallini", &Scheda::pallini, nullptr, nullptr, 1, 24}, {"automatica", nullptr, nullptr, &Scheda::automatica, 0, 1}, {"trapassa", nullptr, nullptr, &Scheda::trapassa, 0, 1}};
struct Dote_ { const char* nome; int Tratti::*intera; float Tratti::*reale; float minimo, massimo; };
constexpr Dote_ NEMICI[] = {{"vita", &Tratti::vita, nullptr, 1, 5000}, {"svelto", nullptr, &Tratti::svelto, 0.3f, 2.5f}, {"mira", &Tratti::mira, nullptr, -20, 60}, {"raffica", &Tratti::raffica, nullptr, 0, 12},
                            {"danno", &Tratti::danno, nullptr, 0, 90}, {"piega", &Tratti::piega, nullptr, 0, 100}, {"saldo", nullptr, &Tratti::saldo, 0, 3}};
constexpr const char* AMBIENTE[] = {"muri", "porte", "arredi", "scoppi"};
static_assert(std::size(AMBIENTE) == Regole::AMBIENTE);
constexpr const char* FISICA[] = {"gravita", "spinte", "urti"};
static_assert(std::size(FISICA) == Regole::FISICA);
constexpr const char* VITA[] = {"pause", "parole", "sonno"};
static_assert(std::size(VITA) == Regole::VITA);

Regole& tavola() { static Regole r = di_serie(); return r; }
std::string corto(float v) { std::ostringstream o; o.imbue(std::locale::classic()), o << std::setprecision(5) << v; return o.str(); }
bool numero(const std::string& s, float& v) {               // mai la virgola del sistema: il file è uguale dappertutto
    const auto [p, e] = std::from_chars(s.data(), s.data() + s.size(), v);
    return e == std::errc{} && p == s.data() + s.size() && std::isfinite(v);
}
}  // namespace

const Regole& di_serie() {
    static const Regole r = [] {
        Regole q;
        q.armi[0] = Scheda{}, q.armi[0].danno = 0;
        q.armi[static_cast<std::size_t>(Modello::pistola)] = {26, 10, 78, 13, 8, 62, 0, 0.006f, 0.004f, 0.035f, 1.5f, 24.0f, 1.04f, 0.024f, false, false, Calibro::corto, 12, 0.46f};
        q.armi[static_cast<std::size_t>(Modello::mitra)] = {15, 9, 48, 8, 24, 84, 0, 0.010f, 0.006f, 0.055f, 1.0f, 30.0f, 1.0f, 0.020f, true, false, Calibro::corto, 20, 0.50f};
        q.armi[static_cast<std::size_t>(Modello::fucile)] = {82, 20, 190, 66, 5, 126, 0, 0.0025f, 0.012f, 0.040f, 3.4f, 36.0f, 0.96f, 0.004f, false, true, Calibro::lungo, 45, 0.54f};
        q.armi[static_cast<std::size_t>(Modello::rotante)] = {15, 8, 40, 5, 60, 170, 22, 0.018f, 0.007f, 0.040f, 0.55f, 36.0f, 0.74f, 0.016f, true, false, Calibro::lungo, 16, 0.56f};
        // nove pallini: a due passi buttano a terra, a dieci caselle solleticano
        q.armi[static_cast<std::size_t>(Modello::doppietta)] = {11, 6, 19, 20, 2, 116, 0, 0.052f, 0.010f, 0.020f, 3.6f, 37.0f, 0.97f, 0.075f, false, false, Calibro::pallettoni, 60, 0.52f, 0.15f, 9, Scheda::colpo, 9.0f};
        // il dardo ci mette il suo tempo e cala: chi non se l'aspetta cade, e nessuno sente niente
        q.armi[static_cast<std::size_t>(Modello::balestra)] = {88, 18, 210, 12, 1, 98, 0, 0.0020f, 0.012f, 0.010f, 0.5f, 2.2f, 0.98f, 0, false, false, Calibro::dardi, 0, 0.55f, 0.15f, 1, Scheda::dardo, 22.0f};
        // più che ferire acceca, rischiara, incendia e chiama gente dove cade
        q.armi[static_cast<std::size_t>(Modello::segnalatore)] = {24, 8, 60, 16, 1, 74, 0, 0.008f, 0.006f, 0.010f, 1.7f, 18.0f, 1.04f, 0, false, false, Calibro::razzi, 30, 0.50f, 0.15f, 1, Scheda::razzo, 18.0f};
        q.armi[static_cast<std::size_t>(Modello::lanciafiamme)] = {7, 4, 7, 3, 100, 150, 9, 0.055f, 0.004f, 0, 0.10f, 13.0f, 0.80f, 0, true, false, Calibro::miscela, 40, 0.58f, 0.15f, 1, Scheda::getto, 4.4f};
        q.nomi = {"", "Pistola P38", "MP40", "Fucile K98", "Rotante", "Doppietta", "Balestra", "Pistola lanciarazzi", "Lanciafiamme"};
        q.prezzi = {0, 1200, 2000, 2600, 3600, 2400, 2200, 1800, 3400};
        //                      danno portata colpi passo ricarica cono moto rinculo rumore
        constexpr std::array<Foggia, FOGGE> F{{{0, 15, 0, -2, 0, 0, 6, 0, 0}, {0, -10, 0, 0, 0, 0, 0, 0, -16}, {0, 0, 0, 0, 0, 0, 0, -16, 12},
                                               {5, 0, 0, -2, 3, 0, 0, 0, 0}, {0, 0, 0, 0, -7, 6, 0, 0, 0}, {0, 0, 0, 0, 5, 0, -8, 0, -9},
                                               {0, 0, 0, -1, 0, 0, -12, -4, 0}, {0, 0, 0, 0, 0, 0, 7, -11, 0},
                                               {0, 0, 0, 0, 0, 8, -14, 0, 0}, {0, 0, 0, 0, 0, -14, 10, 0, 0}, {0, -6, 0, 0, 0, -7, -5, 0, 0},
                                               {0, 0, 25, -1, 10, 0, 0, 0, 0}, {0, 0, -12, 0, -11, 0, 0, 0, 0}}};
        for (std::size_t k = 1; k <= static_cast<std::size_t>(MODELLI); ++k) {
            q.fogge[k] = F;                                 // con uno o due colpi in canna non se ne aggiungono: si prende altro
            if (q.armi[k].caricatore <= 2) q.fogge[k][11] = {0, 0, 0, 0, -8, 0, 7, 0, 0}, q.fogge[k][12] = {5, 0, 0, 0, 6, 0, 0, 0, 0};
        }
        q.nemici = {{{60, 1.0f, 0, 2, 7, 45, 1.0f}, {80, 0.95f, 6, 3, 4, 28, 0.8f}, {50, 1.2f, -6, 2, 7, 40, 0.7f}, {70, 1.05f, 0, 3, 4, 10, 0.0f}, {25, 1.6f, 0, 1, 8, 100, 0.0f},
                     {660, 1.0f, 0, 0, 1, 0, 0.0f}, {560, 1.0f, 0, 0, 15, 0, 0.0f}, {820, 1.0f, 0, 0, 24, 0, 0.0f}, {900, 1.0f, 0, 0, 30, 0, 0.0f}, {800, 1.0f, 0, 0, 13, 0, 0.0f}}};
        return q;
    }();
    return r;
}
const Regole& in_vigore() { return tavola(); }
void in_vigore(const Regole& r) { tavola() = r; }

Esito_regole applica(Regole& r, const std::string& testo) {
    Esito_regole e;
    std::istringstream in(testo);
    int n = 0;
    std::size_t arma = 0, nemico = 0, sezione = 0;
    enum { fuori, armi, nemici, ambiente, fisica, fogge, vita } dove = fuori;
    auto guaio = [&](const std::string& s) { if (e.guai.size() < 12) e.guai.push_back("regole.txt, riga " + std::to_string(n) + ": " + s); };
    for (std::string riga; std::getline(in, riga);) {
        ++n;
        if (n == 1 && riga.starts_with("\xef\xbb\xbf")) riga.erase(0, 3);
        if (const auto k = riga.find(';'); k != std::string::npos) riga.erase(k);
        std::istringstream p(riga);
        std::string che, v;
        if (!(p >> che)) continue;
        if (che == "ambiente") { dove = ambiente; continue; }
        if (che == "fisica") { dove = fisica; continue; }
        std::getline(p >> std::ws, v);
        while (!v.empty() && (v.back() == '\r' || v.back() == ' ' || v.back() == '\t')) v.pop_back();
        if (che == "vita" && v.empty()) { dove = vita; continue; }       // da sola è la vita del complesso; con un numero, sotto un nemico, è la sua
        if (v.empty()) { guaio("dopo «" + che + "» manca il valore"); continue; }
        if (che == "foggia") {                              // mitra.canna.3
            const auto a = v.find('.'), b = v.rfind('.');
            dove = fuori;
            if (a != std::string::npos && b > a + 1 && b + 2 == v.size())
                for (std::size_t k = 1; k <= static_cast<std::size_t>(MODELLI); ++k)
                    for (std::size_t s = 0; s < SEZIONI; ++s)
                        if (const int q = v[b + 1] - '0'; v.substr(0, a) == immagine(static_cast<Modello>(k)) && v.substr(a + 1, b - a - 1) == chiave(static_cast<Sezione>(s)) && q >= 1 && q <= VARIANTI[s])
                            dove = fogge, arma = k, sezione = static_cast<std::size_t>(indice(static_cast<Sezione>(s), q));
            if (dove == fuori) guaio("«" + v + "» non è una foggia: si scrive come mitra.canna.3");
            continue;
        }
        if (che == "arma" || che == "nemico") {
            dove = fuori;
            if (che == "arma") { for (std::size_t k = 1; k <= static_cast<std::size_t>(MODELLI); ++k) if (v == immagine(static_cast<Modello>(k))) dove = armi, arma = k; }
            else for (std::size_t k = 0; k < r.nemici.size(); ++k) if (v == nome(static_cast<Tipo>(k))) dove = nemici, nemico = k;
            if (dove == fuori) guaio("«" + v + (che == "arma" ? "» non è un'arma" : "» non è un nemico"));
            continue;
        }
        if (dove == fuori) { guaio("«" + che + "» non sta sotto un'arma, un nemico, l'ambiente, la fisica o la vita"); continue; }
        if (dove == armi && che == "nome") {
            std::size_t lettere = 0;
            for (const char c : v) lettere += (static_cast<unsigned char>(c) & 0xc0) != 0x80;
            if (lettere > 20) guaio("il nome passa i 20 caratteri"); else r.nomi[arma] = v, ++e.cambiate;
            continue;
        }
        float x = 0;
        bool nota = false;
        auto entro = [&](float da, float a) {
            nota = true;
            if (v == "sì" || v == "si") x = 1; else if (v == "no") x = 0;
            else if (!numero(v, x)) { guaio("«" + v + "» non è un numero (i decimali si scrivono col punto)"); return false; }
            if (x < da || x > a) { guaio(che + " va da " + corto(da) + " a " + corto(a)); return false; }
            return true;
        };
        if (dove == armi) {
            if (che == "prezzo") { if (entro(100, 99999)) r.prezzi[arma] = static_cast<int>(x), ++e.cambiate; }
            for (const Misura& m : ARMI)
                if (che == m.nome && entro(m.minimo, m.massimo)) {
                    Scheda& s = r.armi[arma];
                    if (m.intera) s.*m.intera = static_cast<int>(std::lround(x)); else if (m.reale) s.*m.reale = x; else s.*m.si = x > 0.5f;
                    ++e.cambiate;
                }
        } else if (dove == fogge) {
            for (const Foggia::Misura& m : Foggia::MISURE) if (che == m.nome && entro(-60, 100)) r.fogge[arma][sezione].*m.dove = static_cast<int>(std::lround(x)), ++e.cambiate;
        } else if (dove == ambiente) {
            for (std::size_t k = 0; k < r.ambiente.size(); ++k) if (che == AMBIENTE[k] && entro(0, 1000)) r.ambiente[k] = static_cast<int>(x), ++e.cambiate;
        } else if (dove == fisica) {
            for (std::size_t k = 0; k < r.fisica.size(); ++k) if (che == FISICA[k] && (k == Regole::gravita ? entro(10, 300) : entro(0, 1000))) r.fisica[k] = static_cast<int>(x), ++e.cambiate;
        } else if (dove == vita) {
            for (std::size_t k = 0; k < r.vita.size(); ++k) if (che == VITA[k] && (k == Regole::pause ? entro(0, 90) : entro(0, 400))) r.vita[k] = static_cast<int>(x), ++e.cambiate;
        } else
            for (const Dote_& m : NEMICI)
                if (che == m.nome && entro(m.minimo, m.massimo)) { Tratti& s = r.nemici[nemico]; if (m.intera) s.*m.intera = static_cast<int>(std::lround(x)); else s.*m.reale = x; ++e.cambiate; }
        if (!nota) guaio("non conosco «" + che + "»");
    }
    return e;
}

std::string scrivi(const Regole& r, bool commento) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    const char* c = commento ? "; " : "  ";
    for (std::size_t k = 1; k <= static_cast<std::size_t>(MODELLI); ++k) {
        o << "arma " << immagine(static_cast<Modello>(k)) << "\n" << c << "nome " << r.nomi[k] << "\n" << c << "prezzo " << r.prezzi[k] << "\n";
        for (const Misura& m : ARMI) {
            const Scheda& s = r.armi[k];
            o << c << m.nome << " " << (m.intera ? std::to_string(s.*m.intera) : m.reale ? corto(s.*m.reale) : s.*m.si ? "sì" : "no") << "\n";
        }
        o << "\n";
    }
    for (std::size_t k = 1; k <= static_cast<std::size_t>(MODELLI); ++k)
        for (std::size_t s = 0; s < SEZIONI; ++s)
            for (int v = 1; v <= VARIANTI[s]; ++v) {        // solo ciò che cambia qualcosa: le altre misure valgono zero
                const int q = indice(static_cast<Sezione>(s), v);
                o << "foggia " << immagine(static_cast<Modello>(k)) << "." << chiave(static_cast<Sezione>(s)) << "." << v << "    ; " << nome_foggia(static_cast<Modello>(k), q) << "\n";
                for (const Foggia::Misura& m : Foggia::MISURE) if (const int n = r.fogge[k][static_cast<std::size_t>(q)].*m.dove) o << c << m.nome << " " << n << "\n";
            }
    o << "\n";
    for (std::size_t k = 0; k < r.nemici.size(); ++k) {
        o << "nemico " << nome(static_cast<Tipo>(k)) << "\n";
        for (const Dote_& m : NEMICI) o << c << m.nome << " " << (m.intera ? std::to_string(r.nemici[k].*m.intera) : corto(r.nemici[k].*m.reale)) << "\n";
        o << "\n";
    }
    o << "ambiente\n";
    for (std::size_t k = 0; k < r.ambiente.size(); ++k) o << c << AMBIENTE[k] << " " << r.ambiente[k] << "\n";
    o << "\nfisica\n";
    for (std::size_t k = 0; k < r.fisica.size(); ++k) o << c << FISICA[k] << " " << r.fisica[k] << "\n";
    o << "\nvita\n";
    for (std::size_t k = 0; k < r.vita.size(); ++k) o << c << VITA[k] << " " << r.vita[k] << "\n";
    return o.str();
}

}  // namespace officina
