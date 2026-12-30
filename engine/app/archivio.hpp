#pragma once
// I file di chi gioca: la notte, la carriera, la mappa in lavorazione. Uno che non si legge non si copre mai: si mette da
// parte con un altro nome, e se nemmeno questo riesce non si scrive. E il segno d'avvio, che ferma le mod che fanno cadere il gioco.
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace officina {

// Prima accanto, poi al suo posto: chi stacca la spina a metà non perde niente. Restituisce il guaio, o niente
std::string scrivi_sicuro(const std::string& file, const std::string& testo);

// Un file di righe «nome valore». Una riga storta si salta da sola: le altre valgono
void leggi_righe(const std::string& testo, const std::function<void(const std::string& nome, const std::string& valore)>& f);
bool numero(const std::string& s, int& v);                  // vero se è un intero e basta; fuori misura si ferma al limite

// Il quaderno di bordo: che versione, su che sistema, che cosa si stava preparando, che cosa è andato storto. Ogni riga arriva
// subito sul disco, così se il gioco cade si vede dov'era. L'avvio prima resta accanto, in officina-prima.log
class Registro {
public:
    explicit Registro(std::string file);                    // file vuoto: non scrive niente
    void nota(const std::string& s);
    static std::string prima(const std::string& file);      // come si chiama quello di prima
private:
    std::string file_, ultima_;
};

class Archivio {
public:
    enum class Esito {
        manca,                                              // non c'è: si comincia da capo, ed è giusto così
        letto,
        da_parte,                                           // c'era ma non si capiva: ora ha un altro nome, e il posto è libero
        chiuso                                              // c'è e non si apre, o non si riesce a spostarlo: resta dov'è
    };
    explicit Archivio(bool tocca = true) : tocca_(tocca) {} // falso: legge soltanto, non sposta e non scrive
    // `capisce` riceve il testo e risponde se l'ha capito
    Esito leggi(const std::string& file, const std::function<bool(const std::string&)>& capisce);
    // Restituisce il guaio, o niente. Su un file rimasto chiuso prima riprova a metterlo da parte
    std::string scrivi(const std::string& file, const std::string& testo);
    void togli(const std::string& file);                    // ciò che è rimasto chiuso non si toglie
private:
    bool tocca_;
    std::set<std::string> chiusi_;
};

// Un segno sul disco finché si caricano le mod e una mappa propria. Chi cade non fa in tempo a toglierlo: all'avvio
// seguente il segno c'è ancora, e dice che cosa si stava leggendo
class Segno_avvio {
public:
    struct Che {
        std::vector<std::string> mod;                       // gli id
        std::string mappa;                                  // il file della mappa propria
        bool niente() const { return mod.empty() && mappa.empty(); }
    };
    explicit Segno_avvio(std::string file);                 // file vuoto: non fa niente
    ~Segno_avvio();                                         // uscendo per un'eccezione resta: anche quello è un avvio mancato
    Segno_avvio(const Segno_avvio&) = delete;
    Segno_avvio& operator=(const Segno_avvio&) = delete;
    const Che& rimasto() const { return rimasto_; }
    void metti(const Che& c);
    void togli();
    bool messo() const { return messo_; }
private:
    std::string file_;
    Che rimasto_;
    int eccezioni_;
    bool messo_ = false;
};

}  // namespace officina
