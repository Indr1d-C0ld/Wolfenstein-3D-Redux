// Lo scontro ravvicinato e la squadra: coltello, granate, caduti da spostare, fuoco di copertura, ordini dell'ufficiale, cani.
// La furtività riprende la nota 038, le granate e i fianchi la 022.
#include <algorithm>
#include <cmath>

#include "nucleo/angoli.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr float PASSO = 1.5f / TIC, CORSA = 3.1f / TIC, GRAVITA = 9.0f / (TIC * TIC);
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
}  // namespace

// --- mani -------------------------------------------------------------------------------------------------------------

// Chi non sospetta, visto da dietro e a un passo: si può eliminare senza un suono
void Mondo::cerca_preda() {
    preda_ = -1;
    float meglio = 1.25f;
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        const Guardia& a = guardie[i];
        if (!a.viva() || a.allertata || a.sospetto >= 60 || a.tipo == Tipo::cane || capo(a.tipo)) continue;
        const float d = lontano(a.p, g.p);
        if (d >= meglio || std::abs(a.p.z - g.p.z) > 0.4f) continue;
        if (std::abs(giro(std::atan2(a.p.y - g.p.y, a.p.x - g.p.x) - g.ang)) > 0.75f) continue;            // davanti a chi gioca
        if (a.turno.fa != Faccenda::dorme && a.turno.alza == 0 && std::abs(giro(std::atan2(g.p.y - a.p.y, g.p.x - a.p.x) - a.ang)) < 1.75f) continue;            // e alle spalle di chi è di guardia; chi dorme non ha spalle
        if (m_.vede(g.occhio(), {a.p.x, a.p.y, a.p.z + 0.6f})) meglio = d, preda_ = static_cast<int>(i);
    }
}

bool Mondo::a_mani(const Comandi& c) {
    if (g.lama > 0) {
        // una mano svelta guadagna un tic ogni tanto
        const int v = g.doti[Vantaggio::lama];
        for (int passi = 1 + ((LAMA - g.lama + 1) * v / 100 > (LAMA - g.lama) * v / 100); passi > 0 && g.lama > 0; --passi) if (--g.lama == AFFONDO) affonda();
        return true;
    }
    if (g.lancio > 0) {
        if (--g.lancio == STACCO) {
            // parte dalla mano, un poco sopra il mirino; la corsa si somma al braccio
            const float cs = std::cos(g.ang), sn = std::sin(g.ang), v = 7.4f / TIC;
            const Punto o{g.p.x + cs * 0.22f, g.p.y + sn * 0.22f, g.p.z + g.occhi - 0.04f};
            lancia(o, {cs * v * std::cos(g.alzo) + g.vx * 0.6f, sn * v * std::cos(g.alzo) + g.vy * 0.6f, v * std::sin(g.alzo) + 1.9f / TIC}, false);
            if (Bomba& b = bombe.back(); true) b.danno = g.doti.piu(Vantaggio::scoppio, b.danno), b.raggio *= 1.0f + 0.005f * static_cast<float>(g.doti[Vantaggio::scoppio]);
            if (++lanciate_; g.doti[Vantaggio::parsimonia] && lanciate_ % 3 == 0) notizia = "Parsimonia: la granata resta in tasca.";
            else --g.granate;
            ora.granate = std::min(1.0f, ora.granate + 0.35f);
        }
        return true;
    }
    if (g.cambio > 0) return false;
    if (c.coltello && !coltello_prima_) {
        g.lama = LAMA, g.ricarica = 0, g.giri = 0;
        suona(Suono::coltello, g.p, 0.6f);
        return true;
    }
    if (c.granata && !granata_prima_) {
        if (g.granate <= 0) { suona(Suono::vuoto, g.p, 0.6f), notizia = "Nessuna granata."; return false; }
        g.lancio = LANCIO, g.ricarica = 0, g.giri = 0;
        suona(Suono::lancio, g.p, 0.7f);
        return true;
    }
    return false;
}

void Mondo::affonda() {
    cerca_preda();
    int chi = preda_;
    const bool muto = chi >= 0;
    if (!muto) {
        float meglio = 1.1f;
        for (std::size_t i = 0; i < guardie.size(); ++i) {
            const Guardia& a = guardie[i];
            const float d = lontano(a.p, g.p);
            if (!a.viva() || d >= meglio || std::abs(a.p.z - g.p.z) > 0.6f || std::abs(giro(std::atan2(a.p.y - g.p.y, a.p.x - g.p.x) - g.ang)) > 0.7f) continue;
            if (m_.vede(g.occhio(), {a.p.x, a.p.y, a.p.z + 0.4f})) meglio = d, chi = static_cast<int>(i);
        }
    }
    rumore(g.p, 2.0f), causa_ = Causa::lama;
    if (chi < 0) {                                          // contro un muro la lama suona
        const float n = std::sqrt(1.0f + g.alzo * g.alzo);
        if (const Colpito k = m_.raggio(g.occhio(), {std::cos(g.ang) / n, std::sin(g.ang) / n, g.alzo / n}, 0.9f); k.preso) {
            const Punto d{std::cos(g.ang) / n, std::sin(g.ang) / n, g.alzo / n};
            for (std::size_t i = 0; i < cose.size(); ++i)   // ma prima trova ciò che sta in mezzo
                if (float t = 0; incontra(cose[i], g.occhio(), d, k.t, t)) return urta(i, {g.p.x + d.x * t, g.p.y + d.y * t, g.occhio().z + d.z * t}, d, 34), rumore(k.p, 5.0f);
            const Punto q{k.p.x - d.x * 0.03f, k.p.y - d.y * 0.03f, k.p.z};
            schegge(q, {-d.x, -d.y, 0.3f}, Materia::ferro, 0.4f);
            if (k.faccia < 4) segni.push_back({k.cx, k.cy, k.faccia, m_.lungo(k), k.p.z, Segno::graffio, vista_.intero(), Materia::ferro, -0.7f, 1});
            suona(Suono::colpo_metallo, k.p, 0.4f), rumore(k.p, 5.0f), logora(k, 40);
        } else {
            const Punto d{std::cos(g.ang) / n, std::sin(g.ang) / n, g.alzo / n};
            for (std::size_t i = 0; i < cose.size(); ++i)
                if (float t = 0; incontra(cose[i], g.occhio(), d, 0.9f, t)) return urta(i, {g.p.x + d.x * t, g.p.y + d.y * t, g.occhio().z + d.z * t}, d, 34), rumore(g.p, 5.0f);
        }
        return;
    }
    Guardia& a = guardie[static_cast<std::size_t>(chi)];
    const Punto q{a.p.x, a.p.y, a.p.z + (a.tipo == Tipo::cane ? 0.3f : 0.62f)};
    suona(Suono::lama, q);
    grana(q, Grana::sangue, muto ? 14 : 8, 0.016f, {std::cos(g.ang), std::sin(g.ang), 0.3f});
    g.da_centro = 0, g.parte = Parte::corpo, causa_ = Causa::lama;
    if (muto) ++g.silenziose, colpisci(a, 999, g.p, Parte::corpo, 1, true);
    else colpisci(a, 34 + caso_.fino(14), g.p, Parte::corpo);
}

// --- caduti -----------------------------------------------------------------------------------------------------------

int Mondo::corpo() const {
    int chi = -1;
    float meglio = 1.1f;
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        const Guardia& a = guardie[i];
        if (a.viva() || a.tempo < 40 || std::abs(a.p.z - g.p.z) > 0.4f) continue;
        const float d = lontano(a.p, g.p);
        if (d < meglio && (d < 0.5f || std::abs(giro(std::atan2(a.p.y - g.p.y, a.p.x - g.p.x) - g.ang)) < 0.9f)) meglio = d, chi = static_cast<int>(i);
    }
    return chi;
}

void Mondo::corpi(const Comandi& c) {
    if (g.tiene >= 0 || (g.trascina < 0 && corpo() < 0 && cosa_davanti(true) >= 0)) return;       // le mani sono, o stanno per essere, su un arredo
    if (c.trascina && !trascina_prima_ && g.lama == 0 && g.lancio == 0) {
        g.trascina = g.trascina >= 0 ? -1 : corpo();
        if (g.trascina >= 0) g.ricarica = 0, g.giri = 0, guardie[static_cast<std::size_t>(g.trascina)].turno.fa = Faccenda::nessuna;       // tirato giù dalla branda
        suona(g.trascina >= 0 ? Suono::trascina : Suono::scatto, g.p, 0.5f);
    }
    if (g.trascina < 0) return;
    Guardia& a = guardie[static_cast<std::size_t>(g.trascina)];
    // segue a un passo, come tirato per le braccia; se dietro non c'è posto si accosta a chi lo tira
    const float dx = a.p.x - g.p.x, dy = a.p.y - g.p.y, d = std::sqrt(dx * dx + dy * dy);
    constexpr float BRACCIO = 0.62f;
    if (d <= BRACCIO) return;
    for (float r = BRACCIO; r >= 0; r -= 0.2f) {
        const Punto q{g.p.x + dx / d * r, g.p.y + dy / d * r, g.p.z};
        if (r > 0.1f && !libero(q, 0.12f, 0.3f, 0.35f)) continue;
        const float z = m_.appoggio(static_cast<int>(q.x), static_cast<int>(q.y), g.p.z, 0.35f);
        if (z < -999.0f) continue;
        if (std::floor(g.passo / 0.8f) != std::floor((g.passo - lontano(a.p, q)) / 0.8f)) suona(Suono::trascina, q, 0.35f), rumore(q, 3.0f);
        a.p = {q.x, q.y, z};
        break;
    }
}

// Un compagno a terra si nota: di lontano alla luce, solo da vicino al buio
void Mondo::scorge(Guardia& a, std::size_t i) {
    const Punto occhi{a.p.x, a.p.y, a.p.z + 0.78f};
    for (std::size_t k = 0; k < guardie.size(); ++k) {
        Guardia& b = guardie[k];
        if (b.viva() || b.trovato || k == i || b.tempo < 30 || immerso(b.p) > 0.15f) continue;       // l'acqua nasconde i caduti
        const float d = lontano(a.p, b.p);
        if (a_letto(b) && d > 1.2f) continue;               // chi passa crede che dorma
        if (d > 2.2f + 8.0f * b.luce || std::abs(giro(std::atan2(b.p.y - a.p.y, b.p.x - a.p.x) - a.ang)) > 1.15f || !m_.vede(occhi, {b.p.x, b.p.y, b.p.z + 0.15f})) continue;
        b.trovato = true, ora.silenzioso = std::min(1.0f, ora.silenzioso + 0.35f);
        suona(Suono::grido, a.p);
        for (Guardia& q : guardie) {                        // accorrono lui e la sua squadra
            if (!q.viva() || q.allertata || (&q != &a && (q.squadra != a.squadra || a.squadra < 0))) continue;
            q.ultimo = b.p, q.sospetto = std::max(q.sospetto, &q == &a ? 85.0f : 60.0f), q.cammino.clear();
            fase(q, Fase::sospetto, 35 + caso_.fino(20));
        }
        return;
    }
}

// --- fuoco di copertura -----------------------------------------------------------------------------------------------

void Mondo::premi_vicino(const Punto& o, const Punto& d, float fine, float quanto) {
    const Punto arrivo{o.x + d.x * fine, o.y + d.y * fine, o.z + d.z * fine};
    for (Guardia& a : guardie) {
        const float saldo = tratti(a.tipo).saldo;
        if (!a.viva() || !a.allertata || saldo <= 0) continue;
        const Punto petto{a.p.x, a.p.y, a.p.z + 0.55f};
        const float t = std::clamp((petto.x - o.x) * d.x + (petto.y - o.y) * d.y + (petto.z - o.z) * d.z, 0.0f, fine);
        const Punto q{o.x + d.x * t, o.y + d.y * t, o.z + d.z * t};
        auto spazio = [&](const Punto& k) { return std::sqrt((k.x - petto.x) * (k.x - petto.x) + (k.y - petto.y) * (k.y - petto.y) + (k.z - petto.z) * (k.z - petto.z)); };
        const float vicino = t > 0.6f ? std::min(spazio(q), spazio(arrivo) * 0.8f) : spazio(arrivo) * 0.8f;
        if (vicino < 1.0f) a.pressione = std::min(100.0f, a.pressione + quanto * saldo * (1.0f - 0.5f * vicino));
    }
}

void Mondo::disarma(Guardia& a) {
    a.braccio = 2, a.colpi = 0, ++g.disarmati, merita(Merito::disarmato, 8);
    if (!a.arma.c_e()) return;
    Cosa c = crea("arredo", a.p, fortuna_.fra(0, 2 * PI));
    c.tipo = Cosa::arma, c.pezzo = a.arma, c.nome = immagine(a.arma.modello), c.raggio = 0;
    a.arma = {};
    lascia(c, a.p, fortuna_.fra(0, 2 * PI), 0.55f);
    suona(Suono::impugna, a.p);
}

// --- granate ----------------------------------------------------------------------------------------------------------

void Mondo::lancia(const Punto& p, const Punto& v, bool nemica) {
    bombe.push_back({p, v, MICCIA, 0, nemica, std::atan2(v.y, v.x), false});
    if (nemica) da_granata_ = 0, suona(Suono::lancio, p);
}

void Mondo::muovi_bombe() {
    for (std::size_t i = 0; i < bombe.size(); ++i) {
        Bomba& b = bombe[i];
        ++b.da;
        if (--b.miccia <= 0) {
            const Punto p{b.p.x, b.p.y, b.p.z + 0.12f};
            const Bomba era = b;
            bombe.erase(bombe.begin() + static_cast<std::ptrdiff_t>(i--));
            if (era.lanterna) infrange(p);
            else if (era.fiala) versa(p);
            else scoppia(p, era.danno, era.raggio, era.suo, era.nemica);
            continue;
        }
        if (b.ferma) continue;
        b.v.z -= GRAVITA;
        b.ang += 0.16f * std::min(1.0f, std::sqrt(b.v.x * b.v.x + b.v.y * b.v.y) * TIC / 3.0f);
        const float forte = std::sqrt(b.v.x * b.v.x + b.v.y * b.v.y + b.v.z * b.v.z) * TIC;
        auto pieno = [this](float x, float y, float z) {
            const int cx = static_cast<int>(std::floor(x)), cy = static_cast<int>(std::floor(y));
            if (!m_.dentro(cx, cy)) return true;
            const Cella& k = m_.at(cx, cy);
            if (k.muro || k.chiusa() || z < k.f - 0.02f || (k.soletta() && z > k.s0 && z < k.s1 - 0.02f)) return true;
            return k.tondo && std::hypot(x - static_cast<float>(cx) - 0.5f, y - static_cast<float>(cy) - 0.5f) < COLONNA;
        };
        auto batte = [&](float quanto) { if (quanto > 0.7f) suona(Suono::rimbalzo, b.p, std::min(1.0f, quanto / 5.0f)), rumore(b.p, 7.0f); };
        if (b.fiala && (pieno(b.p.x + b.v.x, b.p.y + b.v.y, b.p.z + b.v.z) || (b.da > 8 && std::hypot(b.p.x - g.p.x, b.p.y - g.p.y) < 0.35f && b.p.z > g.p.z && b.p.z < g.p.z + 0.9f))) { b.miccia = 1; continue; }        // vetro: si rompe al primo urto
        if (pieno(b.p.x + b.v.x, b.p.y, b.p.z)) b.v.x *= -0.42f, batte(forte);
        if (pieno(b.p.x, b.p.y + b.v.y, b.p.z)) b.v.y *= -0.42f, batte(forte);
        if (!pieno(b.p.x + b.v.x, b.p.y + b.v.y, b.p.z)) b.p.x += b.v.x, b.p.y += b.v.y;
        const int cx = static_cast<int>(b.p.x), cy = static_cast<int>(b.p.y);
        const Cella& k = m_.at(cx, cy);
        const float base = k.soletta() && b.p.z >= k.s1 - 0.03f ? k.s1 : k.f, alto = k.soletta() && b.p.z < k.s0 ? k.s0 : k.cielo ? 1e6f : k.sopra(b.p.x, b.p.y);
        b.p.z += b.v.z;
        if (b.p.z > alto - 0.06f) b.p.z = alto - 0.06f, b.v.z = -std::abs(b.v.z) * 0.3f;
        if (b.p.z <= base) {
            const float urto = -b.v.z * TIC;
            b.p.z = base, b.v.z = urto > 0.9f ? -b.v.z * 0.34f : 0.0f;
            b.v.x *= 0.66f, b.v.y *= 0.66f;
            if (urto > 0.9f) batte(urto);
            else if (std::sqrt(b.v.x * b.v.x + b.v.y * b.v.y) * TIC < 0.25f) b.ferma = true;
        }
    }
}

// Via dalla granata: il posto più lontano a pochi passi, meglio se dietro un angolo
void Mondo::scappa(Guardia& a, const Punto& da) {
    const auto d = distanze(nodo(a.p), Passo::guardie, 7);
    float migliore = lontano(a.p, da);
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 1 || d[n] > 7) continue;
        const Punto q = centro(static_cast<int>(n));
        const float v = std::min(5.0f, lontano(q, da)) + (m_.vede({da.x, da.y, da.z + 0.1f}, {q.x, q.y, q.z + 0.5f}) ? 0.0f : 2.5f) - 0.25f * static_cast<float>(d[n]);
        if (v > migliore) migliore = v, scelto = static_cast<int>(n);
    }
    a.fuga = 90;
    if (scelto < 0) return;
    if (!a.allertata) a.ultimo = da, allerta(a, false);
    suona(Suono::grido, a.p);
    vai(a, scelto);
    a.cieco = a.fianco = a.in_riparo = false;
    fase(a, Fase::sposta);
}

// Chi ne ha una la usa per stanare chi si nasconde: solo se il punto si vede, è alla distanza giusta e nessuno ne ha appena tirata un'altra
bool Mondo::tira_granata(Guardia& a) {
    if (a.smarrito > 0 || a.braccio > 0 || da_granata_ < 9 * TIC || a.da_vista > 12 * TIC) return false;
    if (std::find(a.addosso.begin(), a.addosso.end(), "granata") == a.addosso.end()) return false;
    const float d = lontano(a.p, a.ultimo);
    if (d < 3.5f || d > 9.5f || !m_.vede({a.p.x, a.p.y, a.p.z + 1.0f}, {a.ultimo.x, a.ultimo.y, a.ultimo.z + 0.7f})) return false;
    for (const Guardia& b : guardie) if (&b != &a && b.viva() && lontano(b.p, a.ultimo) < 3.2f) return false;                  // non sui compagni
    if (a.da_vista < 2 * TIC) { fase(a, Fase::sospetto, 2 * TIC + 6 - a.da_vista); return true; }      // prima aspetta di vedere se esce da solo
    da_granata_ = 0;
    suona(Suono::ordine, a.p);
    fase(a, Fase::lancia, 42);                              // il gesto si vede e si sente: c'è il tempo di spostarsi o di colpirlo
    return true;
}

// --- squadra ----------------------------------------------------------------------------------------------------------

// Da due a quattro, scelti fra chi sta a pochi passi; prima si serve chi comanda
void Mondo::forma_squadre(std::vector<Guardia>& v) {
    for (const bool capi : {true, false})
        for (Guardia& a : v) {
            if (a.squadra >= 0 || a.dorme || officina::capo(a.tipo) || (a.tipo == Tipo::ufficiale) != capi) continue;      // chi comanda un distretto e chi dorme stanno per conto loro
            const auto d = distanze(nodo(a.p), Passo::guardie, 12);
            std::vector<std::pair<int, Guardia*>> vicini;
            for (Guardia& b : v)
                if (&b != &a && b.squadra < 0 && !b.dorme && !officina::capo(b.tipo) && b.tipo != Tipo::ufficiale)
                    if (const int q = d[static_cast<std::size_t>(nodo(b.p))]; q >= 0) vicini.emplace_back(q, &b);
            std::stable_sort(vicini.begin(), vicini.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
            a.squadra = squadre_++;
            for (std::size_t k = 0; k < vicini.size() && k < 3; ++k) vicini[k].second->squadra = a.squadra;
        }
}

// Finché l'ufficiale è in piedi: uno tiene sotto tiro, uno gira attorno, e se la cosa va per le lunghe arrivano altri
void Mondo::comanda(Guardia& capo) {
    if (capo.fase == Fase::dolore || capo.smarrito > 0) return;
    if (capo.da_ordine < static_cast<int>((7.5f - 3.5f * capo.animo.acume) * TIC)) return;
    std::vector<Guardia*> uomini;
    for (Guardia& b : guardie)
        if (&b != &capo && b.viva() && b.allertata && b.squadra == capo.squadra && b.tipo != Tipo::mutante && b.tipo != Tipo::cane && b.braccio < 2) uomini.push_back(&b);
    const bool primo = capo.da_ordine >= 10000;
    capo.da_ordine = 0;
    if (!primo && !capo.chiamato && muta) {
        capo.chiamato = true, suona(Suono::fischietto, capo.p), notizia = "L'ufficiale chiama, ma la radio tace.";
    } else if (!primo && !capo.chiamato) {                  // la seconda volta chiede aiuto alla squadra più vicina
        capo.chiamato = true;
        const auto d = distanze(nodo(capo.p), Passo::suono, 34);
        int meglio = 35, quale = -1;
        for (const Guardia& b : guardie)
            if (b.viva() && !b.allertata && b.squadra != capo.squadra && b.squadra >= 0)
                if (const int q = d[static_cast<std::size_t>(nodo(b.p))]; q >= 0 && q < meglio) meglio = q, quale = b.squadra;
        if (quale >= 0) {
            suona(Suono::fischietto, capo.p), notizia = "L'ufficiale chiama rinforzi.";
            for (Guardia& b : guardie)
                if (b.viva() && !b.allertata && b.squadra == quale) b.ultimo = capo.ultimo, b.allertata = true, b.sospetto = 100, b.da_vista = 0, fase(b, Fase::sposta), vai(b, nodo(fuori(capo.ultimo)));
        }
    }
    if (uomini.empty()) return;
    suona(Suono::ordine, capo.p);
    // copre chi vede meglio e ha più colpi; aggira chi è già più di lato
    std::stable_sort(uomini.begin(), uomini.end(), [](const Guardia* x, const Guardia* y) { return x->colpi * 40 - x->da_vista > y->colpi * 40 - y->da_vista; });
    for (std::size_t k = 0; k < uomini.size(); ++k) {
        Guardia& b = *uomini[k];
        b.compito = k == 0 && uomini.size() > 1 ? Compito::copre : k == uomini.size() - 1 && !b.gamba ? Compito::aggira : Compito::libero;
        if (b.compito == Compito::aggira && (b.fase == Fase::sposta || b.fase == Fase::sospetto) && b.fuga == 0) b.cammino.clear();
    }
}

void Mondo::scomponi(int squadra) {
    if (squadra < 0) return;
    int quanti = 0;
    for (Guardia& b : guardie) {
        if (!b.viva() || b.squadra != squadra) continue;
        b.compito = Compito::libero, b.fianco = b.cieco = false;
        if (!b.allertata || b.tipo == Tipo::mutante || b.tipo == Tipo::cane) continue;
        b.smarrito = static_cast<int>((3.0f + 6.0f * b.animo.disciplina) * TIC), b.morale = std::max(0.0f, b.morale - 24.0f * b.animo.disciplina), b.pressione = std::min(100.0f, b.pressione + 45.0f), ++quanti;
    }
    if (quanti) notizia = "La squadra è senza comando.";
}

// Un giro largo che evita ciò che il giocatore vede, fino a un punto da cui tirargli di lato
bool Mondo::prendi_di_lato(Guardia& a) {
    const int qui = nodo(a.p);
    const auto d = distanze(qui, Passo::guardie, 24);
    const Punto occhio = g.occhio();
    std::vector<std::uint8_t> costo(d.size(), 0);
    for (std::size_t n = 0; n < d.size(); ++n)
        if (d[n] >= 0)
            if (const Punto q = centro(static_cast<int>(n)); lontano(q, g.p) < 14.0f && m_.vede(occhio, {q.x, q.y, q.z + 0.6f})) costo[n] = 5;
    const auto k = distanze(qui, Passo::guardie, 70, &costo);
    const float mio = std::atan2(a.p.y - a.ultimo.y, a.p.x - a.ultimo.x);
    float migliore = -1e9f;
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 3 || k[n] < 0) continue;
        const Punto q = centro(static_cast<int>(n));
        const float dg = lontano(q, a.ultimo), lato = std::abs(giro(std::atan2(q.y - a.ultimo.y, q.x - a.ultimo.x) - mio));
        if (dg < 2.2f || dg > 7.5f || lato < 1.0f) continue;
        const float voto = 3.0f * std::min(lato, 2.4f) - 0.11f * static_cast<float>(k[n]) - 0.2f * std::abs(dg - 4.0f);
        if (voto > migliore && m_.vede({q.x, q.y, q.z + 0.78f}, {a.ultimo.x, a.ultimo.y, a.ultimo.z + 0.6f})) migliore = voto, scelto = static_cast<int>(n);
    }
    if (scelto < 0) return false;
    a.cammino = cammino(qui, scelto, Passo::guardie, &costo);
    return !a.cammino.empty();
}

// --- cane -------------------------------------------------------------------------------------------------------------

// Sente l'odore più che vedere, corre dritto addosso e obbliga a spostarsi. Non apre le porte.
void Mondo::cane(Guardia& a, bool vede, float d) {
    const float verso = std::atan2(g.p.y - a.p.y, g.p.x - a.p.x);
    auto volta = [&](float v, float svelto) { a.ang = giro(a.ang + std::clamp(giro(v - a.ang), -svelto, svelto)); };
    if (!a.allertata && a.tempo % 7 == 0 && d < (a.turno.fa == Faccenda::dorme ? 2.6f : 7.0f) && esito == Esito::in_corso) {
        const auto k = distanze(nodo(a.p), Passo::cane, 6);
        if (k[static_cast<std::size_t>(nodo(g.p))] >= 0) {
            const float prima = a.sospetto;
            a.sospetto += g.basso ? 7.0f : 12.0f, a.ultimo = g.p;
            if (prima < 35 && a.sospetto >= 35) suona(Suono::ringhio, a.p), a.cammino.clear(), fase(a, Fase::sospetto, 60);
            if (a.sospetto >= 100) allerta(a, true), rumore(a.p, 14.0f);
        }
    }
    switch (a.fase) {
        case Fase::ronda:
            if (a.allertata) { fase(a, Fase::sposta); break; }
            if (vive_la_notte(a, static_cast<std::size_t>(&a - guardie.data()))) break;
            if (a.ronda.empty()) { a.ang = giro(a.ang + 0.004f * std::sin(static_cast<float>(a.tempo) * 0.009f)); break; }
            if (!a.cammino.empty()) { avanza(a, PASSO); if (a.cammino.empty()) a.tempo = 0; }
            else if (a.tempo > 70) a.tappa = (a.tappa + 1) % a.ronda.size(), vai(a, nodo(fuori(a.ronda[a.tappa]))), a.tempo = 0;
            break;
        case Fase::sospetto:
            volta(std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x), 0.10f);
            if (a.tempo >= a.attesa) vai(a, nodo(fuori(a.ultimo))), fase(a, a.allertata ? Fase::sposta : Fase::indaga);
            break;
        case Fase::indaga:
            if (!a.cammino.empty()) { avanza(a, PASSO * 1.2f); a.attesa = a.tempo; }
            else if (a.tempo - a.attesa > 120) a.sospetto = 0, fase(a, Fase::ronda);
            break;
        case Fase::sposta:
            if (a.fuga > 0 && !a.cammino.empty()) { avanza(a, CORSA); break; }      // si è staccato e gira al largo
            if (vede && d < 1.35f && std::abs(a.p.z - g.p.z) < 0.4f) { a.cammino.clear(), fase(a, Fase::mira, 11), suona(Suono::ringhio, a.p, 0.7f); break; }
            if (a.cammino.empty() || a.tempo % 14 == 0) {
                if (vede || a.da_vista < 5 * TIC || a.cammino.empty()) vai(a, nodo(fuori(vede || a.da_vista < 3 * TIC ? g.p : a.ultimo)));
                if (a.cammino.empty()) {                    // una porta di mezzo, o un gradino troppo alto: abbaia e aspetta
                    if (a.da_vista > 10 * TIC) { a.allertata = false, a.sospetto = 40, fase(a, Fase::indaga); break; }
                    volta(verso, 0.2f), fase(a, Fase::sospetto, 45);
                    if (caso_.fino(100) < 40) suona(Suono::abbaio, a.p), rumore(a.p, 12.0f);
                    break;
                }
            }
            avanza(a, CORSA);
            break;
        case Fase::mira:                                    // si raccoglie prima del salto: un attimo per scansarsi
            volta(verso, 0.16f);
            if (a.tempo >= a.attesa) fase(a, Fase::spara);
            break;
        case Fase::spara: {
            if (a.tempo <= 9) {
                const Punto q{a.p.x + std::cos(a.ang) * 0.085f, a.p.y + std::sin(a.ang) * 0.085f, a.p.z};
                if (d > 0.45f && libero(q, 0.2f, 0.4f, 0.3f)) a.p.x = q.x, a.p.y = q.y;
            }
            if (a.tempo == 7 && d < 0.85f && std::abs(a.p.z - g.p.z) < 0.45f && std::abs(giro(verso - a.ang)) < 0.8f && esito == Esito::in_corso) {
                a.da_sparo = 0;
                ferisci(tratti(a.tipo).danno + caso_.fino(7), a.p, colpa_di(a.tipo)), suona(Suono::morso, a.p);
                g.vx *= 0.25f, g.vy *= 0.25f, g.ang = giro(g.ang + (caso_.fino(2) ? 0.07f : -0.07f)), g.rinculo = std::min(1.0f, g.rinculo + 0.35f);      // strattona: la mira salta
            }
            if (a.tempo >= 20) {
                if (a.tempra == Tempra::cacciatore && caso_.fino(100) < 70 && scegli_posizione(a, false)) a.fuga = 60, fase(a, Fase::sposta);
                else fase(a, Fase::sospetto, 26 + caso_.fino(18));
            }
            break;
        }
        case Fase::dolore:
            if (a.tempo >= a.attesa) fase(a, Fase::sposta), a.cammino.clear();
            break;
        default: fase(a, Fase::sposta); break;              // mira e ripari non fanno per lui
    }
}

}  // namespace officina
