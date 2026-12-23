#pragma once
// Tela unica 960x540 a 256 colori indicizzati. Tutto il disegno avviene qui; la piattaforma converte
// gli indici con la palette solo al momento di presentare. Ripresa da Prizrak e melchior-688.

#include <cstdint>
#include <string>
#include <vector>

namespace officina {

inline constexpr int LARGHEZZA_TELA = 960;
inline constexpr int ALTEZZA_TELA = 540;

struct Rettangolo {
    int x = 0, y = 0, w = 0, h = 0;
};

class Palette;

class Tela {
public:
    Tela(int w = LARGHEZZA_TELA, int h = ALTEZZA_TELA);

    int larghezza() const { return w_; }
    int altezza() const { return h_; }
    const std::uint8_t* dati() const { return pix_.data(); }
    std::uint8_t* dati() { return pix_.data(); }
    std::uint8_t at(int x, int y) const { return pix_[static_cast<std::size_t>(y) * w_ + x]; }

    void imposta_ritaglio(Rettangolo r);   // il disegno è limitato a questo rettangolo
    void togli_ritaglio();
    const Rettangolo& ritaglio() const { return rit_; }
    // Riga y per i cicli di disegno veloci: chi scrive resta dentro ritaglio() da solo.
    std::uint8_t* riga(int y) { return pix_.data() + static_cast<std::size_t>(y) * w_; }

    void riempi(std::uint8_t c);
    void pixel(int x, int y, std::uint8_t c);
    void rettangolo_pieno(int x, int y, int w, int h, std::uint8_t c);
    void cornice(int x, int y, int w, int h, std::uint8_t c);
    void linea_orizzontale(int x0, int x1, int y, std::uint8_t c);
    void linea_verticale(int x, int y0, int y1, std::uint8_t c);
    void linea(int x0, int y0, int x1, int y1, std::uint8_t c);   // Bresenham

    // Istantanea BMP a 8 bit con la palette indicata (verifiche senza finestra).
    void salva_bmp(const std::string& percorso, const Palette& pal) const;

private:
    int w_, h_;
    Rettangolo rit_;
    std::vector<std::uint8_t> pix_;
};

}  // namespace officina
