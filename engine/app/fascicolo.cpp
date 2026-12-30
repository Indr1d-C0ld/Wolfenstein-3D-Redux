// Ciò che resta fra una notte e l'altra, sullo schermo: grado e livello, perizie, raccolta, registro, albo. E la pagella di un piano.
#include <algorithm>
#include <cmath>

#include "nucleo/spedizione.hpp"
#include "scena.hpp"

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;

std::string migliaia(std::int64_t v) {
    std::string s = std::to_string(v);
    for (int k = static_cast<int>(s.size()) - 3; k > 0; k -= 3) s.insert(static_cast<std::size_t>(k), ".");
    return s;
}
std::string valore(Conto c, std::int64_t v) {
    if (c == Conto::secondi) { char r[32]; std::snprintf(r, sizeof r, "%lld h %02lld min", static_cast<long long>(v / 3600), static_cast<long long>(v / 60 % 60)); return r; }
    if (c == Conto::metri) return v < 1000 ? std::to_string(v) + " m" : migliaia(v / 1000) + "," + std::to_string(v % 1000 / 100) + " km";
    return migliaia(v);
}
}  // namespace

// Lo scudo di un grado: bronzo, argento, oro; uno, due, tre galloni; l'ultimo ha una stella e lo smalto rosso
void Scena::insegna(Tela& t, int grado, int cx, int cy, int alto) const {
    const int passo = alto >= 100 ? 2 : 1, h = alto / passo, w = h * 82 / 100, metallo = grado > 8 ? 2 : grado / 3, galloni = grado % 3 + 1;
    constexpr int M[3][5][3] = {{{58, 26, 12}, {112, 58, 26}, {164, 96, 46}, {212, 144, 78}, {250, 206, 142}}, {{44, 48, 56}, {90, 98, 108}, {140, 148, 156}, {190, 196, 200}, {244, 246, 244}}, {{76, 42, 6}, {146, 92, 16}, {206, 146, 36}, {244, 196, 74}, {255, 244, 178}}};
    constexpr int S[4][3][3] = {{{16, 30, 20}, {26, 50, 32}, {40, 74, 46}}, {{12, 22, 44}, {20, 38, 74}, {34, 60, 108}}, {{30, 14, 40}, {52, 24, 68}, {80, 40, 100}}, {{52, 6, 8}, {98, 14, 14}, {150, 28, 22}}};
    std::uint8_t m[5], s[3];
    for (std::size_t k = 0; k < 5; ++k) m[k] = tab_.vicino(M[metallo][k][0], M[metallo][k][1], M[metallo][k][2]);
    const std::size_t smalto = grado > 8 ? 3 : static_cast<std::size_t>(metallo);
    for (std::size_t k = 0; k < 3; ++k) s[k] = tab_.vicino(S[smalto][k][0], S[smalto][k][1], S[smalto][k][2]);
    auto mezzo = [&](float v) { const float q = (v - 0.42f) / 0.58f; return v < 0 || v > 1 ? -1.0f : v < 0.06f ? 0.90f + v * 1.6f : v < 0.42f ? 1.0f : std::sqrt(std::max(0.0f, 1 - std::pow(q, 1.9f))); };
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const float u = (static_cast<float>(i) + 0.5f) / static_cast<float>(w) * 2 - 1, v = (static_cast<float>(j) + 0.5f) / static_cast<float>(h), l = mezzo(v), dentro = l - std::abs(u);
            if (dentro < 0) continue;
            const float bordo = std::min(dentro * 0.41f, std::min(v, 1.0f)), giu = mezzo(v + 0.055f) - std::abs(u);
            std::uint8_t c;
            if (bordo < 0.055f || giu < 0) c = v < 0.055f ? m[bordo < 0.02f ? 3 : 4] : u < -0.2f && v < 0.72f ? m[bordo < 0.02f ? 2 : 4] : u < 0 && v >= 0.72f ? m[2] : m[bordo < 0.02f ? 0 : 1];        // la cornice prende luce da sinistra
            else if (bordo < 0.085f) c = m[0];
            else {
                c = s[v < 0.34f - 0.12f * u ? 2 : v < 0.72f - 0.1f * u ? 1 : 0];
                if (grado > 8) {                            // una stella a otto raggi
                    const float x = u * 0.82f, y = v * 2 - 0.92f, r = std::hypot(x, y), a = std::atan2(x, y), k = std::abs(std::remainder(a, 0.7853982f)) / 0.3926991f, raggio = 0.56f - 0.34f * k;
                    if (r < 0.13f) c = r < 0.08f ? m[4] : m[2];
                    else if (r < raggio) c = std::remainder(a, 0.7853982f) < 0 ? m[4] : m[2];
                    else if (r < raggio + 0.05f) c = m[0];
                } else
                    for (int g = 0; g < galloni; ++g) {
                        const float y = v - (0.50f - 0.085f * static_cast<float>(galloni - 1) + 0.17f * static_cast<float>(g)) - 0.20f * std::abs(u);
                        if (std::abs(u) < 0.70f && y > -0.05f && y < 0.062f) c = y < -0.025f ? m[4] : y < 0.025f ? m[3] : y < 0.048f ? m[1] : m[0];
                    }
            }
            t.rettangolo_pieno(cx - w * passo / 2 + i * passo, cy - h * passo / 2 + j * passo, passo, passo, c);
        }
}

void Scena::fascicolo(Tela& t, const Carriera& c, int foglio, int voce, bool conferma, const Fatti* finora) const {
    static constexpr const char* NOMI[FOGLI] = {"Grado", "Perizie", "Armi", "Raccolta", "Registro", "Voci", "Obiettivi", "Albo"};
    t.riempi(ui_[inchiostro]);
    grande.disegna(t, 32, 18, "FASCICOLO", ui_[bianco], Allinea::sinistra, ui_[nero]);
    int x = 214;
    for (int k = 0; k < FOGLI; ++k) {
        const int fine = medio.disegna(t, x, 23, NOMI[k], ui_[k == foglio ? ambra : grigio], Allinea::sinistra, ui_[nero]);
        if (k == foglio) t.rettangolo_pieno(x, 43, fine - x, 2, ui_[ambra]);
        x = fine + 20;
    }
    const int liberi = c.liberi();
    if (liberi > 0) piccolo.disegna(t, W - 32, 27, std::to_string(liberi) + (liberi == 1 ? " punto" : " punti"), ui_[verde], Allinea::destra, ui_[nero]);
    t.linea_orizzontale(32, W - 33, 46, ui_[fumo]);
    std::string tasti = "TAB  pagina   ESC  indietro";
    char r[200];

    if (foglio == fg_grado) {
        const int l = c.livello(), g = c.grado();
        insegna(t, g, 164, 178, 208);
        grande.disegna(t, 164, 304, nome_grado(g), ui_[bianco], Allinea::centro, ui_[nero]);
        medio.disegna(t, 164, 336, "Grado " + std::to_string(g + 1) + " di " + std::to_string(Carriera::GRADI), ui_[osso], Allinea::centro);
        const int x0 = 330, w = 598, qui = Carriera::serve(l), poi = Carriera::serve(l + 1);
        piccolo.disegna(t, x0, 68, "LIVELLO", ui_[grigio]);
        grosso(t, std::to_string(l), x0, 82, 3, ui_[ambra]);
        const float u = l >= Carriera::LIVELLI ? 1.0f : static_cast<float>(c.esperienza - qui) / static_cast<float>(std::max(1, poi - qui));
        t.rettangolo_pieno(x0 + 110, 108, w - 110, 14, ui_[fumo]), t.rettangolo_pieno(x0 + 110, 108, static_cast<int>(u * static_cast<float>(w - 110)), 14, ui_[ambra]);
        if (l < Carriera::LIVELLI) std::snprintf(r, sizeof r, "%s su %s per il livello %d", migliaia(c.esperienza - qui).c_str(), migliaia(poi - qui).c_str(), l + 1);
        else std::snprintf(r, sizeof r, "Oltre non si sale: quello che c'era da imparare lo sai");
        piccolo.disegna(t, x0 + 110, 92, r, ui_[osso]), piccolo.disegna(t, W - 32, 92, "In tutto " + migliaia(c.esperienza), ui_[grigio], Allinea::destra);
        // la strada: dieci gradi, quelli fatti accesi
        for (int k = 0; k < Carriera::GRADI; ++k) {
            const int px = x0 + 24 + k * 61;
            if (k + 1 < Carriera::GRADI) t.rettangolo_pieno(px + 18, 190, 26, 2, ui_[k < g ? ambra : fumo]);
            if (k <= g) insegna(t, k, px, 190, 40);
            else t.cornice(px - 12, 178, 24, 26, ui_[fumo]);
            piccolo.disegna(t, px, 218, std::to_string(1 + k * Carriera::LIVELLI / Carriera::GRADI), ui_[k <= g ? osso : fumo], Allinea::centro);
        }
        const Vantaggi v = c.vantaggi();
        piccolo.disegna(t, x0, 246, "CIÒ CHE PORTI IN OGNI PARTITA", ui_[grigio]);
        int n = 0;
        for (int k = 0; k < static_cast<int>(Vantaggio::QUANTI) && n < 24; ++k)
            if (const auto q = static_cast<Vantaggio>(k); v[q]) piccolo.disegna(t, x0 + n / 8 * 204, 262 + n % 8 * 13, scritto(q, v[q]), ui_[osso]), ++n;
        if (!n) a_capo(t, "Ancora niente. Ogni livello dà un punto, e i punti si spendono in perizie: restano anche quando una notte va male. Pure una serie intera di reperti dà un vantaggio che non si perde.", x0, 262, 520, ui_[osso]);
        const int pezzi = static_cast<int>(std::count_if(c.pezzi.begin(), c.pezzi.end(), [](int k) { return k > 0; }));
        targa(t, 32, 386, 896, 88);
        const std::array<std::pair<const char*, std::string>, 5> righe{{{"NOTTI VINTE", migliaia(c.conto(Conto::vinte)) + " su " + migliaia(c.conto(Conto::notti))}, {"PIANI SUPERATI", migliaia(c.conto(Conto::piani))}, {"NEMICI A TERRA", migliaia(c.conto(Conto::guardie) + c.conto(Conto::scelti) + c.conto(Conto::ufficiali) + c.conto(Conto::mutanti) + c.conto(Conto::cani) + c.conto(Conto::castellano) + c.conto(Conto::primario) + c.conto(Conto::fonditore) + c.conto(Conto::palombaro) + c.conto(Conto::capostazione))},
                                                                  {"RACCOLTA", std::to_string(pezzi) + " su " + std::to_string(REPERTI)}, {"RIGORE VINTO", c.rigore_vinto < 0 ? "nessuno" : std::to_string(c.rigore_vinto) + ", " + rigore(c.rigore_vinto).nome}}};
        for (std::size_t k = 0; k < righe.size(); ++k) piccolo.disegna(t, 50 + static_cast<int>(k) * 176, 406, righe[k].first, ui_[grigio]), medio.disegna(t, 50 + static_cast<int>(k) * 176, 426, righe[k].second, ui_[bianco], Allinea::sinistra, ui_[nero]);
    } else if (foglio == fg_perizie) {
        voce = std::clamp(voce, 0, PERIZIE - 1);
        for (int q = 0; q < 5; ++q) {
            const auto ramo = static_cast<Ramo>(q);
            const int px = 32 + q * 181, w = 172, spesi = c.addestramento.spesi(ramo);
            medio.disegna(t, px, 58, nome(ramo), ui_[bianco], Allinea::sinistra, ui_[nero]), piccolo.disegna(t, px + w, 63, std::to_string(spesi), ui_[spesi ? ambra : grigio], Allinea::destra);
            piccolo.disegna(t, px, 78, motto(ramo), ui_[grigio]);
            for (int k = 0; k < 5; ++k) {
                const int quale = q * 5 + k, py = 96 + k * 62, fatti = c.addestramento.gradi[static_cast<std::size_t>(quale)];
                const Perizia& p = perizia(quale);
                const bool piena = fatti >= p.gradi, chiusa = spesi < p.soglia, si = c.addestramento.puo(quale, liberi);
                if (k) t.rettangolo_pieno(px + w / 2 - 1, py - 8, 2, 8, ui_[chiusa ? fumo : grigio]);
                targa(t, px, py, w, 54);
                if (quale == voce) t.cornice(px - 2, py - 2, w + 4, 58, ui_[ambra]);
                t.rettangolo_pieno(px, py, 3, 54, ui_[piena ? ambra : fatti ? verde : si ? bianco : fumo]);
                medio.disegna(t, px + 12, py + 7, p.nome, ui_[chiusa ? grigio : piena ? ambra : bianco], Allinea::sinistra, ui_[nero]);
                for (int s = 0; s < p.gradi; ++s) t.rettangolo_pieno(px + 12 + s * 13, py + 33, 10, 8, ui_[s < fatti ? piena ? ambra : verde : fumo]);
                if (chiusa) piccolo.disegna(t, px + w - 10, py + 34, "da " + std::to_string(p.soglia) + " punti", ui_[grigio], Allinea::destra);
                else if (p.soglia >= 8) piccolo.disegna(t, px + w - 10, py + 34, "maestria", ui_[ambra], Allinea::destra);
            }
        }
        const Perizia& p = perizia(voce);
        const int fatti = c.addestramento.gradi[static_cast<std::size_t>(voce)], spesi = c.addestramento.spesi(p.ramo);
        const int fine = medio.disegna(t, 32, 414, p.nome, ui_[ambra], Allinea::sinistra, ui_[nero]);
        piccolo.disegna(t, fine + 14, 419, "grado " + std::to_string(fatti) + " di " + std::to_string(p.gradi) + (fatti ? "    adesso: " + scritto(p.che, p.quanto * fatti) : "") + (fatti < p.gradi ? "    poi: " + scritto(p.che, p.quanto * (fatti + 1)) : ""), ui_[verde]);
        a_capo(t, p.testo, 32, 438, 800, ui_[osso]);
        const char* no = fatti >= p.gradi ? "La sai già tutta." : spesi < p.soglia ? "Prima servono più punti in questo ramo." : liberi <= 0 ? "Non hai punti: arrivano salendo di livello." : "";
        piccolo.disegna(t, 32, 466, conferma ? "CANC ancora una volta: dimentichi tutto e riprendi ogni punto." : no, ui_[conferma ? rosso : grigio]);
        tasti = std::string("FRECCE  scegli   ") + (*no ? "" : "INVIO  impara   ") + (c.addestramento.spesi() ? "CANC  ricomincia da capo   " : "") + tasti;
    } else if (foglio == fg_armi) {
        armeria(t, c, voce);
        tasti = std::string("SU GIÙ  arma   ") + (voce < MODELLI ? "SINISTRA DESTRA  finitura   E  catalogo   " : "E  torna all'arma   ") + tasti;
    } else if (foglio == fg_raccolta) {
        voce = std::clamp(voce, 0, REPERTI - 1);
        for (int s = 0; s < SERIE; ++s) {
            const int py = 56 + s * 63;
            const bool intera = c.completa(s);
            int quanto = 0, ha = 0;
            const Vantaggio che = premio(s, quanto);
            for (int k = 0; k < 5; ++k) ha += c.pezzi[static_cast<std::size_t>(s * 5 + k)] > 0;
            medio.disegna(t, 32, py + 8, serie(s), ui_[intera ? ambra : bianco], Allinea::sinistra, ui_[nero]);
            piccolo.disegna(t, 32, py + 28, intera ? "Serie intera" : std::to_string(ha) + " su 5", ui_[intera ? ambra : grigio]), piccolo.disegna(t, 32, py + 41, scritto(che, quanto), ui_[intera ? verde : fumo]);
            for (int k = 0; k < 5; ++k) {
                const int quale = s * 5 + k, px = 222 + k * 142, n = c.pezzi[static_cast<std::size_t>(quale)];
                const Reperto& q = reperto(quale);
                targa(t, px, py, 136, 58);
                if (quale == voce) t.cornice(px - 2, py - 2, 140, 62, ui_[ambra]);
                if (n) t.rettangolo_pieno(px, py, 3, 58, colore(q.rarita));
                icona(t, std::string("r_") + q.sigla, px + 68, py + 29, 120, 52, n ? -1 : ui_[fumo]);
                if (n > 1) piccolo.disegna(t, px + 130, py + 46, "x" + std::to_string(n), ui_[osso], Allinea::destra);
            }
        }
        const Reperto& q = reperto(voce);
        const int n = c.pezzi[static_cast<std::size_t>(voce)];
        medio.disegna(t, 32, 444, n ? q.nome : "Ancora da trovare", n ? colore(q.rarita) : ui_[grigio], Allinea::sinistra, ui_[nero]);
        piccolo.disegna(t, W - 32, 449, std::string(nome(q.rarita)) + (n ? ", vale " + migliaia(q.valore) : ""), colore(q.rarita), Allinea::destra);
        a_capo(t, n ? q.testo : "I reperti stanno dietro le pareti che cedono, nei caveau e addosso a chi comanda. Entrano nella raccolta se esci vivo dal piano.", 32, 468, 860, ui_[osso]);
        tasti = "FRECCE  guarda   " + tasti;
    } else if (foglio == fg_registro) {
        constexpr int QUANTI = static_cast<int>(Conto::QUANTI), RIGHE = (QUANTI + 3) / 4, PASSO = std::min(22, 410 / RIGHE);      // sotto resta il posto per la mira
        for (int k = 0; k < QUANTI; ++k) {
            const auto q = static_cast<Conto>(k);
            const int px = 32 + k / RIGHE * 226, py = 60 + k % RIGHE * PASSO;
            const std::int64_t v = c.conto(q);
            if (k % RIGHE % 2 == 0) vela(t, px, py - 4, 218, PASSO), t.rettangolo_pieno(px, py - 4, 218, PASSO, ui_[nero]);
            piccolo.disegna(t, px + 8, py + 1, nome(q), ui_[v ? osso : grigio]), medio.disegna(t, px + 212, py - 3, valore(q, v), ui_[v ? bianco : fumo], Allinea::destra, ui_[nero]);
        }
        const std::int64_t s = c.conto(Conto::sparati);
        std::snprintf(r, sizeof r, "Mira di una vita: %lld%%", static_cast<long long>(s ? 100 * c.conto(Conto::a_segno) / s : 0));
        medio.disegna(t, 32, 474, r, ui_[ambra], Allinea::sinistra, ui_[nero]);
    } else if (foglio == fg_voci) {
        voci(t, c, voce);
        tasti = "SU GIÙ  conversazione   " + tasti;
    } else if (foglio == fg_obiettivi) {
        obiettivi(t, c, voce, finora ? *finora : Fatti{c});
        tasti = "SU GIÙ  capitolo   " + tasti;
    } else {
        medio.disegna(t, 32, 60, "Le dieci notti migliori", ui_[osso], Allinea::sinistra, ui_[nero]);
        constexpr int X[] = {60, 170, 300, 420, 540, 660, 780, 900};
        constexpr const char* T[] = {"", "PUNTI", "ESITO", "PIANI", "ORA", "CADUTE", "RIGORE", "SEME"};
        for (int k = 1; k < 8; ++k) piccolo.disegna(t, X[k], 92, T[k], ui_[grigio], Allinea::destra);
        for (std::size_t k = 0; k < c.albo.size(); ++k) {
            const Impresa& i = c.albo[k];
            const int py = 112 + static_cast<int>(k) * 34, ore = (22 * 60 + i.minuti) % 1440;
            if (k % 2 == 0) t.rettangolo_pieno(32, py - 6, W - 64, 30, ui_[nero]);
            const std::uint8_t col = ui_[i.finita ? k == 0 ? ambra : bianco : osso];
            std::snprintf(r, sizeof r, "%d:%02d", ore / 60, ore % 60);
            const std::string riga[] = {std::to_string(k + 1), migliaia(i.punti), i.finita ? i.minuti <= Spedizione::ALBA ? "prima dell'alba" : "fuori, di giorno" : "non finita", std::to_string(i.piani), r, std::to_string(i.cadute), std::to_string(i.rigore), std::to_string(i.seme)};
            for (std::size_t q = 0; q < 8; ++q) q == 2 ? piccolo.disegna(t, X[q], py + 3, riga[q], col, Allinea::destra) : medio.disegna(t, X[q], py, riga[q], col, Allinea::destra, ui_[nero]);
        }
        if (c.albo.empty()) a_capo(t, "Ancora nessuna notte. Conta quanti piani si fanno, a che ora se ne esce, quante volte si cade e quanto rigore si è scelto. Il seme permette di rifare la stessa notte.", 32, 120, 560, ui_[osso]);
    }
    piccolo.disegna(t, 32, H - 20, tasti, ui_[grigio]);
}

// La pagella sta a destra; i numeri corrono per poco più di un secondo
void Scena::pagella(Tela& t, const Mondo& m, const Pagella& p, double da) const {
    const int x = 508, w = 420, y0 = 40;
    const float corre = std::clamp(static_cast<float>(da) / 1.3f, 0.0f, 1.0f);
    targa(t, x, y0, w, 440);
    const std::uint8_t c = ui_[!p.superato ? grigio : p.voto == 'S' ? rosso : p.voto == 'A' ? ambra : p.voto == 'B' ? verde : p.voto == 'C' ? azzurro : osso];
    piccolo.disegna(t, x + 20, y0 + 12, "VOTO", ui_[grigio]);
    grosso(t, std::string(1, p.voto), x + 22, y0 + 28, 3, c);
    piccolo.disegna(t, x + 20, y0 + 112, std::to_string(static_cast<int>(static_cast<float>(p.punteggio) * corre)) + " su 100", ui_[osso]);
    constexpr const char* PARTI[] = {"SCOPERTA", "MESTIERE", "PELLE", "TEMPO"};
    constexpr int MASSIMI[] = {30, 35, 20, 15};
    for (std::size_t k = 0; k < 4; ++k) {
        const int y = y0 + 18 + static_cast<int>(k) * 25, l = 190;
        piccolo.disegna(t, x + 120, y + 2, PARTI[k], ui_[osso]);
        t.rettangolo_pieno(x + 184, y, l, 11, ui_[fumo]), t.rettangolo_pieno(x + 184, y, static_cast<int>(static_cast<float>(l * p.parti[k]) * corre) / MASSIMI[k], 11, p.parti[k] == MASSIMI[k] ? ui_[ambra] : ui_[osso]);
        piccolo.disegna(t, x + w - 12, y + 2, std::to_string(p.parti[k]), ui_[bianco], Allinea::destra);
    }
    int y = y0 + 132;
    t.linea_orizzontale(x + 16, x + w - 17, y, ui_[fumo]), y += 9;
    for (const Pagella::Voce& v : p.voci) {
        if (y > y0 + 336) break;
        const bool conto = v.quante > 0;                    // ciò che si è fatto, contato; i premi hanno i punti
        piccolo.disegna(t, x + (conto ? 34 : 20), y, v.testo, ui_[conto ? grigio : osso]);
        piccolo.disegna(t, x + w - 20, y, conto ? std::to_string(v.quante) : "+" + migliaia(v.punti), ui_[conto ? grigio : ambra], Allinea::destra);
        y += 13;
    }
    y = y0 + 352;
    t.linea_orizzontale(x + 16, x + w - 17, y, ui_[fumo]);
    medio.disegna(t, x + 20, y + 9, migliaia(p.grezza) + "  x " + std::to_string(p.per_cento) + "%" + (p.disegnata ? ", mappa disegnata" : ""), ui_[osso], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, x + w - 20, y + 9, "+" + migliaia(static_cast<int>(static_cast<float>(p.totale) * corre)) + " esperienza", ui_[ambra], Allinea::destra, ui_[nero]);
    // la barra del livello sale da dov'era a dov'è
    const int adesso = p.prima + static_cast<int>(static_cast<float>(p.dopo - p.prima) * corre), l = Carriera::livello(adesso), qui = Carriera::serve(l), poi = Carriera::serve(l + 1);
    const float u = poi > qui ? static_cast<float>(adesso - qui) / static_cast<float>(poi - qui) : 1.0f, era = l == Carriera::livello(p.prima) && poi > qui ? static_cast<float>(p.prima - qui) / static_cast<float>(poi - qui) : 0.0f;
    medio.disegna(t, x + 20, y + 34, "Livello " + std::to_string(l), ui_[bianco], Allinea::sinistra, ui_[nero]);
    t.rettangolo_pieno(x + 136, y + 36, w - 156, 10, ui_[fumo]), t.rettangolo_pieno(x + 136, y + 36, static_cast<int>(u * static_cast<float>(w - 156)), 10, ui_[verde]), t.rettangolo_pieno(x + 136, y + 36, static_cast<int>(era * static_cast<float>(w - 156)), 10, ui_[osso]);
    const int prima = Carriera::livello(p.prima), dopo = Carriera::livello(p.dopo), g = (dopo - 1) * Carriera::GRADI / Carriera::LIVELLI;
    if (corre >= 1 && dopo > prima) {
        const bool sale = g > (prima - 1) * Carriera::GRADI / Carriera::LIVELLI;
        if (sale) insegna(t, g, x + 34, y + 68, 34);
        piccolo.disegna(t, x + (sale ? 58 : 20), y + 58, (dopo - prima == 1 ? "Un punto in più" : std::to_string(dopo - prima) + " punti in più") + std::string(" da spendere in perizie.") + (sale ? std::string(" Da oggi sei: ") + nome_grado(g) + "." : ""), ui_[verde]);
    }
    // ciò che entra nella raccolta, a sinistra in basso
    if (!m.g.reperti.empty()) {
        const int py = 372;
        piccolo.disegna(t, 48, py, p.superato && !p.disegnata ? "NELLA RACCOLTA" : p.disegnata ? "UNA MAPPA DISEGNATA NON DÀ REPERTI" : "PERSI NELLA CADUTA", ui_[p.superato && !p.disegnata ? ambra : grigio]);
        for (std::size_t k = 0; k < m.g.reperti.size() && k < 4; ++k) {
            const Reperto& q = reperto(m.g.reperti[k]);
            const int px = 48 + static_cast<int>(k) * 112;
            targa(t, px, py + 14, 106, 72);
            icona(t, std::string("r_") + q.sigla, px + 53, py + 50, 100, 60, p.superato && !p.disegnata ? -1 : ui_[fumo]);
            t.rettangolo_pieno(px, py + 14, 3, 72, colore(q.rarita));
        }
        for (std::size_t k = 0; k < p.serie.size(); ++k) piccolo.disegna(t, 170, py + static_cast<int>(k) * 12, std::string("Serie intera: ") + serie(p.serie[k]), ui_[verde]);
    }
}

}  // namespace officina
