#pragma once
// Le immagini di una serie (.pak di strumenti/serie042.py), portate nella palette corrente.
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "grafica/palette.hpp"

namespace officina {

struct Immagine {
    int w = 0, h = 0, ax = 0, ay = 0;
    bool viva = false;
    std::vector<std::uint8_t> pix;                 // per colonne
    std::vector<std::uint8_t> ridotta[3];          // metà, quarto, ottavo: per le superfici e per le figure lontane
    int rw[3] = {}, rh[3] = {};
    const std::uint8_t* colonna(int x) const { return pix.data() + static_cast<std::size_t>(x) * static_cast<std::size_t>(h); }
};

class Risorse {
public:
    // Le voci dell'ultima serie coprono quelle di prima: la guardia classica copre quella distribuibile
    void leggi(const std::string& percorso);
    void ripiego(const std::string& nome, const std::string& altra);     // se manca, vale l'altra
    void colora(const Palette& p);
    const Immagine* trova(const std::string& nome) const;
    const Immagine& prendi(const std::string& nome) const;        // lancia std::out_of_range con il nome
    // La stessa immagine con un'altra finitura: "tinta.0" dice i colori di serie dei materiali, "tinta.k" quelli che li sostituiscono
    const Immagine& rifinita(const std::string& nome, int k) const;
    std::size_t quante() const { return pronte_.size(); }

private:
    struct Grezza { int w, h, ax, ay; bool viva; std::vector<std::uint8_t> pal, pix; };
    std::unordered_map<std::string, Grezza> grezze_;
    std::unordered_map<std::string, Immagine> pronte_;
    mutable std::unordered_map<std::string, Immagine> rifinite_;            // si fanno la prima volta che servono
    std::shared_ptr<const Vicino> vicino_;
};

}  // namespace officina
