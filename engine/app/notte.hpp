#pragma once
// La notte vista da fuori: il complesso tagliato a metà sotto la luna, la mappa a bivi scavata nella roccia, il finale.
// Ha una palette sua; le voci del cielo cambiano con l'ora, come si faceva con i registri della VGA.
#include <string>
#include <utility>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/risorse.hpp"
#include "grafica/tela.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

class Notte {
public:
    explicit Notte(const std::string& dati);
    void mappa(Tela& t, const Spedizione& s, int colonna, double ora, const std::string& avviso = "");
    void finale(Tela& t, const Spedizione& s, double ora, int voce, const std::vector<std::string>& voci);
    // La copertina del gioco: il complesso, il nome e il menu scavato nella roccia. Voci: nome e valore
    void copertina(Tela& t, const Spedizione& s, double ora, const std::vector<std::pair<std::string, std::string>>& voci, int voce, const std::vector<std::string>& aiuto, const std::string& avviso = {});
    void salta_orologio() { mostrati_ = -1; }               // la prossima volta l'ora si vede subito, senza rincorrerla
    const Palette& palette() const { return pal_; }

private:
    void panorama(Tela& t, const Spedizione& s, double ora);
    void cielo(double minuti);
    void imm(Tela& t, const std::string& nome, int x, int y, int zoom = 1, bool spenta = false) const;
    void targa(Tela& t, int x, int y, int w, int h, std::uint8_t orlo, std::uint8_t fondo) const;
    void tubo(Tela& t, int x0, int y0, int x1, int y1, std::uint8_t c, std::uint8_t buio, int tratto, int passo) const;
    int a_capo(Tela& t, const Carattere& f, const std::string& testo, int x, int y, int w, std::uint8_t c, int interlinea) const;
    void orologio(Tela& t, const Spedizione& s, const std::string& titolo) const;
    Carattere piccolo_, medio_, grande_;
    Palette base_, pal_;
    Risorse ris_;
    std::vector<std::uint8_t> nubi_;                        // quanto è fitto il cielo, 1024 x 128, si ripete
    double mostrati_ = -1, prima_ = 0;
    std::uint8_t nero_, bianco_, osso_, grigio_, fumo_, inchiostro_, rosso_, ambra_, verde_, ciano_, azzurro_, roccia_, ferro_, lamiera_;
};

}  // namespace officina
