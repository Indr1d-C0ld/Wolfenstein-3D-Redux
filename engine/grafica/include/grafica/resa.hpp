#pragma once
// La resa a 8 bit: ogni colonna attraversa la griglia dalla cella vicina a quella lontana e tiene l'elenco delle finestre
// ancora aperte. Così reggono pavimenti e soffitti a quote diverse e le solette viste da sopra e da sotto.
#include <array>
#include <cstdint>
#include <future>
#include <vector>

#include "grafica/luci.hpp"
#include "grafica/risorse.hpp"
#include "grafica/tela.hpp"
#include "nucleo/mappa.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

struct Camera { Punto p; float ang = 0, alzo = 0, fov = 82.0f; };

struct Figura {
    enum Modo : std::uint8_t { piena, accesa, somma, meta };
    const Immagine* im = nullptr;       // senza immagine: un quadratino di colore
    Punto p;
    float scala = 1.0f / 128.0f;        // celle per punto dell'immagine
    Modo modo = piena;
    std::uint8_t colore = 0;
    float largo = 0, alto = 0;          // solo per i quadratini, in celle
    int piu = 0;                        // luce in più
    bool spenta = false;                // una lampada rotta: niente parti accese
};

struct Lampo { Punto p; float raggio; int forza; };

struct Stato {                          // ciò che cambia l'aspetto delle superfici
    bool corrente = true, leva = false;
    int tempo = 0;
    float acqua = -9;                   // il pelo dell'acqua: tutto ciò che ha il pavimento più in basso è allagato
    bool pompe = true;
    bool linea = true;                  // il segnale dà via libera ai treni
};

class Resa {
public:
    Resa(const Mappa& m, Squadra& s);
    void prepara(const Risorse& r, const Tabelle& t);       // da chiamare anche quando cambiano serie o palette
    void segna(const Segno& s);
    void pulisci_segni();
    void spegni(int luce);                                  // una lampada rotta: indice in Mappa::luci
    void cambia(int cella, const Cella& c);                 // una cella ha cambiato forma: si rifà la luce lì intorno
    void aggiorna_luci(bool aspetta);
    void riaccendi();
    void disegna(Tela& tela, const Mappa& m, const Camera& c, const Stato& s, std::vector<Figura>& figure, const std::vector<Lampo>& lampi);

    const Luci& luci() const { return luci_; }
    float focale(float fov) const;
    int smorza(int tinta) const { return smorza_[static_cast<std::size_t>(tinta)]; }
    static void immagine(Tela& t, const Immagine& im, int x, int y, int scala, const std::uint8_t* tavola);
    const Immagine& alone(int quale) const { return aloni_[static_cast<std::size_t>(quale)]; }

private:
    struct Pezza { const Immagine* im[3] = {}; bool viva = false; };        // tre varianti, scelte dalla cella
    struct Colonna;
    void striscia(int k);
    void colonna(int x, Colonna& c);
    void figure(int x0, int x1);
    void grate(const Colonna& c);
    void ringhiere(const Colonna& c);
    void riflessi(int x, const Colonna& c);
    const Immagine* creste_ = nullptr;
    int indice(int cella, int faccia, int strato) const { return (cella * 6 + faccia) * Luci::STRATI + strato; }
    std::uint8_t* foglio(int cella, int faccia, int strato);

    Squadra& squadra_;
    Luci luci_;
    int w_, h_;
    const Tabelle* tab_ = nullptr;
    const Risorse* ris_ = nullptr;
    std::vector<Pezza> pezze_;                              // una per superficie, all'istante corrente
    const Immagine *cielo_ = nullptr, *ringhiera_ = nullptr, *orli_[3] = {};      // l'orlo spezzato di un varco: mattone, pietra, legno
    std::vector<std::uint8_t> pozze_;                       // 64 punti per cella: 0 asciutto, 1 umido, 2 acqua
    std::vector<std::int16_t> fogli_;
    std::vector<std::vector<std::uint8_t>> segni_;
    std::vector<int> padroni_;
    std::size_t prossimo_ = 0;
    std::vector<Immagine> aloni_;
    std::array<std::uint8_t, Tabelle::TINTE> smorza_{};      // la stessa tinta, a metà strada dalla luce bianca
    std::uint8_t c_foro_ = 0, c_orlo_ = 0, c_sangue_[4] = {}, c_acqua_ = 0, c_vasca_ = 0, c_fondale_ = 0, c_grata_ = 0, c_dentro_[static_cast<std::size_t>(Materia::QUANTE)][3] = {};
    std::vector<int> da_spegnere_;
    std::vector<Luci::Nuova> da_cambiare_;
    std::vector<Luci::Toppa> toppe_;
    std::future<Luci::Toppa> conto_;                        // dopo luci_: alla fine si aspetta prima di buttarle

    // fotogramma in corso
    std::vector<std::uint8_t> pix_;                         // per colonne
    std::vector<float> prof_;
    std::vector<std::uint8_t> bagliore_, celle_lampo_;      // luce dei lampi, 8 punti per cella
    bool lampi_ = false;
    Tela* tela_ = nullptr;
    const Mappa* m_ = nullptr;
    const std::vector<Figura>* figure_ = nullptr;
    Camera cam_;
    Stato stato_;
    float foc_ = 1, oriz_ = 270, cs_ = 1, sn_ = 0;
    int guizzo_ = 0;
};

}  // namespace officina
