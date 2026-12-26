// Le armi che non sparano una palla sola: i pallini, i dardi e i razzi che volano, il fuoco che resta e chi ci finisce dentro.
#include <algorithm>
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr float VELOCE[] = {30.0f / TIC, 16.0f / TIC}, CADE[] = {2.4f / (TIC * TIC), 2.0f / (TIC * TIC)};       // dardo e razzo
constexpr int TACCA = 14, ARDE = 3 * TIC, ACCESO = 12 * TIC, ACCECA = 5 * TIC / 2;
constexpr std::size_t FIAMME = 48, TROPPI = 1500;
constexpr float DIETRO = 0.06f;                             // si guarda da poco prima: ciò che sta sul confine fra due tic non si salta
float lontano(const Punto& a, const Punto& b) { return std::hypot(a.x - b.x, a.y - b.y); }
Punto lungo(const Punto& o, const Punto& d, float t) { return {o.x + d.x * t, o.y + d.y * t, o.z + d.z * t}; }
bool brucia_bene(Materia m) { return m == Materia::legno || m == Materia::stoffa || m == Materia::foglia; }
}  // namespace

// --- la doppietta -----------------------------------------------------------------------------------------------------

// Ogni pallino fa la sua strada; chi ne prende tanti insieme li sente come un colpo solo
void Mondo::rosa(const Scheda& s, const Punto& o, float ang, float alzo, float cono, float forza) {
    struct Preso { int danno = 0, pallini = 0, testa = 0; float t = 0; };
    std::vector<Preso> presi(guardie.size());
    bool sfondata = false;
    causa_ = Causa::doppietta;
    for (int k = 0; k < s.pallini; ++k) {
        const float a = caso_.fra(0, 2 * PI), r = cono * std::sqrt(caso_.uno()), v = ang + r * std::cos(a), z = alzo + r * std::sin(a), n = std::sqrt(1.0f + z * z);
        const Punto d{std::cos(v) / n, std::sin(v) / n, z / n};
        const Colpito muro = m_.raggio(o, d, 60.0f);
        const float fondo = muro.preso ? muro.t : 60.0f;
        float resta = forza;
        bool fermo = false;
        for (const Bersaglio& b : bersagli(o, d, fondo)) {
            const Punto fine = lungo(o, d, b.t);
            const float quanto = std::clamp(1.10f - b.t * s.cala, 0.12f, 1.0f) * (b.t > s.gittata ? 0.6f : 1.0f) * resta;
            if (b.arredo >= 0) {
                resta *= cose[static_cast<std::size_t>(b.arredo)].fatta->passa;
                urta(static_cast<std::size_t>(b.arredo), fine, d, static_cast<int>(1.3f * static_cast<float>(s.danno + caso_.fino(s.sorte)) * quanto));
                continue;
            }
            if (b.barile >= 0) { schegge(fine, {-d.x, -d.y, 0.3f}, Materia::ferro, 0.4f), danneggia_barile(static_cast<std::size_t>(b.barile), 1); }
            else {
                Preso& p = presi[static_cast<std::size_t>(b.chi)];
                const bool testa = b.parte == Parte::testa;
                p.danno += static_cast<int>(static_cast<float>((testa ? s.testa : s.danno) + caso_.fino(s.sorte)) * quanto), ++p.pallini, p.testa += testa, p.t = b.t;
                sanguina(fine, d, 9, false, muro, b.t);
            }
            fermo = true;
            break;
        }
        if (fermo || !muro.preso) continue;
        if (!sfondata) sfondata = sfonda(muro);
        if (muro.faccia != 4 || !strazia(muro.p, d)) impatto(muro, d, 0.55f, k > 1), logora(muro, s.danno);
    }
    bool contato = false;
    for (std::size_t i = 0; i < presi.size(); ++i) {
        const Preso& p = presi[i];
        Guardia& a = guardie[i];
        if (!p.pallini || !a.viva()) continue;
        if (!contato) ++g.a_segno, contato = true;
        const bool testa = p.testa * 2 > p.pallini;
        g.da_centro = 0, g.parte = testa ? Parte::testa : Parte::corpo, causa_ = Causa::doppietta;
        const Punto q{a.p.x, a.p.y, a.p.z + 0.6f};
        suona(Suono::colpo_carne, q, 1.2f);
        colpisci(a, p.danno, g.p, g.parte, g.arma().ha(Tratto::imboscata) ? 3 : 2);
        const float l = std::max(0.1f, lontano(g.p, a.p)), forte = capo(a.tipo) ? 0.0f : 0.010f * static_cast<float>(p.pallini);
        a.spinta.x += (a.p.x - g.p.x) / l * forte, a.spinta.y += (a.p.y - g.p.y) / l * forte;
        if (a.viva() && p.pallini >= 5 && !capo(a.tipo)) a.cammino.clear(), a.cieco = a.fianco = false, fase(a, Fase::dolore, 46 + caso_.fino(14));       // steso, per un attimo
    }
    const float n = std::sqrt(1.0f + alzo * alzo);
    premi_vicino(o, {std::cos(ang) / n, std::sin(ang) / n, alzo / n}, s.gittata, s.preme);
}

// Una porta senza serratura, da vicino, si spalanca addosso a chi le sta dietro
bool Mondo::sfonda(const Colpito& k) {
    if (k.t > 1.7f || k.faccia > 3 || !m_.at(k.cx, k.cy).chiusa()) return false;
    const int quale = porta_di(m_.indice(k.cx, k.cy));
    if (quale < 0 || !apribile(porte[static_cast<std::size_t>(quale)], true)) return false;
    Porta& p = porte[static_cast<std::size_t>(quale)];
    p.stato = Porta::aperta, p.tempo = 0, p.sbloccata = true, m_.at(p.x, p.y).varco = 1.0f, ++g.sfondate;
    const Punto q{static_cast<float>(p.x) + 0.5f, static_cast<float>(p.y) + 0.5f, m_.at(p.x, p.y).f + 0.5f};
    suona(Suono::schianto, q), schegge(q, {std::cos(g.ang), std::sin(g.ang), 0.4f}, Materia::ferro, 1.4f), grana(q, Grana::polvere, 12, 0.02f, {std::cos(g.ang), std::sin(g.ang), 0.3f});
    for (Guardia& a : guardie)
        if (a.viva() && !capo(a.tipo) && lontano(a.p, q) < 1.3f && std::abs(a.p.z - g.p.z) < 0.5f) {
            causa_ = Causa::doppietta, colpisci(a, 12, g.p, Parte::corpo, 1);
            if (a.viva()) a.cammino.clear(), fase(a, Fase::dolore, 60);
        }
    return true;
}

// --- ciò che vola -----------------------------------------------------------------------------------------------------

void Mondo::scocca(const Scheda& s, const Punto& o, const Punto& d, float forza) {
    Volo v;
    v.tipo = s.modo == Scheda::razzo ? Volo::razzo : Volo::dardo;
    const float k = VELOCE[v.tipo];
    v.p = v.da = o, v.v = {d.x * k, d.y * k, d.z * k};
    v.danno = static_cast<int>(static_cast<float>(s.danno) * forza), v.sorte = s.sorte, v.testa = static_cast<int>(static_cast<float>(s.testa) * forza), v.sorpresa = g.arma().ha(Tratto::imboscata) ? 3 : 2;
    voli.push_back(v);
}

// Un dardo nel legno, nell'intonaco o nella terra resta piantato e si riprende; sulla pietra e sul ferro uno su tre si spezza
void Mondo::pianta(const Volo& v, const Colpito& k) {
    const float l = std::max(1e-4f, std::sqrt(v.v.x * v.v.x + v.v.y * v.v.y + v.v.z * v.v.z));
    const Punto d{v.v.x / l, v.v.y / l, v.v.z / l};
    const Cella& c = m_.at(k.cx, k.cy);
    const bool parete = k.faccia < 4, fuori = k.faccia == 6;
    const Materia che = fuori ? Materia::terra : materia(k.faccia == 4 ? c.pav : k.faccia == 5 ? c.sof : c.fascia(k.p.z, k.faccia));
    const bool morbida = brucia_bene(che) || che == Materia::intonaco || che == Materia::terra;
    if (!fuori) impatto(k, d, 0.5f, true);
    suona(morbida ? Suono::pianta : Suono::colpo_metallo, k.p, 0.6f), rumore(k.p, 5.0f);       // chi è vicino si volta: serve anche a questo
    if (c.colata && !c.soletta() && !parete) return;
    if (!morbida && caso_.fino(3) == 0) return schegge(k.p, {-d.x, -d.y, 0.5f}, Materia::legno, 0.8f);
    Cosa q = crea("dardo", {k.p.x - d.x * 0.05f, k.p.y - d.y * 0.05f, k.p.z}, std::atan2(d.y, d.x));
    if (parete && morbida && !c.chiusa() && k.p.z - g.p.z < 1.25f && k.p.z - g.p.z > -0.3f) { cose.push_back(std::move(q)); return; }
    const Punto via{k.p.x - d.x * 0.25f, k.p.y - d.y * 0.25f, k.p.z};
    const int x = static_cast<int>(via.x), y = static_cast<int>(via.y);
    if (!m_.dentro(x, y) || m_.at(x, y).muro) return;
    const float z = m_.appoggio(x, y, via.z, 0.05f);
    if (z < -999.0f || (m_.at(x, y).colata && !m_.at(x, y).soletta())) return;
    lascia(std::move(q), {via.x, via.y, z}, std::atan2(-d.y, -d.x), 0.12f);
}

void Mondo::illumina(Volo& v, const Punto& p) {
    v.fermo = true, v.resta = ACCESO, v.p = p, v.v = {};
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    if (m_.dentro(x, y) && !m_.at(x, y).muro) if (const float z = m_.appoggio(x, y, p.z, 0.05f); z > -999.0f && p.z - z < 0.45f) v.p.z = z + 0.05f, accendi(v.p, 5 * TIC, Causa::segnalatore, 0.36f);
    suona(Suono::abbaglio, p, 1.2f), rumore(p, 15.0f);
    grana(p, Grana::scintilla, 34, 0.07f, {0, 0, 0.6f}), grana(p, Grana::fumo, 6, 0.014f, {0, 0, 0.6f});
    abbaglia(p, 5.0f, ACCECA);
}

bool Mondo::arriva(Volo& v) {
    ++v.tempo;
    if (v.fermo) {
        if (tempo % 5 == 0) grana(v.p, Grana::scintilla, 2, 0.030f, {0, 0, 1.0f});
        if (tempo % 11 == 0 && grani.size() < TROPPI) grana(v.p, Grana::fumo, 1, 0.010f, {0, 0, 1.0f});
        return --v.resta <= 0;
    }
    if (v.tempo > 4 * TIC) return true;
    const bool dardo = v.tipo == Volo::dardo;
    v.v.z -= CADE[v.tipo];
    const float l = std::sqrt(v.v.x * v.v.x + v.v.y * v.v.y + v.v.z * v.v.z);
    const Punto d{v.v.x / l, v.v.y / l, v.v.z / l}, o = lungo(v.p, d, -DIETRO);
    const Colpito muro = m_.raggio(v.p, d, l);
    const float fine = (muro.preso ? muro.t : l) + DIETRO;
    if (!dardo) grana(v.p, Grana::scintilla, 3, 0.012f, {-d.x, -d.y, 0.2f}), grana(v.p, Grana::fumo, tempo % 2, 0.004f);
    for (const Bersaglio& b : bersagli(o, d, fine)) {
        const Punto q = lungo(o, d, b.t);
        if (b.arredo >= 0) {
            const auto i = static_cast<std::size_t>(b.arredo);
            const Materia che = cose[i].fatta->che;
            const Punto dove = cose[i].p;
            const bool passa = che == Materia::stoffa || che == Materia::foglia || che == Materia::vetro || che == Materia::coccio;
            urta(i, q, d, dardo ? v.danno / 2 : v.danno);
            if (!dardo && brucia_bene(che)) accendi(dove, 6 * TIC, Causa::segnalatore);
            if (passa) continue;
            if (dardo) {                                    // resta lì sotto
                suona(Suono::pianta, q, 0.6f), rumore(q, 5.0f);
                if (che == Materia::legno || caso_.fino(3)) lascia(crea("dardo", dove, std::atan2(d.y, d.x)), {v.p.x, v.p.y, dove.z}, std::atan2(-d.y, -d.x), 0.2f);
                return true;
            }
            return illumina(v, {q.x - d.x * 0.1f, q.y - d.y * 0.1f, q.z}), false;
        }
        if (b.barile >= 0) {
            suona(Suono::colpo_metallo, q), schegge(q, {-d.x, -d.y, 0.3f}, Materia::ferro, 0.8f);
            danneggia_barile(static_cast<std::size_t>(b.barile), dardo ? 1 : 2);
            return true;
        }
        Guardia& a = guardie[static_cast<std::size_t>(b.chi)];
        const bool testa = b.parte == Parte::testa, ignaro = !a.allertata && !a.dorme && !capo(a.tipo);
        causa_ = dardo ? Causa::balestra : Causa::segnalatore;
        ++g.a_segno, g.da_centro = 0, g.parte = b.parte;
        ora.lontano += (std::clamp((lontano(v.da, a.p) - 4.0f) / 8.0f, 0.0f, 1.0f) - ora.lontano) * 0.2f;
        const int danno = static_cast<int>(static_cast<float>(testa ? v.testa + caso_.fino(20) : v.danno + caso_.fino(v.sorte)) * (b.parte == Parte::braccio ? 0.7f : b.parte == Parte::gamba ? 0.75f : 1.0f));
        const bool zitto = dardo && ignaro && a.vita <= danno * v.sorpresa;             // chi non se l'aspetta cade senza un grido
        suona(Suono::colpo_carne, q, zitto ? 0.6f : 1.0f), sanguina(q, d, danno, testa, muro, b.t);
        if (dardo && caso_.fino(100) < 70) a.addosso.emplace_back("dardo");             // glielo si riprende quando cade
        if (zitto) ++g.silenziose, a.spinta.x += d.x * 0.05f, a.spinta.y += d.y * 0.05f;
        if (!dardo) infiamma(a, 2 * TIC, Causa::segnalatore), causa_ = Causa::segnalatore;
        if (a.viva()) colpisci(a, danno, v.da, b.parte, v.sorpresa, zitto);
        if (dardo) return true;
        return illumina(v, {q.x - d.x * 0.15f, q.y - d.y * 0.15f, q.z}), false;
    }
    if (muro.preso) {
        if (dardo) return pianta(v, muro), true;
        if (muro.faccia == 6) return true;                  // in cielo
        impatto(muro, d, 0.8f, true);
        const Cella& c = m_.at(muro.cx, muro.cy);
        const Punto q{muro.p.x - d.x * 0.08f, muro.p.y - d.y * 0.08f, muro.p.z - d.z * 0.08f};
        if (muro.faccia < 4 && brucia_bene(materia(c.fascia(muro.p.z, muro.faccia)))) accendi(q, 7 * TIC, Causa::segnalatore);
        return illumina(v, q), false;
    }
    v.p = lungo(v.p, d, l);
    return false;
}

void Mondo::muovi_voli() {
    for (std::size_t i = 0; i < voli.size(); ++i) {
        Volo v = voli[i];                                   // una copia: ciò che tocca può cambiare tutto il resto
        const bool finito = arriva(v);
        voli[i] = v;
        if (finito) voli.erase(voli.begin() + static_cast<std::ptrdiff_t>(i--));
    }
}

// --- il fuoco ---------------------------------------------------------------------------------------------------------

// Una lingua di fiamma: corta, larga, e dove finisce resta accesa
void Mondo::divampa(const Scheda& s, const Punto& o, const Punto& d, float forza) {
    const Colpito muro = m_.raggio(o, d, s.gittata);
    const float fine = muro.preso ? muro.t : s.gittata, piano = std::max(1e-4f, std::hypot(d.x, d.y));
    for (int k = 0; k < 4; ++k) {
        const float v = (0.105f + 0.02f * vista_.uno()) * (s.gittata / 4.4f);
        const auto vita = static_cast<std::int16_t>(std::clamp(static_cast<int>(fine / v * 0.8f), 6, 40));
        const float x = d.x * 0.45f - d.y * -0.02f, y = d.y * 0.45f + d.x * -0.02f;
        grani.push_back({{o.x + x, o.y + y, o.z - 0.09f + d.z * 0.45f}, {d.x * v + vista_.fra(-0.007f, 0.007f), d.y * v + vista_.fra(-0.007f, 0.007f), d.z * v + 0.0035f + vista_.fra(-0.006f, 0.008f)}, Grana::vampa, vita, vita, Materia::fuso, static_cast<std::uint8_t>(vista_.fino(256))});
    }
    bool contato = false;
    causa_ = Causa::lanciafiamme;
    for (Guardia& a : guardie) {
        if (!a.viva()) continue;
        const float ex = a.p.x - o.x, ey = a.p.y - o.y, k = (ex * d.x + ey * d.y) / (piano * piano), z = o.z + d.z * k - a.p.z;
        if (k < 0.05f || k > fine + 0.25f || std::abs(ex * d.y - ey * d.x) / piano > 0.24f + 0.09f * k || z < -0.25f || z > 1.25f || !m_.vede(o, {a.p.x, a.p.y, a.p.z + 0.5f})) continue;
        if (!contato) ++g.a_segno, contato = true;
        g.da_centro = 0, g.parte = Parte::corpo;
        infiamma(a, ARDE, Causa::lanciafiamme), causa_ = Causa::lanciafiamme;
        colpisci(a, static_cast<int>(static_cast<float>(s.danno + caso_.fino(s.sorte)) * forza), g.p, Parte::corpo, 1);
        if (!a.viva()) a.arso = true;
    }
    for (std::size_t i = 0, n = cose.size(); i < n; ++i) {
        const Cosa& c = cose[i];
        if (!c.presente) continue;
        const float ex = c.p.x - o.x, ey = c.p.y - o.y, k = (ex * d.x + ey * d.y) / (piano * piano);
        if (k < 0.05f || k > fine + 0.2f || std::abs(ex * d.y - ey * d.x) / piano > 0.22f + 0.08f * k || std::abs(o.z + d.z * k - 0.35f - c.p.z) > 0.8f) continue;
        if (c.tipo == Cosa::barile) { if (caso_.fino(100) < 22) danneggia_barile(i, 1); continue; }
        if (!c.fatta || c.tipo == Cosa::lavoro || !tiene(*c.fatta)) continue;
        const bool secco = brucia_bene(c.fatta->che);
        const Punto dove = c.p;
        cose[i].danno += secco ? 9 : 4;
        if (secco && caso_.fino(5) == 0) accendi(dove, 6 * TIC, Causa::lanciafiamme);
        if (cose[i].danno >= tiene(*cose[i].fatta)) rompi(i, d);
    }
    premi_vicino(o, d, fine, s.preme);
    if (muro.preso && muro.t < 1.1f && muro.faccia < 4) ferisci(2, muro.p, Colpa::fiamme);           // contro un muro torna indietro
    if (g.sparati % 3 != 0) return;
    const float t = muro.preso ? std::max(0.2f, muro.t - 0.25f) : fine * caso_.fra(0.55f, 0.98f);
    if (t > 0.9f) accendi(lungo(o, d, t), 3 * TIC + caso_.fino(TIC), Causa::lanciafiamme);
    if (muro.preso && muro.faccia < 4 && vista_.fino(3) == 0) segni.push_back({muro.cx, muro.cy, muro.faccia, m_.lungo(muro), muro.p.z, Segno::bruciatura, vista_.intero()});
}

// Le fiamme cadono fino a terra e si uniscono a quelle che ci sono; l'acqua e il cielo aperto le accorciano
void Mondo::accendi(const Punto& p, int vita, Causa di, float raggio) {
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    if (!m_.dentro(x, y)) return;
    const Cella& k = m_.at(x, y);
    if (k.muro || k.chiusa()) return;
    const float z = m_.appoggio(x, y, p.z + 0.1f, 0.2f);
    if (z < -999.0f || (k.colata && !k.soletta())) return;
    if (k.bagnato) vita /= 2;
    if (immerso({p.x, p.y, z}) > 0.02f) return;
    if (k.cielo) vita = vita * 3 / 5;
    const Punto q{p.x, p.y, z};
    for (Fuoco& f : fuochi) if (lontano(f.p, q) < 0.36f && std::abs(f.p.z - z) < 0.4f) { f.vita = std::max(f.vita, vita), f.durata = std::max(f.durata, f.vita), f.raggio = std::max(f.raggio, raggio); return; }
    if (fuochi.size() >= FIAMME) fuochi.erase(fuochi.begin());
    fuochi.push_back({q, raggio, vita, vita, di, static_cast<std::uint8_t>(vista_.fino(256))});
    suona(Suono::incendio, q, 0.7f);
    segni.push_back({x, y, 4, q.x, q.y, Segno::bruciatura, vista_.intero(), Materia::pietra, 0, raggio * 1.4f});
}

void Mondo::infiamma(Guardia& a, int quanto, Causa di) {
    if (!a.viva()) return;
    const bool nuovo = a.brucia == 0, saldo = capo(a.tipo) || a.tipo == Tipo::mutante;
    a.brucia = std::max(a.brucia, capo(a.tipo) ? quanto / 4 : quanto), a.acceso_da = di;
    if (!nuovo) return;
    if (di != Causa::altrui) ++g.accesi;
    suona(a.tipo == Tipo::cane ? Suono::guaito : Suono::grido, a.p, 1.2f);
    if (!saldo) a.cammino.clear(), a.cieco = a.fianco = a.in_riparo = false, a.assalto = a.varco = a.rotta = 0, fase(a, Fase::sposta);
}

// Chi è in fiamme corre dove capita e accende chi gli sta addosso. Chi comanda e i mutanti non ci fanno caso, ma si scottano
bool Mondo::arde(Guardia& a) {
    --a.brucia;
    if (tempo % 3 == 0 && grani.size() < TROPPI) {
        const Punto q{a.p.x + vista_.fra(-0.14f, 0.14f), a.p.y + vista_.fra(-0.14f, 0.14f), a.p.z + vista_.fra(0.1f, 0.7f)};
        grani.push_back({q, {0, 0, vista_.fra(0.004f, 0.010f)}, Grana::vampa, 22, 22, Materia::fuso, static_cast<std::uint8_t>(vista_.fino(256))});
        if (tempo % 9 == 0) grana(q, Grana::fumo, 1, 0.008f, {0, 0, 1.0f});
    }
    if (m_.at(static_cast<int>(a.p.x), static_cast<int>(a.p.y)).bagnato) a.brucia = std::max(0, a.brucia - 3);
    if (a.brucia % TACCA == 0) {
        causa_ = a.acceso_da;
        const Fase era = a.fase;
        const std::vector<int> via = a.cammino;
        colpisci(a, 4 + caso_.fino(3), a.ultimo, Parte::corpo, 1);
        if (!a.viva()) { a.arso = true; return true; }
        if (!capo(a.tipo) && a.tipo != Tipo::mutante && era == Fase::sposta) a.cammino = via, a.fase = era;
    }
    if (capo(a.tipo) || a.tipo == Tipo::mutante) return false;
    if (a.brucia == 0) { fase(a, Fase::sospetto, 20); return false; }
    if (a.fase != Fase::sposta) a.cammino.clear(), fase(a, Fase::sposta);
    if (a.cammino.empty()) {
        const auto d = distanze(nodo(a.p), a.tipo == Tipo::cane ? Passo::cane : Passo::guardie, 6);
        std::vector<int> v;
        for (std::size_t n = 0; n < d.size(); ++n) if (d[n] >= 2 && d[n] <= 6) v.push_back(static_cast<int>(n));
        if (!v.empty()) vai(a, v[static_cast<std::size_t>(caso_.fino(static_cast<int>(v.size())))]);
    }
    avanza(a, 0.046f);
    if (a.brucia % 20 == 0)
        for (Guardia& b : guardie) if (&b != &a && b.viva() && b.brucia == 0 && lontano(a.p, b.p) < 0.75f && caso_.fino(100) < 35) infiamma(b, 2 * TIC, a.acceso_da);
    return true;
}

// Un lampo negli occhi: chi guardava da quella parte non vede più niente per un po'
void Mondo::abbaglia(const Punto& p, float raggio, int quanto) {
    for (Guardia& a : guardie) {
        const float d = lontano(a.p, p);
        if (!a.viva() || a.dorme || a.brucia > 0 || d > raggio) continue;
        const float lato = std::abs(std::remainder(std::atan2(p.y - a.p.y, p.x - a.p.x) - a.ang, 2 * PI));
        if ((lato > 1.9f && d > 1.4f) || !m_.vede({a.p.x, a.p.y, a.p.z + 0.78f}, {p.x, p.y, p.z + 0.15f})) continue;
        if (a.abbagliato == 0) ++g.abbagliati;
        a.abbagliato = std::max(a.abbagliato, capo(a.tipo) ? quanto / 3 : quanto);
        if (capo(a.tipo)) continue;
        a.cammino.clear(), a.cieco = a.fianco = false, fase(a, Fase::dolore, 34 + caso_.fino(20));       // si copre gli occhi
        if (!a.allertata) a.ultimo = p, a.sospetto = std::max(a.sospetto, 60.0f);
    }
}

void Mondo::muovi_fuochi() {
    for (std::size_t i = 0; i < fuochi.size(); ++i) {
        const Fuoco f = fuochi[i];
        --fuochi[i].vita;
        if ((tempo + static_cast<int>(i)) % 7 == 0 && grani.size() < TROPPI) {
            const float a = vista_.fra(0, 2 * PI), r = f.raggio * 0.7f * std::sqrt(vista_.uno());
            grana({f.p.x + std::cos(a) * r, f.p.y + std::sin(a) * r, f.p.z + 0.15f}, vista_.fino(3) ? Grana::brace : Grana::fumo, 1, 0.016f, {0, 0, 0.8f});
        }
        if ((f.vita + static_cast<int>(i) * 5) % TACCA != 0) continue;
        if (lontano(g.p, f.p) < f.raggio + 0.10f && std::abs(g.p.z - f.p.z) < 0.45f) ferisci(3 + caso_.fino(3), f.p, Colpa::fiamme);
        for (Guardia& a : guardie) if (a.viva() && lontano(a.p, f.p) < f.raggio + 0.16f && std::abs(a.p.z - f.p.z) < 0.45f) infiamma(a, ARDE / 2, f.di);
        for (std::size_t k = 0, n = cose.size(); k < n; ++k) {
            const Cosa& c = cose[k];
            if (!c.presente || std::abs(c.p.z - f.p.z) > 0.5f) continue;
            const float d = lontano(c.p, f.p);
            if (c.tipo == Cosa::barile) { if (d < f.raggio + 0.15f && caso_.fino(100) < 30) danneggia_barile(k, 1); continue; }
            if (!c.fatta || !tiene(*c.fatta) || c.tipo == Cosa::lavoro || !brucia_bene(c.fatta->che) || c.fatta->basso > 0.6f || d > f.raggio + c.fatta->largo) continue;
            fuochi[i].vita = std::min(fuochi[i].vita + 9, 9 * TIC), fuochi[i].durata = std::max(fuochi[i].durata, fuochi[i].vita);          // il legno lo nutre
            cose[k].danno += 7;
            if (cose[k].danno < cose[k].fatta->regge) continue;
            const Punto dove = cose[k].p;
            const bool vino = cose[k].nome == "botte";
            rompi(k, {0, 0, 0.5f}), accendi(dove, vino ? 9 * TIC : 6 * TIC, f.di, vino ? 0.75f : 0.5f);
        }
    }
    std::erase_if(fuochi, [](const Fuoco& f) { return f.vita <= 0; });
}

}  // namespace officina
