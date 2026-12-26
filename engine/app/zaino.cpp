// Bottino sullo schermo: targhetta di ciò che si ha davanti, tasche, inventario a gioco fermo, bottega fra un livello e l'altro.
#include <algorithm>
#include <cmath>
#include <sstream>

#include "nucleo/fogge.hpp"
#include "nucleo/regole.hpp"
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
std::array<Misura, 5> misure(const Arma& a, const Corredo& di) {
    const Scheda s = di.mia(a);
    const int danno = (s.danno + s.sorte / 2) * s.pallini, minuto = 60 * TIC / std::max(1, s.cadenza);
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

void Scena::icona(Tela& t, const std::string& nome, int cx, int cy, int largo, int alto, int tinta) const {
    const Immagine* q = ris_.trova("oggetto." + nome + ".0");
    if (!q) q = ris_.trova("oggetto." + nome);
    if (!q) q = ris_.trova(nome);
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
            if (const std::uint8_t e = p[static_cast<std::size_t>(i * h + j)]; e != VUOTO) t.pixel(x + i, y + j, tinta < 0 ? e : static_cast<std::uint8_t>(tinta));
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

int Scena::carta(Tela& t, const Arma& a, const Arma* contro, int x, int y, int w, bool stretta) const {
    const int cima = y;
    medio.disegna(t, x, y, nome(a), colore(a.rarita), Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, x + w, y + 5, nome(a.rarita), colore(a.rarita), Allinea::destra);
    y += 24;
    const Fattura f = fattura(a);
    if (!f.di_serie()) {                                    // chi l'ha fatta e che cos'ha di diverso
        const std::string e = epiteto(a);
        piccolo.disegna(t, x, y - 4, e, colore(a.rarita)), piccolo.disegna(t, x + (e.empty() ? 0 : piccolo.misura(e) + 8), y - 4, a.rarita == Rarita::unico ? std::string(nome(f.casa)) : std::string(nome(f.casa)) + " " + std::to_string(f.matricola) + f.lettera, ui_[grigio]);
        y += 12;
    }
    const auto mie = misure(a, chi_), sue = contro && contro->c_e() ? misure(*contro, chi_) : mie;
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
    if (stretta) {                                          // solo i nomi: gli effetti stanno scritti in fondo al foglio
        std::string s, p;
        for (std::size_t k = 0; k < SEZIONI; ++k) if (const int q = in_opera(a, f, static_cast<Sezione>(k))) s += (s.empty() ? "" : ", ") + std::string(nome_foggia(a.modello, indice(static_cast<Sezione>(k), q)));
        for (const Modulo m : a.moduli) if (m != Modulo::niente) p += (p.empty() ? "" : ", ") + std::string(nome(m));
        if (!s.empty()) y = a_capo(t, s, x, y, w, ui_[osso]) + 2;
        if (!p.empty()) y = a_capo(t, p, x, y, w, ui_[bianco]) + 2;
    } else {
        for (std::size_t k = 0; k < SEZIONI; ++k)
            if (const int q = in_opera(a, f, static_cast<Sezione>(k))) {
                const int i = indice(static_cast<Sezione>(k), q);
                const std::vector<Effetto> e = effetti(in_vigore().fogge[static_cast<std::size_t>(a.modello)][static_cast<std::size_t>(i)]);
                int largo = 0;
                for (const Effetto& r : e) largo += piccolo.misura(r.testo) + 8;
                piccolo.disegna(t, x, y, nome_foggia(a.modello, i), ui_[osso]);
                if (piccolo.misura(nome_foggia(a.modello, i)) + largo > w) y += 11;      // non ci sta: va sotto
                int u = x + w - largo + 8;
                for (const Effetto& r : e) piccolo.disegna(t, u, y, r.testo, ui_[r.meglio ? verde : rosso]), u += piccolo.misura(r.testo) + 8;
                y += 12;
            }
        if (f.fuori_serie()) y += 2;
    }
    for (const Modulo m : a.moduli)
        if (!stretta && m != Modulo::niente) piccolo.disegna(t, x, y, nome(m), ui_[bianco]), y = a_capo(t, spiega(m), x + 10, y + 11, w - 10, ui_[grigio]) + 2;
    for (const Tratto q : a.tratti)
        if (q != Tratto::niente) piccolo.disegna(t, x, y, nome(q), ui_[ambra]), y = a_capo(t, spiega(q), x + 10, y + 11, w - 10, ui_[grigio]) + 2;
    if (a.rarita == Rarita::unico && !stretta) y = a_capo(t, storia(a), x, y + 2, w, ui_[osso]);
    return y - cima;
}

int Scena::panno(Tela& t, const Indumento& a, const Indumento* contro, int x, int y, int w) const {
    const int cima = y;
    std::string n = nome(a), poi;                           // un nome lungo va a capo
    while (medio.misura(n) > w && n.rfind(' ') != std::string::npos) poi = n.substr(n.rfind(' ') + 1) + (poi.empty() ? "" : " " + poi), n.erase(n.rfind(' '));
    medio.disegna(t, x, y, n, colore(a.rarita), Allinea::sinistra, ui_[nero]), y += 20;
    if (!poi.empty()) medio.disegna(t, x, y, poi, colore(a.rarita), Allinea::sinistra, ui_[nero]), y += 20;
    y += 2;
    piccolo.disegna(t, x, y, nome(a.posto()), ui_[grigio]), piccolo.disegna(t, x + w, y, nome(a.rarita), colore(a.rarita), Allinea::destra);
    y += 16;
    const std::vector<std::string> e = effetti(a);
    for (std::size_t k = 0; k < e.size(); ++k) t.rettangolo_pieno(x, y + 2, 3, 3, ui_[k < propri(a) ? osso : verde]), y = a_capo(t, e[k], x + 10, y, w - 10, ui_[k < propri(a) ? bianco : verde]) + 1;
    if (a.rarita == Rarita::unico) y = a_capo(t, storia(a), x, y + 4, w, ui_[osso]);
    if (contro && contro->c_e() && !(*contro == a)) {
        y += 6, piccolo.disegna(t, x, y, "ADESSO: " + nome(*contro), colore(contro->rarita)), y += 13;
        for (const std::string& s : effetti(*contro)) y = a_capo(t, s, x + 10, y, w - 10, ui_[grigio]);
    }
    return y - cima;
}

void Scena::grosso(Tela& t, const std::string& s, int x, int y, int k, std::uint8_t c, Allinea a) const {
    static Tela prova(320, 40);
    prova.riempi(0);
    const int w = std::min(320, grande.misura(s) + 2);
    grande.disegna(prova, 0, 6, s, 1);
    if (a != Allinea::sinistra) x -= a == Allinea::centro ? w * k / 2 : w * k;
    for (int giro = 0; giro < 2; ++giro)                    // prima l'ombra
        for (int j = 0; j < 40; ++j)
            for (int i = 0; i < w; ++i)
                if (prova.at(i, j)) t.rettangolo_pieno(x + i * k + (giro ? 0 : k), y + (j - 6) * k + (giro ? 0 : k), k, k, giro ? c : ui_[nero]);
}

std::string Scena::scorte(const Corredo& c, bool tutto) const {
    std::string s = (tutto ? "Colpi corti " : "Corti ") + std::to_string(c.riserva(Calibro::corto)) + " su " + std::to_string(c.massima(Calibro::corto)) + (tutto ? "    Colpi lunghi " : "    Lunghi ") + std::to_string(c.riserva(Calibro::lungo)) + " su " + std::to_string(c.massima(Calibro::lungo));
    for (std::size_t k = static_cast<std::size_t>(Calibro::pallettoni); k < CALIBRI; ++k)
        if (const auto q = static_cast<Calibro>(k); c.usa(q)) s += std::string("    ") + nome(q) + " " + std::to_string(c.riserva(q)) + " su " + std::to_string(c.massima(q));
    return s;
}

// In fondo a destra, sopra l'arma: che cosa si è fatto e quanto vale
void Scena::avvisi(Tela& t) const {
    int y = H - 128;
    for (auto a = avvisi_.rbegin(); a != avvisi_.rend(); ++a, y -= 15) {
        const bool fresco = a->da < 26, vecchio = a->da > 150;
        const std::string s = std::string(nome(a->che)) + (a->quante > 1 ? " x" + std::to_string(a->quante) : "");
        const std::uint8_t c = ui_[vecchio ? grigio : fresco ? bianco : osso];
        const int x = W - 60, giu = a->da < 6 ? 6 - a->da : 0;
        piccolo.disegna(t, x, y - giu, s, c, Allinea::destra, ui_[nero]), piccolo.disegna(t, W - 20, y - giu, "+" + std::to_string(a->punti), ui_[vecchio ? grigio : ambra], Allinea::destra, ui_[nero]);
    }
}

// --- durante il gioco --------------------------------------------------------------------------------------------------

void Scena::targhetta(Tela& t, const Mondo& m) const {
    if (m.vicina() < 0) return;
    const Cosa& c = m.cose[static_cast<std::size_t>(m.vicina())];
    const int w = 268, x = W - w - 16, y = 104;
    if (c.tipo == Cosa::arma) {
        const Arma& mia = m.g.armi[static_cast<std::size_t>(m.g.posto(c.pezzo))];
        static Tela prova;                                  // prima si misura quanto è alta, poi si disegna
        chi_ = m.g;
        const int nuda = carta(prova, c.pezzo, &mia, 0, 0, w - 24) + 38, foto = nuda < 300 ? 92 : 0, h = nuda + foto;      // il ritratto, se ci sta
        targa(t, x, y, w, h, 2);
        t.rettangolo_pieno(x, y, 3, h, colore(c.pezzo.rarita));
        if (foto) ritratto(t, c.pezzo, x + w / 2, y + 6, w - 12, foto - 4), t.linea_orizzontale(x + 12, x + w - 13, y + foto + 2, ui_[fumo]);
        carta(t, c.pezzo, &mia, x + 12, y + 10 + foto, w - 24);
        t.linea_orizzontale(x + 12, x + w - 13, y + h - 24, ui_[fumo]);
        piccolo.disegna(t, x + 12, y + h - 16, legenda.frase(mia.c_e() ? "E  Prendi, lascia " + nome(mia) : "E  Prendi", col_pad), ui_[bianco]);
        return;
    }
    if (c.tipo == Cosa::modulo) {
        targa(t, x, y, w, 72, 2);
        t.rettangolo_pieno(x, y, 3, 72, ui_[verde]);
        medio.disegna(t, x + 12, y + 10, nome(c.quale), ui_[verde], Allinea::sinistra, ui_[nero]);
        a_capo(t, spiega(c.quale), x + 12, y + 32, w - 24, ui_[osso]);
        piccolo.disegna(t, x + 12, y + 56, legenda.frase("E  Prendi", col_pad), ui_[bianco]);
        return;
    }
    if (c.tipo == Cosa::veste) {
        const Indumento& mio = m.g.vesti[c.capo.posto()];
        static Tela prova;
        const int h = panno(prova, c.capo, &mio, 0, 0, w - 24) + 36;
        targa(t, x, y, w, h, 2);
        t.rettangolo_pieno(x, y, 3, h, colore(c.capo.rarita));
        panno(t, c.capo, &mio, x + 12, y + 10, w - 24);
        t.linea_orizzontale(x + 12, x + w - 13, y + h - 24, ui_[fumo]);
        piccolo.disegna(t, x + 12, y + h - 16, legenda.frase(mio.c_e() ? "E  Indossa, lascia l'altro" : "E  Indossa", col_pad), ui_[bianco]);
        return;
    }
    if (c.tipo == Cosa::lavoro) return gesto_lungo(t, m);
    if (!imp.inviti) return;
    const std::string s = legenda.frase(c.quanto >= 3 ? "E  Apri la cassa sigillata" : c.quanto == 2 ? "E  Apri la cassa d'ordinanza" : "E  Apri la cassa", col_pad);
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
    const int bombe = std::min(7, g.granate_massime());     // granate: una sagoma per ognuna che si può portare
    targa(t, x0 + 220, y, 11 + bombe * 17, 44);
    for (int k = 0; k < bombe; ++k) {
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
    const bool abiti = voce >= 9;
    chi_ = g;
    vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 22, "INVENTARIO", ui_[bianco], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, 230, 27, "Armi e tasche", ui_[abiti ? grigio : ambra], Allinea::sinistra, ui_[nero]), medio.disegna(t, 402, 27, "Abiti e vantaggi", ui_[abiti ? ambra : grigio], Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, 32, 56, "Livello " + std::to_string(g.livello) + "    " + scorte(g, true) + "    Granate " + std::to_string(g.granate) + " su " + std::to_string(g.granate_massime()) + "    Moneta " + migliaia(g.monete), ui_[osso]);
    std::string sotto, poi, tasti = "FRECCE  scegli   TAB  altro foglio   ";
    if (abiti) {
        for (int k = 0; k < 4; ++k) {
            const Indumento& a = g.vesti[static_cast<std::size_t>(k)];
            const int x = 32 + k * 226, y = 78, w = 218, h = 236;
            targa(t, x, y, w, h);
            if (voce == 9 + k) t.cornice(x - 2, y - 2, w + 4, h + 4, ui_[ambra]);
            if (!a.c_e()) {
                piccolo.disegna(t, x + 12, y + 10, nome(static_cast<Indumento::Posto>(k)), ui_[grigio]);
                icona(t, immagine(Indumento{static_cast<std::uint8_t>(k * 4 + 1), Rarita::comune, {}}), x + w / 2, y + 84, 160, 84, ui_[fumo]);
                medio.disegna(t, x + w / 2, y + 150, "Niente", ui_[grigio], Allinea::centro);
                continue;
            }
            t.rettangolo_pieno(x, y, 3, h, colore(a.rarita));
            icona(t, immagine(a), x + w / 2, y + 50, 170, 84);
            panno(t, a, nullptr, x + 12, y + 102, w - 24);
        }
        // tutto insieme: abiti, perizie, serie finite
        targa(t, 32, 326, 896, 146);
        piccolo.disegna(t, 44, 336, "CIÒ CHE TI AIUTA, IN TUTTO", ui_[grigio]);
        int n = 0;
        for (int k = 0; k < static_cast<int>(Vantaggio::QUANTI); ++k) {
            const auto q = static_cast<Vantaggio>(k);
            const int tuo = g.innati[q], quanto = g.doti[q];
            if (!quanto) continue;
            const int x = 44 + n / 9 * 296, y = 352 + n % 9 * 13;
            if (n++ >= 27) break;
            piccolo.disegna(t, x, y, scritto(q, quanto), ui_[quanto < 0 ? rosso : tuo == quanto ? osso : verde]);
        }
        if (!n) piccolo.disegna(t, 44, 352, "Ancora niente. Le casse danno abiti, il fascicolo insegna perizie.", ui_[osso]);
        const Indumento& a = g.vesti[static_cast<std::size_t>(voce - 9)];
        sotto = a.c_e() ? "Verde: viene da ciò che indossi. Chiaro: lo sai fare tu." : "Un posto libero: guarda nelle casse e addosso a chi comanda.";
        if (a.c_e()) tasti += "CANC  lascia a terra   ";
    } else {
        for (int k = 0; k < 3; ++k) {
            const Arma& a = g.armi[static_cast<std::size_t>(k)];
            const int x = 32 + k * 302, y = 78, w = 292, h = 312;
            targa(t, x, y, w, h);
            if (voce == k) t.cornice(x - 2, y - 2, w + 4, h + 4, ui_[ambra]);
            piccolo.disegna(t, x + 12, y + 10, std::to_string(k + 1) + (k == 0 ? "  ARMA CORTA" : "  ARMA LUNGA"), ui_[grigio]);
            if (k == g.mano) piccolo.disegna(t, x + w - 12, y + 10, "IN MANO", ui_[ambra], Allinea::destra);
            if (!a.c_e()) { medio.disegna(t, x + w / 2, y + 140, "Posto libero", ui_[grigio], Allinea::centro); continue; }
            t.rettangolo_pieno(x, y, 3, h, colore(a.rarita));
            ritratto(t, a, x + w / 2, y + 10, 200, 84), t.linea_orizzontale(x + 12, x + w - 13, y + 94, ui_[fumo]);
            if (const int giu = y + 101 + carta(t, a, nullptr, x + 12, y + 101, w - 24, true); giu < y + 260) a_capo(t, che_fa(a.modello), x + 12, giu + 8, w - 24, ui_[grigio]);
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
        if (voce < 3) {
            const Arma& a = g.armi[static_cast<std::size_t>(voce)];
            sotto = a.c_e() ? voce == g.mano ? "È quella che hai in mano." : "Pronta: si impugna con " + std::to_string(voce + 1) + "." : "Una seconda arma lunga trova posto qui.";
            if (a.c_e() && a.rarita == Rarita::unico) sotto = storia(a);
            else if (const Fattura f = fattura(a); !f.di_serie()) sotto = std::string(nome(f.casa)) + ": " + stile(f.casa);
            if (a.c_e()) {                                  // che cosa fanno le sezioni e i pezzi, per esteso
                const Fattura f = fattura(a);
                for (std::size_t j = 0; j < SEZIONI; ++j)
                    if (const int q = in_opera(a, f, static_cast<Sezione>(j))) {
                        const int i = indice(static_cast<Sezione>(j), q);
                        poi += (poi.empty() ? "" : "   ") + std::string(nome_foggia(a.modello, i)) + ":";
                        for (const Effetto& r : effetti(in_vigore().fogge[static_cast<std::size_t>(a.modello)][static_cast<std::size_t>(i)])) poi += " " + r.testo;
                    }
                if (a.caduti) sotto += (sotto.size() < 60 ? "  Nemici caduti con questa: " : "  Caduti: ") + std::to_string(a.caduti) + ".";
            }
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
    }
    medio.disegna(t, 32, 480, sotto, ui_[bianco], Allinea::sinistra, ui_[nero]);
    if (piccolo.misura(poi) > 896) a_capo(t, poi, 32, 498, 896, ui_[osso]);
    else piccolo.disegna(t, 32, 502, poi, ui_[!abiti && voce < 3 ? osso : verde]);
    piccolo.disegna(t, 32, H - 20, tasti + legenda.frase("I  torna al gioco", false), ui_[osso]);
}

// Chi si guarda per un momento si lascia capire: nome, mestiere e carattere. In mezzo allo scontro resta una riga sola
void Scena::indole(Tela& t, const Mondo& m) const {
    if (m.osservato < 0 || m.g.lama > 0) return;
    const Guardia& a = m.guardie[static_cast<std::size_t>(m.osservato)];
    const bool noto = a.studiato >= Guardia::CAPITO;
    if (a.allertata && !noto) return;
    constexpr const char* CHI[] = {"guardia", "scelto", "ufficiale", "", "cane"};
    const Ritratto r = descrivi(a.tipo, a.tempra);
    const std::string chi = a.tipo == Tipo::mutante ? a.cognome : a.cognome + ", " + CHI[a.tipo == Tipo::guardia ? 0 : a.tipo == Tipo::ss ? 1 : a.tipo == Tipo::ufficiale ? 2 : 4];
    const bool intero = noto && !a.allertata;
    const std::string uno = noto ? chi + ", " + r.nome : chi;
    const bool foglio = std::find(a.addosso.begin(), a.addosso.end(), "dispaccio") != a.addosso.end(), numeri = std::find(a.addosso.begin(), a.addosso.end(), "combinazione") != a.addosso.end();
    const char* porta = foglio ? "Porta il dispaccio" : numeri ? "Porta la combinazione del forziere" : "";
    const int in_piu = *porta ? 13 : 0, w = std::max({piccolo.misura(uno), intero ? piccolo.misura(r.testo) : 0, piccolo.misura(porta)}) + 16, x = W / 2 + 34, h = (intero ? 32 : 19) + in_piu, y = H / 2 - 26 - h;
    targa(t, x, y, w, h);
    piccolo.disegna(t, x + 8, y + 6, uno, ui_[noto ? a.ira > 0 ? rosso : ambra : osso]);
    if (intero) piccolo.disegna(t, x + 8, y + 19, r.testo, ui_[bianco]);
    if (in_piu) piccolo.disegna(t, x + 8, y + h - 13, porta, ui_[verde]);
    if (!noto) t.rettangolo_pieno(x + 1, y + h - 2, (w - 2) * a.studiato / Guardia::CAPITO, 1, ui_[ambra]);
}

void Scena::bottega(Tela& t, const Corredo& c, const std::vector<Offerta>& v, int voce, int livello, const std::string& avanti) const {
    vela(t, 0, 0, W, H);
    grande.disegna(t, 48, 34, "BOTTEGA", ui_[bianco], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, 48, 66, avanti == "Livello seguente" ? "Dopo il livello " + std::to_string(livello) : "Prima del piano " + std::to_string(livello), ui_[osso], Allinea::sinistra, ui_[nero]);
    grande.disegna(t, W - 48, 34, migliaia(c.monete), ui_[ambra], Allinea::destra, ui_[nero]);
    const auto libere = std::count_if(c.tasche.begin(), c.tasche.end(), [](const Tasca& q) { return q.tipo == Tasca::vuota; });
    piccolo.disegna(t, W - 48, 70, "Salute " + std::to_string(c.salute) + "    " + scorte(c, false) + "    Granate " + std::to_string(c.granate) + " su " + std::to_string(c.granate_massime()) + "    Tasche libere " + std::to_string(libere), ui_[osso], Allinea::destra);
    auto titolo = [](const Offerta& o) -> std::string {
        switch (o.tipo) {
            case Offerta::arma: return nome(o.pezzo);
            case Offerta::modulo: return nome(o.quale);
            case Offerta::cura: return "Cassetta di cura";
            case Offerta::siero: return "Siero";
            case Offerta::corti: return "48 colpi corti";
            case Offerta::lunghi: return "30 colpi lunghi";
            case Offerta::granata: return "Granata a manico";
            case Offerta::veste: return nome(o.capo);
            case Offerta::speciali: { const Calibro q = scheda(o.pezzo).calibro; return std::string(nome(q)) + (q == Calibro::miscela ? ", una tanica" : ", " + std::to_string(DA_BOTTEGA[static_cast<std::size_t>(q)])); }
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
            case Offerta::veste: return immagine(o.capo);
            case Offerta::speciali: return immagine(scheda(o.pezzo).calibro);
            default: return "cura";
        }
    };
    const int n = static_cast<int>(v.size()), passo = n > 10 ? 380 / n : n > 8 ? 37 : 42, mezzo = (passo - 5) / 2;
    chi_ = c;
    for (int k = 0; k < n; ++k) {
        const Offerta& o = v[static_cast<std::size_t>(k)];
        const int y = 96 + k * passo;
        const bool qui = k == voce;
        const char* no = impedimento(c, o);
        targa(t, 48, y, 460, passo - 5);
        if (qui) t.cornice(46, y - 2, 464, passo - 1, ui_[ambra]);
        t.rettangolo_pieno(48, y, 3, passo - 5, o.venduta ? ui_[fumo] : o.tipo == Offerta::arma ? colore(o.pezzo.rarita) : o.tipo == Offerta::veste ? colore(o.capo.rarita) : o.tipo == Offerta::modulo ? ui_[verde] : ui_[grigio]);
        if (!o.venduta) icona(t, figura(o), 100, y + mezzo, 96, passo - 8);
        const bool largo = medio.misura(titolo(o)) + (no ? piccolo.misura(no) : 0) > 256;
        (largo ? piccolo : medio).disegna(t, 152, y + mezzo - (largo ? 3 : 7), titolo(o), o.venduta ? ui_[grigio] : no ? ui_[osso] : ui_[bianco], Allinea::sinistra, ui_[nero]);
        if (no) piccolo.disegna(t, 418, y + mezzo - 3, no, o.venduta ? ui_[grigio] : ui_[rosso], Allinea::destra);
        const int netto = o.costo - resto(c, o);            // se ciò che si lascia vale di più, la differenza torna in tasca
        if (!o.venduta) medio.disegna(t, 496, y + mezzo - 7, (netto < 0 ? "+" : "") + migliaia(std::abs(netto)), no ? ui_[grigio] : ui_[ambra], Allinea::destra, ui_[nero]);
    }
    const int y = 96 + n * passo + 4;
    if (voce == n) t.rettangolo_pieno(34, y, 4, 20, ui_[ambra]);
    medio.disegna(t, 48, y + 2, avanti, voce == n ? ui_[bianco] : ui_[osso], Allinea::sinistra, ui_[nero]);
    // a destra il pezzo scelto, da vicino
    targa(t, 532, 96, 380, 370);
    if (voce < n) {
        const Offerta& o = v[static_cast<std::size_t>(voce)];
        if (o.tipo == Offerta::arma) ritratto(t, o.pezzo, 722, 100, 340, 108), t.linea_orizzontale(550, 893, 209, ui_[fumo]);
        else icona(t, figura(o), 722, 156, 300, 110);
        if (o.tipo == Offerta::arma) {
            const Arma& mia = c.armi[static_cast<std::size_t>(c.cede(o.pezzo))];
            int q = 216 + carta(t, o.pezzo, &mia, 550, 216, 344);
            if (q < 410) q = a_capo(t, che_fa(o.pezzo.modello), 550, q + 6, 344, ui_[osso]);
            if (mia.c_e() && !o.venduta) piccolo.disegna(t, 550, std::min(q + 6, 448), "In cambio di " + nome(mia) + ", che vale " + migliaia(resto(c, o)), ui_[osso]);
        } else if (o.tipo == Offerta::veste) {
            const Indumento& mio = c.vesti[o.capo.posto()];
            panno(t, o.capo, &mio, 550, 216, 344);
        } else {
            medio.disegna(t, 550, 216, titolo(o), ui_[bianco], Allinea::sinistra, ui_[nero]);
            const std::string s = o.tipo == Offerta::modulo ? std::string("Un pezzo da montare: ") + spiega(o.quale) + ". Finisce in tasca, si monta dall'inventario." : o.tipo == Offerta::cura ? "Va in tasca e si usa con H quando serve." : o.tipo == Offerta::siero ? "Dodici secondi più veloci e più saldi. Dopo si paga in salute."
                                  : o.tipo == Offerta::corti ? "Per pistola e mitra." : o.tipo == Offerta::lunghi ? "Per fucile e rotante." : o.tipo == Offerta::speciali ? std::string(o.pezzo.modello == Modello::doppietta ? "Per la doppietta" : o.pezzo.modello == Modello::balestra ? "Per la balestra" : o.pezzo.modello == Modello::segnalatore ? "Per la pistola lanciarazzi" : "Per il lanciafiamme") + ", e per nient'altro." : o.tipo == Offerta::granata ? "Si lancia con G. Stana chi sta dietro un riparo, e chi la vede scappa." : "Riporta la salute a cento prima di ripartire.";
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
        for (const Indumento& k : c.vesti) if (k.c_e() && q < 400) piccolo.disegna(t, 550, q, nome(k), colore(k.rarita)), q += 12;
        for (const Tasca& k : c.tasche) if (k.tipo != Tasca::vuota && q < 424) piccolo.disegna(t, 550, q, che(k), ui_[osso]), q += 12;
        a_capo(t, "I caricatori si riempiono da soli e restano sempre almeno " + std::to_string(SCORTA_MINIMA) + " colpi corti.", 550, 436, 344, ui_[grigio]);
    }
    piccolo.disegna(t, 48, H - 26, "FRECCE  scegli   INVIO  compra   ESC  prosegui", ui_[osso]);
}

}  // namespace officina
