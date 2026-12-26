// Che cosa succede dove arriva un colpo: schegge e segni secondo il materiale, arredi che si rompono, lampade che si spengono,
// corpi che incassano la spinta. Il caso degli effetti è vista_, così non cambia la partita.
#include <algorithm>
#include <array>
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265f, GRAVITA = 9.0f / (TIC * TIC);
constexpr std::size_t TROPPI = 1500;                        // oltre, la polvere si risparmia

// Quante schegge, scintille e sbuffi di polvere salta via da un colpo normale, e che voce ha
struct Resa_colpo { int schegge, scintille, polvere; float slancio; Suono voce; float forte; };
const Resa_colpo& resa(Materia m) {
    static constexpr Resa_colpo v[] = {
        {6, 4, 5, 0.030f, Suono::colpo_muro, 0.7f},      {8, 1, 6, 0.028f, Suono::colpo_muro, 0.7f},   {7, 0, 8, 0.022f, Suono::colpo_muro, 0.7f},     {9, 0, 2, 0.032f, Suono::colpo_legno, 0.8f},
        {1, 13, 1, 0.040f, Suono::colpo_metallo, 0.7f},  {12, 3, 0, 0.026f, Suono::vetro, 0.8f},       {6, 0, 3, 0.014f, Suono::colpo_muro, 0.35f},    {9, 1, 3, 0.028f, Suono::coccio, 0.6f},
        {8, 0, 0, 0.016f, Suono::colpo_muro, 0.25f},     {5, 0, 9, 0.024f, Suono::colpo_muro, 0.6f},   {6, 0, 2, 0.026f, Suono::colpo_legno, 0.6f},    {0, 0, 0, 0.030f, Suono::spruzzo, 0.7f},
        {0, 0, 0, 0.030f, Suono::spruzzo, 0.7f},         {0, 0, 0, 0.020f, Suono::sfiato, 0.6f},       {0, 0, 0, 0.040f, Suono::spruzzo, 0.6f},        {0, 0, 0, 0.020f, Suono::colpo_carne, 1.0f},
        {0, 0, 0, 0.024f, Suono::spruzzo, 0.6f}};
    return v[static_cast<std::size_t>(m)];
}
}  // namespace

void Mondo::grana(const Punto& p, Grana t, int quanti, float forza, const Punto& verso) {
    const bool leggera = t == Grana::polvere || t == Grana::fumo;
    if (leggera && grani.size() > TROPPI) return;
    for (int i = 0; i < quanti; ++i) {
        const Punto v{(verso.x * 0.7f + vista_.fra(-0.6f, 0.6f)) * forza, (verso.y * 0.7f + vista_.fra(-0.6f, 0.6f)) * forza, (verso.z + vista_.fra(-0.2f, 0.8f)) * forza};
        const int vita = t == Grana::polvere ? 26 + vista_.fino(26) : t == Grana::fumo ? 60 + vista_.fino(60) : t == Grana::sangue || t == Grana::goccia ? 60 : t == Grana::scheggia ? 260 + vista_.fino(420) : 16 + vista_.fino(30);
        grani.push_back({p, v, t, static_cast<std::int16_t>(vita), static_cast<std::int16_t>(vita), Materia::pietra, static_cast<std::uint8_t>(vista_.fino(256))});
    }
}

// Pezzi del materiale colpito, che rimbalzano e restano a terra per qualche secondo
void Mondo::schegge(const Punto& p, const Punto& verso, Materia che, float forza) {
    const Resa_colpo& r = resa(che);
    const auto quante = [forza](int n) { return static_cast<int>(static_cast<float>(n) * forza + 0.5f); };
    if (che == Materia::acqua || che == Materia::vino || che == Materia::nafta) {
        const std::size_t da = grani.size();
        grana(p, Grana::goccia, quante(12), 0.030f, {verso.x, verso.y, 0.9f});
        for (std::size_t i = da; i < grani.size(); ++i) grani[i].che = che;
        return;
    }
    if (che == Materia::fuso) return grana(p, Grana::brace, quante(14), 0.045f, {verso.x, verso.y, 1.0f});
    const std::size_t da = grani.size();
    if (da < TROPPI) grana(p, Grana::scheggia, quante(r.schegge), r.slancio, verso);
    for (std::size_t i = da; i < grani.size(); ++i) grani[i].che = che;
    grana(p, Grana::scintilla, quante(r.scintille), 0.036f, verso);
    const std::size_t poi = grani.size();
    grana(p, Grana::polvere, quante(r.polvere), 0.011f, verso);
    for (std::size_t i = poi; i < grani.size(); ++i) grani[i].che = che;
}

void Mondo::impatto(const Colpito& k, const Punto& dir, float forza, bool muto) {
    if (k.faccia == 6) return;
    if (m_.allagabile() && k.p.z < livello - 0.01f) {       // il colpo si ferma nell'acqua: resta lo spruzzo sul pelo
        const float su = dir.z < -1e-4f ? (livello - k.p.z) / dir.z : 0.0f;
        const Punto q{k.p.x + dir.x * su, k.p.y + dir.y * su, livello + 0.02f};
        urti.push_back({q, {0, 0, 1}, Materia::acqua, forza, vista_.intero()}), schegge(q, {0, 0, 1}, Materia::acqua, forza);
        if (!muto) suona(resa(Materia::acqua).voce, q, resa(Materia::acqua).forte);
        return;
    }
    const Cella& c = m_.at(k.cx, k.cy);
    const Sup s = k.faccia == 4 ? c.pav : k.faccia == 5 ? c.sof : c.fascia(k.p.z, k.faccia);
    const Materia che = k.faccia == 4 && c.colata ? Materia::fuso : k.faccia == 4 && c.bagnato ? Materia::acqua : materia(s);
    // il materiale salta via dalla faccia, piegato dalla parte del rimbalzo
    constexpr float NX[] = {-1, 1, 0, 0, 0, 0}, NY[] = {0, 0, -1, 1, 0, 0}, NZ[] = {0, 0, 0, 0, 1, -1};
    Punto n{NX[k.faccia], NY[k.faccia], NZ[k.faccia]};
    if (c.tondo && k.faccia < 4) { const float x = k.p.x - static_cast<float>(k.cx) - 0.5f, y = k.p.y - static_cast<float>(k.cy) - 0.5f, l = std::max(0.01f, std::hypot(x, y)); n = {x / l, y / l, 0}; }
    const float a = 2.0f * (dir.x * n.x + dir.y * n.y + dir.z * n.z);
    const Punto r{dir.x - a * n.x, dir.y - a * n.y, dir.z - a * n.z}, via{n.x * 0.8f + r.x * 0.5f, n.y * 0.8f + r.y * 0.5f, n.z * 0.8f + r.z * 0.5f + 0.15f};
    const Punto fuori{k.p.x + n.x * 0.03f, k.p.y + n.y * 0.03f, k.p.z + n.z * 0.03f};
    urti.push_back({fuori, via, che, forza, vista_.intero()});
    schegge(fuori, via, che, forza);
    if (!muto) suona(resa(che).voce, k.p, resa(che).forte * std::min(1.2f, 0.7f + 0.3f * forza));
    if ((s == Sup::tubi || s == Sup::quadro || s == Sup::neon) && k.faccia < 4 && getti.size() < 24) {          // un tubo sfiata, un quadro frigge
        const bool tubo = s == Sup::tubi;
        getti.push_back({fuori, n, tubo ? Materia::vapore : Materia::ferro, tubo ? 260 : 70});
        suona(tubo ? Suono::sfiato : Suono::sfrigola, k.p, 0.7f);
    }
    if (c.colata) return;
    const bool piana = k.faccia >= 4;
    segni.push_back({k.cx, k.cy, k.faccia, piana ? k.p.x : m_.lungo(k), piana ? k.p.y : k.p.z, che == Materia::acqua ? Segno::chiazza : Segno::foro, vista_.intero(), che, std::atan2(dir.z, k.faccia < 2 ? dir.y : dir.x), forza});
}

// Sangue: uno sbuffo dove entra il colpo, gocce nella sua direzione, e ciò che passa macchia quello che sta dietro
void Mondo::sanguina(const Punto& p, const Punto& d, int danno, bool testa, const Colpito& muro, float t) {
    const float k = std::clamp(static_cast<float>(danno) / 45.0f, 0.45f, 1.7f);
    urti.push_back({p, {-d.x * 0.4f, -d.y * 0.4f, 0.3f}, Materia::carne, testa ? k * 1.25f : k, vista_.intero()});
    grana(p, Grana::sangue, 5 + static_cast<int>(9.0f * k), 0.016f + 0.012f * k, {d.x, d.y, 0.35f});
    grana(p, Grana::sangue, testa ? 5 : 3, 0.012f, {-d.x, -d.y, 0.4f});
    const float oltre = muro.t - t;
    if (!muro.preso || muro.faccia > 5 || oltre > 2.6f) return;
    const bool piana = muro.faccia >= 4;
    const float giro = piana ? std::atan2(d.y, d.x) : std::atan2(d.z - 0.12f * oltre, muro.faccia < 2 ? d.y : d.x);
    segni.push_back({muro.cx, muro.cy, muro.faccia, piana ? muro.p.x : m_.lungo(muro), piana ? muro.p.y : muro.p.z, Segno::schizzo, vista_.intero(), Materia::carne, giro, k * (1.15f - oltre / 3.2f)});
}

// Un colpo finito a terra su un caduto non buca il pavimento
bool Mondo::strazia(const Punto& p, const Punto& d) {
    for (Guardia& a : guardie) {
        if (a.viva() || a.tempo < 20 || std::hypot(a.p.x - p.x, a.p.y - p.y) > 0.34f || std::abs(a.p.z - p.z) > 0.25f) continue;
        const Punto q{p.x, p.y, p.z + 0.10f};
        urti.push_back({q, {-d.x, -d.y, 0.8f}, Materia::carne, 0.6f, vista_.intero()});
        grana(q, Grana::sangue, 6, 0.018f, {d.x, d.y, 0.8f}), suona(Suono::colpo_carne, q, 0.7f);
        a.spinta.x += d.x * 0.010f, a.spinta.y += d.y * 0.010f;
        return true;
    }
    return false;
}

// --- arredi -----------------------------------------------------------------------------------------------------------

bool Mondo::incontra(const Cosa& c, const Punto& o, const Punto& d, float fine, float& t) const {
    if (!c.presente || !c.fatta) return false;
    if (const Corpo* b = corpo_di(c); b && b->inv > 0 && b->a.z.z < 0.9f) {      // sul fianco, o per aria: conta com'è messo
        float k = 0;
        if (!b->raggio(o, d, fine, k) || k >= fine) return false;
        t = std::max(0.05f, k);
        return true;
    }
    const float piano = std::max(1e-4f, std::hypot(d.x, d.y)), ex = c.p.x - o.x, ey = c.p.y - o.y, k = (ex * d.x + ey * d.y) / (piano * piano);
    if (k < 0.05f || k >= fine || std::abs(ex * d.y - ey * d.x) / piano > c.fatta->largo) return false;
    const float z = o.z + d.z * k - c.p.z;
    if (z < c.fatta->basso || z > c.fatta->alto) return false;
    t = std::max(0.05f, k - c.fatta->largo * 0.7f);
    return true;
}

void Mondo::urta(std::size_t i, const Punto& p, const Punto& d, int danno) {
    Cosa& c = cose[i];
    const Fibra& f = *c.fatta;
    const float k = std::clamp(static_cast<float>(danno) / 40.0f, 0.5f, 1.6f);
    urti.push_back({p, {-d.x, -d.y, 0.25f}, f.che, k, vista_.intero()});
    schegge(p, {-d.x * 0.6f, -d.y * 0.6f, 0.5f}, f.che, k * 0.7f);
    suona(resa(f.che).voce, p, resa(f.che).forte);
    c.trema = 9;
    if (c.nome == "botte" && getti.size() < 24) getti.push_back({p, {-d.x, -d.y, 0}, Materia::vino, 160});
    reagisce_cosa(i, p, d, danno), smuove(i, p, d, 0.22f * static_cast<float>(danno));
    if (!tiene(f)) return;
    c.danno += danno;
    if (c.danno >= tiene(f)) rompi(i, d);
}

void Mondo::rompi(std::size_t i, const Punto& d) {
    Cosa& c = cose[i];
    if (!c.presente || !c.fatta) return;
    const Fibra& f = *c.fatta;
    const Punto p = c.p;
    const std::string che = c.nome;
    danni += prezzo(che);
    if (g.tiene == static_cast<int>(i)) g.tiene = -1;
    if (c.tipo == Cosa::lavoro) {                           // resta lì, rotto: e rotto va bene lo stesso
        for (int k = 0; k < 3; ++k) schegge({p.x + vista_.fra(-0.5f, 0.5f) * f.largo, p.y + vista_.fra(-0.5f, 0.5f) * f.largo, p.z + f.basso + (f.alto - f.basso) * (0.2f + 0.3f * static_cast<float>(k))}, {d.x * 0.7f, d.y * 0.7f, 0.7f}, f.che, 1.2f);
        urti.push_back({{p.x, p.y, p.z + 0.5f * (f.basso + f.alto)}, {0, 0, 1}, f.che, 2.0f, vista_.intero()});
        segni.push_back({static_cast<int>(p.x), static_cast<int>(p.y), 4, p.x, p.y, Segno::cocci, vista_.intero(), f.che, 0, 1.3f});
        if (f.che == Materia::ferro && getti.size() < 24) getti.push_back({{p.x, p.y, p.z + 0.6f * f.alto}, {0, 0, 1.0f}, Materia::ferro, 160});
        c.fatta = nullptr, c.trema = 24, ++rotti;
        rumore(p, 9.0f), compie(i, true);
        if (!c.aperta) c.aperta = true, c.nome = mansione(incarico_di(che)).finito;           // un pezzo di un altro lavoro, o di uno già andato
        return;
    }
    const bool appeso = f.basso > 0.6f || f.alto < 0;
    c.presente = appeso, c.rotta = appeso, c.fatta = nullptr, c.trema = 24, c.resti = !appeso, ++rotti;
    const float su = f.basso + (f.alto - f.basso) * 0.5f;
    for (int k = 0; k < 3; ++k) {
        const float z = p.z + f.basso + (f.alto - f.basso) * (0.2f + 0.3f * static_cast<float>(k));
        schegge({p.x + vista_.fra(-0.6f, 0.6f) * f.largo, p.y + vista_.fra(-0.6f, 0.6f) * f.largo, z}, {d.x * 0.7f, d.y * 0.7f, appeso ? -0.2f : 0.7f}, f.che, 1.1f);
    }
    urti.push_back({{p.x, p.y, p.z + su}, {0, 0, 1}, f.che, 2.2f, vista_.intero()});
    const float terra = m_.appoggio(static_cast<int>(p.x), static_cast<int>(p.y), p.z + 0.1f, 0.3f);
    if (!appeso && p.z > terra + 0.12f) c.resti = 0;       // si è rotto in aria, o in cima a una pila: per terra vanno i pezzi, non un moncone sospeso
    auto resti = [&](std::uint8_t tipo, Materia m, float quanto) { segni.push_back({static_cast<int>(p.x), static_cast<int>(p.y), 4, p.x, p.y, tipo, vista_.intero(), m, std::atan2(d.y, d.x), quanto}); };
    if (appeso) segni.push_back({static_cast<int>(p.x), static_cast<int>(p.y), 4, p.x, p.y, Segno::cocci, vista_.intero(), f.che, 0, 0.6f});
    else if (terra > -999.0f) {
        if (che == "botte") resti(Segno::chiazza, Materia::vino, 1.7f);
        if (che == "lavabo") resti(Segno::chiazza, Materia::acqua, 1.5f), getti.push_back({{p.x, p.y, p.z + 0.3f}, {0, 0, 2.2f}, Materia::acqua, 420});
        if (f.che == Materia::foglia) resti(Segno::cocci, Materia::terra, 1.0f);
        resti(Segno::cocci, f.che, std::clamp(f.largo / 0.20f, 0.7f, 1.5f));
    }
    if (f.lume) spegne(i, f, true);
    if (che == "lampadario") g.lampadari += causa_ != Causa::altrui;
    if (che == "lampadario" && c.corpo >= 0) fisica.corpi[static_cast<std::size_t>(c.corpo)].appeso = false, fisica.corpi[static_cast<std::size_t>(c.corpo)].mio = causa_ != Causa::altrui, fisica.sveglia(c.corpo);      // si stacca, e sotto c'è chi c'è
    if (!appeso) {                                          // dove stava lui, adesso, ci sono i suoi pezzi
        const int quanti = f.che == Materia::legno ? 5 : f.che == Materia::ferro || f.che == Materia::pietra ? 4 : 0;
        scorpora(i);
        if (quanti) detriti({p.x, p.y, p.z + 0.25f}, {d.x * 0.8f, d.y * 0.8f, 0.35f}, f.che, quanti, 1.8f, 0.16f);
    }
    scende_da(p);                                           // ciò che stava sopra finisce a terra
    suona(f.che == Materia::legno ? Suono::crollo : f.che == Materia::ferro ? Suono::colpo_metallo : resa(f.che).voce, p, f.che == Materia::foglia || f.che == Materia::stoffa ? 0.6f : 1.2f);
    rumore(p, 8.0f);
    if (f.dentro && caso_.fino(100) < 18) {
        const float verso = caso_.fra(0, 2 * PI);
        lascia(crea(f.dentro, p, 0), p, verso, 0.18f);
    }
}

float Mondo::attraversa(const Punto& o, const Punto& d, float fine, int danno) {
    float resta = 1.0f;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        float t = 0;
        if (!incontra(cose[i], o, d, fine, t)) continue;
        resta *= cose[i].fatta->passa;
        urta(i, {o.x + d.x * t, o.y + d.y * t, o.z + d.z * t}, d, danno);
    }
    return resta;
}

// --- esplosioni -------------------------------------------------------------------------------------------------------

void Mondo::scoppia(const Punto& p, int danno, float raggio, int suo, bool nemica) {
    suona(Suono::scoppio, p, 1.5f);
    rumore(p, 27.0f);
    grana(p, Grana::brace, 46, 0.075f, {0, 0, 0.5f});
    grana(p, Grana::fumo, 16, 0.02f, {0, 0, 0.7f});
    grana(p, Grana::scintilla, 30, 0.11f, {0, 0, 0.5f});
    const int cx = static_cast<int>(p.x), cy = static_cast<int>(p.y);
    segni.push_back({cx, cy, 4, p.x, p.y, Segno::bruciatura, vista_.intero()});
    if (m_.dentro(cx, cy) && !m_.at(cx, cy).muro) {         // il pavimento salta, la polvere corre rasoterra, il soffitto lascia cadere qualcosa
        const Cella& c = m_.at(cx, cy);
        schegge({p.x, p.y, std::max(p.z - 0.2f, c.f + 0.05f)}, {0, 0, 1.5f}, materia(c.pav), 3.2f);
        for (int k = 0; k < 26; ++k) {
            const float a = 2 * PI * static_cast<float>(k) / 26.0f, v = vista_.fra(0.045f, 0.075f);
            grani.push_back({{p.x, p.y, c.f + 0.06f}, {std::cos(a) * v, std::sin(a) * v, 0.002f}, Grana::polvere, 40, 40, materia(c.pav), static_cast<std::uint8_t>(vista_.fino(256))});
        }
        if (!c.cielo)
            for (int k = 0; k < 12; ++k) {
                const float x = p.x + vista_.fra(-1.6f, 1.6f), y = p.y + vista_.fra(-1.6f, 1.6f);
                if (!m_.dentro(static_cast<int>(x), static_cast<int>(y)) || m_.at(static_cast<int>(x), static_cast<int>(y)).muro) continue;
                grani.push_back({{x, y, m_.at(static_cast<int>(x), static_cast<int>(y)).c - 0.04f}, {0, 0, vista_.fra(-0.01f, 0)}, k % 3 ? Grana::polvere : Grana::scheggia, 90, 90, materia(c.sof), static_cast<std::uint8_t>(vista_.fino(256))});
            }
    }
    auto forza = [&](const Punto& q) {
        const float d = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y) + (q.z - p.z) * (q.z - p.z));
        return d < raggio && m_.vede(p, q) ? 1.0f - d / raggio : 0.0f;
    };
    causa_ = nemica ? Causa::altrui : Causa::scoppio;
    for (Guardia& a : guardie) {
        if (const float f = forza({a.p.x, a.p.y, a.p.z + (a.viva() ? 0.5f : 0.15f)}); f > 0) {
            if (a.viva()) colpisci(a, static_cast<int>(static_cast<float>(danno) * f * (nemica && capo(a.tipo) ? 0.1f : 1.0f)), p, Parte::corpo);
            else { const float l = std::max(0.1f, std::hypot(a.p.x - p.x, a.p.y - p.y)); a.spinta.x += (a.p.x - p.x) / l * 0.10f * f, a.spinta.y += (a.p.y - p.y) / l * 0.10f * f; }
        }
    }
    if (const float f = forza({g.p.x, g.p.y, g.p.z + 0.4f}); f > 0) ferisci(static_cast<int>(static_cast<float>(suo) * f), p, Colpa::scoppio);
    for (std::size_t k = 0, n = cose.size(); k < n; ++k) {
        const Punto q = cose[k].p;
        if (!cose[k].presente) continue;
        if (cose[k].tipo == Cosa::lavoro && !cose[k].aperta && impegno.in_corso() && incarico_di(cose[k].nome) == impegno.quale && forza({q.x, q.y, q.z + 0.4f}) > 0.3f) {
            if (impegno.quale == Incarico::deposito) innesca(k, 2 * TIC), notizia = "Le munizioni hanno preso fuoco. Corri!";
            else if (impegno.quale == Incarico::carte) cose[k].aperta = true, cose[k].nome = mansione(Incarico::carte).finito, suona(Suono::crollo, q), conclude(false, "Il forziere è aperto, ma le carte sono cenere.");
        }
        if (cose[k].tipo == Cosa::barile) { if (forza({q.x, q.y, q.z + 0.3f}) > 0.15f) danneggia_barile(k, 2); continue; }
        if (!cose[k].fatta) continue;
        const Fibra& f = *cose[k].fatta;
        const float u = forza({q.x, q.y, q.z + (f.basso + f.alto) * 0.5f}), l = std::max(0.1f, std::hypot(q.x - p.x, q.y - p.y));
        if (u <= 0) continue;
        cose[k].trema = 16;
        if (!tiene(f)) { reagisce_cosa(k, {q.x, q.y, q.z + 0.3f}, {(q.x - p.x) / l, (q.y - p.y) / l, 0}, static_cast<int>(static_cast<float>(danno) * u * 1.6f)); continue; }
        cose[k].danno += static_cast<int>(static_cast<float>(danno) * u * 1.6f);
        if (cose[k].danno >= tiene(f)) rompi(k, {(q.x - p.x) / l, (q.y - p.y) / l, 0.3f});
    }
    sbreccia(p, danno, raggio), onda(p, danno, raggio * 1.25f);
}

// --- ogni tic ---------------------------------------------------------------------------------------------------------

// Chi incassa indietreggia, chi cade scivola e la pozza si allarga; chi è ferito a metà lascia gocce dove passa
void Mondo::muovi_corpi() {
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        Guardia& a = guardie[i];
        const int cx = static_cast<int>(a.p.x), cy = static_cast<int>(a.p.y);
        const float mole = a.tipo == Tipo::cane ? 0.72f : capo(a.tipo) ? 1.3f : 1.0f;
        if (!a.viva()) {
            constexpr int QUANDO[] = {18, 62, 135, 230};
            for (int k = 0; k < 4; ++k) if (a.tempo == QUANDO[k]) segni.push_back({cx, cy, 4, a.p.x, a.p.y, Segno::pozza, static_cast<std::uint32_t>(i * 977 + 13), Materia::carne, a.ang, (0.34f + 0.22f * static_cast<float>(k)) * mole});
        } else if (a.cammina && a.vita * 2 < a.massima && !capo(a.tipo) && (tempo + static_cast<int>(i) * 7) % 26 == 0) {
            segni.push_back({cx, cy, 4, a.p.x + vista_.fra(-0.08f, 0.08f), a.p.y + vista_.fra(-0.08f, 0.08f), Segno::schizzo, vista_.intero(), Materia::carne, a.ang, 0.28f});
        }
        const float v = std::hypot(a.spinta.x, a.spinta.y);
        if (v < 0.0008f) { a.spinta = {}; continue; }
        const Punto q{a.p.x + a.spinta.x, a.p.y + a.spinta.y, a.p.z};
        if (libero(q, a.viva() ? 0.30f : 0.20f, 0.3f, 0.3f) && (!a.viva() || std::hypot(q.x - g.p.x, q.y - g.p.y) > 0.6f)) {
            a.p.x = q.x, a.p.y = q.y;
            if (const float s = m_.appoggio(static_cast<int>(q.x), static_cast<int>(q.y), a.p.z, 0.35f); s > -999.0f) a.p.z += (s - a.p.z) * 0.4f;
            if (!a.viva() && (a.striscia += v) > 0.13f) a.striscia = 0, segni.push_back({static_cast<int>(q.x), static_cast<int>(q.y), 4, q.x, q.y, Segno::schizzo, vista_.intero(), Materia::carne, std::atan2(a.spinta.y, a.spinta.x), 0.55f * mole});
        } else {
            a.spinta.x *= -0.25f, a.spinta.y *= -0.25f;
        }
        const float freno = a.viva() ? 0.80f : 0.88f;
        a.spinta.x *= freno, a.spinta.y *= freno;
    }
    for (Cosa& c : cose) if (c.trema > 0) --c.trema;
}

void Mondo::muovi_grani() {
    for (Getto& q : getti) {
        --q.vita;
        const float cala = std::min(1.0f, static_cast<float>(q.vita) / 80.0f);
        auto esce = [&](Grana t, float forza, int vita) {
            grani.push_back({q.p, {q.verso.x * forza + vista_.fra(-0.003f, 0.003f), q.verso.y * forza + vista_.fra(-0.003f, 0.003f), q.verso.z * forza + vista_.fra(-0.002f, 0.004f)}, t, static_cast<std::int16_t>(vita), static_cast<std::int16_t>(vita), q.che,
                             static_cast<std::uint8_t>(vista_.fino(256))});
        };
        if (q.che == Materia::vapore) { if (tempo % 3 == 0 && grani.size() < TROPPI) esce(Grana::fumo, 0.030f * (0.4f + 0.6f * cala), 34); }
        else if (q.che == Materia::ferro) { if (vista_.fino(6) == 0) grana(q.p, Grana::scintilla, 5, 0.030f, q.verso); }
        else if (vista_.uno() < 0.25f + 0.75f * cala) esce(Grana::goccia, 0.016f * (0.35f + 0.65f * cala), 90);
    }
    std::erase_if(getti, [](const Getto& q) { return q.vita <= 0; });

    for (Particella& p : grani) {
        --p.vita;
        const bool vola = p.tipo == Grana::fumo || p.tipo == Grana::polvere || p.tipo == Grana::veleno || p.tipo == Grana::vampa, liquida = p.tipo == Grana::sangue || p.tipo == Grana::goccia, foglia = p.tipo == Grana::scheggia && (p.che == Materia::foglia || p.che == Materia::stoffa);
        if (p.v.x == 0 && p.v.y == 0 && p.v.z == 0 && !vola) continue;                      // ferma a terra
        p.v.z -= vola ? -0.00004f : GRAVITA * (foglia ? 0.16f : 0.8f);
        if (vola) p.v.x *= 0.94f, p.v.y *= 0.94f, p.v.z *= 0.97f;
        if (foglia) p.v.x *= 0.96f, p.v.y *= 0.96f, p.v.z = std::max(p.v.z, -0.012f);        // foglie e stoffa planano
        const Punto q{p.p.x + p.v.x, p.p.y + p.v.y, p.p.z + p.v.z};
        const int cx = static_cast<int>(q.x), cy = static_cast<int>(q.y);
        if (!m_.dentro(cx, cy)) { p.vita = 0; continue; }
        const Cella& k = m_.at(cx, cy);
        const float base = k.soletta() && p.p.z >= k.s1 - 0.01f ? k.s1 : k.f;
        if (k.muro || (q.z > k.sopra(q.x, q.y) && !k.cielo)) {
            if (liquida && k.muro) {                        // una goccia su un muro ci resta
                const int px = static_cast<int>(p.p.x), py = static_cast<int>(p.p.y), faccia = px != cx ? (px < cx ? 0 : 1) : (py < cy ? 2 : 3);
                if ((px != cx || py != cy) && vista_.fino(3) == 0)
                    segni.push_back({cx, cy, faccia, faccia < 2 ? q.y : q.x, q.z, p.tipo == Grana::sangue ? Segno::schizzo : Segno::chiazza, vista_.intero(), p.tipo == Grana::sangue ? Materia::carne : p.che, std::atan2(p.v.z, faccia < 2 ? p.v.y : p.v.x), 0.30f});
                p.vita = 0;
                continue;
            }
            p.v.x *= -0.3f, p.v.y *= -0.3f;
            if (p.tipo == Grana::pioggia) p.vita = 0;
        } else if (q.z <= base) {
            p.p = {q.x, q.y, base};
            if (p.tipo == Grana::bossolo && p.v.z < -0.012f) suona(Suono::bossolo, p.p, 0.25f);
            if (liquida && p.v.z < -0.006f && vista_.fino(3) == 0)
                segni.push_back({cx, cy, 4, q.x, q.y, p.tipo == Grana::sangue ? Segno::schizzo : Segno::chiazza, vista_.intero(), p.tipo == Grana::sangue ? Materia::carne : p.che, std::atan2(p.v.y, p.v.x), p.tipo == Grana::sangue ? 0.42f : 0.25f});
            if (p.tipo == Grana::pioggia || liquida || (k.colata && !k.soletta())) p.vita = 0;
            p.v.z *= -0.35f, p.v.x *= 0.5f, p.v.y *= 0.5f;
            if (std::abs(p.v.z) < 0.004f) p.v = {};
        } else {
            p.p = q;
        }
    }
    std::erase_if(grani, [](const Particella& p) { return p.vita <= 0; });
}

}  // namespace officina
