#pragma once
// Musica originale suonata sul momento da un sintetizzatore a due operatori, come le schede audio del 1992. Ogni brano ha
// quattro strati: calma, sospetto, scontro, assalto. La tensione li fa entrare e uscire a inizio battuta, senza cambiare brano.
// Non tocca ne' la finestra ne' il disco: dagli stessi comandi escono sempre gli stessi campioni.
#include <array>
#include <cstdint>
#include <vector>

namespace officina {

enum class Brano : std::uint8_t { silenzio, titolo, mappa, castello, bunker, officine, cisterne, scalo, comando, uscita, QUANTI };
const char* nome(Brano b);

class Musica {
public:
    explicit Musica(int frequenza = 32000);
    void suona(Brano b);                                    // quello di prima sfuma, questo comincia dalla sua prima battuta
    void tensione(int t) { voluta_ = t < 0 ? 0 : t > 3 ? 3 : t; }
    void rendi(float* fuori, int quadri, float volume);     // somma ai campioni che trova: due canali alternati
    Brano brano() const { return brano_; }
    int tensione() const { return attuale_; }
    int battuta() const { return passo_ / 16; }

    struct Strumento {                                      // tempi in secondi, livelli da 0 a 1
        float modula, indice, retro;                        // rapporto del modulatore, quanto modula, quanto si modula da solo
        int onda;                                           // 0 seno, 1 mezza onda, 2 raddrizzata, 3 quarti
        float attacco, cala, tiene, smorza;                 // volume
        float cala_indice, resto_indice;                    // il timbro si chiude col tempo
        float volume, lato;
    };

private:
    struct Voce {
        const Strumento* s = nullptr;
        float fase = 0, modulo = 0, passo = 0, eta = 0, dura = 0, forza = 0, prima = 0, uscita = 0, scivola = 0;
        int strato = 0, rumore = 0;                         // rumore: 0 nota, 1 rullante, 2 piatto, 3 lamiera
    };
    void nota(const Strumento& s, int semitoni, float dura, float forza, int strato, float scivola = 0, int rumore = 0);
    void scatto();                                          // un sedicesimo
    float hz_;
    Brano brano_ = Brano::silenzio, prossimo_ = Brano::silenzio;
    std::array<Voce, 28> voci_;
    std::array<float, 4> guadagno_{};
    float sfuma_ = 1, conta_ = 0, basso_s_ = 0, basso_d_ = 0;
    int passo_ = 0, voluta_ = 0, attuale_ = 0;
    std::uint32_t grana_ = 0x1234567u;
    std::array<float, 4096> eco_{};
    std::size_t dove_ = 0;
};

}  // namespace officina
