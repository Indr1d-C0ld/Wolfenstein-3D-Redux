#include "grafica/solidi.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f, Q = 4.0f, ALLUNGA = 1.10f, CHINO = 0.16f;       // punti per unità, altezza e sguardo dei quadri di oggetti044.cpp
constexpr std::size_t TANTE = 900;
int giro_di(float a, int n) { const int k = static_cast<int>(std::lround(a / (2 * PI) * static_cast<float>(n))); return ((k % n) + n) % n; }
}

Posa posa(const Verso& q, float verso_occhio, int grana) {
    // il giro attorno alla verticale, poi quanto e da che parte pende
    const float l = std::sqrt(q.w * q.w + q.z * q.z);
    Posa r;
    const float g = l > 1e-3f ? 2 * std::atan2(q.z, q.w) : 0.0f;
    // q = giro * piega: la piega ha l'asse orizzontale, nel sistema del corpo già girato
    const float cw = l > 1e-3f ? q.w / l : 1.0f, cz = l > 1e-3f ? q.z / l : 0.0f;
    const Verso p = Verso{cw, 0, 0, -cz} * q;
    const float s = std::sqrt(p.x * p.x + p.y * p.y), ang = 2 * std::atan2(s, p.w);     // da 0 a pi
    r.piega = std::clamp(static_cast<int>(std::lround(std::abs(ang) / PI * static_cast<float>(Posa::PIEGHE))), 0, Posa::PIEGHE);
    r.giro = giro_di(g - verso_occhio, Posa::GIRI);
    if (grana > 1) r.piega = std::min(Posa::PIEGHE, (r.piega + grana / 2) / grana * grana);
    r.parte = r.piega == 0 ? 0 : giro_di(std::atan2(p.y, p.x), Posa::GIRI / grana) * grana;
    if (grana > 1) r.giro = giro_di(g - verso_occhio, Posa::GIRI / grana) * grana;
    return r;
}

void Solidi::leggi(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    const std::vector<char> b{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::size_t p = 0;
    auto prendi = [&](void* via, std::size_t n) {
        if (n > b.size() - p) throw std::runtime_error(percorso + ": file troncato");
        std::memcpy(via, b.data() + p, n), p += n;
    };
    char sigla[4];
    std::uint32_t quanti = 0;
    prendi(sigla, 4), prendi(&quanti, 4);
    if (std::memcmp(sigla, "OFP1", 4) != 0) throw std::runtime_error(percorso + ": non è OFP1");
    for (std::uint32_t k = 0; k < quanti; ++k) {
        char nome[25] = {};
        std::uint32_t nm = 0, np = 0;
        float misure[6];
        prendi(nome, 24), prendi(&nm, 4), prendi(&np, 4), prendi(misure, sizeof misure);
        if (nm > 23 || np > 400000) throw std::runtime_error(percorso + ": misure impossibili");
        Modello m;
        m.centro = misure[1];
        for (std::size_t i = 0; i < 3; ++i) m.mezza[i] = misure[3 + i];
        m.tinte.resize(nm);
        for (Tinta& t : m.tinte) prendi(t.luce.data(), 36), prendi(t.rgb.data(), 33);
        m.grani.resize(np);
        static_assert(sizeof(Grano) == 12);
        prendi(m.grani.data(), static_cast<std::size_t>(np) * 12);
        for (const Grano& g : m.grani) if (g.m >= nm) throw std::runtime_error(percorso + ": un materiale che non c'è");
        modelli_[nome] = std::move(m);
    }
}

void Solidi::colora(const Palette& p) {
    const Vicino v(p);
    for (auto& [nome, m] : modelli_)
        for (Tinta& t : m.tinte) for (std::size_t i = 0; i < 11; ++i) t.voce[i] = v(t.rgb[i][0], t.rgb[i][1], t.rgb[i][2]);
    pronte_.clear(), ordine_.clear(), viste_.clear();
}

const Immagine& Solidi::figura(const std::string& nome, const Posa& p) const {
    const std::string chi = chiave(nome, p);
    if (const auto k = pronte_.find(chi); k != pronte_.end()) { ordine_.splice(ordine_.begin(), ordine_, k->second.quando); return k->second.im; }
    if (pronte_.size() >= TANTE) pronte_.erase(ordine_.back()), ordine_.pop_back();
    const Modello& m = modelli_.at(nome);
    ordine_.push_front(chi), ++fatte_, spesi_ += m.grani.size();
    Immagine im = disegna(m, p);
    auto tinge = [&](std::vector<std::uint8_t>& v) { for (std::uint8_t& q : v) if (q != VUOTO) q = m.tinte[q / 11].voce[q % 11]; };
    tinge(im.pix);
    for (auto& v : im.ridotta) tinge(v);
    return pronte_.emplace(chi, Tenuta{std::move(im), ordine_.begin()}).first->second.im;
}

Risorse::Grezza Solidi::grezza(const std::string& nome, const Posa& p) const {
    const Modello& m = modelli_.at(nome);
    Immagine im = disegna(m, p);
    Risorse::Grezza g{im.w, im.h, im.ax, im.ay, false, {}, std::move(im.pix)};
    for (const Tinta& t : m.tinte) for (const auto& c : t.rgb) g.pal.insert(g.pal.end(), c.begin(), c.end());
    return g;
}

const Immagine& Solidi::figura(const std::string& nome, const Posa& p, int chi) const {
    Vista& v = viste_[chi];
    v.quando = ora_;
    const std::string k = chiave(nome, p);
    if (k != v.chiave && spesi_ >= RESPIRO && pronte_.find(k) == pronte_.end() && v.chiave.compare(0, nome.size() + 1, nome + "/") == 0)
        if (const auto t = pronte_.find(v.chiave); t != pronte_.end()) { ordine_.splice(ordine_.begin(), ordine_, t->second.quando); return t->second.im; }
    v.chiave = k;
    return figura(nome, p);
}

void Solidi::quadro() const {
    spesi_ = 0;
    if (++ora_ % 512 == 0) for (auto k = viste_.begin(); k != viste_.end();) k = ora_ - k->second.quando > 512 ? viste_.erase(k) : std::next(k);
}

Immagine Solidi::disegna(const Modello& m, const Posa& po) {
    const float a = 2 * PI * static_cast<float>(po.parte) / Posa::GIRI, w = PI * static_cast<float>(po.piega) / Posa::PIEGHE, g = 2 * PI * static_cast<float>(po.giro) / Posa::GIRI;
    const Assi as = assi(Verso::piano(g) * Verso::attorno({std::cos(a), std::sin(a), 0}, w));
    const float cp = std::cos(CHINO), sp = std::sin(CHINO), sporge = std::sqrt(m.mezza[0] * m.mezza[0] + m.mezza[1] * m.mezza[1] + m.mezza[2] * m.mezza[2]) + 4;
    const int L = 2 * static_cast<int>(sporge * Q) + 4, A = 2 * static_cast<int>(sporge * Q * ALLUNGA) + 4, mx = L / 2, my = A / 2;
    // il modello guarda verso +z con +y in su; il corpo ha davanti x, y dalla parte opposta alla destra di chi lo guarda, z in su.
    // Sullo schermo: destra è -y, verso chi guarda è x
    auto schermo = [&](const float v[3]) { const Punto q = as.fuori({v[2], -v[0], v[1]}); return Punto{-q.y, q.z, q.x}; };      // x a destra, y in su, z verso chi guarda
    std::vector<int> chi(static_cast<std::size_t>(L * A), -1);
    std::vector<float> prof(chi.size(), 1e6f);
    float basso = 1e6f;
    for (std::size_t i = 0; i < m.grani.size(); ++i) {
        const Grano& gr = m.grani[i];
        const float v[3] = {static_cast<float>(gr.p[0]) / 256, static_cast<float>(gr.p[1]) / 256 - m.centro, static_cast<float>(gr.p[2]) / 256}, n[3] = {gr.n[0] / 127.0f, gr.n[1] / 127.0f, gr.n[2] / 127.0f};
        const Punto p = schermo(v);
        basso = std::min(basso, p.y);
        const Punto k = schermo(n);
        if (-k.y * sp - k.z * cp > 0.30f) continue;         // guarda dall'altra parte
        if (po.colpi > 0) {                                 // mancano delle scaglie: a grumi, attaccati al modello
            auto grumo = [&](float passo) {
                std::uint32_t h = 2166136261u;
                for (const float q : v) h = (h ^ static_cast<std::uint32_t>(static_cast<int>(std::floor(q / passo)) + 512)) * 16777619u, h ^= h >> 13;
                return static_cast<float>(h % 1000) / 1000.0f;
            };
            if (grumo(1.4f) + 0.5f * grumo(4.0f) < (po.colpi == 1 ? 0.24f : 0.42f)) continue;
        }
        const float t = -p.y * sp - p.z * cp;
        const int x = mx + static_cast<int>(std::floor(p.x * Q - 0.5f)), y = my - static_cast<int>(std::floor((p.y * cp - p.z * sp) * Q * ALLUNGA + 0.5f));
        for (int d = 0; d < 4; ++d) {
            const int cx = x + (d & 1), cy = y + (d >> 1);
            if (cx < 0 || cy < 0 || cx >= L || cy >= A) continue;
            const std::size_t e = static_cast<std::size_t>(cx * A + cy);
            if (t < prof[e]) prof[e] = t, chi[e] = static_cast<int>(i);
        }
    }
    auto norma = [](Punto v) { const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); return Punto{v.x / l, v.y / l, v.z / l}; };
    const Punto luce = norma({-0.55f, 0.78f, 0.55f}), contro = norma({0.9f, 0.2f, -0.35f}), mezzo = norma({luce.x, luce.y + sp, luce.z + cp});
    std::vector<float> tono(chi.size(), 0);
    int x0 = L, x1 = -1, y0 = A, y1 = -1;
    for (int x = 0; x < L; ++x)
        for (int y = 0; y < A; ++y) {
            const std::size_t e = static_cast<std::size_t>(x * A + y);
            if (chi[e] < 0) continue;
            x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
            const Grano& gr = m.grani[static_cast<std::size_t>(chi[e])];
            const float nn[3] = {gr.n[0] / 127.0f, gr.n[1] / 127.0f, gr.n[2] / 127.0f};
            const Punto n = schermo(nn);
            const auto& k = m.tinte[gr.m].luce;
            const float buio = static_cast<float>(gr.riparo) / 255.0f * k[8], ombra = 1.0f - 0.8f * buio, ld = std::max(0.0f, scalare(n, luce)), lar = std::atan2(n.x, n.z), piano = std::sqrt(std::max(0.0f, 1 - n.y * n.y));
            auto banda = [&](float dove, float largo) { return std::clamp((largo - std::abs(lar - dove)) / (largo * 0.5f), 0.0f, 1.0f) * piano; };
            float v = k[0] + k[1] * ld * ombra + k[2] * (0.5f + 0.5f * n.y) + k[3] * std::max(0.0f, scalare(n, contro));
            if (k[4] > 0) v += k[4] * std::pow(std::max(0.0f, scalare(n, mezzo)), k[5]) * ombra;
            if (k[6] > 0) v += k[6] * (0.30f * banda(-0.62f, 0.17f) + 0.16f * banda(0.95f, 0.12f) - 0.12f * banda(0.25f, 0.4f));
            v += k[7] * (static_cast<float>(gr.tono) - 128.0f) / 255.0f;
            tono[e] = std::clamp(v * (1.0f - std::min(0.75f, buio)), 0.0f, 1.0f);
        }
    Immagine im;
    if (x1 < 0) return im;
    im.w = x1 - x0 + 1, im.h = y1 - y0 + 1, im.ax = mx - x0, im.ay = my - static_cast<int>(std::lround(basso * cp * Q * ALLUNGA)) - y0;
    im.pix.assign(static_cast<std::size_t>(im.w * im.h), VUOTO);
    std::vector<std::uint8_t> mat(im.pix.size(), 255);
    std::vector<float> fine(im.pix.size(), 0);
    for (int x = x0; x <= x1; ++x)
        for (int y = y0; y <= y1; ++y) {
            const std::size_t e = static_cast<std::size_t>(x * A + y), q = static_cast<std::size_t>((x - x0) * im.h + y - y0);
            if (chi[e] < 0) continue;
            const std::uint8_t mio = m.grani[static_cast<std::size_t>(chi[e])].m;
            float v = tono[e];
            // i contorni: scuro dove finisce la figura, dove cambia il materiale, dove un pezzo passa davanti a un altro
            float cala = 1.0f, salto = 0;
            constexpr int DX[] = {1, 0, 0, -1}, DY[] = {0, 1, -1, 0};
            for (int d = 0; d < 4; ++d) {
                const int cx = x + DX[d], cy = y + DY[d];
                const std::size_t o = cx < 0 || cy < 0 || cx >= L || cy >= A ? e : static_cast<std::size_t>(cx * A + cy);
                if (o == e || chi[o] < 0) { cala = std::min(cala, 0.50f); continue; }
                if (m.grani[static_cast<std::size_t>(chi[o])].m != mio) cala = std::min(cala, d == 3 ? 0.86f : 0.74f);
                salto = std::max(salto, prof[e] - prof[o]);
            }
            v *= std::min(cala, salto > 3.0f ? 0.5f : salto > 1.3f ? 0.68f : 1.0f);
            mat[q] = mio, fine[q] = v, im.pix[q] = static_cast<std::uint8_t>(mio * 11 + std::lround(std::clamp(v, 0.0f, 1.0f) * 10));
        }
    // le copie ridotte per la lontananza: il materiale che c'è di più, col tono medio
    int w1 = im.w, h1 = im.h;
    for (std::size_t liv = 0; liv < 3 && w1 >= 4 && h1 >= 4; ++liv) {
        const int w2 = (w1 + 1) / 2, h2 = (h1 + 1) / 2;
        std::vector<std::uint8_t> mat2(static_cast<std::size_t>(w2 * h2), 255);
        std::vector<float> fine2(mat2.size(), 0);
        im.ridotta[liv].assign(mat2.size(), VUOTO), im.rw[liv] = w2, im.rh[liv] = h2;
        for (int x = 0; x < w2; ++x)
            for (int y = 0; y < h2; ++y) {
                int n = 0;
                std::uint8_t trovati[4];
                float somma = 0;
                for (int d = 0; d < 4; ++d) {
                    const int cx = 2 * x + (d & 1), cy = 2 * y + (d >> 1);
                    if (cx >= w1 || cy >= h1 || mat[static_cast<std::size_t>(cx * h1 + cy)] == 255) continue;
                    trovati[n++] = mat[static_cast<std::size_t>(cx * h1 + cy)], somma += fine[static_cast<std::size_t>(cx * h1 + cy)];
                }
                if (n < 2) continue;
                std::uint8_t scelto = trovati[0];
                for (int i = 1; i < n; ++i) if (std::count(trovati, trovati + n, trovati[i]) > std::count(trovati, trovati + n, scelto)) scelto = trovati[i];
                const std::size_t q = static_cast<std::size_t>(x * h2 + y);
                mat2[q] = scelto, fine2[q] = somma / static_cast<float>(n);
                im.ridotta[liv][q] = static_cast<std::uint8_t>(scelto * 11 + std::lround(std::clamp(fine2[q], 0.0f, 1.0f) * 10));
            }
        mat = std::move(mat2), fine = std::move(fine2), w1 = w2, h1 = h2;
    }
    if (im.rw[0] > 0)                                       // chi disegna vuole tutte e tre le copie o nessuna
        for (std::size_t liv = 1; liv < 3; ++liv) if (im.rw[liv] == 0) im.ridotta[liv] = im.ridotta[liv - 1], im.rw[liv] = im.rw[liv - 1], im.rh[liv] = im.rh[liv - 1];
    return im;
}

}  // namespace officina
