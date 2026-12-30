#pragma once
// Obiettivi: centosessanta, otto per ognuno dei venti capitoli. Ciascuno misura qualcosa che il gioco già conosce — le statistiche
// di carriera, il piano in corso, la notte, una mappa disegnata — e si raggiunge quando la misura arriva a `quanto`.
// Le date stanno nella carriera; qui stanno la tavola, le misure e chi le controlla nel momento giusto.
#include <array>
#include <cstdint>
#include <vector>

namespace officina {

class Mondo;
struct Carriera;
struct Pagella;
struct Rapporto;
struct Spedizione;
struct Corredo;
enum class Conto : std::uint8_t;

enum class Capitolo : std::uint8_t { notte, comandanti, ombra, assalto, armi, materia, segreti, raccolta, guardaroba, rigori, mestiere, incarichi, arsenale, cisterne, scalo, rovine, armaioli, mulino, fisica, vita, editor, QUANTI };
enum class Metallo : std::uint8_t { ferro, bronzo, argento, oro, QUANTI };       // quanto costa arrivarci
const char* nome(Capitolo c);
const char* nome(Metallo m);

inline constexpr int PER_CAPITOLO = 8, OBIETTIVI = PER_CAPITOLO * static_cast<int>(Capitolo::QUANTI);

// Ciò che si vede per un tic solo e serve ricordare fino alla fine del piano
struct Taccuino {
    int fila = 0, insieme = 0;                              // nemici di fila, mai più di quattro secondi l'uno dall'altro; caduti nello stesso scoppio
    bool vino = false, vapore = false, nascosto = false;    // una botte bucata, un tubo che sfiata, un caduto portato al buio
    std::uint32_t materie = 0;                              // su che cosa è finito un colpo
    bool segna(const Mondo& m);                             // vero se c'è qualcosa di nuovo

private:
    int preso_ = -1;                                        // chi si sta trascinando, e quanta luce aveva addosso
    float luce_ = 0;
    int ultimo_ = -10000, seguito_ = 0;                     // quando è caduto l'ultimo, e quanti di fila fin lì
};

// Ciò che si sa nel momento in cui si controlla. Manca quello che non c'è: fuori da un piano non c'è un mondo
struct Fatti {
    const Carriera& carriera;
    const Mondo* mondo = nullptr;                           // il piano in corso, o quello appena chiuso
    const Taccuino* note = nullptr;
    const Pagella* pagella = nullptr;                       // solo quando il piano si chiude: le statistiche sono già in carriera
    const Spedizione* notte = nullptr;
    const Rapporto* bozza = nullptr;                        // l'esame di una mappa appena salvata nell'editor
    int mappe = 0;                                          // quante mappe proprie ci sono
    bool comprato = false;                                  // si è appena preso qualcosa in bottega
    std::array<std::int64_t, 104> vivi{};                    // le statistiche del piano in corso, non ancora in carriera

    std::int64_t di(Conto c) const;                         // in tutto, senza le mappe fatte in casa
    bool superato() const;                                  // si è appena usciti vivi da un piano che conta
    bool finita() const;                                    // la notte è arrivata in fondo
    bool comando() const;                                   // il piano ha un comandante
    const Corredo* corredo() const;
};

struct Obiettivo {
    const char *sigla, *nome, *testo;
    Metallo metallo;
    bool nascosto;
    std::int64_t quanto;
    std::int64_t (*misura)(const Fatti&);
};
const Obiettivo& obiettivo(int k);                          // capitolo k / PER_CAPITOLO
inline Capitolo capitolo(int k) { return static_cast<Capitolo>(k / PER_CAPITOLO); }
int obiettivo_di(const char* sigla);                        // -1 se non esiste
std::int64_t avanzamento(int k, const Fatti& f);            // da 0 a quanto

// Da dove viene il piano che si gioca: solo i primi due contano; una mappa propria vale per il suo capitolo, le altre per nessuno
enum class Origine : std::uint8_t { notte, livello, propria, ritoccata, prova };

// Controlla gli obiettivi nei momenti in cui possono cambiare, e tiene in fila quelli nuovi per chi li annuncia
class Cronista {
public:
    explicit Cronista(Carriera& c) : c_(c) {}
    void data(int aaaammgg) { data_ = aaaammgg; }
    void comincia(Origine o) { origine_ = o, note_ = {}; }
    bool tic(const Mondo& m, const Spedizione* s);          // dopo ogni tic; vero se ce n'è uno nuovo
    bool chiude(const Mondo& m, const Pagella& p, const Spedizione* s);          // dopo Carriera::chiudi, prima che la notte vada avanti
    bool notte(const Spedizione& s, bool comprato = false);                      // alla sosta, alla fine, in bottega
    bool compra();                                          // nella bottega fra due livelli soli
    bool carriera() { return guarda({c_}); }                // le perizie, e i profili di prima che gli obiettivi ci fossero
    bool disegna(const Rapporto& r, int mappe);             // una mappa salvata nell'editor
    Fatti fatti(const Mondo* m, const Spedizione* s) const;                      // per mostrare a che punto si è
    std::vector<int> nuovi;

private:
    bool guarda(const Fatti& f, bool solo_editor = false);
    Carriera& c_;
    Taccuino note_;
    Origine origine_ = Origine::notte;
    int data_ = 20000101;
};

}  // namespace officina
