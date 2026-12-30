#pragma once
// Le impostazioni: una tabella dice capitolo, nome, spiegazione e limiti di ognuna. La stessa tabella le legge, le scrive e le disegna.
#include <array>
#include <functional>
#include <iosfwd>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace officina {

// Ciò che si può fare giocando, con i suoi tasti
enum class Azione { avanti, indietro, sinistra, destra, gira_sinistra, gira_destra, spara, mira, coltello, granata, ricarica, usa, salta, abbassati, alterna, cammina, cura, trascina, arma1, arma2, arma3, precedente, seguente, zaino, pianta, QUANTE };
inline constexpr int AZIONI = static_cast<int>(Azione::QUANTE);
const char* nome(Azione a);

// Un comando fisico in un numero solo. Tastiera: i codici USB, gli stessi di SDL. Poi mouse e rotella. Per il gamepad: 1 + il pulsante di SDL, e i due grilletti
namespace tasto {
inline constexpr int NIENTE = 0, MOUSE = 1000, ROTELLA_SU = 1101, ROTELLA_GIU = 1102, GRILLETTO_S = 101, GRILLETTO_D = 102;
}
struct Tasti { int primo = 0, secondo = 0, pad = 0; bool operator==(const Tasti&) const = default; int& at(int k) { return k == 0 ? primo : k == 1 ? secondo : pad; } int at(int k) const { return k == 0 ? primo : k == 1 ? secondo : pad; } };
std::string nome_tasto(int codice);                         // «SPAZIO», «TASTO DESTRO»; le lettere come su una tastiera italiana
std::string nome_pad(int codice);

enum class Capitolo_i { schermo, immagine, interfaccia, audio, puntamento, comandi, gioco, QUANTI };
const char* nome(Capitolo_i c);

struct Impostazioni {
    // schermo
    int intero = 0, riempi = 0, pixel = 0, monitor = 0, grandezza = 0, sincrono = 1, limite = 0, righe = 0, luce = 100, contrasto = 100, colore = 100, gamma = 100;
    // immagine
    int aspetto = 0, fov = 82, dondolio = 100, scossa = 100, lampi = 100, detriti = 100, pezzi = 160, ferita = 1, arma = 1, misure = 0, segni = 0;
    // interfaccia
    int quadro = 0, mirino = 0, mirino_colore = 0, mirino_grande = 1, mirino_vivo = 1, centro = 1, inviti = 1, indole = 1, punti = 1, avvisi = 1, sottotitoli = 2;
    // audio, in centesimi
    int tutto = 80, musica = 60, effetti = 100, ambiente = 100, voci = 100, menu = 100, larghezza = 100, eco = 100, sordina = 1;
    // mouse e gamepad
    int mouse_x = 100, mouse_y = 100, mouse_giu = 0, mouse_lente = 100, pad_x = 100, pad_y = 100, pad_giu = 0, pad_zona = 18, pad_scambia = 0, vibra = 70;
    // gioco
    int corsa = 0, mira = 0, destro = 0, sola = 1, pausa = 1, nemici = 7, velocita = 100;
    std::array<Tasti, static_cast<std::size_t>(AZIONI)> tasti = di_serie();

    static std::array<Tasti, static_cast<std::size_t>(AZIONI)> di_serie();
    bool leggi(const std::string& chiave, int v);           // falso se quella riga non è sua
    void scrivi(std::ostream& f) const;
    void assegna(Azione a, int posto, int codice);          // chi l'aveva prima lo perde: un tasto fa una cosa sola
    int di_chi(int codice, bool pad) const;                 // l'azione, o -1
    int senza() const;                                      // la prima azione rimasta senza alcun tasto, o -1
    bool operator==(const Impostazioni&) const = default;
};

struct Regola {
    enum Tipo { numero, percento, sino, scelta };
    Capitolo_i dove;
    const char *chiave, *nome, *testo;
    int Impostazioni::*quale;
    Tipo tipo;
    int minimo, massimo, passo;
    const char* parole = nullptr;                           // per le scelte, separate da |; per i numeri, l'unità
};
std::span<const Regola> regole();
std::vector<const Regola*> regole(Capitolo_i c);
std::string valore(const Regola& r, const Impostazioni& i);
void cambia(const Regola& r, Impostazioni& i, int verso);

// Le frasi del gioco dicono «E  Apri»: qui la lettera diventa il tasto scelto davvero
struct Legenda {
    std::array<std::string, static_cast<std::size_t>(AZIONI)> tastiera, pad;
    void aggiorna(const Impostazioni& i, const std::function<std::string(int)>& lettera = {});      // lettera: come si chiama quel tasto su questa tastiera
    std::string frase(const std::string& s, bool col_pad) const;
    std::string segno(const std::string& s, bool col_pad) const;      // un solo tasto, scritto come sulla tastiera di serie
    std::string segno_pad(const std::string& s) const;                // lo stesso, scritto come sul gamepad di serie
};

}  // namespace officina
