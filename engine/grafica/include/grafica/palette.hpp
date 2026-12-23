#pragma once
// La palette a 256 voci e le sue tabelle: luce colorata, somma per gli aloni, miscela per i vetri e le pozzanghere.
// L'indice 255 è riservato alla trasparenza e non compare mai sullo schermo.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace officina {

inline constexpr std::uint8_t VUOTO = 255;
using Rgb = std::array<std::uint8_t, 3>;

class Palette {
public:
    static Palette carica(const std::string& percorso);   // 768 byte RGB; lancia std::runtime_error
    void imposta(int i, Rgb c) { for (std::size_t k = 0; k < 3; ++k) dati_[3 * static_cast<std::size_t>(i) + k] = c[k]; }
    Rgb rgb(int i) const { const auto k = 3 * static_cast<std::size_t>(i); return {dati_[k], dati_[k + 1], dati_[k + 2]}; }
    std::uint32_t argb(int i) const { const Rgb c = rgb(i); return 0xff000000u | (std::uint32_t{c[0]} << 16) | (std::uint32_t{c[1]} << 8) | c[2]; }

private:
    std::array<std::uint8_t, 768> dati_{};
};

// Trova la voce più vicina a un colore, con la distanza di OKLab
class Vicino {
public:
    explicit Vicino(const Palette& p);
    std::uint8_t operator()(float r, float g, float b) const;    // componenti 0..255

private:
    std::array<float, 255> l_{}, a_{}, b_{};
};

class Tabelle {
public:
    static constexpr int TINTE = 24, LIVELLI = 64, NORMALE = 48;
    static const std::array<std::array<float, 3>, TINTE> LUCI;
    static int tinta(float r, float g, float b);                  // la tinta più vicina a quella luce

    void prepara(const Palette& p);
    // 256 voci: colore del materiale -> colore illuminato. `viva` lascia accese le parti chiare (neon, fuoco, spie)
    const std::uint8_t* luce(int tinta, int livello, bool viva = false) const {
        return (viva ? viva_ : luce_).data() + ((static_cast<std::size_t>(tinta) * LIVELLI + static_cast<std::size_t>(livello)) << 8);
    }
    std::uint8_t somma(std::uint8_t sotto, std::uint8_t sopra) const { return somma_[static_cast<std::size_t>(sotto) << 8 | sopra]; }
    std::uint8_t meta(std::uint8_t a, std::uint8_t b) const { return meta_[static_cast<std::size_t>(a) << 8 | b]; }
    std::uint8_t vicino(int r, int g, int b) const;               // colori dell'interfaccia

private:
    std::vector<std::uint8_t> luce_, viva_, somma_, meta_;
    Palette p_;
};

}  // namespace officina
