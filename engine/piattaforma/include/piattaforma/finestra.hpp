#pragma once
// Finestra SDL3: presenta la tela 960x540 quanto grande si vuole, con i pixel netti. Ripresa da Prizrak.

#include <cstdint>
#include <string>
#include <vector>

#include "grafica/schermo.hpp"

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
union SDL_Event;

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
    void regola(const Schermo& s);                  // cambia solo ciò che è diverso
    const Schermo& schermo() const { return ora_; }
    static int monitor();                           // quanti ce ne sono
    void converti(SDL_Event& e) const;              // le coordinate del mouse diventano punti della tela
    void mouse(float& x, float& y) const;           // dov'è adesso, in punti della tela
    void scrittura(bool si);                        // chiede al sistema i caratteri battuti
    static double secondi();                        // orologio monotono

private:
    SDL_Window* finestra_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* trama_ = nullptr;
    SDL_Texture *media_ = nullptr, *righe_ = nullptr;       // la tela a un multiplo intero; le righe del tubo
    int media_k_ = 0, righe_h_ = 0, righe_f_ = 0;
    Schermo ora_;
    double prossima_ = 0;                           // quando tocca all'immagine seguente, se c'è un limite
    std::vector<std::uint32_t> argb_;
    Riquadro dove() const;
    void misura(int grandezza);
};

}  // namespace officina
