// Gli incarichi sullo schermo: che cosa c'è da fare, il gesto che avanza, ciò che brucia o sta per saltare, e i segni sulla pianta.
#include <algorithm>
#include <cmath>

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

int Scena::largo_incarico(const Mondo& m) const {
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
    const std::string s = senza ? "Serve una carica" : std::string("E  ") + (svelto ? "Componi la combinazione" : mansione(q.quale).gesto);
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
