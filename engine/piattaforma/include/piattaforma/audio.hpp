#pragma once
// Voci mescolate in virgola mobile e consegnate a SDL. Senza scheda audio il gioco va avanti in silenzio.
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "nucleo/musica.hpp"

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
    void generale(float v, float musica);                                     // quanto si sente tutto, e quanto la musica
    void musica(Brano b, int tensione);                                       // da 0, calma, a 3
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
    float volume_ = 0.8f, freno_ = 1.0f, musica_v_ = 0.5f;
    Musica musica_;
};

}  // namespace officina
