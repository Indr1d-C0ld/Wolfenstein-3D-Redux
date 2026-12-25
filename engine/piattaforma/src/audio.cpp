#include "piattaforma/audio.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace officina {

namespace { constexpr int FREQUENZA = 32000; }

bool Audio::leggi_wav(const std::string& file, std::vector<float>& campioni) {
    std::ifstream f(file, std::ios::binary);
    const std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 44 || std::memcmp(b.data(), "RIFF", 4) != 0) return false;
    for (std::size_t o = 12; o + 8 <= b.size();) {
        std::uint32_t n;
        std::memcpy(&n, &b[o + 4], 4);
        if (std::memcmp(&b[o], "data", 4) == 0) {
            n = static_cast<std::uint32_t>(std::min<std::size_t>(n, b.size() - o - 8)) / 2;
            campioni.resize(n);
            for (std::size_t i = 0; i < n; ++i) {
                std::int16_t v;
                std::memcpy(&v, &b[o + 8 + 2 * i], 2);
                campioni[i] = static_cast<float>(v) / 32768.0f;
            }
            return true;
        }
        o += 8 + n + (n & 1);
    }
    return false;
}

Audio::Audio(const std::string& cartella) : musica_(FREQUENZA) {
    if (std::filesystem::is_directory(cartella))
        for (const auto& e : std::filesystem::directory_iterator(cartella))
            if (e.path().extension() == ".wav") {
                std::vector<float> c;
                if (leggi_wav(e.path().string(), c)) suoni_[e.path().stem().string()] = std::move(c);
            }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    const SDL_AudioSpec s{SDL_AUDIO_F32, 2, FREQUENZA};
    flusso_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &s, [](void* io, SDL_AudioStream* f, int byte, int) {
        float buf[1024];
        while (byte > 0) {
            const int quadri = std::min<int>(512, (byte + 7) / 8);
            static_cast<Audio*>(io)->mescola(buf, quadri);
            SDL_PutAudioStreamData(f, buf, quadri * 8);
            byte -= quadri * 8;
        }
    }, this);
    if (flusso_) SDL_ResumeAudioStreamDevice(flusso_);
}

Audio::~Audio() { if (flusso_) SDL_DestroyAudioStream(flusso_); }

void Audio::livelli(const Livelli& v) { const std::lock_guard<std::mutex> l(m_); l_ = v; }
void Audio::sordina(bool si) { const std::lock_guard<std::mutex> l(m_); zitta_ = si; }
void Audio::musica(Brano b, int tensione) { const std::lock_guard<std::mutex> l(m_); musica_.suona(b), musica_.tensione(tensione); }
void Audio::zitto() { const std::lock_guard<std::mutex> l(m_); voci_.clear(); for (auto& [n, v] : anelli_) v.vs = v.vd = 0; }

void Audio::suona(const std::string& nome, float volume, float lato, float ovatta, float tono) { aggiungi(nome, volume * l_.menu, lato, ovatta, tono); }
void Audio::nel_mondo(const std::string& nome, float volume, float lato, float ovatta, float tono) { aggiungi(nome, volume * l_.effetti, lato * l_.larghezza, ovatta, tono); }

void Audio::aggiungi(const std::string& nome, float volume, float lato, float ovatta, float tono) {
    const auto it = suoni_.find(nome);
    if (it == suoni_.end() || volume < 0.004f) return;
    Voce v;
    v.c = &it->second, v.passo = tono;
    const float a = (std::clamp(lato, -1.0f, 1.0f) + 1.0f) * 0.785398f;
    v.s = volume * std::cos(a) * 1.3f, v.d = volume * std::sin(a) * 1.3f;
    v.taglio = 1.0f - 0.93f * std::clamp(ovatta, 0.0f, 1.0f);
    const std::lock_guard<std::mutex> l(m_);
    if (voci_.size() >= 40) voci_.erase(voci_.begin());
    voci_.push_back(v);
}

void Audio::continuo(const std::string& nome, float volume, float lato) {
    const auto it = suoni_.find(nome);
    if (it == suoni_.end()) return;
    volume *= l_.ambiente, lato *= l_.larghezza;
    const float a = (std::clamp(lato, -1.0f, 1.0f) + 1.0f) * 0.785398f;
    const std::lock_guard<std::mutex> l(m_);
    Voce& v = anelli_[nome];
    v.c = &it->second, v.anello = true, v.vs = volume * std::cos(a) * 1.3f, v.vd = volume * std::sin(a) * 1.3f;
}

void Audio::mescola(float* fuori, int quadri) {
    const std::lock_guard<std::mutex> l(m_);
    std::fill(fuori, fuori + quadri * 2, 0.0f);
    auto voce = [&](Voce& v) {
        const std::vector<float>& c = *v.c;
        for (int i = 0; i < quadri; ++i) {
            auto k = static_cast<std::size_t>(v.pos);
            if (k + 1 >= c.size()) {
                if (!v.anello) { v.pos = 1e18; return; }
                v.pos = 0, k = 0;
            }
            const float f = static_cast<float>(v.pos - static_cast<double>(k)), x = c[k] + (c[k + 1] - c[k]) * f;
            v.m1 += (x - v.m1) * v.taglio, v.m2 += (v.m1 - v.m2) * v.taglio;
            if (v.anello) v.s += (v.vs - v.s) * 0.0008f, v.d += (v.vd - v.d) * 0.0008f;
            fuori[2 * i] += v.m2 * v.s, fuori[2 * i + 1] += v.m2 * v.d;
            v.pos += v.passo;
        }
    };
    for (Voce& v : voci_) voce(v);
    for (auto& [n, v] : anelli_) voce(v);
    std::erase_if(voci_, [](const Voce& v) { return v.pos > 1e17; });
    if (l_.musica > 0) musica_.rendi(fuori, quadri, l_.musica);
    for (int i = 0; i < quadri; ++i) {                      // un freno morbido evita che gli spari insieme gracchino
        const float p = std::max(std::abs(fuori[2 * i]), std::abs(fuori[2 * i + 1])) * l_.tutto;
        porta_ += ((zitta_ ? 0.0f : 1.0f) - porta_) * 0.0006f;
        const float voluto = p > 0.9f ? 0.9f / p : 1.0f;
        freno_ += (voluto - freno_) * (voluto < freno_ ? 0.4f : 0.0004f);
        for (int k = 0; k < 2; ++k) fuori[2 * i + k] = std::clamp(fuori[2 * i + k] * l_.tutto * freno_ * porta_, -1.0f, 1.0f);
    }
}

}  // namespace officina
