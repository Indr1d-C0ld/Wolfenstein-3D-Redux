#include "nucleo/bozza.hpp"

#include <algorithm>
#include <cmath>

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr float APPESO = 1.21f, PIANO = 0.47f, PI = 3.14159265358979f;
constexpr float BASSO = -1.0f, ALTO = 5.0f;                 // fin dove possono andare pavimenti e soffitti
bool comanda(Uso u) { return u == Uso::leva || u == Uso::quadro || u == Uso::uscita || u == Uso::pompa || u == Uso::segnale; }
bool di_porta(Sup s) { return s == Sup::porta || s == Sup::porta_oro || s == Sup::porta_arg || s == Sup::porta_mag || s == Sup::stipite || s == Sup::uscio || s == Sup::saracinesca; }
Sup battente_di(Serra s) { return s == Serra::oro ? Sup::porta_oro : s == Serra::argento ? Sup::porta_arg : s == Serra::magnete ? Sup::porta_mag : Sup::porta; }
Cella roccia() {
    Cella c;
    c.muro = true, c.lato = Sup::pietra, c.alto = Sup::pietra_alta;
    return c;
}
float avvolgi(float a) { a = std::fmod(a, 2 * PI); return a < 0 ? a + 2 * PI : a; }
bool piccolo(const std::string& t) {                        // ciò che si può appoggiare su un tavolo
    for (const char* k : {"calice", "croce", "scrigno", "corona", "medaglia", "pasto", "cura", "caricatore", "cartucce", "granata", "mappa", "modulo", "siero", "carica", "dispaccio", "combinazione", "chiave_oro", "chiave_argento", "pistola", "mitra", "fucile", "rotante", "doppietta", "balestra", "segnalatore", "lanciafiamme", "pallettoni", "dardi", "razzi", "tanica", "ciotola", "vita", "reperto", "veste", "giubba", "stivali", "cintura", "amuleto", "vaso", "giara"})
        if (t == k) return true;
    return t.starts_with("r_");
}
}  // namespace

bool sta_appeso(const std::string& t) { return t == "lume" || t == "lampada" || t == "lampadario" || t == "pentole" || t == "gabbia" || t == "gabbia_ossa" || t == "appeso"; }
bool fa_luce(const std::string& t) { return t == "lume" || t == "lampada" || t == "lampadario" || t == "piantana" || t == "stufa"; }

Bozza::Bozza(int w, int h) : m_(std::clamp(w, MINIMO, MASSIMO), std::clamp(h, MINIMO, MASSIMO), roccia()) {
    m_.palette = "castello", m_.titolo = "Senza nome";
    m_.partenza = {1.5f, 1.5f, 0};
}
Bozza::Bozza(Mappa m) : m_(std::move(m)) {}

// --- la storia --------------------------------------------------------------------------------------------------------

void Bozza::gesto(const std::string& nome, int chiave) {
    if (chiave && chiave == chiave_ && !passato_.empty()) return;
    chiave_ = chiave;
    if (!passato_.empty() && passato_.back().versione == versione_) passato_.pop_back();      // il gesto di prima non aveva cambiato niente
    const std::size_t peso = static_cast<std::size_t>(m_.larghezza()) * static_cast<std::size_t>(m_.altezza()) * sizeof(Cella);
    const std::size_t massimo = std::clamp<std::size_t>(64u * 1024u * 1024u / std::max<std::size_t>(1, peso), 20, 200);
    if (passato_.size() >= massimo) passato_.erase(passato_.begin());
    passato_.push_back({nome, m_, versione_}), futuro_.clear();
}
bool Bozza::annulla() {
    while (!passato_.empty() && passato_.back().versione == versione_) passato_.pop_back();
    chiave_ = 0;
    if (passato_.empty()) return false;
    Voce v = std::move(passato_.back());
    passato_.pop_back();
    std::swap(v.mappa, m_), std::swap(v.versione, versione_);
    futuro_.push_back(std::move(v));
    return true;
}
bool Bozza::ripeti() {
    chiave_ = 0;
    if (futuro_.empty()) return false;
    Voce v = std::move(futuro_.back());
    futuro_.pop_back();
    std::swap(v.mappa, m_), std::swap(v.versione, versione_);
    passato_.push_back(std::move(v));
    return true;
}
const std::string& Bozza::ultimo() const {
    static const std::string niente;
    return passato_.empty() ? niente : passato_.back().nome;
}
void Bozza::sostituisci(Mappa m) { m_ = std::move(m), versione_ = ++ultima_; }

// --- muri e sale ------------------------------------------------------------------------------------------------------

namespace {
// ogni operazione prende un numero nuovo di versione: annullare riporta quello vecchio, e "salvata" torna vera da sola
struct Tocco { std::uint32_t &v, &u; ~Tocco() { v = ++u; } };
}  // namespace

void Bozza::rivesti(int x, int y) {
    const Cella& c = m_.at(x, y);
    if (c.muro || di_porta(c.lato)) return;
    for (int f = 0; f < 4; ++f) {
        const int a = x + DX[f], b = y + DY[f];
        if (!m_.dentro(a, b) || !m_.at(a, b).muro) continue;
        Cella& m = m_.at(a, b);
        const auto k = static_cast<std::size_t>(f ^ 1);
        if (const Sup s = m.pelle[k]; s == Sup::leva || s == Sup::quadro || s == Sup::uscita) continue;
        m.pelle[k] = c.lato, m.pelle_alta[k] = c.alto;
    }
}

void Bozza::pulisci(int x, int y) {
    Cella& c = m_.at(x, y);
    if (comanda(c.uso)) {
        for (int f = 0; f < 4; ++f) {
            const auto k = static_cast<std::size_t>(f);
            if (const Sup s = c.pelle[k]; s != Sup::leva && s != Sup::quadro && s != Sup::uscita) continue;
            const float lx = static_cast<float>(x) + 0.5f + 0.7f * static_cast<float>(DX[f]), ly = static_cast<float>(y) + 0.5f + 0.7f * static_cast<float>(DY[f]);
            std::erase_if(m_.luci, [&](const Luce& l) { return l.raggio == 2.4f && std::hypot(l.p.x - lx, l.p.y - ly) < 0.12f; });
            c.pelle[k] = c.pelle_alta[k] = Sup::niente;
        }
        c.scarto = 0;
    }
    c.uso = Uso::niente, c.serra = Serra::nessuna, c.porta = Cella::piana;
}

void Bozza::fuori_dai_muri() {
    auto via = [&](const Punto& p) { return !aperta(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y))); };
    std::erase_if(m_.oggetti, [&](const Oggetto& o) { return via(o.p); });
    std::erase_if(m_.posti, [&](const Posto& p) { return via(p.p); });
    std::erase_if(m_.luci, [&](const Luce& l) { return via(l.p); });
    for (Posto& p : m_.posti) std::erase_if(p.ronda, via);
    std::erase_if(m_.viste, [&](const Mappa::Vista& v) { return via(v.p); });
    std::erase_if(m_.sale, [&](const Sala& s) {
        for (int y = s.y; y < s.y + s.h; ++y) for (int x = s.x; x < s.x + s.w; ++x) if (aperta(x, y)) return false;
        return true;
    });
}

void Bozza::riposa(const Area& a, const std::vector<float>& prima) {
    auto dentro = [&](const Punto& p) { return a.dentro(static_cast<int>(p.x), static_cast<int>(p.y)); };
    auto delta = [&](const Punto& p, bool alto) {
        const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
        const std::size_t k = static_cast<std::size_t>((y - a.y) * a.w + x - a.x) * 2;
        const Cella& c = m_.at(x, y);
        return alto ? c.c + c.rialzo * (c.volta != Cella::piana) - prima[k + 1] : c.piede() - prima[k];
    };
    for (Oggetto& o : m_.oggetti) if (dentro(o.p)) o.p.z += delta(o.p, sta_appeso(o.tipo));
    for (Posto& p : m_.posti) {
        if (dentro(p.p)) p.p.z += delta(p.p, false);
        for (Punto& q : p.ronda) if (dentro(q)) q.z += delta(q, false);
    }
    for (Luce& l : m_.luci) if (dentro(l.p)) l.p.z += delta(l.p, l.p.z > 0.8f + prima[static_cast<std::size_t>((static_cast<int>(l.p.y) - a.y) * a.w + static_cast<int>(l.p.x) - a.x) * 2]);
}

namespace {
Area taglia(const Area& a, const Mappa& m) {                // solo l'interno: il bordo resta chiuso
    const int x0 = std::max(1, a.x), y0 = std::max(1, a.y), x1 = std::min(m.larghezza() - 1, a.x + a.w), y1 = std::min(m.altezza() - 1, a.y + a.h);
    return {x0, y0, x1 - x0, y1 - y0};
}
std::vector<float> quote_di(const Area& a, const Mappa& m) {
    std::vector<float> v;
    for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x) v.push_back(m.at(x, y).piede()), v.push_back(m.at(x, y).c + m.at(x, y).rialzo * (m.at(x, y).volta != Cella::piana));
    return v;
}
}  // namespace

int Bozza::scava(const Area& chiesta, const Materiale& q) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota()) return no("Il bordo della mappa resta chiuso."), 0;
    const Tocco t{versione_, ultima_};
    const std::vector<float> prima = quote_di(a, m_);
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x, ++n) {
            pulisci(x, y);
            Cella c;
            c.f = q.f, c.c = std::max(q.c, q.f + 0.5f), c.pav = q.pav, c.sof = q.sof, c.lato = q.lato, c.alto = q.alto;
            c.cielo = q.cielo, c.bagnato = q.bagnato;
            if (q.volta != Cella::piana && !q.cielo) c.volta = q.volta, c.rialzo = q.rialzo;
            m_.at(x, y) = c;
        }
    for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x) rivesti(x, y);
    m_.completa(), riposa(a, prima);
    return n;
}

int Bozza::mura(const Area& chiesta, Sup lato, Sup alto) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota()) return 0;
    const Tocco t{versione_, ultima_};
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x) {
            if (!m_.at(x, y).muro) ++n;
            pulisci(x, y);
            Cella c;
            c.muro = true, c.lato = lato, c.alto = alto;
            m_.at(x, y) = c;
        }
    // chi restava aperto accanto veste la faccia nuova con il proprio materiale
    for (int y = a.y - 1; y <= a.y + a.h; ++y) for (int x = a.x - 1; x <= a.x + a.w; ++x) if (aperta(x, y)) rivesti(x, y);
    fuori_dai_muri(), m_.completa();
    return n;
}

bool Bozza::passaggio(int x, int y, Passaggio che, Serra serra) {
    if (!interna(x, y)) return no("Il bordo della mappa resta chiuso.");
    const bool ox = aperta(x - 1, y) && aperta(x + 1, y), oy = aperta(x, y - 1) && aperta(x, y + 1);
    const bool mx = !aperta(x, y - 1) && !aperta(x, y + 1), my = !aperta(x - 1, y) && !aperta(x + 1, y);
    if (che != Passaggio::arco && !(ox && mx) && !(oy && my)) return no(ox || oy ? "Un passaggio vuole un muro da ogni lato." : "Un passaggio unisce due sale: qui dietro c'è roccia.");
    if (!ox && !oy) return no("Un passaggio unisce due sale: qui dietro c'è roccia.");
    const bool lx = (ox && mx) || (ox && !oy);
    const Cella &a = lx ? m_.at(x - 1, y) : m_.at(x, y - 1), &b = lx ? m_.at(x + 1, y) : m_.at(x, y + 1);
    const float f = std::min(a.uso == Uso::segreto ? 0.0f : a.piede(), b.uso == Uso::segreto ? 0.0f : b.piede());
    if (che == Passaggio::segreto && f != 0) return no("Una parete segreta scende fino a quota zero: qui il pavimento è altrove.");
    const Tocco t{versione_, ultima_};
    pulisci(x, y);
    const Cella vicina = di_porta(a.lato) ? b : a;
    Cella c;
    c.f = f, c.c = f + 1.0f, c.scarto = f, c.pav = vicina.pav, c.sof = Sup::soffitto, c.lato = vicina.lato, c.alto = vicina.alto;
    if (che == Passaggio::porta) c.porta = lx ? Cella::lungo_x : Cella::lungo_y, c.uso = Uso::porta, c.serra = serra, c.lato = battente_di(serra), c.pav = Sup::pav_lamiera;
    if (che == Passaggio::saracinesca) c.uso = Uso::saracinesca, c.c = f, c.lato = Sup::saracinesca, c.pav = Sup::pav_lamiera, c.sof = Sup::lamiera;
    if (che == Passaggio::segreto) c.uso = Uso::segreto, c.f = 1.0f, c.c = 1.0f, c.scarto = 0;
    m_.at(x, y) = c;
    if (che == Passaggio::arco) rivesti(x, y);
    fuori_dai_muri(), m_.completa();
    return true;
}

bool Bozza::comando(int x, int y, Uso che, int faccia) {
    if (!m_.dentro(x, y) || !m_.at(x, y).muro) return no("I comandi stanno sui muri.");
    if (faccia < 0 || !aperta(x + DX[faccia], y + DY[faccia]))
        for (faccia = 0; faccia < 4 && !aperta(x + DX[faccia], y + DY[faccia]);) ++faccia;
    if (faccia > 3) return no("Davanti a un comando ci vuole una cella libera.");
    const Cella& d = m_.at(x + DX[faccia], y + DY[faccia]);
    if (d.uso != Uso::niente || d.colata) return no("Davanti a un comando ci vuole una cella libera.");
    const Tocco t{versione_, ultima_};
    pulisci(x, y);
    Cella& c = m_.at(x, y);
    c.uso = che, c.scarto = d.piede();
    c.pelle[static_cast<std::size_t>(faccia)] = che == Uso::leva ? Sup::leva : che == Uso::quadro ? Sup::quadro : che == Uso::pompa ? Sup::pompa : che == Uso::segnale ? Sup::segnale : Sup::uscita;
    c.pelle_alta[static_cast<std::size_t>(faccia)] = d.alto;
    Luce l;
    l.p = {static_cast<float>(x) + 0.5f + 0.7f * static_cast<float>(DX[faccia]), static_cast<float>(y) + 0.5f + 0.7f * static_cast<float>(DY[faccia]), d.piede() + 0.85f}, l.raggio = 2.4f;
    if (che == Uso::leva) l.r = 1.5f, l.g = 1.0f, l.b = 0.6f;
    else if (che == Uso::quadro) l.r = 0.9f, l.g = 1.05f, l.b = 1.2f;
    else if (che == Uso::pompa) l.r = 0.55f, l.g = 1.0f, l.b = 0.95f;
    else if (che == Uso::segnale) l.r = 1.15f, l.g = 0.8f, l.b = 0.5f;
    else l.r = 0.62f, l.g = 0.98f, l.b = 0.70f;
    m_.luci.push_back(l);
    return true;
}

bool Bozza::colonna(int x, int y) {
    if (!interna(x, y) || !aperta(x, y) || m_.at(x, y).uso != Uso::niente) return no("Una colonna sta in una cella libera.");
    const Tocco t{versione_, ultima_};
    Cella& c = m_.at(x, y);
    c.tondo = !c.tondo;
    if (c.tondo) {
        std::erase_if(m_.oggetti, [&](const Oggetto& o) { return static_cast<int>(o.p.x) == x && static_cast<int>(o.p.y) == y; });
        std::erase_if(m_.posti, [&](const Posto& p) { return static_cast<int>(p.p.x) == x && static_cast<int>(p.p.y) == y; });
    }
    return true;
}

bool Bozza::ringhiera(int x, int y, int f) {
    if (!interna(x, y) || !aperta(x, y) || f < 0 || f > 3) return no("Una ringhiera sta sul lato di una cella libera.");
    const Tocco t{versione_, ultima_};
    m_.at(x, y).ringhiera ^= static_cast<std::uint8_t>(1u << f);
    return true;
}

int Bozza::stende(const Area& a, Sup s, Dove dove, int faccia) {
    const Tocco t{versione_, ultima_};
    int n = 0;
    for (int y = std::max(0, a.y); y < std::min(m_.altezza(), a.y + a.h); ++y)
        for (int x = std::max(0, a.x); x < std::min(m_.larghezza(), a.x + a.w); ++x) {
            Cella& c = m_.at(x, y);
            if (dove == Dove::pavimento) { if (!c.muro) c.pav = s, ++n; continue; }
            if (dove == Dove::soffitto) { if (!c.muro) c.sof = s, c.cielo = s == Sup::cielo, ++n; continue; }
            const bool alto = dove == Dove::alto;
            if (!c.muro) {                                  // dentro una sala: la superficie dei gradini, e tutte le pareti che la guardano
                if (c.uso != Uso::niente) continue;
                (alto ? c.alto : c.lato) = s, ++n;
                for (int f = 0; f < 4; ++f) {
                    const int u = x + DX[f], v = y + DY[f];
                    if (!m_.dentro(u, v) || !m_.at(u, v).muro) continue;
                    const auto k = static_cast<std::size_t>(f ^ 1);
                    Cella& m = m_.at(u, v);
                    if (alto) m.pelle_alta[k] = s;
                    else if (const Sup e = m.pelle[k]; e != Sup::leva && e != Sup::quadro && e != Sup::uscita) { if (m.pelle_alta[k] == Sup::niente) m.pelle_alta[k] = m.alto; m.pelle[k] = s; }
                }
                continue;
            }
            for (int f = 0; f < 4; ++f) {
                if ((faccia >= 0 && f != faccia) || !aperta(x + DX[f], y + DY[f])) continue;
                const auto k = static_cast<std::size_t>(f);
                if (const Sup e = c.pelle[k]; !alto && (e == Sup::leva || e == Sup::quadro || e == Sup::uscita)) continue;
                if (c.pelle_alta[k] == Sup::niente) c.pelle_alta[k] = c.alto;
                if (c.pelle[k] == Sup::niente) c.pelle[k] = c.lato;
                (alto ? c.pelle_alta[k] : c.pelle[k]) = s, ++n;
            }
        }
    return n;
}

int Bozza::quota(const Area& chiesta, float df, float dc) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota()) return 0;
    const Tocco t{versione_, ultima_};
    const std::vector<float> prima = quote_di(a, m_);
    int n = 0;
    auto tondo = [](float v) { return std::round(v * 100) / 100; };
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x) {
            Cella& c = m_.at(x, y);
            if (c.muro || c.uso != Uso::niente) continue;
            c.f = tondo(std::clamp(c.f + df, BASSO, ALTO - 0.5f)), c.c = tondo(std::clamp(std::max(c.c + dc, c.f + 0.5f), BASSO + 0.5f, ALTO));
            if (c.f != 0 && df != 0 && c.lato == Sup::niente) c.lato = Sup::gradino;
            ++n;
        }
    m_.completa(), riposa(a, prima);
    return n;
}

int Bozza::scala(const Area& chiesta, int verso, float da, float gradino) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota() || verso < 0 || verso > 3) return 0;
    const Tocco t{versione_, ultima_};
    const std::vector<float> prima = quote_di(a, m_);
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x) {
            Cella& c = m_.at(x, y);
            if (c.muro || c.uso != Uso::niente) continue;
            const int k = verso == 0 ? a.x + a.w - 1 - x : verso == 1 ? x - a.x : verso == 2 ? a.y + a.h - 1 - y : y - a.y;
            c.f = std::round((da + gradino * static_cast<float>(k + 1)) * 100) / 100, c.f = std::clamp(c.f, BASSO, ALTO - 0.5f);
            c.c = std::max(c.c, c.f + 0.9f), c.lato = Sup::gradino, ++n;
        }
    m_.completa(), riposa(a, prima);
    return n;
}

int Bozza::volta(const Area& chiesta, Cella::Asse asse, float rialzo) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota()) return 0;
    const Tocco t{versione_, ultima_};
    const std::vector<float> prima = quote_di(a, m_);
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x)
            if (Cella& c = m_.at(x, y); !c.muro && !c.cielo && c.uso == Uso::niente) c.volta = asse, c.rialzo = asse == Cella::piana ? 0.0f : std::clamp(rialzo, 0.1f, 1.5f), ++n;
    m_.completa(), riposa(a, prima);
    return n;
}

int Bozza::soletta(const Area& chiesta, float sotto, float sopra, Sup s) {
    const Area a = taglia(chiesta, m_);
    if (a.vuota()) return 0;
    const Tocco t{versione_, ultima_};
    const std::vector<float> prima = quote_di(a, m_);
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x) {
            Cella& c = m_.at(x, y);
            if (c.muro || c.uso != Uso::niente) continue;
            if (sopra <= sotto) c.s0 = c.s1 = 0;
            else c.s0 = sotto, c.s1 = sopra, c.sol = s, c.c = std::max(c.c, sopra + 0.9f);
            ++n;
        }
    m_.completa(), riposa(a, prima);
    return n;
}

int Bozza::bagna(const Area& a, bool si) {
    const Tocco t{versione_, ultima_};
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x) if (aperta(x, y)) m_.at(x, y).bagnato = si, ++n;
    return n;
}

int Bozza::scopre(const Area& a, bool cielo) {
    const Tocco t{versione_, ultima_};
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y)
        for (int x = a.x; x < a.x + a.w; ++x)
            if (aperta(x, y) && m_.at(x, y).uso == Uso::niente) {
                Cella& c = m_.at(x, y);
                c.cielo = cielo, c.sof = cielo ? Sup::cielo : c.sof == Sup::cielo ? Sup::soffitto : c.sof, ++n;
                if (cielo) c.volta = Cella::piana, c.rialzo = 0;
            }
    m_.completa();
    if (cielo) std::erase_if(m_.oggetti, [&](const Oggetto& o) { return sta_appeso(o.tipo) && m_.at(static_cast<int>(o.p.x), static_cast<int>(o.p.y)).cielo; });
    return n;
}

bool Bozza::ridimensiona(int w, int h, int dx, int dy) {
    w = std::clamp(w, MINIMO, MASSIMO), h = std::clamp(h, MINIMO, MASSIMO);
    if (w == m_.larghezza() && h == m_.altezza() && !dx && !dy) return no("La mappa è già così.");
    const Tocco t{versione_, ultima_};
    Mappa n(w, h, roccia());
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (m_.dentro(x - dx, y - dy)) n.at(x, y) = m_.at(x - dx, y - dy);
    n.titolo = m_.titolo, n.palette = m_.palette, n.presidio = m_.presidio, n.luna = m_.luna, n.luna_colore = m_.luna_colore, n.ambiente = m_.ambiente;
    n.acqua_bassa = m_.acqua_bassa, n.acqua_alta = m_.acqua_alta, n.acqua_ferma = m_.acqua_ferma, n.treni = m_.treni, n.linea_ferma = m_.linea_ferma, n.quieta = m_.quieta;
    n.partenza = m_.partenza, n.partenza_ang = m_.partenza_ang, n.luci = m_.luci, n.oggetti = m_.oggetti, n.posti = m_.posti, n.sale = m_.sale, n.viste = m_.viste;
    const float fx = static_cast<float>(dx), fy = static_cast<float>(dy);
    auto muovi = [&](Punto& p) { p.x += fx, p.y += fy; };
    muovi(n.partenza);
    for (Luce& l : n.luci) muovi(l.p);
    for (Oggetto& o : n.oggetti) muovi(o.p);
    for (Posto& p : n.posti) { muovi(p.p); for (Punto& q : p.ronda) muovi(q); }
    for (Sala& s : n.sale) s.x += dx, s.y += dy;
    for (Mappa::Vista& v : n.viste) muovi(v.p);
    m_ = std::move(n);
    m_.completa(), fuori_dai_muri();                        // ciò che era sul bordo nuovo diventa muro
    m_.partenza.x = std::clamp(m_.partenza.x, 1.5f, static_cast<float>(w) - 1.5f), m_.partenza.y = std::clamp(m_.partenza.y, 1.5f, static_cast<float>(h) - 1.5f);
    return true;
}

Materiale Bozza::campione(int x, int y) const {
    Materiale q;
    if (!m_.dentro(x, y)) return q;
    const Cella& c = m_.at(x, y);
    q.lato = c.lato, q.alto = c.alto;
    if (c.muro) {                                           // di un muro si prende la prima faccia che si vede
        for (std::size_t f = 0; f < 4; ++f)
            if (aperta(x + DX[f], y + DY[f]) && c.pelle[f] != Sup::niente) { q.lato = c.pelle[f], q.alto = c.pelle_alta[f] != Sup::niente ? c.pelle_alta[f] : c.alto; break; }
        return q;
    }
    q.pav = c.pav, q.sof = c.sof, q.f = c.fondo(), q.c = c.c, q.volta = c.volta, q.rialzo = c.volta == Cella::piana ? 0.35f : c.rialzo, q.cielo = c.cielo, q.bagnato = c.bagnato;
    return q;
}

// --- cose -------------------------------------------------------------------------------------------------------------

float Bozza::posa_a(const std::string& tipo, float x, float y, int salvo) const {
    const Cella& c = m_.at(static_cast<int>(x), static_cast<int>(y));
    if (tipo == "lampada") return c.sopra(x, y) - 0.02f;
    if (sta_appeso(tipo)) return c.sopra(x, y) - APPESO;
    if (tipo == "cassetta") {                               // una sull'altra
        float su = c.piede();
        for (std::size_t k = 0; k < m_.oggetti.size(); ++k)
            if (const Oggetto& o = m_.oggetti[k]; static_cast<int>(k) != salvo && o.tipo == tipo && std::hypot(o.p.x - x, o.p.y - y) < 0.20f) su = std::max(su, o.p.z + 0.36f);
        return su + 0.40f < c.sopra(x, y) ? su : c.piede();
    }
    if (piccolo(tipo))
        for (std::size_t k = 0; k < m_.oggetti.size(); ++k)
            if (const Oggetto& o = m_.oggetti[k]; static_cast<int>(k) != salvo && (o.tipo == "tavolo" || o.tipo == "tavola") && std::hypot(o.p.x - x, o.p.y - y) < (o.tipo == "tavola" ? 0.40f : 0.32f)) return o.p.z + PIANO;
    return c.piede();
}

int Bozza::posa(const std::string& tipo, float x, float y, float ang) {
    if (!aperta(static_cast<int>(x), static_cast<int>(y))) return no("Lì c'è un muro."), -1;
    const Cella& c = m_.at(static_cast<int>(x), static_cast<int>(y));
    if (c.tondo) return no("Lì c'è una colonna."), -1;
    if (c.chiusa() || c.uso != Uso::niente) return no("In un passaggio non si posa niente."), -1;
    if (sta_appeso(tipo) && c.cielo) return no("Sotto il cielo non c'è dove appenderlo."), -1;
    const Tocco t{versione_, ultima_};
    m_.oggetti.push_back({tipo, {x, y, posa_a(tipo, x, y)}, avvolgi(ang)});
    if (fa_luce(tipo)) {
        const float cima = c.sopra(x, y);
        Luce l{{x, y, tipo == "lampada" ? cima - 0.45f : cima - 0.35f}, 2.2f, 1.72f, 1.05f, 6.0f, Gruppo::elettrica};
        if (tipo == "lampada") l.r = 1.9f, l.g = 1.92f, l.b = 1.9f;
        if (tipo == "lampadario") l.raggio = 8.0f, l.gruppo = Gruppo::tremula;
        if (tipo == "piantana") l = {{x, y, c.piede() + 0.98f}, 1.7f, 1.12f, 0.55f, 4.6f, Gruppo::tremula};
        if (tipo == "stufa") l = {{x + 0.3f * std::cos(ang), y + 0.3f * std::sin(ang), c.piede() + 0.45f}, 2.2f, 1.0f, 0.34f, 4.2f, Gruppo::tremula};
        m_.luci.push_back(l);
    }
    return static_cast<int>(m_.oggetti.size()) - 1;
}

int Bozza::nemico(Posto p) {
    const int x = static_cast<int>(p.p.x), y = static_cast<int>(p.p.y);
    if (!aperta(x, y)) return no("Lì c'è un muro."), -1;
    if (m_.at(x, y).tondo || m_.at(x, y).uso != Uso::niente) return no("Lì non ci sta nessuno."), -1;
    const Tocco t{versione_, ultima_};
    p.p.z = m_.at(x, y).piede(), p.ang = avvolgi(p.ang);
    m_.posti.push_back(std::move(p));
    return static_cast<int>(m_.posti.size()) - 1;
}

int Bozza::luce(Luce l) {
    if (!aperta(static_cast<int>(l.p.x), static_cast<int>(l.p.y))) return no("Lì c'è un muro."), -1;
    const Tocco t{versione_, ultima_};
    m_.luci.push_back(l);
    return static_cast<int>(m_.luci.size()) - 1;
}

bool Bozza::partenza(float x, float y, float ang) {
    if (!aperta(static_cast<int>(x), static_cast<int>(y)) || m_.at(static_cast<int>(x), static_cast<int>(y)).tondo) return no("Si parte da una cella libera.");
    const Tocco t{versione_, ultima_};
    m_.partenza = {x, y, m_.at(static_cast<int>(x), static_cast<int>(y)).piede()}, m_.partenza_ang = avvolgi(ang);
    return true;
}

Preso Bozza::cerca(float x, float y, float raggio, bool luci) const {
    Preso q;
    float vicino = raggio;
    auto prova = [&](const Punto& p, Preso::Che che, int k, float sconto) {      // chi conta di più si prende anche da un poco più lontano
        if (const float d = std::hypot(p.x - x, p.y - y) - sconto; d < vicino) vicino = d, q = {che, k};
    };
    if (luci) for (std::size_t k = 0; k < m_.luci.size(); ++k) prova(m_.luci[k].p, Preso::luce, static_cast<int>(k), -0.02f);
    for (std::size_t k = 0; k < m_.oggetti.size(); ++k) prova(m_.oggetti[k].p, Preso::oggetto, static_cast<int>(k), piccolo(m_.oggetti[k].tipo) ? 0.04f : 0.0f);
    for (std::size_t k = 0; k < m_.posti.size(); ++k) prova(m_.posti[k].p, Preso::nemico, static_cast<int>(k), 0.08f);
    prova(m_.partenza, Preso::partenza, 0, 0.08f);
    return q;
}

Punto Bozza::punto(const Preso& k) const {
    const auto i = static_cast<std::size_t>(std::max(0, k.quale));
    if (k.che == Preso::oggetto && i < m_.oggetti.size()) return m_.oggetti[i].p;
    if (k.che == Preso::nemico && i < m_.posti.size()) return m_.posti[i].p;
    if (k.che == Preso::luce && i < m_.luci.size()) return m_.luci[i].p;
    return m_.partenza;
}
float Bozza::verso(const Preso& k) const {
    const auto i = static_cast<std::size_t>(std::max(0, k.quale));
    if (k.che == Preso::oggetto && i < m_.oggetti.size()) return m_.oggetti[i].ang;
    if (k.che == Preso::nemico && i < m_.posti.size()) return m_.posti[i].ang;
    return k.che == Preso::partenza ? m_.partenza_ang : 0.0f;
}

bool Bozza::sposta(const Preso& k, float x, float y) {
    const int cx = static_cast<int>(std::floor(x)), cy = static_cast<int>(std::floor(y));
    if (!aperta(cx, cy) || m_.at(cx, cy).tondo || (k.che != Preso::luce && m_.at(cx, cy).uso != Uso::niente)) return no("Lì non ci sta.");
    const auto i = static_cast<std::size_t>(std::max(0, k.quale));
    const Cella& c = m_.at(cx, cy);
    if (k.che == Preso::oggetto) {
        Oggetto& o = m_.oggetti[i];
        if (sta_appeso(o.tipo) && c.cielo) return no("Sotto il cielo non c'è dove appenderlo.");
        const Tocco t{versione_, ultima_};
        const Punto era = o.p;
        o.p = {x, y, posa_a(o.tipo, x, y, k.quale)};
        for (Luce& l : m_.luci)                            // la sua luce lo segue, e così ciò che ha sopra
            if (fa_luce(o.tipo) && std::hypot(l.p.x - era.x, l.p.y - era.y) < 0.34f) l.p.x += x - era.x, l.p.y += y - era.y, l.p.z += o.p.z - era.z;
        if (o.tipo == "tavolo" || o.tipo == "tavola")
            for (Oggetto& q : m_.oggetti) if (&q != &o && std::hypot(q.p.x - era.x, q.p.y - era.y) < 0.40f && std::abs(q.p.z - era.z - PIANO) < 0.05f) q.p.x += x - era.x, q.p.y += y - era.y, q.p.z += o.p.z - era.z;
        return true;
    }
    const Tocco t{versione_, ultima_};
    if (k.che == Preso::nemico) m_.posti[i].p = {x, y, c.piede()};
    else if (k.che == Preso::luce) m_.luci[i].p.x = x, m_.luci[i].p.y = y, m_.luci[i].p.z = std::clamp(m_.luci[i].p.z, c.f + 0.05f, std::max(c.f + 0.1f, c.sopra(x, y) - 0.05f));
    else m_.partenza = {x, y, c.piede()};
    return true;
}

void Bozza::gira(const Preso& k, float ang) {
    const Tocco t{versione_, ultima_};
    const auto i = static_cast<std::size_t>(std::max(0, k.quale));
    ang = avvolgi(ang);
    if (k.che == Preso::oggetto) m_.oggetti[i].ang = ang;
    else if (k.che == Preso::nemico) m_.posti[i].ang = ang;
    else if (k.che == Preso::partenza) m_.partenza_ang = ang;
}

void Bozza::togli(const Preso& k) {
    const Tocco t{versione_, ultima_};
    const auto i = static_cast<std::ptrdiff_t>(std::max(0, k.quale));
    if (k.che == Preso::oggetto) {
        const Oggetto o = m_.oggetti[static_cast<std::size_t>(i)];
        m_.oggetti.erase(m_.oggetti.begin() + i);
        if (fa_luce(o.tipo)) std::erase_if(m_.luci, [&](const Luce& l) { return std::hypot(l.p.x - o.p.x, l.p.y - o.p.y) < 0.34f; });
        if (o.tipo == "tavolo" || o.tipo == "tavola")       // ciò che aveva sopra scende a terra
            for (Oggetto& q : m_.oggetti) if (std::hypot(q.p.x - o.p.x, q.p.y - o.p.y) < 0.40f && std::abs(q.p.z - o.p.z - PIANO) < 0.05f) q.p.z = o.p.z;
    } else if (k.che == Preso::nemico) m_.posti.erase(m_.posti.begin() + i);
    else if (k.che == Preso::luce) m_.luci.erase(m_.luci.begin() + i);
}

Preso Bozza::doppia(const Preso& k, float dx, float dy) {
    const auto i = static_cast<std::size_t>(std::max(0, k.quale));
    if (k.che == Preso::oggetto) { const Oggetto o = m_.oggetti[i]; if (const int n = posa(o.tipo, o.p.x + dx, o.p.y + dy, o.ang); n >= 0) return {Preso::oggetto, n}; }
    if (k.che == Preso::nemico) { Posto p = m_.posti[i]; p.p.x += dx, p.p.y += dy, p.ronda.clear(); if (const int n = nemico(p); n >= 0) return {Preso::nemico, n}; }
    if (k.che == Preso::luce) { Luce l = m_.luci[i]; l.p.x += dx, l.p.y += dy; if (const int n = luce(l); n >= 0) return {Preso::luce, n}; }
    return {};
}

int Bozza::svuota(const Area& a) {
    const Tocco t{versione_, ultima_};
    auto dentro = [&](const Punto& p) { return a.dentro(static_cast<int>(p.x), static_cast<int>(p.y)); };
    std::size_t n = std::erase_if(m_.oggetti, [&](const Oggetto& o) { return dentro(o.p); }) + std::erase_if(m_.posti, [&](const Posto& p) { return dentro(p.p); });
    n += std::erase_if(m_.luci, [&](const Luce& l) { return dentro(l.p) && l.raggio != 2.4f; });      // le luci dei comandi restano con loro
    return static_cast<int>(n);
}

// --- appunti ----------------------------------------------------------------------------------------------------------

Bozza::Ritaglio Bozza::copia(const Area& q) const {
    const int x0 = std::max(0, q.x), y0 = std::max(0, q.y), x1 = std::min(m_.larghezza(), q.x + q.w), y1 = std::min(m_.altezza(), q.y + q.h);
    Ritaglio r;
    if (x1 <= x0 || y1 <= y0) return r;
    r.w = x1 - x0, r.h = y1 - y0;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) r.celle.push_back(m_.at(x, y));
    const Area a{x0, y0, r.w, r.h};
    const float fx = static_cast<float>(x0), fy = static_cast<float>(y0);
    auto dentro = [&](const Punto& p) { return a.dentro(static_cast<int>(p.x), static_cast<int>(p.y)); };
    for (Oggetto o : m_.oggetti) if (dentro(o.p)) o.p.x -= fx, o.p.y -= fy, r.oggetti.push_back(o);
    for (Luce l : m_.luci) if (dentro(l.p)) l.p.x -= fx, l.p.y -= fy, r.luci.push_back(l);
    for (Posto p : m_.posti)
        if (dentro(p.p)) {
            p.p.x -= fx, p.p.y -= fy;
            for (Punto& w : p.ronda) w.x -= fx, w.y -= fy;
            r.posti.push_back(p);
        }
    return r;
}

int Bozza::incolla(const Ritaglio& r, int x0, int y0) {
    if (!r.w) return 0;
    const Tocco t{versione_, ultima_};
    const float fx = static_cast<float>(x0), fy = static_cast<float>(y0);
    const Area a = taglia({x0, y0, r.w, r.h}, m_);
    if (a.vuota()) return no("Lì si uscirebbe dalla mappa."), 0;
    auto dentro = [&](const Punto& p) { return a.dentro(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y))); };
    std::erase_if(m_.oggetti, [&](const Oggetto& o) { return dentro(o.p); }), std::erase_if(m_.posti, [&](const Posto& p) { return dentro(p.p); }), std::erase_if(m_.luci, [&](const Luce& l) { return dentro(l.p); });
    int n = 0;
    for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x, ++n) m_.at(x, y) = r.celle[static_cast<std::size_t>((y - y0) * r.w + x - x0)];
    for (Oggetto o : r.oggetti) if (o.p.x += fx, o.p.y += fy, dentro(o.p)) m_.oggetti.push_back(o);
    for (Luce l : r.luci) if (l.p.x += fx, l.p.y += fy, dentro(l.p)) m_.luci.push_back(l);
    for (Posto p : r.posti)
        if (p.p.x += fx, p.p.y += fy, dentro(p.p)) {
            for (Punto& w : p.ronda) w.x += fx, w.y += fy;
            m_.posti.push_back(p);
        }
    fuori_dai_muri(), m_.completa();
    return n;
}

Bozza::Ritaglio Bozza::specchia(const Ritaglio& r) {
    Ritaglio q = r;
    const float w = static_cast<float>(r.w);
    for (int y = 0; y < r.h; ++y)
        for (int x = 0; x < r.w; ++x) {
            Cella c = r.celle[static_cast<std::size_t>(y * r.w + r.w - 1 - x)];
            std::swap(c.pelle[0], c.pelle[1]), std::swap(c.pelle_alta[0], c.pelle_alta[1]);
            c.ringhiera = static_cast<std::uint8_t>((c.ringhiera & 12) | (c.ringhiera & 1) << 1 | (c.ringhiera & 2) >> 1);
            q.celle[static_cast<std::size_t>(y * r.w + x)] = c;
        }
    auto muovi = [&](Punto& p) { p.x = w - p.x; };
    for (Oggetto& o : q.oggetti) muovi(o.p), o.ang = avvolgi(PI - o.ang);
    for (Luce& l : q.luci) muovi(l.p);
    for (Posto& p : q.posti) { muovi(p.p), p.ang = avvolgi(PI - p.ang); for (Punto& k : p.ronda) muovi(k); }
    return q;
}

Bozza::Ritaglio Bozza::ruota(const Ritaglio& r) {
    Ritaglio q = r;
    q.w = r.h, q.h = r.w;
    constexpr std::size_t DA[] = {3, 2, 0, 1};              // la faccia ovest era la sud, la est era la nord, la nord era la ovest, la sud era la est
    for (int y = 0; y < q.h; ++y)
        for (int x = 0; x < q.w; ++x) {
            const Cella& e = r.celle[static_cast<std::size_t>((r.h - 1 - x) * r.w + y)];
            Cella c = e;
            c.ringhiera = 0;
            for (std::size_t f = 0; f < 4; ++f) c.pelle[f] = e.pelle[DA[f]], c.pelle_alta[f] = e.pelle_alta[DA[f]], c.ringhiera |= static_cast<std::uint8_t>((e.ringhiera >> DA[f] & 1) << f);
            for (Cella::Asse* a : {&c.volta, &c.porta}) *a = *a == Cella::lungo_x ? Cella::lungo_y : *a == Cella::lungo_y ? Cella::lungo_x : Cella::piana;
            q.celle[static_cast<std::size_t>(y * q.w + x)] = c;
        }
    const float h = static_cast<float>(r.h);
    auto muovi = [&](Punto& p) { const float x = p.x; p.x = h - p.y, p.y = x; };
    for (Oggetto& o : q.oggetti) muovi(o.p), o.ang = avvolgi(o.ang + PI / 2);
    for (Luce& l : q.luci) muovi(l.p);
    for (Posto& p : q.posti) { muovi(p.p), p.ang = avvolgi(p.ang + PI / 2); for (Punto& k : p.ronda) muovi(k); }
    return q;
}

}  // namespace officina
