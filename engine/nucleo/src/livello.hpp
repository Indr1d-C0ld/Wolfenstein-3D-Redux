#pragma once
// Dati di lavoro del generatore: non escono da nucleo/src.
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "nucleo/caso.hpp"
#include "nucleo/conti.hpp"
#include "nucleo/generatore.hpp"

namespace officina {

struct Dado : Caso {
    using Caso::Caso;
    int tra(int a, int b) { return a + fino(b - a + 1); }   // estremi compresi
    bool si(float p) { return uno() < p; }
    template <class T> const T& uno_di(const std::vector<T>& v) { return v[static_cast<std::size_t>(fino(static_cast<int>(v.size())))]; }
    template <class T> void mescola(std::vector<T>& v) { for (std::size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[static_cast<std::size_t>(fino(static_cast<int>(i)))]); }
};

struct Rett { int x = 0, y = 0, w = 0, h = 0; int area() const { return w * h; } };
struct Casella { int x = 0, y = 0; bool operator==(const Casella&) const = default; };

enum class Ruolo : std::uint8_t { corridoio, ingresso, montacarichi, refettorio, cucina, studio, caserma, celle, laboratorio, infermeria, armeria, magazzino, caldaia, cripta, cortile, tesoreria, cabina, arena, cisterna, pompe, stazione, rimessa, QUANTI };
const char* nome(Ruolo r);

struct Pelle { Sup lato = Sup::pietra, alto = Sup::pietra_alta, pav = Sup::pavimento, sof = Sup::soffitto; std::vector<Sup> accenti; };

struct Nodo {
    Rett r;
    bool corridoio = false, segreto = false;
    int zona = -1, premio = 0;                              // premio: 1 chiave d'oro, 2 d'argento, 3 leva, 4 quadro, 5 uscita
    Ruolo ruolo = Ruolo::corridoio;
    Pelle pelle{};
    float c = 1.3f;                                         // soffitto della sala
    std::vector<int> passaggi{};                            // lati aperti che la toccano
};

// Come si passa da un nodo all'altro
struct Lato {
    enum Tipo : std::uint8_t { muro, porta, arco, cancello, segreto };
    int a = 0, b = 0;
    std::vector<Casella> dove;                              // celle di muro in cui si può aprire
    bool lungo_x = false;                                   // si attraversa andando a est o a ovest
    Tipo tipo = muro;
    Serra serra = Serra::nessuna;
    std::vector<Casella> varco{};                           // le celle scelte
    int altro(int n) const { return n == a ? b : a; }
};

Pelle pelle_di(Ruolo r, Quartiere q, Dado& d);
struct Mestiere { Ruolo r; std::array<int, 5> peso; int min, max, lato; float c; };       // quanto è frequente nei cinque quartieri, e in che misure sta
extern const std::array<Mestiere, 17> MESTIERI;

class Livello {
public:
    Livello(const Richiesta& r, int tentativo);
    Livello(const Mappa& m, const Riempimento& r);          // adozione.cpp: una mappa che c'è già
    bool riempi();
    bool costruisci();                                      // falso se qualcosa non si incastra: si riprova
    Mappa mappa;
    std::string perche;

private:
    Dado flusso(int passo) const;                           // un flusso per ogni passo: cambiare il loot non sposta i muri
    bool no(const char* motivo) { perche = motivo; return false; }

    // pianta.cpp
    void dividi(Rett r, int livello, Dado& d);
    void corridoio(Rett r, Dado& d);
    void pianta();
    void lati();
    bool missione();
    bool varchi();
    // architettura.cpp
    void ruoli();
    void struttura();
    void posa_celle();
    void posa_varchi();
    void pelli();
    bool comando(int i, Uso u, Sup s, std::array<float, 3> colore, Dado& d);        // su quale parete di una sala sta un comando
    bool rotaie(int i, int s);                              // un binario lungo tutta la sala, a s celle dal lato: nasce e finisce in una galleria
    struct Bocca { Casella muro; int faccia, nodo; };       // la faccia è quella che guarda la sala
    std::vector<Bocca> bocche_;
    void segnaletica(int i, Dado& d);                       // semafori e campane accanto alle gallerie
    bool mura(const Nodo& n, const std::vector<Casella>& v);
    // allestimento.cpp
    void arreda();
    void arreda_sala(int i, Dado& d);
    void arreda_corridoio(int i, Dado& d);
    void bottino();
    void presidio();
    void comandante();                                      // chi comanda, nell'arena, e chi gli dorme accanto
    bool capo() const { return rich_.carattere == Indole::comando; }
    static bool vasta(const Nodo& n) { return !n.corridoio && !n.segreto && n.r.area() >= 108 && std::min(n.r.w, n.r.h) >= 9; }        // ci sta un'arena
    void dotazioni();                                       // che cosa porta addosso ogni nemico
    void casse();
    void preziosi();                                        // reperti e capi di vestiario
    void dosa();                                            // aggiunge o toglie ciò che chi genera ha chiesto
    void colma();
    bool incarico();                                        // posa_incarico.cpp: ciò su cui si lavora, o chi porta il dispaccio
    void viste();
    Mappa::Vista inquadra(int i, float porta);

    // adozione.cpp
    void riconosce();                                       // sale, passaggi e zone di una mappa disegnata da altri
    Ruolo adatto(const Nodo& n, Dado& d) const;
    void veste(int i, const Pelle& p);
    bool tocca(int i) const { return soli_.empty() || soli_[static_cast<std::size_t>(i)]; }

    // --- aiuti per l'allestimento
    enum Stato : std::uint8_t { libera, riservata, usata, piena };         // piena: non ci si passa
    Stato& stato(int x, int y) { return stato_[static_cast<std::size_t>(y * w_ + x)]; }
    int& di(int x, int y) { return di_[static_cast<std::size_t>(y * w_ + x)]; }
    bool dentro(int x, int y) const { return x > 0 && y > 0 && x < w_ - 1 && y < h_ - 1; }
    bool solido(int x, int y) { return !dentro(x, y) || di(x, y) < 0; }
    bool collegata(const Nodo& n);                          // le celle libere della sala formano un pezzo solo?
    std::vector<Casella> celle(int i, bool solo_libere = true);
    int verso_muro(int x, int y);                           // 0 ovest 1 est 2 nord 3 sud, -1 nessuno; mai verso una porta
    bool posa(const std::string& che, int x, int y, float ang, float dx = 0, float dy = 0, float z = -100);
    bool al_muro(const std::string& che, int i, Dado& d, float sporge = 0.0f, bool angolo = false);
    bool al_centro(const std::string& che, int i, Dado& d);
    bool a_terra(const std::string& che, int i, Dado& d);
    bool appendi(const std::string& che, int x, int y);
    bool lume(int x, int y, const char* che = "lume");
    void accendi(float x, float y, float z, std::array<float, 3> c, float raggio, Gruppo g) { mappa.luci.push_back({{x, y, z}, c[0], c[1], c[2], raggio, g}); }
    int quanti(int i) const;                                // oggetti nella sala
    std::vector<int> passi_da_partenza();

    Richiesta rich_;
    int tentativo_, w_ = 0, h_ = 0, inizio_ = -1, fine_ = -1, serrature_ = 0, grandi_ = 0;
    Quartiere q_ = Quartiere::castello;
    std::vector<Nodo> nodi_;
    std::vector<Lato> lati_;
    std::vector<int> di_;                                   // nodo di ogni cella, -1 muro, -2 varco
    std::vector<Stato> stato_;
    std::vector<char> soli_;                                // le sole sale su cui si può lavorare; vuoto: tutte
    Riempimento pieno_;
    bool a_mano_ = false;                                   // una mappa disegnata: senza serrature non ha prime sale tranquille
    bool quieta(const Nodo& n) const { return n.zona == 0 && !a_mano_; }
    std::size_t gia_ = 0;                                   // i nemici che c'erano già
    std::vector<Serra> ordine_;                             // la serratura di ogni zona dalla seconda in poi; nessuna = cancello con leva
};

}  // namespace officina
