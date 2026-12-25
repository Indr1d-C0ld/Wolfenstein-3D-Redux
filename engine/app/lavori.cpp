// Gli incarichi sullo schermo: che cosa c'è da fare, il gesto che avanza, ciò che brucia o sta per saltare, e i segni sulla pianta.
#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

#include "nucleo/incarichi.hpp"
#include "scena.hpp"
#include "segni.hpp"

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA, LARGO = 330;
bool all_inizio(const Mondo& m) { return m.tempo < 11 * TIC; }
bool chiuso(const Impegno& q) { return q.stato == Impegno::fatto || q.stato == Impegno::mancato; }
bool appena(const Mondo& m) { return chiuso(m.impegno) && m.tempo - m.impegno.quando < 9 * TIC; }
}  // namespace

// Il nome dell'immagine: gli oggetti in funzione si muovono, e i nomi delle mappe sono più lunghi di quelli ammessi nei pacchetti
std::string figura_lavoro(const std::string& n, int tempo) {
    if (n == "radio") { constexpr bool LINEA[] = {true, false, true, true, true, false, false, true, false, false}; return LINEA[tempo / 9 % 10] ? "radio_b" : "radio"; }
    if (n == "generatore") return tempo / 5 % 2 ? "generatore_b" : "generatore";
    if (n == "coltura") { constexpr const char* BOLLE[] = {"coltura", "coltura_b", "coltura_c", "coltura_b"}; return BOLLE[tempo / 16 % 4]; }
    if (n == "prigioniero") return tempo / 70 % 6 == 4 ? "prigioniero_b" : "prigioniero";
    if (n == "munizionamento") return "deposito";
    if (n == "munizionamento_innescato") return tempo / 12 % 2 ? "deposito_ib" : "deposito_i";
    if (n == "forziere_aperto") return "forziere_ap";
    if (n == "prigioniero_libero") return "prig_libero";
    if (n == "generatore_fermo") return "generatore_f";
    if (n == "coltura_rotta") return "coltura_r";
    return n;
}

// In alto a sinistra: per intero all'inizio e quando cambia qualcosa, poi una riga sola
void Scena::incarico(Tela& t, const Mondo& m) const {
    if (scuola) return lezione(t);
    const Impegno& q = m.impegno;
    const bool c_e = q.quale != Incarico::nessuno, chiuso = officina::chiuso(q), fatto = q.stato == Impegno::fatto, all_inizio = officina::all_inizio(m), appena = officina::appena(m);
    if (!c_e && !(dono != Incarico::nessuno && all_inizio)) return;
    const Mansione &a = mansione(q.quale), &b = mansione(dono);
    constexpr int X = 16, Y = 16;
    if (!all_inizio && !appena) {
        if (chiuso && m.tempo - q.quando > 24 * TIC) return;
        const std::string s = std::string(a.titolo) + (chiuso ? fatto ? ", fatto" : ", andato" : q.serve > 1 ? ", " + std::to_string(q.fatti) + " su " + std::to_string(q.serve) : "");
        targa(t, X, Y, piccolo.misura(s) + 32, 17);
        segno(t, q.quale, X + 8, Y + 5, 1, ui_[fatto ? verde : chiuso ? rosso : ambra]);
        piccolo.disegna(t, X + 22, Y + 5, s, ui_[chiuso ? grigio : osso], Allinea::sinistra, ui_[nero]);
        return;
    }
    // prima si misura, poi si disegna
    const int w = LARGO, x = X + 12, l = w - 24;
    static Tela prova;
    auto scrivi = [&](Tela& v) {
        int y = Y + 9;
        if (c_e) {
            const Colore c = fatto ? verde : chiuso ? rosso : ambra;
            segno(v, q.quale, x, y + 1, 2, ui_[c]);
            medio.disegna(v, x + 24, y, appena ? fatto ? "Incarico compiuto" : "Incarico andato" : a.titolo, ui_[appena ? c : bianco], Allinea::sinistra, ui_[nero]);
            y += 24;
            if (!chiuso) y = a_capo(v, a.come, x, y, l, ui_[osso]);
            else if (fatto && segue) piccolo.disegna(v, x, y, std::string("Al piano dopo: ") + a.dono, ui_[ambra]), y = a_capo(v, a.dopo, x, y + 12, l, ui_[osso]);
            else y = a_capo(v, fatto ? a.titolo : "Pazienza: da qui si esce lo stesso.", x, y, l, ui_[osso]);
        }
        if (dono != Incarico::nessuno && all_inizio && !appena) {
            if (c_e) y += 3, v.linea_orizzontale(x, x + l - 1, y, ui_[fumo]), y += 7;
            segno(v, dono, x, y, 1, ui_[verde]);
            piccolo.disegna(v, x + 12, y, b.dono, ui_[verde]), y = a_capo(v, b.dopo, x, y + 12, l, ui_[osso]);
        }
        return y;
    };
    const int h = scrivi(prova) - Y + 5;
    targa(t, X, Y, w, h, 2);
    t.rettangolo_pieno(X, Y, 3, h, ui_[!c_e || fatto ? verde : chiuso ? rosso : ambra]);
    scrivi(t);
}

void Scena::tasto(Tela& t, const std::string& s, int& x, int y) const {
    std::string q = s;
    std::replace(q.begin(), q.end(), '_', ' ');
    const int w = std::max(15, piccolo.misura(q) + 9);
    t.rettangolo_pieno(x, y, w, 16, ui_[grigio]), t.rettangolo_pieno(x + 1, y + 1, w - 2, 12, ui_[osso]), t.linea_orizzontale(x + 1, x + w - 2, y + 1, ui_[bianco]);       // il dorso in ombra sotto il piano
    for (int a : {x, x + w - 1}) for (int b : {y, y + 15}) t.pixel(a, b, ui_[inchiostro]);
    piccolo.disegna(t, x + w / 2, y + 4, q, ui_[nero], Allinea::centro);
    x += w + 5;
}

// La lezione in corso: che cosa fare, con quali tasti, e a che punto si è
void Scena::lezione(Tela& t) const {
    constexpr int X = 16, Y = 16, x = X + 12, l = LARGO - 24;
    const int fatta = scuola->appena(), k = fatta >= 0 ? fatta : scuola->attuale();
    const Colore c = fatta >= 0 ? verde : k < 0 ? grigio : ambra;
    static Tela prova;
    auto scrivi = [&](Tela& v) {
        int y = Y + 9;
        medio.disegna(v, x, y, k < 0 ? "Vai avanti" : officina::lezione(k).titolo, ui_[fatta >= 0 ? verde : bianco], Allinea::sinistra, ui_[nero]);
        if (fatta >= 0) piccolo.disegna(v, X + LARGO - 12, y + 5, "FATTO", ui_[verde], Allinea::destra);
        y = a_capo(v, k < 0 ? "Qui non c'è altro da provare: la lezione seguente è nella prossima stanza." : officina::lezione(k).testo, x, y + 24, l, ui_[osso]) + 4;
        if (k >= 0 && fatta < 0) {
            int tx = x;
            std::istringstream s(col_pad ? officina::lezione(k).pad : officina::lezione(k).tasti);
            for (std::string q; s >> q;) tasto(v, (col_pad ? legenda.segno_pad(q) : legenda.segno(q, false)), tx, y);
            y += 24;
        }
        for (int i = 0; i < LEZIONI; ++i) {                 // una tacca per lezione
            const auto st = scuola->stato(i);
            v.rettangolo_pieno(x + i * 17, y, 13, 3, ui_[st == Istruttore::fatta ? verde : i == k ? ambra : st == Istruttore::saltata ? grigio : fumo]);
        }
        return y + 8;
    };
    const int h = scrivi(prova) - Y;
    targa(t, X, Y, LARGO, h, 2), t.rettangolo_pieno(X, Y, 3, h, ui_[c]), scrivi(t);
}

void Scena::quaderno(Tela& t, const Istruttore& i, int x, int y) const {
    targa(t, x - 16, y - 14, 400, 48 + LEZIONI * 21, 2);
    medio.disegna(t, x, y, "Le lezioni", ui_[bianco], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, x + 368, y, std::to_string(i.fatte()) + " su " + std::to_string(LEZIONI), ui_[i.fatte() == LEZIONI ? verde : ambra], Allinea::destra, ui_[nero]);
    y += 30;
    for (int k = 0; k < LEZIONI; ++k, y += 21) {
        const bool fatta = i.stato(k) == Istruttore::fatta;
        t.cornice(x, y, 11, 11, ui_[fatta ? verde : fumo]);
        if (fatta) for (int q = 0; q < 7; ++q) t.rettangolo_pieno(x + 2 + q, y + (q < 3 ? 4 + q : 9 - q), 2, 2, ui_[verde]);
        piccolo.disegna(t, x + 20, y + 2, officina::lezione(k).titolo, ui_[fatta ? osso : grigio]);
        if (fatta) continue;
        std::istringstream s(col_pad ? officina::lezione(k).pad : officina::lezione(k).tasti);       // chi l'ha saltata vede almeno il tasto
        std::vector<std::string> v;
        int w = 0;
        for (std::string q; s >> q;) { q = (col_pad ? legenda.segno_pad(q) : legenda.segno(q, false)); std::string p = q; std::replace(p.begin(), p.end(), '_', ' '), w += std::max(15, piccolo.misura(p) + 9) + 5, v.push_back(q); }
        int tx = x + 368 - w + 5;
        for (const std::string& q : v) tasto(t, q, tx, y - 3);
    }
}

int Scena::largo_incarico(const Mondo& m) const {
    if (scuola) return LARGO;
    const bool c_e = m.impegno.quale != Incarico::nessuno;
    return (all_inizio(m) && (c_e || dono != Incarico::nessuno)) || (c_e && appena(m)) ? LARGO : 0;
}

// Ciò che non aspetta: la miccia che corre, il dispaccio che brucia
void Scena::conto_alla_rovescia(Tela& t, const Mondo& m) const {
    const Impegno& q = m.impegno;
    const bool miccia = q.innesco >= 0 && q.in_corso(), brucia = q.quale == Incarico::dispaccio && q.in_corso() && q.fuoco >= Impegno::ACCORTO;
    if (!miccia && !brucia) return;
    const int w = 208, x = W / 2 - w / 2, y = 108, l = w - 16;
    const float u = std::clamp(miccia ? static_cast<float>(q.innesco) / Impegno::INNESCO : static_cast<float>(Impegno::FUOCO - q.fuoco) / (Impegno::FUOCO - Impegno::ACCORTO), 0.0f, 1.0f);
    const bool poco = miccia ? q.innesco < 8 * TIC : u < 0.4f, su = !poco || m.tempo / 9 % 2 == 0;
    targa(t, x, y, w, 34, 2);
    if (poco && su) t.cornice(x, y, w, 34, ui_[rosso]);
    std::string s = "Il dispaccio brucia";
    if (miccia) s = "Miccia  " + std::to_string((q.innesco + TIC - 1) / TIC) + (q.innesco > TIC ? " secondi" : " secondo");
    medio.disegna(t, W / 2, y + 4, s, ui_[poco ? rosso : ambra], Allinea::centro, ui_[nero]);
    t.rettangolo_pieno(x + 8, y + 25, l, 4, ui_[fumo]), t.rettangolo_pieno(x + 8, y + 25, static_cast<int>(u * static_cast<float>(l)), 4, ui_[poco ? rosso : ambra]);
}

// Davanti a ciò su cui si lavora: il gesto da tenere premuto e quanto ne manca
void Scena::gesto_lungo(Tela& t, const Mondo& m) const {
    const Impegno& q = m.impegno;
    const bool senza = q.quale == Incarico::deposito && !q.carica, svelto = q.quale == Incarico::carte && q.combinazione, lavora = q.mani >= 0 && q.mani == m.vicina() && q.gesto > 0;
    const std::string s = senza ? "Serve una carica" : legenda.frase("E  ", col_pad) + (svelto ? "Componi la combinazione" : mansione(q.quale).gesto);
    const char* sotto = senza ? "Cercala sul piano. O una granata, da lontano" : "Tieni premuto";
    const int w = std::max({medio.misura(s), piccolo.misura(sotto), 150}) + 24, x = W / 2 - w / 2, y = H / 2 + 60;
    targa(t, x, y, w, 40);
    medio.disegna(t, W / 2, y + 6, s, ui_[senza ? osso : bianco], Allinea::centro, ui_[nero]);
    if (!lavora) { piccolo.disegna(t, W / 2, y + 27, sotto, ui_[grigio], Allinea::centro); return; }
    const int l = w - 24, fin = std::min(l, l * q.gesto / std::max(1, q.durata()));
    t.rettangolo_pieno(x + 12, y + 27, l, 6, ui_[fumo]), t.rettangolo_pieno(x + 12, y + 27, fin, 6, ui_[ambra]);
    for (int k = 1; k < 6; ++k) t.linea_verticale(x + 12 + l * k / 6, y + 27, y + 32, ui_[inchiostro]);
    t.rettangolo_pieno(x + 11 + fin, y + 25, 2, 10, ui_[bianco]);
}

// Sulla pianta: il lavoro dov'è, se lo si è visto, e i passaggi che le carte del forziere hanno rivelato
void Scena::pianta_incarico(Tela& t, const Mondo& m, int x0, int y0, int q) const {
    const Mappa& a = m.mappa();
    auto posa = [&](const Punto& p, Incarico i, std::uint8_t c) {
        const int x = x0 + static_cast<int>(p.x * static_cast<float>(q)), y = y0 + static_cast<int>(p.y * static_cast<float>(q));
        t.rettangolo_pieno(x - 5, y - 5, 11, 11, ui_[inchiostro]), t.cornice(x - 5, y - 5, 11, 11, c), segno(t, i, x - 3, y - 3, 1, c);
    };
    if (m.segreti_noti)
        for (int y = 0; y < a.altezza(); ++y)
            for (int x = 0; x < a.larghezza(); ++x)
                if (const Cella& c = a.at(x, y); c.uso == Uso::segreto && c.f > 0.5f)
                    for (int k = 0; k < q * q; ++k) if ((k % q + k / q) % 3 == 0) t.pixel(x0 + x * q + k % q, y0 + y * q + k / q, ui_[ciano]);
    if (m.impegno.quale == Incarico::nessuno) return;
    for (const Cosa& c : m.cose) {
        if (!c.presente || !a.dentro(static_cast<int>(c.p.x), static_cast<int>(c.p.y)) || !viste_[static_cast<std::size_t>(a.indice(static_cast<int>(c.p.x), static_cast<int>(c.p.y)))]) continue;
        if (c.tipo == Cosa::lavoro) posa(c.p, m.impegno.quale, ui_[c.aperta ? grigio : ambra]);
        if ((c.tipo == Cosa::ordigno || c.tipo == Cosa::foglio) && m.impegno.in_corso()) posa(c.p, m.impegno.quale, ui_[bianco]);
    }
    const Impegno& i = m.impegno;
    const char* come = i.stato == Impegno::fatto ? "fatto" : i.stato == Impegno::mancato ? "andato" : i.quale == Incarico::deposito && i.carica ? "hai la carica" : i.quale == Incarico::carte && i.combinazione ? "hai la combinazione" : "da fare";
    const std::string s = std::string(mansione(i.quale).titolo) + ": " + (i.in_corso() && i.serve > 1 ? std::to_string(i.fatti) + " su " + std::to_string(i.serve) : come);
    segno(t, i.quale, 48, H - 99, 1, ui_[i.stato == Impegno::fatto ? verde : i.stato == Impegno::mancato ? rosso : ambra]);
    piccolo.disegna(t, 60, H - 99, s, ui_[i.in_corso() ? bianco : grigio], Allinea::sinistra, ui_[nero]);
}

}  // namespace officina
