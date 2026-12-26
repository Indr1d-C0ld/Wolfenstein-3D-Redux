#pragma once
// Com'è fatta un'arma, pezzo per pezzo. Il seme che porta con sé dice tutto: chi l'ha costruita, quali sezioni non sono di serie,
// di che materiali è, quanto è vissuta, di quanto si scosta dalle misure del modello. Niente si conserva, tutto si ricalcola.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/armi.hpp"

namespace officina {

enum class Sezione : std::uint8_t { canna, castello, presa, mira, alimentazione, QUANTE };
inline constexpr std::size_t SEZIONI = static_cast<std::size_t>(Sezione::QUANTE);
inline constexpr std::array<int, SEZIONI> VARIANTI{3, 3, 2, 3, 2};           // oltre a quella di serie
inline constexpr int FOGGE = 13;                            // in tutto, per ogni arma
int indice(Sezione s, int variante);                        // da 0 a FOGGE - 1; la variante parte da 1
enum class Casa : std::uint8_t { arsenale, grell, sund, kehr, raske, varn, QUANTE };
inline constexpr int CASE = static_cast<int>(Casa::QUANTE);
const char* nome(Sezione s);
const char* chiave(Sezione s);                              // come si scrive in un file
const char* nome(Casa c);
const char* breve(Casa c);                                  // una parola, dopo il nome dell'arma
const char* motto(Casa c);                                  // due parole: in che cosa eccelle
const char* stile(Casa c);                                  // che cosa sa fare meglio, in una riga

// Gli aspetti di ogni materiale: 0 è quello di serie. I colori stanno in "veste.<materiale>.<numero>"
struct Veste {
    std::uint8_t metallo = 0, legno = 0, guance = 0, ottone = 0;       // 8, 8, 5, 3
    std::uint8_t mimetica = 0;                              // da 1 a 5: vernice a chiazze; 5 è ruggine
    std::uint8_t usura = 0;                                 // da 0 a 3
    std::uint8_t fascia = 0;                                // da 1 a 3: una fascia dipinta sulla canna
    bool profilo = false;                                   // spigoli dorati
    bool operator==(const Veste&) const = default;
};
struct Fattura {
    std::array<std::uint8_t, SEZIONI> sezioni{};            // 0: di serie
    Casa casa = Casa::arsenale;
    int matricola = 0;                                      // 0: un'arma di serie, senza storia
    char lettera = 'a';
    Foggia tara;                                            // di quanto questa, e solo questa, si scosta
    Veste veste;
    std::uint32_t grana = 0;                                // dove cadono i graffi e le chiazze
    int tacche = 0;                                         // quelle di chi l'aveva prima
    bool di_serie() const { return matricola == 0; }
    int fuori_serie() const { int n = 0; for (int s : sezioni) n += s > 0; return n; }
};
Fattura fattura(const Arma& a);
inline constexpr int PER_TACCA = 5, TACCHE = 8;             // nemici per ogni tacca, e quante ce ne stanno
int tacche(const Arma& a);                                  // le sue e le tue
// La variante che si vede e che conta: un modulo montato prende il posto della sezione
int in_opera(const Arma& a, const Fattura& f, Sezione s);
const char* nome_foggia(Modello m, int k);                  // k da `indice`
std::string epiteto(const Arma& a);                         // "da torre"; vuoto se è di serie
std::string firma_di(const Arma& a);                        // "Grell e Figli, matricola 4417 b"
void applica(const Arma& a, Scheda& s);                     // sezioni e tara sulle misure dell'arma
struct Effetto { std::string testo; bool meglio; };
std::vector<Effetto> effetti(const Foggia& f);                 // "rinculo -15%"
std::uint32_t seme_di_fattura(Rarita r, std::uint32_t caso);          // la rarità con cui nasce resta scritta nel seme

}  // namespace officina
