#pragma once
// I sette segni degli incarichi, sette pixel per lato: gli stessi in gioco, sulla mappa della notte e nei menu
#include <array>
#include <cstdint>

#include "grafica/tela.hpp"
#include "nucleo/mappa.hpp"

namespace officina {

inline void segno(Tela& t, Incarico i, int x, int y, int k, std::uint8_t c) {
    constexpr std::array<std::array<const char*, 7>, static_cast<std::size_t>(Incarico::QUANTI)> S{{
        {".......", ".......", ".......", ".......", ".......", ".......", "......."},
        {".X...X.", "X..X..X", "X.XXX.X", "X..X..X", ".X.X.X.", "...X...", "..XXX.."},       // l'antenna e le sue onde
        {"XXXXX..", "X...XX.", "X.X..X.", "X....X.", "X.XX.X.", "X....X.", "XXXXXX."},       // un foglio scritto
        {"X..X..X", ".X.X.X.", "..XXX..", "XXXXXXX", "..XXX..", ".X.X.X.", "X..X..X"},       // lo scoppio
        {"..XXX..", "..XXX..", "...X...", ".XXXXX.", "X.XXX.X", "..X.X..", "..X.X.."},       // un uomo
        {"XXXXXXX", "XX...XX", "X.X.X.X", "X..X..X", "X.....X", "X.....X", "XXXXXXX"},       // la busta
        {"...XX..", "..XX...", ".XX....", "XXXXX..", "..XX...", ".XX....", ".X....."},       // la corrente
        {"..XXX..", "...X...", "..X.X..", "..X.X..", ".X...X.", "XXXXXXX", ".XXXXX."}}};     // l'ampolla
    const auto& s = S[static_cast<std::size_t>(i)];
    for (int b = 0; b < 7; ++b)
        for (int a = 0; a < 7; ++a)
            if (s[static_cast<std::size_t>(b)][a] == 'X') t.rettangolo_pieno(x + a * k, y + b * k, k, k, c);
}

}  // namespace officina
