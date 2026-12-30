#include "nucleo/mappa.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <type_traits>

#include "nucleo/conti.hpp"

namespace officina {

namespace {
constexpr std::array<const char*, static_cast<std::size_t>(Sup::QUANTE)> NOMI = {
    "niente", "mattone", "mattone_scuro", "cemento", "striscia", "lamiera", "rivetti", "pavimento", "pav_lamiera", "grata", "soffitto", "trave", "cassa", "cassa_bassa",
    "tubi", "ventola", "forno", "neon", "quadro", "leva", "saracinesca", "uscita", "colata", "gradino", "pilastro", "cielo", "selciato",
    "pietra", "pietra_alta", "muschio", "marmo", "marmo_crepa", "marmo_scarico", "carta", "blu", "blu_alta", "cella_blu", "cella_ossa", "legno", "acciaio", "divieto", "porta_acciaio", "mattone_rosso", "mattone_misto", "roccia", "tessera", "intonaco", "grigio", "binario",
    "porta", "porta_oro", "porta_arg", "porta_mag", "stipite",
    "piastrella", "calcare", "vasca", "fondo", "condotta", "manometri", "oblo", "pompa",
    "fuliggine", "maiolica", "banchina", "rotaie_x", "rotaie_y", "galleria", "orologio", "tabellone", "segnale",
    "breccia", "breccia_pietra", "breccia_legno", "calcinacci",
    "calce", "graticcio", "tavolato", "sasso", "cotto", "parato", "assito", "ammattonato", "solaio", "uscio"};
constexpr std::array<const char*, 9> USI = {"niente", "leva", "quadro", "saracinesca", "uscita", "porta", "segreto", "pompa", "segnale"};
constexpr std::array<const char*, 4> SERRE = {"nessuna", "oro", "argento", "magnete"}, GRUPPI = {"fissa", "elettrica", "tremula", "emergenza"};
constexpr const char LATI[] = "oens";

Sup superficie(const std::string& s) {
    const auto it = std::find_if(NOMI.begin(), NOMI.end(), [&s](const char* n) { return s == n; });
    if (it == NOMI.end()) throw std::runtime_error("superficie sconosciuta: " + s);
    return static_cast<Sup>(it - NOMI.begin());
}
template <class T, std::size_t N> T voce_di(const std::array<const char*, N>& nomi, const std::string& s, const char* che) {
    const auto it = std::find_if(nomi.begin(), nomi.end(), [&s](const char* n) { return s == n; });
    if (it == nomi.end()) throw std::runtime_error(std::string(che) + ": " + s);
    return static_cast<T>(it - nomi.begin());
}
constexpr float GRADI = 3.14159265358979f / 180.0f;
// Fin dove può arrivare una mappa: ben oltre ciò che fanno l'editor e il generatore, abbastanza poco perché un file sbagliato
// non blocchi il gioco. Tutto il resto del programma si fida di questi limiti e non li ricontrolla
constexpr std::size_t LATO_MINIMO = 3, LATO_MASSIMO = 128, OGGETTI = 10000, POSTI = 2000, LUCI = 2000, SALE = 2000, VISTE = 500, TAPPE = 100, TASCHE = 100, BYTE = 8u << 20;
constexpr float QUOTA = 100.0f, LONTANO = 1000.0f;
constexpr const char* LATI_PIANTA = "la pianta va da 3 a 128 celle per lato";

[[noreturn]] void guasto(const std::string& s) { throw std::runtime_error(s); }

template <class T> T numero(const std::string& s, const std::string& che, T minimo, T massimo) {
    T v{};
    const char *da = s.data(), *fine = da + s.size();
    if (s.size() > 1 && s[0] == '+' && s[1] != '-') ++da;
    const auto [qui, e] = std::from_chars(da, fine, v);
    bool misura = e == std::errc{};
    if constexpr (std::is_floating_point_v<T>) misura = misura && std::isfinite(v);      // «inf» e «nan» si leggono, ma non sono misure
    if (qui != fine || (!misura && e != std::errc::result_out_of_range)) guasto(che + ": «" + s + "» non è un numero" + (std::is_floating_point_v<T> ? " (i decimali si scrivono col punto)" : " intero"));
    if (!misura || v < minimo || v > massimo) guasto(che + ": " + s + " è fuori misura, va da " + std::to_string(static_cast<int>(minimo)) + " a " + std::to_string(static_cast<int>(massimo)));
    return v;
}
float quota(const std::string& s, const std::string& che) { return numero(s, che, -QUOTA, QUOTA); }

// Le voci di una riga, una dopo l'altra: ciò che manca o non si capisce si dice, non diventa zero
class Voci {
public:
    explicit Voci(const std::string& riga) : r_(riga) {}
    bool altre() { return static_cast<bool>(r_ >> std::ws) && r_.peek() != std::istringstream::traits_type::eof(); }
    std::string parola(const char* che) {
        std::string s;
        if (!(r_ >> s)) guasto(std::string("manca ") + che);
        return s;
    }
    std::string forse() { std::string s; r_ >> s; return s; }
    std::string resto() { std::string s; std::getline(r_ >> std::ws, s); return s; }
    float reale(const char* che, float minimo, float massimo) { return numero(parola(che), che, minimo, massimo); }
    int intero(const char* che, int minimo, int massimo) { return numero(parola(che), che, minimo, massimo); }
    Punto punto() { const float x = reale("x", -LONTANO, LONTANO), y = reale("y", -LONTANO, LONTANO); return {x, y, reale("la quota", -QUOTA, QUOTA)}; }
    float angolo(const char* che = "l'angolo") {             // in gradi nel file
        const float a = reale(che, -1e6f, 1e6f);
        return (std::abs(a) > 360.0f ? std::fmod(a, 360.0f) : a) * GRADI;
    }
private:
    std::istringstream r_;
};

Cella::Asse asse(const std::string& n, const std::string& v) {
    if (v != "x" && v != "y") guasto(n + " vuole x o y, non «" + v + "»");
    return v == "x" ? Cella::lungo_x : Cella::lungo_y;
}

Cella modello(Voci& r) {
    Cella c;
    while (r.altre()) {
        const std::string t = r.forse();
        const auto k = t.find('=');
        const std::string n = t.substr(0, k), v = k == std::string::npos ? "" : t.substr(k + 1);
        if (n == "muro") c.muro = true;
        else if (n == "cielo") c.cielo = true;
        else if (n == "colata") c.colata = true;
        else if (n == "bagnato") c.bagnato = true;
        else if (n == "tondo") c.tondo = true;
        else if (n == "volta") c.volta = asse(n, v);
        else if (n == "rialzo") c.rialzo = quota(v, n);
        else if (n == "ringhiera")
            for (const char l : v) {
                const char* q = std::strchr(LATI, l);
                if (!q || !*q) guasto("ringhiera: i lati sono o, e, n e s, non «" + v + "»");
                c.ringhiera |= static_cast<std::uint8_t>(1u << (q - LATI));
            }
        else if (n == "f") c.f = quota(v, n);
        else if (n == "c") c.c = quota(v, n);
        else if (n == "s0") c.s0 = quota(v, n);
        else if (n == "s1") c.s1 = quota(v, n);
        else if (n == "pav") c.pav = superficie(v);
        else if (n == "sof") c.sof = superficie(v);
        else if (n == "lato") c.lato = superficie(v);
        else if (n == "alto") c.alto = superficie(v);
        else if (n == "cima") c.cima = superficie(v);
        else if (n == "scarto") c.scarto = quota(v, n);
        else if (n == "sol") c.sol = superficie(v);
        else if (n == "uso") c.uso = voce_di<Uso>(USI, v, "uso sconosciuto");
        else if (n == "porta") c.porta = asse(n, v), c.uso = Uso::porta;
        else if (n == "serra") c.serra = voce_di<Serra>(SERRE, v, "serratura sconosciuta");
        else if (n.size() == 7 && n.starts_with("pelle_")) {      // pelle_o=legno,acciaio   sotto e, se diversa, sopra
            const char* l = std::strchr(LATI, n[6]);
            if (!l || !*l) throw std::runtime_error("faccia sconosciuta: " + n);
            const auto q = static_cast<std::size_t>(l - LATI), virgola = v.find(',');
            c.pelle[q] = superficie(v.substr(0, virgola));
            c.pelle_alta[q] = virgola == std::string::npos ? c.pelle[q] : superficie(v.substr(virgola + 1));
        }
        else throw std::runtime_error("proprietà di cella sconosciuta: " + n);
    }
    if (c.volta != Cella::piana && c.rialzo < 0.01f) c.volta = Cella::piana, c.rialzo = 0;      // un arco che non sale è un soffitto piano, e non si divide per zero
    return c;
}
}  // namespace

float Cella::sopra(float x, float y) const {
    if (volta == piana) return c;
    const float q = ((volta == lungo_y ? x : y) - chiave) / mezza;
    return c + rialzo * std::sqrt(std::max(0.0f, 1.0f - q * q));
}

const char* nome(Sup s) { return NOMI[static_cast<std::size_t>(s)]; }

const char* nome(Tipo t) {
    constexpr const char* n[] = {"guardia", "ss", "ufficiale", "mutante", "cane", "castellano", "primario", "fonditore", "palombaro", "capostazione"};
    return n[static_cast<std::size_t>(t)];
}

Mappa Mappa::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    std::error_code e;
    if (const auto n = std::filesystem::file_size(percorso, e); !e && n > BYTE) guasto("il file è troppo grande per una mappa");
    std::stringstream s;
    s << f.rdbuf();
    return leggi(s.str());
}

// Qui passano anche i file scritti a mano e quelli delle mod. Chi riceve una Mappa si fida: ciò che ne esce ha misure
// ragionevoli e numeri veri, e ogni cosa sta dentro la pianta. Il resto si rifiuta, dicendo la riga
Mappa Mappa::leggi(const std::string& testo) {
    Mappa m;
    std::map<std::string, Cella> legenda;                 // di norma una lettera per cella; una mappa generata puo' usarne due
    std::size_t largo = 1;
    std::vector<std::string> righe;
    struct Posata { int riga; const char* che; Punto p; };
    std::vector<Posata> posate;                             // la pianta viene in fondo: se stanno dentro si sa solo allora
    int n = 0, prima = 0;
    bool pianta = false, parte = false;
    auto posa = [&](const char* che, const Punto& p) { posate.push_back({n, che, p}); return p; };
    auto fin_qui = [](std::size_t quante, std::size_t massimo, const char* che) { if (quante >= massimo) guasto(std::string("troppe voci «") + che + "»: al massimo " + std::to_string(massimo)); };
    std::istringstream in(testo);
    try {
        for (std::string riga; std::getline(in, riga);) {
            ++n;
            if (!riga.empty() && riga.back() == '\r') riga.pop_back();      // scritta con Windows
            if (n == 1 && riga.starts_with("\xef\xbb\xbf")) riga.erase(0, 3);
            if (pianta) {
                if (riga == "fine") { pianta = false; continue; }
                if (righe.empty()) prima = n;
                if (righe.size() >= LATO_MASSIMO) guasto(LATI_PIANTA);
                righe.push_back(riga);
                continue;
            }
            Voci r(riga);
            const std::string voce = r.forse();
            if (voce.empty() || voce[0] == ';') continue;
            if (voce == "cella") {
                const std::string ch = r.parola("la sigla della cella");
                if (!legenda.empty() && ch.size() != largo) throw std::runtime_error("sigle di cella di lunghezza diversa");
                largo = ch.size();
                legenda[ch] = modello(r);
            } else if (voce == "titolo") {
                m.titolo = r.resto();
            } else if (voce == "presidio") {
                m.presidio = r.intero("il presidio", 0, static_cast<int>(POSTI));
            } else if (voce == "sala") {
                fin_qui(m.sale.size(), SALE, "sala");
                Sala s;
                s.nome = r.parola("il nome della sala");
                for (int* k : {&s.x, &s.y, &s.w, &s.h}) *k = r.intero("la misura della sala", -static_cast<int>(LONTANO), static_cast<int>(LONTANO));
                m.sale.push_back(s);
            } else if (voce == "palette") {
                m.palette = r.parola("il nome della palette");
            } else if (voce == "vista") {
                fin_qui(m.viste.size(), VISTE, "vista");
                Mappa::Vista v;
                v.nome = r.parola("il nome della vista"), v.p = posa("la vista", r.punto()), v.ang = r.altre() ? r.angolo() : 0, v.alzo = r.altre() ? r.reale("l'alzo", -10, 10) : 0, v.corrente = r.forse() != "spenta";
                m.viste.push_back(v);
            } else if (voce == "pianta") {
                if (!righe.empty()) guasto("la pianta c'è già");
                pianta = true;
            } else if (voce == "partenza") {
                m.partenza.x = r.reale("x", -LONTANO, LONTANO), m.partenza.y = r.reale("y", -LONTANO, LONTANO), m.partenza_ang = r.altre() ? r.angolo() : 0;
                posa("la partenza", m.partenza), parte = true;
            } else if (voce == "luna") {
                for (float& v : m.luna) v = r.reale("la direzione della luna", -QUOTA, QUOTA);
                for (float& v : m.luna_colore) v = r.reale("il colore della luna", 0, QUOTA);
            } else if (voce == "acqua") {
                m.acqua_bassa = r.reale("la quota bassa", -QUOTA, QUOTA), m.acqua_alta = r.reale("la quota alta", -QUOTA, QUOTA);
                if (!m.allagabile()) throw std::runtime_error("acqua: servono la quota bassa e quella alta");
                m.acqua_ferma = r.forse() == "ferma";
            } else if (voce == "treni") {
                m.treni = r.intero("ogni quanti secondi", 0, 600), m.linea_ferma = r.forse() == "fermi";
            } else if (voce == "quieta") {
                m.quieta = true;
            } else if (voce == "ambiente") {
                for (float& v : m.ambiente) v = r.reale("il colore dell'ambiente", 0, QUOTA);
            } else if (voce == "luce") {
                fin_qui(m.luci.size(), LUCI, "luce");
                Luce l;
                l.p = r.punto();                          // anche fuori dalla pianta: non illumina niente, ma non fa danni
                for (float* k : {&l.r, &l.g, &l.b}) *k = r.reale("il colore della luce", 0, QUOTA);
                l.raggio = r.reale("il raggio", 0, 64), l.gruppo = voce_di<Gruppo>(GRUPPI, r.parola("il gruppo della luce"), "gruppo di luce sconosciuto");
                m.luci.push_back(l);
            } else if (voce == "addosso") {                 // che cosa porta il nemico appena scritto
                if (m.posti.empty()) throw std::runtime_error("addosso senza un nemico");
                for (auto& v = m.posti.back().addosso; r.altre(); v.push_back(r.forse())) fin_qui(v.size(), TASCHE, "addosso");
            } else if (voce == "chi") {                     // il grado e il nome proprio del nemico appena scritto
                if (m.posti.empty()) throw std::runtime_error("chi senza un nemico");
                m.posti.back().grado = r.intero("il grado", 0, 20), m.posti.back().chi = r.resto();
            } else if (voce == "dorme") {
                if (m.posti.empty()) throw std::runtime_error("dorme senza un nemico");
                m.posti.back().dorme = true;
            } else if (voce == "oggetto") {
                fin_qui(m.oggetti.size(), OGGETTI, "oggetto");
                Oggetto o;
                o.tipo = r.parola("che oggetto è"), o.p = posa("l'oggetto", r.punto()), o.ang = r.altre() ? r.angolo() : 0;      // l'angolo è facoltativo: dove guarda un arredo
                m.oggetti.push_back(o);
            } else if (voce == "guardia" || voce == "rinforzo" || voce == "nemico" || voce == "rinforzo_di") {
                fin_qui(m.posti.size(), POSTI, "nemico");
                Posto p;
                if (voce == "nemico" || voce == "rinforzo_di") {
                    const std::string t = r.parola("che nemico è");
                    bool noto = false;
                    for (int k = 0; k < static_cast<int>(Tipo::QUANTI); ++k) if (t == nome(static_cast<Tipo>(k))) p.tipo = static_cast<Tipo>(k), noto = true;
                    if (!noto) throw std::runtime_error("nemico sconosciuto: " + t);
                }
                p.p = posa("il nemico", r.punto()), p.ang = r.altre() ? r.angolo() : 0;
                p.rinforzo = voce.starts_with("rinforzo");
                for (; r.altre(); p.ronda.push_back(posa("una tappa della ronda", r.punto()))) fin_qui(p.ronda.size(), TAPPE, "tappa");
                m.posti.push_back(p);
            } else {
                throw std::runtime_error("voce di mappa sconosciuta: " + voce);
            }
        }
        if (righe.empty()) { n = 0; throw std::runtime_error("mappa senza pianta"); }
        if (!parte) { n = 0; guasto("manca la partenza"); }
        n = prima;
        const std::size_t lato = righe[0].size() / largo;
        if (righe.size() < LATO_MINIMO || lato < LATO_MINIMO || lato > LATO_MASSIMO) guasto(LATI_PIANTA);
        m.h_ = static_cast<int>(righe.size()), m.w_ = static_cast<int>(lato);
        for (const std::string& r : righe) {
            if (r.size() != lato * largo) guasto("la pianta qui è larga " + std::to_string(r.size() / largo) + " celle, la prima riga " + std::to_string(lato));
            for (std::size_t i = 0; i < r.size(); i += largo) {
                const auto it = legenda.find(r.substr(i, largo));
                if (it == legenda.end()) throw std::runtime_error("cella senza legenda: " + r.substr(i, largo));
                m.celle_.push_back(it->second);
            }
            ++n;
        }
        for (const Posata& q : posate)
            if (n = q.riga; !(q.p.x >= 0 && q.p.y >= 0 && q.p.x < static_cast<float>(m.w_) && q.p.y < static_cast<float>(m.h_)))
                guasto(std::string(q.che) + " è fuori dalla mappa, che è " + std::to_string(m.w_) + " per " + std::to_string(m.h_));
    } catch (const std::runtime_error& e) {
        if (n == 0) throw;
        throw std::runtime_error("riga " + std::to_string(n) + ": " + e.what());
    }
    std::erase_if(m.sale, [&m](Sala& s) {                 // rimpicciolendo una mappa nell'editor una sala può restare a cavallo del bordo: si tiene la parte dentro
        const int x = std::max(0, s.x), y = std::max(0, s.y);
        s.w = std::min(m.w_, s.x + s.w) - x, s.h = std::min(m.h_, s.y + s.h) - y, s.x = x, s.y = y;
        return s.w <= 0 || s.h <= 0;
    });
    m.completa();
    return m;
}

void Mappa::completa() {
    Mappa& m = *this;
    for (int x = 0; x < m.w_; ++x) m.at(x, 0).muro = m.at(x, m.h_ - 1).muro = true;   // il bordo è sempre chiuso
    for (int y = 0; y < m.h_; ++y) m.at(0, y).muro = m.at(m.w_ - 1, y).muro = true;
    // le campate delle volte: celle vicine della stessa specie formano un arco solo
    auto stessa = [](const Cella& a, const Cella& b) { return !b.muro && a.volta == b.volta && a.c == b.c && a.rialzo == b.rialzo; };
    for (int y = 0; y < m.h_; ++y)
        for (int x = 0; x < m.w_; ++x) {
            Cella& c = m.at(x, y);
            if (c.muro || c.volta == Cella::piana) continue;
            const int dx = c.volta == Cella::lungo_y ? 1 : 0, dy = 1 - dx;
            int a = 0, b = 0;
            while (m.dentro(x - (a + 1) * dx, y - (a + 1) * dy) && stessa(c, m.at(x - (a + 1) * dx, y - (a + 1) * dy))) ++a;
            while (m.dentro(x + (b + 1) * dx, y + (b + 1) * dy) && stessa(c, m.at(x + (b + 1) * dx, y + (b + 1) * dy))) ++b;
            c.mezza = 0.5f * static_cast<float>(a + b + 1);
            c.chiave = static_cast<float>((dx ? x : y) - a) + c.mezza;
        }
}

namespace {
std::string num(float v) {                                 // il numero piu' corto che torna uguale
    char b[32];
    const auto r = std::to_chars(b, b + sizeof b, v);
    return {b, r.ptr};
}
std::string descrivi(const Cella& c) {
    std::string s;
    auto metti = [&s](const std::string& n, const std::string& v) { s += " " + n + (v.empty() ? "" : "=" + v); };
    auto sup = [](Sup q) { return std::string(nome(q)); };
    if (c.muro) metti("muro", "");
    else {
        metti("f", num(c.f)), metti("c", num(c.c)), metti("pav", sup(c.pav)), metti("sof", sup(c.sof));
        if (c.soletta()) metti("s0", num(c.s0)), metti("s1", num(c.s1)), metti("sol", sup(c.sol));
        if (c.volta != Cella::piana) metti("volta", c.volta == Cella::lungo_x ? "x" : "y"), metti("rialzo", num(c.rialzo));
        if (c.ringhiera) { std::string l; for (int k = 0; k < 4; ++k) if (c.ringhiera >> k & 1) l += LATI[k]; metti("ringhiera", l); }
    }
    metti("lato", sup(c.lato)), metti("alto", sup(c.alto));
    if (c.cima != Sup::niente) metti("cima", sup(c.cima));
    if (c.scarto != 0.0f) metti("scarto", num(c.scarto));
    for (const auto& [v, n] : {std::pair{c.cielo, "cielo"}, {c.colata, "colata"}, {c.bagnato, "bagnato"}, {c.tondo, "tondo"}}) if (v) metti(n, "");
    if (c.porta != Cella::piana) metti("porta", c.porta == Cella::lungo_x ? "x" : "y");
    else if (c.uso != Uso::niente) metti("uso", USI[static_cast<std::size_t>(c.uso)]);
    if (c.serra != Serra::nessuna) metti("serra", SERRE[static_cast<std::size_t>(c.serra)]);
    for (std::size_t k = 0; k < 4; ++k)
        if (c.pelle[k] != Sup::niente || c.pelle_alta[k] != Sup::niente) metti(std::string("pelle_") + LATI[k], sup(c.pelle[k]) + (c.pelle_alta[k] == c.pelle[k] ? "" : "," + sup(c.pelle_alta[k])));
    return s;
}
}  // namespace

std::string Mappa::scrivi() const {
    std::map<std::string, std::string> sigle;
    std::vector<std::string> ordine;
    std::vector<const std::string*> quali;
    for (const Cella& c : celle_) {
        const auto [it, nuova] = sigle.try_emplace(descrivi(c));
        if (nuova) ordine.push_back(it->first);
        quali.push_back(&it->first);
    }
    const std::string segni = "#.abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-*%&@$!?~^=:<>()[]{}|/";
    const bool due = ordine.size() > segni.size();
    for (std::size_t i = 0; i < ordine.size(); ++i) sigle[ordine[i]] = due ? std::string{segni[i / segni.size()], segni[i % segni.size()]} : std::string{segni[i]};
    std::string s;
    auto riga = [&s](std::initializer_list<std::string> v) { for (const std::string& q : v) s += q + " "; s.back() = '\n'; };
    if (!titolo.empty()) riga({"titolo", titolo});
    riga({"palette", palette});
    if (presidio) riga({"presidio", std::to_string(presidio)});
    for (const std::string& d : ordine) s += "cella " + sigle[d] + d + "\n";
    riga({"partenza", num(partenza.x), num(partenza.y), num(std::round(partenza_ang / GRADI))});
    riga({"luna", num(luna[0]), num(luna[1]), num(luna[2]), num(luna_colore[0]), num(luna_colore[1]), num(luna_colore[2])});
    riga({"ambiente", num(ambiente[0]), num(ambiente[1]), num(ambiente[2])});
    if (allagabile()) riga({"acqua", num(acqua_bassa), num(acqua_alta), acqua_ferma ? "ferma" : ""});
    if (treni || linea_ferma) riga({"treni", std::to_string(treni), linea_ferma ? "fermi" : ""});
    if (quieta) riga({"quieta"});
    for (const Sala& q : sale) riga({"sala", q.nome, std::to_string(q.x), std::to_string(q.y), std::to_string(q.w), std::to_string(q.h)});
    for (const Luce& l : luci) riga({"luce", num(l.p.x), num(l.p.y), num(l.p.z), num(l.r), num(l.g), num(l.b), num(l.raggio), GRUPPI[static_cast<std::size_t>(l.gruppo)]});
    for (const Oggetto& o : oggetti) riga({"oggetto", o.tipo, num(o.p.x), num(o.p.y), num(o.p.z), num(std::round(o.ang / GRADI))});
    for (const Posto& p : posti) {
        riga({p.rinforzo ? "rinforzo_di" : "nemico", nome(p.tipo), num(p.p.x), num(p.p.y), num(p.p.z), num(std::round(p.ang / GRADI))});
        for (const Punto& q : p.ronda) s.back() = ' ', riga({num(q.x), num(q.y), num(q.z)});
        if (!p.addosso.empty()) {
            s += "addosso";
            for (const std::string& q : p.addosso) s += " " + q;
            s += "\n";
        }
        if (!p.chi.empty() || p.grado) riga({"chi", std::to_string(p.grado), p.chi});
        if (p.dorme) riga({"dorme"});
    }
    for (const Vista& v : viste) riga({"vista", v.nome, num(v.p.x), num(v.p.y), num(v.p.z), num(std::round(v.ang / GRADI)), num(v.alzo), v.corrente ? "" : "spenta"});
    s += "pianta\n";
    for (int y = 0; y < h_; ++y, s += '\n')
        for (int x = 0; x < w_; ++x) s += sigle[*quali[static_cast<std::size_t>(indice(x, y))]];
    return s + "fine\n";
}

float Mappa::battente(const Cella& c, int x, int y, float ox, float oy, float dx, float dy, float& u) {
    const bool lx = c.porta == Cella::lungo_x;
    const float d = lx ? dx : dy;
    if (std::abs(d) < 1e-9f) return -1.0f;
    const float t = ((lx ? static_cast<float>(x) - ox : static_cast<float>(y) - oy) + 0.5f) / d;
    u = (lx ? oy + dy * t - static_cast<float>(y) : ox + dx * t - static_cast<float>(x)) - c.varco;
    return u < 0.0f || u > 1.0f - c.varco ? -1.0f : t;
}

float Mappa::colonna(int x, int y, float ox, float oy, float dx, float dy) {
    const float ex = ox - static_cast<float>(x) - 0.5f, ey = oy - static_cast<float>(y) - 0.5f;
    const float a = dx * dx + dy * dy, b = ex * dx + ey * dy, c = ex * ex + ey * ey - COLONNA * COLONNA, d = b * b - a * c;
    if (d < 0 || a < 1e-12f || c < 0) return -1.0f;
    return (-b - std::sqrt(d)) / a;
}

float Mappa::arco(const Cella& c, float ox, float oy, float oz, float dx, float dy, float dz) {
    const bool y = c.volta == Cella::lungo_y;
    const float p = ((y ? ox : oy) - c.chiave) / c.mezza, d = (y ? dx : dy) / c.mezza, z = (oz - c.c) / c.rialzo, s = dz / c.rialzo;
    const float a = d * d + s * s, b = p * d + z * s, k = p * p + z * z - 1.0f, q = b * b - a * k;
    if (q < 0 || a < 1e-12f) return -1.0f;
    const float t = (-b + std::sqrt(q)) / a;
    return z + s * t >= -1e-4f ? t : -1.0f;                 // sotto l'imposta ci sono i muri, non l'arco
}

int Mappa::lato_colonna(float nx, float ny, float& u) {
    const int f = std::abs(nx) > std::abs(ny) ? (nx < 0 ? 0 : 1) : (ny < 0 ? 2 : 3);
    const float a = f < 2 ? conti::angolo(ny, std::abs(nx)) : conti::angolo(nx, std::abs(ny));
    u = std::clamp(0.5f + a * (2.0f / 3.14159265f), 0.0f, 0.99999f);
    return f;
}

float Mappa::lungo(const Colpito& k) const {
    const int base = k.faccia < 2 ? k.cy : k.cx;
    const Cella& c = at(k.cx, k.cy);
    if (c.porta != Cella::piana && k.p.z < c.c) return (k.faccia < 2 ? k.p.y : k.p.x) - c.varco;        // i segni scorrono con il battente
    if (!c.tondo) return k.faccia < 2 ? k.p.y : k.p.x;
    float u;
    lato_colonna(k.p.x - static_cast<float>(k.cx) - 0.5f, k.p.y - static_cast<float>(k.cy) - 0.5f, u);
    return static_cast<float>(base) + u;
}

float Mappa::appoggio(int x, int y, float z, float passo) const {
    const Cella& c = at(x, y);
    if (c.muro) return -1000.0f;
    if (c.soletta() && c.s1 <= z + passo) return c.s1;
    return c.f <= z + passo ? c.f : -1000.0f;
}

float Mappa::tetto(int x, int y, float z) const {
    const Cella& c = at(x, y);
    if (c.muro) return -1000.0f;
    if (c.soletta() && c.s0 >= z) return c.s0;
    return c.cielo ? 1000.0f : c.c;
}

bool Mappa::passa(int x, int y, float z, float h, float passo) const {
    if (!dentro(x, y) || at(x, y).muro || at(x, y).chiusa()) return false;
    const float a = appoggio(x, y, z, passo);
    if (a < -999.0f) return false;
    const float piedi = std::max(a, z);
    return tetto(x, y, piedi) - piedi >= h;
}

Colpito Mappa::raggio(const Punto& da, const Punto& dir, float portata) const {
    Colpito k;
    int cx = static_cast<int>(std::floor(da.x)), cy = static_cast<int>(std::floor(da.y));
    if (!dentro(cx, cy)) return k;
    const int px = dir.x < 0 ? -1 : 1, py = dir.y < 0 ? -1 : 1;
    const float ix = std::abs(dir.x) > 1e-9f ? std::abs(1.0f / dir.x) : 1e9f, iy = std::abs(dir.y) > 1e-9f ? std::abs(1.0f / dir.y) : 1e9f;
    float tx = (dir.x < 0 ? da.x - static_cast<float>(cx) : static_cast<float>(cx) + 1.0f - da.x) * ix;
    float ty = (dir.y < 0 ? da.y - static_cast<float>(cy) : static_cast<float>(cy) + 1.0f - da.y) * iy;
    float dentro_t = 0.0f;
    auto arriva = [&](float t, int x, int y, int faccia) {
        k = {true, t, {da.x + dir.x * t, da.y + dir.y * t, da.z + dir.z * t}, x, y, faccia};
        return k;
    };
    while (dentro_t <= portata) {
        const Cella& c = at(cx, cy);
        const float fuori = std::min({tx, ty, portata});
        // superfici orizzontali dentro la cella
        float migliore = 1e9f;
        int faccia = 0;
        auto piano = [&](float quota, int f) {
            if (std::abs(dir.z) < 1e-9f) return;
            const float t = (quota - da.z) / dir.z;
            if (t >= dentro_t - 1e-5f && t <= fuori && t < migliore) migliore = t, faccia = f;
        };
        if (dir.z < 0) piano(c.f, 4);
        if (c.volta != Cella::piana) {
            const float t = arco(c, da.x, da.y, da.z, dir.x, dir.y, dir.z);
            if (t >= dentro_t - 1e-5f && t <= fuori && t < migliore) migliore = t, faccia = 5;
        } else if (dir.z > 0) {
            piano(c.c, c.cielo ? 6 : 5);
        }
        if (c.soletta()) {
            if (dir.z < 0 && da.z + dir.z * dentro_t >= c.s1 - 1e-4f) piano(c.s1, 4);
            if (dir.z > 0 && da.z + dir.z * dentro_t <= c.s0 + 1e-4f) piano(c.s0, 5);
        }
        if (c.tondo) {
            const float t = colonna(cx, cy, da.x, da.y, dir.x, dir.y);
            if (t >= dentro_t - 1e-5f && t <= fuori && t < migliore) {
                float u;
                return arriva(t, cx, cy, lato_colonna(da.x + dir.x * t - static_cast<float>(cx) - 0.5f, da.y + dir.y * t - static_cast<float>(cy) - 0.5f, u));
            }
        }
        if (c.porta != Cella::piana && c.varco < 1.0f) {
            float u;
            const float t = battente(c, cx, cy, da.x, da.y, dir.x, dir.y, u);
            if (t >= dentro_t - 1e-5f && t <= fuori && t < migliore) return arriva(t, cx, cy, c.porta == Cella::lungo_x ? (dir.x > 0 ? 0 : 1) : (dir.y > 0 ? 2 : 3));
        }
        if (migliore < 1e8f) return arriva(std::max(0.0f, migliore), cx, cy, faccia);
        if (fuori >= portata) break;
        const bool verso_x = tx < ty;
        if (verso_x) cx += px, tx += ix;
        else cy += py, ty += iy;
        if (!dentro(cx, cy)) return k;
        dentro_t = fuori;
        const Cella& n = at(cx, cy);
        const float z = da.z + dir.z * fuori;
        const bool pieno = n.muro || z < n.f || (z > (n.volta == Cella::piana ? n.c : n.sopra(da.x + dir.x * fuori, da.y + dir.y * fuori)) && !n.cielo) || (n.soletta() && z > n.s0 && z < n.s1);
        if (pieno) return arriva(fuori, cx, cy, verso_x ? (px > 0 ? 0 : 1) : (py > 0 ? 2 : 3));
    }
    return k;
}

bool Mappa::vede(const Punto& a, const Punto& b) const {
    const Punto d{b.x - a.x, b.y - a.y, b.z - a.z};
    const float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (l < 1e-4f) return true;
    return !raggio(a, {d.x / l, d.y / l, d.z / l}, l - 1e-3f).preso;
}

}  // namespace officina
