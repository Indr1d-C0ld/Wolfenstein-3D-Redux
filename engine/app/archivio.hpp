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
