#pragma once
// La prima notte: un piano d'addestramento facoltativo. Ogni stanza ha le sue lezioni, una alla volta; quando il gesto riesce
// il mondo lo dice da solo. Chi va avanti le salta, chi cade riprende dalla stanza in cui era.
#include <array>
#include <string>

#include "nucleo/mondo.hpp"

namespace officina {

class Istruttore;

struct Lezione {
    const char *sala, *titolo, *testo;
    const char *tasti, *pad;                                // separati da spazi, uno per tasto disegnato
    bool (*fatta)(const Istruttore&, const Mondo&);
};
inline constexpr int LEZIONI = 18;
const Lezione& lezione(int k);

class Istruttore {
public:
    enum Stato : std::uint8_t { da_fare, fatta, saltata };
    enum Gesto : std::uint8_t { zaino, pianta, GESTI };     // ciò che si apre a schermo e il mondo non vede
    static constexpr int PAUSA = 100;                       // tic in cui si legge «fatto» prima della prossima

    static Corredo corredo();                               // un poco ammaccati, perché ci sia da curarsi
    bool tic(const Mondo& m);                               // dopo ogni tic; vero se una lezione è appena riuscita
    void gesto(Gesto g) { gesti_[g] = true; }
    int attuale() const { return attuale_; }                // -1: per questa stanza non c'è altro
    int appena() const { return da_ <= PAUSA ? ultima_ : -1; }      // quella appena riuscita, finché la si festeggia
    Stato stato(int k) const { return stati_[static_cast<std::size_t>(k)]; }
    int fatte() const;

    Mondo riprende(const Mappa& m, std::uint32_t seme) const;       // il mondo dalla porta dell'ultima stanza raggiunta, vuote quelle prima

    // per le lezioni
    float girato = 0;                                       // quanto ci si è guardati intorno, in radianti
    int curato = 0;                                         // quanta salute è tornata
    bool ha_aperto(Gesto g) const { return gesti_[g]; }

private:
    int stanza(const Mappa& m, const Punto& p) const;       // la lezione che apre la stanza in cui si è; -1 fuori
    std::array<Stato, LEZIONI> stati_{};
    std::array<bool, GESTI> gesti_{};
    int attuale_ = 0, ultima_ = -1, da_ = PAUSA + 1, apre_ = -1;
    Corredo entrando_ = corredo();
    Punto porta_;
    float verso_ = 0, ang_ = 0;
    int salute_ = -1;
};

}  // namespace officina
