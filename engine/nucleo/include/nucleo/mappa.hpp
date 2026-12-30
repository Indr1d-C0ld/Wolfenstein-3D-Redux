#pragma once
// Il mondo è una griglia. Ogni cella ha un pavimento e un soffitto propri e, se serve, una soletta sospesa (le passerelle).
// Misure in celle: 1.0 = 128 texel, circa due metri. x verso est, y verso sud, z verso l'alto.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace officina {

enum class Sup : std::uint8_t {
    niente, mattone, mattone_scuro, cemento, striscia, lamiera, rivetti, pavimento, pav_lamiera, grata, soffitto, trave, cassa, cassa_bassa,
    tubi, ventola, forno, neon, quadro, leva, saracinesca, uscita, colata, gradino, pilastro, cielo, selciato,
    // i muri di Wolfenstein 3D restaurati nella 023: immagini in data/locale/pareti.pak, altrimenti il ripiego di Scena
    pietra, pietra_alta, muschio, marmo, marmo_crepa, marmo_scarico, carta, blu, blu_alta, cella_blu, cella_ossa, legno, acciaio, divieto, porta_acciaio, mattone_rosso, mattone_misto, roccia, tessera, intonaco, grigio, binario,
    // le porte: battente semplice, con serratura d'oro, d'argento o magnetica, e lo stipite in cui scorrono
    porta, porta_oro, porta_arg, porta_mag, stipite,
    // le Cisterne: data/serie/cisterne.pak
    piastrella, calcare, vasca, fondo, condotta, manometri, oblo, pompa,
    // lo Scalo: data/serie/scalo.pak. Le rotaie sono un pavimento: da lì i treni sanno dove passare
    fuliggine, maiolica, banchina, rotaie_x, rotaie_y, galleria, orologio, tabellone, segnale,
    // ciò che si scopre dove qualcosa è crollato: data/serie/rovine.pak
    breccia, breccia_pietra, breccia_legno, calcinacci,
    // le superfici di casa: data/serie/rifugio.pak. L'uscio è una porta di legno senza serratura
    calce, graticcio, tavolato, sasso, cotto, parato, assito, ammattonato, solaio, uscio,
    QUANTE
};
const char* nome(Sup s);

enum class Uso : std::uint8_t { niente, leva, quadro, saracinesca, uscita, porta, segreto, pompa, segnale };
// Che cosa apre una porta: niente, una chiave, oppure la corrente staccata al quadro
enum class Serra : std::uint8_t { nessuna, oro, argento, magnete };

struct Cella {
    float f = 0.0f, c = 1.0f;      // pavimento e soffitto
    float s0 = 0.0f, s1 = 0.0f;    // soletta sospesa, presente se s1 > s0
    Sup pav = Sup::pavimento, sof = Sup::soffitto, lato = Sup::mattone, alto = Sup::mattone, cima = Sup::niente, sol = Sup::grata;
    float scarto = 0.0f;           // sposta in su le fasce lato/alto/cima, per mettere un comando ad altezza d'occhi
    bool muro = false, cielo = false, colata = false, bagnato = false;
    bool tondo = false;            // colonna cilindrica al centro della cella
    std::uint8_t ringhiera = 0;    // lati protetti: 1 ovest, 2 est, 4 nord, 8 sud
    // Volta a botte: c è l'imposta, l'arco sale di `rialzo` al centro della campata
    enum Asse : std::uint8_t { piana, lungo_x, lungo_y } volta = piana;
    std::uint8_t breccia = 0;      // un varco aperto a forza: 1 nel mattone, 2 nella pietra, 3 nel legno; chi disegna ne fa l'orlo spezzato
    float rialzo = 0.0f, chiave = 0.0f, mezza = 0.5f;      // chiave = centro della campata, mezza = metà larghezza
    Uso uso = Uso::niente;
    // Una porta scorre a metà cella: `porta` è il verso in cui la si attraversa, `varco` quanto è aperta (0 chiusa, 1 aperta)
    Asse porta = piana;
    Serra serra = Serra::nessuna;
    float varco = 0.0f;
    // Un muro fra due sale mostra a ciascuna la sua pelle: ovest, est, nord, sud. niente = lato e alto valgono per tutte
    std::array<Sup, 4> pelle{}, pelle_alta{};
    bool soletta() const { return s1 > s0; }
    bool chiusa() const { return porta != piana && varco < 0.9f; }
    float fondo() const { return uso == Uso::segreto ? 0.0f : f; }       // il pavimento di una parete segreta, una volta scesa
    // la bocca di una galleria poggia sui binari, che stanno un gradino sotto; quel che ha sopra resta in fila coi muri accanto
    float scarto_di(int faccia, float z) const { return pelle[static_cast<std::size_t>(faccia)] == Sup::galleria && scarto == 0.0f && z < 0.75f ? -0.25f : scarto; }
    Sup fascia(float z, int faccia) const {
        const auto k = static_cast<std::size_t>(faccia);
        if (z - scarto < (pelle[k] == Sup::galleria && scarto == 0.0f ? 0.75f : 1.0f)) return pelle[k] != Sup::niente ? pelle[k] : lato;
        return pelle_alta[k] != Sup::niente ? pelle_alta[k] : z - scarto < 2.0f || cima == Sup::niente ? alto : cima;
    }
    float piede() const { return soletta() ? s1 : f; }     // dove poggiano le ringhiere
    float sopra(float x, float y) const;                   // quota del soffitto in quel punto del mondo
    bool operator==(const Cella&) const = default;
};

struct Punto { float x = 0.0f, y = 0.0f, z = 0.0f; };

enum class Gruppo : std::uint8_t { fissa, elettrica, tremula, emergenza };
struct Luce { Punto p; float r = 1, g = 1, b = 1, raggio = 5; Gruppo gruppo = Gruppo::fissa; };

struct Oggetto { std::string tipo; Punto p; float ang = 0; };

// Chi abita la mappa
enum class Tipo : std::uint8_t { guardia, ss, ufficiale, mutante, cane, castellano, primario, fonditore, palombaro, capostazione, QUANTI };      // gli ultimi cinque comandano un distretto
const char* nome(Tipo t);
// l'inizio del nome delle sue figure: nei pacchetti un nome non passa i ventiquattro caratteri
inline std::string figura(Tipo t) { return std::string("n.") + (t == Tipo::capostazione ? "capostaz" : nome(t)); }
inline bool capo(Tipo t) { return t >= Tipo::castellano; }
// Il lavoro facoltativo di un piano. Non sta scritto nella mappa: lo dicono gli oggetti che ci sono (incarichi.hpp)
enum class Incarico : std::uint8_t { nessuno, radio, carte, deposito, prigioniero, dispaccio, centrale, colture, QUANTI };
const char* nome(Incarico i);
struct Sala { std::string nome; int x = 0, y = 0, w = 0, h = 0; };         // per la pianta, l'interfaccia e i controlli
struct Posto { Tipo tipo = Tipo::guardia; Punto p; float ang = 0; std::vector<Punto> ronda{}; bool rinforzo = false; std::vector<std::string> addosso{}; std::string chi{}; int grado = 0; bool dorme = false; };
// addosso: che cosa lascia cadere, oltre all'arma; chi: nome proprio, per chi ne ha uno; grado: quanto è più forte del solito; dorme: finché non lo chiamano

// Cosa ha incontrato un raggio. faccia: 0 ovest, 1 est, 2 nord, 3 sud (lato della cella colpita), 4 sopra, 5 sotto, 6 cielo
inline constexpr float RINGHIERA = 0.44f;                   // altezza delle ringhiere
inline constexpr float COLONNA = 0.40f;                    // raggio delle colonne
struct Colpito { bool preso = false; float t = 0; Punto p; int cx = 0, cy = 0, faccia = 0; };

class Mappa {
public:
    static Mappa carica(const std::string& percorso);   // lancia std::runtime_error
    static Mappa leggi(const std::string& testo);
    Mappa() = default;
    Mappa(int w, int h, const Cella& piena) : w_(w), h_(h), celle_(static_cast<std::size_t>(w) * h, piena) {}
    void completa();                                       // bordo chiuso e campate delle volte: da chiamare dopo aver scritto le celle
    std::string scrivi() const;                            // il testo che leggi() capisce

    int larghezza() const { return w_; }
    int altezza() const { return h_; }
    bool dentro(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_; }
    const Cella& at(int x, int y) const { return celle_[static_cast<std::size_t>(y) * w_ + x]; }
    Cella& at(int x, int y) { return celle_[static_cast<std::size_t>(y) * w_ + x]; }
    int indice(int x, int y) const { return y * w_ + x; }

    // Il piano su cui si appoggia chi ha i piedi a quota z e può salire di `passo`; -1000 se non c'è
    float appoggio(int x, int y, float z, float passo) const;
    // Il primo ostacolo sopra quella quota
    float tetto(int x, int y, float z) const;
    // Un corpo alto h, con i piedi a quota z, può stare in questa cella (salendo al massimo di `passo`)?
    bool passa(int x, int y, float z, float h, float passo) const;

    // Primo solido lungo da + dir * t, con t fino a `portata`
    Colpito raggio(const Punto& da, const Punto& dir, float portata) const;
    bool vede(const Punto& a, const Punto& b) const;
    float lungo(const Colpito& k) const;                   // posizione lungo la faccia, in celle del mondo

    // Incontri di una retta con la colonna e con la volta di una cella; -1 se non c'è
    static float colonna(int x, int y, float ox, float oy, float dx, float dy);
    static float arco(const Cella& c, float ox, float oy, float oz, float dx, float dy, float dz);
    // Il battente di una porta: distanza lungo la retta e posizione 0..1 sul battente; -1 se il raggio passa dal varco
    static float battente(const Cella& c, int x, int y, float ox, float oy, float dx, float dy, float& u);
    static int lato_colonna(float nx, float ny, float& u); // quadrante e posizione 0..1 lungo il quadrante

    Punto partenza;
    float partenza_ang = 0;
    std::array<float, 3> luna{0.35f, 0.25f, 0.9f};
    std::array<float, 3> luna_colore{0.30f, 0.42f, 0.70f}, ambiente{0.05f, 0.05f, 0.07f};
    std::vector<Luce> luci;
    std::vector<Oggetto> oggetti;
    std::vector<Posto> posti;
    std::string palette = "fonderia";                    // data/palette/<nome>.pal
    std::string titolo;                                   // come si chiama il posto
    int presidio = 0;                                     // quante guardie con l'opzione a 7; 0 = decide l'opzione
    std::vector<Sala> sale;
    // Le Cisterne: un solo pelo d'acqua per tutto il piano, che sale e scende fra due quote. È bagnato ciò che gli sta sotto
    float acqua_bassa = 0, acqua_alta = 0;
    bool acqua_ferma = false;                             // si comincia con le pompe ferme e l'acqua alta
    bool allagabile() const { return acqua_bassa < acqua_alta; }
    // Lo Scalo: ogni quanti secondi passa un treno (0: il solito), e se si comincia con la linea bloccata
    int treni = 0;
    bool linea_ferma = false;
    bool quieta = false;                                  // ognuno resta al suo posto: niente faccende, cambi e chiacchiere
    struct Vista { std::string nome; Punto p; float ang = 0, alzo = 0; bool corrente = true; };
    std::vector<Vista> viste;                             // punti di ripresa per il banco

private:
    int w_ = 0, h_ = 0;
    std::vector<Cella> celle_;
};

}  // namespace officina
