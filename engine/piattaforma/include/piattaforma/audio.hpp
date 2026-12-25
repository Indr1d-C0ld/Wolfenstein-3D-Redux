#pragma once
// Voci mescolate in virgola mobile e consegnate a SDL. Senza scheda audio il gioco va avanti in silenzio.
#include <map>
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
    // I suoni delle mod al posto di quelli del gioco: nome -> file. Restituisce quelli che non vanno, con il motivo
    std::vector<std::pair<std::string, std::string>> copri(const std::map<std::string, std::string>& suoi);

    // volume 0..1, lato da -1 (sinistra) a 1 (destra), ovatta 0..1 per ciò che sta dietro un muro
    void suona(const std::string& nome, float volume, float lato = 0, float ovatta = 0, float tono = 1);
    void nel_mondo(const std::string& nome, float volume, float lato = 0, float ovatta = 0, float tono = 1);       // lo stesso, ma è un effetto: `suona` è per i menu
    void continuo(const std::string& nome, float volume, float lato = 0);     // un anello per nome, da aggiornare a ogni immagine
    struct Livelli { float tutto = 0.8f, musica = 0.45f, effetti = 1, ambiente = 1, menu = 1, larghezza = 1; };     // larghezza: 0 mono, 1 di sempre
    void livelli(const Livelli& l);
    void sordina(bool si);                                                    // la finestra non è più davanti
    void musica(Brano b, int tensione);                                       // da 0, calma, a 3
    void zitto();

    void mescola(float* fuori, int quadri);                                   // chiamata da SDL
    // a sedici bit, a una o due voci, di qualunque frequenza: ne esce una voce sola a quella del gioco
    static bool leggi_wav(const std::string& file, std::vector<float>& campioni);

private:
    struct Voce { const std::vector<float>* c; double pos = 0, passo = 1; float s = 0, d = 0, taglio = 1, m1 = 0, m2 = 0; bool anello = false; float vs = 0, vd = 0; };
    std::string cartella_;
    std::unordered_map<std::string, std::vector<float>> suoni_;
    std::vector<Voce> voci_;
    std::unordered_map<std::string, Voce> anelli_;
    std::mutex m_;
    SDL_AudioStream* flusso_ = nullptr;
    void aggiungi(const std::string& nome, float volume, float lato, float ovatta, float tono);
    Livelli l_;
    bool zitta_ = false;
    float freno_ = 1.0f, porta_ = 1.0f;
    Musica musica_;
};

}  // namespace officina
