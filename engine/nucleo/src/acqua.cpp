// L'acqua delle Cisterne. Un solo pelo per tutto il piano: con le pompe accese scende, senza sale, e ci mette del tempo.
// Chi ci sta dentro va piano, si sente e, abbassato, si vede poco; spegne le fiamme, copre i caduti, porta la corrente.
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float SALITA = 0.36f / (26 * TIC);                // ventisei secondi da una quota all'altra
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
}  // namespace

float Mondo::immerso(const Punto& p) const {
    if (!m_.allagabile() || p.z >= livello) return 0;
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    if (!m_.dentro(x, y) || m_.at(x, y).muro) return 0;
    return livello - p.z;
}

void Mondo::riempie() {
    if (!m_.allagabile()) return;
    pompe = !m_.acqua_ferma, livello = pompe ? m_.acqua_bassa : m_.acqua_alta;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        if (cose[i].nome == "cavo") cavi.push_back({static_cast<int>(i), static_cast<int>(i * 71 % GIRO)});
        if (cose[i].nome == "barca" || cose[i].nome == "boa") galleggia_.push_back({static_cast<int>(i), cose[i].p.z});
    }
}

// Tutto ciò che sta in acqua e si vede da lì prende la scossa: chi gioca, i suoi nemici, senza distinzione
void Mondo::folgora(const Punto& p, float raggio, int danno, int suo, Colpa di) {
    suona(Suono::scossa, p, 1.4f);
    const Punto pelo{p.x, p.y, livello + 0.06f};
    auto tocca = [&](const Punto& q) { return immerso(q) > 0.04f && lontano(p, q) < raggio && m_.vede(pelo, {q.x, q.y, livello + 0.06f}); };
    for (int k = 0; k < 26 && grani.size() < 1400; ++k) {   // corre sul pelo
        const float a = vista_.fra(0, 6.2831853f), r = raggio * vista_.uno();
        const Punto q{p.x + std::cos(a) * r, p.y + std::sin(a) * r, livello + 0.02f};
        if (immerso({q.x, q.y, livello - 0.1f}) > 0 && m_.at(static_cast<int>(q.x), static_cast<int>(q.y)).f < livello) grana(q, Grana::scintilla, 2, 0.02f, {0, 0, 0.8f});
    }
    if (g.a_terra && tocca(g.p)) ferisci(suo, p, di);
    for (Guardia& a : guardie) {
        if (!a.viva() || a.tipo == Tipo::palombaro || !tocca(a.p)) continue;
        causa_ = Causa::altrui;
        colpisci(a, danno, p, Parte::corpo, 1);
        g.fulminati += !a.viva();
    }
}

void Mondo::muovi_acqua() {
    if (!m_.allagabile()) return;
    const int k = comandante();
    const bool duello = k >= 0 && guardie[static_cast<std::size_t>(k)].tipo == Tipo::palombaro && guardie[static_cast<std::size_t>(k)].allertata;
    const float passo = duello ? 3.0f * SALITA : SALITA;    // con le chiuse aperte non c'è da aspettare
    livello = aspira() ? std::max(m_.acqua_bassa, livello - passo) : std::min(m_.acqua_alta, livello + passo);
    for (const auto& [i, base] : galleggia_) if (Cosa& c = cose[static_cast<std::size_t>(i)]; c.presente) c.p.z = std::max(base, livello - (c.nome == "boa" ? 0.10f : 0.07f));
    for (Cavo& q : cavi) {
        const Cosa& c = cose[static_cast<std::size_t>(q.cosa)];
        if (!c.presente || !corrente || livello < c.p.z + 0.03f) { q.tempo = 0; continue; }
        if (++q.tempo == AVVISO) suona(Suono::sfrigola, c.p, 1.2f);
        if (q.tempo > AVVISO && q.tempo < SCARICA && q.tempo % 6 == 0) grana({c.p.x, c.p.y, livello + 0.05f}, Grana::scintilla, 4, 0.03f, {0, 0, 0.6f});
        if (q.tempo == SCARICA) folgora(c.p, 4.2f, 46, 20, Colpa::scossa);
        if (q.tempo >= GIRO) q.tempo = 0;
    }
    std::erase_if(fuochi, [this](const Fuoco& f) { return immerso(f.p) > 0.02f; });
    for (Guardia& a : guardie) if (a.brucia > 0 && immerso(a.p) > 0.15f) a.brucia = 0;
}

}  // namespace officina
