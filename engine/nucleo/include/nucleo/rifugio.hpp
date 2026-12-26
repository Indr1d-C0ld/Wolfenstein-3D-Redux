#pragma once
// Il Mulino: ciò che c'è fra una notte e l'altra. Sette stanze da rimettere in piedi, le armi e i pezzi riportati, chi è stato
// liberato, i contratti e la notte del giorno. Aggiunge scelte, non forza: tutto quello che si porta via si paga.
#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

#include "nucleo/armi.hpp"
#include "nucleo/mappa.hpp"

namespace officina {

class Mondo;
struct Carriera;
struct Spedizione;

enum class Stanza : std::uint8_t { rastrelliera, banco, poligono, radio, dispensa, trofei, dormitorio, QUANTE };
inline constexpr int STANZE = static_cast<int>(Stanza::QUANTE), GRADI_STANZA = 3;
struct Lavoro { const char *nome, *rovina; std::array<const char*, GRADI_STANZA> opera; };      // com'è adesso, e che cosa dà ogni grado
const Lavoro& lavoro(Stanza s);

// Chi si è liberato nel complesso e ha trovato un letto qui
enum class Abitante : std::uint8_t { ada, bruno, elsa, tito, nora, livio, QUANTI };
inline constexpr int ABITANTI = static_cast<int>(Abitante::QUANTI);
struct Persona { const char *nome, *mestiere, *aiuto, *figura; int liberati; std::array<const char*, 4> battute; };
const Persona& persona(Abitante a);

// Ciò che ci si può mettere in tasca prima di partire
enum class Pacco : std::uint8_t { cassetta, fiala, granate, colpi, borsa, giubba, QUANTI };
inline constexpr int PACCHI = static_cast<int>(Pacco::QUANTI), COSTO_PACCO = 90;
struct Provvista { const char *nome, *testo, *immagine; };
const Provvista& provvista(Pacco p);

// Un impegno preso per tutta la notte. Si paga solo se si arriva in fondo
struct Contratto { const char *nome, *testo; int premio, quanto; bool limite; };       // limite: `quanto` non si deve superare, invece di raggiungerlo
inline constexpr int CONTRATTI = 12;
const Contratto& contratto(int k);
struct Avanzo { int fatto = 0, quanto = 0; bool perduto = false, onorato = false; };
Avanzo avanzo(int k, const Spedizione& s);

// Come si presenta una stanza. La sala viene per ultima
struct Tinteggio { std::uint8_t muro = 0, pavimento = 0, luce = 0; bool operator==(const Tinteggio&) const = default; };
struct Pelle { const char* nome; Sup lato, alto; };
struct Suolo { const char* nome; Sup pav; };
struct Chiarore { const char* nome; float r, g, b; };
inline constexpr int PELLI = 12, SUOLI = 6, LUMI = 6, ORNAMENTI = 13, ANGOLI = 6;
const Pelle& pelle(int k);
const Suolo& suolo(int k);
const Chiarore& lume(int k);
struct Ornamento { const char *nome, *oggetto; int costo; };
const Ornamento& ornamento(int k);                          // 0: niente

struct Giornata { int data = 0, punti = 0; bool operator==(const Giornata&) const = default; };

struct Rifugio {
    static constexpr int AL_PRIMO_GIORNO = 1200, PER_PIANO = 100, STORICO = 40, IN_ARRIVO = 6;
    int marchi = AL_PRIMO_GIORNO;
    std::array<std::uint8_t, STANZE> gradi{};
    std::vector<Arma> rastrelliera;
    std::vector<Modulo> cassetto;
    int scelta = -1;                                        // l'arma della rastrelliera da portare via la prossima volta
    std::uint8_t pacchi = 0;                                // un segno per pacco
    int contratto = -1;                                     // quello preso per la prossima notte
    std::array<Tinteggio, STANZE + 1> stile{{{2, 0, 0}, {4, 1, 2}, {3, 2, 2}, {5, 0, 0}, {6, 1, 0}, {5, 0, 2}, {0, 0, 1}, {1, 0, 0}}};
    std::array<std::uint8_t, ANGOLI> angoli{};
    std::array<int, CONTRATTI> onorati{};
    std::array<int, MODELLI + 1> tiro{};                    // il punteggio migliore al poligono, arma per arma
    std::vector<Giornata> giorni;                           // le notti del giorno finite, dalla più vecchia
    int fila = 0;                                           // la striscia più lunga di giorni di seguito

    int grado(Stanza s) const { return gradi[static_cast<std::size_t>(s)]; }
    int posti() const { const int g = grado(Stanza::rastrelliera); return g ? 4 * g : 2; }
    int cassetti() const { return 4 * grado(Stanza::banco); }
    int letti() const { return 2 * grado(Stanza::dormitorio); }
    bool ha(Pacco p) const { return pacchi >> static_cast<int>(p) & 1; }
    int fatte() const { int n = 0; for (int g : gradi) n += g; return n; }
    int di_fila(int oggi) const;                            // giorni di seguito fino a oggi, o a ieri
    const Giornata* del(int data) const;
    bool operator==(const Rifugio&) const = default;

    void scrivi(std::ostream& s) const;
    bool leggi(const std::string& parola, std::istream& q); // falso se la voce non è sua; se è guasta, lo dice il flusso
    void in_regola();                                       // riporta nei limiti ciò che si è letto
};

// --- chi c'è, e che cosa cambia
bool abita(const Carriera& c, Abitante a);
int abitanti(const Carriera& c);
int in_attesa(const Carriera& c);                           // liberati che verrebbero, se ci fosse un letto

// --- i lavori
int costo(const Carriera& c, Stanza s);                     // del prossimo grado; 0 se è finita
bool costruisci(Carriera& c, Stanza s);
bool arreda_angolo(Carriera& c, int angolo, int quale);     // quello che c'era si rivende a metà

// --- le armi e i pezzi
int stima(const Carriera& c, const Arma& a);                // quanto se ne ricava
int uscita(const Carriera& c, const Arma& a);               // quanto costa rimetterla in ordine e portarla via
bool vendi(Carriera& c, std::size_t k);
bool scegli(Carriera& c, std::size_t k);                    // la stessa due volte: nessuna
bool smonta(Carriera& c, std::size_t k, int posto);         // il pezzo va nel cassetto
bool rimonta(Carriera& c, std::size_t k, std::size_t pezzo);

// --- prima di partire
int quanti_pacchi(const Carriera& c);
bool prepara(Carriera& c, Pacco p);                         // lo mette o lo toglie
std::vector<int> bacheca(const Carriera& c);                // i contratti offerti stanotte
bool firma(Carriera& c, int k);
int spesa(const Carriera& c);                               // di ciò che si è scelto di portare
void parti(Carriera& c, Spedizione& s);                     // paga e mette tutto nel corredo; ciò che non si può pagare resta a casa

// --- al ritorno
struct Rientro {
    int moneta = 0, piani = 0, premio = 0;                  // in marchi di casa
    std::vector<Arma> armi;                                 // arrivate alla rastrelliera
    int pezzi = 0, contratto = -1;
    bool finita = false, onorato = false, del_giorno = false;
    int totale() const { return moneta + piani + premio; }
};
Rientro rincasa(Carriera& c, const Spedizione& s);          // una volta sola, quando la notte finisce o si lascia

// --- la notte del giorno
std::uint32_t seme_del_giorno(int aaaammgg);
int rigore_del_giorno(int aaaammgg);
int giorno_numero(int aaaammgg);                            // giorni da una data fissa, per contare quelli di fila
Spedizione notte_del_giorno(int aaaammgg);

// --- il luogo: mulino.cpp
struct Postazione {
    enum Che : std::uint8_t { partenza, lavori, stanza, abitante, album } che = lavori;
    int quale = 0;                                          // la stanza o l'abitante
    Punto p;
    float raggio = 1.35f;
};
Mappa mulino(const Carriera& c);
std::vector<Postazione> postazioni(const Carriera& c);
int davanti(const std::vector<Postazione>& v, const Punto& p, float ang);      // quale si ha davanti; -1 nessuna
void arreda(Mondo& m, const Carriera& c);                   // le armi sulla rastrelliera, e le regole di casa
void saluta(Mondo& m);                                      // chi abita si volta verso chi entra
Stanza stanza_di(const Punto& p);                           // QUANTE: la sala, o fuori

// --- il poligono
class Tiro {
public:
    static constexpr int DURATA = 30 * 70, PRONTI = 2 * 70;
    static constexpr float CENTRO = 0.70f;                  // l'altezza del centro, sopra i piedi del cavalletto
    bool comincia(Mondo& m, const Carriera& c, const Arma& a);
    bool tic(Mondo& m);                                     // vero quando la serie finisce
    void smetti(Mondo& m);
    bool aperto() const { return aperto_; }
    int resta() const { return resta_; }
    int punti() const { return static_cast<int>(punti_ + 0.5f); }
    int colpi() const { return colpi_; }
    int ultimo() const { return ultimo_; }                  // gli anelli dell'ultimo colpo, -1 se fuori
    int da_ultimo() const { return da_ultimo_; }
    Modello con() const { return con_; }
    static bool adatta(const Arma& a);                      // solo ciò che tira diritto
    static int anelli(const Punto& centro, const Punto& colpo);

private:
    struct Sagoma { std::size_t cosa = 0; Punto base; };
    std::vector<Sagoma> sagome_;
    bool aperto_ = false;
    int resta_ = 0, colpi_ = 0, ultimo_ = -1, da_ultimo_ = 1000, grado_ = 1, tempo_ = 0, sparati_ = 0;
    float punti_ = 0;
    Modello con_ = Modello::niente;
};
bool segna_tiro(Carriera& c, const Tiro& t);                // vero se è un primato

}  // namespace officina
