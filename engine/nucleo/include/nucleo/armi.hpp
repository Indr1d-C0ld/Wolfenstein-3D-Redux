#pragma once
// Armi, moduli, rarità, tasche e bottega. La rarità cambia come si usa un'arma: pezzi montati e tratti, più che danno.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/caso.hpp"
#include "nucleo/pregi.hpp"

namespace officina {

enum class Modello : std::uint8_t { niente, pistola, mitra, fucile, rotante, doppietta, balestra, segnalatore, lanciafiamme, QUANTI };
inline constexpr int MODELLI = static_cast<int>(Modello::QUANTI) - 1;
// Pistola e mitra; fucile e rotante; e quattro che servono a un'arma sola: si trovano dove si trovano le altre, se l'arma si ha
enum class Calibro : std::uint8_t { corto, lungo, pallettoni, dardi, razzi, miscela, QUANTI };
inline constexpr std::size_t CALIBRI = static_cast<std::size_t>(Calibro::QUANTI);
inline bool speciale(Calibro c) { return c > Calibro::lungo; }
enum class Modulo : std::uint8_t { niente, caricatore, calcio, mirino, silenziatore, canna, molla, QUANTI };
enum class Tratto : std::uint8_t { niente, ultimo, lesta, imboscata, recupero, freddo, QUANTI };

struct Arma {
    Modello modello = Modello::niente;
    Rarita rarita = Rarita::comune;
    std::array<Modulo, 2> moduli{};                         // il primo è il più vecchio: è quello che cede il posto
    std::array<Tratto, 2> tratti{};
    int colpi = 0;
    std::uint32_t seme = 0;                                 // com'è fatta: vedi fogge.hpp. 0: di serie
    int caduti = 0;                                         // quanti ne hai fatti cadere con questa, e solo con questa
    bool c_e() const { return modello != Modello::niente; }
    bool ha(Modulo m) const { return moduli[0] == m || moduli[1] == m; }
    bool ha(Tratto t) const { return tratti[0] == t || tratti[1] == t; }
    bool corta() const { return modello == Modello::pistola; }                     // sta nella fondina
    bool lesta() const { return corta() || modello == Modello::segnalatore; }      // si tiene con una mano: esce subito
    bool muta() const { return ha(Modulo::silenziatore) || modello == Modello::balestra; }       // né botto né vampata
    bool operator==(const Arma&) const = default;
};

// Di quanto una sezione non di serie cambia le misure, in percento. Ognuna dà qualcosa e chiede qualcosa
struct Foggia {
    int danno = 0, portata = 0, colpi = 0, passo = 0, ricarica = 0, cono = 0, moto = 0, rinculo = 0, rumore = 0;
    struct Misura { const char *nome, *testo; int Foggia::*dove; bool piu; };          // piu: di più è meglio
    static const std::array<Misura, 9> MISURE;
    Foggia& operator+=(const Foggia& a) { for (const Misura& m : MISURE) this->*m.dove += a.*m.dove; return *this; }
    bool operator==(const Foggia&) const = default;
};
inline constexpr std::array<Foggia::Misura, 9> Foggia::MISURE{{{"danno", "danno", &Foggia::danno, true}, {"portata", "portata", &Foggia::portata, true}, {"colpi", "colpi", &Foggia::colpi, true}, {"passo", "passo", &Foggia::passo, true}, {"ricarica", "ricarica", &Foggia::ricarica, false},
    {"cono", "dispersione", &Foggia::cono, false}, {"moto", "in corsa", &Foggia::moto, false}, {"rinculo", "rinculo", &Foggia::rinculo, false}, {"rumore", "rumore", &Foggia::rumore, false}}};

// Come si comporta un'arma, moduli e tratti compresi. I tempi sono in tic, gli angoli in radianti
struct Scheda {
    int danno = 0, sorte = 1, testa = 0;                    // colpo al corpo: danno + a sorte; alla testa: testa + a sorte
    int cadenza = 8, caricatore = 24, ricarica = 84, avvio = 0;
    float cono = 0.01f, moto = 0.006f, apre = 0.055f;       // precisione da fermi, in movimento, con il rinculo
    float calcio = 1.0f, rumore = 30.0f, peso = 1.0f, cala = 0.02f;
    bool automatica = true, trapassa = false;
    Calibro calibro = Calibro::corto;
    float preme = 0;                                        // quanto un colpo che passa vicino fa abbassare la testa
    float finestra = 0.5f;                                  // ricarica attiva: a che punto del gesto premere di nuovo
    float larga = 0.15f;                                    // e per quanto resta buono il momento
    int pallini = 1;                                        // quanti ne partono insieme
    enum Modo : std::uint8_t { colpo, dardo, razzo, getto } modo = colpo;          // ciò che non arriva subito vola: vedi Volo
    float gittata = 60.0f;                                  // oltre, non serve più a molto
};
Scheda scheda(const Arma& a);
Scheda scheda(const Arma& a, const Vantaggi& v);            // nelle mani di chi la usa
const char* nome(Modello m);
const char* nome(Modulo m);
const char* nome(Tratto t);
const char* spiega(Modulo m);
const char* spiega(Tratto t);
std::string nome(const Arma& a);                            // le uniche hanno un nome proprio
const char* storia(const Arma& a);                          // una riga, solo per le uniche
const char* immagine(Modello m);                            // l'oggetto a terra
bool adatto(Modello m, Modulo q);
bool adatto(Modello m, Tratto t);
int pregio(const Arma& a);                                  // per confrontare due armi: più alto, meglio
int prezzo(const Arma& a);

// Un'arma nuova, con il caricatore pieno. Le uniche sono sempre le stesse quattro, una per modello
Arma forgia(Modello m, Rarita r, Caso& c);
// Monta un pezzo; se i posti sono pieni restituisce quello che esce. Fino a Scelto la rarità segue il numero di moduli
struct Montaggio { bool fatto = false; Modulo tolto = Modulo::niente; };
Montaggio monta(Arma& a, Modulo q);

// La confidenza con un'arma cresce usandola, e resta da una notte all'altra: da 0 a 4, secondo quanti ne ha fatti cadere
inline constexpr std::array<int, 4> SOGLIE_MANO{10, 40, 120, 300};
int confidenza(std::int64_t caduti);
const char* nome_confidenza(int grado);
const char* spiega_confidenza(int grado);                   // che cosa dà in più rispetto a quello prima
inline constexpr int PER_COMINCIARE = 2;                    // da qui in su si può entrare con quell'arma in mano
// Le finiture: una di serie, una per ogni grado di confidenza. Cambiano solo l'aspetto
inline constexpr int FINITURE = 5;
const char* nome_finitura(int k);

struct Tasca {
    enum Tipo : std::uint8_t { vuota, cura, siero, modulo } tipo = vuota;
    Modulo quale = Modulo::niente;
};

// Ciò che passa da un livello al seguente
struct Corredo {
    std::array<Arma, 3> armi{Arma{Modello::pistola, Rarita::comune, {}, {}, 8}, Arma{Modello::mitra, Rarita::comune, {}, {}, 24}, Arma{}};      // una corta, due lunghe
    int mano = 1;
    std::array<int, CALIBRI> scorta{72, 0, 0, 0, 0, 0};     // colpi in tasca per calibro
    std::array<Tasca, 6> tasche{};
    int salute = 100, monete = 0;
    int granate = 1;
    int sfortuna = 0;                                       // casse aperte di seguito senza un pezzo Scelto o migliore
    std::uint16_t uniche = 0;                               // quelle già viste in questa spedizione
    int livello = 1;
    std::array<Indumento, Indumento::POSTI> vesti{};
    std::uint16_t unici = 0;                                // i capi unici già visti stanotte, per modello
    std::uint32_t raccolta = 0;                             // i reperti che si hanno già: un doppione vale solo moneta
    std::array<std::uint8_t, MODELLI + 1> mestiere{};       // la confidenza con ogni modello: viene dalla carriera
    Vantaggi innati, doti;                                  // ciò che si è imparato; e la somma con ciò che si indossa
    void rivesti() { doti = innati; for (const Indumento& a : vesti) a.somma(doti); }
    Indumento indossa(const Indumento& a) { Indumento& q = vesti[a.posto()]; const Indumento v = q; q = a, rivesti(); return v; }

    static constexpr std::array<int, CALIBRI> SCORTA_BASE{120, 90, 24, 12, 8, 240};
    static constexpr int GRANATE_BASE = 3;
    int massima(Calibro c) const { return doti.piu(Vantaggio::scorta, SCORTA_BASE[static_cast<std::size_t>(c)]); }
    int granate_massime() const { return GRANATE_BASE + doti[Vantaggio::granate]; }
    Scheda mia() const { return mia(arma()); }              // l'arma in mano, nelle mani di chi gioca
    Scheda mia(const Arma& a) const;
    int cura(int quanto);                                   // quanto si guarisce davvero
    Arma& arma() { return armi[static_cast<std::size_t>(mano)]; }
    const Arma& arma() const { return armi[static_cast<std::size_t>(mano)]; }
    int& riserva(Calibro c) { return scorta[static_cast<std::size_t>(c)]; }
    int riserva(Calibro c) const { return scorta[static_cast<std::size_t>(c)]; }
    int riserva() const { return riserva(scheda(arma()).calibro); }
    int aggiungi(Calibro c, int quanti);                    // quanti ne sono entrati davvero
    bool usa(Calibro c) const;                              // c'è un'arma che lo vuole
    int spartisci(bool scatola);                            // in ogni scatola di colpi c'è qualcosa per le armi speciali che si portano: quanti ne sono entrati
    void minimo(Calibro c);                                 // di ciò che un'arma speciale vuole, abbastanza per farla servire a qualcosa
    bool intasca(Tasca t);                                  // falso se le tasche sono piene
    int posto(const Arma& a) const;                         // dove finirebbe un'arma nuova
    int cede(const Arma& a) const;                          // in bottega, con calma: il posto libero o la peggiore delle due lunghe
    int seguente(int verso) const { int k = mano; do k = (k + 3 + verso) % 3; while (!armi[static_cast<std::size_t>(k)].c_e() && k != mano); return k; }       // la prossima arma che c'è
    const Arma* gemella(Modello m) const;                   // la migliore dello stesso modello che si ha già
};

// Prima di un livello: caricatori pieni e un minimo di colpi corti, così nessun seme lascia a mani vuote
inline constexpr int SCORTA_MINIMA = 72, SERBATOIO = 16;             // colpi in un caricatore trovato a terra
// Per calibro speciale: con quanti si trova l'arma, quanti ne dà una scatola, quanti un caricatore altrui, quanti la bottega
inline constexpr std::array<int, CALIBRI> PRIMI{0, 0, 10, 6, 4, 100}, DA_SCATOLA{0, 0, 3, 2, 1, 30}, DA_CARICATORE{0, 0, 1, 1, 0, 10}, DA_BOTTEGA{48, 30, 10, 6, 4, 100}, MINIMI{0, 0, 6, 4, 3, 60};
const char* nome(Calibro c);                                // come si legge accanto a un numero
const char* immagine(Calibro c);                            // l'oggetto a terra
void rifornisci(Corredo& c);

// Rarità di un pezzo: `minima` la decide il posto, `sfortuna` la memoria delle casse precedenti
Rarita sorteggia(Rarita minima, int sfortuna, bool unica_possibile, Caso& c, int fortuna = 0);

// Fra un livello e l'altro i tesori diventano moneta
struct Offerta {
    enum Tipo : std::uint8_t { arma, modulo, cura, siero, corti, lunghi, medico, granata, veste, speciali } tipo = cura;
    Arma pezzo{};                                           // per i colpi speciali, l'arma che li vuole
    Modulo quale = Modulo::niente;
    int costo = 0;
    bool venduta = false;
    Indumento capo{};
};
std::vector<Offerta> bottega(const Corredo& c, std::uint32_t seme);
int resto(const Corredo& c, const Offerta& o);              // quanto vale l'arma che si lascia in cambio
const char* impedimento(const Corredo& c, const Offerta& o);        // perché non si può comprare; nullptr se si può
bool compra(Corredo& c, Offerta& o);

}  // namespace officina
