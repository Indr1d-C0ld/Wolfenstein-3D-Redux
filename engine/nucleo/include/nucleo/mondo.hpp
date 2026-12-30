#pragma once
// La partita: giocatore, guardie, oggetti, particelle. Passo fisso a 70 tic al secondo, come la 041.
// Nessun riferimento a grafica o SDL: chi disegna legge lo stato, chi suona legge gli eventi.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/animo.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/caso.hpp"
#include "nucleo/faccende.hpp"
#include "nucleo/fisica.hpp"
#include "nucleo/incarichi.hpp"
#include "nucleo/mappa.hpp"
#include "nucleo/materia.hpp"

namespace officina {

inline constexpr int TIC = 70;

struct Comandi {
    float avanti = 0, lato = 0;           // da -1 a 1
    float gira = 0, alza = 0;             // radianti in questo tic
    bool corri = false, abbassati = false, salta = false, spara = false, ricarica = false, usa = false;
    bool cura = false;                    // la prima cassetta in tasca
    bool coltello = false, granata = false, trascina = false;
    bool mira = false, trattiene = false; // il fucile alla guancia; il fiato, che tiene ferma la lente
    int lente = 0;                        // un ingrandimento in più o in meno
    int impugna = -1, tasca = -1;         // cambia arma (0 corta, 1 e 2 lunghe), usa una tasca
};

enum class Suono : std::uint8_t {
    sparo, sparo_nemico, vuoto, ricarica, passo, passo_metallo, passo_nemico, atterra, colpo_muro, colpo_metallo, colpo_carne, fischietto, dolore_nemico,
    morte_nemico, dolore, morte, raccogli, leva, quadro, saracinesca, scoppio, bossolo, fuoco_vivo, scatto, vittoria, porta, porta_chiude, chiusa, chiave, tesoro, segreto, sparo_pistola, sparo_fucile, sparo_rotante, smorzato, otturatore, impugna, cassa, monta, siero, piene, raro0, raro1, raro2, raro3, raro4,
    coltello, lama, lancio, rimbalzo, abbaio, ringhio, morso, guaito, ordine, grido, perfetta, inceppata, sfiora, trascina, giri, fiala, schianto, sveglia,
    colpo_legno, vetro, coccio, spruzzo, crollo, sfrigola, sfiato,
    incarico, mancato, innesco, scasso, morse, motore, gorgoglio, bussa,
    sparo_doppietta, corda, sparo_razzo, getto, pianta, incendio, abbaglio, guazzo, scossa, idrovora, campana, treno, fischio,
    frana, lamiera, tonfo,
    voce, brusio, russa, tosse, posate, cerino, pagina, QUANTI
};
const char* nome(Suono s);
struct Evento { Suono suono; Punto p; float forza = 1; };

// Un segno che resta: foro, macchia, bruciatura. faccia come in Colpito
// giro: verso di uno schizzo o di un graffio, nel piano della faccia; forza: grandezza, 1 di norma
struct Segno {
    enum Tipo : std::uint8_t { foro, schizzo, bruciatura, pozza, cocci, chiazza, graffio, squarcio };
    int cx, cy, faccia; float u, v; std::uint8_t tipo; std::uint32_t seme;
    Materia che = Materia::pietra; float giro = 0, forza = 1;
};

enum class Grana : std::uint8_t { scintilla, polvere, sangue, bossolo, brace, pioggia, fumo, veleno, scheggia, goccia, vampa };
struct Particella { Punto p, v; Grana tipo; std::int16_t vita, durata; Materia che = Materia::pietra; std::uint8_t forma = 0; };

// Dove arriva un colpo: testa, braccio e gamba hanno ciascuno il suo effetto
enum class Parte : std::uint8_t { corpo, testa, braccio, gamba };

// Ciò che si fa di buono, nel momento in cui lo si fa: da qui nasce l'esperienza
struct Merito {
    enum Tipo : std::uint8_t { caduto, testa, silenzio, sorpresa, lontano, scoppio, altrui, disarmato, fila, studio, segreto, cassa, tesoro, reperto, nemesi, comandante, incarico, ambiente, breccia, ascolto, QUANTI };
    Tipo tipo; int punti;
};
const char* nome(Merito::Tipo t);
// Con che cosa cade un nemico: prima le armi, nell'ordine dei modelli. Il fuoco che resta a terra è di chi l'ha acceso
enum class Causa : std::uint8_t { pistola, mitra, fucile, rotante, doppietta, balestra, segnalatore, lanciafiamme, lama, scoppio, altrui, ambiente, QUANTE };
// Chi o che cosa ha ferito chi gioca: prima i nemici, nell'ordine dei tipi. Da `scoppio` in poi protegge ciò che è ignifugo
enum class Colpa : std::uint8_t { guardia, ss, ufficiale, mutante, cane, castellano, primario, fonditore, caduta, scoppio, fiamme, veleno, colata, palombaro, scossa, capostazione, treno, vapore, crollo, QUANTE };       // in fondo i nuovi: nei salvataggi sta il numero
const char* nome(Colpa c);                                  // come si legge dopo «per colpa di»
inline Colpa colpa_di(Tipo t) { return t == Tipo::palombaro ? Colpa::palombaro : t == Tipo::capostazione ? Colpa::capostazione : static_cast<Colpa>(t); }
inline Causa causa_di(Modello m) { return static_cast<Causa>(static_cast<int>(m) - 1); }

struct Tracciante { Punto a, b; std::int16_t vita; bool nemico; };

struct Giocatore : Corredo {
    Punto p;                 // z = quota dei piedi
    float vx = 0, vy = 0, vz = 0;
    float ang = 0, alzo = 0;
    float occhi = 0.72f, scalino = 0;      // altezza degli occhi, recupero morbido dei gradini
    bool a_terra = true, basso = false;
    int cambio = 0, prossima = 1;          // tic che mancano per avere in mano la prossima arma
    int giri = 0;                          // la rotante prende velocità prima di sparare
    int siero = 0;                         // tic di effetto che restano
    int attesa = 0;          // tic prima del prossimo colpo
    int ricarica = 0, durata = 84;         // tic che mancano alla fine, e quanti erano in tutto
    float rinculo = 0, deriva = 0;         // rinculo accumulato, usato per mira e disegno
    int da_sparo = 1000;     // tic dall'ultimo colpo
    float passo = 0;         // distanza percorsa, per passi e dondolio
    int da_ferita = 1000;
    float ferita_da = 0;     // direzione assoluta dell'ultimo colpo subìto
    int sparati = 0, a_segno = 0, abbattuti = 0, alla_testa = 0;
    int da_centro = 1000;    // tic dall'ultimo colpo andato a segno
    Parte parte = Parte::corpo;            // dove è andato
    float ottica = 0;                      // la mira presa: 0 arma al fianco, 1 occhio alla lente
    int lente = 0;                         // quale ingrandimento
    int fiato = FIATO;                     // tic di fiato che restano da trattenere
    bool affanno = false;                  // l'ha finito: prima di trattenerlo ancora deve riprendersi
    float onda_x = 0, onda_y = 0;          // quanto oscilla la mira, in radianti: lente e colpo si muovono insieme
    static constexpr int FIATO = 4 * TIC;
    bool cannocchiale() const { return arma().modello == Modello::fucile && arma().ha(Modulo::mirino); }
    int lenti() const { return cannocchiale() ? 3 : 1; }
    float ingrandisce() const { constexpr float K[] = {2.5f, 4.0f, 6.0f}; return cannocchiale() ? K[lente % 3] : 1.45f; }
    float zoom() const { return 1.0f + (ingrandisce() - 1.0f) * ottica * ottica * (3 - 2 * ottica); }
    float ferma() const { return 1.0f - (cannocchiale() ? 0.80f : 0.45f) * ottica; }       // di quanto si stringe il tiro
    int lama = 0, lancio = 0;              // tic che mancano alla fine della coltellata e del lancio
    int tentata = 0, intoppo = 0;          // ricarica attiva: 1 riuscita, 2 sbagliata; tic persi per lo sbaglio
    int trascina = -1;                     // il caduto che si sta spostando
    int silenziose = 0, disarmati = 0;
    int chiavi = 0;          // 1 oro, 2 argento
    int tesori = 0, punti = 0;
    Colpa colpa = Colpa::QUANTE;           // l'ultima ferita di chi è stata
    int esperienza = 0, subiti = 0;        // guadagnata in questo piano; danni presi
    std::array<int, Merito::QUANTI> meriti{};
    std::array<int, static_cast<std::size_t>(Tipo::QUANTI)> per_tipo{};      // chi è caduto
    std::array<int, static_cast<std::size_t>(Causa::QUANTE)> per_causa{};    // e come
    std::vector<int> reperti;              // quelli nuovi, presi in questo piano
    bool fiatato = false;                  // l'ultimo fiato si spende una volta
    int perfette = 0, doppioni = 0;        // ricariche al momento giusto; reperti che si avevano già
    int fulminati = 0, pompate = 0, guadi = 0;       // passi nell'acqua; nemici presi dalla corrente nell'acqua; volte che ha mosso il comando delle pompe
    int travolti = 0, segnalati = 0, coperti = 0, capo_travolto = 0, sfiorato = 0;     // nemici presi dal treno; comandi del segnale mossi; colpi nascosti dal fragore; volte che il treno ha preso chi lo comanda; volte che ha preso chi gioca
    int ripresi = 0, accesi = 0, abbagliati = 0, sfondate = 0;           // dardi raccolti; nemici in fiamme e accecati; porte aperte a schioppettate
    int tiene = -1;                        // l'arredo che si sta spostando a mani nude
    std::array<std::uint16_t, MODELLI + 1> provate{};                    // le sezioni non di serie avute fra le mani in questo piano, un segno ciascuna
    std::uint8_t case_viste = 0;           // e chi le ha fatte
    void prova(const Arma& a);
    int brecce = 0, colonne = 0, casse_rotte = 0, divelte = 0;           // muri, colonne, casse e porte buttati giù
    int ribaltati = 0, lanci = 0, centrati = 0, spente = 0, rintocchi = 0, incendi = 0;      // tavoli rovesciati, cose scagliate, nemici presi, lampade spente a mano, campane, nafta accesa
    int schiacciati = 0, catena = 0, lampadari = 0, rialzati = 0, smossi = 0, birilli = 0, autogol = 0;      // uccisi da qualcosa di pesante; colonne buttate giù da un'altra; lampadari staccati; tavoli rimessi in piedi; metri di roba spinta; quanti con una cosa sola; quante volte se l'è tirata addosso
    int ascoltate = 0, notizie = 0, nel_sonno = 0, occupati = 0, falene = 0, riaccese = 0;      // dialoghi sentiti fino in fondo; notizie che hanno servito; presi nel sonno, o mentre facevano altro, o mentre venivano a riaccendere; lampade riaccese da sé
    Punto occhio() const { return {p.x, p.y, p.z + occhi - scalino}; }
};

enum class Fase : std::uint8_t { ronda, sospetto, indaga, sposta, mira, spara, ricarica, dolore, lancia, agguato, morto };
// Che cosa gli ha ordinato l'ufficiale: tenere giù la testa a chi si nasconde, oppure prenderlo di lato
enum class Compito : std::uint8_t { libero, copre, aggira };

constexpr int CAMBIO = 30, SIERO = 12 * TIC;
constexpr int LAMA = 34, AFFONDO = 22, LANCIO = 40, STACCO = 22;       // durata dei due gesti e tic che restano quando la lama arriva o la granata parte
constexpr int MICCIA = 165;                                            // due secondi e un terzo
constexpr float GIU_LA_TESTA = 60;                                     // pressione oltre la quale si cerca riparo

// Che cosa distingue un nemico dall'altro. mira: tic in piu' o in meno prima del primo colpo; raffica: colpi minimi di seguito
// piega: su cento colpi leggeri, quanti lo interrompono; saldo: quanto pesa su di lui il fuoco di copertura
struct Tratti { int vita; float svelto; int mira, raffica, danno, piega; float saldo; };
const Tratti& tratti(Tipo t);
int vita_di(Tipo t, int grado, bool nome);                  // chi comanda e chi ha un nome reggono di più, grado per grado
std::vector<std::string> inventario(Tipo t, int zona, Caso& c);       // che cosa può avere addosso, oltre all'arma
float ingombro(const std::string& arredo);                  // raggio in celle; 0 = non ferma nessuno

struct Guardia {
    Tipo tipo = Tipo::guardia;
    Punto p;
    float ang = 0;
    int vita = 60, colpi = 8;
    Fase fase = Fase::ronda;
    int tempo = 0;                 // tic nella fase attuale
    int attesa = 0;                // durata della fase, quando serve
    float sospetto = 0;            // da 0 a 100
    bool allertata = false;
    int raffica = 0, da_sparo = 1000, da_vista = 10000;
    Punto ultimo;                  // dove ha visto o sentito il giocatore
    std::vector<Punto> ronda;
    std::size_t tappa = 0;
    std::vector<int> cammino;      // nodi da percorrere, dall'ultimo al primo
    float passo = 0;               // per l'animazione
    bool cammina = false, in_riparo = false;
    Arma arma;                     // quella che lascia cadere
    std::vector<std::string> addosso;
    int chiave() const;            // 1 oro, 2 argento, 0 niente
    bool viva() const { return fase != Fase::morto; }
    float pressione = 0;           // i colpi che gli passano vicino: da 0 a 100
    int braccio = 0;               // 1 ferito: tira peggio; 2 l'arma gli è caduta di mano
    bool gamba = false;            // zoppica
    int squadra = -1;
    Compito compito = Compito::libero;
    bool fianco = false, cieco = false;        // sta aggirando; spara dove ha visto l'ultima volta
    int fuga = 0, smarrito = 0;    // tic: scappa da una granata; ha perso chi comandava
    int da_ordine = 10000;
    bool chiamato = false;         // l'ufficiale ha già chiesto aiuto a un'altra squadra
    bool bocconi = false;          // com'è caduto: in avanti se il colpo veniva da dietro, se no quasi sempre sulla schiena
    bool trovato = false;          // un caduto che i compagni hanno già visto
    std::string chi;               // il nome di chi ne ha uno: chi comanda, e l'ufficiale che ti cerca
    int grado = 0, massima = 60;   // quanta vita aveva all'inizio
    int stadio = 0, barcolla = 0, calma = 0;   // chi comanda: a che punto è, quanto ha incassato di seguito, tic prima di ripetere un gesto
    bool dorme = false;            // sta in piedi e non sente niente finché non lo chiamano
    bool conosce = false;          // ti ha visto in faccia
    // il carattere: animo.cpp
    Tempra tempra = Tempra::ligio;
    Animo animo;
    std::string cognome;
    float morale = 70;             // da 0 a 100: sotto 24 si scappa
    int ira = 0;                   // tic in cui non ragiona
    int assalto = 0, varco = 0, rotta = 0, cerca = 0;      // tic di corsa addosso; attesa al varco quando arriva; fuga; nascondigli ancora da guardare
    int da_assalto = 10000, da_giro = 10000, da_varco = 10000;
    Punto corsa;                   // come si muoveva chi gioca l'ultima volta che l'ha visto
    float verso = 0;               // dove guardava prima di voltarsi
    bool guarda = false, previsto = false;
    static constexpr int CAPITO = 45;
    int studiato = 0;              // tic in cui lo si è tenuto d'occhio: a CAPITO se ne conosce il carattere
    Punto spinta;                  // il colpo che si porta dietro: indietreggia, o scivola se è caduto
    float striscia = 0;            // quanto ha strusciato dall'ultima macchia
    float luce = 0.6f;             // su un caduto: al buio lo si scorge solo da vicino. La scrive chi conosce le luci
    int brucia = 0, abbagliato = 0;            // tic: è in fiamme e corre; non vede niente
    Causa acceso_da = Causa::lanciafiamme;
    bool arso = false;             // è caduto bruciando
    int scansa = 0, investito = 0; // tic: si sta togliendo dai binari; il treno l'ha appena preso
    Turno turno;                   // che cosa fa quando nessuno lo disturba: faccende.cpp
};

struct Bomba {
    Punto p, v;
    int miccia = MICCIA, da = 0;
    bool nemica = false;
    float ang = 0;
    bool ferma = false;
    bool fiala = false;            // non scoppia: si rompe dove tocca e lascia una nube
    bool lanterna = false;         // come una fiala, ma quello che lascia brucia
    int danno = 125, suo = 70;     // a chi gli sta intorno, e a chi gioca
    float raggio = 3.0f;
};
// Ciò che parte da un'arma e ci mette il suo tempo: un dardo, che cala e si pianta, o un razzo, che resta acceso dove finisce
struct Volo {
    enum Tipo : std::uint8_t { dardo, razzo } tipo = dardo;
    Punto p, v, da;                // da: dove è partito
    int tempo = 0, danno = 0, sorte = 1, testa = 0, sorpresa = 2;
    bool fermo = false;            // un razzo arrivato
    int resta = 0;                 // e per quanto arde ancora
};
// Fiamme a terra: chi ci passa prende fuoco, chi può ci gira intorno, il legno vicino brucia e le fa durare
struct Fuoco { Punto p; float raggio = 0.42f; int vita = 0, durata = 1; Causa di = Causa::lanciafiamme; std::uint8_t forma = 0; };
// Vapore velenoso: chi ci resta dentro si fa male
struct Nube { Punto p; float raggio = 1.6f; int vita = 280; };

struct Cosa {
    enum Tipo : std::uint8_t { munizioni, medicina, barile, lampada, fiamma, vapore, tubo, arredo, chiave, tesoro, vita, arma, modulo, siero, mappa, cassa, granata, veste, reperto, lavoro, ordigno, foglio } tipo;       // lavoro: ciò su cui si lavora per l'incarico; foglio: il dispaccio, o la combinazione del forziere
    Punto p;
    bool presente = true;
    int danno = 0, miccia = -1;
    std::string nome;              // arredo: quale immagine
    float raggio = 0, ang = 0;     // ingombro (0: ci si passa sopra o sotto) e verso
    int quanto = 0;                // colpi, salute o punti; per una chiave il suo segno, per una cassa il grado
    Arma pezzo{};                  // un'arma a terra
    Indumento capo{};              // un capo a terra
    Modulo quale = Modulo::niente;
    Calibro calibro = Calibro::corto;
    int gruppo = -1;               // offerta di una cassa: chi ne prende una rinuncia alle altre
    bool aperta = false;           // una cassa già aperta
    const Fibra* fatta = nullptr;  // di che cosa è fatto un arredo; niente per ciò che un colpo ignora
    int trema = 0;                 // tic di scossa dopo un colpo
    std::uint8_t resti = 0;        // che cosa ne rimane a terra: 1 il moncone, 2 un lampadario caduto
    int perde = 0;                 // un fusto bucato: tic di nafta che restano
    bool rotta = false;            // una lampada appesa resta al suo posto, spenta
    int corpo = -1;                // il suo corpo rigido: corpi.cpp
    std::string era;               // com'era in piedi, un tavolo che adesso sta sul fianco
    bool fermo = true;             // è ancora dove l'hanno messo, o dove si è posato
};

struct Porta {
    int x = 0, y = 0;
    enum Stato : std::uint8_t { chiusa, apre, aperta, chiude } stato = chiusa;
    int tempo = 0;                 // tic da quando e' aperta
    bool divelta = false;          // strappata via da uno scoppio: lì non c'è più niente da chiudere
    bool sbloccata = false;        // la serratura e' gia' stata aperta una volta
};

// Chi cammina: le guardie aprono solo le porte senza serratura, il giocatore quelle di cui ha la chiave, il suono le attraversa a fatica
// I cani passano solo dove è aperto
enum class Passo : std::uint8_t { guardie, giocatore, suono, cane };

enum class Esito : std::uint8_t { in_corso, vinta, persa };

class Mondo {
public:
    Mondo(Mappa m, std::uint32_t seme, int guardie = 7, const Corredo& corredo = {});

    void tic(const Comandi& c);
    std::uint64_t firma() const;            // riassunto dello stato, per confrontare due partite

    const Mappa& mappa() const { return m_; }
    float esposizione() const { return esposizione_; }          // luce sul giocatore, 0..1: la scrive chi conosce le luci
    void esposizione(float v) { esposizione_ = v; }
    int vive() const;
    Uso davanti() const { return davanti_; }                    // comando a portata di mano
    Serra serratura() const { return serratura_; }              // che cosa manca per aprire la porta davanti
    bool apribile(const Porta& p, bool giocatore) const;
    int vicina() const { return vicina_; }                      // la cassa o l'arma che si può prendere con E; -1 se nessuna
    int preda() const { return preda_; }                        // chi si può eliminare in silenzio adesso; -1 se nessuno
    int corpo() const;                                          // il caduto che si può trascinare
    int comandante() const;                                     // chi comanda il piano, finché è vivo: senza di lui il montacarichi non parte; -1 se non c'è
    void riconosci(const std::string& nome, Tempra q);      // l'ufficiale che ti cerca è sempre lui
    void impara(const Condotta& c);                         // il presidio sa già qualcosa di te
    Condotta eredita() const;                               // che cosa si dirà di te dopo questo piano
    float sa(const Guardia& a, int abitudine) const;        // quanto uno ne approfitta; le abitudini nell'ordine di Condotta
    Animo adesso(const Guardia& a) const;
    void gia_ferito(int cento);                             // chi comanda porta ancora i segni del tentativo di prima
    // Le tasche e le armi si gestiscono anche a gioco fermo, dall'inventario
    bool usa_tasca(int k);
    void lascia_tasca(int k);
    void lascia_arma(int k);
    void lascia_veste(int k);

    Giocatore g;
    std::vector<Guardia> guardie;
    std::vector<Cosa> cose;
    std::vector<Particella> grani;
    std::vector<Bomba> bombe;
    std::vector<Nube> nubi;
    std::vector<Volo> voli;
    std::vector<Fuoco> fuochi;
    std::vector<Tracciante> traccianti;
    std::vector<Evento> eventi;             // solo di questo tic
    std::vector<Merito> meriti;             // solo di questo tic
    std::vector<Segno> segni;               // solo di questo tic
    std::vector<Urto> urti;                 // solo di questo tic
    std::vector<Getto> getti;
    std::vector<int> buie;                  // le luci spente, nell'ordine: indici in mappa().luci; ~indice quando una si riaccende
    int al_buio() const;                    // quante sono spente adesso
    int rotti = 0;                          // arredi e lampade fatti a pezzi
    std::string notizia;                    // che cosa si è appena preso o montato: chi disegna la mostra e la svuota
    int tempo = 0;
    bool corrente = true, leva = false, invulnerabile = false;
    bool casa = false, armato = false;      // al Mulino si cammina e si aprono le porte; l'arma serve solo al poligono
    bool ricarica_sola = true;              // a caricatore vuoto si ricarica senza chiedere
    // ciò che si rompe, si sposta e si scaglia: rovine.cpp
    int tenuta(int x, int y) const;         // il danno che fa cedere una cella; 0 se non cede mai
    float ferita(int x, int y) const;       // a che punto è, da 0 a 1
    std::vector<int> cambiate;              // le celle che hanno cambiato forma, nell'ordine: chi disegna rifà la luce lì intorno
    int danni = 0, sepolti = 0, ripari = 0; // quanto è costato al Reich, in marchi; nemici rimasti sotto un crollo; tavoli rovesciati da loro
    // i corpi rigidi: corpi.cpp
    Fisica fisica;
    int catasta() const;                                    // la pila di cassette più alta
    const Corpo* corpo_di(const Cosa& c) const;             // niente per ciò che non ne ha uno
    static const char* nome_pezzo(int k);                   // una scheggia: mattone, asse, lamiera...
    struct Macchia { Punto p; float raggio = 0.2f; int fusto = 0; };
    std::vector<Macchia> macchie;           // nafta a terra: aspetta una fiamma
    enum class Maneggio : std::uint8_t { niente, ribalta, spegni, bevi, rintocca, abbatti, raddrizza, accendi };
    Maneggio maneggio(const Cosa& c) const; // che cosa ci si fa con E
    int cosa_davanti(bool da_prendere) const;       // l'arredo a portata: da afferrare con X, o da usare con E
    int carico() const;                     // quanto pesa ciò che si ha in mano
    // la vita del complesso: faccende.cpp. Comincia al primo passo, se la mappa ha delle sale
    bool faccende = true;
    int orario = -1;                        // minuti dalle 22, all'arrivo; -1: li sceglie il seme
    std::vector<Colloquio> colloqui;
    std::vector<Nota> note;                 // ciò che si è saputo ascoltando
    std::vector<std::string> udite, gia_udite;      // i dialoghi sentiti qui fino in fondo; quelli che chi gioca conosceva già
    const Colloquio* ascoltato() const;     // quello che si sente adesso; niente se non parla nessuno
    std::string stanza(const Punto& p) const;       // il nome della sala; vuoto fuori da tutte
    std::string dove(const Punto& p) const;         // «in armeria»
    bool a_letto(const Guardia& a) const;   // sta in una branda, vivo o no
    bool spenta_a_mano(std::size_t cosa) const;     // si può riaccendere
    // l'acqua delle Cisterne: acqua.cpp
    bool pompe = true;                      // il comando; per aspirare serve anche la corrente
    float livello = -9;                     // il pelo, adesso
    bool aspira() const { return corrente && pompe; }
    float immerso(const Punto& p) const;    // quanto è sotto il pelo chi ha i piedi lì; 0 all'asciutto
    struct Cavo { int cosa = 0, tempo = 0; };
    std::vector<Cavo> cavi;                 // quando l'acqua li tocca e c'è corrente, a intervalli scaricano
    static constexpr int AVVISO = 150, SCARICA = 200, GIRO = 260;        // tic: comincia a frizzare, colpisce, ricomincia
    // i treni dello Scalo: treni.cpp
    struct Linea {
        enum Stato : std::uint8_t { attesa, avviso, corre } stato = attesa;
        bool lungo_x = true;
        float da = 0, a = 0, mezzo = 0, z = 0;                  // da un muro all'altro, il centro dei binari e la loro quota
        int tempo = 0, durata = 0, verso = 1;                   // tic che mancano, o passati dall'avviso; quanti ne dura; da che parte va
        float testa = 0;                                        // dov'è la locomotiva
        std::vector<int> carri;                                 // le cose che la compongono, la locomotiva per prima
        bool preso = false;                                     // a ogni passaggio investe chi gioca una volta sola
        Punto punto(float lungo) const { return lungo_x ? Punto{lungo, mezzo, z} : Punto{mezzo, lungo, z}; }
        float su(const Punto& p) const { return lungo_x ? p.x : p.y; }
        float fuori(const Punto& p) const { return (lungo_x ? p.y : p.x) - mezzo; }
    };
    static constexpr int PREAVVISO = 3 * TIC;                   // la campana suona per tre secondi
    std::vector<Linea> linee;
    bool via_libera = true;                                     // il comando del segnale, uno per tutto il piano
    const Linea* pericolo(const Punto& p, float largo = 0.75f) const;      // i binari su cui sta passando, o sta per passare, un treno
    float fragore(const Punto& p) const;                        // da 0 a 1: quanto il treno copre gli altri rumori
    bool in_mezzo(const Punto& a, const Punto& b) const;        // un carro toglie la vista
    int apertura = 0;                       // saracinesca: 0 chiusa, 100 aperta
    int allarme = 0;                        // tic di allarme che restano
    Condotta ora, fama;                     // come si sta giocando, e che cosa si dice già
    int osservato = -1;                     // chi si sta guardando
    enum Gesto : std::uint8_t { assalti, giri, varchi, fughe, frugate, ire, GESTI };
    std::array<int, GESTI> gesti{};         // quante volte il carattere ha deciso per loro
    bool notato = false;                    // qualcuno si è accorto di chi gioca
    int allarmi = 0;                        // quante volte qualcuno ha dato l'allarme a mente fredda
    Impegno impegno;                        // come va l'incarico di questo piano
    bool compiuto() const { return impegno.stato == Impegno::fatto || (esito == Esito::vinta && impegno.innesco >= 0); }       // chi sale con la miccia accesa ha finito anche lui
    int ufficiale_col_dispaccio() const;    // -1 se nessuno ce l'ha più
    void frutta(Incarico che);              // ciò che l'incarico del piano di prima cambia qui
    bool muta = false;                      // la radio tace: nessuno può chiamare aiuto
    bool sordi = false;                     // senza le colture il presidio dorme poco: i rumori gli arrivano da metà strada
    std::vector<Porta> porte;
    bool sganciata = false;                 // le porte magnetiche restano libere da quando la corrente e' mancata
    bool pianta_trovata = false;            // la mappa di un ufficiale: si vede tutto, tranne i segreti
    bool segreti_noti = false;              // e con le carte del forziere anche quelli
    int casse = 0, casse_aperte = 0;
    int segreti = 0, segreti_trovati = 0, tesori = 0;           // quanti ce ne sono e quanti se ne sono trovati
    Esito esito = Esito::in_corso;

    // Percorsi: un nodo è una cella con il suo piano (0 a terra, 1 sulla soletta)
    bool piena(int n) const;                                // muro, colonna o colata: lì non sta in piedi nessuno
    Punto fuori(const Punto& p) const;                      // un punto sulla faccia di un muro, riportato nella cella libera che gli sta davanti
    int nodo(const Punto& p) const;
    Punto centro(int nodo) const;
    std::vector<int> cammino(int da, int a, Passo chi = Passo::guardie, const std::vector<std::uint8_t>* costo = nullptr) const;       // dall'arrivo alla partenza, senza la partenza
    std::vector<std::int16_t> distanze(int da, Passo chi = Passo::guardie, int limite = 30000, const std::vector<std::uint8_t>* costo = nullptr) const;     // costo: quanto pesa in più entrare in un nodo, da 0 a 14

    float visto() const { return esposizione_ * g.doti.meno(Vantaggio::ombra) * (g.basso && immerso(g.p) > 0.25f ? 0.45f : 1.0f); }       // quanto la luce tradisce chi gioca
    void colpisci(Guardia& a, int danno, const Punto& da, Parte parte, int sorpresa = 2, bool zitto = false);
    Cosa crea(const std::string& tipo, const Punto& p, float ang);       // dal nome usato nelle mappe

private:
    void muovi_giocatore(const Comandi& c);
    void arma(const Comandi& c);
    void mira(const Comandi& c);          // portare il fucile alla guancia, l'oscillazione, il fiato
    void sparo_giocatore(const Scheda& s, bool ultimo);
    struct Bersaglio { float t; int chi, barile; Parte parte; int arredo = -1; };
    std::vector<Bersaglio> bersagli(const Punto& o, const Punto& d, float fondo) const;      // ciò che sta sulla linea di un colpo, dal più vicino
    // arsenale.cpp
    void rosa(const Scheda& s, const Punto& o, float ang, float alzo, float cono, float forza);          // i pallini di una schioppettata
    void scocca(const Scheda& s, const Punto& o, const Punto& d, float forza);
    void divampa(const Scheda& s, const Punto& o, const Punto& d, float forza);
    void muovi_voli();
    void muovi_fuochi();
    bool arriva(Volo& v);                   // un tic di volo: vero se è finito
    void pianta(const Volo& v, const Colpito& k);
    void illumina(Volo& v, const Punto& p); // un razzo si ferma e acceca chi guarda
    void accendi(const Punto& p, int vita, Causa di, float raggio = 0.42f);
    void infiamma(Guardia& a, int quanto, Causa di);
    void abbaglia(const Punto& p, float raggio, int quanto);
    bool arde(Guardia& a);                  // un tic in fiamme: vero se non può fare altro
    bool sfonda(const Colpito& k);
    void impugna(int k);
    void cerca_vicina();
    void lavora(const Comandi& c);          // incarichi.cpp: E tenuto premuto, micce, carte che bruciano
    void compie(std::size_t i, bool rotta);
    void conclude(bool bene, const std::string& perche);
    void innesca(std::size_t i, int fra);
    void prendi(std::size_t i);
    void apri_cassa(std::size_t i);
    void lascia(Cosa c, const Punto& p, float ang, float quanto);
    void bottino(Guardia& a);
    void usa(const Comandi& c);
    void raccogli();
    void apri(Porta& p);
    void muovi_porte();
    int porta_di(int cella) const { return porta_di_[static_cast<std::size_t>(cella)]; }
    void guardia(std::size_t i);
    void fase(Guardia& a, Fase f, int attesa = 0);
    bool avanza(Guardia& a, float velocita);
    void vai(Guardia& a, int nodo);
    void disarma(Guardia& a);
    void premi_vicino(const Punto& o, const Punto& d, float fine, float quanto);       // fuoco di copertura
    bool a_mani(const Comandi& c);          // coltello e granata: vero finché occupano le mani
    void affonda();
    void lancia(const Punto& p, const Punto& v, bool nemica);
    void muovi_bombe();
    void scappa(Guardia& a, const Punto& da);
    bool tira_granata(Guardia& a);
    void cerca_preda();
    void corpi(const Comandi& c);
    void scorge(Guardia& a, std::size_t i);
    void forma_squadre(std::vector<Guardia>& v);
    void comanda(Guardia& capo);
    void scomponi(int squadra);
    bool prendi_di_lato(Guardia& a);
    void cane(Guardia& a, bool vede, float d);
    void scoppia(const Punto& p, int danno, float raggio, int suo, bool nemica = false);
    // capi.cpp
    void capo_agisce(Guardia& a, bool vede, float d);
    int incassa(Guardia& a, int danno, const Punto& da, Parte parte);
    void proiettile(const Punto& o, float ang, float alzo, int danno, const Guardia& di);
    bool spinge(Guardia& a, float dx, float dy);
    void insegue(Guardia& a, float velocita);
    void sveglia(const Guardia& capo, int quanti);
    void parabola(const Guardia& a, const Punto& meta, float volo, Bomba b);
    void versa(const Punto& p);
    void infrange(const Punto& p);          // una lanterna
    void muovi_nubi();
    void ferisci(int danno, const Punto& da, Colpa di);
    void merita(Merito::Tipo t, int punti);
    void vanta(const Guardia& a, bool testa, bool sorpreso, bool zitto, float d);      // chi è caduto, e come
    // acqua.cpp
    void riempie();
    void muovi_acqua();
    void folgora(const Punto& p, float raggio, int danno, int suo, Colpa di);        // la corrente corre nell'acqua
    float impaccio(const Punto& p) const { return 1.0f - 0.55f * std::min(1.0f, immerso(p) * 2.0f); }
    // treni.cpp
    void posa_treni();
    void muovi_treni();
    void avvisa(Linea& l, int durata);
    void travolge(Linea& l);
    void si_scansa(Guardia& a, const Linea& l);
    int fischia(const Punto& da);           // chiama un treno sulle linee vicine: quante
    // faccende.cpp
    void comincia_vita();
    void vivono();
    bool vive_la_notte(Guardia& a, std::size_t i);
    bool sceglie(Guardia& a, std::size_t i);
    void arrivato(Guardia& a, std::size_t i);
    void finisce(Guardia& a);
    void smette(Guardia& a);
    void giu_dal_letto(Guardia& a);
    bool chiede_il_cambio(Guardia& a, std::size_t i);
    void effetti_di(Guardia& a);
    int occupati(int squadra = -1) const;
    bool buona(const Turno& t) const;
    bool posto_libero(const Punto& p, int cosa, std::size_t io) const;
    std::vector<std::pair<Punto, float>> posti_di(const Cosa& c, Faccenda f) const;
    bool accesso_di(const Punto& p, const std::vector<std::int16_t>& d, Punto& da, int& passi) const;
    void riaccende(std::size_t cosa);
    void guarda_lampade();
    void guarda_note();
    void conversa();
    bool si_sente(const Punto& p, int passi) const;
    bool annotata(Argomento di, int dato) const;
    bool trova_notizia(Colloquio& c, Argomento di);
    bool prende_dialogo(Colloquio& c, Argomento di);
    void apre_bocca(int a, int b, Argomento di);
    void impara_da(const Colloquio& c);
    void notizia_(const std::string& s);
    bool notato_adesso() const { return std::any_of(guardie.begin(), guardie.end(), [](const Guardia& a) { return a.viva() && a.allertata; }); }
    // animo.cpp
    void da_un_carattere(Guardia& a, std::uint32_t quale);
    void osserva();
    void studia();
    float distanza_cara(const Guardia& a) const;
    void lutto(const Guardia& caduto);
    bool assalta(Guardia& a);
    bool al_varco(Guardia& a, int quanto);
    bool fugge(Guardia& a, bool vede);
    void arriva(Guardia& a);
    bool reagisce(Guardia& a, bool vede, float d);
    void prevede(Guardia& a);
    bool fruga(Guardia& a);
    bool si_volta(Guardia& a, std::size_t i);
    void sparo_nemico(Guardia& a);
    void rumore(const Punto& dove, float portata);
    void allerta(Guardia& a, bool chiama);
    bool scegli_posizione(Guardia& a, bool riparo);
    void scoppio(std::size_t cosa);
    void danneggia_barile(std::size_t i, int danno);
    void grana(const Punto& p, Grana t, int quanti, float forza, const Punto& verso = {});
    // effetti.cpp
    // rovine.cpp
    void scalfisci(int x, int y, float danno, const Punto& p, int faccia, const Punto& da);      // da: la parte da cui arriva
    void logora(const Colpito& k, int danno);                                          // un proiettile su una parete
    void sbreccia(const Punto& p, int danno, float raggio);
    void cede(int x, int y, const Punto& da);
    void abbatte_colonna(int x, int y, const Punto& da);
    void sfascia(int x, int y);
    void divelle(int x, int y, const Punto& da);
    void mucchio(const Punto& p);
    void travolge_crollo(const Punto& p, float raggio, int danno, int suo);
    void scende_da(const Punto& p);
    void ribalta(std::size_t i, float ang);
    void spegne(std::size_t i, const Fibra& f, bool rotta);
    bool maneggia();
    void afferra(const Comandi& c);
    void molla(float forza);
    void sfiata();                                                                     // il vapore dei tubi bucati
    // corpi.cpp
    void incorpora(std::size_t i);
    void scorpora(std::size_t i);
    void detriti(const Punto& p, const Punto& verso, Materia che, int quanti, float forza, float largo = 0.15f);
    void onda(const Punto& p, int danno, float raggio);                                // la spinta di uno scoppio
    void smuove(std::size_t i, const Punto& p, const Punto& d, float forza);
    void guida(std::size_t i, float ang, bool su);
    void spintona(const Punto& p, float raggio, float dx, float dy, float forza, bool mio);
    void investe();
    void sbatte(std::size_t i, float forte, float contro);
    void muovi_fisica();
    void racconta_urti();
    void schianta_lampadario(std::size_t i, const Punto& dove);
    void posa_cose();
    void rovescia(std::size_t i);
    void reagisce_cosa(std::size_t i, const Punto& p, const Punto& d, int danno);
    void divampa_macchia(std::size_t i, Causa di);
    void muovi_macchie();
    void sfascia_davanti(const Guardia& a);
    bool si_ripara(Guardia& a, float d);
    void impatto(const Colpito& k, const Punto& dir, float forza = 1, bool muto = false);
    void schegge(const Punto& p, const Punto& verso, Materia che, float forza);
    void urta(std::size_t i, const Punto& p, const Punto& d, int danno);                // un colpo su un arredo
    void rompi(std::size_t i, const Punto& d);
    float attraversa(const Punto& o, const Punto& d, float fine, int danno);            // gli arredi sulla linea di un colpo nemico: quanto ne resta
    bool incontra(const Cosa& c, const Punto& o, const Punto& d, float fine, float& t) const;
    void sanguina(const Punto& p, const Punto& d, int danno, bool testa, const Colpito& muro, float t);
    bool strazia(const Punto& p, const Punto& d);                                      // un colpo a terra che trova un caduto
    void muovi_corpi();
    void muovi_grani();
    void suona(Suono s, const Punto& p, float forza = 1) { eventi.push_back({s, p, forza}); }
    bool libero(const Punto& p, float raggio, float altezza, float passo) const;
    bool ci_passa(const Punto& p, float raggio, float altezza, float passo) const;         // solo muri, pavimenti e colonne
    Punto preme(const Punto& p, float raggio) const;        // da che parte lo spinge fuori un arredo o una ringhiera; z è quanto ci sta dentro
    bool a_portata(const Punto& p) const;                   // chi gioca può raccogliere ciò che sta qui
    float suolo(const Punto& p, float raggio, float passo) const;
    int impegnate() const;

    Mappa m_;
    Caso crolli_{1};               // come volano i pezzi
    struct Guida { int cosa = 0, tempo = 0; bool su = false; Punto asse, perno; };
    std::vector<Guida> guide_;     // ciò che qualcuno sta rovesciando o rimettendo in piedi
    float smossi_ = 0;
    std::vector<std::pair<int, float>> rovina_;        // ciò che ha preso qualcuno, e a che velocità
    std::size_t cambiate_viste_ = 0;
    Caso giorno_{1};               // le faccende dei soldati, così non spostano il resto
    struct Spenta { int cosa, luce; Luce era; int quando, chi = -1; };
    std::vector<Spenta> spente_;   // le lampade spente a mano: qualcuno verrà a riaccenderle
    std::vector<std::int16_t> udito_;          // quanti passi fa il suono da chi gioca
    std::vector<int> dette_;       // i dialoghi già sentiti su questo piano
    Caso caso_, vista_, fortuna_;  // vista_: solo per gli effetti, così non cambiano la partita; fortuna_: solo per il bottino
    int vicina_ = -1, preda_ = -1, squadre_ = 0, da_granata_ = 10000;
    std::uint32_t seme_ = 1;
    Condotta somma_;                        // per la media di tutto il piano
    int tempo_scontro_ = 0, fermo_ = 0, lanciate_ = 0;
    Punto ancora_;
    float esposizione_ = 0.6f;
    Causa causa_ = Causa::pistola;          // chi sta facendo danno adesso
    int ultimo_caduto_ = -10000, fila_ = 0;
    bool usa_prima_ = false, salta_prima_ = false, spara_prima_ = false, ricarica_prima_ = false, cura_prima_ = false, coltello_prima_ = false, granata_prima_ = false, trascina_prima_ = false;
    Uso davanti_ = Uso::niente;
    Serra serratura_ = Serra::nessuna;
    std::vector<std::int16_t> porta_di_;       // per cella, -1 se non c'e'
    std::vector<int> saracinesche_;
    struct Discesa { int cella; float alta; bool scende; };
    std::vector<Discesa> segrete_;
    std::vector<Guardia> rinforzi_;
    struct Botto { Punto p; int fra, danno; float raggio; int suo; };
    std::vector<Botto> botti_;              // un deposito non salta tutto insieme
    std::vector<std::pair<int, float>> galleggia_;      // cosa, e la quota a cui si posa quando l'acqua manca
    std::vector<float> ferite_;    // per cella, il danno preso fin qui
    float strascico_ = 0;
    int mucchi_ = 0;
    std::vector<int> aperte_;      // celle sotto il cielo, dove piove
};

}  // namespace officina
