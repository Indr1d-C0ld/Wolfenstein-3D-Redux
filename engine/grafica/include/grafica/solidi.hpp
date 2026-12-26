#pragma once
// Le figure di ciò che rotola: gli stessi modelli degli arredi, come nuvole di punti (data/serie/solidi.pnt di strumenti/fisica064.py),
// disegnati a bassa risoluzione nella posa che serve e tenuti da parte. Il risultato è una figura come le altre, con la stessa luce e gli stessi contorni.
#include <array>
#include <cstdint>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

#include "grafica/risorse.hpp"
#include "nucleo/fisica.hpp"

namespace officina {

// Come si vede un corpo da un certo punto, a scatti: rivolto, da che parte pende e quanto. Gli scatti passano per il piatto e per il capovolto
struct Posa {
    static constexpr int GIRI = 24, PIEGHE = 16;
    int giro = 0, parte = 0, piega = 0;                     // piega: da 0 in piedi a PIEGHE a testa in giù
    int colpi = 0;                                          // 1 ammaccato, 2 mezzo sfasciato: gli mancano dei pezzi, sempre gli stessi
    bool dritta() const { return piega == 0; }
};
Posa posa(const Verso& q, float verso_occhio, int grana = 1);        // grana 2: a scatti doppi, per le schegge; verso_occhio: la direzione dal corpo a chi guarda

class Solidi {
public:
    void leggi(const std::string& percorso);
    void colora(const Palette& p);
    bool c_e(const std::string& nome) const { return modelli_.find(nome) != modelli_.end(); }
    // L'appoggio dell'immagine è il punto più basso, sotto il centro. Valida finché non se ne chiedono altre novecento
    const Immagine& figura(const std::string& nome, const Posa& p) const;
    // Lo stesso, ma con un tetto per quadro: finito quello, chi gira tiene ancora un attimo la figura di prima. `chi` distingue i corpi
    const Immagine& figura(const std::string& nome, const Posa& p, int chi) const;
    // La stessa con i colori suoi, come se venisse da un file: per le cose nuove, che una mod può coprire
    Risorse::Grezza grezza(const std::string& nome, const Posa& p) const;
    void quadro() const;                                    // comincia un quadro nuovo
    std::size_t tenute() const { return pronte_.size(); }
    int fatte() const { return fatte_; }                    // quante se ne sono disegnate finora

private:
    struct Grano { std::int16_t p[3]; std::int8_t n[3]; std::uint8_t m, tono, riparo; };
    struct Tinta { std::array<float, 9> luce{}; std::array<std::array<std::uint8_t, 3>, 11> rgb{}; std::array<std::uint8_t, 11> voce{}; };
    struct Modello { float mezza[3]{}, centro = 0; std::vector<Tinta> tinte; std::vector<Grano> grani; };
    std::unordered_map<std::string, Modello> modelli_;
    struct Tenuta { Immagine im; std::list<std::string>::iterator quando; };
    mutable std::unordered_map<std::string, Tenuta> pronte_;
    mutable std::list<std::string> ordine_;
    mutable int fatte_ = 0;
    static constexpr std::size_t RESPIRO = 150000;          // punti da disegnare in un quadro: due o tre fusti, decine di mattoni
    mutable std::size_t spesi_ = 0;
    struct Vista { std::string chiave; int quando = 0; };
    mutable std::unordered_map<int, Vista> viste_;
    mutable int ora_ = 0;
    static std::string chiave(const std::string& nome, const Posa& p) { return nome + "/" + std::to_string(p.colpi * 1000000 + p.giro * 10000 + p.parte * 100 + p.piega); }
    static Immagine disegna(const Modello& m, const Posa& p);         // ogni punto è materiale per undici più il tono
};

}  // namespace officina
