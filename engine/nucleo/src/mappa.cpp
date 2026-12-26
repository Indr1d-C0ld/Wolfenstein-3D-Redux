#include "nucleo/mappa.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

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
Cella modello(std::istringstream& r) {
    Cella c;
    for (std::string t; r >> t;) {
        const auto k = t.find('=');
        const std::string n = t.substr(0, k), v = k == std::string::npos ? "" : t.substr(k + 1);
        if (n == "muro") c.muro = true;
        else if (n == "cielo") c.cielo = true;
        else if (n == "colata") c.colata = true;
        else if (n == "bagnato") c.bagnato = true;
        else if (n == "tondo") c.tondo = true;
        else if (n == "volta") c.volta = v == "x" ? Cella::lungo_x : Cella::lungo_y;
        else if (n == "rialzo") c.rialzo = std::stof(v);
        else if (n == "ringhiera") for (char l : v) c.ringhiera |= static_cast<std::uint8_t>(l == 'o' ? 1 : l == 'e' ? 2 : l == 'n' ? 4 : 8);
        else if (n == "f") c.f = std::stof(v);
        else if (n == "c") c.c = std::stof(v);
        else if (n == "s0") c.s0 = std::stof(v);
        else if (n == "s1") c.s1 = std::stof(v);
        else if (n == "pav") c.pav = superficie(v);
        else if (n == "sof") c.sof = superficie(v);
        else if (n == "lato") c.lato = superficie(v);
        else if (n == "alto") c.alto = superficie(v);
        else if (n == "cima") c.cima = superficie(v);
        else if (n == "scarto") c.scarto = std::stof(v);
        else if (n == "sol") c.sol = superficie(v);
        else if (n == "uso") c.uso = voce_di<Uso>(USI, v, "uso sconosciuto");
        else if (n == "porta") c.porta = v == "x" ? Cella::lungo_x : Cella::lungo_y, c.uso = Uso::porta;
        else if (n == "serra") c.serra = voce_di<Serra>(SERRE, v, "serratura sconosciuta");
        else if (n.size() == 7 && n.starts_with("pelle_")) {      // pelle_o=legno,acciaio   sotto e, se diversa, sopra
            const char* l = std::strchr(LATI, n[6]);
            if (!l) throw std::runtime_error("faccia sconosciuta: " + n);
            const auto q = static_cast<std::size_t>(l - LATI), virgola = v.find(',');
            c.pelle[q] = superficie(v.substr(0, virgola));
            c.pelle_alta[q] = virgola == std::string::npos ? c.pelle[q] : superficie(v.substr(virgola + 1));
        }
        else throw std::runtime_error("proprietà di cella sconosciuta: " + n);
    }
    return c;
}
constexpr float GRADI = 3.14159265358979f / 180.0f;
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
    std::ifstream f(percorso);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    std::stringstream s;
    s << f.rdbuf();
    return leggi(s.str());
}

Mappa Mappa::leggi(const std::string& testo) {
    Mappa m;
    std::map<std::string, Cella> legenda;                 // di norma una lettera per cella; una mappa generata puo' usarne due
    std::size_t largo = 1;
    std::vector<std::string> righe;
    std::istringstream in(testo);
    bool pianta = false;
    for (std::string riga; std::getline(in, riga);) {
        if (pianta) {
            if (riga == "fine") { pianta = false; continue; }
            righe.push_back(riga);
            continue;
        }
        std::istringstream r(riga);
        std::string voce;
        if (!(r >> voce) || voce[0] == ';') continue;
        if (voce == "cella") {
            std::string ch;
            r >> ch;
            if (!legenda.empty() && ch.size() != largo) throw std::runtime_error("sigle di cella di lunghezza diversa");
            largo = ch.size();
            legenda[ch] = modello(r);
        } else if (voce == "titolo") {
            std::getline(r >> std::ws, m.titolo);
        } else if (voce == "presidio") {
            r >> m.presidio;
        } else if (voce == "sala") {
            Sala s;
            r >> s.nome >> s.x >> s.y >> s.w >> s.h;
            m.sale.push_back(s);
        } else if (voce == "palette") {
            r >> m.palette;
        } else if (voce == "vista") {
            Mappa::Vista v;
            std::string stato;
            r >> v.nome >> v.p.x >> v.p.y >> v.p.z >> v.ang >> v.alzo >> stato;
            v.ang *= GRADI, v.corrente = stato != "spenta";
            m.viste.push_back(v);
        } else if (voce == "pianta") {
            pianta = true;
        } else if (voce == "partenza") {
            r >> m.partenza.x >> m.partenza.y >> m.partenza_ang;
            m.partenza_ang *= GRADI;
        } else if (voce == "luna") {
            r >> m.luna[0] >> m.luna[1] >> m.luna[2] >> m.luna_colore[0] >> m.luna_colore[1] >> m.luna_colore[2];
        } else if (voce == "acqua") {
            std::string stato;
            if (!(r >> m.acqua_bassa >> m.acqua_alta) || !m.allagabile()) throw std::runtime_error("acqua: servono la quota bassa e quella alta");
            r >> stato, m.acqua_ferma = stato == "ferma";
        } else if (voce == "treni") {
            std::string stato;
            if (!(r >> m.treni) || m.treni < 0 || m.treni > 600) throw std::runtime_error("treni: serve ogni quanti secondi, fino a 600");
            r >> stato, m.linea_ferma = stato == "fermi";
        } else if (voce == "ambiente") {
            r >> m.ambiente[0] >> m.ambiente[1] >> m.ambiente[2];
        } else if (voce == "luce") {
            Luce l;
            std::string g;
            r >> l.p.x >> l.p.y >> l.p.z >> l.r >> l.g >> l.b >> l.raggio >> g;
            l.gruppo = voce_di<Gruppo>(GRUPPI, g, "gruppo di luce sconosciuto");
            m.luci.push_back(l);
        } else if (voce == "addosso") {                      // che cosa porta il nemico appena scritto
            if (m.posti.empty()) throw std::runtime_error("addosso senza un nemico");
            for (std::string q; r >> q;) m.posti.back().addosso.push_back(q);
        } else if (voce == "chi") {                          // il grado e il nome proprio del nemico appena scritto
            if (m.posti.empty()) throw std::runtime_error("chi senza un nemico");
            r >> m.posti.back().grado >> std::ws;
            std::getline(r, m.posti.back().chi);
        } else if (voce == "dorme") {
            if (m.posti.empty()) throw std::runtime_error("dorme senza un nemico");
            m.posti.back().dorme = true;
        } else if (voce == "oggetto") {
            Oggetto o;
            r >> o.tipo >> o.p.x >> o.p.y >> o.p.z;
            if (r >> o.ang) o.ang *= GRADI;                       // facoltativo: dove guarda un arredo
            else o.ang = 0;
            m.oggetti.push_back(o);
        } else if (voce == "guardia" || voce == "rinforzo" || voce == "nemico" || voce == "rinforzo_di") {
            Posto p;
            if (voce == "nemico" || voce == "rinforzo_di") {
                std::string t;
                r >> t;
                bool noto = false;
                for (int k = 0; k < static_cast<int>(Tipo::QUANTI); ++k) if (t == nome(static_cast<Tipo>(k))) p.tipo = static_cast<Tipo>(k), noto = true;
                if (!noto) throw std::runtime_error("nemico sconosciuto: " + t);
            }
            r >> p.p.x >> p.p.y >> p.p.z >> p.ang;
            p.ang *= GRADI;
            p.rinforzo = voce.starts_with("rinforzo");
            for (Punto q; r >> q.x >> q.y >> q.z;) p.ronda.push_back(q);
            m.posti.push_back(p);
        } else {
            throw std::runtime_error("voce di mappa sconosciuta: " + voce);
        }
    }
    if (righe.empty()) throw std::runtime_error("mappa senza pianta");
    m.h_ = static_cast<int>(righe.size());
    m.w_ = static_cast<int>(righe[0].size() / largo);
    for (const std::string& r : righe) {
        if (r.size() != static_cast<std::size_t>(m.w_) * largo) throw std::runtime_error("righe di pianta di lunghezza diversa");
        for (std::size_t i = 0; i < r.size(); i += largo) {
            const auto it = legenda.find(r.substr(i, largo));
            if (it == legenda.end()) throw std::runtime_error("cella senza legenda: " + r.substr(i, largo));
            m.celle_.push_back(it->second);
        }
    }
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
