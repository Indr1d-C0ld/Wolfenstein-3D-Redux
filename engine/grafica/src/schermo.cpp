#include "grafica/schermo.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/tela.hpp"

namespace officina {

Riquadro riquadro(int riempi, int w, int h) {
    const float W = LARGHEZZA_TELA, H = ALTEZZA_TELA, fw = static_cast<float>(w), fh = static_cast<float>(h);
    if (riempi == Schermo::stira) return {0, 0, fw, fh};
    float k = std::min(fw / W, fh / H);
    if (riempi == Schermo::interi && k >= 1) k = std::floor(k);
    const float rw = std::round(W * k), rh = std::round(H * k);
    return {std::floor((fw - rw) / 2), std::floor((fh - rh) / 2), rw, rh};
}

std::uint32_t ritocca(std::uint32_t argb, const Schermo& s) {
    if (s.luce == 100 && s.contrasto == 100 && s.colore == 100 && s.gamma == 100) return argb;
    float c[3];
    for (int k = 0; k < 3; ++k) c[k] = static_cast<float>(argb >> (16 - 8 * k) & 255) / 255.0f;
    const float grigio = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
    std::uint32_t q = 0xff;
    for (float v : c) {
        v = grigio + (v - grigio) * static_cast<float>(s.colore) / 100.0f;
        v = 0.5f + (v - 0.5f) * static_cast<float>(s.contrasto) / 100.0f;
        v = std::pow(std::clamp(v, 0.0f, 1.0f), 100.0f / static_cast<float>(std::max(20, s.gamma))) * static_cast<float>(s.luce) / 100.0f;
        q = q << 8 | static_cast<std::uint32_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
    }
    return q;
}

}  // namespace officina
