#include "grafica/risorse.hpp"

#include <algorithm>
#include <array>
#include <cmath>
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

static void riduci(Immagine& m, const Risorse::Grezza& g, Ricordo& v) {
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
                riduci(m, g, v);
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

// Lo stesso arredo dopo i colpi. Le ferite stanno a un angolo e a un'altezza precisi: girandogli intorno restano dov'erano.
// 1 ammaccato, 2 sbrecciato, 3 quel che ne resta in piedi, 4 un lampadario accasciato a terra
const Immagine& Risorse::rovinata(const std::string& nome, int stadio, int seme, int vista) const {
    const Immagine& base = prendi(nome);
    const auto mia = grezze_.find(nome);
    if (stadio <= 0 || mia == grezze_.end() || mia->second.w < 8 || mia->second.h < 8) return base;
    const auto [posto, manca] = rifinite_.try_emplace(nome + "!" + std::to_string(stadio) + "." + std::to_string(seme) + "." + std::to_string(vista));
    if (!manca) return posto->second;
    const Grezza& g = mia->second;
    int w = g.w, h = g.h, ax = g.ax, ay = g.ay;
    struct Punto4 { float c[3]; bool c_e; };
    std::vector<Punto4> q(static_cast<std::size_t>(w * h));
    for (std::size_t i = 0; i < q.size(); ++i) {
        q[i].c_e = g.pix[i] != VUOTO;
        for (std::size_t k = 0; k < 3; ++k) q[i].c[k] = q[i].c_e ? static_cast<float>(g.pal[3 * static_cast<std::size_t>(g.pix[i]) + k]) : 0.0f;
    }
    std::uint32_t n = 2166136261u ^ static_cast<std::uint32_t>(seme * 7919);
    for (const char c : nome.substr(0, nome.find_last_not_of("0123456789") + 1)) n = (n ^ static_cast<std::uint8_t>(c)) * 16777619u;       // la vista non conta
    auto uno = [&] { n ^= n << 13, n ^= n >> 17, n ^= n << 5; return static_cast<float>(n >> 8) / 16777216.0f; };
    auto a = [&](int x, int y) -> Punto4& { return q[static_cast<std::size_t>(x * h + y)]; };
    auto pieno = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && a(x, y).c_e; };
    auto tinge = [&](int x, int y, float k) { if (pieno(x, y)) for (float& c : a(x, y).c) c = std::min(255.0f, c * k); };
    int primo = h, ultimo = 0;
    for (int x = 0; x < w; ++x) for (int y = 0; y < h; ++y) if (a(x, y).c_e) primo = std::min(primo, y), ultimo = std::max(ultimo, y);
    const int alta = std::max(1, ultimo - primo);
    if (stadio >= 3) {
        if (stadio == 4) {                                  // schiacciato sotto il suo peso, e storto
            const int basso = std::max(6, alta * 45 / 100), h2 = basso + 6;
            std::vector<Punto4> s(static_cast<std::size_t>(w * h2), Punto4{{0, 0, 0}, false});
            for (int x = 0; x < w; ++x)
                for (int y = 0; y < basso; ++y) {
                    const int da = primo + y * alta / basso, su = y + (x * 5) / w;
                    if (pieno(x, da)) s[static_cast<std::size_t>(x * h2 + su)] = a(x, da);
                }
            q = std::move(s), h = h2, ay = h2, primo = 0, ultimo = h2 - 1;
        } else {                                            // spezzato: un orlo a denti, chiaro dove il materiale è appena rotto
            const float quota = static_cast<float>(ultimo) - static_cast<float>(alta) * (0.20f + 0.12f * uno());
            float dente = 0;
            for (int x = 0; x < w; ++x) {
                if (x % 3 == 0) dente = (uno() - 0.5f) * std::min(18.0f, static_cast<float>(alta) * 0.22f);
                const int taglio = static_cast<int>(quota + dente);
                for (int y = 0; y < std::min(h, taglio); ++y) a(x, y).c_e = false;
                tinge(x, taglio, 1.45f), tinge(x, taglio + 1, 1.15f), tinge(x, taglio + 2, 0.60f), tinge(x, taglio + 3, 0.80f);
            }
        }
    }
    const int botte = stadio == 1 ? 5 : stadio == 2 ? 11 : 4, crepe = stadio == 1 ? 1 : stadio == 2 ? 4 : 0;
    for (int k = 0; k < botte + crepe; ++k) {
        const float ang = uno() * 6.2831853f, su = 0.06f + 0.86f * uno(), forma = uno() * 6.28f, grande = 0.6f + 0.8f * uno(), verso = uno() - 0.5f;
        std::array<float, 14> passi{};
        for (float& v : passi) v = uno();
        const int y0 = primo + static_cast<int>(su * static_cast<float>(ultimo - primo));
        int sx = w, dx = -1;
        for (int x = 0; x < w; ++x) if (pieno(x, y0)) sx = std::min(sx, x), dx = std::max(dx, x);
        const float gira = ang - static_cast<float>(vista) * 0.39269908f;
        if (dx < sx || std::cos(gira) < -0.25f) continue;    // è dall'altra parte
        const float fianco = std::sin(gira), cx = 0.5f * static_cast<float>(sx + dx) + 0.5f * static_cast<float>(dx - sx) * fianco;
        if (k >= botte) {                                   // una crepa scende a gomiti: solco scuro, labbro chiaro
            float x = cx, y = static_cast<float>(y0) - static_cast<float>(alta) * 0.12f;
            for (const float v : passi) {
                const float passo = 1.0f + static_cast<float>(alta) / 60.0f;
                for (float t = 0; t < passo; t += 1.0f) { tinge(static_cast<int>(x), static_cast<int>(y), 0.38f), tinge(static_cast<int>(x) + 1, static_cast<int>(y), 1.22f); y += 1.0f, x += (v - 0.5f) * 1.5f + verso; }
            }
            continue;
        }
        const float r = std::clamp(static_cast<float>(alta) * 0.045f, 1.8f, 6.0f) * grande, stretto = std::max(0.45f, std::abs(std::cos(gira)));
        const bool via = stadio == 2 && std::abs(fianco) > 0.72f;      // sul profilo manca proprio il pezzo
        for (int x = static_cast<int>(cx - 2 * r); x <= static_cast<int>(cx + 2 * r); ++x)
            for (int y = y0 - static_cast<int>(2 * r); y <= y0 + static_cast<int>(2 * r); ++y) {
                const float ex = (static_cast<float>(x) - cx) / (via ? 1.0f : stretto), ey = static_cast<float>(y - y0), l = std::hypot(ex, ey), t = std::atan2(ey, ex);
                const float bordo = r * (1.0f + 0.28f * std::sin(3 * t + forma) + 0.16f * std::sin(5 * t - 2 * forma));
                if (l > bordo + 1.2f || !pieno(x, y)) continue;
                if (l > bordo) tinge(x, y, ex + ey > 0 ? 1.35f : 0.70f);
                else if (via) a(x, y).c_e = false;
                else tinge(x, y, l > bordo - 1.3f && ex + ey < 0 ? 0.36f : 0.58f);
            }
    }
    Grezza f{w, h, ax, ay, g.viva, {}, {}};
    f.pix.assign(q.size(), VUOTO);
    Ricordo v(*vicino_);
    for (std::size_t i = 0; i < q.size(); ++i) {
        if (!q[i].c_e) continue;
        const std::uint8_t c = v(q[i].c[0], q[i].c[1], q[i].c[2]);       // il colore vero della palette in uso, per le copie ridotte
        f.pix[i] = c;
    }
    Immagine& m = posto->second;
    m.w = w, m.h = h, m.ax = ax, m.ay = ay, m.viva = g.viva, m.pix = f.pix;
    f.pal.assign(255 * 3, 0);
    for (std::size_t i = 0; i < q.size(); ++i) if (q[i].c_e) for (std::size_t k = 0; k < 3; ++k) f.pal[3 * static_cast<std::size_t>(f.pix[i]) + k] = static_cast<std::uint8_t>(q[i].c[k]);
    if (w >= 32 && h >= 32) riduci(m, f, v);
    return m;
}

}  // namespace officina
