// Gli obiettivi sullo schermo: il foglio del fascicolo, un capitolo alla volta, e l'avviso di quello appena raggiunto.
#include <algorithm>
#include <cmath>

#include "scena.hpp"

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA;

std::string migliaia(std::int64_t v) {
    std::string s = std::to_string(v);
    for (int k = static_cast<int>(s.size()) - 3; k > 0; k -= 3) s.insert(static_cast<std::size_t>(k), ".");
    return s;
}
std::string giorno(int d) {                                 // da aaaammgg
    char r[16];
    std::snprintf(r, sizeof r, "%02d/%02d/%04d", d % 100, d / 100 % 100, d / 10000 % 10000);
    return r;
}
// Punto per punto con una tabella: i medaglioni non si rimpiccioliscono, ogni misura è resa apposta
template <class F> void posa(Tela& t, const Immagine* q, int x, int y, F&& colore) {
    if (!q) return;
    for (int i = 0; i < q->w; ++i)
        for (int j = 0; j < q->h; ++j)
            if (const std::uint8_t e = q->pix[static_cast<std::size_t>(i * q->h + j)]; e != VUOTO) t.pixel(x + i, y + j, colore(e, i, j));
}
}  // namespace

void Scena::obiettivi(Tela& t, const Carriera& c, int voce, const Fatti& f) const {
    constexpr int CAPITOLI = static_cast<int>(Capitolo::QUANTI), Y0 = 48, RIGA = std::min(24, 430 / CAPITOLI), X0 = 224, CARTA = 348, ALTA = 100;
    voce = std::clamp(voce, 0, CAPITOLI - 1);
    std::array<int, static_cast<std::size_t>(Metallo::QUANTI)> ho{}, tutti{};
    for (int q = 0; q < CAPITOLI; ++q) {                    // a sinistra i capitoli: una tacca per obiettivo, del suo metallo
        const int y = Y0 + q * RIGA;
        int n = 0;
        if (q == voce) t.rettangolo_pieno(32, y, 180, RIGA, ui_[nero]), t.rettangolo_pieno(32, y, 3, RIGA, ui_[ambra]);
        for (int k = 0; k < PER_CAPITOLO; ++k) {
            const auto quale = static_cast<std::size_t>(q * PER_CAPITOLO + k);
            const Metallo m = obiettivo(static_cast<int>(quale)).metallo;
            const bool si = c.obiettivi[quale] > 0;
            n += si, ++tutti[static_cast<std::size_t>(m)], ho[static_cast<std::size_t>(m)] += si;
            t.rettangolo_pieno(42 + k * 13, y + RIGA - 6, 10, 4, si ? colore(m) : ui_[fumo]);
        }
        piccolo.disegna(t, 42, y + 3, nome(static_cast<Capitolo>(q)), ui_[q == voce ? bianco : n ? osso : grigio]);
        piccolo.disegna(t, 206, y + 3, std::to_string(n) + " su 8", ui_[n == PER_CAPITOLO ? ambra : grigio], Allinea::destra);
    }
    const std::uint8_t* buio = tab_.luce(0, Tabelle::NORMALE * 3 / 8);
    for (int k = 0; k < PER_CAPITOLO; ++k) {                // a destra le otto schede, tutte leggibili senza sceglierle
        const int quale = voce * PER_CAPITOLO + k, x = X0 + k % 2 * (CARTA + 8), y = Y0 + 4 + k / 2 * (ALTA + 3), tx = x + 108, tw = CARTA - 118, quando = c.obiettivi[static_cast<std::size_t>(quale)];
        const Obiettivo& o = obiettivo(quale);
        const bool ignoto = o.nascosto && !quando;
        targa(t, x, y, CARTA, ALTA);
        t.rettangolo_pieno(x, y, 3, ALTA, quando ? colore(o.metallo) : ui_[fumo]);
        posa(t, ris_.trova(std::string("og.") + (ignoto ? "nascosto" : o.sigla)), x + 6, y + 2, [&](std::uint8_t e, int, int) { return quando ? e : buio[e]; });
        medio.disegna(t, tx, y + 7, ignoto ? "Nascosto" : o.nome, ui_[quando ? bianco : grigio], Allinea::sinistra, ui_[nero]);
        a_capo(t, ignoto ? "Si scopre solo raggiungendolo." : o.testo, tx, y + 30, tw, ui_[quando ? osso : grigio]);
        piccolo.disegna(t, x + CARTA - 10, y + ALTA - 14, ignoto ? "" : nome(o.metallo), quando ? colore(o.metallo) : ui_[grigio], Allinea::destra);
        if (quando) piccolo.disegna(t, tx, y + ALTA - 14, "Raggiunto il " + giorno(quando), ui_[verde]);
        else if (!ignoto && o.quanto > 1) {
            const std::int64_t v = avanzamento(quale, f);
            t.rettangolo_pieno(tx, y + ALTA - 24, tw, 5, ui_[fumo]), t.rettangolo_pieno(tx, y + ALTA - 24, static_cast<int>(tw * v / o.quanto), 5, ui_[ambra]);
            piccolo.disegna(t, tx, y + ALTA - 14, migliaia(v) + " su " + migliaia(o.quanto), ui_[v ? osso : grigio]);
        } else if (!ignoto) piccolo.disegna(t, tx, y + ALTA - 14, "Ancora da raggiungere", ui_[grigio]);
    }
    int x = medio.disegna(t, 32, 482, std::to_string(c.raggiunti()) + " su " + std::to_string(OBIETTIVI), ui_[ambra], Allinea::sinistra, ui_[nero]);
    t.rettangolo_pieno(x + 14, 488, 1, 7, ui_[fumo]);
    for (std::size_t k = 0; k < ho.size(); ++k) {
        const auto m = static_cast<Metallo>(k);
        t.rettangolo_pieno(x + 28, 488, 10, 7, colore(m));
        x = piccolo.disegna(t, x + 44, 488, std::string(nome(m)) + " " + std::to_string(ho[k]) + " su " + std::to_string(tutti[k]), ui_[osso]);
    }
}

void Scena::traguardo(Tela& t, const Annunci& a, int x, int y) const {
    if (a.fila.empty() || a.da < 0) return;
    const double fine = a.dura() - a.da;
    const float q = static_cast<float>(std::clamp(std::min(a.da, fine) / 0.22, 0.0, 1.0)), fuori = (1 - q) * (1 - q);       // entra dal bordo più vicino, e da lì esce
    x += static_cast<int>(fuori * static_cast<float>(x < W / 2 ? -(x + Annunci::LARGO + 2) : W - x + 2));
    const Obiettivo& o = obiettivo(a.fila.front());
    targa(t, x, y, Annunci::LARGO, Annunci::ALTO, 2);
    t.rettangolo_pieno(x, y, 3, Annunci::ALTO, colore(o.metallo));
    const int luce = static_cast<int>((a.da - 0.35) * 150);                       // un riflesso che attraversa il medaglione una volta
    const std::uint8_t* chiaro = tab_.luce(0, Tabelle::LIVELLI - 1);
    posa(t, ris_.trova(std::string("ob.") + o.sigla), x + 9, y + 6, [&](std::uint8_t e, int i, int j) { const int d = i + j / 2 - luce; return d >= 0 && d < 9 ? chiaro[e] : e; });
    piccolo.disegna(t, x + 66, y + 10, "OBIETTIVO RAGGIUNTO", ui_[verde]);
    piccolo.disegna(t, x + Annunci::LARGO - 10, y + 10, nome(o.metallo), colore(o.metallo), Allinea::destra);
    medio.disegna(t, x + 66, y + 24, o.nome, ui_[bianco], Allinea::sinistra, ui_[nero]);
    if (a.fila.size() > 1) piccolo.disegna(t, x + 66, y + 46, a.fila.size() == 2 ? "e un altro ancora" : "e altri " + std::to_string(a.fila.size() - 1), ui_[grigio]);
    else piccolo.disegna(t, x + 66, y + 46, nome(capitolo(a.fila.front())), ui_[grigio]);
}

}  // namespace officina
