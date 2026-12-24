#include "piattaforma/finestra.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <stdexcept>

#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

namespace officina {

namespace {
[[noreturn]] void errore_sdl(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo) : argb_(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) errore_sdl("SDL_Init");
    int scala = 1;
    SDL_Rect area{};
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) scala = std::max(1, std::min(area.w / LARGHEZZA_TELA, area.h / ALTEZZA_TELA));
    finestra_ = SDL_CreateWindow(titolo.c_str(), LARGHEZZA_TELA * scala, ALTEZZA_TELA * scala, SDL_WINDOW_RESIZABLE);
    if (!finestra_) errore_sdl("SDL_CreateWindow");
    renderer_ = SDL_CreateRenderer(finestra_, nullptr);
    if (!renderer_) errore_sdl("SDL_CreateRenderer");
    SDL_SetRenderVSync(renderer_, 1);
    if (!SDL_SetRenderLogicalPresentation(renderer_, LARGHEZZA_TELA, ALTEZZA_TELA, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) errore_sdl("SDL_SetRenderLogicalPresentation");
    trama_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGHEZZA_TELA, ALTEZZA_TELA);
    if (!trama_) errore_sdl("SDL_CreateTexture");
    SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}

Finestra::~Finestra() {
    if (trama_) SDL_DestroyTexture(trama_);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (finestra_) SDL_DestroyWindow(finestra_);
    SDL_Quit();
}

void Finestra::presenta(const Tela& t, const Palette& p) {
    std::uint32_t lut[256];
    for (int i = 0; i < 256; ++i) lut[i] = p.argb(i);
    const std::uint8_t* src = t.dati();
    for (std::size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[src[i]];
    SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGHEZZA_TELA * 4);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderTexture(renderer_, trama_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);
}

void Finestra::schermo_intero() {
    intero_ = !intero_;
    SDL_SetWindowFullscreen(finestra_, intero_);
}

void Finestra::converti(SDL_Event& e) const { SDL_ConvertEventToRenderCoordinates(renderer_, &e); }
void Finestra::mouse(float& x, float& y) const {
    float a = 0, b = 0;
    SDL_GetMouseState(&a, &b), SDL_RenderCoordinatesFromWindow(renderer_, a, b, &x, &y);
}
void Finestra::scrittura(bool si) {
    if (si == SDL_TextInputActive(finestra_)) return;
    if (si) SDL_StartTextInput(finestra_); else SDL_StopTextInput(finestra_);
}

double Finestra::secondi() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

}  // namespace officina
