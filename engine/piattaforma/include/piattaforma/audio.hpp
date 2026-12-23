#pragma once
// Voci mescolate in virgola mobile e consegnate a SDL. Senza scheda audio il gioco va avanti in silenzio.
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct SDL_AudioStream;

namespace officina {

class Audio {
public:
    explicit Audio(const std::string& cartella);
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    bool attivo() const { return flusso_ != nullptr; }
    std::size_t quanti() const { return suoni_.size(); }

    // volume 0..1, lato da -1 (sinistra) a 1 (destra), ovatta 0..1 per ciò che sta dietro un muro
    void suona(const std::string& nome, float volume, float lato = 0, float ovatta = 0, float tono = 1);
    void continuo(const std::string& nome, float volume, float lato = 0);     // un anello per nome, da aggiornare a ogni immagine
    void generale(float v);
    void zitto();

    void mescola(float* fuori, int quadri);                                   // chiamata da SDL
    static bool leggi_wav(const std::string& file, std::vector<float>& campioni);

private:
    struct Voce { const std::vector<float>* c; double pos = 0, passo = 1; float s = 0, d = 0, taglio = 1, m1 = 0, m2 = 0; bool anello = false; float vs = 0, vd = 0; };
    std::unordered_map<std::string, std::vector<float>> suoni_;
    std::vector<Voce> voci_;
    std::unordered_map<std::string, Voce> anelli_;
    std::mutex m_;
    SDL_AudioStream* flusso_ = nullptr;
    float volume_ = 0.8f, freno_ = 1.0f;
};

}  // namespace officina
