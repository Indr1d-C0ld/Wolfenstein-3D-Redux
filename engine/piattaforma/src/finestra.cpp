#include "piattaforma/finestra.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "grafica/palette.hpp"
#include "grafica/tela.hpp"

namespace officina {

namespace {
[[noreturn]] void errore_sdl(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo) : argb_(static_cast<std::size_t>(LARGHEZZA_TELA) * ALTEZZA_TELA) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) errore_sdl("SDL_Init");
    finestra_ = SDL_CreateWindow(titolo.c_str(), LARGHEZZA_TELA, ALTEZZA_TELA, SDL_WINDOW_RESIZABLE);
    if (!finestra_) errore_sdl("SDL_CreateWindow");
    SDL_SetWindowMinimumSize(finestra_, LARGHEZZA_TELA / 2, ALTEZZA_TELA / 2);
    misura(0);
    renderer_ = SDL_CreateRenderer(finestra_, nullptr);
    if (!renderer_) errore_sdl("SDL_CreateRenderer");
    SDL_SetRenderVSync(renderer_, 1);
    trama_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGHEZZA_TELA, ALTEZZA_TELA);
    if (!trama_) errore_sdl("SDL_CreateTexture");
    SDL_SetTextureBlendMode(trama_, SDL_BLENDMODE_NONE);
}

Finestra::~Finestra() {
    for (SDL_Texture* t : {righe_, media_, trama_}) if (t) SDL_DestroyTexture(t);
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (finestra_) SDL_DestroyWindow(finestra_);
    SDL_Quit();
}

int Finestra::monitor() {
    int n = 0;
    SDL_free(SDL_GetDisplays(&n));
    return std::max(1, n);
}

void Finestra::misura(int grandezza) {
    int k = grandezza;
    SDL_Rect area{};
    if (k <= 0) k = SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(finestra_), &area) ? std::max(1, std::min(area.w / LARGHEZZA_TELA, area.h / ALTEZZA_TELA)) : 1;
    SDL_SetWindowSize(finestra_, LARGHEZZA_TELA * k, ALTEZZA_TELA * k);
}

void Finestra::regola(const Schermo& s) {
    if (s == ora_) return;
    const Schermo era = ora_;
    ora_ = s;
    if (s.monitor != era.monitor && s.monitor > 0) {        // si esce dallo schermo intero, si cambia schermo, si rientra
        int n = 0;
        SDL_DisplayID* v = SDL_GetDisplays(&n);
        if (v && s.monitor <= n) {
            if (era.intero) SDL_SetWindowFullscreen(finestra_, false), SDL_SyncWindow(finestra_);
            const int dove = static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(v[s.monitor - 1]));
            SDL_SetWindowPosition(finestra_, dove, dove), SDL_SyncWindow(finestra_);
            if (s.intero) SDL_SetWindowFullscreen(finestra_, true);
        }
        SDL_free(v);
    }
    if (s.intero != era.intero) SDL_SetWindowFullscreen(finestra_, s.intero);
    if (!s.intero && s.grandezza != era.grandezza) SDL_RestoreWindow(finestra_), misura(s.grandezza);
    if (s.sincrono != era.sincrono) SDL_SetRenderVSync(renderer_, s.sincrono ? 1 : 0);
    if (s.limite != era.limite) prossima_ = 0;
}

Riquadro Finestra::dove() const {
    int w = LARGHEZZA_TELA, h = ALTEZZA_TELA;
    SDL_GetRenderOutputSize(renderer_, &w, &h);
    return riquadro(ora_.riempi, std::max(1, w), std::max(1, h));
}

void Finestra::presenta(const Tela& t, const Palette& p) {
    std::uint32_t lut[256];
    for (int i = 0; i < 256; ++i) lut[i] = ritocca(p.argb(i), ora_);
    const std::uint8_t* src = t.dati();
    for (std::size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[src[i]];
    SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGHEZZA_TELA * 4);
    const Riquadro q = dove();
    const SDL_FRect r{q.x, q.y, q.w, q.h};
    const float kx = q.w / LARGHEZZA_TELA, ky = q.h / ALTEZZA_TELA;
    SDL_Texture* che = trama_;
    SDL_SetTextureScaleMode(trama_, ora_.pixel == Schermo::morbidi ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    if (ora_.pixel == Schermo::uniformi && (kx != std::floor(kx) || ky != std::floor(ky))) {
        // prima al multiplo intero appena sopra, poi giù alla misura giusta: si sfuma solo il confine fra un pixel e l'altro
        const int k = std::clamp(static_cast<int>(std::ceil(std::max(kx, ky))), 1, 8);
        if (k != media_k_) {
            if (media_) SDL_DestroyTexture(media_);
            media_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, LARGHEZZA_TELA * k, ALTEZZA_TELA * k), media_k_ = k;
            if (media_) SDL_SetTextureScaleMode(media_, SDL_SCALEMODE_LINEAR), SDL_SetTextureBlendMode(media_, SDL_BLENDMODE_NONE);
        }
        if (media_ && SDL_SetRenderTarget(renderer_, media_)) SDL_RenderTexture(renderer_, trama_, nullptr, nullptr), SDL_SetRenderTarget(renderer_, nullptr), che = media_;
    }
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderTexture(renderer_, che, nullptr, &r);
    if (ora_.righe > 0 && ky >= 1.9f) {                     // metà di ogni riga della tela resta in ombra
        const int alta = static_cast<int>(q.h);
        if (alta != righe_h_ || ora_.righe != righe_f_) {
            if (righe_) SDL_DestroyTexture(righe_);
            righe_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, alta), righe_h_ = alta, righe_f_ = ora_.righe;
            std::vector<std::uint32_t> v(static_cast<std::size_t>(alta));
            const float forte = 34.0f * static_cast<float>(ora_.righe);
            for (int y = 0; y < alta; ++y) {
                const float u = (static_cast<float>(y) + 0.5f) / ky, f = u - std::floor(u);
                v[static_cast<std::size_t>(y)] = static_cast<std::uint32_t>(f > 0.5f ? forte : 0.0f) << 24;
            }
            if (righe_) SDL_UpdateTexture(righe_, nullptr, v.data(), 4), SDL_SetTextureBlendMode(righe_, SDL_BLENDMODE_BLEND), SDL_SetTextureScaleMode(righe_, SDL_SCALEMODE_NEAREST);
        }
        if (righe_) SDL_RenderTexture(renderer_, righe_, nullptr, &r);
    }
    if (ora_.limite > 0) {
        const double adesso = secondi(), passo = 1.0 / ora_.limite;
        if (prossima_ > adesso) SDL_DelayPrecise(static_cast<Uint64>((prossima_ - adesso) * 1e9));
        prossima_ = std::max(prossima_, adesso - passo) + passo;
    }
    SDL_RenderPresent(renderer_);
}

void Finestra::mouse(float& x, float& y) const {
    float a = 0, b = 0;
    int w = 1, h = 1;
    SDL_GetMouseState(&a, &b), SDL_GetWindowSize(finestra_, &w, &h);
    int pw = w, ph = h;
    SDL_GetRenderOutputSize(renderer_, &pw, &ph);           // punti dello schermo, che possono essere più fitti di quelli della finestra
    const Riquadro q = dove();
    x = (a * static_cast<float>(pw) / static_cast<float>(std::max(1, w)) - q.x) * LARGHEZZA_TELA / std::max(1.0f, q.w);
    y = (b * static_cast<float>(ph) / static_cast<float>(std::max(1, h)) - q.y) * ALTEZZA_TELA / std::max(1.0f, q.h);
}
void Finestra::converti(SDL_Event& e) const {
    if (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN && e.type != SDL_EVENT_MOUSE_BUTTON_UP) return;
    int w = 1, h = 1, pw = 1, ph = 1;
    SDL_GetWindowSize(finestra_, &w, &h), SDL_GetRenderOutputSize(renderer_, &pw, &ph);
    const Riquadro q = dove();
    e.button.x = (e.button.x * static_cast<float>(pw) / static_cast<float>(std::max(1, w)) - q.x) * LARGHEZZA_TELA / std::max(1.0f, q.w);
    e.button.y = (e.button.y * static_cast<float>(ph) / static_cast<float>(std::max(1, h)) - q.y) * ALTEZZA_TELA / std::max(1.0f, q.h);
}
void Finestra::scrittura(bool si) {
    if (si == SDL_TextInputActive(finestra_)) return;
    if (si) SDL_StartTextInput(finestra_); else SDL_StopTextInput(finestra_);
}

double Finestra::secondi() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

}  // namespace officina
