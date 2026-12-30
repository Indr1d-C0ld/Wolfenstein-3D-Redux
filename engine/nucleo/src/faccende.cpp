// La vita del complesso: le pause, le chiacchiere, i cambi di guardia, le ispezioni, le lampade da riaccendere.
// Tutto nasce dagli arredi che la mappa ha già: dove non ci sono sale (le mappe di prova) non c'è vita, e ognuno sta al suo posto.
#include "nucleo/faccende.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/angoli.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/incarichi.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f, PASSO = 1.5f / TIC;
constexpr int VICINI = 16, A_ORECCHIO = 9;                  // passi per una faccenda; passi a cui una voce si capisce, un battente ne vale otto
constexpr auto N = static_cast<std::size_t>(Faccenda::QUANTE);
using T = Turno;
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
void volta(Guardia& a, float verso, float svelto) { a.ang = giro(a.ang + std::clamp(giro(verso - a.ang), -svelto, svelto)); }

// Che cosa si fa davanti a ogni arredo, quale bisogno toglie, quanto attira. `chi`: 0 tutti, 1 gli ufficiali, 2 gli altri
struct Offre { const char* cosa; Faccenda f; T::Bisogno b; float voglia; int chi; };
constexpr Offre OFFRE[] = {
    {"tavola", Faccenda::mangia, T::fame, 1.0f, 0}, {"tavolo", Faccenda::mangia, T::fame, 0.6f, 2}, {"tavola", Faccenda::siede, T::sonno, 0.45f, 2}, {"panca", Faccenda::siede, T::sonno, 0.65f, 0},
    {"tavola", Faccenda::scrive, T::dovere, 0.7f, 1}, {"tavolo", Faccenda::scrive, T::dovere, 1.0f, 1}, {"tavolo", Faccenda::scrive, T::dovere, 0.35f, 2},
    {"branda", Faccenda::dorme, T::sonno, 1.0f, 2}, {"branda", Faccenda::dorme, T::sonno, 0.4f, 1}, {"stufa", Faccenda::scalda, T::freddo, 1.0f, 0},
    {"lavabo", Faccenda::lava, T::dovere, 0.55f, 0}, {"botte", Faccenda::beve, T::fame, 0.55f, 2}, {"pozzo", Faccenda::beve, T::fame, 0.5f, 0}, {"giara", Faccenda::beve, T::fame, 0.3f, 2},
    {"valvola", Faccenda::ripara, T::dovere, 0.9f, 2}, {"idrovora", Faccenda::ripara, T::dovere, 1.0f, 2}, {"bombole", Faccenda::ripara, T::dovere, 0.5f, 2}, {"gru_idrica", Faccenda::ripara, T::dovere, 0.7f, 2},
    {"semaforo", Faccenda::ripara, T::dovere, 0.7f, 2}, {"carrello", Faccenda::ripara, T::dovere, 0.4f, 2}};
// Quanto dura, in secondi: da, a
constexpr int DURA[N][2] = {{0, 0}, {30, 60}, {35, 70}, {5, 9}, {110, 300}, {14, 30}, {24, 38}, {25, 50}, {8, 13}, {35, 80}, {14, 32}, {2, 3}, {20, 20}, {20, 20}};
// Come loro chiamano ciò che chi gioca è venuto a guastare: tutto al singolare, così sta in ogni frase
constexpr const char* DETTO[] = {"quella cosa", "la radio", "il forziere", "la santabarbara", "il prigioniero", "il dispaccio", "la centrale", "la sala delle colture"};
static_assert(std::size(DETTO) == static_cast<std::size_t>(Incarico::QUANTI));
}  // namespace

const char* nome(Faccenda f) {
    constexpr const char* V[] = {"", "riposa", "mangia", "beve", "dorme", "si scalda", "fuma", "parla", "si lava", "scrive", "ripara", "riaccende la lampada", "fa l'ispezione", "va a dare il cambio"};
    static_assert(std::size(V) == N);
    return V[static_cast<std::size_t>(f)];
}
const Sensi& sensi(Faccenda f) {
    constexpr static Sensi V[] = {{1, 1, 1, 0}, {0.75f, 0.85f, 0.85f, 34}, {0.65f, 0.80f, 0.80f, 38}, {0.55f, 0.75f, 0.75f, 20}, {0, 0, 0.32f, 92}, {0.80f, 0.90f, 0.90f, 14}, {0.90f, 0.95f, 0.90f, 14}, {0.80f, 0.85f, 0.75f, 12},
                                  {0.40f, 0.70f, 0.50f, 26}, {0.50f, 0.70f, 0.80f, 38}, {0.40f, 0.70f, 0.50f, 28}, {0.75f, 0.85f, 0.85f, 10}, {1, 1, 1, 0}, {1, 1, 1, 0}};
    static_assert(std::size(V) == N);
    return V[static_cast<std::size_t>(f)];
}

// --- dove ci si mette -------------------------------------------------------------------------------------------------

std::string Mondo::stanza(const Punto& p) const {
    const Sala* s = nullptr;
    for (const Sala& q : m_.sale)
        if (p.x >= static_cast<float>(q.x) && p.y >= static_cast<float>(q.y) && p.x < static_cast<float>(q.x + q.w) && p.y < static_cast<float>(q.y + q.h) && (!s || q.w * q.h < s->w * s->h)) s = &q;
    return s ? s->nome : "";
}
std::string Mondo::dove(const Punto& p) const { const std::string s = luogo(stanza(p)); return s.empty() ? "qui vicino" : s; }

bool Mondo::a_letto(const Guardia& a) const {
    const Turno& t = a.turno;
    return t.fa == Faccenda::dorme && t.cosa >= 0 && cose[static_cast<std::size_t>(t.cosa)].presente && cose[static_cast<std::size_t>(t.cosa)].nome == "branda";
}

// L'arredo c'è ancora, in piedi, e fa ancora quello che faceva
bool Mondo::buona(const Turno& t) const {
    if (t.cosa < 0) return true;
    const Cosa& c = cose[static_cast<std::size_t>(t.cosa)];
    if (!c.presente || c.miccia >= 0 || g.tiene == t.cosa) return false;
    const Faccenda f = t.fa != Faccenda::nessuna ? t.fa : t.va;
    if (f == Faccenda::riaccende) return c.rotta;
    return std::any_of(std::begin(OFFRE), std::end(OFFRE), [&](const Offre& o) { return o.f == f && c.nome == o.cosa; }) || (f == Faccenda::parla || f == Faccenda::siede);
}

bool Mondo::posto_libero(const Punto& p, int cosa, std::size_t io) const {
    if (!ci_passa(p, 0.15f, 0.8f, 0.3f)) return false;
    if (const int x = static_cast<int>(p.x), y = static_cast<int>(p.y); m_.at(x, y).porta != Cella::piana || m_.at(x, y).uso != Uso::niente || immerso(p) > 0.05f) return false;
    if (!linee.empty() && std::any_of(linee.begin(), linee.end(), [&](const Linea& l) { return std::abs(l.fuori(p)) < 0.95f && l.su(p) > l.da && l.su(p) < l.a && std::abs(p.z - l.z) < 0.5f; })) return false;
    for (std::size_t k = 0; k < cose.size(); ++k)
        if (const Cosa& c = cose[k]; static_cast<int>(k) != cosa && c.presente && c.raggio > 0 && std::abs(c.p.z - p.z) < 0.5f && lontano(c.p, p) < c.raggio + 0.13f) return false;
    for (std::size_t k = 0; k < guardie.size(); ++k) {
        const Guardia& b = guardie[k];
        if (k == io || (!b.viva() && !a_letto(b)) || std::abs(b.p.z - p.z) > 0.5f) continue;
        if (lontano(b.p, p) < 0.42f || ((b.turno.va != Faccenda::nessuna || b.turno.fa != Faccenda::nessuna) && lontano(b.turno.posto, p) < 0.42f)) return false;
        if (cosa >= 0 && b.turno.cosa == cosa && cose[static_cast<std::size_t>(cosa)].nome == "branda") return false;
    }
    return true;
}

// I posti intorno a un arredo, dal migliore. Una tavola ha le sue due sedie, una panca due posti; intorno al resto si sta in piedi
std::vector<std::pair<Punto, float>> Mondo::posti_di(const Cosa& c, Faccenda f) const {
    std::vector<std::pair<Punto, float>> v;
    const float cs = std::cos(c.ang), sn = std::sin(c.ang);
    auto a = [&](float avanti, float lato) { return Punto{c.p.x + cs * avanti - sn * lato, c.p.y + sn * avanti + cs * lato, c.p.z}; };
    if (c.nome == "branda") return {{c.p, c.ang}};
    if (c.nome == "tavola") return {{a(0, 0.34f), giro(c.ang - PI / 2)}, {a(0, -0.34f), giro(c.ang + PI / 2)}};
    if (c.nome == "panca") return {{a(0.05f, 0.17f), c.ang}, {a(0.05f, -0.17f), c.ang}};
    if (c.nome == "tavolo") {
        for (int k = 0; k < 4; ++k) { const float w = static_cast<float>(k) * PI / 2; v.push_back({a(0.45f * std::cos(w), 0.45f * std::sin(w)), giro(c.ang + w + PI)}); }
        return v;
    }
    const float r = c.raggio + (f == Faccenda::scalda ? 0.34f : f == Faccenda::riaccende ? 0.26f : 0.22f);
    for (int k = 0; k < 8; ++k) {                           // prima il davanti, poi i lati, poi dietro
        const float w = static_cast<float>(k % 2 ? (k + 1) / 2 : -k / 2) * PI / 4;
        v.push_back({a(r * std::cos(w), r * std::sin(w)), giro(c.ang + w + PI)});
    }
    return v;
}

// Da quale cella ci si arriva: la più vicina fra quelle raggiungibili che il posto lo vedono
bool Mondo::accesso_di(const Punto& p, const std::vector<std::int16_t>& d, Punto& da, int& passi) const {
    float meglio = 1.3f;
    const int cx = static_cast<int>(p.x), cy = static_cast<int>(p.y);
    bool trovato = false;
    for (int y = cy - 1; y <= cy + 1; ++y)
        for (int x = cx - 1; x <= cx + 1; ++x) {
            if (!m_.dentro(x, y)) continue;
            const Punto q{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, p.z};
            const int n = nodo(q), quanti = d[static_cast<std::size_t>(n)];
            const Punto c = centro(n);
            if (quanti < 0 || std::abs(c.z - p.z) > 0.3f || m_.at(x, y).porta != Cella::piana) continue;
            const float l = lontano(c, p) + 0.02f * static_cast<float>(quanti);
            if (l < meglio && m_.vede({c.x, c.y, c.z + 0.5f}, {p.x, p.y, p.z + 0.5f})) meglio = l, da = c, passi = quanti, trovato = true;
        }
    return trovato;
}

// --- decidere ---------------------------------------------------------------------------------------------------------

int Mondo::occupati(int squadra) const {
    return static_cast<int>(std::count_if(guardie.begin(), guardie.end(), [&](const Guardia& a) { return a.viva() && a.turno.attivo && (squadra < 0 || a.squadra == squadra) && (a.turno.fa != Faccenda::nessuna || a.turno.va != Faccenda::nessuna); }));
}

// All'inizio la vita è già cominciata: chi mangia ha il piatto a metà. Ma vicino a chi entra, e dove lo si vede, nessuno si sposta
void Mondo::comincia_vita() {
    faccende = faccende && !casa && !m_.quieta && !m_.sale.empty();
    giorno_ = Caso(seme_ ^ 0x4c1f29e7u), giorno_.intero();
    if (orario < 0) orario = giorno_.fino(8 * 60);
    for (Guardia& a : guardie) {
        Turno& t = a.turno;
        t.guardia = a.p, t.guardia_ang = a.ang;
        t.attivo = faccende && !a.dorme && !capo(a.tipo) && a.tipo != Tipo::mutante;
        for (float& b : t.bisogno) b = giorno_.uno();
        t.servizio = giorno_.fino(50 * TIC), t.giri = giorno_.fino(3);
    }
    if (!faccende) return;
    const auto passi = distanze(nodo(m_.partenza), Passo::giocatore);
    const Punto occhi{m_.partenza.x, m_.partenza.y, m_.partenza.z + 0.7f};
    auto lecito = [&](const Punto& p) { const int d = passi[static_cast<std::size_t>(nodo(p))]; return (d < 0 || d >= 9) && lontano(p, m_.partenza) > 5.0f && !m_.vede(occhi, {p.x, p.y, p.z + 0.6f}); };
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        Guardia& a = guardie[i];
        if (!a.turno.attivo || a.turno.fa != Faccenda::nessuna || giorno_.fino(100) >= in_vigore().vita[Regole::pause] * 6 / 5) continue;
        const Guardia prima = a;
        if (!sceglie(a, i)) continue;
        Turno& t = a.turno;
        if (t.va == Faccenda::cambio || t.va == Faccenda::ispeziona || !lecito(t.posto)) { a = prima; continue; }      // quelli si vedono succedere
        a.p = t.posto, a.ang = t.verso, a.cammino.clear();
        t.fa = t.va, t.va = Faccenda::nessuna, arrivato(a, i);
        t.tempo = giorno_.fino(std::max(1, t.resta * 2 / 3));
    }
}

bool Mondo::sceglie(Guardia& a, std::size_t i) {
    Turno& t = a.turno;
    if (t.con >= 0 || ufficiale_col_dispaccio() == static_cast<int>(i)) return false;      // chi porta un dispaccio non si distrae
    const auto& r = in_vigore().vita;
    int vivi = 0;
    for (const Guardia& b : guardie) vivi += b.viva() && b.turno.attivo;
    if (occupati() * 100 >= vivi * r[Regole::pause]) return false;
    // almeno uno per squadra resta di guardia
    if (const int suoi = static_cast<int>(std::count_if(guardie.begin(), guardie.end(), [&](const Guardia& b) { return b.viva() && b.turno.attivo && b.squadra == a.squadra; })); suoi > 1 && occupati(a.squadra) >= suoi - 1) return false;
    const bool cane = a.tipo == Tipo::cane, capo_ = a.tipo == Tipo::ufficiale;
    const float ora_ = static_cast<float>(orario) + static_cast<float>(tempo) / (60.0f * TIC);
    const float notte = ora_ > 150 && ora_ < 420 ? 1.35f : 0.85f, cena = ora_ < 110 ? 1.3f : 0.9f;
    const float pigro = a.tempra == Tempra::svogliato ? 1.45f : a.tempra == Tempra::ligio ? 0.75f : a.tempra == Tempra::nervoso ? 0.85f : 1.0f;
    auto peso = [&](T::Bisogno b) {
        const float v = t.bisogno[static_cast<std::size_t>(b)] * pigro;
        switch (b) {
            case T::fame: return v * cena;
            case T::sonno: return v * notte * 0.01f * static_cast<float>(r[Regole::sonno]);
            case T::compagnia: return v * 1.15f * 0.01f * static_cast<float>(r[Regole::parole]) * (a.tempra == Tempra::cacciatore || a.tempra == Tempra::freddo ? 0.5f : 1.0f);
            case T::vizio: return v * 0.8f;
            case T::dovere: return t.bisogno[static_cast<std::size_t>(b)] * (0.4f + 0.8f * a.animo.disciplina);
            default: return v * 0.9f;
        }
    };
    struct Proposta { Faccenda f; int cosa, con; Punto posto; float verso, voto; };
    std::vector<Proposta> v;
    const auto d = distanze(nodo(a.p), cane ? Passo::cane : Passo::guardie, VICINI);
    auto quanto_lontano = [&](const Punto& p) { return 1.0f / (1.0f + 0.07f * lontano(a.p, p)); };
    if (cane) {                                             // vicino a una stufa, se c'è, o dove si trova
        Punto p = a.p;
        float verso = a.ang;
        for (const Cosa& c : cose) if (c.presente && c.nome == "stufa" && std::abs(c.p.z - a.p.z) < 0.3f && lontano(c.p, a.p) < 9.0f) { p = posti_di(c, Faccenda::scalda)[1].first, verso = c.ang; break; }
        v.push_back({Faccenda::dorme, -1, -1, p, verso, peso(T::sonno)});
    } else {
        for (std::size_t k = 0; k < cose.size(); ++k) {
            const Cosa& c = cose[k];
            if (!c.presente || c.tipo != Cosa::arredo || c.raggio <= 0 || c.trema > 0 || std::abs(c.p.z - a.p.z) > 0.3f || lontano(c.p, a.p) > static_cast<float>(VICINI)) continue;
            for (const Offre& o : OFFRE)
                if (c.nome == o.cosa && !(o.chi == 1 && !capo_) && !(o.chi == 2 && capo_)) v.push_back({o.f, static_cast<int>(k), -1, c.p, 0, peso(o.b) * o.voglia * quanto_lontano(c.p) * giorno_.fra(0.75f, 1.0f)});
        }
        for (int q = 0; q < 10 && !capo_; ++q) {            // un muro contro cui stare
            const int x = static_cast<int>(a.p.x) + giorno_.fino(9) - 4, y = static_cast<int>(a.p.y) + giorno_.fino(9) - 4, f = giorno_.fino(4);
            constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
            if (!m_.dentro(x, y) || !m_.dentro(x + DX[f], y + DY[f]) || m_.at(x, y).muro || !m_.at(x + DX[f], y + DY[f]).muro || m_.at(x, y).porta != Cella::piana) continue;
            const Punto c = centro(nodo({static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, a.p.z}));
            v.push_back({Faccenda::fuma, -1, -1, {c.x + 0.27f * static_cast<float>(DX[f]), c.y + 0.27f * static_cast<float>(DY[f]), c.z}, std::atan2(-static_cast<float>(DY[f]), -static_cast<float>(DX[f])), peso(T::vizio) * quanto_lontano(c)});
        }
        for (std::size_t k = 0; k < guardie.size(); ++k) {  // un compagno
            const Guardia& b = guardie[k];
            const Turno& u = b.turno;
            if (k == i || !b.viva() || !u.attivo || b.allertata || b.fase != Fase::ronda || b.sospetto > 20 || u.con >= 0 || u.va != Faccenda::nessuna || u.alza > 0 || b.tipo == Tipo::cane || std::abs(b.p.z - a.p.z) > 0.3f) continue;
            const float l = quanto_lontano(b.p);
            if (capo_ && b.tipo != Tipo::ufficiale) v.push_back({Faccenda::ispeziona, -1, static_cast<int>(k), b.p, 0, peso(T::dovere) * l * (u.fa == Faccenda::dorme ? 1.6f : u.fa != Faccenda::nessuna ? 1.0f : 0.7f)});
            if (u.fa == Faccenda::nessuna ? !b.cammina && b.cammino.empty() : u.fa == Faccenda::fuma || u.fa == Faccenda::scalda || u.seduto())
                v.push_back({Faccenda::parla, -1, static_cast<int>(k), b.p, 0, peso(T::compagnia) * l * (u.fa == Faccenda::nessuna ? 1.0f : 1.15f)});
        }
    }
    std::stable_sort(v.begin(), v.end(), [](const Proposta& x, const Proposta& y) { return x.voto > y.voto; });
    int provate = 0;
    for (const Proposta& q : v) {
        if (q.voto < 0.22f || ++provate > 14) break;
        std::vector<std::pair<Punto, float>> posti;
        int cosa = q.cosa;
        Faccenda f = q.f;
        if (q.cosa >= 0) posti = posti_di(cose[static_cast<std::size_t>(q.cosa)], q.f);
        else if (q.con >= 0) {                              // davanti a lui; o sull'altra sedia, se la sua tavola ne ha una libera
            const Guardia& b = guardie[static_cast<std::size_t>(q.con)];
            if (f == Faccenda::parla && b.turno.seduto() && b.turno.cosa >= 0) cosa = b.turno.cosa, posti = posti_di(cose[static_cast<std::size_t>(cosa)], Faccenda::siede), f = Faccenda::siede;
            else for (const float w : {0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f, PI}) posti.push_back({{b.p.x + 0.78f * std::cos(b.ang + w), b.p.y + 0.78f * std::sin(b.ang + w), b.p.z}, giro(b.ang + w + PI)});
        } else posti = {{q.posto, q.verso}};
        for (const auto& [p, verso] : posti) {
            Punto da = a.p;
            int passi = 0;
            const bool qui = lontano(p, a.p) < 0.1f;
            if (!qui && (!posto_libero(p, cosa, i) || !accesso_di(p, d, da, passi))) continue;
            if (q.con >= 0 && cosa < 0) {                   // non passandogli attraverso
                const Punto& b = guardie[static_cast<std::size_t>(q.con)].p;
                const float ux = p.x - da.x, uy = p.y - da.y, k = std::clamp(((b.x - da.x) * ux + (b.y - da.y) * uy) / std::max(1e-4f, ux * ux + uy * uy), 0.0f, 1.0f);
                if (lontano({da.x + k * ux, da.y + k * uy, 0}, b) < 0.40f) continue;
            }
            t.va = f, t.cosa = cosa, t.con = q.con, t.posto = p, t.accesso = da, t.verso = verso, t.prove = 0, t.tempo = 0;
            vai(a, nodo(da));
            return true;
        }
    }
    return false;
}

// --- fare -------------------------------------------------------------------------------------------------------------

// È al suo posto: da qui conta il tempo. Con un compagno, si comincia a parlare
void Mondo::arrivato(Guardia& a, std::size_t i) {
    Turno& t = a.turno;
    const auto& r = DURA[static_cast<std::size_t>(t.fa)];
    t.tempo = 0, t.resta = (r[0] + giorno_.fino(r[1] - r[0] + 1)) * TIC;
    if (t.fa == Faccenda::fuma) suona(Suono::cerino, a.p, 0.5f);
    if (t.fa == Faccenda::riaccende) { apre_bocca(static_cast<int>(i), -1, Argomento::buio); return; }
    if (t.con < 0) return;
    const int chi = t.con;
    Guardia& b = guardie[static_cast<std::size_t>(chi)];
    Turno& u = b.turno;
    const bool pronto = b.viva() && !b.allertata && b.fase == Fase::ronda && u.con < 0 && u.va == Faccenda::nessuna && lontano(a.p, b.p) < 1.5f;
    if (!pronto) { t.con = -1, finisce(a); return; }
    u.con = static_cast<int>(i);
    const float verso = std::atan2(a.p.y - b.p.y, a.p.x - b.p.x);
    if (t.fa == Faccenda::ispeziona && u.fa == Faccenda::dorme) {
        smette(b), u.con = static_cast<int>(i), u.fa = Faccenda::parla, u.posto = b.p, u.verso = std::atan2(a.p.y - b.p.y, a.p.x - b.p.x), u.bisogno[T::sonno] = 0;
        suona(Suono::ordine, a.p, 0.5f), apre_bocca(static_cast<int>(i), chi, Argomento::sveglia);
        return;
    }
    if (u.fa == Faccenda::nessuna || u.fa == Faccenda::fuma || u.fa == Faccenda::scalda) {
        if (u.fa == Faccenda::nessuna) u.fa = Faccenda::parla, u.posto = b.p, u.cosa = -1, u.tempo = 0;
        u.verso = verso;
    }
    u.resta = std::max(u.resta, u.tempo + t.resta);
    if (t.fa == Faccenda::ispeziona) u.saluta = 90, apre_bocca(static_cast<int>(i), chi, Argomento::ispezione);
    else if (t.fa == Faccenda::cambio) apre_bocca(static_cast<int>(i), chi, Argomento::cambio);
    else colloqui.push_back({static_cast<int>(i), chi, -1, {}, 0, 0, 0, false, -1, {}, false});
}

void Mondo::finisce(Guardia& a) {
    Turno& t = a.turno;
    for (const Offre& o : OFFRE) if (o.f == t.fa) t.bisogno[static_cast<std::size_t>(o.b)] = 0;
    if (t.fa == Faccenda::fuma) t.bisogno[T::vizio] = 0;
    if (t.fa == Faccenda::ispeziona) t.bisogno[T::dovere] = 0;
    if (t.fa == Faccenda::dorme) t.alza = 46, t.da = t.fa, giu_dal_letto(a);
    t.fa = t.va = Faccenda::nessuna, t.cosa = -1, a.tempo = 0, a.cammino.clear();
    t.servizio = static_cast<int>((10.0f + 24.0f * giorno_.uno()) * (0.6f + 0.9f * a.animo.disciplina) * TIC);
}

void Mondo::giu_dal_letto(Guardia& a) {                     // le gambe dalla parte da cui era arrivato
    const Turno& t = a.turno;
    if (t.cosa < 0) return;
    const float d = std::max(0.1f, lontano(t.accesso, t.posto));
    a.ang = std::atan2(t.accesso.y - t.posto.y, t.accesso.x - t.posto.x);
    a.p.x = t.posto.x + (t.accesso.x - t.posto.x) / d * 0.16f, a.p.y = t.posto.y + (t.accesso.y - t.posto.y) / d * 0.16f;
}

// Qualcosa lo ha interrotto: ci mette il tempo che ci vuole
void Mondo::smette(Guardia& a) {
    Turno& t = a.turno;
    t.alza = sensi(t.fa).lento / (a.tipo == Tipo::cane ? 3 : 1), t.da = t.fa;
    if (t.fa == Faccenda::dorme) giu_dal_letto(a);
    t.fa = t.va = Faccenda::nessuna, t.cosa = -1, t.con = -1, t.saluta = 0;
    t.servizio = 45 * TIC;
}

// Un passo della sua giornata. Vero: ci ha pensato lei; falso: è di guardia, o di ronda
bool Mondo::vive_la_notte(Guardia& a, std::size_t i) {
    Turno& t = a.turno;
    if (!t.attivo) return false;
    if ((tempo + static_cast<int>(i)) % TIC == 0) {
        constexpr float CRESCE[] = {1 / 300.0f, 1 / 420.0f, 1 / 240.0f, 1 / 200.0f, 1 / 170.0f, 1 / 210.0f};
        for (std::size_t k = 0; k < t.bisogno.size(); ++k) t.bisogno[k] = std::min(1.0f, t.bisogno[k] + CRESCE[k]);
    }
    if (t.fa != Faccenda::nessuna) {
        ++t.tempo;
        if (!buona(t)) {                                    // gli hanno rovesciato la tavola, o spento quello che stava accendendo
            const Punto dove = t.cosa >= 0 ? cose[static_cast<std::size_t>(t.cosa)].p : a.p;
            smette(a), a.ultimo = dove, a.sospetto = std::max(a.sospetto, 60.0f), fase(a, Fase::sospetto, 50);
            return true;
        }
        if (lontano(a.p, t.posto) > 0.35f) return smette(a), true;      // l'hanno spinto via
        volta(a, t.verso, 0.09f);
        effetti_di(a);
        if (t.fa == Faccenda::riaccende && t.tempo == TIC) riaccende(static_cast<std::size_t>(t.cosa));
        if (t.fa == Faccenda::riaccende && t.tempo >= t.resta) {
            const Punto dove = a.p;
            const bool ancora = t.scocciato;
            finisce(a), t.scocciato = true;
            if (ancora) a.ultimo = dove, a.sospetto = 70, a.cerca = 2, fase(a, Fase::sospetto, 40);       // la seconda volta non è il vento
        } else if (t.con < 0 && t.tempo >= t.resta) finisce(a);
        return true;
    }
    if (t.va != Faccenda::nessuna) {
        auto rinuncia = [&] { t.va = Faccenda::nessuna, t.cosa = t.con = -1, t.servizio = 9 * TIC, a.cammino.clear(), a.tempo = 0; };
        if (!buona(t)) return rinuncia(), true;
        if (t.con >= 0) {                                   // lui intanto si è mosso, o è caduto
            const Guardia& b = guardie[static_cast<std::size_t>(t.con)];
            if (!b.viva() || b.allertata || b.fase != Fase::ronda || b.turno.con >= 0 || b.turno.va != Faccenda::nessuna || lontano(b.p, t.posto) > 1.4f) return rinuncia(), true;
        }
        if (!a.cammino.empty()) return avanza(a, PASSO), true;
        const float dx = t.posto.x - a.p.x, dy = t.posto.y - a.p.y, l = std::sqrt(dx * dx + dy * dy), v = PASSO * 0.8f;
        if (l > 1.35f) {
            if (++t.prove > 4) return rinuncia(), true;
            vai(a, nodo(t.accesso));
            if (a.cammino.empty()) rinuncia();
            return true;
        }
        if (l > v) {                                        // gli ultimi passi, fuori dalle celle
            if (lontano(a.p, g.p) < 0.45f && std::abs(a.p.z - g.p.z) < 0.5f) return true;
            for (const Guardia& b : guardie)                // c'è qualcuno di mezzo: si aspetta un momento, poi si lascia perdere
                if (&b != &a && b.viva() && std::abs(b.p.z - a.p.z) < 0.5f && lontano(a.p, b.p) < 0.36f && dx * (b.p.x - a.p.x) + dy * (b.p.y - a.p.y) > 0) return ++t.tempo > 60 ? rinuncia() : void(), true;
            volta(a, std::atan2(dy, dx), 0.14f), a.p.x += dx / l * v, a.p.y += dy / l * v, a.p.z += (t.posto.z - a.p.z) * 0.3f;
            a.passo += v, a.cammina = true;
            return true;
        }
        a.p.x = t.posto.x, a.p.y = t.posto.y, t.fa = t.va, t.va = Faccenda::nessuna, arrivato(a, i);
        return true;
    }
    if (t.saluta > 0) {                                     // sull'attenti
        --t.saluta;
        const Guardia* chi = nullptr;
        for (const Guardia& b : guardie) if (b.tipo == Tipo::ufficiale && b.viva() && lontano(a.p, b.p) < 3.0f && (!chi || lontano(a.p, b.p) < lontano(a.p, chi->p))) chi = &b;
        if (chi) volta(a, std::atan2(chi->p.y - a.p.y, chi->p.x - a.p.x), 0.12f);
        if (t.saluta == 0) t.saluta = -25 * TIC;
        return true;
    }
    if (t.saluta < 0) ++t.saluta;
    else if ((tempo + static_cast<int>(i)) % 12 == 0 && (a.tipo == Tipo::guardia || a.tipo == Tipo::ss))
        for (const Guardia& b : guardie)
            if (b.tipo == Tipo::ufficiale && b.viva() && !b.allertata && b.cammina && std::abs(b.p.z - a.p.z) < 0.4f && lontano(a.p, b.p) < 1.9f && m_.vede({a.p.x, a.p.y, a.p.z + 0.7f}, {b.p.x, b.p.y, b.p.z + 0.7f})) { t.saluta = 75; break; }
    if (a.sospetto >= 20) return false;
    if (t.servizio > 0) --t.servizio;
    if (t.giri >= 3 && !a.ronda.empty() && a.cammino.empty() && (tempo + static_cast<int>(i)) % 50 == 0 && chiede_il_cambio(a, i)) return true;
    if (t.servizio <= 0 && a.cammino.empty()) {
        if (sceglie(a, i)) return true;
        t.servizio = (6 + giorno_.fino(9)) * TIC;
    }
    if (a.ronda.empty() && lontano(a.p, t.guardia) > 0.30f) {        // si torna al proprio posto
        if (a.cammino.empty()) {
            if (t.prove-- > 0) return false;                // la strada era chiusa: si riprova fra poco
            vai(a, nodo(t.guardia));
            if (a.cammino.empty()) return t.prove = 5 * TIC, false;
        }
        avanza(a, PASSO);
        if (a.cammino.empty()) { if (lontano(a.p, t.guardia) > 0.9f) t.prove = 3 * TIC; else t.guardia = a.p; }
        return true;
    }
    if (a.ronda.empty() && std::abs(giro(t.guardia_ang - a.ang)) > 1.2f) volta(a, t.guardia_ang, 0.05f);
    return false;
}

// Dopo tre giri si cerca qualcuno che prenda la ronda: si va da lui e ci si scambia il posto
bool Mondo::chiede_il_cambio(Guardia& a, std::size_t i) {
    const auto d = distanze(nodo(a.p), Passo::guardie, VICINI);
    int chi = -1, meglio = VICINI + 1;
    for (std::size_t k = 0; k < guardie.size(); ++k) {
        const Guardia& b = guardie[k];
        if (k == i || !b.viva() || !b.turno.attivo || b.tipo == Tipo::cane || b.tipo == Tipo::ufficiale || !b.ronda.empty() || b.allertata || b.fase != Fase::ronda || b.turno.fa != Faccenda::nessuna || b.turno.va != Faccenda::nessuna || b.turno.con >= 0 || b.cammina) continue;
        if (const int q = d[static_cast<std::size_t>(nodo(b.p))]; q > 0 && q < meglio) meglio = q, chi = static_cast<int>(k);
    }
    a.turno.giri = 1;                                       // se non c'è nessuno, ancora due giri
    if (chi < 0) return false;
    const Guardia& b = guardie[static_cast<std::size_t>(chi)];
    Turno& t = a.turno;
    for (const float w : {0.0f, 0.6f, -0.6f, 1.3f, -1.3f, PI}) {
        const Punto p{b.p.x + 0.72f * std::cos(b.ang + w), b.p.y + 0.72f * std::sin(b.ang + w), b.p.z};
        int passi = 0;
        if (!posto_libero(p, -1, i) || !accesso_di(p, d, t.accesso, passi)) continue;
        t.va = Faccenda::cambio, t.con = chi, t.cosa = -1, t.posto = p, t.verso = giro(b.ang + w + PI), t.prove = 0, t.tempo = 0;
        vai(a, nodo(t.accesso));
        return true;
    }
    return false;
}

// Ciò che si vede e si sente di chi è occupato
void Mondo::effetti_di(Guardia& a) {
    const Turno& t = a.turno;
    const float cs = std::cos(a.ang), sn = std::sin(a.ang);
    if (lontano(a.p, g.p) > 14.0f) return;
    const int q = t.tempo + static_cast<int>(a.animo.occhio * 97.0f);
    switch (t.fa) {
        case Faccenda::fuma:
            if (q % 190 == 60) for (int k = 0; k < 2; ++k) grana({a.p.x + cs * 0.14f, a.p.y + sn * 0.14f, a.p.z + 0.74f}, Grana::fumo, 1, 0.004f, {cs * 0.6f, sn * 0.6f, 0.9f});
            if (q % 1500 == 700) suona(Suono::tosse, a.p, 0.5f);
            break;
        case Faccenda::mangia: if (q % 210 == 30) suona(Suono::posate, a.p, 0.5f); break;
        case Faccenda::dorme: if (a.tipo != Tipo::cane && q % 300 == 0) suona(Suono::russa, a.p, 0.35f + 0.3f * a.animo.furia); break;
        case Faccenda::lava: case Faccenda::beve:
            if (q % 34 == 0) grana({a.p.x + cs * 0.24f, a.p.y + sn * 0.24f, a.p.z + 0.44f}, Grana::goccia, 2, 0.006f, {0, 0, 0.5f});
            if (q % 230 == 20) suona(Suono::gorgoglio, a.p, 0.18f);
            break;
        case Faccenda::ripara:
            if (q % 120 == 40 || q % 120 == 66) suona(Suono::colpo_metallo, a.p, 0.22f), grana({a.p.x + cs * 0.26f, a.p.y + sn * 0.26f, a.p.z + 0.38f}, Grana::scintilla, 3, 0.012f, {-cs * 0.4f, -sn * 0.4f, 0.8f});
            break;
        case Faccenda::scrive: if (q % 420 == 200) suona(Suono::pagina, a.p, 0.4f); break;
        case Faccenda::scalda: if (q % 1300 == 500) suona(Suono::tosse, a.p, 0.4f); break;
        default: break;
    }
}

// --- le lampade spente a mano -----------------------------------------------------------------------------------------

bool Mondo::spenta_a_mano(std::size_t cosa) const { return std::any_of(spente_.begin(), spente_.end(), [&](const Spenta& s) { return s.cosa == static_cast<int>(cosa); }); }

int Mondo::al_buio() const { int n = 0; for (const int k : buie) n += k >= 0 ? 1 : -1; return n; }
void Mondo::riaccende(std::size_t cosa) {
    const auto s = std::find_if(spente_.begin(), spente_.end(), [&](const Spenta& q) { return q.cosa == static_cast<int>(cosa); });
    if (s == spente_.end()) return;
    m_.luci[static_cast<std::size_t>(s->luce)] = s->era;
    buie.push_back(~s->luce);
    cose[cosa].rotta = false;
    suona(Suono::cerino, cose[cosa].p, 0.7f);
    spente_.erase(s);
}

// Chi è di guardia lì vicino si accorge che manca la luce, e va a vedere
void Mondo::guarda_lampade() {
    if (tempo % 35 != 7) return;
    for (Spenta& s : spente_) {
        const Cosa& c = cose[static_cast<std::size_t>(s.cosa)];
        if (!c.presente || tempo - s.quando < 7 * TIC) continue;
        if (s.chi >= 0) if (const Guardia& a = guardie[static_cast<std::size_t>(s.chi)]; a.viva() && !a.allertata && a.turno.cosa == s.cosa) continue;
        s.chi = -1;
        int chi = -1;
        float meglio = 11.0f;
        for (std::size_t k = 0; k < guardie.size(); ++k) {
            const Guardia& a = guardie[k];
            const float l = lontano(a.p, c.p);
            if (!a.viva() || !a.turno.attivo || a.tipo == Tipo::cane || a.allertata || a.fase != Fase::ronda || a.sospetto > 20 || a.turno.fa != Faccenda::nessuna || a.turno.va != Faccenda::nessuna || a.turno.con >= 0 || std::abs(a.p.z - c.p.z) > 0.4f) continue;
            if (l < meglio && (m_.vede({a.p.x, a.p.y, a.p.z + 0.78f}, {c.p.x, c.p.y, c.p.z + 0.6f}) || stanza(a.p) == stanza(c.p))) meglio = l, chi = static_cast<int>(k);
        }
        if (chi < 0) continue;
        Guardia& a = guardie[static_cast<std::size_t>(chi)];
        const auto d = distanze(nodo(a.p), Passo::guardie, VICINI);
        for (const auto& [p, verso] : posti_di(c, Faccenda::riaccende)) {
            Turno& t = a.turno;
            int passi = 0;
            if (!posto_libero(p, s.cosa, static_cast<std::size_t>(chi)) || !accesso_di(p, d, t.accesso, passi)) continue;
            t.va = Faccenda::riaccende, t.cosa = s.cosa, t.con = -1, t.posto = p, t.verso = verso, t.prove = 0, t.tempo = 0, s.chi = chi;
            vai(a, nodo(t.accesso));
            break;
        }
    }
}

// --- le voci ----------------------------------------------------------------------------------------------------------

bool Mondo::si_sente(const Punto& p, int passi) const {
    if (udito_.empty() || esito != Esito::in_corso) return false;
    const int d = udito_[static_cast<std::size_t>(nodo(p))];
    return d >= 0 && d <= passi;
}
const Colloquio* Mondo::ascoltato() const {
    const Colloquio* q = nullptr;
    float meglio = 1e9f;
    for (const Colloquio& c : colloqui) {
        if (c.righe.empty() || c.finito || c.di_chi() < 0) continue;
        const Punto& p = guardie[static_cast<std::size_t>(c.di_chi())].p;
        if (const float d = lontano(p, g.p); si_sente(p, A_ORECCHIO) && d < meglio) meglio = d, q = &c;
    }
    return q;
}
bool Mondo::annotata(Argomento di, int dato) const { return std::any_of(note.begin(), note.end(), [&](const Nota& n) { return n.di == di && n.dato == dato; }); }

// Ciò che è vero adesso e non si sa ancora: una notizia per volta, a caso
bool Mondo::trova_notizia(Colloquio& c, Argomento di) {
    std::vector<std::pair<int, Punto>> v;
    switch (di) {
        case Argomento::chiave:
            for (std::size_t k = 0; k < guardie.size(); ++k)
                if (const Guardia& a = guardie[k]; a.viva() && a.chiave() > 0 && static_cast<int>(k) != c.a && static_cast<int>(k) != c.b && !capo(a.tipo)) v.push_back({static_cast<int>(k), a.turno.guardia});
            break;
        case Argomento::cassa: for (std::size_t k = 0; k < cose.size(); ++k) if (cose[k].tipo == Cosa::cassa && cose[k].presente && !cose[k].aperta) v.push_back({static_cast<int>(k), cose[k].p}); break;
        case Argomento::segreto: for (const Discesa& q : segrete_) if (!q.scende) v.push_back({q.cella, {static_cast<float>(q.cella % m_.larghezza()) + 0.5f, static_cast<float>(q.cella / m_.larghezza()) + 0.5f, 0}}); break;
        case Argomento::leva:
            if (leva || saracinesche_.empty()) break;
            for (int y = 1; y + 1 < m_.altezza(); ++y)
                for (int x = 1; x + 1 < m_.larghezza(); ++x)
                    if (m_.at(x, y).uso == Uso::leva) v.push_back({m_.indice(x, y), {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, 0}});
            break;
        case Argomento::lavoro: if (impegno.in_corso()) for (std::size_t k = 0; k < cose.size(); ++k) if (cose[k].tipo == Cosa::lavoro && cose[k].presente && !cose[k].aperta) v.push_back({static_cast<int>(k), cose[k].p}); break;
        case Argomento::comando: if (const int k = comandante(); k >= 0) v.push_back({k, guardie[static_cast<std::size_t>(k)].p}); break;
        case Argomento::caduti: for (std::size_t k = 0; k < guardie.size(); ++k) if (guardie[k].trovato && !guardie[k].viva()) v.push_back({static_cast<int>(k), guardie[k].p}); break;
        default: c.dato = -1, c.dove = g.p; return true;
    }
    if (di != Argomento::caduti) std::erase_if(v, [&](const auto& q) { return annotata(di, q.first); });
    if (v.empty()) return false;
    const auto& q = v[static_cast<std::size_t>(giorno_.fino(static_cast<int>(v.size())))];
    c.dato = q.first, c.dove = q.second;
    return true;
}

// Sceglie che cosa si dicono fra ciò che va bene qui, adesso, a loro due; prima ciò che chi gioca non ha mai sentito
bool Mondo::prende_dialogo(Colloquio& c, Argomento di) {
    if (!trova_notizia(c, di)) return false;
    const Guardia& a = guardie[static_cast<std::size_t>(c.a)];
    const Guardia* b = c.b >= 0 ? &guardie[static_cast<std::size_t>(c.b)] : nullptr;
    int quartiere = 0;
    for (int k = 0; k < static_cast<int>(Quartiere::QUANTI); ++k) if (m_.palette == officina::nome(static_cast<Quartiere>(k))) quartiere = k;
    const bool ufficiale = a.tipo == Tipo::ufficiale || (b && b->tipo == Tipo::ufficiale);
    const int ora_ = (orario + tempo / (60 * TIC)) % (8 * 60), chi = comandante();
    const std::vector<Dialogo>& v = copione().dialoghi;
    std::vector<int> nuovi, vecchi;
    for (std::size_t k = 0; k < v.size(); ++k) {
        const Dialogo& d = v[k];
        if (d.di != di || !(d.quartieri >> quartiere & 1u) || ora_ < d.da || ora_ >= d.a || (d.ufficiale == 1 && !ufficiale) || (d.ufficiale == -1 && ufficiale) || (!b && !d.da_solo())) continue;
        if (d.comandante >= 0 && (chi < 0 || static_cast<int>(guardie[static_cast<std::size_t>(chi)].tipo) != d.comandante)) continue;
        if (d.abitudine >= 0 && fama.voce(d.abitudine) < 0.30f) continue;
        if (std::find(dette_.begin(), dette_.end(), static_cast<int>(k)) != dette_.end()) continue;
        (std::find(gia_udite.begin(), gia_udite.end(), d.sigla) == gia_udite.end() ? nuovi : vecchi).push_back(static_cast<int>(k));
    }
    std::vector<int>& da = !nuovi.empty() && (vecchi.empty() || giorno_.fino(100) < 85) ? nuovi : vecchi;
    if (da.empty()) return false;
    c.quale = da[static_cast<std::size_t>(giorno_.fino(static_cast<int>(da.size())))];
    dette_.push_back(c.quale);
    c.righe = v[static_cast<std::size_t>(c.quale)].righe, c.riga = c.tempo = c.sentite = 0, c.rivelata = false;
    std::vector<std::pair<std::string, std::string>> cose_;
    char s[16];
    std::snprintf(s, sizeof s, "%d:%02d", (22 + ora_ / 60) % 24, ora_ % 60 / 10 * 10);
    cose_.emplace_back("ora", s);
    if (c.dato >= 0) cose_.emplace_back("dove", dove(c.dove));
    if ((di == Argomento::chiave || di == Argomento::caduti) && c.dato >= 0) {
        const Guardia& q = guardie[static_cast<std::size_t>(c.dato)];
        cose_.emplace_back("chi", q.chi.empty() ? q.cognome : q.chi), cose_.emplace_back("colore", q.chiave() == 2 ? "d'argento" : "d'oro");
    }
    cose_.emplace_back("capo", chi >= 0 ? guardie[static_cast<std::size_t>(chi)].chi : "il comandante");
    cose_.emplace_back("quale", DETTO[static_cast<std::size_t>(impegno.quale)]);
    for (Dialogo::Riga& r : c.righe) r.testo = riempi(r.testo, cose_);
    return true;
}

// Un dialogo che comincia da sé, anche se nessuno ascolta: un ordine, un cambio, chi trova la lampada spenta
void Mondo::apre_bocca(int a, int b, Argomento di) {
    Colloquio c;
    c.a = a, c.b = b;
    if (!prende_dialogo(c, di)) {                           // già detti tutti: si ricomincia
        std::erase_if(dette_, [&](int k) { return copione().dialoghi[static_cast<std::size_t>(k)].di == di; });
        if (!prende_dialogo(c, di) && b < 0) return;
    }
    colloqui.push_back(std::move(c));
}

void Mondo::impara_da(const Colloquio& c) {
    const Dialogo& d = copione().dialoghi[static_cast<std::size_t>(c.quale)];
    if (!officina::notizia(d.di) || annotata(d.di, c.dato)) return;
    note.push_back({d.di, c.dato, c.dove, false});
    const std::string qui = dove(c.dove);
    switch (d.di) {
        case Argomento::chiave: { const Guardia& a = guardie[static_cast<std::size_t>(c.dato)]; notizia_("la chiave " + std::string(a.chiave() == 2 ? "d'argento" : "d'oro") + " la porta " + a.cognome + ", " + qui); break; }
        case Argomento::cassa: notizia_("una cassa, " + qui); break;
        case Argomento::segreto: notizia_("un passaggio, " + qui); break;
        case Argomento::leva: notizia_("la leva della saracinesca, " + qui); break;
        case Argomento::lavoro: notizia_(std::string(mansione(impegno.quale).titolo) + ", " + qui); break;
        case Argomento::comando: guardie[static_cast<std::size_t>(c.dato)].studiato = Guardia::CAPITO, notizia_(guardie[static_cast<std::size_t>(c.dato)].chi + ", e come prenderlo"); break;
        default: break;
    }
    merita(Merito::ascolto, 25);
}
void Mondo::notizia_(const std::string& s) { notizia = "Segnato sulla pianta: " + s + "."; }

void Mondo::conversa() {
    if (colloqui.empty()) return;
    if (udito_.empty() || tempo % 12 == 0) udito_ = distanze(nodo(g.p), Passo::suono, A_ORECCHIO + 4);
    auto calmo = [](const Guardia& a) { return a.viva() && !a.allertata && a.fase == Fase::ronda; };
    auto scioglie = [&](int chi) {
        if (chi < 0) return;
        Guardia& a = guardie[static_cast<std::size_t>(chi)];
        Turno& t = a.turno;
        t.con = -1, t.bisogno[T::compagnia] = 0;
        if (calmo(a) && (t.fa == Faccenda::parla || t.fa == Faccenda::ispeziona || t.fa == Faccenda::cambio)) finisce(a);
    };
    const bool occupate = std::any_of(colloqui.begin(), colloqui.end(), [&](const Colloquio& c) { return !c.righe.empty() && si_sente(guardie[static_cast<std::size_t>(c.a)].p, A_ORECCHIO + 2); });
    bool una = occupate;
    for (std::size_t n = 0; n < colloqui.size(); ++n) {
        Colloquio& c = colloqui[n];
        Guardia& a = guardie[static_cast<std::size_t>(c.a)];
        Guardia* b = c.b >= 0 ? &guardie[static_cast<std::size_t>(c.b)] : nullptr;
        if (!calmo(a) || (b && !calmo(*b))) c.finito = true;
        ++c.tempo;
        if (c.finito) {
        } else if (c.righe.empty()) {                       // un brusio, finché non c'è chi ascolta
            if ((c.tempo + c.a * 31) % 150 == 40) suona(Suono::brusio, a.p, 0.45f);
            if (!una && c.tempo > TIC / 2 && !notato_adesso() && si_sente(a.p, A_ORECCHIO)) {
                std::vector<Argomento> v;
                Colloquio prova = c;
                for (int k = 0; k <= static_cast<int>(Argomento::comando); ++k) if (trova_notizia(prova, static_cast<Argomento>(k))) v.push_back(static_cast<Argomento>(k));
                bool detto = !v.empty() && note.size() < 6 && giorno_.fino(100) < 62 && prende_dialogo(c, v[static_cast<std::size_t>(giorno_.fino(static_cast<int>(v.size())))]);
                if (!detto && giorno_.fino(100) < 45) detto = prende_dialogo(c, Argomento::caduti);
                if (!detto && giorno_.fino(100) < 30) detto = prende_dialogo(c, Argomento::fama);
                if (!detto) detto = prende_dialogo(c, Argomento::ozio);
                una = una || detto;
            }
            if (c.righe.empty() && c.tempo > std::max(a.turno.resta, 20 * TIC)) c.finito = true;
        } else {
            const Dialogo::Riga& r = c.righe[static_cast<std::size_t>(c.riga)];
            const Guardia& chi = guardie[static_cast<std::size_t>(std::max(0, c.di_chi()))];
            const int quanto = durata(r.testo);
            if (c.tempo == 1) suona(Suono::voce, chi.p, 0.6f);
            if (c.tempo == quanto / 2 && si_sente(chi.p, A_ORECCHIO)) ++c.sentite, c.rivelata = c.rivelata || r.svela;
            if (c.tempo >= quanto + 14) {
                c.tempo = 0;
                if (r.svela && c.rivelata) impara_da(c);
                if (++c.riga >= static_cast<int>(c.righe.size())) {
                    c.riga = static_cast<int>(c.righe.size()) - 1, c.finito = true;
                    const Dialogo& d = copione().dialoghi[static_cast<std::size_t>(c.quale)];
                    if (c.sentite >= static_cast<int>(c.righe.size()) - (c.righe.size() > 2)) {      // se ne può perdere una
                        ++g.ascoltate, merita(Merito::ascolto, 10);
                        if (std::find(udite.begin(), udite.end(), d.sigla) == udite.end()) udite.push_back(d.sigla);
                    }
                    if (d.di == Argomento::cambio && b && a.turno.fa == Faccenda::cambio) {      // il cambio della guardia
                        std::swap(a.ronda, b->ronda), std::swap(a.turno.guardia, b->turno.guardia), std::swap(a.turno.guardia_ang, b->turno.guardia_ang);
                        a.tappa = b->tappa = 0, a.turno.giri = b->turno.giri = 0;
                    }
                }
            }
        }
        if (colloqui[n].finito) scioglie(colloqui[n].a), scioglie(colloqui[n].b);
    }
    std::erase_if(colloqui, [](const Colloquio& c) { return c.finito; });
}

// Una notizia ha servito quando si arriva a ciò che diceva
void Mondo::guarda_note() {
    if (note.empty() || tempo % 20) return;
    for (Nota& n : note) {
        if (n.usata) continue;
        const auto k = static_cast<std::size_t>(std::max(0, n.dato));
        switch (n.di) {
            case Argomento::chiave: n.usata = !guardie[k].viva(); break;
            case Argomento::cassa: n.usata = cose[k].aperta; break;
            case Argomento::segreto: n.usata = std::any_of(segrete_.begin(), segrete_.end(), [&](const Discesa& q) { return q.cella == n.dato && q.scende; }); break;
            case Argomento::leva: n.usata = leva; break;
            case Argomento::lavoro: n.usata = !impegno.in_corso(); break;
            case Argomento::comando: n.usata = !guardie[k].viva(); break;
            default: break;
        }
        if (n.usata) ++g.notizie;
    }
}

void Mondo::vivono() {
    if (tempo == 1) comincia_vita();
    if (!faccende) return;
    guarda_lampade(), conversa(), guarda_note();
}

}  // namespace officina
