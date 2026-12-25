#include "grafica/png.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace officina {

namespace {
constexpr std::uint16_t LB[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, LX[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
[[noreturn]] void guaio(const char* s) { throw std::runtime_error(s); }

// Il flusso compresso (RFC 1950 e 1951). `quanti` è il limite: un file guasto o malizioso non può crescere oltre
class Gonfia {
public:
    Gonfia(const std::vector<std::uint8_t>& b, std::size_t quanti) : b_(b), quanti_(quanti) {}
    std::vector<std::uint8_t> fai() {
        if (b_.size() < 6 || (b_[0] & 15) != 8 || (b_[0] * 256 + b_[1]) % 31 || (b_[1] & 32)) guaio("i dati compressi non sono validi");
        o_ = 2, fuori_.reserve(quanti_);
        for (bool ultimo = false; !ultimo && fuori_.size() < quanti_;) {
            ultimo = bit(1);
            switch (bit(2)) {
                case 0: copiato(); break;
                case 1: fisso(); break;
                case 2: dinamico(); break;
                default: guaio("i dati compressi sono guasti");
            }
        }
        if (fuori_.size() < quanti_) guaio("l'immagine è troncata");
        return std::move(fuori_);
    }

private:
    struct Codice { std::array<std::uint16_t, 16> conta{}; std::array<std::uint16_t, 288> chi{}; };
    int bit(int n) {
        while (n_ < n) { if (o_ >= b_.size()) guaio("il file è troncato"); acc_ |= std::uint32_t{b_[o_++]} << n_, n_ += 8; }
        const int v = static_cast<int>(acc_ & ((1u << n) - 1u));
        acc_ >>= n, n_ -= n;
        return v;
    }
    static Codice costruisci(const std::uint8_t* lungo, std::size_t n) {
        Codice c;
        for (std::size_t i = 0; i < n; ++i) ++c.conta[lungo[i]];
        c.conta[0] = 0;
        int resta = 1;
        for (std::size_t l = 1; l < 16; ++l) if ((resta = resta * 2 - c.conta[l]) < 0) guaio("i dati compressi sono guasti");
        std::array<std::uint16_t, 16> da{};
        for (std::size_t l = 1; l < 15; ++l) da[l + 1] = static_cast<std::uint16_t>(da[l] + c.conta[l]);
        for (std::size_t i = 0; i < n; ++i) if (lungo[i]) c.chi[da[lungo[i]]++] = static_cast<std::uint16_t>(i);
        return c;
    }
    int simbolo(const Codice& c) {
        int codice = 0, primo = 0, indice = 0;
        for (std::size_t l = 1; l < 16; ++l) {
            codice |= bit(1);
            const int q = c.conta[l];
            if (codice - q < primo) return c.chi[static_cast<std::size_t>(indice + codice - primo)];
            indice += q, primo = (primo + q) << 1, codice <<= 1;
        }
        guaio("i dati compressi sono guasti");
    }
    void metti(std::uint8_t v) { if (fuori_.size() < quanti_) fuori_.push_back(v); }
    void copiato() {
        acc_ = 0, n_ = 0;
        if (o_ + 4 > b_.size()) guaio("il file è troncato");
        const unsigned n = b_[o_] | b_[o_ + 1] << 8, m = b_[o_ + 2] | b_[o_ + 3] << 8;
        o_ += 4;
        if ((n ^ 0xffffu) != m || o_ + n > b_.size()) guaio("i dati compressi sono guasti");
        for (unsigned i = 0; i < n; ++i) metti(b_[o_++]);
    }
    void fisso() {
        std::array<std::uint8_t, 288> l{};
        for (std::size_t i = 0; i < 288; ++i) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        std::array<std::uint8_t, 30> d{};
        d.fill(5);
        corpo(costruisci(l.data(), 288), costruisci(d.data(), 30));
    }
    void dinamico() {
        const std::size_t nl = static_cast<std::size_t>(bit(5)) + 257, nd = static_cast<std::size_t>(bit(5)) + 1, nc = static_cast<std::size_t>(bit(4)) + 4;
        if (nl > 286 || nd > 30) guaio("i dati compressi sono guasti");
        constexpr std::uint8_t ORDINE[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        std::array<std::uint8_t, 320> l{};
        for (std::size_t i = 0; i < nc; ++i) l[ORDINE[i]] = static_cast<std::uint8_t>(bit(3));
        const Codice c = costruisci(l.data(), 19);
        l.fill(0);
        for (std::size_t i = 0; i < nl + nd;) {
            const int s = simbolo(c);
            if (s < 16) { l[i++] = static_cast<std::uint8_t>(s); continue; }
            if (s == 16 && i == 0) guaio("i dati compressi sono guasti");
            const std::uint8_t v = s == 16 ? l[i - 1] : std::uint8_t{0};
            const std::size_t volte = static_cast<std::size_t>(s == 16 ? 3 + bit(2) : s == 17 ? 3 + bit(3) : 11 + bit(7));
            if (i + volte > nl + nd) guaio("i dati compressi sono guasti");
            for (std::size_t k = 0; k < volte; ++k) l[i++] = v;
        }
        corpo(costruisci(l.data(), nl), costruisci(l.data() + nl, nd));
    }
    void corpo(const Codice& cl, const Codice& cd) {
        constexpr std::uint16_t DB[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577}, DX[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        while (fuori_.size() < quanti_) {
            const int s = simbolo(cl);
            if (s < 256) { metti(static_cast<std::uint8_t>(s)); continue; }
            if (s == 256) return;
            if (s > 285) guaio("i dati compressi sono guasti");
            const auto k = static_cast<std::size_t>(s - 257);
            const int lungo = LB[k] + bit(LX[k]), d = simbolo(cd);
            if (d > 29) guaio("i dati compressi sono guasti");
            const std::size_t dietro = static_cast<std::size_t>(DB[d] + bit(DX[d]));
            if (dietro > fuori_.size()) guaio("i dati compressi sono guasti");
            for (int i = 0; i < lungo && fuori_.size() < quanti_; ++i) fuori_.push_back(fuori_[fuori_.size() - dietro]);
        }
    }
    const std::vector<std::uint8_t>& b_;
    std::vector<std::uint8_t> fuori_;
    std::size_t quanti_, o_ = 0;
    std::uint32_t acc_ = 0;
    int n_ = 0;
};
constexpr std::uint8_t FIRMA[8] = {137, 80, 78, 71, 13, 10, 26, 10};
}  // namespace

Png leggi_png(const std::vector<std::uint8_t>& b) {
    if (b.size() < 33 || std::memcmp(b.data(), FIRMA, 8) != 0) guaio("non è un PNG");
    auto quattro = [&](std::size_t o) { return std::uint32_t{b[o]} << 24 | std::uint32_t{b[o + 1]} << 16 | std::uint32_t{b[o + 2]} << 8 | b[o + 3]; };
    Png p;
    int fondo = 0, tipo = -1;
    std::vector<std::uint8_t> dati, pal, alfa;
    for (std::size_t o = 8; o + 12 <= b.size();) {
        const std::size_t n = quattro(o), q = o + 8;
        if (n > b.size() - o - 12) guaio("il file è troncato");
        const std::string che(reinterpret_cast<const char*>(&b[o + 4]), 4);
        const auto da = b.begin() + static_cast<std::ptrdiff_t>(q), a = da + static_cast<std::ptrdiff_t>(n);
        if (che == "IHDR") {
            if (n != 13) guaio("l'intestazione è guasta");
            const std::uint32_t w = quattro(q), h = quattro(q + 4);
            if (!w || !h || w > PNG_LATO || h > PNG_LATO) guaio("le misure devono stare fra 1 e 2048 punti");
            p.w = static_cast<int>(w), p.h = static_cast<int>(h), fondo = b[q + 8], tipo = b[q + 9];
            if (b[q + 12]) guaio("è interlacciato: salvalo senza interlacciamento");
        } else if (che == "PLTE") pal.assign(da, a);
        else if (che == "tRNS") alfa.assign(da, a);
        else if (che == "IDAT") dati.insert(dati.end(), da, a);
        else if (che == "IEND") break;
        o += 12 + n;
    }
    const int canali = tipo == 0 || tipo == 3 ? 1 : tipo == 2 ? 3 : tipo == 4 ? 2 : tipo == 6 ? 4 : 0;
    if (!p.w || !canali || !(fondo == 8 || (fondo == 16 && tipo != 3) || (canali == 1 && (fondo == 1 || fondo == 2 || fondo == 4)))) guaio("è di un tipo che non conosco");
    if (tipo == 3 && pal.size() < 3) guaio("manca la sua tavolozza");
    const auto riga = (static_cast<std::size_t>(p.w) * static_cast<std::size_t>(canali * fondo) + 7) / 8, passo = std::max<std::size_t>(1, static_cast<std::size_t>(canali * fondo) / 8), alto = static_cast<std::size_t>(p.h);
    std::vector<std::uint8_t> v = Gonfia(dati, (riga + 1) * alto).fai();
    for (std::size_t y = 0; y < alto; ++y) {
        std::uint8_t* r = &v[y * (riga + 1) + 1];
        const std::uint8_t* su = y ? r - riga - 1 : nullptr;
        const int filtro = r[-1];
        if (filtro > 4) guaio("i dati compressi sono guasti");
        for (std::size_t x = 0; x < riga; ++x) {
            const int s = x >= passo ? r[x - passo] : 0, u = su ? su[x] : 0, d = su && x >= passo ? su[x - passo] : 0;
            const int e = s + u - d, ds = std::abs(e - s), du = std::abs(e - u), dd = std::abs(e - d);
            r[x] = static_cast<std::uint8_t>(r[x] + (filtro == 1 ? s : filtro == 2 ? u : filtro == 3 ? (s + u) / 2 : filtro == 4 ? (ds <= du && ds <= dd ? s : du <= dd ? u : d) : 0));
        }
    }
    p.rgba.resize(static_cast<std::size_t>(p.w) * alto * 4);
    const std::size_t byte = fondo == 16 ? 2 : 1;           // dei sedici bit bastano i primi otto
    for (std::size_t y = 0; y < alto; ++y)
        for (std::size_t x = 0; x < static_cast<std::size_t>(p.w); ++x) {
            const std::uint8_t* r = &v[y * (riga + 1) + 1];
            std::uint8_t* f = &p.rgba[(y * static_cast<std::size_t>(p.w) + x) * 4];
            if (canali == 1) {
                const auto k = static_cast<std::size_t>(fondo);
                const int g = fondo >= 8 ? r[x * byte] : r[x * k / 8] >> (8 - k - x * k % 8) & ((1 << k) - 1);
                if (tipo == 3) {
                    const auto i = static_cast<std::size_t>(g);
                    if (3 * i + 2 >= pal.size()) guaio("usa colori che la sua tavolozza non ha");
                    f[0] = pal[3 * i], f[1] = pal[3 * i + 1], f[2] = pal[3 * i + 2], f[3] = i < alfa.size() ? alfa[i] : 255;
                } else {
                    f[0] = f[1] = f[2] = static_cast<std::uint8_t>(fondo >= 8 ? g : g * 255 / ((1 << k) - 1));
                    f[3] = alfa.size() >= 2 && g == (fondo == 16 ? alfa[0] : alfa[1]) ? 0 : 255;
                }
                continue;
            }
            const std::uint8_t* q = r + x * static_cast<std::size_t>(canali) * byte;
            for (std::size_t c = 0; c < 3; ++c) f[c] = q[canali == 2 ? 0 : c * byte];
            f[3] = canali == 2 || canali == 4 ? q[static_cast<std::size_t>(canali - 1) * byte] : 255;
            if (tipo == 2 && alfa.size() >= 6 && f[0] == alfa[fondo == 16 ? 0 : 1] && f[1] == alfa[fondo == 16 ? 2 : 3] && f[2] == alfa[fondo == 16 ? 4 : 5]) f[3] = 0;
        }
    return p;
}

std::vector<std::uint8_t> scrivi_png(const Png& p) {
    std::vector<std::uint8_t> b(FIRMA, FIRMA + 8), v;
    auto quattro = [](std::vector<std::uint8_t>& d, std::uint32_t n) { for (int k = 24; k >= 0; k -= 8) d.push_back(static_cast<std::uint8_t>(n >> k)); };
    auto pezzo = [&](const char* che, const std::vector<std::uint8_t>& d) {
        quattro(b, static_cast<std::uint32_t>(d.size()));
        const std::size_t da = b.size();
        b.insert(b.end(), che, che + 4), b.insert(b.end(), d.begin(), d.end());
        std::uint32_t c = 0xffffffffu;
        for (std::size_t i = da; i < b.size(); ++i) { c ^= b[i]; for (int k = 0; k < 8; ++k) c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0u); }
        quattro(b, ~c);
    };
    std::vector<std::uint8_t> testa;
    quattro(testa, static_cast<std::uint32_t>(p.w)), quattro(testa, static_cast<std::uint32_t>(p.h));
    for (int k : {8, 6, 0, 0, 0}) testa.push_back(static_cast<std::uint8_t>(k));
    pezzo("IHDR", testa);
    const std::size_t riga = static_cast<std::size_t>(p.w) * 4;
    for (std::size_t y = 0; y < static_cast<std::size_t>(p.h); ++y) v.push_back(0), v.insert(v.end(), p.rgba.begin() + static_cast<std::ptrdiff_t>(y * riga), p.rgba.begin() + static_cast<std::ptrdiff_t>((y + 1) * riga));
    // codici fissi e due sole distanze, il punto a fianco e la riga sopra: semplice, e basta per i fondi vuoti e le tinte piatte
    std::vector<std::uint8_t> z{0x78, 0x01};
    std::uint32_t acc = 0;
    int quanti = 0;
    auto bit = [&](std::uint32_t c, int n) { acc |= c << quanti, quanti += n; while (quanti >= 8) z.push_back(static_cast<std::uint8_t>(acc)), acc >>= 8, quanti -= 8; };
    auto rovescio = [&](std::uint32_t c, int n) { std::uint32_t q = 0; for (int k = 0; k < n; ++k) q |= (c >> k & 1) << (n - 1 - k); bit(q, n); };
    auto simbolo = [&](std::uint32_t s) { if (s < 144) rovescio(48 + s, 8); else if (s < 256) rovescio(400 + s - 144, 9); else if (s < 280) rovescio(s - 256, 7); else rovescio(192 + s - 280, 8); };
    auto distanza = [&](std::uint32_t d) {
        if (d < 5) return rovescio(d - 1, 5);
        const int l = std::bit_width(d - 1) - 2;             // da 5 in su: due codici per ogni raddoppio
        rovescio(static_cast<std::uint32_t>(2 * l + 2) + ((d - 1) >> l & 1), 5), bit((d - 1) & ((1u << l) - 1), l);
    };
    bit(1, 1), bit(1, 2);
    for (std::size_t o = 0; o < v.size();) {
        std::size_t lungo = 0, dove = 0;
        for (const std::size_t d : {std::size_t{4}, riga + 1}) {
            std::size_t n = 0;
            while (d <= o && n < 258 && o + n < v.size() && v[o + n] == v[o + n - d]) ++n;
            if (n > lungo) lungo = n, dove = d;
        }
        if (lungo < 4) { simbolo(v[o++]); continue; }
        std::size_t k = 28;
        while (LB[k] > lungo) --k;
        if (k == 28 && lungo < 258) k = 27;
        simbolo(257 + static_cast<std::uint32_t>(k)), bit(static_cast<std::uint32_t>(lungo - LB[k]), LX[k]), distanza(static_cast<std::uint32_t>(dove)), o += lungo;
    }
    simbolo(256), bit(0, 7);
    std::uint32_t s1 = 1, s2 = 0;
    for (const std::uint8_t q : v) s1 = (s1 + q) % 65521, s2 = (s2 + s1) % 65521;
    quattro(z, s2 << 16 | s1), pezzo("IDAT", z), pezzo("IEND", {});
    return b;
}

}  // namespace officina
