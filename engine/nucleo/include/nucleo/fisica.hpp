#pragma once
// Corpi rigidi a sei gradi di libertà: massa, inerzia, urti, attrito, pile, sonno, acqua, catene.
// Non sa nulla del gioco: conosce la mappa e i corpi, e racconta gli urti che ci sono stati.
// Solo le quattro operazioni e la radice quadrata, che ogni processore arrotonda allo stesso modo: stesso seme, stesso risultato dappertutto.
#include <cmath>
#include <cstdint>
#include <vector>

#include "nucleo/mappa.hpp"

namespace officina {

inline Punto operator+(const Punto& a, const Punto& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Punto operator-(const Punto& a, const Punto& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Punto operator*(const Punto& a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float scalare(const Punto& a, const Punto& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Punto vettore(const Punto& a, const Punto& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float lunghezza(const Punto& a) { return std::sqrt(scalare(a, a)); }

// Come è girato un corpo
struct Verso {
    float w = 1, x = 0, y = 0, z = 0;
    static Verso attorno(const Punto& asse, float ang);     // asse di lunghezza uno
    static Verso piano(float ang) { return attorno({0, 0, 1}, ang); }      // in piedi, rivolto da quella parte
};
Verso operator*(const Verso& a, const Verso& b);
// I tre assi del corpo visti dal mondo: davanti, di lato, in su
struct Assi {
    Punto x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    Punto fuori(const Punto& p) const { return x * p.x + y * p.y + z * p.z; }                              // dal corpo al mondo
    Punto dentro(const Punto& p) const { return {scalare(x, p), scalare(y, p), scalare(z, p)}; }           // dal mondo al corpo
};
Assi assi(const Verso& q);

// Una scatola (mezze misure) o un cilindro con l'asse in su (raggio in x e y, mezza altezza in z)
struct Sagoma {
    enum Tipo : std::uint8_t { scatola, cilindro } tipo = scatola;
    Punto m{0.1f, 0.1f, 0.1f};
    float baricentro = 0;                                   // quanto il peso sta sotto (negativo) o sopra il centro, in celle
};

struct Corpo {
    static constexpr int MONDO = -1;
    int cosa = -1;                                          // l'arredo che rappresenta; -1 per una scheggia
    std::uint8_t pezzo = 0;                                 // per una scheggia: quale
    Sagoma s;
    Punto p, v, w;                                          // baricentro, celle al secondo, radianti al secondo
    Verso q;
    Assi a;
    float massa = 1, inv = 1;                               // inv 0: non si muove
    Punto inerzia{1, 1, 1};                                 // l'inversa, lungo i suoi assi
    float attrito = 0.55f, rimbalzo = 0.15f, volve = 0.6f;  // volve: quanto fatica a rotolare
    float densita = 2.0f;                                   // rispetto all'acqua: sotto uno galleggia
    int calmo = 0;                                          // tic da quando è quasi fermo
    bool dorme = false, tolto = false, tocca = false;       // tocca: appoggia su qualcosa
    int da = 0;                                             // tic da quando è stato scagliato o urtato
    bool mio = false;                                       // l'ha mosso chi gioca
    std::uint64_t presi = 0;                                // chi ha già colpito da quando si è mosso: una volta ciascuno
    bool appeso = false;                                    // una catena lo tiene
    Punto gancio, anello;                                   // dove, nel mondo e sul corpo
    float catena = 0;

    void pesa(float chili);                                 // massa e inerzia dalla sagoma
    Punto centro() const { return p - a.z * s.baricentro; } // il centro della sagoma
    Punto mezze() const;                                    // mezze misure della scatola che lo contiene, lungo gli assi del mondo
    float sotto() const { return centro().z - mezze().z; }
    float sopra() const { return centro().z + mezze().z; }
    Punto velocita(const Punto& q_) const { return v + vettore(w, q_ - p); }
    void spinta(const Punto& dove, const Punto& j);         // un colpo: chili per celle al secondo
    float inerte(const Punto& dove, const Punto& n) const;  // quanto cede lì, in quella direzione: l'inversa della massa apparente
    float distanza(const Punto& q_, Punto* n = nullptr) const;       // dalla sua superficie, negativa dentro; n: verso fuori
    bool raggio(const Punto& o, const Punto& d, float fine, float& t) const;
    float energia() const;
};

// Un urto fra due corpi, o fra un corpo e il mondo
struct Botta { int a = 0, b = Corpo::MONDO; Punto p, n; float forte = 0, spinta = 0; int cella = -1, faccia = 4; };       // n: da b verso a; forte: celle al secondo

class Fisica {
public:
    std::vector<Corpo> corpi;
    std::vector<Botta> botte;                               // solo dell'ultimo passo
    float gravita = 9.0f;
    float pelo = -9;                                        // il livello dell'acqua
    int svegli = 0, contatti = 0;                           // per le misure

    int aggiungi(Corpo c);                                  // riusa i posti liberi
    void togli(int k);
    void sveglia(int k);
    void sveglia(const Punto& p, float raggio);
    void passo(const Mappa& m, float dt);
    std::uint64_t firma(std::uint64_t h) const;

private:
    struct Contatto {
        int a = 0, b = 0; std::uint32_t chiave = 0;
        Punto n, u, t, ra, rb;                              // bracci nel sistema di ciascun corpo; con il mondo rb è il punto fermo
        float stacco = 0, mn = 0, mu = 0, mt = 0, jn = 0, ju = 0, jt = 0, massimo = 0, prima = 0, attrito = 0, rimbalzo = 0;
        int cella = -1, faccia = 4;
    };
    struct Ricordo { std::uint64_t k; float jn, ju, jt; };
    std::vector<Contatto> c_;
    std::vector<Ricordo> ricordi_;
    std::vector<int> isola_;
    std::vector<std::vector<int>> celle_;
    int larga_ = 0;
    bool indietro_ = false;
    void metti(int a, int b, std::uint32_t chiave, const Punto& p, const Punto& n, float stacco, int cella = -1, int faccia = 4);
    void col_mondo(const Mappa& m, int k);
    void fra_corpi(int a, int b);
    void prepara(float h);
    void risolvi(float h, bool spinge, int giri);
    int capo(int k) { while (isola_[static_cast<std::size_t>(k)] != k) k = isola_[static_cast<std::size_t>(k)] = isola_[static_cast<std::size_t>(isola_[static_cast<std::size_t>(k)])]; return k; }
};

}  // namespace officina
