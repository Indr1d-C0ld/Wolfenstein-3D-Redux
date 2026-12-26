#pragma once
// Le immagini di una serie (.pak di strumenti/serie042.py), portate nella palette corrente.
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "grafica/palette.hpp"
#include "nucleo/fogge.hpp"

namespace officina {

struct Immagine {
    int w = 0, h = 0, ax = 0, ay = 0;
    bool viva = false;
    std::vector<std::uint8_t> pix;                 // per colonne
    std::vector<std::uint8_t> ridotta[3];          // metà, quarto, ottavo: per le superfici e per le figure lontane
    int rw[3] = {}, rh[3] = {};
    const std::uint8_t* colonna(int x) const { return pix.data() + static_cast<std::size_t>(x) * static_cast<std::size_t>(h); }
};

// Un'arma come la si vede in mano: su che cosa è fatta, che cosa ha addosso, di che colori è, quanto è vissuta
struct Abito {
    std::string arma, quadro;                      // "mitra", "ferma"
    std::vector<std::string> strati;               // ciò che va sopra, dal più lontano al più vicino, senza il quadro: "sz.mitra.3"
    int finitura = 0;                              // quella scelta sul fascicolo: se c'è, vale più dei colori suoi
    Veste veste;
    std::uint32_t grana = 0;
    int tacche = 0;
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
    const Immagine& vestita(const Abito& a) const;                          // valida finché non se ne chiedono altre duecento
    const Immagine& rovinata(const std::string& nome, int stadio, int seme, int vista) const;       // ammaccata, sbrecciata, un moncone, accasciata
    std::size_t quante() const { return pronte_.size(); }

    struct Grezza { int w, h, ax, ay; bool viva; std::vector<std::uint8_t> pal, pix; };       // colori suoi, pixel per colonne
    const Grezza* grezza(const std::string& nome) const { const auto k = grezze_.find(nome); return k == grezze_.end() ? nullptr : &k->second; }
    void aggiungi(const std::string& nome, Grezza g) { grezze_[nome] = std::move(g); }       // disegnata dal gioco invece che letta: prima di colora
    std::vector<std::string> nomi() const;
    // Una mod mette la sua immagine al posto di quella del gioco. Restituisce perché non può, o niente.
    // Senza un'ancora sua vale quella dell'originale, in proporzione
    std::string copri(const std::string& nome, Grezza g, bool ancora);

private:
    std::unordered_map<std::string, Grezza> grezze_;
    std::unordered_map<std::string, Immagine> pronte_;
    mutable std::unordered_map<std::string, Immagine> rifinite_;            // si fanno la prima volta che servono
    mutable std::unordered_map<std::string, Immagine> vestite_, vecchie_;   // i quadri dell'arma di adesso, e quelli di prima
    std::shared_ptr<const Vicino> vicino_;
};

}  // namespace officina
