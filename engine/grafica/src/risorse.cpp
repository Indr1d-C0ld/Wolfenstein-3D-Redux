#include "grafica/risorse.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <thread>

namespace officina {

void Risorse::leggi(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("serie non trovata: " + percorso);
    const std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    std::size_t o = 0;
    auto serve = [&](std::size_t n) { if (o + n > b.size()) throw std::runtime_error("serie troncata: " + percorso); };
    auto due = [&] { serve(2); std::uint16_t v; std::memcpy(&v, &b[o], 2); o += 2; return static_cast<int>(v); };
    serve(8);
    if (std::memcmp(b.data(), "OFC1", 4) != 0) throw std::runtime_error("non è una serie: " + percorso);
    std::uint32_t n;
    std::memcpy(&n, &b[4], 4);
    o = 8;
    for (std::uint32_t i = 0; i < n; ++i) {
        serve(24);
        const std::string nome(&b[o], strnlen(&b[o], 24));
        o += 24;
        Grezza g{};
        g.w = due(), g.h = due(), g.ax = static_cast<std::int16_t>(due()), g.ay = static_cast<std::int16_t>(due()), g.viva = due() != 0;
        const std::size_t colori = static_cast<std::size_t>(due()) * 3, punti = static_cast<std::size_t>(g.w) * static_cast<std::size_t>(g.h);
        serve(colori + punti);
        const auto* q = reinterpret_cast<const std::uint8_t*>(&b[0]) + o;
        g.pal.assign(q, q + colori), g.pix.assign(q + colori, q + colori + punti);
        o += colori + punti;
        grezze_[nome] = std::move(g);
    }
}

void Risorse::ripiego(const std::string& nome, const std::string& altra) {
    if (!grezze_.contains(nome)) grezze_[nome] = grezze_.at(altra);
}

std::vector<std::string> Risorse::nomi() const {
    std::vector<std::string> v;
    for (const auto& [n, g] : grezze_) v.push_back(n);
    std::sort(v.begin(), v.end());
    return v;
}

std::string Risorse::copri(const std::string& nome, Grezza g, bool ancora) {
    const auto k = grezze_.find(nome);
    if (k == grezze_.end()) return "nessuna immagine del gioco si chiama così";
    const Grezza& era = k->second;
    const std::string misura = std::to_string(era.w) + " x " + std::to_string(era.h);
    // figure e oggetti si appoggiano a un punto e possono cambiare misura; il resto ha un posto preciso
    const bool libera = nome.starts_with("n.") || nome.starts_with("oggetto.") || nome.starts_with("arma.") || nome.starts_with("pz.");
    if (nome.starts_with("tinta.")) return "le finiture non si coprono con un'immagine";
    if (!libera && (g.w != era.w || g.h != era.h)) return "deve essere " + misura;
    if (libera && (g.w > 1024 || g.h > 1024)) return "non può passare 1024 x 1024";
    if (!ancora) g.ax = era.ax * g.w / std::max(1, era.w), g.ay = era.ay * g.h / std::max(1, era.h), g.viva = era.viva;
    if (std::find(era.pix.begin(), era.pix.end(), VUOTO) == era.pix.end())       // una superficie non può avere buchi: diventano neri
        if (std::find(g.pix.begin(), g.pix.end(), VUOTO) != g.pix.end()) {
            std::uint8_t nero = static_cast<std::uint8_t>(g.pal.size() / 3);
            if (nero >= VUOTO) nero = 0; else g.pal.insert(g.pal.end(), 3, std::uint8_t{0});
            std::replace(g.pix.begin(), g.pix.end(), VUOTO, nero);
        }
    k->second = std::move(g);
    return "";
}

// Ricorda le ultime ricerche: le copie ridotte chiedono sempre gli stessi colori, e una ricerca confronta 255 voci
class Ricordo {
public:
    explicit Ricordo(const Vicino& v) : v_(v), chiavi_(1u << 14, 0xffffffffu), voci_(1u << 14) {}
    std::uint8_t operator()(float r, float g, float b) {
        const std::uint32_t k = static_cast<std::uint32_t>(r + 0.5f) << 16 | static_cast<std::uint32_t>(g + 0.5f) << 8 | static_cast<std::uint32_t>(b + 0.5f), h = (k * 2654435761u) >> 18;
        if (chiavi_[h] != k) chiavi_[h] = k, voci_[h] = v_(static_cast<float>(k >> 16), static_cast<float>(k >> 8 & 255), static_cast<float>(k & 255));
        return voci_[h];
    }

private:
    const Vicino& v_;
    std::vector<std::uint32_t> chiavi_;
    std::vector<std::uint8_t> voci_;
};

void Risorse::colora(const Palette& p) {
    vicino_ = std::make_shared<const Vicino>(p);
    const Vicino& vicino = *vicino_;
    pronte_.clear(), rifinite_.clear();
    std::vector<std::pair<const std::string*, const Grezza*>> lavoro;
    std::vector<Immagine*> posto;
    for (const auto& [nome, g] : grezze_) lavoro.push_back({&nome, &g}), posto.push_back(&pronte_[nome]);
    std::atomic<std::size_t> prossimo{0};
    auto fai = [&] {
        Ricordo v(vicino);
        for (std::size_t quale; (quale = prossimo++) < lavoro.size();) {
            const std::string& nome = *lavoro[quale].first;
            const Grezza& g = *lavoro[quale].second;
            Immagine& m = *posto[quale];
            m.w = g.w, m.h = g.h, m.ax = g.ax, m.ay = g.ay, m.viva = g.viva;
            std::array<std::uint8_t, 256> lut;
            lut.fill(VUOTO);
            for (std::size_t i = 0; i * 3 < g.pal.size(); ++i) lut[i] = v(g.pal[3 * i], g.pal[3 * i + 1], g.pal[3 * i + 2]);
            m.pix.resize(g.pix.size());
            for (std::size_t i = 0; i < m.pix.size(); ++i) m.pix[i] = lut[g.pix[i]];
            if (g.w == 128 && g.h == 128 && std::find(g.pix.begin(), g.pix.end(), VUOTO) == g.pix.end()) {   // una superficie, non una figura
                // le copie ridotte si fanno sui colori veri, poi si cerca la voce più vicina: niente sfarfallio in lontananza
                std::vector<float> c(128 * 128 * 3);
                for (std::size_t i = 0; i < g.pix.size(); ++i)
                    for (std::size_t k = 0; k < 3; ++k) c[3 * i + k] = g.pix[i] == 255 ? 0.0f : static_cast<float>(g.pal[3 * static_cast<std::size_t>(g.pix[i]) + k]);
                for (std::size_t liv = 0, n = 64; liv < 3; ++liv, n /= 2) {
                    std::vector<float> d(n * n * 3);
                    m.ridotta[liv].resize(n * n);
                    for (std::size_t x = 0; x < n; ++x)
                        for (std::size_t y = 0; y < n; ++y) {
                            for (std::size_t k = 0; k < 3; ++k) {
                                const std::size_t a = (2 * x * 2 * n + 2 * y) * 3 + k, e = 2 * n * 3;
                                d[(x * n + y) * 3 + k] = 0.25f * (c[a] + c[a + 3] + c[a + e] + c[a + e + 3]);
                            }
                            const float* q = &d[(x * n + y) * 3];
                            m.ridotta[liv][x * n + y] = v(q[0], q[1], q[2]);
                        }
                    c = std::move(d);
                }
            }
            else if (g.w >= 32 && g.h >= 32 && nome.compare(0, 5, "arma.") != 0 && nome.compare(0, 3, "pz.") != 0) {
                // figure: media dei soli punti pieni, così la sagoma resta netta
                std::vector<float> c(g.pix.size() * 4);
                for (std::size_t i = 0; i < g.pix.size(); ++i)
                    if (g.pix[i] != 255) {
                        for (std::size_t k = 0; k < 3; ++k) c[4 * i + k] = static_cast<float>(g.pal[3 * static_cast<std::size_t>(g.pix[i]) + k]);
                        c[4 * i + 3] = 1;
                    }
                int w = g.w, h = g.h;
                for (std::size_t liv = 0; liv < 3; ++liv) {
                    const int w2 = (w + 1) / 2, h2 = (h + 1) / 2;
                    std::vector<float> d(static_cast<std::size_t>(w2 * h2) * 4);
                    m.ridotta[liv].assign(static_cast<std::size_t>(w2 * h2), VUOTO), m.rw[liv] = w2, m.rh[liv] = h2;
                    for (int x = 0; x < w2; ++x)
                        for (int y = 0; y < h2; ++y) {
                            float q[4] = {}, n = 0;
                            for (int i = 0; i < 4; ++i) {
                                const int u = 2 * x + (i & 1), t = 2 * y + (i >> 1);
                                if (u >= w || t >= h) continue;
                                const float* a = &c[static_cast<std::size_t>(u * h + t) * 4];
                                if (a[3] > 0) { for (std::size_t k = 0; k < 3; ++k) q[k] += a[k]; ++n; }
                            }
                            if (n < 2) continue;
                            float* e = &d[static_cast<std::size_t>(x * h2 + y) * 4];
                            for (std::size_t k = 0; k < 3; ++k) e[k] = q[k] / n;
                            e[3] = 1;
                            m.ridotta[liv][static_cast<std::size_t>(x * h2 + y)] = v(e[0], e[1], e[2]);
                        }
                    c = std::move(d), w = w2, h = h2;
                }
            }
        }
    };
    std::vector<std::thread> fili(std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u));
    for (std::thread& t : fili) t = std::thread(fai);
    for (std::thread& t : fili) t.join();
}

const Immagine* Risorse::trova(const std::string& nome) const {
    const auto it = pronte_.find(nome);
    return it == pronte_.end() ? nullptr : &it->second;
}

const Immagine& Risorse::prendi(const std::string& nome) const {
    const Immagine* m = trova(nome);
    if (!m) throw std::out_of_range("immagine mancante: " + nome);
    return *m;
}

const Immagine& Risorse::rifinita(const std::string& nome, int k) const {
    const Immagine& base = prendi(nome);
    const std::string quale = std::to_string(k);
    const auto serie = grezze_.find("tinta.0"), nuova = grezze_.find("tinta." + quale), mia = grezze_.find(nome);
    if (k <= 0 || serie == grezze_.end() || nuova == grezze_.end() || mia == grezze_.end()) return base;
    const auto [posto, manca] = rifinite_.try_emplace(nome + "#" + quale);
    if (!manca) return posto->second;
    auto colore = [](const Grezza& g, std::size_t i) { const std::size_t q = 3 * static_cast<std::size_t>(g.pix[i]); return std::array<std::uint8_t, 3>{g.pal[q], g.pal[q + 1], g.pal[q + 2]}; };
    const Grezza& g = mia->second;
    std::array<std::uint8_t, 256> lut;
    lut.fill(VUOTO);
    for (std::size_t i = 0; i * 3 < g.pal.size(); ++i) {
        std::array<std::uint8_t, 3> c{g.pal[3 * i], g.pal[3 * i + 1], g.pal[3 * i + 2]};
        for (std::size_t j = 0; j < std::min(serie->second.pix.size(), nuova->second.pix.size()); ++j) if (colore(serie->second, j) == c) { c = colore(nuova->second, j); break; }
        lut[i] = (*vicino_)(c[0], c[1], c[2]);
    }
    Immagine& m = posto->second;
    m = base;
    for (std::size_t i = 0; i < m.pix.size(); ++i) m.pix[i] = lut[g.pix[i]];
    return m;
}

}  // namespace officina
