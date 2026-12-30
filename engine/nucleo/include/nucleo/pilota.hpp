#pragma once
// Un giocatore simulato: cerca chiavi e comandi, apre porte, combatte ed esce. Serve alle prove, non al gioco.
#include <map>
#include <set>

#include "nucleo/mondo.hpp"

namespace officina {

// Due modi opposti di giocare, e quello di mezzo
enum class Stile : std::uint8_t { misto, ombra, assalto };

class Pilota {
public:
    // mano: errore di mira in radianti; riflessi: tic prima di reagire a chi compare
    explicit Pilota(std::uint32_t seme, float mano = 0.045f, int riflessi = 20, Stile stile = Stile::misto) : caso_(seme), mano_(mano), riflessi_(riflessi), stile_(stile) {}
    Comandi decidi(const Mondo& m);
    void svolge(bool v) { svolge_ = v; }                    // fa anche l'incarico, se ce n'è uno
    bool smarrito() const { return meta_.nodo < 0; }        // nessuna meta raggiungibile

private:
    struct Meta { int nodo = -1; Punto oggetto; float guarda = 0; bool comando = false; int cosa = -1; int quale = -1; bool tieni = false; };
    void verso(const Mondo& m, const Punto& q, Comandi& c, bool corri);
    Meta scegli(const Mondo& m) const;
    std::vector<int> strada(const Mondo& m, int da, int a) const;      // l'ombra evita ciò che le guardie guardano
    Caso caso_;
    bool svolge_ = true;
    float mano_, ex_ = 0, ey_ = 0;
    int riflessi_, visto_ = 0;
    Stile stile_;
    int gesto_ = 0;                                         // ricarica attiva: 0 da decidere, 1 la tenta giusta, 2 la sbaglia, 3 la lascia stare
    bool premuto_ = false;
    std::vector<int> strada_;
    Meta meta_;
    std::set<int> scartate_;                                // casse e armi a cui ha rinunciato
    std::map<int, int> insistito_;                          // quante volte in tutto si è scelta la stessa cosa: chi va e viene fra due se ne accorge
    int pazienza_ = 0, voluta_ = -1, intorno_ = 0;
    int ripensa_ = 0, fermo_ = 0, attesa_ = 0, schiva_ = 0, grilletto_ = 0;
    float lato_ = 1;
    int riparo_ = -1;                                       // dove aspetta che finisca una raffica troppo lunga
    Punto prima_;
    int agguato_ = -1, tenta_ = 0;                          // chi sta seguendo da dietro, e da quanto
    int buono_ = -1;                                        // l'ultima cella da cui si sapeva dove andare
    int chiuso_ = 0, sbarra_ = -1;                          // da quanto non sa dove andare, e quale arredo gli sbarra la via
    Punto ancora_;                                          // dove stava l'ultima volta che si è spostato davvero
    int da_ancora_ = 0, vaga_ = 0;
    float rotta_ = 0;
    static constexpr int TUTTI = -2;
    bool incerto_ = false;                                  // mentre mirava ha cambiato bersaglio
    Punto posto_;                                           // dove sta mentre guarda chi non sospetta, e da quanto
    int da_posto_ = 0;
    int calma_ = 0, lasciata_ = -1, lasciata_fino_ = 0;     // da quanto mira a chi non sa nulla, e chi ha lasciato perdere
};

}  // namespace officina
