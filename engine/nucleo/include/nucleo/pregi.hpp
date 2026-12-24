#pragma once
// Ciò che distingue chi gioca da chi giocherebbe al suo posto. Un vantaggio è un numero con un nome e un tetto; lo danno
// le perizie (che restano per sempre) e l'equipaggiamento (che dura una notte). Chi fa i conti legge solo la somma.
// Qui stanno anche i reperti: oggetti di valore, ognuno diverso, che riempiono la raccolta.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/caso.hpp"

namespace officina {

enum class Rarita : std::uint8_t { comune, campo, scelto, cimelio, unico };
const char* nome(Rarita r);

enum class Vantaggio : std::uint8_t {
    mira, rinculo, ricarica, testa, corti, lunghi, lama, agguato, passo, ombra, corsa, scorza, cure, siero, ignifugo, scorta, granate, scoppio, moneta, sconto, fortuna, fiuto, esperienza,
    clinico, felpato, fiato, parsimonia, terza,             // le cinque maestrie: si hanno o non si hanno
    QUANTI
};
int tetto(Vantaggio q);                                     // oltre non si va, comunque ci si vesta
std::string scritto(Vantaggio q, int quanto);               // "+12% precisione"

struct Vantaggi {
    std::array<std::int16_t, static_cast<std::size_t>(Vantaggio::QUANTI)> v{};
    int operator[](Vantaggio q) const { const int k = v[static_cast<std::size_t>(q)], t = tetto(q); return k > t ? t : k < -50 ? -50 : k; }
    void aggiungi(Vantaggio q, int quanto) { v[static_cast<std::size_t>(q)] = static_cast<std::int16_t>(v[static_cast<std::size_t>(q)] + quanto); }
    void aggiungi(const Vantaggi& a) { for (std::size_t k = 0; k < v.size(); ++k) v[k] = static_cast<std::int16_t>(v[k] + a.v[k]); }
    float piu(Vantaggio q) const { return 1.0f + 0.01f * static_cast<float>((*this)[q]); }
    float meno(Vantaggio q) const { return 1.0f - 0.01f * static_cast<float>((*this)[q]); }
    int piu(Vantaggio q, int n) const { return n * (100 + (*this)[q]) / 100; }
    int meno(Vantaggio q, int n) const { return n * (100 - (*this)[q]) / 100; }
    bool operator==(const Vantaggi&) const = default;
};

// --- perizie: cinque rami, cinque voci per ramo; l'ultima è una maestria

enum class Ramo : std::uint8_t { tiratore, ombra, tempra, artificiere, rigattiere, QUANTI };
const char* nome(Ramo r);
const char* motto(Ramo r);
inline constexpr int PERIZIE = 25;
struct Perizia { Ramo ramo; const char* nome; Vantaggio che; int quanto, gradi, soglia; const char* testo; };       // soglia: punti già spesi nel ramo
const Perizia& perizia(int k);

struct Addestramento {
    std::array<std::uint8_t, PERIZIE> gradi{};
    int spesi() const;
    int spesi(Ramo r) const;
    bool puo(int k, int liberi) const;                      // si può salire di un grado in questa voce?
    void somma(Vantaggi& v) const;
    bool operator==(const Addestramento&) const = default;
};

// --- equipaggiamento: quattro posti, sedici capi, pregi a sorte secondo la rarità

struct Indumento {
    enum Posto : std::uint8_t { giubba, stivali, cintura, amuleto, POSTI };
    static constexpr int MODELLI = 16;
    std::uint8_t modello = 0;                               // da 1 a 16; 0: niente
    Rarita rarita = Rarita::comune;
    struct Pregio { Vantaggio che = Vantaggio::QUANTI; std::int8_t quanto = 0; bool operator==(const Pregio&) const = default; };
    std::array<Pregio, 3> pregi{};
    bool c_e() const { return modello > 0; }
    Posto posto() const { return static_cast<Posto>((modello - 1) / 4); }
    void somma(Vantaggi& v) const;
    bool operator==(const Indumento&) const = default;
};
const char* nome(Indumento::Posto p);
std::string nome(const Indumento& a);
const char* storia(const Indumento& a);                     // solo per gli unici
const char* immagine(const Indumento& a);
std::vector<std::string> effetti(const Indumento& a);       // prima quelli del capo, poi i pregi
std::size_t propri(const Indumento& a);                     // quante righe di `effetti` sono del capo
int pregio(const Indumento& a);
int prezzo(const Indumento& a);
Indumento cuci(int posto, Rarita r, Caso& c);               // posto -1: a sorte

// --- reperti: sei serie da cinque

inline constexpr int REPERTI = 30, SERIE = 6;
struct Reperto { const char *sigla, *nome, *testo; Rarita rarita; int valore; };
const Reperto& reperto(int k);                              // serie k / 5
const char* serie(int k);
int reperto_di(const std::string& sigla);                   // -1 se non esiste
int reperto_a_sorte(Rarita minima, int fortuna, Caso& c);

}  // namespace officina
