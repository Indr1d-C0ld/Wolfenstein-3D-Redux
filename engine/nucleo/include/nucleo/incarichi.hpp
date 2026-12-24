#pragma once
// Gli incarichi: su ogni piano un lavoro che si può fare o lasciare. Si riconosce dagli oggetti posati sulla mappa, ha un gesto
// suo, si può compiere in più di un modo, e cambia il piano dopo. Qui la tavola e lo stato; le regole stanno in incarichi.cpp.
#include <array>
#include <string>

#include "nucleo/mappa.hpp"

namespace officina {

struct Mansione {
    const char *titolo, *come;                              // che cosa c'è da fare, e in che modo
    const char *dono, *dopo;                                // come si chiama ciò che ne viene, e che cosa cambia al piano dopo
    const char *oggetto, *finito;                           // su che cosa si lavora, e che aspetto prende dopo; niente per il dispaccio
    const char *gesto;                                      // ciò che si legge guardandolo
    int quanti, durata;                                     // quanti ce ne sono, e i tic con E premuto per ciascuno
};
const Mansione& mansione(Incarico i);
Incarico incarico_di(const std::string& oggetto);           // nessuno, se è un arredo qualunque
Incarico incarico_di(const Mappa& m);                       // il primo che si trova: oggetti, poi chi porta un dispaccio
int posati(const Mappa& m, Incarico i);                     // quanti oggetti di quell'incarico ci sono

// Come sta andando
struct Impegno {
    enum Stato : std::uint8_t { nessuno, aperto, fatto, mancato };
    static constexpr int INNESCO = 30 * 70;            // tic per allontanarsi dal deposito
    static constexpr int FUOCO = 24 * 70, ACCORTO = 8 * 70;             // un dispaccio brucia in dodici secondi, il doppio se intanto l'ufficiale combatte; ci pensa dopo quattro
    Incarico quale = Incarico::nessuno;
    Stato stato = nessuno;
    int fatti = 0, serve = 0;
    int mani = -1, gesto = 0;                               // la cosa su cui si sta lavorando, e i tic già messi
    bool carica = false, combinazione = false;              // ciò che si è trovato e serve
    int innesco = -1;                                       // tic allo scoppio
    int fuoco = 0;                                          // da quanto l'ufficiale sa di te
    int quando = 0;                                         // il tic in cui è finito, bene o male
    bool di_nascosto = false;                               // finito prima che qualcuno si accorgesse di chi gioca
    bool d_un_fiato = true;                                 // il gesto mai interrotto
    int spaccati = 0;                                       // quanti rotti invece che smontati
    bool in_corso() const { return stato == aperto; }
    int durata() const;                                     // i tic del gesto: con la combinazione in tasca il forziere si apre subito
};

}  // namespace officina
