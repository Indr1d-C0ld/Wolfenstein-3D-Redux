#include "grafica/palette.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <thread>

namespace officina {

namespace {
struct Lab { float l, a, b; };
float lineare(float v) {
    static const auto t = [] {
        std::array<float, 1025> r{};
        for (std::size_t i = 0; i < r.size(); ++i) {
            const float c = static_cast<float>(i) / 1024.0f;
            r[i] = c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
        }
        return r;
    }();
    return t[static_cast<std::size_t>(std::clamp(v, 0.0f, 255.0f) * (1024.0f / 255.0f) + 0.5f)];
}
Lab oklab(float r, float g, float b) {
    r = lineare(r), g = lineare(g), b = lineare(b);
    const float l = std::cbrt(0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b), m = std::cbrt(0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b),
                s = std::cbrt(0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b);
    return {0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s, 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s, 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s};
}
}  // namespace

// Dalla luce neutra alle calde del forno, alle fredde della luna e dei neon
const std::array<std::array<float, 3>, Tabelle::TINTE> Tabelle::LUCI = {{
    {1.00f, 1.00f, 1.00f}, {1.00f, 0.94f, 0.84f}, {1.00f, 0.87f, 0.68f}, {1.00f, 0.79f, 0.53f}, {1.00f, 0.70f, 0.40f}, {1.00f, 0.60f, 0.30f}, {1.00f, 0.49f, 0.22f}, {1.00f, 0.36f, 0.16f},
    {1.00f, 0.80f, 0.76f}, {1.00f, 0.60f, 0.54f}, {1.00f, 0.42f, 0.36f}, {1.00f, 0.25f, 0.20f}, {0.90f, 0.95f, 1.00f}, {0.78f, 0.88f, 1.00f}, {0.66f, 0.80f, 1.00f}, {0.53f, 0.70f, 1.00f},
    {0.42f, 0.58f, 1.00f}, {0.82f, 1.00f, 0.98f}, {0.60f, 0.98f, 1.00f}, {0.42f, 0.90f, 1.00f}, {0.90f, 0.82f, 1.00f}, {1.00f, 0.80f, 0.92f}, {0.72f, 1.00f, 0.78f}, {0.92f, 1.00f, 0.80f},
}};

int Tabelle::tinta(float r, float g, float b) {
    const float m = std::max({r, g, b, 1e-6f});
    r /= m, g /= m, b /= m;
    int scelta = 0;
    float d = 1e9f;
    for (int i = 0; i < TINTE; ++i) {
        const auto& t = LUCI[static_cast<std::size_t>(i)];
        const float e = (r - t[0]) * (r - t[0]) * 1.2f + (g - t[1]) * (g - t[1]) * 2.0f + (b - t[2]) * (b - t[2]);
        if (e < d) d = e, scelta = i;
    }
    return scelta;
}

Palette Palette::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    Palette p;
    if (!f || !f.read(reinterpret_cast<char*>(p.dati_.data()), 768)) throw std::runtime_error("palette illeggibile: " + percorso);
    return p;
}

Vicino::Vicino(const Palette& p) {
    for (std::size_t i = 0; i < 255; ++i) {
        const Rgb c = p.rgb(static_cast<int>(i));
        const Lab q = oklab(c[0], c[1], c[2]);
        l_[i] = q.l, a_[i] = q.a, b_[i] = q.b;
    }
}

std::uint8_t Vicino::operator()(float r, float g, float b) const {
    const Lab q = oklab(r, g, b);
    std::array<float, 255> d;
    for (std::size_t i = 0; i < 255; ++i) {
        const float x = l_[i] - q.l, y = a_[i] - q.a, z = b_[i] - q.b;
        d[i] = x * x + 1.6f * (y * y + z * z);      // la tinta conta più della chiarezza: al buio i colori non diventano grigi
    }
    return static_cast<std::uint8_t>(std::min_element(d.begin(), d.end()) - d.begin());
}

void Tabelle::prepara(const Palette& p) {
    p_ = p;
    const Vicino v(p);
    luce_.assign(static_cast<std::size_t>(TINTE) * LIVELLI * 256, 0);
    viva_ = luce_;
    somma_.assign(65536, 0), meta_.assign(65536, 0);
    std::array<bool, 256> accesa{};
    for (int i = 0; i < 255; ++i) {
        const Rgb c = p.rgb(i);
        accesa[static_cast<std::size_t>(i)] = std::max({c[0], c[1], c[2]}) >= 176;
    }
    auto pezzo = [&](int da, int a) {
        for (int k = da; k < a; ++k) {
            if (k < TINTE) {
                const auto& t = LUCI[static_cast<std::size_t>(k)];
                for (int l = 0; l < LIVELLI; ++l) {
                    // esponente lieve: le ombre restano leggibili
                    const float x = static_cast<float>(l) / static_cast<float>(NORMALE), f = l <= NORMALE ? std::pow(x, 0.92f) : x;
                    const std::size_t o = (static_cast<std::size_t>(k) * LIVELLI + static_cast<std::size_t>(l)) << 8;
                    for (int c = 0; c < 255; ++c) {
                        const Rgb q = p.rgb(c);
                        const std::uint8_t r = v(static_cast<float>(q[0]) * t[0] * f, static_cast<float>(q[1]) * t[1] * f, static_cast<float>(q[2]) * t[2] * f);
                        luce_[o + static_cast<std::size_t>(c)] = r;
                        viva_[o + static_cast<std::size_t>(c)] = accesa[static_cast<std::size_t>(c)] ? static_cast<std::uint8_t>(c) : r;
                    }
                    luce_[o + 255] = viva_[o + 255] = VUOTO;
                }
            } else {
                const int a0 = k - TINTE;
                const Rgb x = p.rgb(a0);
                for (int c = 0; c < 256; ++c) {
                    const Rgb y = p.rgb(c == 255 ? 0 : c);
                    const std::size_t o = static_cast<std::size_t>(a0) << 8 | static_cast<std::size_t>(c);
                    somma_[o] = v(static_cast<float>(x[0] + y[0]), static_cast<float>(x[1] + y[1]), static_cast<float>(x[2] + y[2]));
                    meta_[o] = v(static_cast<float>(x[0] + y[0]) * 0.5f, static_cast<float>(x[1] + y[1]) * 0.5f, static_cast<float>(x[2] + y[2]) * 0.5f);
                }
            }
        }
    };
    const int fili = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 12), tutto = TINTE + 255;
    // le tinte pesano sessantaquattro volte una riga di miscela: si dividono a parte
    std::vector<std::thread> t;
    for (int i = 0; i < fili; ++i) t.emplace_back([&, i] {
        pezzo(TINTE * i / fili, TINTE * (i + 1) / fili);
        pezzo(TINTE + (tutto - TINTE) * i / fili, TINTE + (tutto - TINTE) * (i + 1) / fili);
    });
    for (std::thread& x : t) x.join();
}

std::uint8_t Tabelle::vicino(int r, int g, int b) const { return Vicino(p_)(static_cast<float>(r), static_cast<float>(g), static_cast<float>(b)); }

}  // namespace officina
