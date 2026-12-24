#pragma once
// Una mappa in corso d'opera. Ogni gesto dell'editor è un'operazione di qui, e si può annullare.
// Nessuna finestra: l'editor chiama, le prove controllano.
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/mappa.hpp"

namespace officina {

struct Area {
    int x = 0, y = 0, w = 0, h = 0;
    bool vuota() const { return w <= 0 || h <= 0; }
    bool dentro(int cx, int cy) const { return cx >= x && cy >= y && cx < x + w && cy < y + h; }
    static Area tra(int x0, int y0, int x1, int y1) { return {x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1, (x0 < x1 ? x1 - x0 : x0 - x1) + 1, (y0 < y1 ? y1 - y0 : y0 - y1) + 1}; }
    bool operator==(const Area&) const = default;
};

// Di che cosa è fatta una sala
struct Materiale {
    Sup lato = Sup::pietra, alto = Sup::pietra_alta, pav = Sup::pavimento, sof = Sup::soffitto;
    float f = 0.0f, c = 1.0f;
    Cella::Asse volta = Cella::piana;
    float rialzo = 0.35f;
    bool cielo = false, bagnato = false;
    bool operator==(const Materiale&) const = default;
};

enum class Passaggio : std::uint8_t { porta, saracinesca, segreto, arco };
enum class Dove : std::uint8_t { parete, alto, pavimento, soffitto };      // quale superficie si stende

// Una cosa posata sulla mappa, da prendere col mouse
struct Preso {
    enum Che : std::uint8_t { niente, oggetto, nemico, luce, partenza } che = niente;
    int quale = -1;
    explicit operator bool() const { return che != niente; }
    bool operator==(const Preso&) const = default;
};

bool sta_appeso(const std::string& tipo);                  // pende dal soffitto
bool fa_luce(const std::string& tipo);                     // posarlo accende anche una luce

class Bozza {
public:
    static constexpr int MINIMO = 12, MASSIMO = 96;
    explicit Bozza(int w = 40, int h = 32);                 // tutta roccia, da scavare
    explicit Bozza(Mappa m);

    const Mappa& mappa() const { return m_; }
    std::uint32_t versione() const { return versione_; }    // cambia a ogni modifica
    bool cambiata() const { return versione_ != salvata_; }
    void salvata() { salvata_ = versione_; }

    // --- la storia. Un gesto con la stessa chiave del precedente continua quello: una pennellata, un cursore trascinato
    void gesto(const std::string& nome, int chiave = 0);
    void posa_penna() { chiave_ = 0; }
    bool annulla();
    bool ripeti();
    bool si_annulla() const { return !passato_.empty(); }
    bool si_ripete() const { return !futuro_.empty(); }
    const std::string& ultimo() const;                      // che cosa si annullerebbe
    void sostituisci(Mappa m);                              // una mappa intera al posto di questa: si annulla come il resto

    // --- muri e sale. Restituiscono quante celle sono cambiate, oppure falso e il motivo in perche()
    int scava(const Area& a, const Materiale& m);
    int mura(const Area& a, Sup lato, Sup alto);
    bool passaggio(int x, int y, Passaggio che, Serra serra = Serra::nessuna);
    bool comando(int x, int y, Uso che, int faccia = -1);   // leva, quadro o uscita, sulla faccia di un muro
    bool colonna(int x, int y);                             // la mette o la toglie
    bool ringhiera(int x, int y, int faccia);               // lo stesso, su un lato
    int stende(const Area& a, Sup s, Dove dove, int faccia = -1);
    int quota(const Area& a, float pavimento, float soffitto);      // quanto si alza o si abbassa
    int volta(const Area& a, Cella::Asse asse, float rialzo);
    int soletta(const Area& a, float sotto, float sopra, Sup s);    // sopra <= sotto: la toglie
    int bagna(const Area& a, bool si);
    int scopre(const Area& a, bool cielo);
    int scala(const Area& a, int verso, float da, float gradino);   // gradini che salgono verso una faccia: 0 ovest, 1 est, 2 nord, 3 sud
    bool ridimensiona(int w, int h, int dx, int dy);        // dx, dy: dove finisce ciò che c'è
    Materiale campione(int x, int y) const;                 // di che cosa è fatta quella cella
    const std::string& perche() const { return perche_; }

    // --- cose
    int posa(const std::string& tipo, float x, float y, float ang);
    int nemico(Posto p);
    int luce(Luce l);
    bool partenza(float x, float y, float ang);
    Preso cerca(float x, float y, float raggio, bool luci = true) const;
    Punto punto(const Preso& k) const;
    float verso(const Preso& k) const;
    bool sposta(const Preso& k, float x, float y);
    void gira(const Preso& k, float ang);
    void togli(const Preso& k);
    Preso doppia(const Preso& k, float dx, float dy);
    Mappa& cambia() { versione_ = ++ultima_; return m_; }             // per le proprietà di una cosa sola, dopo gesto()
    int svuota(const Area& a);                              // toglie le cose e lascia i muri

    // --- appunti
    struct Ritaglio { int w = 0, h = 0; std::vector<Cella> celle; std::vector<Oggetto> oggetti; std::vector<Posto> posti; std::vector<Luce> luci; };
    Ritaglio copia(const Area& a) const;
    int incolla(const Ritaglio& r, int x, int y);
    static Ritaglio specchia(const Ritaglio& r);            // ovest con est
    static Ritaglio ruota(const Ritaglio& r);               // un quarto di giro in senso orario

private:
    struct Voce { std::string nome; Mappa mappa; std::uint32_t versione; };
    bool interna(int x, int y) const { return x > 0 && y > 0 && x < m_.larghezza() - 1 && y < m_.altezza() - 1; }
    bool aperta(int x, int y) const { return m_.dentro(x, y) && !m_.at(x, y).muro; }
    float posa_a(const std::string& tipo, float x, float y, int salvo = -1) const;
    void rivesti(int x, int y);                             // le facce nude dei muri intorno prendono il materiale della cella
    void pulisci(int x, int y);                             // toglie l'uso di una cella, e la luce del suo comando
    void riposa(const Area& a, const std::vector<float>& prima);      // dopo un cambio di quote, le cose seguono il pavimento
    void fuori_dai_muri();
    bool no(const std::string& s) { perche_ = s; return false; }
    Mappa m_;
    std::vector<Voce> passato_, futuro_;
    std::uint32_t versione_ = 1, ultima_ = 1, salvata_ = 1;      // ultima_: il numero più alto mai dato
    int chiave_ = 0;
    std::string perche_;
};

}  // namespace officina
