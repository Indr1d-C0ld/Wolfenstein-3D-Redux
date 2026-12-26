// Chi comanda un distretto. Tre maniere diverse di stare in un'arena, ognuna con un gesto che avvisa e un momento in cui è scoperta:
// il Castellano spazza la sala con due rotanti e poi deve lasciarle raffreddare; il Primario tiene le distanze, lancia fiale e
// sveglia i suoi; il Fonditore cammina, tira granate a parabola e da vicino batte il martello, che si evita con un salto;
// il Palombaro apre le chiuse, nell'acqua è svelto e la elettrizza: ci si salva all'asciutto, o rimettendo in moto le pompe;
// il Capostazione sta oltre i binari, tira lanterne accese e fischia: il treno arriva per chi gioca, ma se lui insegue da vicino non guarda.
#include <algorithm>
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
float giro(float a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
float lontano(const Punto& a, const Punto& b) { return std::hypot(a.x - b.x, a.y - b.y); }
void volta(Guardia& a, float verso, float svelto) { a.ang = giro(a.ang + std::clamp(giro(verso - a.ang), -svelto, svelto)); }
constexpr float ANDATURA = 1.9f / TIC;
}  // namespace

int vita_di(Tipo t, int grado, bool nome) {
    const int v = tratti(t).vita;
    if (capo(t)) return v * (100 + 11 * grado) / 100;
    return nome ? v * (130 + 45 * grado) / 100 : v;
}

int Mondo::comandante() const {
    for (std::size_t i = 0; i < guardie.size(); ++i) if (capo(guardie[i].tipo) && guardie[i].viva()) return static_cast<int>(i);
    return -1;
}

void Mondo::gia_ferito(int cento) {
    if (const int k = comandante(); k >= 0) { Guardia& a = guardie[static_cast<std::size_t>(k)]; a.vita = std::max(1, a.massima * (100 - cento) / 100); }
}

// Quanto fa davvero un colpo a chi comanda
int Mondo::incassa(Guardia& a, int danno, const Punto& da, Parte parte) {
    const bool davanti = std::abs(giro(std::atan2(da.y - a.p.y, da.x - a.p.x) - a.ang)) < 1.6f;
    float k = parte == Parte::testa ? 0.75f : 1.0f;
    if (a.tipo == Tipo::castellano && a.stadio == 0 && davanti && parte != Parte::testa) {      // la corazza regge finché non si apre
        k = 0.55f;
        suona(Suono::colpo_metallo, a.p, 0.7f), grana({a.p.x, a.p.y, a.p.z + 0.7f}, Grana::scintilla, 6, 0.03f, {std::cos(a.ang), std::sin(a.ang), 0.3f});
    }
    if (a.tipo == Tipo::palombaro) {                        // l'elmo di rame devia; le bombole no
        if (davanti && parte == Parte::testa) k = 0.40f, suona(Suono::colpo_metallo, a.p, 0.9f), grana({a.p.x, a.p.y, a.p.z + 0.95f}, Grana::scintilla, 8, 0.03f, {std::cos(a.ang), std::sin(a.ang), 0.3f});
        if (!davanti) k = 1.45f, suona(Suono::sfiato, a.p, 0.7f), grana({a.p.x - 0.2f * std::cos(a.ang), a.p.y - 0.2f * std::sin(a.ang), a.p.z + 0.65f}, Grana::fumo, 6, 0.02f, {-std::cos(a.ang), -std::sin(a.ang), 0.4f});
        if (immerso(a.p) < 0.04f) k *= 1.2f;                // all'asciutto il peso dello scafandro è tutto suo
    }
    if (a.tipo == Tipo::capostazione && a.investito == 0) k *= 0.85f;       // il cappotto è imbottito; contro il treno non serve
    if (!davanti) k *= 1.25f;
    if (a.fase == Fase::ricarica) k *= 1.5f;                // il momento buono
    return std::max(1, static_cast<int>(static_cast<float>(danno) * k));
}

// Un colpo nemico: parte da o, verso ang e alzo; vale per chiunque spari
void Mondo::proiettile(const Punto& o, float ang, float alzo, int danno, const Guardia& di) {
    const float alto = g.basso ? 0.46f : 0.82f, n = std::sqrt(1.0f + alzo * alzo);
    const Punto dir{std::cos(ang) / n, std::sin(ang) / n, alzo / n};
    const Colpito muro = m_.raggio(o, dir, 50.0f);
    const float piano = 1.0f / n, ex = g.p.x - o.x, ey = g.p.y - o.y, t = (ex * dir.x + ey * dir.y) / (piano * piano);
    const float z = o.z + dir.z * t - g.p.z, fuori = std::abs(ex * dir.y - ey * dir.x) / piano;
    const bool arriva = t > 0 && (!muro.preso || muro.t > t), preso = arriva && fuori < 0.22f && z > 0 && z < alto;
    const float fine = preso ? t - 0.3f : muro.preso ? muro.t : 50.0f;
    traccianti.push_back({o, {o.x + dir.x * fine, o.y + dir.y * fine, o.z + dir.z * fine}, 4, true});
    const int quanto = danno + caso_.fino(7);
    const float resta = attraversa(o, dir, preso ? t : muro.preso ? muro.t : 50.0f, quanto);
    if (preso) ferisci(std::max(1, static_cast<int>(static_cast<float>(quanto) * resta)), di.p, colpa_di(di.tipo));
    else if (muro.preso) impatto(muro, dir), causa_ = Causa::altrui, logora(muro, quanto);
    if (!preso && arriva && fuori < 0.8f && z > -0.2f && z < 1.2f) suona(Suono::sfiora, g.p, 0.5f);
}

// Un passo in una direzione, senza girarsi: chi spara può venire avanti continuando a guardare
bool Mondo::spinge(Guardia& a, float dx, float dy) {
    const Punto q{a.p.x + dx, a.p.y + dy, a.p.z};
    if (!libero(q, 0.30f, 0.9f, 0.3f) || lontano(q, g.p) < 0.6f) return false;
    a.p.x = q.x, a.p.y = q.y;
    const float s = m_.appoggio(static_cast<int>(a.p.x), static_cast<int>(a.p.y), a.p.z, 0.35f), prima = a.passo;
    if (s > -999.0f) a.p.z += (s - a.p.z) * 0.3f;
    a.passo += std::hypot(dx, dy), a.cammina = true;
    if (std::floor(prima / 0.9f) != std::floor(a.passo / 0.9f)) suona(Suono::passo_nemico, a.p, 1.2f);
    return true;
}

void Mondo::insegue(Guardia& a, float velocita) {
    if (a.cammino.empty() || a.tempo % 24 == 0) vai(a, nodo(fuori(g.p)));
    avanza(a, velocita / tratti(a.tipo).svelto);
}

// Alla sua voce si svegliano i più vicini a chi gioca
void Mondo::sveglia(const Guardia& capo, int quanti) {
    bool qualcuno = false;
    for (; quanti > 0; --quanti) {
        Guardia* chi = nullptr;
        for (Guardia& b : guardie) if (b.dorme && b.viva() && (!chi || lontano(b.p, g.p) < lontano(chi->p, g.p))) chi = &b;
        if (!chi) break;
        chi->dorme = false, chi->allertata = true, chi->sospetto = 100, chi->ultimo = g.p, chi->da_vista = 0, qualcuno = true;
        fase(*chi, Fase::sospetto, 35 + 14 * quanti);
        grana({chi->p.x, chi->p.y, chi->p.z + 0.1f}, Grana::fumo, 8, 0.012f, {0, 0, 0.5f});
        suona(Suono::sveglia, chi->p);
    }
    if (qualcuno) suona(Suono::ordine, capo.p, 1.3f);
}

void Mondo::muovi_nubi() {
    for (Nube& n : nubi) {
        --n.vita;
        if (n.vita % 5 == 0 && grani.size() < 1500) {
            const float a = vista_.fra(0, 2 * PI), r = n.raggio * std::sqrt(vista_.uno()) * 0.85f;
            grani.push_back({{n.p.x + std::cos(a) * r, n.p.y + std::sin(a) * r, n.p.z + 0.04f}, {vista_.fra(-0.002f, 0.002f), vista_.fra(-0.002f, 0.002f), vista_.fra(0.0005f, 0.004f)}, Grana::veleno, 90, 90, Materia::pietra, static_cast<std::uint8_t>(vista_.fino(256))});
        }
        if (n.vita % 14 == 0 && std::abs(g.p.z - n.p.z) < 0.9f && lontano(g.p, n.p) < n.raggio) ferisci(3 + caso_.fino(3), n.p, Colpa::veleno);
    }
    std::erase_if(nubi, [](const Nube& n) { return n.vita <= 0; });
}

void Mondo::versa(const Punto& p) {
    suona(Suono::fiala, p, 1.2f);
    rumore(p, 9.0f);
    grana(p, Grana::veleno, 9, 0.03f, {0, 0, 0.4f}), schegge(p, {0, 0, 1}, Materia::vetro, 1.0f), urti.push_back({p, {0, 0, 1}, Materia::vetro, 1.2f, vista_.intero()});
    const float z = m_.appoggio(static_cast<int>(p.x), static_cast<int>(p.y), p.z + 0.2f, 0.3f);
    nubi.push_back({{p.x, p.y, z > -999.0f ? z : p.z}, 1.6f, 4 * TIC});
}

// Una lanterna: vetro e petrolio, che si allarga in tre lingue
void Mondo::infrange(const Punto& p) {
    suona(Suono::vetro, p, 1.2f), rumore(p, 9.0f);
    schegge(p, {0, 0, 1}, Materia::vetro, 1.0f), urti.push_back({p, {0, 0, 1}, Materia::vetro, 1.2f, vista_.intero()});
    grana(p, Grana::brace, 14, 0.03f, {0, 0, 0.5f});
    accendi(p, 5 * TIC, Causa::altrui, 0.5f);
    const float giro_ = caso_.fra(0, 2 * PI);
    for (int k = 0; k < 3; ++k) {
        const float v = giro_ + 2 * PI / 3 * static_cast<float>(k);
        const Punto q{p.x + 0.62f * std::cos(v), p.y + 0.62f * std::sin(v), p.z};
        if (m_.vede({p.x, p.y, p.z + 0.1f}, {q.x, q.y, q.z + 0.1f})) accendi(q, 4 * TIC, Causa::altrui, 0.42f);
    }
}

// Un lancio a parabola che arriva sul punto dato
void Mondo::parabola(const Guardia& a, const Punto& meta, float volo, Bomba b) {
    const float ang = std::atan2(meta.y - a.p.y, meta.x - a.p.x);
    b.p = {a.p.x + std::cos(ang) * 0.45f, a.p.y + std::sin(ang) * 0.45f, a.p.z + 1.0f};
    b.v = {(meta.x - b.p.x) / volo, (meta.y - b.p.y) / volo, (meta.z - b.p.z) / volo + 4.5f / (TIC * TIC) * volo};
    b.nemica = true, b.ang = ang;
    bombe.push_back(b);
    suona(b.fiala ? Suono::lancio : Suono::sparo_fucile, a.p, b.fiala ? 1.0f : 0.8f);
}

void Mondo::capo_agisce(Guardia& a, bool vede, float d) {
    const float verso = std::atan2(g.p.y - a.p.y, g.p.x - a.p.x);
    a.pressione = 0, a.braccio = 0, a.gamba = a.cieco = a.fianco = false, a.fuga = 0;
    if (a.calma > 0) --a.calma;
    if (!a.allertata) {                                     // resta al suo posto: si gira verso i rumori e aspetta
        if (a.fase == Fase::ronda) return;
        volta(a, std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x), 0.05f);
        if (a.tempo > 2 * TIC) fase(a, Fase::ronda);
        return;
    }
    if (esito != Esito::in_corso) return;
    a.ultimo = g.p;                                         // nella sua sala non gli si sfugge
    if (const int s = a.vita * 3 <= a.massima ? 2 : a.vita * 3 <= a.massima * 2 ? 1 : 0; s > a.stadio) {
        a.stadio = s;
        suona(Suono::grido, a.p, 1.4f);
        if (a.tipo == Tipo::castellano && s == 1) notizia = "La corazza si apre.", suona(Suono::schianto, a.p, 0.8f), grana({a.p.x, a.p.y, a.p.z + 0.7f}, Grana::scintilla, 40, 0.06f, {0, 0, 0.4f});
        if (a.tipo == Tipo::primario) sveglia(a, s + 1);
        if (a.tipo == Tipo::palombaro && m_.allagabile()) pompe = false, notizia = "Il Palombaro apre le chiuse: l'acqua sale.", suona(Suono::gorgoglio, a.p, 1.5f);
        if (a.tipo == Tipo::capostazione && !linee.empty() && !via_libera) via_libera = true, notizia = "Il Capostazione ridà via libera.", suona(Suono::scatto, a.p, 1.5f);
    }
    const int st = a.stadio;
    auto scoperto = [&](int quanto) { fase(a, Fase::ricarica, quanto); };
    if (a.fase == Fase::dolore || (a.fase == Fase::sospetto && a.attesa > 0)) {
        if (a.fase == Fase::sospetto) volta(a, verso, 0.07f);
        if (a.tempo >= a.attesa) {
            if (a.tipo == Tipo::primario && a.fase == Fase::sospetto) sveglia(a, 1);
            fase(a, Fase::sposta);
        }
        return;
    }
    switch (a.tipo) {
        case Tipo::castellano:
            if (a.fase == Fase::mira) {                     // le canne prendono velocità: è l'avviso
                volta(a, verso, 0.06f);
                if (a.tempo >= a.attesa) a.raffica = 20 + 4 * st, fase(a, Fase::spara);
            } else if (a.fase == Fase::spara) {
                volta(a, verso, 0.0085f + 0.0025f * static_cast<float>(st));             // gira piano: chi corre di lato resta fuori dalla scia
                const int k = a.tempo;
                if (st > 0 && d > 5.0f) spinge(a, std::cos(a.ang) * ANDATURA * 0.45f, std::sin(a.ang) * ANDATURA * 0.45f);
                if (k % 6 == 0) {
                    const float lato = a.raffica % 2 ? 0.33f : -0.33f, cs = std::cos(a.ang), sn = std::sin(a.ang);
                    const Punto o{a.p.x + cs * 0.45f - sn * lato, a.p.y + sn * 0.45f + cs * lato, a.p.z + 0.62f};
                    const float cono = 0.095f * std::sqrt(caso_.uno()), q = caso_.fra(0, 2 * PI);
                    a.da_sparo = 0, --a.raffica;
                    suona(Suono::sparo_rotante, a.p, 0.9f);
                    // verso il punto in cui le due canne si incrociano davanti a lui, all'altezza di chi ha di fronte
                    const float dd = std::max(1.0f, d);
                    proiettile(o, std::atan2(a.p.y + sn * dd - o.y, a.p.x + cs * dd - o.x) + cono * std::cos(q), (g.p.z + (g.basso ? 0.28f : 0.5f) - o.z) / dd + cono * 0.6f * std::sin(q), tratti(a.tipo).danno, a);
                    if (a.raffica % 9 == 0) rumore(a.p, 27.0f);
                }
                if (a.raffica <= 0) scoperto(120 - 16 * st);
            } else if (a.fase == Fase::ricarica) {          // le canne fumano e lui non può farci nulla
                volta(a, verso, 0.02f);
                if (a.tempo % 6 == 0) for (float lato : {0.33f, -0.33f}) grana({a.p.x + std::cos(a.ang) * 0.7f - std::sin(a.ang) * lato, a.p.y + std::sin(a.ang) * 0.7f + std::cos(a.ang) * lato, a.p.z + 0.65f}, Grana::fumo, 1, 0.008f, {0, 0, 0.8f});
                if (a.tempo >= a.attesa) fase(a, Fase::sposta);
            } else {
                insegue(a, ANDATURA * (1.0f + 0.18f * static_cast<float>(st)));
                if (vede && d < 12.0f && a.tempo > 28) fase(a, Fase::mira, 50 - 8 * st), suona(Suono::giri, a.p, 1.3f);
            }
            break;
        case Tipo::primario:
            if (a.fase == Fase::mira) {
                volta(a, verso, 0.09f);
                if (a.tempo >= a.attesa) a.raffica = 1 + st, fase(a, Fase::lancia);
            } else if (a.fase == Fase::lancia) {
                volta(a, verso, 0.09f);
                if (a.tempo % 17 == 9 && a.raffica > 0) {
                    --a.raffica, a.da_sparo = 0;
                    // la seconda e la terza chiudono la strada a chi scappa di lato
                    const float volo = (0.50f + 0.055f * d) * TIC, piu = a.raffica == st ? 0.0f : a.raffica % 2 ? 0.9f : -0.9f;
                    Bomba b;
                    b.fiala = true, b.miccia = 4 * TIC;
                    parabola(a, {g.p.x + g.vx * volo * 0.5f - std::sin(verso) * piu * 1.6f, g.p.y + g.vy * volo * 0.5f + std::cos(verso) * piu * 1.6f, g.p.z}, volo, b);
                }
                if (a.raffica <= 0 && a.tempo % 17 == 16) scoperto(78 - 12 * st);
            } else if (a.fase == Fase::spara) {             // chi gli va sotto assaggia il bisturi
                volta(a, verso, 0.10f);
                if (a.tempo == 13 && d < 1.45f && vede) ferisci(tratti(a.tipo).danno + caso_.fino(8), a.p, colpa_di(a.tipo)), suona(Suono::lama, a.p);
                if (a.tempo >= 34) scoperto(40);
            } else if (a.fase == Fase::ricarica) {
                volta(a, verso, 0.05f);
                if (a.tempo >= a.attesa) a.cammino.clear(), fase(a, Fase::sposta);
            } else {
                if (vede && d < 1.3f && a.calma == 0) { a.calma = 2 * TIC, suona(Suono::coltello, a.p), fase(a, Fase::spara); break; }
                if (a.cammino.empty() || a.tempo % 40 == 0) {              // un posto che si veda, a sei o sette passi da chi gioca
                    const auto q = distanze(nodo(a.p), Passo::guardie, 9);
                    float meglio = -1e9f;
                    int scelto = -1;
                    for (std::size_t n = 0; n < q.size(); ++n) {
                        if (q[n] < 1) continue;
                        const Punto c = centro(static_cast<int>(n));
                        const float l = lontano(c, g.p);
                        const float v = -std::abs(std::min(l, 9.0f) - 6.5f) - 0.12f * static_cast<float>(q[n]) + (m_.vede({c.x, c.y, c.z + 0.8f}, g.occhio()) ? 1.5f : 0.0f) + caso_.fra(0, 1.2f);
                        if (v > meglio) meglio = v, scelto = static_cast<int>(n);
                    }
                    if (scelto >= 0) vai(a, scelto);
                }
                avanza(a, ANDATURA * (1.25f + 0.2f * static_cast<float>(st)) / tratti(a.tipo).svelto);
                if (!vede && a.da_vista > 3 * TIC) insegue(a, ANDATURA);
                if (vede && d > 2.6f && a.tempo > 50 - 10 * st) fase(a, Fase::mira, 26);
            }
            break;
        case Tipo::palombaro: {
            const bool bagnato = immerso(a.p) > 0.04f;
            if (a.fase == Fase::mira) {                     // prende la mira, poi per un istante non la cambia più: è il momento di spostarsi
                if (a.tempo < a.attesa - 9) volta(a, verso, 0.06f);
                if (a.tempo >= a.attesa) {
                    a.da_sparo = 0, --a.raffica;
                    const float cs = std::cos(a.ang), sn = std::sin(a.ang), dd = std::max(1.0f, d);
                    const Punto o{a.p.x + cs * 0.4f + sn * 0.1f, a.p.y + sn * 0.4f - cs * 0.1f, a.p.z + 0.66f};
                    suona(Suono::corda, a.p, 1.3f), suona(Suono::sfiato, a.p, 0.6f), rumore(a.p, 20.0f);
                    proiettile(o, a.ang, (g.p.z + (g.basso ? 0.28f : 0.45f) - o.z) / dd, tratti(a.tipo).danno, a);
                    fase(a, Fase::spara);
                }
            } else if (a.fase == Fase::spara) {
                if (a.tempo >= 22) { if (a.raffica > 0 && vede) fase(a, Fase::mira, 26); else scoperto(58 - 8 * st); }
            } else if (a.fase == Fase::lancia) {            // alza la fiocina che scintilla e la pianta a terra
                volta(a, verso, 0.03f);
                if (a.tempo % 8 == 1 && a.tempo < 52) grana({a.p.x + std::cos(a.ang) * 0.4f, a.p.y + std::sin(a.ang) * 0.4f, a.p.z + 0.6f}, Grana::scintilla, 5, 0.03f, {0, 0, 0.5f});
                if (a.tempo == 26) suona(Suono::sfrigola, a.p, 1.4f);
                if (a.tempo == 54) {
                    const Punto q{a.p.x + std::cos(a.ang) * 0.5f, a.p.y + std::sin(a.ang) * 0.5f, a.p.z};
                    if (bagnato) folgora(q, 6.5f, 60, 26 + 3 * st, Colpa::palombaro);
                    else suona(Suono::scossa, q, 0.9f), grana({q.x, q.y, q.z + 0.05f}, Grana::scintilla, 30, 0.05f, {0, 0, 0.5f});
                    if (!bagnato && g.a_terra && lontano(g.p, q) < 1.7f && std::abs(g.p.z - a.p.z) < 0.5f) ferisci(tratti(a.tipo).danno, a.p, colpa_di(a.tipo));
                }
                if (a.tempo >= 72) scoperto(90 - 12 * st);
            } else if (a.fase == Fase::ricarica) {          // riprende fiato, con una mano sull'elmo
                volta(a, verso, 0.018f);
                if (a.tempo % 12 == 0) grana({a.p.x, a.p.y, a.p.z + 1.05f}, Grana::fumo, 1, 0.008f, {0, 0, 0.8f});
                if (a.tempo >= a.attesa) fase(a, Fase::sposta);
            } else {
                insegue(a, ANDATURA * (bagnato ? 1.35f + 0.18f * static_cast<float>(st) : 0.72f));
                if (a.calma == 0 && a.tempo > 12 && (d < 2.2f || (bagnato && immerso(g.p) > 0.04f && d < 5.5f))) a.calma = (5 - st) * TIC, fase(a, Fase::lancia);
                else if (vede && d > 1.8f && d < 14.0f && a.tempo > 44 - 8 * st) a.raffica = 1 + st, fase(a, Fase::mira, 38 - 4 * st);
            }
            break;
        }
        case Tipo::capostazione:
            if (a.fase == Fase::mira) {
                if (a.tempo < a.attesa - 8) volta(a, verso, 0.07f);
                if (a.tempo >= a.attesa) {
                    a.da_sparo = 0, --a.raffica;
                    const float cs = std::cos(a.ang), sn = std::sin(a.ang), dd = std::max(1.0f, d), cono = 0.06f * std::sqrt(caso_.uno()), q = caso_.fra(0, 2 * PI);
                    const Punto o{a.p.x + cs * 0.4f + sn * 0.1f, a.p.y + sn * 0.4f - cs * 0.1f, a.p.z + 0.72f};
                    suona(Suono::sparo_pistola, a.p, 1.1f);
                    proiettile(o, a.ang + cono * std::cos(q), (g.p.z + (g.basso ? 0.28f : 0.5f) - o.z) / dd + cono * 0.5f * std::sin(q), tratti(a.tipo).danno, a);
                    if (a.raffica % 2 == 0) rumore(a.p, 25.0f);
                    fase(a, Fase::spara);
                }
            } else if (a.fase == Fase::spara) {
                if (a.tempo >= 14) { if (a.raffica > 0 && vede) fase(a, Fase::mira, 17); else scoperto(60 - 8 * st); }
            } else if (a.fase == Fase::lancia) {            // la lanterna che ha in mano, poi una di riserva
                volta(a, verso, 0.08f);
                if (a.tempo == 24 || (st == 2 && a.tempo == 44)) {
                    const float volo = (0.50f + 0.055f * d) * TIC, piu = a.tempo == 24 ? 0.0f : 1.3f;
                    a.da_sparo = 0;
                    Bomba b;
                    b.fiala = b.lanterna = true, b.miccia = 4 * TIC;
                    parabola(a, {g.p.x + g.vx * volo * 0.5f - std::sin(verso) * piu, g.p.y + g.vy * volo * 0.5f + std::cos(verso) * piu, g.p.z}, volo, b);
                }
                if (a.tempo >= (st == 2 ? 62 : 42)) scoperto(72 - 10 * st);
            } else if (a.fase == Fase::agguato) {           // il fischietto alle labbra e la paletta alzata
                volta(a, verso, 0.05f);
                if (a.tempo == 14) {
                    suona(Suono::fischietto, a.p, 1.6f);
                    notizia = fischia(a.p) ? "Il Capostazione fischia: arriva il treno!" : "Il Capostazione fischia, ma la linea è bloccata.";
                }
                if (a.tempo >= 48) fase(a, Fase::sposta);
            } else if (a.fase == Fase::ricarica) {
                volta(a, verso, 0.02f);
                if (a.tempo >= a.attesa) a.cammino.clear(), fase(a, Fase::sposta);
            } else {
                if (d > 3.2f || !vede) insegue(a, ANDATURA * (1.05f + 0.16f * static_cast<float>(st)));
                else volta(a, verso, 0.08f);
                const bool pronto = std::any_of(linee.begin(), linee.end(), [&](const Linea& l) { return l.stato == Linea::attesa && lontano(a.p, l.punto(std::clamp(l.su(a.p), l.da, l.a))) < 14.0f; });
                if (a.calma == 0 && a.tempo > 16 && pronto) a.calma = (11 - 2 * st) * TIC, fase(a, Fase::agguato);
                else if (vede && d > 2.8f && d < 11.0f && a.tempo > 40 - 8 * st && caso_.fino(100) < 38) fase(a, Fase::lancia);
                else if (vede && d < 15.0f && a.tempo > 40 - 8 * st) a.raffica = 2 + st, fase(a, Fase::mira, 36 - 4 * st);
            }
            break;
        default:
            if (a.fase == Fase::mira) {
                volta(a, verso, 0.05f);
                if (a.tempo >= a.attesa) a.raffica = 2 + st, fase(a, Fase::spara);
            } else if (a.fase == Fase::spara) {
                volta(a, verso, 0.05f);
                if (a.tempo % 21 == 1 && a.raffica > 0) {
                    --a.raffica, a.da_sparo = 0;
                    const float volo = (0.55f + 0.06f * d) * TIC, r = 0.8f * std::sqrt(caso_.uno()), q = caso_.fra(0, 2 * PI);
                    Bomba b;
                    b.miccia = static_cast<int>(volo) + 34, b.danno = 90, b.suo = 46, b.raggio = 2.3f;
                    parabola(a, {g.p.x + g.vx * volo * 0.55f + r * std::cos(q), g.p.y + g.vy * volo * 0.55f + r * std::sin(q), g.p.z}, volo, b);
                    rumore(a.p, 27.0f);
                }
                if (a.raffica <= 0 && a.tempo % 21 == 20) scoperto(100 - 16 * st);
            } else if (a.fase == Fase::lancia) {            // alza il martello: due terzi di secondo per saltare o andarsene
                volta(a, verso, 0.03f);
                if (a.tempo == 44) {
                    const Punto q{a.p.x + std::cos(a.ang) * 0.6f, a.p.y + std::sin(a.ang) * 0.6f, a.p.z + 0.05f};
                    suona(Suono::schianto, q, 1.5f), rumore(q, 20.0f);
                    for (int k = 0; k < 24; ++k) { const float v = 2 * PI * static_cast<float>(k) / 24.0f; grana({q.x + std::cos(v) * 0.4f, q.y + std::sin(v) * 0.4f, q.z}, Grana::polvere, 2, 0.05f, {std::cos(v), std::sin(v), 0.1f}); }
                    segni.push_back({static_cast<int>(q.x), static_cast<int>(q.y), 4, q.x, q.y, 2, vista_.intero()});
                    if (g.a_terra && lontano(g.p, q) < 2.7f && std::abs(g.p.z - a.p.z) < 0.5f) {
                        ferisci(tratti(a.tipo).danno + caso_.fino(9), a.p, colpa_di(a.tipo));
                        const float l = std::max(0.2f, lontano(g.p, a.p)), forte = 0.13f;
                        g.vx += (g.p.x - a.p.x) / l * forte, g.vy += (g.p.y - a.p.y) / l * forte;
                    }
                    for (std::size_t k = 0; k < cose.size(); ++k) if (cose[k].tipo == Cosa::barile && cose[k].presente && lontano(cose[k].p, q) < 2.0f) danneggia_barile(k, 2);
                }
                if (a.tempo >= 62) scoperto(46);
            } else if (a.fase == Fase::ricarica) {
                volta(a, verso, 0.03f);
                if (a.tempo >= a.attesa) fase(a, Fase::sposta);
            } else {
                insegue(a, ANDATURA * (0.95f + 0.22f * static_cast<float>(st)));
                if (d < 2.3f && a.calma == 0) a.calma = 3 * TIC, suona(Suono::ordine, a.p), fase(a, Fase::lancia);
                else if (d > 3.0f && d < 13.0f && a.tempo > 40 - 8 * st && a.da_vista < 5 * TIC) fase(a, Fase::mira, 32 - 5 * st);
            }
            break;
    }
}

}  // namespace officina
