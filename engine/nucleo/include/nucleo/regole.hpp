#pragma once
// Le misure di armi e nemici, in una tabella che le mod possono cambiare con un file di testo.
//   arma fucile          una sezione per arma o nemico, poi una riga per ciò che cambia
//     danno 95
//   nemico ss
//     vita 110
//   foggia mitra.canna.3 una sezione non di serie: arma, dove sta, quale; i valori sono percentuali in più o in meno
//     rinculo -25
//   ambiente
//     muri 50
//   fisica
//     gravita 40
//   vita
//     pause 70
// Ciò che non si nomina resta com'era. Ogni misura ha un limite: una regola sbagliata si dice, non ferma il gioco.
#include <array>
#include <string>
#include <vector>

#include "nucleo/armi.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

struct Regole {
    std::array<Scheda, MODELLI + 1> armi;
    std::array<std::string, MODELLI + 1> nomi;
    std::array<int, MODELLI + 1> prezzi;
    std::array<std::array<Foggia, FOGGE>, MODELLI + 1> fogge;       // che cosa cambia ogni sezione non di serie
    std::array<Tratti, static_cast<std::size_t>(Tipo::QUANTI)> nemici;
    // Quanto reggono le cose, in percento rispetto al solito: 0 vuol dire che non si rompono mai
    enum Ambiente { muri, porte, arredi, scoppi, AMBIENTE };        // scoppi: quanto pesa un'esplosione su tutto questo
    std::array<int, AMBIENTE> ambiente{100, 100, 100, 100};
    // Come si muovono, in percento: la caduta, la spinta di colpi e scoppi, il danno di un urto
    enum Fisica { gravita, spinte, urti, FISICA };
    std::array<int, FISICA> fisica{100, 100, 100};
    // La vita dei soldati: quanti su cento possono essere occupati insieme; quanto cercano compagnia e quanto dormono, in percento
    enum Vita { pause, parole, sonno, VITA };
    std::array<int, VITA> vita{45, 100, 100};
};
const Regole& di_serie();
const Regole& in_vigore();
void in_vigore(const Regole& r);                            // da cambiare solo a partita chiusa: chi gioca le legge a ogni passo

struct Esito_regole { int cambiate = 0; std::vector<std::string> guai; };
Esito_regole applica(Regole& r, const std::string& testo);
std::string scrivi(const Regole& r, bool commento);         // tutte, come punto di partenza: con `commento` ogni riga è spenta da un ;

}  // namespace officina
