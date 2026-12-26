#pragma once
// La luce cotta all'avvio: per ogni faccia visibile una mappa 32 x 32, con ombre vere e un rimbalzo.
// Due versioni, corrente accesa e spenta, si scambiano al volo quando si tocca il quadro.
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "grafica/squadra.hpp"
#include "nucleo/mappa.hpp"

namespace officina {

struct Lume { std::uint8_t livello = 0, tremolo = 0, tinta = 0, riposo = 0; };

class Luci {
public:
    static constexpr int STRATI = 5, LATO = 32;             // strati di parete da quota -1 a 4
    Luci();
    ~Luci();
    void cuoci(const Mappa& m, Squadra& s);

    // Una lampada rotta: `senza` rifà i conti della sua zona e può stare su un altro filo mentre si disegna; `cuci` mette il risultato al suo posto
    // Lo stesso vale per una cella che ha cambiato forma: le facce che prima non c'erano si aggiungono in coda, e `voci` le nomina
    struct Toppa { std::vector<int> facce, celle; std::vector<Lume> accese, spente, vol_accese, vol_spente; std::vector<std::pair<int, int>> voci; std::size_t blocchi = 0; };
    using Nuova = std::pair<int, Cella>;                    // indice della cella e com'è adesso
    Toppa senza(const std::vector<int>& rotte, const std::vector<Nuova>& nuove = {});           // indici in Mappa::luci; una chiamata alla volta
    void cuci(Toppa& t);
    void ripristina(std::vector<Toppa>& toppe);             // di nuovo tutto intero, per ricominciare il piano

    // facce 0-3 pareti (strato = quota + 1), 4 pavimento e 5 soffitto (strato 1 = soletta)
    int blocco(int cella, int faccia, int strato) const { return indice_[static_cast<std::size_t>((cella * 6 + faccia) * STRATI + strato)]; }
    const Lume* mappa(int blocco, bool corrente) const { return (corrente ? accese_ : spente_).data() + static_cast<std::size_t>(blocco) * LATO * LATO; }
    Lume volume(const Punto& p, bool corrente) const;
    std::size_t blocchi() const { return accese_.size() / (LATO * LATO); }

private:
    struct Cottura;
    std::unique_ptr<Cottura> cottura_;
    int w_ = 0, h_ = 0;
    std::vector<int> indice_;
    std::vector<Lume> accese_, spente_, vol_accese_, vol_spente_;
};

}  // namespace officina
