#pragma once
// Finestra SDL3: presenta la tela 960x540 a multipli interi, senza filtri. Ripresa da Prizrak.

#include <cstdint>
#include <string>
#include <vector>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

namespace officina {

class Tela;
class Palette;

class Finestra {
public:
    explicit Finestra(const std::string& titolo);   // la più grande finestra intera che sta nello schermo; lancia std::runtime_error
    ~Finestra();
    Finestra(const Finestra&) = delete;
    Finestra& operator=(const Finestra&) = delete;

    void presenta(const Tela& t, const Palette& p);
    void schermo_intero();                          // alterna
    static double secondi();                        // orologio monotono

private:
    SDL_Window* finestra_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* trama_ = nullptr;
    bool intero_ = false;
    std::vector<std::uint32_t> argb_;
};

}  // namespace officina
