#pragma once
// Ciò che resta quando la notte finisce: esperienza, livelli e gradi, perizie, raccolta dei reperti, statistiche, albo.
// Si guadagna facendo, e ogni piano si chiude con una pagella; una notte vinta apre un rigore più duro.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/armi.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/pregi.hpp"
#include "nucleo/rifugio.hpp"

namespace officina {

class Mondo;
struct Spedizione;

// Le statistiche, nell'ordine in cui si leggono sul fascicolo
enum class Conto : std::uint8_t {
    notti, vinte, prima_alba, piani, cadute, secondi, metri,
    guardie, scelti, ufficiali, mutanti, cani, castellano, primario, fonditore, palombaro, capostazione, ricercatori,
    pistola, mitra, fucile, rotante, doppietta, balestra, segnalatore, lanciafiamme, lama, scoppi, altrui, ambiente,
    sparati, a_segno, testa, silenziose, sorprese, lontani, disarmati, subiti,
    segreti, casse, tesori, moneta, reperti, doppioni, rotti, studiati, perfette,
    voto_s, voto_a, voto_b, voto_c, voto_d, disegnate,
    incarichi, radio, carte, deposito, prigioniero, dispaccio, centrale, colture,
    dardi, accesi, abbagliati, sfondate,
    fulminati, pompate,
    travolti, segnalati, coperti, sfiorato,
    brecce, colonne, casse_rotte, divelte, ribaltati, lanci, centrati, sepolti, incendi, marchi,
    rientri, risparmi, riportate, lavori, contratti, giornaliere, serie_tiro,
    schiacciati, catena, lampadari, rialzati, smossi,
    ascoltate, notizie, nel_sonno, occupati, falene, riaccese,
    QUANTI
};
const char* nome(Conto c);                                  // come si legge
const char* chiave(Conto c);                                // come si scrive nel file

struct Pagella {
    struct Voce { std::string testo; int quante, punti; };
    bool superato = false, disegnata = false;
    char voto = 'D';
    int punteggio = 0;                                      // su cento
    std::array<int, 4> parti{};                             // scoperta (30), mestiere (35), pelle (20), tempo (15)
    std::vector<Voce> voci;                                 // prima ciò che si è fatto, poi i premi
    int grezza = 0, totale = 0, per_cento = 100;            // esperienza prima e dopo i moltiplicatori
    int prima = 0, dopo = 0;                                // esperienza di carriera
    std::vector<int> reperti, serie;                        // presi adesso; serie finite adesso
};

struct Rigore { const char *nome, *testo; };
const Rigore& rigore(int k);

struct Impresa {                                            // una riga dell'albo
    std::uint32_t seme = 0;
    int punti = 0, rigore = 0, piani = 0, minuti = 0, cadute = 0, livello = 1;
    bool finita = false;
    bool operator==(const Impresa&) const = default;
};

struct Carriera {
    static constexpr int LIVELLI = 40, GRADI = 10, RIGORI = 7, ALBO = 10;
    int esperienza = 0;
    Addestramento addestramento;
    std::array<int, REPERTI> pezzi{};                       // quante volte si è trovato ciascuno
    using Conti = std::array<std::int64_t, static_cast<std::size_t>(Conto::QUANTI)>;
    Conti conti{}, fuori{};                                 // fuori: la parte fatta su mappe proprie o ritoccate, che per gli obiettivi non vale
    std::array<int, OBIETTIVI> obiettivi{};                 // quando ciascuno è stato raggiunto, come 20261224; 0: non ancora
    std::array<std::uint8_t, MODELLI + 1> finiture{};       // come si vuole vedere ogni arma: 0 di serie
    std::array<std::uint16_t, MODELLI + 1> fogge{};         // le sezioni non di serie avute in mano, arma per arma
    std::uint8_t case_viste = 0;                            // le officine da cui venivano
    Arma compagna;                                          // quella con più nemici caduti, fra tutte quelle avute
    Modello preferita = Modello::niente;                    // quella con cui si comincia una notte
    bool addestrato = false;                                // ha finito la prima notte
    std::vector<std::string> voci;                          // le conversazioni ascoltate, con la loro sigla, in ordine
    bool sente(const std::string& sigla);                   // vero se è nuova
    int rigore_vinto = -1;                                  // il più duro portato a termine
    std::vector<Impresa> albo;
    Rifugio casa;                                           // il Mulino, e ciò che ci si tiene

    static int serve(int livello);                          // esperienza in tutto per arrivarci
    static int livello(int esperienza);
    int livello() const { return livello(esperienza); }
    int grado() const { return (livello() - 1) * GRADI / LIVELLI; }
    int liberi() const { return livello() - 1 - addestramento.spesi(); }
    bool impara(int k);                                     // spende un punto
    void dimentica() { addestramento = {}; }                // si ricomincia da capo, i punti tornano tutti
    int aperti() const { return rigore_vinto + 2 > RIGORI ? RIGORI : rigore_vinto + 2; }        // quanti rigori si possono scegliere
    std::uint32_t raccolta() const;
    bool completa(int serie) const;
    int confidenza(Modello m) const { return officina::confidenza(conto(static_cast<Conto>(static_cast<int>(Conto::pistola) + static_cast<int>(m) - 1))); }
    std::array<std::uint8_t, MODELLI + 1> mestiere() const;
    bool rifinisci(Modello m, int k);                       // una finitura per ogni grado di confidenza raggiunto
    bool preferisci(Modello m);                             // solo un'arma che si sente di casa; la stessa due volte: nessuna
    void arma_la_notte(Corredo& c) const;                   // ciò che la preferita aggiunge al corredo di partenza
    Vantaggi vantaggi(int rigore = 0) const;                // perizie, serie finite, e ciò che il rigore toglie
    std::int64_t conto(Conto c) const { return conti[static_cast<std::size_t>(c)]; }
    int fogge_viste() const;                                // su FOGGE * MODELLI
    int raggiunti() const;                                  // quanti obiettivi
    static Conti del_piano(const Mondo& m, int tic);        // le statistiche di un piano, chiuso o ancora in corso

    // Alla fine di un piano. `disegnata`: una mappa fatta a mano, che rende poco
    Pagella chiudi(const Mondo& m, int tic, int grandezza, int grado, int rigore, bool disegnata);
    static int punti(const Spedizione& s);                  // quanto vale una notte
    int registra(const Spedizione& s);                      // la notte finisce, bene o male: il posto nell'albo, -1 se non ci sta

    std::string scrivi() const;
    static std::optional<Carriera> leggi(const std::string& testo);
    bool operator==(const Carriera&) const = default;
};
const char* nome_grado(int grado);
Vantaggio premio(int serie, int& quanto);                   // che cosa dà una serie finita

}  // namespace officina
