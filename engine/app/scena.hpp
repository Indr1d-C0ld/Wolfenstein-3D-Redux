#pragma once
// Dal mondo allo schermo: figure, lampi, arma in mano, interfaccia. Lo usano sia il gioco sia il banco di prova.
#include <array>
#include <memory>
#include <string>
#include <vector>

#include "casa.hpp"
#include "impostazioni.hpp"
#include "mod.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa.hpp"
#include "grafica/risorse.hpp"
#include "grafica/solidi.hpp"
#include "grafica/squadra.hpp"
#include "grafica/tela.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/lezioni.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/obiettivi.hpp"

namespace officina {

struct Aspetto { std::string nome, serie, palette; };           // palette: il file; vuoto se la dà una mod
// Le serie che il gioco distribuisce, dalla prima all'ultima: chi viene dopo copre chi c'era
inline constexpr const char* FILE_SERIE[] = {"originale.pak", "oggetti.pak", "soldati.pak", "capi.pak", "effetti.pak", "reperti.pak", "obiettivi.pak", "incarichi.pak", "arsenale.pak", "cisterne.pak", "scalo.pak", "rovine.pak", "fogge.pak", "rifugio.pak", "vita.pak"};

// Gli obiettivi appena raggiunti: si dicono uno alla volta, e aspettano se lo schermo non è quello giusto
struct Annunci {
    static constexpr int LARGO = 304, ALTO = 60;
    std::vector<int> fila;
    double da = -1;                                         // secondi da quando il primo è comparso; -1 se aspetta
    double dura() const { return fila.size() > 3 ? 2.6 : 5.0; }                    // se ne arrivano tanti insieme, si fa più in fretta
    void aggiungi(std::vector<int>& nuovi) { fila.insert(fila.end(), nuovi.begin(), nuovi.end()), nuovi.clear(); }
    bool giro(double dt) {                                  // vero quando ne compare uno: è il momento del suono
        if (fila.empty()) return false;
        if (da < 0) return da = 0, true;
        if ((da += dt) > dura()) fila.erase(fila.begin()), da = -1;
        return false;
    }
};

// Quale figura mostra un nemico: il nome senza la vista, e se le viste sono quelle del 1992 (otto) o le nostre (sedici).
// La serie classica usa i fotogrammi WL6 dove esistono da ogni lato, e quelli frontali solo se lo si ha davvero di fronte.
struct Aspetto_nemico { std::string nome; bool vecchia = false; };
Aspetto_nemico figura_nemico(const Guardia& a, std::size_t quale, bool classica, int vista16);
std::string figura_faccenda(const Mondo& m, std::size_t i);     // ciò che fa quando nessuno lo disturba: vita.cpp; vuoto se è di guardia
const char* in_mano(Modello m);                             // il nome delle sue immagini viste da chi la tiene
std::string figura_lavoro(const std::string& nome, int tempo);              // l'immagine di un oggetto d'incarico, in questo istante
int vista_di(float ang, const Punto& p, const Punto& occhio, int viste);      // 0 di fronte, poi in senso orario

const char* che_fa(Modello m);                             // una riga per arma: a che cosa serve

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
    void zaino(Tela& t, const Mondo& m, int voce) const;    // voce: 0-2 armi, 3-8 tasche, 9-12 ciò che si indossa (il secondo foglio)
    // fascicolo.cpp: la carriera a schermo intero, e la pagella di un piano
    enum Foglio { fg_grado, fg_perizie, fg_armi, fg_raccolta, fg_registro, fg_voci, fg_obiettivi, fg_albo, FOGLI };
    static std::vector<int> raccolte(const Carriera& c);     // i dialoghi già ascoltati, nell'ordine del copione
    void fascicolo(Tela& t, const Carriera& c, int foglio, int voce, bool conferma, const Fatti* finora = nullptr) const;       // finora: il piano e la notte in corso, per l'avanzamento
    void pagella(Tela& t, const Mondo& m, const Pagella& p, double da) const;       // da: secondi da quando si è aperta, per i numeri che corrono
    void quaderno(Tela& t, const Istruttore& i, int x, int y) const;               // lavori.cpp: le lezioni della prima notte, fatte e saltate
    void insegna(Tela& t, int grado, int cx, int cy, int alto) const;
    void armeria(Tela& t, const Carriera& c, int voce) const;                      // armeria.cpp: le otto armi, la confidenza, le finiture; da MODELLI in su, il catalogo di quell'arma
    void catalogo(Tela& t, const Carriera& c, Modello m) const;
    // traguardi.cpp: il foglio degli obiettivi, e l'avviso di quello appena raggiunto
    void obiettivi(Tela& t, const Carriera& c, int voce, const Fatti& f) const;
    void traguardo(Tela& t, const Annunci& a, int x, int y) const;                 // non disegna niente se non c'è nulla da dire
    std::uint8_t colore(Metallo m) const { constexpr Colore v[] = {grigio, rame, osso, ambra}; return ui_[v[static_cast<std::size_t>(m)]]; }
    void bottega(Tela& t, const Corredo& c, const std::vector<Offerta>& v, int voce, int livello, const std::string& avanti = "Livello seguente") const;

    // casa.cpp: i pannelli del Mulino, l'invito davanti alle cose, la serie al poligono
    void casa(Tela& t, const Carriera& c, const Pannello& p) const;
    void invito(Tela& t, const Carriera& c, const Postazione* q, const std::string& battuta, int chi) const;
    void al_tiro(Tela& t, const Carriera& c, const Tiro& q) const;

    // impostazioni.cpp: la schermata, e che cosa c'è sotto il mouse
    static constexpr int RIGA_I = 22, RIGHE_I = 16;
    struct Punto_i { int capitolo = -1, voce = -1, posto = 0; };       // posto: nei comandi la colonna, altrove -1 o 1 se si è sulle frecce
    int voci_i(int capitolo) const;
    Punto_i sotto_i(const Impostazioni& i, int capitolo, int scorre, int x, int y) const;
    void impostazioni(Tela& t, const Impostazioni& i, int capitolo, int voce, int posto, int scorre, bool attende, const std::string& detto, const std::function<std::string(int)>& lettera) const;

    // mod.cpp: la pagina delle mod
    static constexpr int RIGA_M = 36, RIGHE_M = 10;
    static constexpr int RIGA_C = 18, RIGHE_C = 20;
    int sotto_m(int quanti, int riga, int scorre, int x, int y) const;
    void materiali(Tela& t, const std::vector<Raccolta_m>& v, int voce, int scorre, double ora, const std::string& detto) const;
    void mod(Tela& t, const std::vector<Mod>& v, int voce, int scorre, const std::string& detto, bool cambiate, bool regole) const;
    std::vector<std::pair<std::size_t, std::string>> guai_mod;                     // le immagini che non hanno trovato posto: quale mod, e perché

    enum Colore { nero, bianco, osso, grigio, fumo, inchiostro, rosso, ambra, verde, ciano, azzurro, rame, COLORI };
    std::uint8_t colore(Colore c) const { return ui_[c]; }
    std::uint8_t colore(Rarita r) const { constexpr Colore v[] = {osso, verde, azzurro, ambra, rosso}; return ui_[v[static_cast<std::size_t>(r)]]; }
    const Carattere piccolo, medio, grande;

    // per chi disegna una pianta: l'editor
    const Immagine& superficie(Sup s) const;                // come sta sul muro, ferma
    const Tabelle& tabelle() const { return tab_; }
    void icona(Tela& t, const std::string& nome, int cx, int cy, int largo, int alto, int tinta = -1) const;       // tinta: solo la sagoma, di quel colore; un oggetto al centro del punto, alla copia più grande che ci sta
    int a_capo(Tela& t, const std::string& testo, int x, int y, int w, std::uint8_t c) const;       // va a capo e restituisce la y dopo l'ultima riga

    Abito abito(const Arma& a, const std::string& quadro) const;               // com'è vestita quest'arma, in questo istante
    void ritratto(Tela& t, const Arma& a, int cx, int y, int largo, int alto, bool intera = false) const;
    void ritratto(Tela& t, const Abito& a, int cx, int y, int largo, int alto, bool intera = false, const std::uint8_t* tavola = nullptr) const;       // proprio lei, com'è in mano

private:
    void arma(Tela& t, const Mondo& m, float fra);
    void lente(Tela& t, const Mondo& m) const;              // ciò che si vede con l'occhio al cannocchiale
    void segno_mirino(Tela& t, const Impostazioni& i, int cx, int cy, int apre, std::uint8_t c) const;
    std::uint8_t tinta_mirino(const Impostazioni& i) const { constexpr Colore v[] = {bianco, verde, ciano, ambra, rosso, nero}; return ui_[v[i.mirino_colore % 6]]; }
    int finitura(const Arma& a) const { return a.rarita == Rarita::unico ? FINITURE - 1 : finiture[static_cast<std::size_t>(a.modello)]; }       // le uniche sono sempre in parata
    void targa(Tela& t, int x, int y, int w, int h, int veli = 1) const;
    int carta(Tela& t, const Arma& a, const Arma* contro, int x, int y, int w, bool stretta = false) const;       // nome, rarità, misure, moduli e tratti; restituisce l'altezza
    int panno(Tela& t, const Indumento& a, const Indumento* contro, int x, int y, int w) const;       // lo stesso per un capo d'abbigliamento
    void grosso(Tela& t, const std::string& s, int x, int y, int k, std::uint8_t c, Allinea a = Allinea::sinistra) const;      // il carattere grande, ogni punto k volte
    void avvisi(Tela& t) const;                             // ciò che si è appena guadagnato
    std::string scorte(const Corredo& c, bool tutto) const; // colpi corti e lunghi, e quelli delle armi speciali che si portano
    void targhetta(Tela& t, const Mondo& m) const;          // ciò che si ha davanti e si può prendere con E
    void tasche(Tela& t, const Mondo& m) const;
    void indole(Tela& t, const Mondo& m) const;             // il carattere di chi si sta guardando
    // lavori.cpp: l'incarico del piano
    void incarico(Tela& t, const Mondo& m) const;           // che cosa c'è da fare, e com'è andata
    void lezione(Tela& t) const;                            // durante la prima notte prende il suo posto
    void tasto(Tela& t, const std::string& s, int& x, int y) const;               // un tasto disegnato; x va avanti
    int largo_incarico(const Mondo& m) const;               // quanto spazio prende in alto a sinistra quando è aperto per intero; 0 se è chiuso
    void conto_alla_rovescia(Tela& t, const Mondo& m) const;
    void gesto_lungo(Tela& t, const Mondo& m) const;        // davanti a ciò su cui si lavora
    void voci(Tela& t, const Carriera& c, int voce) const;  // la loro pagina nel fascicolo
    void pianta_note(Tela& t, const Mondo& m, int x0, int y0, int q) const;       // ciò che si è saputo ascoltando: vita.cpp
    void sottotitoli(Tela& t, const Mondo& m) const;
    void pianta_incarico(Tela& t, const Mondo& m, int x0, int y0, int q) const;
    void gesti(Tela& t, const Mondo& m) const;              // ricarica attiva, parti colpite, granate vicine
    const Immagine& im(const std::string& n) const { return ris_.prendi(n); }
    std::string dati_;
    std::shared_ptr<const Coperte> mod_;                    // quelle in uso quando la scena è nata
    std::string palette_;

public:
    Impostazioni imp;                                       // ciò che chi gioca ha scelto di vedere
    Legenda legenda;                                        // i tasti da scrivere negli inviti
    Incarico dono = Incarico::nessuno;                      // ciò che il piano di sotto ha lasciato a questo
    const Istruttore* scuola = nullptr;                     // la prima notte: chi insegna
    bool col_pad = false;                                   // quali tasti disegnare
    bool segue = true;                                      // dopo questo piano ce n'è un altro
    std::array<std::uint8_t, MODELLI + 1> finiture{};       // per ogni arma, quella scelta sul fascicolo
    float campo(const Giocatore& g) const;                  // il campo visivo di adesso, ingrandimento compreso
    float gira = 0, alza = 0;                               // mouse già mosso ma non ancora entrato in un passo

private:
    std::vector<Aspetto> aspetti_;
    int attuale_ = -1;
    Palette pal_;
    Tabelle tab_;
    Risorse ris_;
    Solidi solidi_;                                         // ciò che è girato, disegnato quando serve
    bool barile_suo_ = false;                               // una mod ha messo un barile suo
    Squadra squadra_;
    Resa resa_;
    std::uint8_t ui_[COLORI] = {};
    std::uint8_t grani_[10] = {};
    std::array<std::uint8_t, 8> acciaio_{};                 // dal più scuro al riflesso, per il tubo del cannocchiale
    std::vector<Figura> figure_;
    std::vector<Lampo> lampi_;
    struct Scoppio { Punto p; int da; };
    std::vector<Scoppio> scoppi_;
    struct Sbuffo { Punto p; Materia che; float forza; int da; bool specchio; };
    std::vector<Sbuffo> sbuffi_;                            // dove è appena arrivato un colpo
    float scossa_ = 0, calore_ = 0;                         // un'esplosione vicina scuote la vista; una canna calda fuma
    std::size_t cambiate_ = 0;                              // celle crollate già ridisegnate
    std::size_t buie_ = 0;                                  // lampade rotte già spente
    std::uint8_t pezzi_[static_cast<std::size_t>(Materia::QUANTE)] = {};       // il colore di una scheggia vista da lontano
    void velo(Tela& t, const Immagine& im, int x, int y) const;                // un'immagine a mezza trasparenza
    std::string messaggio_;
    int da_messaggio_ = 10000;
    void scopri(const Mondo& m);
    void rivela(const Mondo& m);
    bool rivelata_ = false;
    std::vector<std::uint8_t> viste_;                       // celle gia' viste, per la pianta
    mutable Corredo chi_;                                   // di chi si stanno leggendo le misure delle armi
    struct Avviso { Merito::Tipo che; int quante, punti, da; };
    std::vector<Avviso> avvisi_;
    int chiavi_ = 0, tesori_ = 0;                           // gia' annunciati
    std::vector<Punto> prima_, ora_;                        // occhi e guardie agli ultimi due passi, per l'interpolazione
};

}  // namespace officina
