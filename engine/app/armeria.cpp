// Il foglio delle armi: tutte e otto, con la confidenza che si è presa, le misure nelle mani di chi gioca, le finiture e quella con cui cominciare.
#include <algorithm>
#include <bit>

#include "nucleo/fogge.hpp"
#include "nucleo/regole.hpp"
#include "scena.hpp"

namespace officina {
const char* che_fa(Modello m) {                             // una riga ciascuna: a che cosa serve, non quanto fa male
    constexpr const char* n[] = {"", "Sempre al fianco. Con il silenziatore è l'arma di chi non vuole farsi sentire.", "Raffiche brevi, colpi dappertutto: quello che lasciano loro va bene anche a te.",
        "Un colpo, uno solo, dove serve. Attraversa il legno e chi ci sta dietro.", "Prende velocità prima di sparare; poi il corridoio è tuo.",
        "Da vicino stende, e spalanca le porte. Oltre le dieci caselle fa solo rumore.", "Non la sente nessuno. Il dardo ci mette il suo tempo, cala, e spesso si riprende.",
        "Acceca chi guarda, rischiara una sala, dà fuoco al legno e chiama gente dove cade.", "Quattro caselle di fuoco. Resta a terra, chi ci passa brucia, e il legno intorno pure."};
    return n[static_cast<std::size_t>(m)];
}
namespace {
const char* breve(Modello m) { constexpr const char* n[] = {"", "Pistola", "Mitra", "Fucile", "Rotante", "Doppietta", "Balestra", "Lanciarazzi", "Lanciafiamme"}; return n[static_cast<std::size_t>(m)]; }
}  // namespace

void Scena::armeria(Tela& t, const Carriera& c, int voce) const {
    voce = std::clamp(voce, 0, 2 * MODELLI - 1);
    const bool sfoglia = voce >= MODELLI;
    voce %= MODELLI;
    constexpr int Y0 = 58, RIGA = 51, X0 = 268, LARGO = 660, VETRINA = 226;
    for (int k = 0; k < MODELLI; ++k) {                     // a sinistra: una riga per arma
        const auto m = static_cast<Modello>(k + 1);
        const int y = Y0 + k * RIGA, g = c.confidenza(m);
        targa(t, 32, y, 224, RIGA - 5);
        if (k == voce) t.cornice(30, y - 2, 228, RIGA - 1, ui_[ambra]);
        icona(t, immagine(m), 72, y + 23, 76, 38);
        medio.disegna(t, 246, y + 6, breve(m), ui_[k == voce ? bianco : g ? osso : grigio], Allinea::destra, ui_[nero]);
        for (int q = 0; q < 4; ++q) t.rettangolo_pieno(200 + q * 12, y + 31, 9, 6, ui_[q < g ? g == 4 ? ambra : verde : fumo]);
        if (c.preferita == m) t.rettangolo_pieno(32, y, 3, RIGA - 5, ui_[ambra]), piccolo.disegna(t, 190, y + 30, "PRIMA", ui_[ambra], Allinea::destra);
    }
    const auto m = static_cast<Modello>(voce + 1);
    if (sfoglia) return catalogo(t, c, m);
    const int g = c.confidenza(m), scelta = c.finiture[static_cast<std::size_t>(m)];
    const std::int64_t caduti = c.conto(static_cast<Conto>(static_cast<int>(Conto::pistola) + voce));
    // la vetrina: l'arma come la si vede in mano, con la finitura scelta
    targa(t, X0, Y0, LARGO, VETRINA, 2);
    medio.disegna(t, X0 + 14, Y0 + 12, nome(m), ui_[bianco], Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, X0 + 14, Y0 + 36, nome_finitura(scelta), ui_[scelta ? ambra : grigio]);
    a_capo(t, che_fa(m), X0 + 14, Y0 + 58, 156, ui_[osso]);
    const int viste = std::popcount(c.fogge[static_cast<std::size_t>(m)]);
    piccolo.disegna(t, X0 + 14, Y0 + 124, "Sezioni usate: " + std::to_string(viste) + " su " + std::to_string(FOGGE), ui_[viste == FOGGE ? ambra : viste ? osso : grigio]);
    for (int k = 0; k < FOGGE; ++k) t.rettangolo_pieno(X0 + 14 + k * 11, Y0 + 138, 8, 5, ui_[c.fogge[static_cast<std::size_t>(m)] >> k & 1 ? viste == FOGGE ? ambra : verde : fumo]);
    if (const Arma& a = c.compagna; a.modello == m) {       // la più fedele di tutte, se è di questo modello
        const Fattura f = fattura(a);
        piccolo.disegna(t, X0 + 14, Y0 + 158, "LA PIÙ FEDELE", ui_[ambra]);
        a_capo(t, nome(a) + (epiteto(a).empty() ? "" : " " + epiteto(a)) + (f.di_serie() ? "" : ", " + std::string(nome(f.casa)) + (a.rarita == Rarita::unico ? "" : " " + std::to_string(f.matricola) + f.lettera)) + ": " + std::to_string(a.caduti) + " nemici.", X0 + 14, Y0 + 171, 170, ui_[osso]);
    }
    const Immagine& q = ris_.rifinita(std::string("arma.") + in_mano(m) + ".ferma", scelta);
    const int qx = std::min(X0 + 200 + (LARGO - 200 - q.w) / 2, X0 + LARGO - 8 - q.w), qy = Y0 + std::max(8, VETRINA - q.h);       // la mano esce dal bordo di sotto
    for (int i = 0; i < q.w; ++i)
        for (int j = 0; j < std::min(q.h, Y0 + VETRINA - 1 - qy); ++j)
            if (const std::uint8_t e = q.pix[static_cast<std::size_t>(i * q.h + j)]; e != VUOTO) t.pixel(qx + i, qy + j, e);
    // le finiture: una di serie, una per ogni grado
    const int y1 = Y0 + VETRINA + 8;
    for (int k = 0; k < FINITURE; ++k) {
        const int x = X0 + k * 133, w = 128;
        const bool mia = k <= g;
        targa(t, x, y1, w, 34);
        if (k == scelta) t.cornice(x, y1, w, 34, ui_[ambra]);
        if (const Immagine* p = ris_.trova("tinta." + std::to_string(k)); p && mia)
            for (int j = 0; j < 24; ++j)                    // un campione: legno, brunitura e metallo, dallo scuro al chiaro
                for (int i = 0; i < 18; ++i) t.pixel(x + 5 + i, y1 + 5 + j, p->pix[static_cast<std::size_t>((j < 8 ? 0 : j < 16 ? 11 : 22) + 2 + i * 8 / 18)]);
        else t.cornice(x + 5, y1 + 5, 18, 24, ui_[fumo]);
        piccolo.disegna(t, x + 29, y1 + 7, nome_finitura(k), ui_[k == scelta ? ambra : mia ? osso : grigio]);
        piccolo.disegna(t, x + 29, y1 + 20, mia ? k == scelta ? "scelta" : "" : "grado " + std::to_string(k), ui_[grigio]);
    }
    // sotto: le misure, e la strada della confidenza
    const int y2 = y1 + 42;
    targa(t, X0, y2, 300, 124);
    chi_ = Corredo{}, chi_.doti = c.vantaggi(), chi_.mestiere = c.mestiere();
    carta(t, Arma{m, Rarita::comune, {}, {}, 0}, nullptr, X0 + 12, y2 + 10, 276);
    piccolo.disegna(t, X0 + 12, y2 + 106, "Nelle tue mani, senza pezzi montati", ui_[grigio]);
    const int x = X0 + 312, w = LARGO - 312;
    targa(t, x, y2, w, 124);
    medio.disegna(t, x + 12, y2 + 8, nome_confidenza(g), ui_[g == 4 ? ambra : g ? verde : grigio], Allinea::sinistra, ui_[nero]);
    const int prima = g ? SOGLIE_MANO[static_cast<std::size_t>(g - 1)] : 0, poi = SOGLIE_MANO[static_cast<std::size_t>(std::min(g, 3))];
    piccolo.disegna(t, x + w - 12, y2 + 13, g < 4 ? std::to_string(caduti) + " su " + std::to_string(poi) + " nemici" : std::to_string(caduti) + " nemici", ui_[osso], Allinea::destra);
    t.rettangolo_pieno(x + 12, y2 + 32, w - 24, 5, ui_[fumo]);
    t.rettangolo_pieno(x + 12, y2 + 32, g < 4 ? static_cast<int>((w - 24) * (caduti - prima) / std::max(1, poi - prima)) : w - 24, 5, ui_[g < 4 ? verde : ambra]);
    int y = y2 + 44;
    for (int k = 1; k <= 4; ++k) t.rettangolo_pieno(x + 12, y + 1, 6, 6, ui_[k <= g ? k == 4 ? ambra : verde : fumo]), y = a_capo(t, std::string(nome_confidenza(k)) + ": " + spiega_confidenza(k), x + 26, y, w - 38, ui_[k <= g ? osso : grigio]);
    piccolo.disegna(t, X0, y2 + 131, c.preferita == m ? "Cominci ogni notte con questa." : g >= PER_COMINCIARE ? m <= Modello::mitra ? "INVIO: cominci la notte con questa in mano, e un pezzo già montato." : "INVIO: cominci la notte con questa in più, carica." : "Quando la senti di casa puoi cominciare la notte con questa.",
                    ui_[c.preferita == m ? ambra : g >= PER_COMINCIARE ? bianco : grigio]);
}

// Tutte le sezioni che gli armaioli fanno per un'arma: quelle avute in mano a colori, le altre in ombra. Gli effetti si leggono comunque
void Scena::catalogo(Tela& t, const Carriera& c, Modello m) const {
    constexpr int X0 = 268, Y0 = 58, LARGO = 128, ALTO = 124, PASSO_X = 133, PASSO_Y = 129;
    constexpr Sezione DI[FOGGE] = {Sezione::canna, Sezione::canna, Sezione::canna, Sezione::castello, Sezione::castello, Sezione::castello, Sezione::presa, Sezione::presa, Sezione::mira, Sezione::mira, Sezione::mira, Sezione::alimentazione, Sezione::alimentazione};
    const std::uint8_t* buio = tab_.luce(0, Tabelle::NORMALE / 4);
    const std::string arma = in_mano(m);
    for (int k = 0; k <= FOGGE; ++k) {
        const int x = X0 + k % 5 * PASSO_X, y = Y0 + k / 5 * PASSO_Y;
        if (k == FOGGE) {                                   // in fondo, le officine
            targa(t, x, y, LARGO + PASSO_X, ALTO);
            piccolo.disegna(t, x + 8, y + 6, "LE OFFICINE", ui_[grigio]), piccolo.disegna(t, x + LARGO + PASSO_X - 8, y + 6, std::to_string(std::popcount(c.case_viste)) + " su " + std::to_string(CASE), ui_[c.case_viste ? osso : grigio], Allinea::destra);
            for (int q = 0; q < CASE; ++q) {
                const bool si = c.case_viste >> q & 1;
                t.rettangolo_pieno(x + 8, y + 23 + q * 17, 5, 5, ui_[si ? verde : fumo]);
                piccolo.disegna(t, x + 18, y + 21 + q * 17, si ? nome(static_cast<Casa>(q)) : "Ancora sconosciuta", ui_[si ? bianco : grigio]);
                if (si) piccolo.disegna(t, x + LARGO + PASSO_X - 8, y + 21 + q * 17, motto(static_cast<Casa>(q)), ui_[grigio], Allinea::destra);
            }
            break;
        }
        const bool si = c.fogge[static_cast<std::size_t>(m)] >> k & 1;
        targa(t, x, y, LARGO, ALTO);
        t.rettangolo_pieno(x, y, 3, ALTO, ui_[si ? verde : fumo]);
        ritratto(t, Abito{arma, "ferma", {"sz." + arma + "." + std::to_string(k)}, c.finiture[static_cast<std::size_t>(m)], {}, 0, 0}, x + LARGO / 2, y + 3, LARGO - 10, 63, false, si ? nullptr : buio);
        t.rettangolo_pieno(x + 3, y + 66, LARGO - 4, 1, ui_[fumo]);
        piccolo.disegna(t, x + 8, y + 70, nome_foggia(m, k), ui_[si ? bianco : grigio]);
        piccolo.disegna(t, x + 8, y + 81, nome(DI[k]), ui_[grigio]);
        int u = x + 8, v = y + 93;
        for (const Effetto& e : effetti(in_vigore().fogge[static_cast<std::size_t>(m)][static_cast<std::size_t>(k)])) {
            if (u > x + 8 && u + piccolo.misura(e.testo) > x + LARGO - 4) u = x + 8, v += 10;
            piccolo.disegna(t, u, v, e.testo, ui_[!si ? grigio : e.meglio ? verde : rosso]), u += piccolo.misura(e.testo) + 7;
        }
    }
    piccolo.disegna(t, X0, 455, "In ombra ciò che non hai ancora avuto in mano. Le sezioni si trovano sulle armi: casse, bottega, comandanti.", ui_[grigio]);
}

}  // namespace officina
