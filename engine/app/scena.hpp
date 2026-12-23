#pragma once
// Dal mondo allo schermo: figure, lampi, arma in mano, interfaccia. Lo usano sia il gioco sia il banco di prova.
#include <memory>
#include <string>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa.hpp"
#include "grafica/risorse.hpp"
#include "grafica/squadra.hpp"
#include "grafica/tela.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

struct Aspetto { std::string nome, serie, palette; };

// Quale figura mostra un nemico: il nome senza la vista, e se le viste sono quelle del 1992 (otto) o le nostre (sedici).
// La serie classica usa i fotogrammi WL6 dove esistono da ogni lato, e quelli frontali solo se lo si ha davvero di fronte.
struct Aspetto_nemico { std::string nome; bool vecchia = false; };
Aspetto_nemico figura_nemico(const Guardia& a, std::size_t quale, bool classica, int vista16);
int vista_di(float ang, const Punto& p, const Punto& occhio, int viste);      // 0 di fronte, poi in senso orario

class Scena {
public:
    Scena(const std::string& dati, const Mappa& m, int fili);

    const std::vector<Aspetto>& aspetti() const { return aspetti_; }
    void aspetto(int i);                                    // cambia serie e palette al volo
    int aspetto() const { return attuale_; }
    const Palette& palette() const { return pal_; }

    void nuova();                                           // toglie i segni della partita precedente
    const Resa& resa() const { return resa_; }
    void tic(Mondo& m);                                     // eventi del passo appena simulato
    void vela(Tela& t, int x, int y, int w, int h) const;   // scurisce una zona, per i menu
    void disegna(Tela& t, const Mondo& m, float fra, bool in_mano = true);       // fra 0 e 1: quanto del prossimo passo è già trascorso
    void interfaccia(Tela& t, const Mondo& m, bool mirino);
    void pianta(Tela& t, const Mondo& m) const;             // la mappa di ciò che si è già visto
    float esposizione(const Mondo& m) const { return esposizione(m, m.g.p); }                 // quanta luce cade sul giocatore, 0..1
    float esposizione(const Mondo& m, const Punto& p) const;
    void messaggio(const std::string& s) { messaggio_ = s, da_messaggio_ = 0; }
    // zaino.cpp: targhette, inventario, bottega
    void zaino(Tela& t, const Mondo& m, int voce) const;    // voce: 0-2 armi, 3-8 tasche
    void bottega(Tela& t, const Corredo& c, const std::vector<Offerta>& v, int voce, int livello) const;

    enum Colore { nero, bianco, osso, grigio, fumo, inchiostro, rosso, ambra, verde, ciano, azzurro, COLORI };
    std::uint8_t colore(Colore c) const { return ui_[c]; }
    std::uint8_t colore(Rarita r) const { constexpr Colore v[] = {osso, verde, azzurro, ambra, rosso}; return ui_[v[static_cast<std::size_t>(r)]]; }
    const Carattere &piccolo, &medio, &grande;

private:
    struct Caratteri { Carattere a, b, c; };
    void arma(Tela& t, const Mondo& m, float fra);
    void targa(Tela& t, int x, int y, int w, int h, int veli = 1) const;
    void icona(Tela& t, const std::string& nome, int cx, int cy, int largo, int alto) const;       // un oggetto al centro del punto, alla copia più grande che ci sta
    int a_capo(Tela& t, const std::string& testo, int x, int y, int w, std::uint8_t c) const;       // va a capo e restituisce la y dopo l'ultima riga
    int carta(Tela& t, const Arma& a, const Arma* contro, int x, int y, int w) const;       // nome, rarità, misure, moduli e tratti; restituisce l'altezza
    void targhetta(Tela& t, const Mondo& m) const;          // ciò che si ha davanti e si può prendere con E
    void tasche(Tela& t, const Mondo& m) const;
    void gesti(Tela& t, const Mondo& m) const;              // ricarica attiva, parti colpite, granate vicine
    const Immagine& im(const std::string& n) const { return ris_.prendi(n); }
    std::string dati_;
    std::unique_ptr<Caratteri> car_;

public:
    float fov = 82.0f, dondolio = 1.0f;
    float gira = 0, alza = 0;                               // mouse già mosso ma non ancora entrato in un passo

private:
    std::vector<Aspetto> aspetti_;
    int attuale_ = -1;
    Palette pal_;
    Tabelle tab_;
    Risorse ris_;
    Squadra squadra_;
    Resa resa_;
    std::uint8_t ui_[COLORI] = {};
    std::uint8_t grani_[8] = {};
    std::vector<Figura> figure_;
    std::vector<Lampo> lampi_;
    struct Scoppio { Punto p; int da; };
    std::vector<Scoppio> scoppi_;
    std::string messaggio_;
    int da_messaggio_ = 10000;
    void scopri(const Mondo& m);
    void rivela(const Mondo& m);
    bool rivelata_ = false;
    std::vector<std::uint8_t> viste_;                       // celle gia' viste, per la pianta
    int chiavi_ = 0, tesori_ = 0;                           // gia' annunciati
    std::vector<Punto> prima_, ora_;                        // occhi e guardie agli ultimi due passi, per l'interpolazione
};

}  // namespace officina
