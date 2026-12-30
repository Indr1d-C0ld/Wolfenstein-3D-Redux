#pragma once
// Le mod: cartelle con immagini, suoni, palette, mappe e regole, che coprono quelle del gioco senza toccarne i file.
//   mod/<nome>/mod.txt        nome, autore, versione, gioco, richiede, descrizione
//   mod/<nome>/immagini/*.png  col nome dell'immagine che coprono; ancore.txt per il punto d'appoggio
//   mod/<nome>/suoni/*.wav     mod/<nome>/palette/*.pal o *.gpl     mod/<nome>/mappe/*.map     mod/<nome>/regole.txt     mod/<nome>/voci.txt
// Un file sbagliato si salta e si dice qual è: una mod guasta non ferma mai il gioco.
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "grafica/palette.hpp"
#include "grafica/risorse.hpp"
#include "nucleo/regole.hpp"

namespace officina {

struct Mod {
    std::string id, cartella;                               // id: il nome della cartella
    std::string nome, autore, versione, gioco, descrizione;
    std::vector<std::string> richiede;
    bool del_gioco = false;                                 // viene con il gioco: sta nella cartella dei dati
    bool accesa = false, rotta = false;                     // rotta: non si può accendere
    int immagini = 0, suoni = 0, palette = 0, mappe = 0, voci = 0;
    bool regole = false;
    std::vector<std::string> guai;                          // detti a chi l'ha scritta: file e motivo
    bool vuota() const { return !immagini && !suoni && !palette && !mappe && !voci && !regole; }
};

// Ciò che le mod accese mettono sopra al gioco, già letto e controllato
struct Coperte {
    struct Figura { std::string nome; Risorse::Grezza g; bool ancora = false; std::size_t di = 0; };      // di: quale mod
    std::vector<Figura> figure;
    std::map<std::string, Palette> palette;
    std::map<std::string, std::string> suoni;               // nome -> file
    std::vector<std::pair<std::string, std::string>> mappe; // file, titolo da mostrare
    Regole regole = di_serie();
    bool cambia_regole = false;
    Copione voci;                                           // i dialoghi in più, o al posto di quelli del gioco
};
std::shared_ptr<const Coperte> coperte();                   // quelle in uso; mai nullo
std::vector<std::string> usa_voci(const std::string& dati, const Coperte& c);        // il copione del gioco con sopra quello delle mod; restituisce ciò che non va nel primo
void coperte(std::shared_ptr<const Coperte> c);             // le mette in uso, regole comprese: solo a partita chiusa

class Officina_mod {
public:
    // `sua` è la cartella di chi gioca, `del_gioco` quella nei dati; `scelte` il file che ricorda quali e in che ordine
    Officina_mod(std::string sua, std::string del_gioco, std::string scelte, std::string versione);
    void cerca();                                           // rilegge le cartelle; chi c'era resta acceso e al suo posto
    std::vector<Mod>& tutte() { return v_; }
    const std::vector<Mod>& tutte() const { return v_; }
    bool cambia(std::size_t k);                             // accende o spegne; falso se non si può
    bool sposta(std::size_t k, int verso);                  // chi sta più in basso copre chi sta sopra
    std::shared_ptr<const Coperte> prepara(const std::function<void(const std::string&)>& prima = {});      // legge i file delle mod accese e segna i guai; `prima` riceve l'id di ognuna, prima di aprirla
    std::vector<std::string> spegni(const std::vector<std::string>& chi);      // quelle con cui l'ultimo avvio è caduto; restituisce i nomi di quelle che erano accese
    std::vector<std::string> chi_accese() const;            // gli id
    bool scrivi() const;
    std::string nuova();                                    // una mod da cui partire: restituisce la cartella, o niente
    std::string accese(bool solo_regole = false) const;     // i nomi, per il riepilogo
    const std::string& cartella() const { return sua_; }
    void guaio(std::size_t k, const std::string& s);
    void rapporto() const;                                  // avvisi.txt, accanto alle mod: che cosa non va, tutto

private:
    Mod leggi(const std::string& cartella, bool del_gioco) const;
    void legami();                                          // richieste e ordine
    std::string sua_, del_gioco_, scelte_, versione_;
    std::vector<Mod> v_;
};

bool prima_di(const std::string& a, const std::string& b);  // confronta due versioni: 0.9 viene prima di 0.10
Palette leggi_palette(const std::string& file);             // .pal di 768 byte o .gpl di GIMP; lancia std::runtime_error
Risorse::Grezza riduci(const std::vector<std::uint8_t>& rgba, int w, int h);         // a non più di 250 colori suoi, per colonne
// Copia come PNG le immagini del gioco il cui nome comincia così; quante ne ha scritte
int estrai(const std::string& dati, const std::string& prefisso, const std::string& cartella, bool gruppo = false);      // gruppo: quel nome, o quel nome e un punto

// I materiali del gioco, a gruppi, per guardarli e copiarli da dentro il gioco
struct Raccolta_m { std::string nome; std::vector<std::string> voci; bool immagini = true; };        // immagini falso: una cartella di file, suoni palette mappe
std::vector<Raccolta_m> materiali(const std::string& dati);
int copia(const std::string& dati, const Raccolta_m& g, const std::string& cartella);

}  // namespace officina
