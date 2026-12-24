#pragma once
// L'editor di mappe dentro al gioco: una pianta con le superfici vere, gli strumenti a sinistra, le proprietà a destra.
// Si disegna e si reagisce nello stesso giro; di SDL non sa niente, così anche le prove possono muovere il mouse.
#include <string>
#include <utility>
#include <vector>

#include "nucleo/bozza.hpp"
#include "nucleo/generatore.hpp"
#include "scena.hpp"

namespace officina {

enum Tasto : int { t_invio = 256, t_esc, t_canc, t_indietro, t_tab, t_su, t_giu, t_sx, t_dx, t_f1, t_f2, t_f3, t_f4, t_f5, t_f6, t_f7, t_piu, t_meno };

// Mouse e tastiera in questo giro. Le lettere arrivano come caratteri minuscoli
struct Ingresso {
    int x = 0, y = 0, rotella = 0;
    bool sin = false, des = false, med = false;             // tenuti premuti
    bool preme = false, lascia = false, preme_des = false, lascia_des = false;
    bool maiusc = false, ctrl = false, spazio = false;
    int fx = 0, fy = 0;                                     // frecce tenute
    std::vector<int> tasti;
    std::string testo;                                      // ciò che si è scritto, in UTF-8
};

// Le mappe di chi gioca, in una cartella accanto alle opzioni
struct Disegnata { std::string file, titolo; };             // file: senza cartella e senza estensione
std::vector<Disegnata> disegnate(const std::string& cartella);

class Editor {
public:
    enum class Chiede { niente, esce, prova, giro, scena };       // scena: la mappa ha cambiato palette
    enum Strumento { seleziona, sala, muro, passaggi, comandi, superfici, quote, oggetti, nemici, luci, partenza, STRUMENTI };
    enum Pannello { p_strumento, p_mappe, p_mappa, p_genera, p_riempi, p_controllo, p_aiuto };

    explicit Editor(std::string cartella);
    static Mappa prima();                                   // per cominciare: due sale, una porta, l'uscita

    Chiede giro(Tela& t, const Scena& s, const Ingresso& in, double ora);
    const Bozza& bozza() const { return b_; }
    void comincia(Mappa m, const std::string& file = {});   // file: vuoto finché non la si salva
    bool apri(const std::string& file);
    bool salva();
    bool appena_salvata() { return std::exchange(salvata_, false); }                // una volta sola per salvataggio
    const std::string& file() const { return file_; }
    void avvisa(const std::string& s) { avviso_ = s, da_avviso_ = -1; }
    bool scrive() const { return campo_ != 0; }             // si sta battendo un testo
    Punto mirata() const { return mira_; }                  // da dove comincia il giro in 3D
    bool da_qui() const { return da_qui_; }                 // la prova parte dalla cella mirata e non dalla partenza
    void strumento(Strumento s);
    void pannello(Pannello p) { pannello_ = p, campo_ = 0; }
    void centra(float x, float y);
    void scala(int q);                                      // 8, 16, 32 o 64 punti per cella

private:
    // pianta
    void tela(const Ingresso& in);
    void pianta();
    void cella(int x, int y, int px, int py);
    void tessera(int px, int py, int w, int h, const Immagine& im, int tinta, int livello, int du = 0, int dv = 0);
    void cose();
    void soldato(const Posto& p, bool scelto);
    void freccia(int cx, int cy, float ang, int r, std::uint8_t c);
    void spettro();                                         // ciò che succederebbe premendo
    void lavora(const Ingresso& in);                        // il mouse sulla pianta
    void tocca(int x, int y);                               // una pennellata su una cella
    void applica(const Area& a);
    int px(float x) const { return CX + static_cast<int>(x * static_cast<float>(q_)) - ox_; }
    int py(float y) const { return CY + static_cast<int>(y * static_cast<float>(q_)) - oy_; }
    Punto accosta(const std::string& tipo, float x, float y) const;
    void scorciatoie(const Ingresso& in);
    // cornice
    void barra();
    void attrezzi();
    void stato();
    void pannelli();
    void pann_strumento(int y);
    void pann_selezione(int y);
    void pann_mappe(int y);
    void pann_mappa(int y);
    void pann_genera(int y);
    void pann_riempi(int y);
    void pann_controllo(int y);
    void pann_aiuto(int y);
    int pann_sup(int y, Sup& s);
    int pann_dosi(int y);
    bool pann_posto(int& y, Posto& p);
    bool pann_luce(int& y, Luce& l);
    // pezzi di interfaccia
    bool sopra(int x, int y, int w, int h) const { return in_.x >= x && in_.y >= y && in_.x < x + w && in_.y < y + h; }
    bool bottone(int x, int y, int w, int h, const std::string& s, bool acceso = false, const char* aiuto = "", bool abile = true);
    bool spunta(int x, int y, const std::string& s, bool& v, const char* aiuto = "");
    bool gradini(int x, int y, int w, const std::string& s, float& v, float passo, float minimo, float massimo, const char* aiuto = "", const char* dopo = "");
    bool gradini(int x, int y, int w, const std::string& s, int& v, int passo, int minimo, int massimo, const char* aiuto = "", const char* dopo = "");
    bool giostra(int x, int y, int w, const std::string& s, int& v, const std::vector<std::string>& voci, const char* aiuto = "");
    bool cursore(int x, int y, int w, const std::string& s, int& v, const char* aiuto = "");
    bool campo(int x, int y, int w, int id, std::string& s, const char* aiuto = "");
    bool quadretto(int x, int y, int l, Sup s, bool acceso, const char* aiuto = "");
    bool con_icona(int x, int y, int w, int h, const std::string& icona, bool acceso, const std::string& aiuto);
    void titolo(int y, const std::string& s);
    std::uint8_t c(Scena::Colore k) const { return s_->colore(k); }

    static constexpr int CX = 40, CY = 24, CW = 688, CH = 496, PX = 728, PW = 232;
    Bozza b_;
    std::string cartella_, file_;
    Tela* t_ = nullptr;
    const Scena* s_ = nullptr;
    Ingresso in_;
    double ora_ = 0;
    Chiede chiede_ = Chiede::niente;
    bool salvata_ = false;

    Strumento strumento_ = sala;
    Pannello pannello_ = p_strumento;
    int q_ = 16, ox_ = 0, oy_ = 0;
    float mx_ = 0, my_ = 0;                                 // il mouse, in celle
    int cx_ = 0, cy_ = 0, faccia_ = 0;
    bool su_ = false, preso_giu_ = false, sposta_ = false, trascina_ = false, gia_ = false;
    int x0_ = 0, y0_ = 0, sx_ = 0, sy_ = 0;                 // dove si è premuto: cella e schermo
    float fx0_ = 0, fy0_ = 0, dx_ = 0, dy_ = 0;
    int tratto_ = 0;
    Preso preso_;
    Area area_;
    Bozza::Ritaglio appunti_;
    bool incolla_ = false;
    Punto mira_;
    bool da_qui_ = false, nomi_ = true, vedi_luci_ = true;

    // ciò che lo strumento sta per fare
    Materiale mat_;
    int posto_sup_ = -1, preset_ = 0;                       // quale delle quattro superfici si sta scegliendo
    int passaggio_ = 0, comando_ = 2, dove_ = 0, forma_ = 0, verso_ = 1, gruppo_ = 0;
    Sup sup_ = Sup::legno, sol_ = Sup::grata;
    bool secchio_ = false, tappe_ = false;
    float passo_ = 0.25f, gradino_ = 0.2f, sotto_ = 1.0f, sopra_ = 1.1f, rialzo_ = 0.35f;
    std::string oggetto_ = "tavola";
    float ang_ = 1.5707963f;
    Posto posto_;
    Luce luce_{{0, 0, 0.9f}, 2.2f, 1.72f, 1.05f, 6.0f, Gruppo::elettrica};

    // generare e riempire
    Richiesta rich_;
    Riempimento riemp_;
    int mestiere_ = 0;
    int larga_ = 40, alta_ = 32;
    int conferma_ = 0;                                      // quale gesto che butta via qualcosa aspetta un secondo clic

    Rapporto esame_;
    std::uint32_t esaminata_ = 0, vista_ = 0;
    double da_modifica_ = 0;
    int riga_ = 0;                                          // da dove comincia l'elenco dei difetti, o delle mappe
    std::vector<Disegnata> elenco_;
    bool elenco_letto_ = false;
    int campo_ = 0;
    std::string aiuto_, avviso_;
    double da_avviso_ = -1;
};

}  // namespace officina
