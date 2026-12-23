// Bottino sullo schermo: targhetta di ciò che si ha davanti, tasche, inventario a gioco fermo, bottega fra un livello e l'altro.
#include <algorithm>
#include <cmath>
#include <sstream>

#include "scena.hpp"

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;

std::string migliaia(int v) {
    std::string s = std::to_string(v);
    for (int k = static_cast<int>(s.size()) - 3; k > 0; k -= 3) s.insert(static_cast<std::size_t>(k), ".");
    return s;
}
// Le cinque misure che si confrontano, da 0 a 1; l'ultima è scritta in secondi
struct Misura { const char* nome; float v; std::string testo; };
std::array<Misura, 5> misure(const Arma& a) {
    const Scheda s = scheda(a);
    const int danno = s.danno + s.sorte / 2, minuto = 60 * TIC / std::max(1, s.cadenza);
    char r[16];
    std::snprintf(r, sizeof r, "%d,%d s", s.ricarica / TIC, s.ricarica % TIC * 10 / TIC);
    return {{{"DANNO", std::min(1.0f, static_cast<float>(danno) / 110.0f), std::to_string(danno)},
             {"CADENZA", std::min(1.0f, static_cast<float>(minuto) / 840.0f), std::to_string(minuto)},
             {"PRECISIONE", std::clamp(1.0f - s.cono / 0.022f, 0.05f, 1.0f), std::to_string(static_cast<int>(100.0f * std::clamp(1.0f - s.cono / 0.022f, 0.05f, 1.0f)))},
             {"CARICATORE", std::min(1.0f, static_cast<float>(s.caricatore) / 90.0f), std::to_string(s.caricatore)},
             {"RICARICA", std::clamp(1.0f - static_cast<float>(s.ricarica) / 190.0f, 0.05f, 1.0f), r}}};
}
const char* oggetto(const Tasca& t) { return t.tipo == Tasca::cura ? "cura" : t.tipo == Tasca::siero ? "siero" : "modulo"; }
std::string che(const Tasca& t) { return t.tipo == Tasca::cura ? "Cassetta di cura" : t.tipo == Tasca::siero ? "Siero" : t.tipo == Tasca::modulo ? nome(t.quale) : "Tasca vuota"; }
std::string effetto(const Tasca& t) {
    return t.tipo == Tasca::cura ? "Rimette in piedi: si usa con H, o da qui." : t.tipo == Tasca::siero ? "Dodici secondi più veloci e più saldi. Dopo si paga in salute." : t.tipo == Tasca::modulo ? std::string("Un pezzo da montare: ") + spiega(t.quale) + "." : "";
}
}  // namespace

// --- mattoni -----------------------------------------------------------------------------------------------------------

void Scena::targa(Tela& t, int x, int y, int w, int h, int veli) const {
    for (int k = 0; k < veli; ++k) vela(t, x, y, w, h);
    t.cornice(x, y, w, h, ui_[fumo]);
    for (const int a : {x, x + w - 4})                      // gli angoli rinforzati
        for (const int b : {y, y + h - 1}) t.linea_orizzontale(a, a + 3, b, ui_[grigio]);
    for (const int a : {x, x + w - 1})
        for (const int b : {y, y + h - 4}) t.linea_verticale(a, b, b + 3, ui_[grigio]);
}

void Scena::icona(Tela& t, const std::string& nome, int cx, int cy, int largo, int alto) const {
    const Immagine* q = ris_.trova("oggetto." + nome + ".0");
    if (!q) q = ris_.trova("oggetto." + nome);
    if (!q) return;
    int r = 0;
    while (r < 3 && ((q->w >> r) > largo || (q->h >> r) > alto)) ++r;
    const bool pronta = r && q->rw[r - 1] > 0;              // le immagini piccole non hanno copie ridotte: si prende un punto ogni tanti
    const int w = pronta ? q->rw[r - 1] : q->w >> r, h = pronta ? q->rh[r - 1] : q->h >> r;
    std::vector<std::uint8_t> p = pronta ? q->ridotta[r - 1] : q->pix;
    if (r && !pronta) {
        p.assign(static_cast<std::size_t>(w * h), VUOTO);
        for (int i = 0; i < w; ++i)
            for (int j = 0; j < h; ++j) p[static_cast<std::size_t>(i * h + j)] = q->pix[static_cast<std::size_t>(((i << r) + (1 << r) / 2) * q->h + (j << r) + (1 << r) / 2)];
    }
    int a = w, b = -1, c = h, d = -1;                       // l'ingombro vero, senza il bordo vuoto
    for (int i = 0; i < w; ++i)
        for (int j = 0; j < h; ++j)
            if (p[static_cast<std::size_t>(i * h + j)] != VUOTO) a = std::min(a, i), b = std::max(b, i), c = std::min(c, j), d = std::max(d, j);
    const int x = cx - (a + b) / 2, y = cy - (c + d) / 2;
    for (int i = a; i <= b; ++i)
        for (int j = c; j <= d; ++j)
            if (const std::uint8_t e = p[static_cast<std::size_t>(i * h + j)]; e != VUOTO) t.pixel(x + i, y + j, e);
}

int Scena::a_capo(Tela& t, const std::string& testo, int x, int y, int w, std::uint8_t c) const {
    std::istringstream f(testo);
    std::string riga;
    for (std::string p; f >> p;) {
        const std::string q = riga.empty() ? p : riga + " " + p;
        if (piccolo.misura(q) > w && !riga.empty()) piccolo.disegna(t, x, y, riga, c), y += 12, riga = p;
        else riga = q;
    }
    if (!riga.empty()) piccolo.disegna(t, x, y, riga, c), y += 12;
    return y;
}

int Scena::carta(Tela& t, const Arma& a, const Arma* contro, int x, int y, int w) const {
    const int cima = y;
    medio.disegna(t, x, y, nome(a), colore(a.rarita), Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, x + w, y + 5, nome(a.rarita), colore(a.rarita), Allinea::destra);
    y += 24;
    const auto mie = misure(a), sue = contro && contro->c_e() ? misure(*contro) : mie;
    const int barra = w - 128, x0 = x + 76;
    for (std::size_t k = 0; k < mie.size(); ++k, y += 12) {
        piccolo.disegna(t, x, y, mie[k].nome, ui_[osso]);
        const int qui = static_cast<int>(mie[k].v * static_cast<float>(barra)), li = static_cast<int>(sue[k].v * static_cast<float>(barra));
        t.rettangolo_pieno(x0, y, barra, 7, ui_[fumo]);
        t.rettangolo_pieno(x0, y, std::min(qui, li), 7, ui_[osso]);
        if (qui > li) t.rettangolo_pieno(x0 + li, y, qui - li, 7, ui_[verde]);
        if (qui < li) t.rettangolo_pieno(x0 + qui, y, li - qui, 7, ui_[rosso]);
        piccolo.disegna(t, x + w, y, mie[k].testo, mie[k].testo == sue[k].testo ? ui_[osso] : qui > li ? ui_[verde] : qui < li ? ui_[rosso] : ui_[osso], Allinea::destra);
    }
    y += 4;
    for (const Modulo m : a.moduli)
        if (m != Modulo::niente) piccolo.disegna(t, x, y, nome(m), ui_[bianco]), y = a_capo(t, spiega(m), x + 10, y + 11, w - 10, ui_[grigio]) + 2;
    for (const Tratto q : a.tratti)
        if (q != Tratto::niente) piccolo.disegna(t, x, y, nome(q), ui_[ambra]), y = a_capo(t, spiega(q), x + 10, y + 11, w - 10, ui_[grigio]) + 2;
    if (a.rarita == Rarita::unico) y = a_capo(t, storia(a), x, y + 2, w, ui_[osso]);
    return y - cima;
}

// --- durante il gioco --------------------------------------------------------------------------------------------------

void Scena::targhetta(Tela& t, const Mondo& m) const {
    if (m.vicina() < 0) return;
    const Cosa& c = m.cose[static_cast<std::size_t>(m.vicina())];
    const int w = 268, x = W - w - 16, y = 104;
    if (c.tipo == Cosa::arma) {
        const Arma& mia = m.g.armi[static_cast<std::size_t>(m.g.posto(c.pezzo))];
        static Tela prova;                                  // prima si misura quanto è alta, poi si disegna
        const int h = carta(prova, c.pezzo, &mia, 0, 0, w - 24) + 38;
        targa(t, x, y, w, h, 2);
        t.rettangolo_pieno(x, y, 3, h, colore(c.pezzo.rarita));
        carta(t, c.pezzo, &mia, x + 12, y + 10, w - 24);
        t.linea_orizzontale(x + 12, x + w - 13, y + h - 24, ui_[fumo]);
        piccolo.disegna(t, x + 12, y + h - 16, mia.c_e() ? "E  Prendi, lascia " + nome(mia) : "E  Prendi", ui_[bianco]);
        return;
    }
    if (c.tipo == Cosa::modulo) {
        targa(t, x, y, w, 72, 2);
        t.rettangolo_pieno(x, y, 3, 72, ui_[verde]);
        medio.disegna(t, x + 12, y + 10, nome(c.quale), ui_[verde], Allinea::sinistra, ui_[nero]);
        a_capo(t, spiega(c.quale), x + 12, y + 32, w - 24, ui_[osso]);
        piccolo.disegna(t, x + 12, y + 56, "E  Prendi", ui_[bianco]);
        return;
    }
    const char* s = c.quanto >= 3 ? "E  Apri la cassa sigillata" : c.quanto == 2 ? "E  Apri la cassa d'ordinanza" : "E  Apri la cassa";
    const int l = medio.misura(s) + 24;
    targa(t, W / 2 - l / 2, H / 2 + 60, l, 28);
    medio.disegna(t, W / 2, H / 2 + 67, s, ui_[bianco], Allinea::centro, ui_[nero]);
}

void Scena::tasche(Tela& t, const Mondo& m) const {
    const Giocatore& g = m.g;
    const int y = H - 60, x0 = 192;
    targa(t, x0, y, 6 * 34 + 10, 44);
    for (int k = 0; k < 6; ++k) {
        const Tasca& q = g.tasche[static_cast<std::size_t>(k)];
        t.cornice(x0 + 6 + k * 34, y + 6, 31, 32, q.tipo == Tasca::vuota ? ui_[fumo] : ui_[grigio]);
        if (q.tipo != Tasca::vuota) icona(t, oggetto(q), x0 + 21 + k * 34, y + 22, 29, 30);
    }
    targa(t, x0 + 220, y, 62, 44);                          // granate: una sagoma per ognuna che si porta
    for (int k = 0; k < Corredo::GRANATE_MASSIME; ++k) {
        const int x = x0 + 231 + k * 17;
        const std::uint8_t testa = ui_[k < g.granate ? verde : fumo], legno = ui_[k < g.granate ? ambra : fumo];
        t.rettangolo_pieno(x, y + 7, 9, 11, testa), t.rettangolo_pieno(x + 3, y + 18, 3, 14, legno), t.rettangolo_pieno(x + 2, y + 32, 5, 4, ui_[k < g.granate ? grigio : fumo]);
    }
    const std::string s = migliaia(g.monete);               // i tesori sono moneta
    const int w = piccolo.misura(s) + 34;
    targa(t, x0, y - 22, w, 18);
    t.rettangolo_pieno(x0 + 9, y - 17, 6, 8, ui_[ambra]), t.rettangolo_pieno(x0 + 8, y - 16, 8, 6, ui_[ambra]), t.rettangolo_pieno(x0 + 10, y - 15, 2, 4, ui_[bianco]);
    piccolo.disegna(t, x0 + 23, y - 16, s, ui_[ambra]);
    if (g.siero > 0) {
        targa(t, x0 + w + 6, y - 22, 118, 18);
        piccolo.disegna(t, x0 + w + 14, y - 16, "SIERO", ui_[verde]);
        t.rettangolo_pieno(x0 + w + 50, y - 16, 64, 6, ui_[fumo]), t.rettangolo_pieno(x0 + w + 50, y - 16, 64 * std::min(g.siero, SIERO) / SIERO, 6, ui_[verde]);
    }
}

// --- a gioco fermo -----------------------------------------------------------------------------------------------------

void Scena::zaino(Tela& t, const Mondo& m, int voce) const {
    const Giocatore& g = m.g;
    vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 22, "INVENTARIO", ui_[bianco], Allinea::sinistra, ui_[nero]);
    char r[120];
    std::snprintf(r, sizeof r, "Livello %d    Colpi corti %d su %d    Colpi lunghi %d su %d    Granate %d su %d    Moneta %s", g.livello, g.scorta[0], Corredo::SCORTA_MASSIMA[0], g.scorta[1], Corredo::SCORTA_MASSIMA[1], g.granate, Corredo::GRANATE_MASSIME, migliaia(g.monete).c_str());
    medio.disegna(t, 32, 52, r, ui_[osso], Allinea::sinistra, ui_[nero]);
    for (int k = 0; k < 3; ++k) {
        const Arma& a = g.armi[static_cast<std::size_t>(k)];
        const int x = 32 + k * 302, y = 78, w = 292, h = 312;
        targa(t, x, y, w, h);
        if (voce == k) t.cornice(x - 2, y - 2, w + 4, h + 4, ui_[ambra]);
        piccolo.disegna(t, x + 12, y + 10, std::to_string(k + 1) + (k == 0 ? "  ARMA CORTA" : "  ARMA LUNGA"), ui_[grigio]);
        if (k == g.mano) piccolo.disegna(t, x + w - 12, y + 10, "IN MANO", ui_[ambra], Allinea::destra);
        if (!a.c_e()) { medio.disegna(t, x + w / 2, y + 140, "Posto libero", ui_[grigio], Allinea::centro); continue; }
        t.rettangolo_pieno(x, y, 3, h, colore(a.rarita));
        icona(t, immagine(a.modello), x + w / 2, y + 58, 220, 84);
        carta(t, a, nullptr, x + 12, y + 101, w - 24);
    }
    for (int k = 0; k < 6; ++k) {
        const Tasca& q = g.tasche[static_cast<std::size_t>(k)];
        const int x = 32 + k * 150, y = 400, w = 144, h = 74;
        targa(t, x, y, w, h);
        if (voce == 3 + k) t.cornice(x - 2, y - 2, w + 4, h + 4, ui_[ambra]);
        if (q.tipo == Tasca::vuota) { piccolo.disegna(t, x + w / 2, y + 34, "TASCA VUOTA", ui_[fumo], Allinea::centro); continue; }
        icona(t, oggetto(q), x + w / 2, y + 29, 130, 50);
        piccolo.disegna(t, x + w / 2, y + 60, che(q), ui_[osso], Allinea::centro);
    }
    std::string sotto, poi, tasti = "FRECCE  scegli   ";
    if (voce < 3) {
        const Arma& a = g.armi[static_cast<std::size_t>(voce)];
        sotto = a.c_e() ? voce == g.mano ? "È quella che hai in mano." : "Pronta: si impugna con " + std::to_string(voce + 1) + "." : "Una seconda arma lunga trova posto qui.";
        if (a.c_e()) tasti += "INVIO  impugna   ";
        if (a.c_e() && voce) tasti += "CANC  lascia a terra   ";
    } else if (const Tasca& q = g.tasche[static_cast<std::size_t>(voce - 3)]; q.tipo != Tasca::vuota) {
        sotto = effetto(q);
        if (q.tipo == Tasca::modulo) {
            const Arma& a = g.arma();
            poi = !adatto(a.modello, q.quale) ? "Non va su: " + nome(a) : a.ha(q.quale) ? nome(a) + " lo ha già" : a.moduli[1] != Modulo::niente ? "Su " + nome(a) + " prende il posto di: " + nome(a.moduli[0]) : "Si monta su: " + nome(a);
        }
        tasti += q.tipo == Tasca::modulo ? "INVIO  monta sull'arma in mano   CANC  lascia a terra   " : "INVIO  usa   CANC  lascia a terra   ";
    }
    medio.disegna(t, 32, 480, sotto, ui_[bianco], Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, 32, 502, poi, ui_[verde]);
    piccolo.disegna(t, 32, H - 20, tasti + "I  torna al gioco", ui_[osso]);
}

void Scena::bottega(Tela& t, const Corredo& c, const std::vector<Offerta>& v, int voce, int livello) const {
    vela(t, 0, 0, W, H);
    grande.disegna(t, 48, 34, "BOTTEGA", ui_[bianco], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, 48, 66, "I tesori pagano il livello " + std::to_string(livello), ui_[osso], Allinea::sinistra, ui_[nero]);
    grande.disegna(t, W - 48, 34, migliaia(c.monete), ui_[ambra], Allinea::destra, ui_[nero]);
    char r[120];
    std::snprintf(r, sizeof r, "Salute %d    Corti %d su %d    Lunghi %d su %d    Granate %d su %d    Tasche libere %d", c.salute, c.scorta[0], Corredo::SCORTA_MASSIMA[0], c.scorta[1], Corredo::SCORTA_MASSIMA[1], c.granate, Corredo::GRANATE_MASSIME,
                  static_cast<int>(std::count_if(c.tasche.begin(), c.tasche.end(), [](const Tasca& q) { return q.tipo == Tasca::vuota; })));
    piccolo.disegna(t, W - 48, 70, r, ui_[osso], Allinea::destra);
    auto titolo = [](const Offerta& o) -> std::string {
        switch (o.tipo) {
            case Offerta::arma: return nome(o.pezzo);
            case Offerta::modulo: return nome(o.quale);
            case Offerta::cura: return "Cassetta di cura";
            case Offerta::siero: return "Siero";
            case Offerta::corti: return "48 colpi corti";
            case Offerta::lunghi: return "30 colpi lunghi";
            case Offerta::granata: return "Granata a manico";
            default: return "Il medico, subito";
        }
    };
    auto figura = [](const Offerta& o) -> const char* {
        switch (o.tipo) {
            case Offerta::arma: return immagine(o.pezzo.modello);
            case Offerta::modulo: return "modulo";
            case Offerta::siero: return "siero";
            case Offerta::corti: return "caricatore";
            case Offerta::lunghi: return "cartucce";
            case Offerta::granata: return "granata";
            default: return "cura";
        }
    };
    const int n = static_cast<int>(v.size()), passo = 42;
    for (int k = 0; k < n; ++k) {
        const Offerta& o = v[static_cast<std::size_t>(k)];
        const int y = 96 + k * passo;
        const bool qui = k == voce;
        const char* no = impedimento(c, o);
        targa(t, 48, y, 460, passo - 5);
        if (qui) t.cornice(46, y - 2, 464, passo - 1, ui_[ambra]);
        t.rettangolo_pieno(48, y, 3, passo - 5, o.venduta ? ui_[fumo] : o.tipo == Offerta::arma ? colore(o.pezzo.rarita) : o.tipo == Offerta::modulo ? ui_[verde] : ui_[grigio]);
        if (!o.venduta) icona(t, figura(o), 100, y + 18, 96, 34);
        medio.disegna(t, 152, y + 11, titolo(o), o.venduta ? ui_[grigio] : no ? ui_[osso] : ui_[bianco], Allinea::sinistra, ui_[nero]);
        if (no) piccolo.disegna(t, 418, y + 15, no, o.venduta ? ui_[grigio] : ui_[rosso], Allinea::destra);
        const int netto = o.costo - resto(c, o);            // se ciò che si lascia vale di più, la differenza torna in tasca
        if (!o.venduta) medio.disegna(t, 496, y + 11, (netto < 0 ? "+" : "") + migliaia(std::abs(netto)), no ? ui_[grigio] : ui_[ambra], Allinea::destra, ui_[nero]);
    }
    const int y = 96 + n * passo + 4;
    if (voce == n) t.rettangolo_pieno(34, y, 4, 20, ui_[ambra]);
    medio.disegna(t, 48, y + 2, "Livello seguente", voce == n ? ui_[bianco] : ui_[osso], Allinea::sinistra, ui_[nero]);
    // a destra il pezzo scelto, da vicino
    targa(t, 532, 96, 380, 370);
    if (voce < n) {
        const Offerta& o = v[static_cast<std::size_t>(voce)];
        icona(t, figura(o), 722, 156, 300, 110);
        if (o.tipo == Offerta::arma) {
            const Arma& mia = c.armi[static_cast<std::size_t>(c.cede(o.pezzo))];
            int q = 216 + carta(t, o.pezzo, &mia, 550, 216, 344);
            if (mia.c_e() && !o.venduta) piccolo.disegna(t, 550, std::min(q + 6, 448), "In cambio di " + nome(mia) + ", che vale " + migliaia(resto(c, o)), ui_[osso]);
        } else {
            medio.disegna(t, 550, 216, titolo(o), ui_[bianco], Allinea::sinistra, ui_[nero]);
            const std::string s = o.tipo == Offerta::modulo ? std::string("Un pezzo da montare: ") + spiega(o.quale) + ". Finisce in tasca, si monta dall'inventario." : o.tipo == Offerta::cura ? "Va in tasca e si usa con H quando serve." : o.tipo == Offerta::siero ? "Dodici secondi più veloci e più saldi. Dopo si paga in salute."
                                  : o.tipo == Offerta::corti ? "Per pistola e mitra." : o.tipo == Offerta::lunghi ? "Per fucile e rotante." : o.tipo == Offerta::granata ? "Si lancia con G. Stana chi sta dietro un riparo, e chi la vede scappa." : "Riporta la salute a cento prima di ripartire.";
            a_capo(t, s, 550, 242, 344, ui_[osso]);
            if (o.tipo == Offerta::modulo) {
                int q = 282;
                for (const Arma& a : c.armi)
                    if (a.c_e()) piccolo.disegna(t, 550, q, nome(a) + (!adatto(a.modello, o.quale) ? ": non si monta" : a.ha(o.quale) ? ": lo ha già" : a.moduli[1] != Modulo::niente ? std::string(": al posto di ") + nome(a.moduli[0]) : ": si monta"), adatto(a.modello, o.quale) && !a.ha(o.quale) ? ui_[verde] : ui_[grigio]), q += 14;
            }
        }
    } else {
        medio.disegna(t, 550, 116, "Che cosa porti con te", ui_[bianco], Allinea::sinistra, ui_[nero]);
        int q = 146;
        for (const Arma& a : c.armi)
            if (a.c_e()) {
                medio.disegna(t, 550, q, nome(a), colore(a.rarita), Allinea::sinistra, ui_[nero]), q += 20;
                for (const Modulo k : a.moduli) if (k != Modulo::niente) piccolo.disegna(t, 562, q, nome(k), ui_[osso]), q += 12;
                for (const Tratto k : a.tratti) if (k != Tratto::niente) piccolo.disegna(t, 562, q, nome(k), ui_[ambra]), q += 12;
                q += 8;
            }
        for (const Tasca& k : c.tasche) if (k.tipo != Tasca::vuota) piccolo.disegna(t, 550, q, che(k), ui_[osso]), q += 12;
        a_capo(t, "I caricatori si riempiono da soli e restano sempre almeno " + std::to_string(SCORTA_MINIMA) + " colpi corti.", 550, 436, 344, ui_[grigio]);
    }
    piccolo.disegna(t, 48, H - 26, "FRECCE  scegli   INVIO  compra   ESC  livello seguente", ui_[osso]);
}

}  // namespace officina
