#pragma once
// Quanto è illuminato un punto, stimato con la sola luce diretta e tenuto a mente cella per cella.
// Il gioco usa la luce cotta della resa; questa serve alle partite simulate, che non possono aspettare la cottura.
#include <algorithm>
#include <cmath>
#include <vector>

#include "nucleo/mondo.hpp"

namespace officina {

// Dal livello di luce (2–58) a quanto si è visibili. I livelli di una mappa sono sparsi in modo regolare: così un quinto delle celle è davvero in ombra
inline float esposizione(float livello) { return std::clamp((livello - 8.0f) / 46.0f, 0.0f, 1.0f); }

class Penombra {
public:
    explicit Penombra(const Mappa& m) : noti_(static_cast<std::size_t>(m.larghezza() * m.altezza()) * 4, -1.0f) {}
    void scorda() { std::fill(noti_.begin(), noti_.end(), -1.0f); }        // una luce si è rotta: si rifanno i conti
    // da 0 a 1, come Mondo::esposizione
    float in(const Mappa& m, const Punto& q, bool corrente) {
        const int x = static_cast<int>(q.x), y = static_cast<int>(q.y);
        float& v = noti_[static_cast<std::size_t>(m.indice(x, y) * 4 + (corrente ? 2 : 0) + (q.z > 0.8f ? 1 : 0))];
        if (v >= 0) return v;
        const Punto p{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, q.z + 0.4f};
        float t[3] = {m.ambiente[0], m.ambiente[1], m.ambiente[2]};
        for (const Luce& l : m.luci) {
            if ((l.gruppo == Gruppo::elettrica && !corrente) || (l.gruppo == Gruppo::emergenza && corrente)) continue;
            const float dx = l.p.x - p.x, dy = l.p.y - p.y, dz = l.p.z - p.z, d2 = dx * dx + dy * dy + dz * dz;
            if (d2 > l.raggio * l.raggio) continue;
            const float c = 1.0f - std::sqrt(d2) / l.raggio, f = RIMBALZO * 0.6f * c * c * 1.9f / (1.0f + 0.16f * d2);
            if (f > 0.004f && m.vede(p, l.p)) t[0] += l.r * f, t[1] += l.g * f, t[2] += l.b * f;
        }
        if (const Colpito k = m.at(x, y).cielo ? m.raggio(p, {m.luna[0], m.luna[1], m.luna[2]}, 60.0f) : Colpito{}; k.preso && k.faccia == 6)
            for (std::size_t i = 0; i < 3; ++i) t[i] += m.luna_colore[i] * 0.6f;
        const float livello = std::clamp(PIENO * (1.0f - std::exp(-1.55f * std::max({t[0], t[1], t[2]}))) + 1.5f, 2.0f, 58.0f);
        return v = esposizione(livello);
    }

private:
    static constexpr float RIMBALZO = 1.25f, PIENO = 58.6f;            // il rimbalzo vero aggiunge circa un quarto; PIENO è lo stesso della cottura
    std::vector<float> noti_;
};

}  // namespace officina
