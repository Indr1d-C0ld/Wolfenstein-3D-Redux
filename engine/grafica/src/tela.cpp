#include "grafica/tela.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

#include "grafica/palette.hpp"

namespace officina {

Tela::Tela(int w, int h) : w_(w), h_(h), rit_{0, 0, w, h}, pix_(static_cast<std::size_t>(w) * h, 0) {}

void Tela::imposta_ritaglio(Rettangolo r) {
    const int x0 = std::clamp(r.x, 0, w_), y0 = std::clamp(r.y, 0, h_);
    const int x1 = std::clamp(r.x + r.w, 0, w_), y1 = std::clamp(r.y + r.h, 0, h_);
    rit_ = {x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0)};
}

void Tela::togli_ritaglio() { rit_ = {0, 0, w_, h_}; }

void Tela::riempi(std::uint8_t c) { std::fill(pix_.begin(), pix_.end(), c); }

void Tela::pixel(int x, int y, std::uint8_t c) {
    if (x < rit_.x || y < rit_.y || x >= rit_.x + rit_.w || y >= rit_.y + rit_.h) return;
    pix_[static_cast<std::size_t>(y) * w_ + x] = c;
}

void Tela::rettangolo_pieno(int x, int y, int w, int h, std::uint8_t c) {
    const int x0 = std::max(x, rit_.x), y0 = std::max(y, rit_.y);
    const int x1 = std::min(x + w, rit_.x + rit_.w), y1 = std::min(y + h, rit_.y + rit_.h);
    for (int yy = y0; yy < y1; ++yy) std::fill(riga(yy) + x0, riga(yy) + std::max(x0, x1), c);
}

void Tela::cornice(int x, int y, int w, int h, std::uint8_t c) {
    linea_orizzontale(x, x + w - 1, y, c);
    linea_orizzontale(x, x + w - 1, y + h - 1, c);
    linea_verticale(x, y, y + h - 1, c);
    linea_verticale(x + w - 1, y, y + h - 1, c);
}

void Tela::linea_orizzontale(int x0, int x1, int y, std::uint8_t c) {
    if (x0 > x1) std::swap(x0, x1);
    rettangolo_pieno(x0, y, x1 - x0 + 1, 1, c);
}

void Tela::linea_verticale(int x, int y0, int y1, std::uint8_t c) {
    if (y0 > y1) std::swap(y0, y1);
    rettangolo_pieno(x, y0, 1, y1 - y0 + 1, c);
}

void Tela::linea(int x0, int y0, int x1, int y1, std::uint8_t c) {
    const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void Tela::salva_bmp(const std::string& percorso, const Palette& pal) const {
    std::ofstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile scrivere " + percorso);
    const int riga = (w_ + 3) & ~3;
    const std::uint32_t dati = static_cast<std::uint32_t>(riga) * static_cast<std::uint32_t>(h_);
    const std::uint32_t inizio = 14 + 40 + 1024;
    auto u16 = [&f](std::uint16_t v) { f.put(static_cast<char>(v & 0xff)); f.put(static_cast<char>(v >> 8)); };
    auto u32 = [&u16](std::uint32_t v) { u16(static_cast<std::uint16_t>(v & 0xffff)); u16(static_cast<std::uint16_t>(v >> 16)); };
    f.write("BM", 2); u32(inizio + dati); u32(0); u32(inizio);
    u32(40); u32(static_cast<std::uint32_t>(w_)); u32(static_cast<std::uint32_t>(h_)); u16(1); u16(8);
    u32(0); u32(dati); u32(2835); u32(2835); u32(256); u32(0);
    for (int i = 0; i < 256; ++i) {
        const auto c = pal.rgb(i);
        f.put(static_cast<char>(c[2])); f.put(static_cast<char>(c[1])); f.put(static_cast<char>(c[0])); f.put(0);
    }
    std::vector<char> buf(static_cast<std::size_t>(riga), 0);
    for (int y = h_ - 1; y >= 0; --y) {   // il BMP parte dalla riga in basso
        std::copy_n(pix_.begin() + static_cast<std::ptrdiff_t>(y) * w_, w_, buf.begin());
        f.write(buf.data(), riga);
    }
}

}  // namespace officina
