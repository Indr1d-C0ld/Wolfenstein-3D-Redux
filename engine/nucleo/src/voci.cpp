#include "nucleo/voci.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "nucleo/animo.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr const char* NOMI[] = {"chiave", "cassa", "segreto", "leva", "lavoro", "comando", "fama", "caduti", "buio", "sveglia", "ispezione", "cambio", "ozio"};
constexpr const char* TITOLI[] = {"Le chiavi", "Le casse", "I passaggi", "La saracinesca", "Il lavoro", "Chi comanda", "Di te", "Chi manca", "Le lampade", "Sveglia", "Ispezioni", "Il cambio", "Chiacchiere"};
static_assert(std::size(NOMI) == static_cast<std::size_t>(Argomento::QUANTI) && std::size(TITOLI) == std::size(NOMI));
constexpr const char* QUARTIERI[] = {"castello", "bunker", "officine", "cisterne", "scalo"};
constexpr const char* ABITUDINI[] = {"appostato", "irruento", "silenzioso", "lontano", "granate"};
static_assert(std::size(ABITUDINI) == static_cast<std::size_t>(Condotta::ABITUDINI));

// Per le prove e per chi ha perso il file: una per argomento, quanto basta perché il mondo funzioni
constexpr const char* DI_RISERVA = R"(
[chiave r]
A: Chi ha la chiave {colore}?
B* {chi}. Sta {dove}.
[cassa r]
A: E quella cassa?
B* {dove}. Non si tocca.
[segreto r]
A* {dove} c'è un muro che suona vuoto.
B: Se lo dici tu.
[leva r]
A: La leva dov'è?
B* {dove}.
[lavoro r]
A: Che cosa sorvegliamo?
B* {quale}. {dove}.
[comando r]
A: Il montacarichi non parte.
B* Non finché {capo} sta in piedi.
[caduti r]
A: Ne manca uno.
B: Non contare.
[buio r]
A: Chi ha spento?
[sveglia r]
A: In piedi!
B: Signorsì.
[ispezione r]
A: Rapporto.
B: Tutto tranquillo, signore.
[cambio r]
A: Cambio.
B: Era ora.
[ozio r]
A: Che ore sono?
B: Le {ora}.
A: Ancora.
)";

std::string netto(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    return s.substr(a);
}
// Le lettere accentate stanno in due byte: a inizio frase si alza anche quella
void maiuscola(std::string& s, std::size_t k) {
    if (k >= s.size()) return;
    const auto c = static_cast<unsigned char>(s[k]);
    if (c < 0x80) s[k] = static_cast<char>(std::toupper(c));
    else if (c == 0xc3 && k + 1 < s.size() && static_cast<unsigned char>(s[k + 1]) >= 0xa0) s[k + 1] = static_cast<char>(static_cast<unsigned char>(s[k + 1]) - 0x20);
}
Copione& tavola() {
    static Copione c = [] { Copione q; leggi_voci(DI_RISERVA, q); return q; }();
    return c;
}
}  // namespace

const char* nome(Argomento a) { return NOMI[static_cast<std::size_t>(a)]; }
const char* titolo(Argomento a) { return TITOLI[static_cast<std::size_t>(a)]; }
int Copione::quanti(Argomento a) const { return static_cast<int>(std::count_if(dialoghi.begin(), dialoghi.end(), [a](const Dialogo& d) { return d.di == a; })); }
int Copione::quale(const std::string& sigla) const {
    const auto q = std::find_if(dialoghi.begin(), dialoghi.end(), [&](const Dialogo& d) { return d.sigla == sigla; });
    return q == dialoghi.end() ? -1 : static_cast<int>(q - dialoghi.begin());
}
const Copione& copione() { return tavola(); }
void copione(Copione c) { if (!c.dialoghi.empty()) tavola() = std::move(c); }

std::vector<std::string> leggi_voci(const std::string& testo, Copione& c, const std::string& file) {
    std::vector<std::string> guai;
    std::istringstream in(testo);
    int n = 0;
    Dialogo d;
    bool aperto = false, storto = false;
    auto guaio = [&](const std::string& s) { if (guai.size() < 12) guai.push_back(file + ", riga " + std::to_string(n) + ": " + s); };
    auto chiudi = [&] {
        if (aperto && !storto) {
            if (d.righe.empty()) guaio("«" + d.sigla + "» non dice niente");
            else if (notizia(d.di) && std::none_of(d.righe.begin(), d.righe.end(), [](const Dialogo::Riga& r) { return r.svela; })) guaio("in «" + d.sigla + "» manca la riga che rivela la notizia: si segna con A* o B*");
            else if (const int k = c.quale(d.sigla); k >= 0) c.dialoghi[static_cast<std::size_t>(k)] = d;
            else c.dialoghi.push_back(d);
        }
        d = {}, aperto = storto = false;
    };
    for (std::string riga; std::getline(in, riga);) {
        ++n;
        if (n == 1 && riga.starts_with("\xef\xbb\xbf")) riga.erase(0, 3);
        riga = netto(riga);
        if (riga.empty() || riga[0] == ';') continue;
        if (riga[0] == '[') {
            chiudi(), aperto = true;
            const auto b = riga.find(']'), s = riga.find(' ');
            const std::string di = riga.substr(1, std::min(b, s) - 1);
            const auto q = std::find(std::begin(NOMI), std::end(NOMI), di);
            if (b == std::string::npos || s == std::string::npos || s > b || q == std::end(NOMI)) { storto = true, guaio("«" + riga + "» non comincia un dialogo: si scrive [argomento sigla]"); continue; }
            d.di = static_cast<Argomento>(q - std::begin(NOMI)), d.sigla = di + " " + netto(riga.substr(s + 1, b - s - 1));
            if (d.sigla.size() > 48) storto = true, guaio("la sigla è troppo lunga");
            continue;
        }
        if (!aperto) { guaio("«" + riga.substr(0, 24) + "» sta fuori da ogni dialogo"); continue; }
        if (storto) continue;
        if ((riga[0] == 'A' || riga[0] == 'B') && riga.size() > 1 && (riga[1] == ':' || riga[1] == '*')) {
            const std::string t = netto(riga.substr(2));
            if (t.empty()) guaio("la riga è vuota");
            else if (t.size() > 240) guaio("la riga passa i 240 caratteri");
            else if (d.righe.size() >= 12) guaio("un dialogo ha al massimo dodici righe");
            else d.righe.push_back({riga[0] == 'B', riga[1] == '*', t});
            continue;
        }
        std::istringstream p(riga);
        std::string che, v;
        p >> che;
        if (che == "quartiere") {
            d.quartieri = 0;
            while (p >> v) {
                const auto q = std::find(std::begin(QUARTIERI), std::end(QUARTIERI), v);
                if (q == std::end(QUARTIERI)) guaio("«" + v + "» non è un quartiere"); else d.quartieri |= 1u << (q - std::begin(QUARTIERI));
            }
            if (d.quartieri == 0) storto = true;
        } else if (che == "ore") {
            int da = -1, a = -1;
            char k = 0;
            if (!(p >> da >> k >> a) || k != '-' || da < 0 || da > 24 || a < 0 || a > 24) { guaio("le ore si scrivono come 22-2"); continue; }
            auto minuti = [](int ora) { return ((ora + 2) % 24) * 60; };        // le 22 sono zero
            d.da = minuti(da), d.a = minuti(a);
            if (d.a <= d.da) guaio("quelle ore non stanno nella notte: vanno dalle 22 alle 6"), d.da = 0, d.a = 8 * 60;
        } else if ((che == "con" || che == "senza") && p >> v && v == "ufficiale") {
            d.ufficiale = che == "con" ? 1 : -1;
        } else if (che == "comandante" && p >> v) {
            for (int k = 0; k < static_cast<int>(Tipo::QUANTI); ++k) if (capo(static_cast<Tipo>(k)) && v == officina::nome(static_cast<Tipo>(k))) d.comandante = k;
            if (d.comandante < 0) guaio("«" + v + "» non comanda nessun distretto"), storto = true;
        } else if (che == "abitudine" && p >> v) {
            for (int k = 0; k < Condotta::ABITUDINI; ++k) if (v == ABITUDINI[k]) d.abitudine = k;
            if (d.abitudine < 0) guaio("«" + v + "» non è un'abitudine"), storto = true;
        } else guaio("non capisco «" + riga.substr(0, 40) + "»");
    }
    chiudi();
    return guai;
}

std::string riempi(const std::string& testo, const std::vector<std::pair<std::string, std::string>>& cose) {
    std::string r;
    for (std::size_t k = 0; k < testo.size();) {
        if (testo[k] == '{')
            if (const auto b = testo.find('}', k); b != std::string::npos) {
                const std::string che = testo.substr(k + 1, b - k - 1);
                const auto q = std::find_if(cose.begin(), cose.end(), [&](const auto& p) { return p.first == che; });
                const std::string v = q == cose.end() ? "..." : q->second;
                const std::size_t da = r.size();
                r += v;
                std::size_t prima = da;
                while (prima > 0 && r[prima - 1] == ' ') --prima;
                if (prima == 0 || r[prima - 1] == '.' || r[prima - 1] == '?' || r[prima - 1] == '!') maiuscola(r, da);
                k = b + 1;
                continue;
            }
        r += testo[k++];
    }
    return r;
}

int durata(const std::string& testo) {
    int lettere = 0;
    for (const char c : testo) lettere += (static_cast<unsigned char>(c) & 0xc0) != 0x80;
    return TIC + TIC / 5 + lettere * TIC / 19;              // un secondo e poco più, e poi diciannove lettere al secondo
}

std::string luogo(const std::string& sala) {
    constexpr std::pair<const char*, const char*> DOVE[] = {
        {"corridoio", "in corridoio"}, {"ingresso", "all'ingresso"}, {"montacarichi", "vicino al montacarichi"}, {"refettorio", "in refettorio"}, {"cucina", "in cucina"}, {"studio", "nello studio"}, {"caserma", "in caserma"},
        {"celle", "alle celle"}, {"laboratorio", "in laboratorio"}, {"infermeria", "in infermeria"}, {"armeria", "in armeria"}, {"magazzino", "in magazzino"}, {"caldaia", "in sala caldaie"}, {"cripta", "giù in cripta"},
        {"cortile", "in cortile"}, {"tesoreria", "in tesoreria"}, {"cabina", "in cabina"}, {"arena", "dove sta chi comanda"}, {"cisterna", "alla vasca grande"}, {"pompe", "in sala pompe"}, {"stazione", "in stazione"}, {"rimessa", "in rimessa"}};
    for (const auto& [n, d] : DOVE) if (sala == n) return d;
    return "";
}

}  // namespace officina
