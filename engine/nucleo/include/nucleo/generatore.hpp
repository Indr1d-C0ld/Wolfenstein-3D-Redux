#pragma once
// Dal seme a una mappa intera: pianta, missione con serrature, sale con un mestiere, arredi, luci, presidio.
// Quello che esce è una Mappa come quelle scritte a mano: motore, banco e prove non sanno la differenza.
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mappa.hpp"

namespace officina {

enum class Quartiere : std::uint8_t { castello, bunker, officine, cisterne, scalo, QUANTI };
const char* nome(Quartiere q);

// Che cosa ha di particolare un piano: si legge sulla mappa della spedizione, prima di scegliere
enum class Indole : std::uint8_t { guarnigione, arsenale, corsia, caveau, buio, comando, QUANTI };
const char* nome(Indole c);

// Quanto mettere di ogni cosa, su cento: cento è come sempre, zero niente
struct Dosi {
    int nemici = 100, scelti = 100, cani = 100;
    int colpi = 100, cure = 100, tesori = 100, casse = 100;
    int luci = 100;
    int serrature = 0;                                      // da 1 a 4; 0: decide il seme
    static constexpr int MASSIMO = 300;
    bool operator==(const Dosi&) const = default;
};

struct Richiesta {
    std::uint32_t seme = 1;
    int grandezza = 2;                                      // 1 piccola, 2 media, 3 grande
    int quartiere = -1;                                     // -1: lo sceglie il seme
    Indole carattere = Indole::guarnigione;           // comando: in fondo c'è l'arena di chi comanda il quartiere
    int grado = 0;                                          // da 0 a 6: quanti sono e quanto valgono
    std::string nemesi{};                                   // un ufficiale con un nome, che ti cerca
    int nemesi_grado = 0;
    std::string capo{};                                     // il nome di chi comanda
    Incarico incarico = Incarico::nessuno;                  // il lavoro facoltativo; il resto della mappa resta quello che sarebbe senza
    bool al_buio = false;                                   // i generatori di sotto sono fermi
    Dosi dosi{};
    bool operator==(const Richiesta&) const = default;
};

// Il controllo legge soltanto la mappa finita, mai i dati interni di chi l'ha disegnata
struct Rapporto {
    std::vector<std::string> difetti;                       // vuoto se la mappa si può giocare e rispetta le regole
    std::vector<std::string> avvisi;                        // per una mappa disegnata a mano: si gioca lo stesso, ma è bene saperlo
    int sale = 0, celle = 0, oggetti = 0, tipi = 0, ruoli = 0, famiglie = 0, anelli = 0, serrature = 0, nemici = 0, percorso = 0, vuoto = 0, segreti = 0, tesori = 0, munizioni = 0, casse = 0, scelte = 0, capi = 0;
    Incarico incarico = Incarico::nessuno;                  //         // scelte: casse raggiungibili senza trovare i segreti
    float densita = 0;                                      // celle per oggetto nella sala più spoglia
    bool buona() const { return difetti.empty(); }
};
Rapporto collauda(const Mappa& m, int grandezza = 2);
// Per ciò che si disegna a mano: difetto è solo ciò che impedisce di finire la mappa, tutto il resto è un avviso
Rapporto esamina(const Mappa& m);

// Prova finché il controllo non è soddisfatto; `tentativi` dice quante volte. Lancia se non ci riesce
Mappa genera(const Richiesta& r, int* tentativi = nullptr, std::vector<std::string>* scarti = nullptr);

// Mette in una mappa già disegnata ciò che il generatore saprebbe metterci: una sala sola, o tutte
struct Riempimento {
    std::uint32_t seme = 1;
    int x = -1, y = -1;                                     // una cella della sala; -1: tutta la mappa
    int quartiere = 0, grado = 0;
    std::string mestiere{};                                 // vuoto: quello scritto sulla sala, o uno adatto alla misura
    bool svuota = true, pelli = false, arredi = true, nemici = true, bottino = true;
    Dosi dosi{};
};
const std::vector<std::string>& mestieri();                 // quelli che si possono chiedere
bool riempi(Mappa& m, const Riempimento& r);                // falso se in quel punto non c'è una sala

}  // namespace officina
