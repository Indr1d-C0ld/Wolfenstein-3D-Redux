#pragma once
// PNG, quanto basta alle mod: si leggono tutti quelli non interlacciati, si scrivono a colori pieni. Nessuna dipendenza.
#include <cstdint>
#include <string>
#include <vector>

namespace officina {

struct Png { int w = 0, h = 0; std::vector<std::uint8_t> rgba; };      // per righe, quattro byte a punto

inline constexpr int PNG_LATO = 2048;                       // più grande di così non serve a niente, e il file è sospetto
Png leggi_png(const std::vector<std::uint8_t>& b);          // lancia std::runtime_error con il motivo, detto a chi l'ha disegnato
std::vector<std::uint8_t> scrivi_png(const Png& p);

}  // namespace officina
