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
    std::error_code e;
    if (const auto n = std::filesystem::file_size(file, e); e || n > (32u << 20)) return false;
    std::ifstream f(file, std::ios::binary);
    const std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 44 || std::memcmp(b.data(), "RIFF", 4) != 0) return false;
    std::uint16_t formato = 1, voci = 1, bit = 16;
    std::uint32_t frequenza = FREQUENZA;
    for (std::size_t o = 12; o + 8 <= b.size();) {
        std::uint32_t n;
        std::memcpy(&n, &b[o + 4], 4);
        if (std::memcmp(&b[o], "fmt ", 4) == 0 && n >= 16 && o + 24 <= b.size()) std::memcpy(&formato, &b[o + 8], 2), std::memcpy(&voci, &b[o + 10], 2), std::memcpy(&frequenza, &b[o + 12], 4), std::memcpy(&bit, &b[o + 22], 2);
        if (std::memcmp(&b[o], "data", 4) == 0) {
            if ((formato != 1 && formato != 0xfffe) || bit != 16 || voci < 1 || voci > 2 || frequenza < 4000 || frequenza > 192000) return false;
            const std::size_t quadri = std::min<std::size_t>(n, b.size() - o - 8) / 2 / voci;
            std::vector<float> v(quadri);
            for (std::size_t i = 0; i < quadri; ++i)
                for (std::size_t k = 0; k < voci; ++k) {
                    std::int16_t q;
                    std::memcpy(&q, &b[o + 8 + 2 * (i * voci + k)], 2);
                    v[i] += static_cast<float>(q) / 32768.0f / static_cast<float>(voci);
                }
            if (frequenza != static_cast<std::uint32_t>(FREQUENZA) && quadri > 1) {      // fra un campione e l'altro si va dritti
                const double passo = static_cast<double>(frequenza) / FREQUENZA;
                std::vector<float> d(static_cast<std::size_t>(static_cast<double>(quadri - 1) / passo) + 1);
                for (std::size_t i = 0; i < d.size(); ++i) {
                    const double u = static_cast<double>(i) * passo;
                    const std::size_t k = std::min(static_cast<std::size_t>(u), quadri - 2);
                    d[i] = v[k] + (v[k + 1] - v[k]) * static_cast<float>(u - static_cast<double>(k));
                }
                v = std::move(d);
            }
            campioni = std::move(v);
            return true;
        }
        o += 8 + static_cast<std::size_t>(n) + (n & 1);
    }
    return false;
}

std::vector<std::pair<std::string, std::string>> Audio::copri(const std::map<std::string, std::string>& suoi) {
    std::vector<std::pair<std::string, std::string>> guai;
    std::unordered_map<std::string, std::vector<float>> v;
    if (std::filesystem::is_directory(cartella_))
        for (const auto& q : std::filesystem::directory_iterator(cartella_))
            if (q.path().extension() == ".wav") {
                std::vector<float> c;
                if (leggi_wav(q.path().string(), c)) v[q.path().stem().string()] = std::move(c);
            }
    std::set<std::string> coperti;
    for (const auto& [nome, file] : suoi) {
        std::vector<float> c;
        if (!v.contains(nome)) guai.push_back({file, "nessun suono del gioco si chiama così"});
        else if (!leggi_wav(file, c) || c.empty()) guai.push_back({file, "serve un WAV a 16 bit, a una o due voci"});
        else v[nome] = std::move(c), coperti.insert(nome);
    }
    // chi copre uno sparo lo copre tutto: riprese, versione da lontano e, per quello dei nemici, le armi di ciascuno
    std::erase_if(v, [&](const auto& q) {
        const std::string& n = q.first;
        if (coperti.contains(n)) return false;
        const std::string radice = n.substr(0, n.find_first_of("~."));
        return (radice != n && coperti.contains(radice)) || (n.starts_with("nemico_") && coperti.contains("sparo_nemico"));
    });
    std::unordered_map<std::string, int> riprese;
    for (const auto& [n, c] : v) if (n.find('~') == n.npos) { int k = 1; while (v.contains(n + "~" + std::to_string(k))) ++k; if (k > 1) riprese[n] = k; }
    const std::lock_guard<std::mutex> l(m_);
    voci_.clear(), anelli_.clear(), suoni_ = std::move(v), riprese_ = std::move(riprese), ultima_.clear(), coperti_ = std::move(coperti);  // le voci puntano ai campioni di prima: si fermano tutte
    return guai;
}

Audio::Audio(const std::string& cartella) : cartella_(cartella), musica_(FREQUENZA) {
    constexpr std::size_t LUNGHE[] = {951, 1187, 1423, 1693};  // da 30 a 53 millesimi, senza divisori comuni
    for (std::size_t k = 0; k < 4; ++k) linee_[k].assign(LUNGHE[k], 0.0f);
    copri({});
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

void Audio::suona(const std::string& nome, float volume, float lato, float ovatta, float tono) { aggiungi(nome, volume * l_.menu, lato, ovatta, tono, 0); }
void Audio::voce(const std::string& nome, float volume, float lato, float ovatta, float tono) { aggiungi(nome, volume * l_.voci, lato * l_.larghezza, ovatta, tono, 1); }
void Audio::nel_mondo(const std::string& nome, float volume, float lato, float ovatta, float tono) { aggiungi(nome, volume * l_.effetti, lato * l_.larghezza, ovatta, tono, 1); }
void Audio::stanza(float durata, float quanto, float scura) { const std::lock_guard<std::mutex> l(m_); durata_ = std::clamp(durata, 0.05f, 4.0f), quanto_ = std::clamp(quanto, 0.0f, 1.0f), scura_ = std::clamp(scura, 0.0f, 0.95f); }

void Audio::aggiungi(const std::string& nome, float volume, float lato, float ovatta, float tono, float eco) {
    std::string quale = nome;
    if (const auto r = riprese_.find(nome); r != riprese_.end()) {
        int& u = ultima_.try_emplace(nome, -1).first->second, k = std::rand() % (u < 0 ? r->second : r->second - 1);
        u = k + (u >= 0 && k >= u);
        if (u) quale += "~" + std::to_string(u);
    }
    const auto it = suoni_.find(quale);
    if (it == suoni_.end() || volume < 0.004f) return;
    Voce v;
    v.c = &it->second, v.passo = tono, v.eco = eco;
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

// Quattro ritardi che si rimescolano: il suono rimbalza fra i muri e si spegne, più scuro a ogni giro
void Audio::riverbero(float* fuori, int quadri) {
    std::array<float, 4> resta;
    for (std::size_t k = 0; k < 4; ++k) resta[k] = std::pow(10.0f, -3.0f * static_cast<float>(linee_[k].size()) / (static_cast<float>(FREQUENZA) * durata_));
    for (int i = 0; i < quadri; ++i) {
        quanto_ora_ += (quanto_ * l_.eco - quanto_ora_) * 0.0002f;
        std::array<float, 4> o;
        for (std::size_t k = 0; k < 4; ++k) scuro_[k] += (linee_[k][testa_[k]] - scuro_[k]) * (1.0f - scura_), o[k] = scuro_[k];
        const float meta = 0.5f * (o[0] + o[1] + o[2] + o[3]), x = invio_[static_cast<std::size_t>(i)];
        for (std::size_t k = 0; k < 4; ++k) {
            const float y = x + (o[k] - meta) * resta[k];
            linee_[k][testa_[k]] = std::abs(y) < 1e-9f ? 0.0f : y;
            if (++testa_[k] == linee_[k].size()) testa_[k] = 0;
        }
        fuori[2 * i] += (o[0] + o[2]) * quanto_ora_, fuori[2 * i + 1] += (o[1] + o[3]) * quanto_ora_;
    }
}

void Audio::mescola(float* fuori, int quadri) {
    const std::lock_guard<std::mutex> l(m_);
    std::fill(fuori, fuori + quadri * 2, 0.0f);
    invio_.assign(static_cast<std::size_t>(quadri), 0.0f);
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
            if (v.eco > 0) invio_[static_cast<std::size_t>(i)] += v.m2 * (v.s + v.d) * 0.5f * v.eco;
            v.pos += v.passo;
        }
    };
    for (Voce& v : voci_) voce(v);
    for (auto& [n, v] : anelli_) voce(v);
    riverbero(fuori, quadri);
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
