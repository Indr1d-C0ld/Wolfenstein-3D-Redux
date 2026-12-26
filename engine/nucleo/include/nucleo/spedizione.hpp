#pragma once
// Una notte nel complesso: nove piani in tre distretti, dalle 22 all'alba. Dal seme nasce una mappa a bivi; di ogni piano
// si vedono prima quartiere, misura, rischio e guadagno. Qui sta tutto ciò che dura più di un livello, salvataggio compreso.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/animo.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"

namespace officina {


// Un punto della mappa a bivi
struct Piano {
    int riga = 0, colonna = 0;
    Quartiere quartiere = Quartiere::castello;
    Indole carattere = Indole::guarnigione;
    int grandezza = 2;
    std::uint32_t seme = 1;
    Incarico incarico = Incarico::nessuno;                  // il lavoro facoltativo; dove c'è un comandante nessuno
    std::vector<int> seguenti;                              // colonne della riga dopo a cui porta
    bool capo() const { return carattere == Indole::comando; }
    int durata() const;                                     // minuti di orologio che costa
    bool operator==(const Piano&) const = default;
};

// L'ufficiale che ti ha visto ed è rimasto vivo: al piano dopo ha un grado in più
struct Nemesi {
    std::string nome{};                                       // solo il cognome; vuoto: nessuno ti cerca
    int grado = 0;                                          // 1 tenente, 2 capitano, 3 maggiore
    Tempra tempra = Tempra::freddo;                         // è sempre lui, con il suo carattere
    std::string intero() const;
};

// Un piano provato, com'è andato: ciò che serve a raccontare la notte
struct Tentativo {
    int riga = 0, colonna = 0;
    bool superato = false;
    char voto = '-';
    int secondi = 0, abbattuti = 0, nemici = 0, silenziose = 0, sparati = 0, a_segno = 0, subiti = 0, salute = 0;      // salute: quella che restava
    Colpa colpa = Colpa::QUANTE;                            // chi l'ha fatto cadere
    Incarico fatto = Incarico::nessuno;
    std::array<int, static_cast<std::size_t>(Causa::QUANTE)> per_causa{};
    bool operator==(const Tentativo&) const = default;
};

struct Spedizione {
    static constexpr int RIGHE = 9, PER_DISTRETTO = 3;
    static constexpr int ALBA = 8 * 60;                     // minuti dalle 22: le sei
    static constexpr int RIPOSO = 45, RITIRATA = 30, CURA_RIPOSO = 40, CURA_AMICO = 35, FERITE_MASSIME = 50;
    enum class Stato : std::uint8_t { mappa, dentro, finita };

    explicit Spedizione(std::uint32_t seme = 1, int rigore = 0, int quartieri = QUARTIERI);
    static constexpr int QUARTIERI = 5;                     // la notte ne tocca tre; quelle cominciate prima delle Cisterne ne avevano tre in tutto, prima dello Scalo quattro

    // --- la mappa, sempre uguale per lo stesso seme
    std::uint32_t seme = 1;
    std::array<std::vector<Piano>, RIGHE> piani;
    const Piano& piano(int quale, int colonna) const { return piani[static_cast<std::size_t>(quale)][static_cast<std::size_t>(colonna)]; }
    const Piano& attuale() const { return piano(riga, strada[static_cast<std::size_t>(riga)]); }
    Quartiere distretto(int quale) const { return piani[static_cast<std::size_t>(quale)][0].quartiere; }

    int quartieri = QUARTIERI;
    int rigore = 0;                                         // quanto è dura questa notte: le regole stanno in carriera.cpp

    // --- dove si è arrivati
    Stato stato = Stato::mappa;
    int riga = 0;                                           // la riga in cui si sceglie, o quella in cui si sta giocando
    std::array<int, RIGHE> strada;                          // la colonna presa in ogni riga; -1 non ancora
    std::array<Incarico, RIGHE> compiuti{};                 // l'incarico finito in ogni riga: cambia la riga dopo
    int minuti = 0;
    Corredo corredo;                                        // ciò che si ha entrando nel piano
    Corredo arrivo;                                         // e ciò che si aveva arrivando alla sosta: decide lo scaffale della bottega
    Nemesi nemesi;
    Condotta fama;                                          // come giochi, per quel che ne sa il presidio
    std::uint16_t vendute = 0;                              // che cosa si è già preso nella bottega di questa sosta
    int ferite = 0;                                         // quanta vita, su cento, manca al comandante di questa riga dopo i tentativi andati male
    static constexpr std::size_t DIARIO = 60;               // più di così non si annota
    std::vector<Tentativo> diario;
    void vota(char voto) { if (!diario.empty()) diario.back().voto = voto; }
    int giorno = 0, contratto = -1;                         // la data, se è la notte del giorno; il contratto preso al Mulino
    int cadute = 0, soste = 0;                              // quante volte si è perso un piano; quante ci si è riposati
    int tempo = 0, abbattuti = 0, nemici = 0, segreti = 0, segreti_totali = 0, tesori = 0, tesori_totali = 0, punti = 0, silenziose = 0, traditi = 0;      // traditi: ufficiali che tornavano e non tornano più

    Incarico dono() const { return riga > 0 && riga < RIGHE ? compiuti[static_cast<std::size_t>(riga - 1)] : Incarico::nessuno; }      // ciò che vale nella riga in cui si è
    int incarichi() const;                                  // quanti compiuti questa notte
    bool aperto(int colonna) const;                         // ci si può andare adesso?
    int grado(const Piano& p) const;                        // quanto è forte il presidio, da 0 a 6: conta anche l'ora
    bool alba() const { return minuti >= ALBA; }
    std::string ora(int fra = 0) const;                     // "23:40", eventualmente fra qualche minuto
    Richiesta richiesta(const Piano& p) const;              // quello che serve al generatore

    void entra(int colonna);
    void prepara(Mondo& m) const;                           // mette nel piano appena aperto ciò che la notte si porta dietro
    void superato(const Mondo& m, int tic);                 // si esce vivi: si raccolgono i conti e si sale di una riga
    void caduto(const Mondo& m);                                          // si torna alla sosta: da lì si ritenta, si compra o si cambia strada; intanto la notte va avanti
    bool riposa();                                          // salute in cambio di tempo
    std::vector<Offerta> banco() const;                     // la bottega di questa sosta, con ciò che è già stato venduto
    bool acquista(std::vector<Offerta>& banco, std::size_t k);

    std::string scrivi() const;
    void annota(const Mondo& m, int tic);
    static std::optional<Spedizione> leggi(const std::string& testo);         // niente se il file è rovinato o di un'altra versione
};

// La notte in poche righe di testo, da copiare e mandare a chi fa il gioco: niente che dica chi gioca
struct Contorno { std::string versione; int livello = 1; };
std::string riepilogo(const Spedizione& s, const Contorno& c);

// Come finisce la notte, e perché
struct Finale { std::string titolo, testo; };
Finale finale(const Spedizione& s);

// Testi per chi deve scegliere
const char* titolo(Indole c);
const char* rischio(Indole c);
const char* guadagno(Indole c);
struct Comandante { Tipo tipo; const char *nome, *titolo, *avviso; };
const Comandante& comandante(Quartiere q);                  // chi comanda un distretto

}  // namespace officina
