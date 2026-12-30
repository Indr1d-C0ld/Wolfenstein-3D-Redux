#pragma once
// Ciò che i soldati si dicono quando credono di essere soli. I testi stanno in data/voci.txt: si leggono, si cambiano,
// e una mod ne aggiunge di suoi. Metà sono chiacchiere; le altre dicono qualcosa di vero su questo piano, e chi le sente se lo segna.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mappa.hpp"

namespace officina {

enum class Argomento : std::uint8_t { chiave, cassa, segreto, leva, lavoro, comando, fama, caduti, buio, sveglia, ispezione, cambio, ozio, QUANTI };
const char* nome(Argomento a);                              // come si scrive nel file
const char* titolo(Argomento a);                            // come si legge nella raccolta
constexpr bool notizia(Argomento a) { return a <= Argomento::comando; }        // chi ascolta impara qualcosa

struct Dialogo {
    struct Riga { bool altro = false, svela = false; std::string testo; };      // altro: parla chi risponde
    std::string sigla;                                      // «chiave turno»: argomento e nome insieme
    Argomento di = Argomento::ozio;
    std::vector<Riga> righe;
    unsigned quartieri = ~0u;                               // un segno per ognuno
    int da = 0, a = 8 * 60;                                 // minuti dalle 22
    int ufficiale = 0;                                      // 1: uno dei due comanda; -1: nessuno dei due
    int comandante = -1;                                    // il tipo di chi comanda il piano
    int abitudine = -1;                                     // nell'ordine di Condotta
    bool operator==(const Dialogo&) const = default;
    bool da_solo() const { return righe.size() == 1; }
};
inline bool operator==(const Dialogo::Riga& x, const Dialogo::Riga& y) { return x.altro == y.altro && x.svela == y.svela && x.testo == y.testo; }

struct Copione {
    std::vector<Dialogo> dialoghi;
    int quanti(Argomento a) const;
    int quale(const std::string& sigla) const;              // -1 se non c'è più
};
// Aggiunge a `c` i dialoghi del testo; uno con la stessa sigla prende il posto di quello di prima. Restituisce ciò che non ha capito
std::vector<std::string> leggi_voci(const std::string& testo, Copione& c, const std::string& file = "voci.txt");
const Copione& copione();                                   // quello in uso; se nessuno l'ha messo, poche righe che bastano alle prove
void copione(Copione c);                                    // da cambiare solo a partita chiusa

// {chi}, {dove}...: al loro posto ciò che è vero adesso; a inizio frase con la maiuscola
std::string riempi(const std::string& testo, const std::vector<std::pair<std::string, std::string>>& cose);
int durata(const std::string& testo);                       // quanti tic serve tenerla a schermo per leggerla
std::string luogo(const std::string& sala);                 // «in armeria», «nello studio»; vuoto se non si sa

}  // namespace officina
