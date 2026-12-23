#include "grafica/resa.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "nucleo/caso.hpp"

namespace officina {

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA, PASSO = 16, NB = 8, PZ = 64;
constexpr float LONTANO = 1e6f;
constexpr std::uint8_t SCURO = 254, OMBRA = 253;            // segni che scuriscono invece di coprire
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};

// Rumore liscio e ripetibile, per pozzanghere e bordi dei segni
float rumore(int x, int y) {
    auto n = static_cast<std::uint32_t>(x * 374761393 + y * 668265263);
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>((n ^ (n >> 16)) & 0xffff) / 65535.0f;
}
float liscio(float x, float y) {
    const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    float u = x - static_cast<float>(xi), v = y - static_cast<float>(yi);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const float a = rumore(xi, yi), b = rumore(xi + 1, yi), c = rumore(xi, yi + 1), d = rumore(xi + 1, yi + 1);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
int riduzione(float punti_per_pixel) { return punti_per_pixel < 1.45f ? 0 : punti_per_pixel < 2.9f ? 1 : punti_per_pixel < 5.8f ? 2 : 3; }
float norma2(float x, float y) { return x * x + y * y; }
const std::uint8_t* trama(const Immagine& im, int rid) { return rid == 0 || im.ridotta[0].empty() ? im.pix.data() : im.ridotta[rid - 1].data(); }
}  // namespace

struct Resa::Colonna {
    struct Tratto { int a, b; };
    std::array<Tratto, 24> aperti;
    int n = 1;
    std::uint8_t* pix;
    float* prof;
    float dx, dy;
    struct Acqua { int y; float t; };
    std::vector<Acqua> acqua;
    struct Velo { float t, u, base; };                      // una ringhiera attraversata dal raggio
    std::vector<Velo> veli;
    struct Grata { int cx, cy, y0, y1, faccia; float k; };
    std::vector<Grata> grate;

    // Disegna nelle righe [a, b) ancora aperte e le chiude
    template <class F> void riempi(int a, int b, F&& f) {
        a = std::max(a, 0), b = std::min(b, H);
        for (int i = 0; i < n && a < b;) {
            Tratto& t = aperti[static_cast<std::size_t>(i)];
            const int p = std::max(a, t.a), q = std::min(b, t.b);
            if (p >= q) { ++i; continue; }
            f(p, q);
            if (p == t.a && q == t.b) {
                for (int j = i; j + 1 < n; ++j) aperti[static_cast<std::size_t>(j)] = aperti[static_cast<std::size_t>(j) + 1];
                --n;
            } else if (p == t.a) {
                t.a = q, ++i;
            } else if (q == t.b) {
                t.b = p, ++i;
            } else {
                if (n < static_cast<int>(aperti.size())) {
                    for (int j = n; j > i + 1; --j) aperti[static_cast<std::size_t>(j)] = aperti[static_cast<std::size_t>(j) - 1];
                    aperti[static_cast<std::size_t>(i) + 1] = {q, t.b};
                    ++n;
                }
                aperti[static_cast<std::size_t>(i)].b = p;
                i += 2;
            }
        }
    }
};

Resa::Resa(const Mappa& m, Squadra& s) : squadra_(s), w_(m.larghezza()), h_(m.altezza()) {
    luci_.cuoci(m, s);
    pix_.resize(static_cast<std::size_t>(W) * H), prof_.resize(static_cast<std::size_t>(W) * H);
    fogli_.assign(static_cast<std::size_t>(w_ * h_ * 6 * Luci::STRATI), -1);
    bagliore_.assign(static_cast<std::size_t>(w_ * NB * h_ * NB), 0), celle_lampo_.assign(static_cast<std::size_t>(w_ * h_), 0);
    pozze_.assign(static_cast<std::size_t>(w_ * PZ * h_ * PZ), 0);
    for (int y = 0; y < h_ * PZ; ++y)
        for (int x = 0; x < w_ * PZ; ++x) {
            if (!m.at(x / PZ, y / PZ).bagnato || m.at(x / PZ, y / PZ).muro) continue;
            const float fx = static_cast<float>(x) / PZ, fy = static_cast<float>(y) / PZ;
            // verso le celle asciutte l'acqua si ritira
            float bordo = 1.0f;
            for (int j = -1; j <= 1; ++j)
                for (int i = -1; i <= 1; ++i) {
                    const int cx = x / PZ + i, cy = y / PZ + j;
                    if (!m.dentro(cx, cy) || m.at(cx, cy).bagnato || m.at(cx, cy).muro) continue;
                    const float ax = std::max({static_cast<float>(cx) - fx, 0.0f, fx - static_cast<float>(cx) - 1.0f}), ay = std::max({static_cast<float>(cy) - fy, 0.0f, fy - static_cast<float>(cy) - 1.0f});
                    bordo = std::min(bordo, std::sqrt(ax * ax + ay * ay) * 1.6f);
                }
            const float v = liscio(fx * 0.75f, fy * 0.75f) * 0.65f + liscio(fx * 1.9f + 9, fy * 1.9f) * 0.27f + liscio(fx * 6, fy * 6 + 5) * 0.08f - (1.0f - bordo) * 0.5f;
            pozze_[static_cast<std::size_t>(y * w_ * PZ + x)] = v > 0.50f ? 2 : v > 0.38f ? 1 : 0;
        }
}

float Resa::focale(float fov) const { return static_cast<float>(W) * 0.5f / std::tan(fov * 0.5f * 3.14159265f / 180.0f); }

void Resa::prepara(const Risorse& r, const Tabelle& t) {
    ris_ = &r, tab_ = &t;
    cielo_ = &r.prendi("cielo"), ringhiera_ = &r.prendi("ringhiera");
    for (std::size_t i = 0; i < smorza_.size(); ++i) smorza_[i] = static_cast<std::uint8_t>(Tabelle::tinta(1 + Tabelle::LUCI[i][0], 1 + Tabelle::LUCI[i][1], 1 + Tabelle::LUCI[i][2]));
    c_foro_ = t.vicino(14, 12, 12), c_orlo_ = t.vicino(168, 160, 148), c_acqua_ = t.vicino(20, 26, 38), c_grata_ = t.vicino(92, 100, 108);
    c_sangue_[0] = t.vicino(92, 8, 8), c_sangue_[1] = t.vicino(124, 14, 12), c_sangue_[2] = t.vicino(62, 6, 8), c_sangue_[3] = t.vicino(168, 30, 22);
    // aloni a gradini: 0 caldo, 1 freddo, 2 rosso, 3 bianco lunare; da 4 a 8 i cinque livelli del bottino
    const float tono[9][3] = {{96, 58, 22}, {26, 66, 78}, {92, 16, 10}, {40, 52, 78}, {40, 38, 32}, {18, 84, 32}, {18, 56, 124}, {128, 88, 14}, {136, 18, 14}};
    aloni_.assign(9, {});
    for (std::size_t k = 0; k < 9; ++k) {
        Immagine& a = aloni_[k];
        a.w = a.h = 96, a.ax = a.ay = 48;
        a.pix.assign(96 * 96, VUOTO);
        for (int x = 0; x < 96; ++x)
            for (int y = 0; y < 96; ++y) {
                const float d = std::hypot(static_cast<float>(x) - 47.5f, static_cast<float>(y) - 47.5f) / 48.0f;
                const float f = std::floor(std::pow(std::max(0.0f, 1.0f - d), 1.7f) * 9.0f) / 9.0f;
                if (f > 0) a.pix[static_cast<std::size_t>(x * 96 + y)] = t.vicino(static_cast<int>(tono[k][0] * f), static_cast<int>(tono[k][1] * f), static_cast<int>(tono[k][2] * f));
            }
    }
}

// --- segni permanenti -------------------------------------------------------------------------------------------------

std::uint8_t* Resa::foglio(int cella, int faccia, int strato) {
    const int k = indice(cella, faccia, strato);
    if (luci_.blocco(cella, faccia, strato) < 0) return nullptr;
    std::int16_t& f = fogli_[static_cast<std::size_t>(k)];
    if (f < 0) {
        constexpr std::size_t QUANTI = 320;
        if (segni_.size() < QUANTI) {
            segni_.emplace_back(128 * 128, VUOTO), padroni_.push_back(k);
            f = static_cast<std::int16_t>(segni_.size() - 1);
        } else {                                            // finiti i fogli si riusa il più vecchio
            f = static_cast<std::int16_t>(prossimo_);
            fogli_[static_cast<std::size_t>(padroni_[prossimo_])] = -1;
            fogli_[static_cast<std::size_t>(k)] = f, padroni_[prossimo_] = k;
            std::fill(segni_[prossimo_].begin(), segni_[prossimo_].end(), VUOTO);
            prossimo_ = (prossimo_ + 1) % QUANTI;
        }
    }
    return segni_[static_cast<std::size_t>(f)].data();
}

void Resa::pulisci_segni() {
    std::fill(fogli_.begin(), fogli_.end(), std::int16_t{-1});
    segni_.clear(), padroni_.clear(), prossimo_ = 0;
}

void Resa::segna(const Segno& s) {
    Caso c(s.seme);
    const int r = s.tipo == 0 ? 4 : s.tipo == 1 ? 6 + c.fino(9) : s.tipo == 2 ? 92 : 40;
    const float giro = c.fra(0, 6.28f);
    // il segno scavalca i bordi: ogni punto cerca la propria cella e il proprio strato
    for (int j = -r; j <= r; ++j)
        for (int i = -r; i <= r; ++i) {
            const float d = std::hypot(static_cast<float>(i), static_cast<float>(j)) / static_cast<float>(r), a = std::atan2(static_cast<float>(j), static_cast<float>(i)) + giro;
            const float orlo = 0.62f + 0.38f * liscio(std::cos(a) * 2.6f + 40.0f + static_cast<float>(s.seme % 97), std::sin(a) * 2.6f + 40.0f);
            std::uint8_t v = VUOTO;
            const float grana = rumore(i / 2 + static_cast<int>(s.seme % 1000), j / 2);
            if (s.tipo == 0) {
                if (d < 0.42f) v = c_foro_;
                else if (d < 0.78f) v = i + j < 0 ? SCURO : c_orlo_;
                else if (d < 1.0f && grana > 0.55f) v = OMBRA;
            } else if (s.tipo == 2) {
                if (d < orlo * 0.45f) v = SCURO;
                else if (d < orlo && grana > d * 0.75f) v = d < orlo * 0.75f ? SCURO : OMBRA;
            } else {
                if (d < orlo * 0.9f) v = d < orlo * 0.45f ? c_sangue_[grana > 0.7f ? 0 : 2] : c_sangue_[grana > 0.75f ? 3 : grana > 0.35f ? 1 : 0];
                else if (d < 1.0f && grana > 0.86f) v = c_sangue_[0];
            }
            if (v == VUOTO) continue;
            const float u = s.u + static_cast<float>(i) / 128.0f, w = s.v + static_cast<float>(s.faccia >= 4 ? j : -j) / 128.0f;
            int cx = s.cx, cy = s.cy, strato = 0;
            float x, y;
            if (s.faccia >= 4) {
                cx = static_cast<int>(std::floor(u)), cy = static_cast<int>(std::floor(w));
                if (cx != s.cx || cy != s.cy) {              // oltre il bordo solo se il piano continua alla stessa quota
                    if (cx < 0 || cy < 0 || cx >= w_ || cy >= h_ || !m_ || m_->at(cx, cy).muro || m_->at(cx, cy).f != m_->at(s.cx, s.cy).f) continue;
                }
                x = u - static_cast<float>(cx), y = w - static_cast<float>(cy);
            } else {
                const int q = static_cast<int>(std::floor(u));
                (s.faccia < 2 ? cy : cx) = q;
                if (cx < 0 || cy < 0 || cx >= w_ || cy >= h_) continue;
                strato = static_cast<int>(std::floor(w)) + 1;
                if (strato < 0 || strato >= Luci::STRATI) continue;
                x = u - static_cast<float>(q), y = static_cast<float>(strato) - w;
            }
            std::uint8_t* f = foglio(m_ ? m_->indice(cx, cy) : cy * w_ + cx, s.faccia, strato);
            if (!f) continue;
            const int px = std::clamp(static_cast<int>(x * 128), 0, 127), py = std::clamp(static_cast<int>(y * 128), 0, 127);
            std::uint8_t& o = f[px * 128 + py];
            if (o == VUOTO || v < OMBRA) o = v;
        }
}

// --- colonna ----------------------------------------------------------------------------------------------------------

void Resa::colonna(int x, Colonna& c) {
    const Mappa& m = *m_;
    c.n = 1, c.aperti[0] = {0, H};
    c.pix = &pix_[static_cast<std::size_t>(x) * H], c.prof = &prof_[static_cast<std::size_t>(x) * H];
    c.acqua.clear(), c.veli.clear(), c.grate.clear();
    const float rx = (static_cast<float>(x) + 0.5f - W * 0.5f) / foc_;
    const float dx = cs_ - sn_ * rx, dy = sn_ + cs_ * rx;
    c.dx = dx, c.dy = dy;
    const float ox = cam_.p.x, oy = cam_.p.y, eye = cam_.p.z, foc = foc_, oriz = oriz_;
    int cx = static_cast<int>(ox), cy = static_cast<int>(oy);
    const int px = dx < 0 ? -1 : 1, py = dy < 0 ? -1 : 1;
    const float ix = std::abs(dx) > 1e-9f ? std::abs(1.0f / dx) : 1e9f, iy = std::abs(dy) > 1e-9f ? std::abs(1.0f / dy) : 1e9f;
    float tx = (dx < 0 ? ox - static_cast<float>(cx) : static_cast<float>(cx) + 1.0f - ox) * ix, ty = (dy < 0 ? oy - static_cast<float>(cy) : static_cast<float>(cy) + 1.0f - oy) * iy;
    const Tabelle& tab = *tab_;
    const int guizzo = guizzo_;
    const bool corrente = stato_.corrente;
    auto riga = [&](float z, float t) {                      // prima riga il cui centro sta sotto la quota z
        const float y = oriz + (eye - z) * foc / t;
        return static_cast<int>(std::ceil(std::clamp(y, -4.0f, H + 4.0f) - 0.5f));
    };

    // Un piano orizzontale dentro la cella, da t0 a t1
    auto piano = [&](int kx, int ky, float q, float t0, float t1, int faccia, int strato, const Pezza& pz, bool bagnabile) {
        const float k = eye - q;
        const bool sotto = k > 0;
        const int y0 = sotto ? riga(q, t1) : riga(q, std::max(t0, 1e-4f)), y1 = sotto ? riga(q, std::max(t0, 1e-4f)) : riga(q, t1);
        const int cella = m.indice(kx, ky), bl = luci_.blocco(cella, faccia, strato);
        if (bl < 0) return;
        const Lume* lu = luci_.mappa(bl, corrente);
        const std::int16_t fo = fogli_[static_cast<std::size_t>(indice(cella, faccia, strato))];
        const std::uint8_t* seg = fo >= 0 ? segni_[static_cast<std::size_t>(fo)].data() : nullptr;
        const bool lampo = lampi_ && celle_lampo_[static_cast<std::size_t>(cella)];
        const float kf = k * foc, bx = ox - static_cast<float>(kx), by = oy - static_cast<float>(ky);
        const float ridotto = 128.0f / foc / std::sqrt(std::abs(k));
        const Immagine& im = *pz.im[static_cast<std::size_t>(cella * 7 + cella / 5 + faccia) % 3];
        c.riempi(y0, y1, [&](int a, int b) {
            for (int y = a; y < b; ++y) {
                const float t = kf / (static_cast<float>(y) + 0.5f - oriz);
                const float fx = std::clamp(bx + dx * t, 0.0f, 0.99999f), fy = std::clamp(by + dy * t, 0.0f, 0.99999f);
                const int rid = riduzione(ridotto * t * std::sqrt(t)), lato = 128 >> rid;
                const Lume l = lu[static_cast<int>(fx * 32.0f) * 32 + static_cast<int>(fy * 32.0f)];
                int liv = l.livello + ((l.tremolo * guizzo) >> 8) - static_cast<int>(t * 0.32f), tinta = l.tinta;
                if (lampo) {
                    const int e = bagliore_[static_cast<std::size_t>((ky * NB + static_cast<int>(fy * NB)) * w_ * NB + kx * NB + static_cast<int>(fx * NB))];
                    if (e > liv) tinta = 2;
                    liv += e;
                }
                std::uint8_t v = trama(im, rid)[static_cast<int>(fx * static_cast<float>(lato)) * lato + static_cast<int>(fy * static_cast<float>(lato))];
                if (seg) {
                    const std::uint8_t o = seg[static_cast<int>(fx * 128.0f) * 128 + static_cast<int>(fy * 128.0f)];
                    if (o == SCURO) liv -= 17;
                    else if (o == OMBRA) liv -= 9;
                    else if (o != VUOTO) v = o;
                }
                if (bagnabile) {
                    const std::uint8_t w = pozze_[static_cast<std::size_t>((ky * PZ + static_cast<int>(fy * PZ)) * w_ * PZ + kx * PZ + static_cast<int>(fx * PZ))];
                    if (w == 1) liv = liv * 3 / 4;
                    else if (w == 2) liv = liv * 2 / 5, c.acqua.push_back({y, t});
                }
                c.pix[y] = tab.luce(tinta, std::clamp(liv, 0, 63), pz.viva)[v];
                c.prof[y] = t;
            }
        });
    };

    // Una fascia di parete da z0 a z1, alla distanza t
    auto parete = [&](int kx, int ky, int faccia, float z0, float z1, float t, const Cella& pelle, float slitta, float arco = -1.0f) {
        const float w = arco >= 0 ? arco : faccia < 2 ? oy + dy * t - static_cast<float>(ky) : ox + dx * t - static_cast<float>(kx);
        const float u = std::clamp(w, 0.0f, 0.99999f), ut = faccia == 1 || faccia == 2 ? 0.99999f - u : u;
        const int cella = m.indice(kx, ky), rid = riduzione(128.0f * t / foc), lato = 128 >> rid;
        int lampo = 0;
        if (lampi_) {
            const int nx = arco >= 0 ? kx : kx + DX[faccia], ny = arco >= 0 ? ky : ky + DY[faccia];
            if (m.dentro(nx, ny) && celle_lampo_[static_cast<std::size_t>(m.indice(nx, ny))]) {
                const int gx = std::clamp(static_cast<int>((ox + dx * t + 0.06f * static_cast<float>(DX[faccia])) * NB), 0, w_ * NB - 1), gy = std::clamp(static_cast<int>((oy + dy * t + 0.06f * static_cast<float>(DY[faccia])) * NB), 0, h_ * NB - 1);
                lampo = bagliore_[static_cast<std::size_t>(gy * w_ * NB + gx)];
            }
        }
        const int meno = static_cast<int>(t * 0.32f);
        const int alto = riga(z1, t), basso = riga(z0, t);
        const float passo = 128.0f * t / foc;
        c.riempi(alto, basso, [&](int a, int b) {
            for (int y = a; y < b;) {
                const float z = eye - (static_cast<float>(y) + 0.5f - oriz) * t / foc;
                const int strato = std::clamp(static_cast<int>(std::floor(z)) + 1, 0, Luci::STRATI - 1);
                int fine = std::min(b, std::max(y + 1, riga(static_cast<float>(strato - 1), t)));
                if (strato == 0) fine = b;
                // le fasce della cella possono essere spostate rispetto agli strati della luce
                const float zf = z - pelle.scarto, base = std::floor(zf);
                if (pelle.scarto != 0.0f) fine = std::min(fine, std::max(y + 1, riga(base + pelle.scarto, t)));
                const Pezza& pz = pezze_[static_cast<std::size_t>(pelle.fascia(z, faccia))];
                const int bl = luci_.blocco(cella, faccia, strato);
                const Lume* lu = bl >= 0 ? luci_.mappa(bl, corrente) + static_cast<int>(u * 32.0f) * 32 : nullptr;
                const std::int16_t fo = fogli_[static_cast<std::size_t>(indice(cella, faccia, strato))];
                const std::uint8_t* seg = fo >= 0 ? segni_[static_cast<std::size_t>(fo)].data() + static_cast<int>(u * 128.0f) * 128 : nullptr;
                const std::uint8_t* tr = trama(*pz.im[static_cast<std::size_t>(cella * 7 + cella / 5 + strato * 2 + faccia) % 3], rid) + static_cast<int>(ut * static_cast<float>(lato)) * lato;
                float v = (static_cast<float>(strato) - z) * 128.0f;
                const int sposta = static_cast<int>((slitta + pelle.scarto) * 128.0f) + 1280;
                for (; y < fine; ++y, v += passo) {
                    const int iv = std::clamp(static_cast<int>(v), 0, 127);
                    const Lume l = lu ? lu[iv >> 2] : Lume{10, 0, 0, 0};
                    int liv = l.livello + ((l.tremolo * guizzo) >> 8) - meno + lampo, tinta = lampo > l.livello ? 2 : l.tinta;
                    std::uint8_t p = tr[((static_cast<int>(v) + sposta) & 127) >> rid];
                    if (seg) {
                        const std::uint8_t o = seg[iv];
                        if (o == SCURO) liv -= 17;
                        else if (o == OMBRA) liv -= 9;
                        else if (o != VUOTO) p = o;
                    }
                    c.pix[y] = tab.luce(tinta, std::clamp(liv, 0, 63), pz.viva)[p];
                    c.prof[y] = t;
                }
            }
        });
    };

    // La volta a botte: ogni riga incontra l'arco a una distanza propria
    auto volta = [&](int kx, int ky, const Cella& k, float t1) {
        const int cella = m.indice(kx, ky), bl = luci_.blocco(cella, 5, 0);
        const Lume* lu = luci_.mappa(bl, corrente);
        const std::int16_t fo = fogli_[static_cast<std::size_t>(indice(cella, 5, 0))];
        const std::uint8_t* seg = fo >= 0 ? segni_[static_cast<std::size_t>(fo)].data() : nullptr;
        const bool lampo = lampi_ && celle_lampo_[static_cast<std::size_t>(cella)], lungo_y = k.volta == Cella::lungo_y;
        const Pezza& pz = pezze_[static_cast<std::size_t>(k.sof)];
        const Immagine& im = *pz.im[static_cast<std::size_t>(cella * 7 + cella / 5) % 3];
        const float svolta = 0.5f * (k.mezza + k.rialzo) * 128.0f;
        c.riempi(0, riga(k.sopra(ox + dx * t1, oy + dy * t1), t1), [&](int a, int b) {
            for (int y = a; y < b; ++y) {
                float t = Mappa::arco(k, ox, oy, eye, dx, dy, (oriz - static_cast<float>(y) - 0.5f) / foc);
                if (t < 0 || t > t1) t = t1;
                const float wx = ox + dx * t, wy = oy + dy * t, fx = std::clamp(wx - static_cast<float>(kx), 0.0f, 0.99999f), fy = std::clamp(wy - static_cast<float>(ky), 0.0f, 0.99999f);
                const float giro = std::acos(std::clamp(((lungo_y ? wx : wy) - k.chiave) / k.mezza, -1.0f, 1.0f)) * svolta, asse = lungo_y ? fy : fx;
                const int rid = riduzione(128.0f * t / foc * 1.2f), lato = 128 >> rid;
                const Lume l = lu[static_cast<int>(fx * 32.0f) * 32 + static_cast<int>(fy * 32.0f)];
                int liv = l.livello + ((l.tremolo * guizzo) >> 8) - static_cast<int>(t * 0.32f), tinta = l.tinta;
                if (lampo) {
                    const int e = bagliore_[static_cast<std::size_t>((ky * NB + static_cast<int>(fy * NB)) * w_ * NB + kx * NB + static_cast<int>(fx * NB))];
                    if (e > liv) tinta = 2;
                    liv += e;
                }
                std::uint8_t v = trama(im, rid)[static_cast<int>(asse * static_cast<float>(lato)) * lato + ((static_cast<int>(giro) & 127) >> rid)];
                if (seg) {
                    const std::uint8_t o = seg[static_cast<int>(fx * 128.0f) * 128 + static_cast<int>(fy * 128.0f)];
                    if (o == SCURO) liv -= 17;
                    else if (o == OMBRA) liv -= 9;
                    else if (o != VUOTO) v = o;
                }
                c.pix[y] = tab.luce(tinta, std::clamp(liv, 0, 63), pz.viva)[v];
                c.prof[y] = t;
            }
        });
    };

    auto pezza = [&](Sup s) -> const Pezza& { return pezze_[static_cast<std::size_t>(s)]; };
    static const Cella bordo = [] { Cella b; b.lato = b.alto = Sup::trave; return b; }(), stipite = [] { Cella b; b.lato = b.alto = Sup::stipite; return b; }();
    float t0 = 0.0f;
    for (int giro = 0; giro < 96 && c.n > 0; ++giro) {
        const Cella& k = m.at(cx, cy);
        const float t1c = std::min(tx, ty);
        float ub = 0;                                         // posizione sul battente
        const float tc = k.tondo ? Mappa::colonna(cx, cy, ox, oy, dx, dy) : k.porta != Cella::piana && k.varco < 1.0f ? Mappa::battente(k, cx, cy, ox, oy, dx, dy, ub) : -1.0f;
        const bool colonna = tc >= t0 && tc <= t1c;
        const float t1 = colonna ? tc : t1c;
        if (k.soletta()) {
            // la grata si vede attraverso: si annota e si disegna dopo ciò che le sta dietro
            const float q = eye > k.s1 ? k.s1 : k.s0;
            if (k.sol == Sup::grata) {
                if (eye > k.s1) c.grate.push_back({cx, cy, riga(q, std::max(t0, 1e-4f)), riga(q, t1), 4, eye - q});
                else if (eye < k.s0) c.grate.push_back({cx, cy, riga(q, t1), riga(q, std::max(t0, 1e-4f)), 5, eye - q});
            } else if (eye > k.s1 || eye < k.s0) {
                piano(cx, cy, q, t0, t1, eye > k.s1 ? 4 : 5, 1, pezza(k.sol), false);
            }
        }
        if (eye > k.f) piano(cx, cy, k.f, t0, t1, 4, 0, pezza(k.pav), k.bagnato);
        if ((eye < k.c || k.cielo) && k.volta == Cella::piana) {
            if (k.cielo) {
                const float u = (std::atan2(dy, dx) / 6.2831853f + 1.0f) * static_cast<float>(cielo_->w) * 2.0f;
                const std::uint8_t* q = cielo_->colonna(static_cast<int>(u) % cielo_->w);
                c.riempi(0, eye < k.c ? riga(k.c, t1) : 0, [&](int a, int b) {
                    for (int y = a; y < b; ++y) c.pix[y] = q[std::clamp(205 + static_cast<int>(std::floor((static_cast<float>(y) - oriz) * 0.47f)), 0, cielo_->h - 1)], c.prof[y] = LONTANO;
                });
            } else {
                piano(cx, cy, k.c, t0, t1, 5, 0, pezza(k.sof), false);
            }
        }
        if (k.volta != Cella::piana) volta(cx, cy, k, t1);
        if (colonna && !k.tondo && c.n > 0) {
            parete(cx, cy, k.porta == Cella::lungo_x ? (dx > 0 ? 0 : 1) : (dy > 0 ? 2 : 3), -9.0f, 99.0f, std::max(tc, 1e-4f), k, 0, ub);
            break;
        }
        if (colonna && c.n > 0) {
            float u;
            const int f = Mappa::lato_colonna(ox + dx * tc - static_cast<float>(cx) - 0.5f, oy + dy * tc - static_cast<float>(cy) - 0.5f, u);
            parete(cx, cy, f, -9.0f, 99.0f, std::max(tc, 1e-4f), k, 0, u);
            break;
        }
        if (c.n == 0) break;
        const bool verso_x = tx < ty;
        if (verso_x) cx += px, tx += ix;
        else cy += py, ty += iy;
        if (!m.dentro(cx, cy)) break;
        t0 = std::max(t1, 1e-4f);
        const Cella& n = m.at(cx, cy);
        const int faccia = verso_x ? (px > 0 ? 0 : 1) : (py > 0 ? 2 : 3);
        const int esce = verso_x ? (px > 0 ? 2 : 1) : (py > 0 ? 8 : 4), entra = 1 << faccia;
        const float lungo = verso_x ? oy + dy * t0 : ox + dx * t0;
        if (k.ringhiera & esce) c.veli.push_back({t0, lungo - std::floor(lungo), k.piede()});
        if (!n.muro && (n.ringhiera & entra)) c.veli.push_back({t0, lungo - std::floor(lungo), n.piede()});
        if (n.muro) {
            parete(cx, cy, faccia, -9.0f, 99.0f, t0, k.porta != Cella::piana ? stipite : n, 0);
            break;
        }
        if (n.f > k.f || eye < n.f) parete(cx, cy, faccia, -9.0f, n.f, t0, n, n.uso == Uso::segreto ? n.f - n.c : 0.0f);
        if (!n.cielo || n.c < k.c) parete(cx, cy, faccia, n.volta == Cella::piana ? n.c : n.sopra(ox + dx * t0, oy + dy * t0), 99.0f, t0, n, n.uso == Uso::saracinesca ? n.c - n.f : 0.0f);
        if (n.soletta() && !(k.soletta() && k.s0 <= n.s0 && k.s1 >= n.s1)) parete(cx, cy, faccia, n.s0, n.s1, t0, bordo, n.s1 - std::floor(n.s1));
    }
    c.riempi(0, H, [&](int a, int b) { for (int y = a; y < b; ++y) c.pix[y] = 0, c.prof[y] = LONTANO; });
}

void Resa::grate(const Colonna& c) {
    const Immagine& im = *pezze_[static_cast<std::size_t>(Sup::grata)].im[0];
    for (std::size_t i = c.grate.size(); i-- > 0;) {
        const Colonna::Grata& g = c.grate[i];
        const int bl = luci_.blocco(m_->indice(g.cx, g.cy), g.faccia, 1);
        if (bl < 0) continue;
        const Lume* lu = luci_.mappa(bl, stato_.corrente);
        const float kf = g.k * foc_, bx = cam_.p.x - static_cast<float>(g.cx), by = cam_.p.y - static_cast<float>(g.cy), ridotto = 128.0f / foc_ / std::sqrt(std::abs(g.k));
        for (int y = std::max(0, std::min(g.y0, g.y1)); y < std::min(H, std::max(g.y0, g.y1)); ++y) {
            const float t = kf / (static_cast<float>(y) + 0.5f - oriz_);
            if (t <= 0 || c.prof[y] <= t) continue;
            const float fx = std::clamp(bx + c.dx * t, 0.0f, 0.99999f), fy = std::clamp(by + c.dy * t, 0.0f, 0.99999f);
            const Lume l = lu[static_cast<int>(fx * 32.0f) * 32 + static_cast<int>(fy * 32.0f)];
            const std::uint8_t* tav = tab_->luce(l.tinta, std::clamp(l.livello + ((l.tremolo * guizzo_) >> 8) - static_cast<int>(t * 0.32f), 0, 63));
            if (riduzione(ridotto * t * std::sqrt(t)) == 0) {
                const std::uint8_t e = im.pix[static_cast<std::size_t>(static_cast<int>(fx * 128.0f) * 128 + static_cast<int>(fy * 128.0f))];
                if (e != VUOTO) c.pix[y] = tav[e], c.prof[y] = t;
            } else {                                        // lontano le maglie sono più fitte dei pixel: un velo a metà
                c.pix[y] = tab_->meta(c.pix[y], tav[c_grata_]);
            }
        }
    }
}

void Resa::ringhiere(const Colonna& c) {
    for (std::size_t i = c.veli.size(); i-- > 0;) {
        const Colonna::Velo& v = c.veli[i];
        const float q = foc_ / v.t, y0 = oriz_ + (cam_.p.z - v.base - RINGHIERA) * q, y1 = oriz_ + (cam_.p.z - v.base) * q, passo = RINGHIERA * 128.0f / (y1 - y0);
        const int a = std::max(0, static_cast<int>(std::ceil(y0 - 0.5f))), b = std::min(H, static_cast<int>(std::ceil(y1 - 0.5f)));
        const Lume l = luci_.volume({cam_.p.x + c.dx * v.t, cam_.p.y + c.dy * v.t, v.base + 0.25f}, stato_.corrente);
        const std::uint8_t* tav = tab_->luce(l.tinta, std::clamp(l.livello + ((l.tremolo * guizzo_) >> 8) - static_cast<int>(v.t * 0.32f) + 4, 0, 63));
        const std::uint8_t* col = ringhiera_->colonna(static_cast<int>(v.u * 127.99f));
        for (int y = a; y < b; ++y) {
            const std::uint8_t e = col[std::clamp(static_cast<int>((static_cast<float>(y) + 0.5f - y0) * passo), 0, ringhiera_->h - 1)];
            if (e != VUOTO && c.prof[y] > v.t) c.pix[y] = tav[e], c.prof[y] = v.t;
        }
    }
}

// --- figure -----------------------------------------------------------------------------------------------------------

void Resa::figure(int x0, int x1) {
    const Tabelle& tab = *tab_;
    for (const Figura& f : *figure_) {
        const float ex = f.p.x - cam_.p.x, ey = f.p.y - cam_.p.y, t = ex * cs_ + ey * sn_;
        if (t < 0.12f) continue;
        const float q = foc_ / t, sx = W * 0.5f + (ey * cs_ - ex * sn_) * q, sy = oriz_ + (cam_.p.z - f.p.z) * q;
        if (!f.im) {                                          // granelli, gocce, bossoli
            const float mw = std::max(1.0f, f.largo * q), mh = std::max(1.0f, f.alto * q);
            const int a = std::max(x0, static_cast<int>(sx - mw * 0.5f)), b = std::min(x1, static_cast<int>(sx - mw * 0.5f) + static_cast<int>(mw + 0.5f));
            const int c = std::max(0, static_cast<int>(sy - mh)), d = std::min(H, static_cast<int>(sy - mh) + static_cast<int>(mh + 0.5f));
            if (a >= b || c >= d) continue;
            std::uint8_t col = f.colore;
            if (f.modo == Figura::piena) {
                const Lume l = luci_.volume(f.p, stato_.corrente);
                col = tab.luce(l.tinta, std::clamp(l.livello + f.piu, 0, 63))[col];
            }
            for (int x = a; x < b; ++x) {
                std::uint8_t* p = &pix_[static_cast<std::size_t>(x) * H];
                const float* z = &prof_[static_cast<std::size_t>(x) * H];
                for (int y = c; y < d; ++y)
                    if (z[y] > t) p[y] = f.modo == Figura::somma ? tab.somma(p[y], col) : f.modo == Figura::meta ? tab.meta(p[y], col) : col;
            }
            continue;
        }
        const Immagine& im = *f.im;
        const float s = f.scala * q, sinistra = sx - static_cast<float>(im.ax) * s, cima = sy - static_cast<float>(im.ay) * s;
        const int a = std::max(x0, static_cast<int>(std::ceil(sinistra - 0.5f))), b = std::min(x1, static_cast<int>(std::ceil(sinistra + static_cast<float>(im.w) * s - 0.5f)));
        const int c = std::max(0, static_cast<int>(std::ceil(cima - 0.5f))), d = std::min(H, static_cast<int>(std::ceil(cima + static_cast<float>(im.h) * s - 0.5f)));
        if (a >= b || c >= d) continue;
        const std::uint8_t* tavola = nullptr;
        if (f.modo == Figura::piena || f.modo == Figura::meta) {
            Lume l = luci_.volume({f.p.x, f.p.y, f.p.z + 0.4f}, stato_.corrente);
            int liv = l.livello + ((l.tremolo * guizzo_) >> 8) + f.piu - static_cast<int>(t * 0.32f);
            if (lampi_) {
                const int gx = std::clamp(static_cast<int>(f.p.x * NB), 0, w_ * NB - 1), gy = std::clamp(static_cast<int>(f.p.y * NB), 0, h_ * NB - 1);
                liv += bagliore_[static_cast<std::size_t>(gy * w_ * NB + gx)];
            }
            tavola = tab.luce(smorza(l.tinta), std::clamp(liv + 4, 10, 63), im.viva);     // più chiare del fondo e meno tinte: volto e divisa si distinguono
        }
        // da lontano si usa la copia ridotta: la figura non sfarfalla
        const int rid = im.rw[0] == 0 || s > 0.70f ? 0 : s > 0.35f ? 1 : s > 0.175f ? 2 : 3;
        const std::uint8_t* punti = rid ? im.ridotta[rid - 1].data() : im.pix.data();
        const int iw = rid ? im.rw[rid - 1] : im.w, ih = rid ? im.rh[rid - 1] : im.h;
        const float inv = 1.0f / (s * static_cast<float>(1 << rid));
        // ciò che scende sotto il punto d'appoggio (un piede avanti, un caduto, una pozza) sta steso sul pavimento, non ci sprofonda
        const float quota = f.modo == Figura::piena && im.h > im.ay ? foc_ * (cam_.p.z - f.p.z) : 0.0f;
        for (int x = a; x < b; ++x) {
            const std::uint8_t* col = punti + static_cast<std::size_t>(std::clamp(static_cast<int>((static_cast<float>(x) + 0.5f - sinistra) * inv), 0, iw - 1)) * static_cast<std::size_t>(ih);
            std::uint8_t* p = &pix_[static_cast<std::size_t>(x) * H];
            float* z = &prof_[static_cast<std::size_t>(x) * H];
            float v = (static_cast<float>(c) + 0.5f - cima) * inv;
            for (int y = c; y < d; ++y, v += inv) {
                const float giu = static_cast<float>(y) + 0.5f, tq = quota > 0 && giu > sy ? std::min(t, 0.985f * quota / std::max(1.0f, giu - oriz_)) : t;
                if (z[y] <= tq) continue;
                const std::uint8_t e = col[std::min(static_cast<int>(v), ih - 1)];
                if (e == VUOTO) continue;
                switch (f.modo) {
                    case Figura::piena: p[y] = tavola[e], z[y] = tq; break;
                    case Figura::accesa: p[y] = e, z[y] = t; break;
                    case Figura::somma: p[y] = tab.somma(p[y], e); break;
                    case Figura::meta: p[y] = tab.meta(p[y], tavola[e]); break;
                }
            }
        }
    }
}

// Lo specchio dell'acqua: si risale la stessa colonna fino al primo oggetto più vicino del raggio riflesso
void Resa::riflessi(int x, const Colonna& c) {
    const Tabelle& tab = *tab_;
    std::array<std::uint8_t, H> nuovi;
    std::vector<int> righe;
    for (const Colonna::Acqua& a : c.acqua) {
        if (c.prof[a.y] < a.t - 1e-4f) continue;                                // davanti c'è una figura
        const float k = (static_cast<float>(a.y) + 0.5f - oriz_), fh = k * a.t;  // focale per altezza degli occhi sull'acqua
        const float wx = cam_.p.x + c.dx * a.t, wy = cam_.p.y + c.dy * a.t, tm = static_cast<float>(stato_.tempo) * 0.09f;
        const float onda = std::sin(wx * 23.0f + tm) * std::sin(wy * 27.0f - tm * 1.3f) * 2.2f;
        int trovato = -1;
        const int ultimo = std::max(0, static_cast<int>(oriz_ - k));
        int prima = a.y;
        for (int y = a.y - 2; y >= ultimo; y -= 3) {
            const float t = 2.0f / ((static_cast<float>(y) + 0.5f - oriz_) / fh + 1.0f / a.t);
            if (t > 0 && c.prof[y] <= t && c.prof[y] > a.t) {
                trovato = y;
                for (int j = y + 1; j < prima; ++j)
                    if (c.prof[j] <= 2.0f / ((static_cast<float>(j) + 0.5f - oriz_) / fh + 1.0f / a.t) && c.prof[j] > a.t) trovato = j;
                    else break;
                break;
            }
            prima = y;
        }
        if (trovato < 0) trovato = ultimo;
        const int y = std::clamp(trovato + static_cast<int>(onda), 0, H - 1);
        nuovi[static_cast<std::size_t>(a.y)] = tab.meta(tab.meta(c.pix[a.y], c_acqua_), c.pix[y]);
        righe.push_back(a.y);
    }
    for (int y : righe) pix_[static_cast<std::size_t>(x) * H + static_cast<std::size_t>(y)] = nuovi[static_cast<std::size_t>(y)];
}

void Resa::striscia(int k) {
    const int x0 = k * PASSO, x1 = std::min(W, x0 + PASSO);
    thread_local std::array<Colonna, PASSO> col;
    for (int x = x0; x < x1; ++x) colonna(x, col[static_cast<std::size_t>(x - x0)]), grate(col[static_cast<std::size_t>(x - x0)]), ringhiere(col[static_cast<std::size_t>(x - x0)]);
    figure(x0, x1);
    for (int x = x0; x < x1; ++x) if (!col[static_cast<std::size_t>(x - x0)].acqua.empty()) riflessi(x, col[static_cast<std::size_t>(x - x0)]);
    for (int y = 0; y < H; ++y) {
        std::uint8_t* r = tela_->riga(y);
        for (int x = x0; x < x1; ++x) r[x] = pix_[static_cast<std::size_t>(x) * H + static_cast<std::size_t>(y)];
    }
}

void Resa::disegna(Tela& tela, const Mappa& m, const Camera& cam, const Stato& s, std::vector<Figura>& fig, const std::vector<Lampo>& lampi) {
    tela_ = &tela, m_ = &m, cam_ = cam, stato_ = s, figure_ = &fig;
    foc_ = focale(cam.fov), oriz_ = H * 0.5f + cam.alzo * foc_, cs_ = std::cos(cam.ang), sn_ = std::sin(cam.ang);
    const float g = static_cast<float>(s.tempo);
    guizzo_ = static_cast<int>(130.0f * std::sin(g * 0.11f) + 80.0f * std::sin(g * 0.27f + 1.0f) + 46.0f * std::sin(g * 0.61f));

    pezze_.assign(static_cast<std::size_t>(Sup::QUANTE), {});
    for (std::size_t i = 0; i < pezze_.size(); ++i) {
        const Sup q = static_cast<Sup>(i);
        std::string n = nome(q);
        const int t8 = (s.tempo / 5) % 8;
        if (q == Sup::ventola) n += "." + std::to_string(s.corrente ? (s.tempo / 3) % 8 : 0);
        else if (q == Sup::forno) n += "." + std::to_string(t8);
        else if (q == Sup::neon) n += "." + std::to_string(s.corrente ? t8 : 0);
        else if (q == Sup::colata) n += "." + std::to_string((s.tempo / 7) % 16);
        else if (q == Sup::quadro) n += s.corrente ? ".0" : ".1";
        else if (q == Sup::leva) n += s.leva ? ".1" : ".0";
        const Immagine* im = ris_->trova(n);
        if (!im) im = &ris_->prendi("cemento");
        const Immagine *v1 = ris_->trova(n + ".v1"), *v2 = ris_->trova(n + ".v2");
        pezze_[i] = {{im, v1 ? v1 : im, v2 ? v2 : im}, im->viva && (q != Sup::neon || s.corrente)};
    }

    lampi_ = !lampi.empty();
    if (lampi_) {
        std::fill(bagliore_.begin(), bagliore_.end(), std::uint8_t{0}), std::fill(celle_lampo_.begin(), celle_lampo_.end(), std::uint8_t{0});
        // una riga di celle per volta, divise fra i fili; un raggio ogni quattro punti basta per le ombre di un lampo
        squadra_.dividi(h_, [&](int riga) {
            for (const Lampo& l : lampi) {
                const int r = static_cast<int>(l.raggio * NB) + 1, ax = static_cast<int>(l.p.x * NB), ay = static_cast<int>(l.p.y * NB);
                for (int y = std::max(riga * NB, (ay - r) & ~1); y <= std::min(riga * NB + NB - 1, ay + r); y += 2)
                    for (int x = std::max(0, (ax - r) & ~1); x <= std::min(w_ * NB - 1, ax + r); x += 2) {
                        const float wx = static_cast<float>(x + 1) / NB, wy = static_cast<float>(y + 1) / NB;
                        if (norma2(wx - l.p.x, wy - l.p.y) > (l.raggio + 0.2f) * (l.raggio + 0.2f) || m.at(x / NB, y / NB).muro || !m.vede({l.p.x, l.p.y, l.p.z}, {wx, wy, l.p.z})) continue;
                        for (int k = 0; k < 4; ++k) {
                            const int u = x + (k & 1), t = y + (k >> 1);
                            const float d = std::sqrt(norma2((static_cast<float>(u) + 0.5f) / NB - l.p.x, (static_cast<float>(t) + 0.5f) / NB - l.p.y)) / l.raggio;
                            if (d >= 1.0f) continue;
                            std::uint8_t& b = bagliore_[static_cast<std::size_t>(t * w_ * NB + u)];
                            b = static_cast<std::uint8_t>(std::min(60.0f, static_cast<float>(b) + static_cast<float>(l.forza) * (1.0f - d) * (1.0f - d * 0.5f)));
                        }
                        celle_lampo_[static_cast<std::size_t>(m.indice(x / NB, y / NB))] = 1;
                    }
            }
        });
    }
    std::sort(fig.begin(), fig.end(), [&](const Figura& a, const Figura& b) {
        return (a.p.x - cam.p.x) * cs_ + (a.p.y - cam.p.y) * sn_ > (b.p.x - cam.p.x) * cs_ + (b.p.y - cam.p.y) * sn_;
    });
    squadra_.dividi((W + PASSO - 1) / PASSO, [this](int k) { striscia(k); });
}

void Resa::immagine(Tela& t, const Immagine& im, int x, int y, int scala, const std::uint8_t* tavola) {
    if (scala == 1) {                                        // l'arma e le fiammate: tante e sempre a misura
        const int i0 = std::max(0, -x), i1 = std::min(im.w, W - x), j0 = std::max(0, -y), j1 = std::min(im.h, H - y);
        std::uint8_t* d = t.dati();
        for (int j = j0; j < j1; ++j) {
            std::uint8_t* r = d + static_cast<std::ptrdiff_t>(y + j) * W + x;
            const std::uint8_t* c = im.pix.data() + j;
            for (int i = i0; i < i1; ++i)
                if (const std::uint8_t e = c[static_cast<std::ptrdiff_t>(i) * im.h]; e != VUOTO) r[i] = tavola ? tavola[e] : e;
        }
        return;
    }
    for (int i = 0; i < im.w; ++i) {
        const std::uint8_t* c = im.colonna(i);
        for (int j = 0; j < im.h; ++j) {
            if (c[j] == VUOTO) continue;
            const std::uint8_t v = tavola ? tavola[c[j]] : c[j];
            for (int b = 0; b < scala; ++b)
                for (int a = 0; a < scala; ++a) t.pixel(x + i * scala + a, y + j * scala + b, v);
        }
    }
}

}  // namespace officina
