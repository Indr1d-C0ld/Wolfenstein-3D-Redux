#include "notte.hpp"

#include "nucleo/rifugio.hpp"
#include "nucleo/incarichi.hpp"
#include "segni.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
constexpr int CIELO = 235, FASCE = 18, STELLE = CIELO + FASCE;      // stesse voci di strumenti/notte050.py
constexpr int BARRA = 24, FONDO = BARRA + 400;              // sopra l'ora, in mezzo il complesso, sotto la scheda
constexpr int NODO_W = 46, NODO_H = 30, NODI_Y = BARRA + 344;
constexpr std::array<const char*, 5> LUOGO{"castello", "bunker", "officine", "cisterne", "scalo"};
constexpr std::array<const char*, 3> MISURA{"piccolo", "medio", "grande"};
constexpr std::array<const char*, 6> INSEGNA{"insegna.guarnigione", "insegna.arsenale", "insegna.corsia", "insegna.caveau", "insegna.buio", "insegna.comando"};
constexpr std::array<const char*, 5> RITRATTO{"ritratto.castellano", "ritratto.primario", "ritratto.fonditore", "ritratto.palombaro", "ritratto.capostazione"};
constexpr int BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

std::uint32_t mischia(std::uint32_t a) { a ^= a >> 15, a *= 0x2c1b3c6du, a ^= a >> 12, a *= 0x297a2d39u, a ^= a >> 15; return a; }
std::string migliaia(int v) {
    std::string s = std::to_string(v);
    for (int k = static_cast<int>(s.size()) - 3; k > 0; k -= 3) s.insert(static_cast<std::size_t>(k), ".");
    return s;
}
int nodo_x(int riga) { return riga / Spedizione::PER_DISTRETTO * 320 + 58 + riga % Spedizione::PER_DISTRETTO * 102; }
int nodo_y(const Spedizione& s, int riga, int colonna) { return NODI_Y + colonna * 36 - 18 * (static_cast<int>(s.piani[static_cast<std::size_t>(riga)].size()) - 1); }

// Il cielo nelle ore che contano: minuto dalle 22, colore in alto e all'orizzonte, quanto si vedono le stelle, quanto è chiaro il paesaggio
struct Ora { double m; std::array<double, 3> alto, basso; double stelle; std::array<double, 3> luce; };
constexpr std::array<Ora, 7> ORE{{{0, {8, 11, 32}, {38, 44, 86}, 0.9, {1, 1, 1}}, {150, {4, 6, 22}, {22, 28, 62}, 1.0, {.92, .94, 1}}, {330, {4, 6, 24}, {26, 32, 70}, 1.0, {.92, .94, 1}},
    {410, {12, 18, 54}, {82, 66, 112}, 0.7, {.98, .96, 1.02}}, {480, {34, 58, 116}, {232, 142, 92}, 0.2, {1.16, 1.04, .98}}, {560, {92, 142, 202}, {246, 216, 176}, 0, {1.30, 1.24, 1.12}}, {720, {104, 160, 220}, {206, 226, 240}, 0, {1.40, 1.36, 1.28}}}};
Ora adesso(double m) {
    std::size_t k = 0;
    while (k + 2 < ORE.size() && m > ORE[k + 1].m) ++k;
    const Ora &a = ORE[k], &b = ORE[k + 1];
    const double q = std::clamp((m - a.m) / (b.m - a.m), 0.0, 1.0);
    Ora r = a;
    for (std::size_t i = 0; i < 3; ++i) r.alto[i] += (b.alto[i] - a.alto[i]) * q, r.basso[i] += (b.basso[i] - a.basso[i]) * q, r.luce[i] += (b.luce[i] - a.luce[i]) * q;
    r.stelle += (b.stelle - a.stelle) * q;
    return r;
}
}  // namespace

Notte::Notte(const std::string& dati)
    : piccolo_(Carattere::carica(dati + "/caratteri/fosforo_5x7.fnt")), medio_(Carattere::carica(dati + "/caratteri/stampino16.fnt")), grande_(Carattere::carica(dati + "/caratteri/stampino24.fnt")),
      base_(Palette::carica(dati + "/palette/notte.pal")), pal_(base_) {
    ris_.leggi(dati + "/serie/notte.pak"), ris_.colora(base_);
    const Vicino v(base_);
    nero_ = v(0, 0, 0), bianco_ = v(250, 248, 238), osso_ = v(196, 190, 176), grigio_ = v(120, 114, 104), fumo_ = v(56, 52, 50), inchiostro_ = v(24, 22, 24), rosso_ = v(232, 44, 30), ambra_ = v(255, 196, 60);
    verde_ = v(96, 224, 128), ciano_ = v(120, 214, 232), azzurro_ = v(92, 156, 255), roccia_ = v(20, 22, 38), ferro_ = v(48, 60, 76), lamiera_ = v(26, 34, 46);
    // nuvole: rumore a tre ottave che si richiude, a banchi larghi e bassi
    nubi_.resize(1024 * 128);
    auto r = [](int x, int y, int p) { return static_cast<float>(mischia(static_cast<std::uint32_t>((x & (p - 1)) * 7919 + y * 104729 + p)) & 1023u) / 1023.0f; };
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 1024; ++x) {
            float s = 0;
            for (int o = 0; o < 4; ++o) {
                const float fx = static_cast<float>(x) / static_cast<float>(128 >> o), fy = static_cast<float>(y) / static_cast<float>(26 >> o);
                const int ix = static_cast<int>(fx), iy = static_cast<int>(fy), p = 8 << o;
                float u = fx - static_cast<float>(ix), w = fy - static_cast<float>(iy);
                u = u * u * (3 - 2 * u), w = w * w * (3 - 2 * w);
                s += ((r(ix, iy, p) * (1 - u) + r(ix + 1, iy, p) * u) * (1 - w) + (r(ix, iy + 1, p) * (1 - u) + r(ix + 1, iy + 1, p) * u) * w) / static_cast<float>(2 << o);
            }
            nubi_[static_cast<std::size_t>(y * 1024 + x)] = static_cast<std::uint8_t>(std::clamp((s - 0.46f) * 900.0f, 0.0f, 255.0f));
        }
}

void Notte::cielo(double m) {
    const Ora o = adesso(m);
    for (int i = 0; i < CIELO; ++i) {                       // il paesaggio prende la luce dell'ora; i colori dell'interfaccia restano
        Rgb c = base_.rgb(i);
        if (i > 10) for (std::size_t k = 0; k < 3; ++k) c[k] = static_cast<std::uint8_t>(std::min(255.0, c[k] * o.luce[k]));
        pal_.imposta(i, c);
    }
    std::array<double, 3> q{};
    for (int i = 0; i < FASCE + 2; ++i) {
        const double f = i < FASCE ? static_cast<double>(i) / (FASCE - 1) : 0.25;
        for (std::size_t k = 0; k < 3; ++k) {
            q[k] = o.alto[k] + (o.basso[k] - o.alto[k]) * f * f * (1.6 - 0.6 * f);
            if (i >= FASCE) q[k] += ((i == FASCE ? 250.0 : 150.0) - q[k]) * o.stelle;
        }
        pal_.imposta(CIELO + i, {static_cast<std::uint8_t>(q[0]), static_cast<std::uint8_t>(q[1]), static_cast<std::uint8_t>(q[2])});
    }
}

void Notte::imm(Tela& t, const std::string& nome, int x, int y, int zoom, bool spenta) const {
    const Immagine& q = ris_.prendi(nome);
    for (int i = 0; i < q.w; ++i) {
        const std::uint8_t* c = q.colonna(i);
        for (int j = 0; j < q.h; ++j)
            if (c[j] != VUOTO && !(spenta && ((i + j) & 1)))
                for (int a = 0; a < zoom; ++a) for (int b = 0; b < zoom; ++b) t.pixel(x + i * zoom + a, y + j * zoom + b, c[j]);
    }
}
void Notte::targa(Tela& t, int x, int y, int w, int h, std::uint8_t orlo, std::uint8_t fondo) const {
    t.rettangolo_pieno(x + 1, y + 1, w, h, nero_);
    t.rettangolo_pieno(x, y, w, h, fondo);
    t.cornice(x, y, w, h, orlo);
    for (int a : {x + 2, x + w - 3}) for (int b : {y + 2, y + h - 3}) t.pixel(a, b, orlo);         // i ribattini
}
// Una galleria fra due piani: due pixel di luce e uno d'ombra, a tratti se non la si è percorsa
void Notte::tubo(Tela& t, int x0, int y0, int x1, int y1, std::uint8_t c, std::uint8_t buio, int tratto, int passo) const {
    const int xm = (x0 + x1) / 2, dy = y1 > y0 ? 1 : y1 < y0 ? -1 : 0;
    int n = 0;
    auto punto = [&](int x, int y) {
        const bool si = tratto >= passo || (n + 4096) % passo < tratto;
        t.pixel(x, y + 2, nero_), t.pixel(x + 2, y + 1, nero_);
        t.rettangolo_pieno(x, y, 2, 2, si ? c : buio), ++n;
    };
    int y = y0;
    for (int x = x0; x < x1; ++x) {
        punto(x, y);
        if (x == xm) for (; y != y1; y += dy) punto(x, y);
    }
}
int Notte::a_capo(Tela& t, const Carattere& f, const std::string& testo, int x, int y, int w, std::uint8_t c, int interlinea) const {
    std::istringstream s(testo);
    std::string riga;
    for (std::string p; s >> p;) {
        const std::string q = riga.empty() ? p : riga + ' ' + p;
        if (f.misura(q) > w) f.disegna(t, x, y, riga, c, Allinea::sinistra, nero_), y += interlinea, riga = p;
        else riga = q;
    }
    if (!riga.empty()) f.disegna(t, x, y, riga, c, Allinea::sinistra, nero_), y += interlinea;
    return y;
}

void Notte::panorama(Tela& t, const Spedizione& s, double ora) {
    if (mostrati_ < 0) mostrati_ = s.minuti;
    const double dt = std::clamp(ora - prima_, 0.0, 0.1);
    prima_ = ora;
    mostrati_ += (s.minuti - mostrati_) * std::min(1.0, dt * 2.2);                                // le lancette rincorrono l'ora vera
    if (std::abs(s.minuti - mostrati_) < 0.4) mostrati_ = s.minuti;
    cielo(mostrati_);
    const int alto = 176, scorre = static_cast<int>(ora * 3.0);
    for (int y = 0; y < alto; ++y) {
        std::uint8_t* r = t.riga(BARRA + y);
        const int f = y * (FASCE - 1) * 16 / alto;
        for (int x = 0; x < W; ++x) {
            const int nube = nubi_[static_cast<std::size_t>(std::min(127, y * 3 / 4) * 1024 + ((x + scorre) & 1023))];
            const int q = f + (nube > 40 ? std::min(nube, 200) * (alto - y / 2) / 520 : 0) + BAYER[y & 3][x & 3];
            r[x] = static_cast<std::uint8_t>(CIELO + std::min(FASCE - 1, q / 16));
        }
    }
    for (std::uint32_t k = 0; k < 170; ++k) {               // le stelle: qualcuna palpita, nessuna davanti alle nuvole
        const std::uint32_t h = mischia(k * 2654435761u);
        const int x = static_cast<int>(h % 960u), y = static_cast<int>((h >> 10) % 150u);
        if (nubi_[static_cast<std::size_t>(std::min(127, y * 3 / 4) * 1024 + ((x + scorre) & 1023))] > 40) continue;
        const bool viva = h >> 28 > 11, lampo = viva && std::sin(ora * 2.0 + k) > 0.2;
        t.pixel(x, BARRA + y, static_cast<std::uint8_t>(STELLE + (viva ? 0 : 1)));
        if (lampo && h >> 28 == 15) for (int d : {-1, 1}) t.pixel(x + d, BARRA + y, STELLE + 1), t.pixel(x, BARRA + y + d, STELLE + 1);
    }
    const double giro = mostrati_ / 520.0;                  // la luna sorge a sinistra e tramonta prima di giorno
    if (giro < 1.05) {
        const int lx = 70 + static_cast<int>(giro * 830), ly = BARRA + 104 - static_cast<int>(92 * std::sin(3.14159 * std::clamp(0.12 + giro * 0.9, 0.0, 1.0)));
        imm(t, "notte.luna", lx - 23, ly);
        for (int y = 0; y < 46; ++y)                        // le nuvole le passano davanti
            for (int x = 0; x < 46; ++x) {
                const int px = lx - 23 + x, py = ly - BARRA + y;
                if (py >= 0 && py < alto && nubi_[static_cast<std::size_t>(std::min(127, py * 3 / 4) * 1024 + ((px + scorre) & 1023))] > 60 + BAYER[y & 3][x & 3] * 8 && px >= 0 && px < W) t.pixel(px, ly + y, static_cast<std::uint8_t>(CIELO + std::min(FASCE - 1, (py * (FASCE - 1) / alto) + 5)));
            }
    }
    for (int d = 0; d < 3; ++d) {
        const Quartiere q = s.distretto(d * Spedizione::PER_DISTRETTO);
        const int x0 = d * 320;
        if (q == Quartiere::officine)                       // il fumo esce prima di disegnare le ciminiere: resta dietro
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < 9; ++k) {
                    const double e = std::fmod(ora * 0.16 + k / 9.0 + c * 0.05, 1.0);
                    const int cx = x0 + (c ? 212 : 184) + static_cast<int>(70 * e * e + 5 * std::sin(k * 2.0 + e * 5)), cy = BARRA + (c ? 50 : 26) - static_cast<int>(46 * e), r = 4 + static_cast<int>(13 * e);
                    for (int y = -r; y <= r; ++y)
                        for (int x = -r; x <= r; ++x) {
                            const double g = 1.0 - (x * x + y * y) / static_cast<double>(r * r);
                            if (g > 0 && cy + y >= BARRA && g * (1.25 - e) * 18 > BAYER[(cy + y) & 3][(cx + x) & 3] + 1) t.pixel(cx + x, cy + y, x + y < -r / 3 ? grigio_ : fumo_);
                        }
                }
        imm(t, std::string("notte.") + LUOGO[static_cast<std::size_t>(q)], x0, BARRA);
        if (q == Quartiere::bunker && std::fmod(ora, 1.6) < 0.5) for (int a = -2; a <= 2; ++a) t.pixel(x0 + 130 + a, BARRA + 7, rosso_), t.pixel(x0 + 130, BARRA + 7 + a, rosso_);
        const std::string n = q == Quartiere::castello ? "IL CASTELLO" : q == Quartiere::bunker ? "IL BUNKER" : q == Quartiere::cisterne ? "LE CISTERNE" : q == Quartiere::scalo ? "LO SCALO" : "LE OFFICINE";
        piccolo_.disegna(t, x0 + 12, BARRA + 200, n, osso_, Allinea::sinistra, nero_);
    }
    for (std::uint32_t k = 0; k < 90; ++k) {                // nevica piano, e solo fuori
        const std::uint32_t h = mischia(k * 40503u + 7u);
        const double v = 14.0 + (h & 15u), y = std::fmod((h >> 8 & 255u) + ora * v, 186.0), x = std::fmod((h >> 16) % 960u + 960.0 - ora * 5.0 + 7.0 * std::sin(ora * 0.8 + k), 960.0);
        if (std::fmod(ora * 5.0, 960.0) < 1e9 && x >= 0) t.pixel(static_cast<int>(x), BARRA + static_cast<int>(y), (h & 15u) > 9 ? bianco_ : osso_);
    }
}

void Notte::orologio(Tela& t, const Spedizione& s, const std::string& titolo) const {
    t.rettangolo_pieno(0, 0, W, BARRA, inchiostro_), t.linea_orizzontale(0, W - 1, BARRA - 1, fumo_);
    medio_.disegna(t, 14, 5, titolo, bianco_, Allinea::sinistra, nero_);
    const int m = static_cast<int>(mostrati_), o = (22 * 60 + m) % 1440;
    char r[64];
    std::snprintf(r, sizeof r, "%02d:%02d", o / 60, o % 60);
    medio_.disegna(t, W - 14, 5, r, m >= Spedizione::ALBA ? rosso_ : ambra_, Allinea::destra, nero_);
    // la notte come una barra: ogni tacca un'ora, il rosso è già giorno
    const int x0 = 600, w = 280, piena = std::min(w, w * m / Spedizione::ALBA);
    t.rettangolo_pieno(x0, 8, w, 8, fumo_), t.rettangolo_pieno(x0, 8, piena, 8, m >= Spedizione::ALBA ? rosso_ : m > 360 ? ambra_ : azzurro_);
    for (int k = 0; k <= 8; ++k) t.linea_verticale(x0 + w * k / 8, 6, 17, k == 8 ? ambra_ : grigio_);
    piccolo_.disegna(t, x0 - 8, 9, m >= Spedizione::ALBA ? "È GIORNO: PRESIDIO PIÙ FORTE" : "L'ALBA ALLE SEI", m >= Spedizione::ALBA ? rosso_ : osso_, Allinea::destra);
    (void)s;
}

void Notte::mappa(Tela& t, const Spedizione& s, int colonna, double ora, const std::string& avviso) {
    panorama(t, s, ora);
    orologio(t, s, s.giorno ? "LA NOTTE DEL GIORNO, RIGORE " + std::to_string(s.rigore) : s.rigore ? "UNA NOTTE NEL COMPLESSO, RIGORE " + std::to_string(s.rigore) : "UNA NOTTE NEL COMPLESSO");
    const int riga = std::min(s.riga, Spedizione::RIGHE - 1);
    auto fatta = [&](int r, int c) { return r < s.riga && s.strada[static_cast<std::size_t>(r)] == c; };
    // prima le gallerie, poi le targhe
    for (int giro = 0; giro < 2; ++giro)
        for (int r = 0; r + 1 < Spedizione::RIGHE; ++r)
            for (const Piano& p : s.piani[static_cast<std::size_t>(r)])
                for (int c : p.seguenti) {
                    const bool percorsa = fatta(r, p.colonna) && fatta(r + 1, c), scelta = fatta(r, p.colonna) && r + 1 == s.riga && c == colonna, aperta = (fatta(r, p.colonna) && r + 1 == s.riga) || (r >= s.riga);
                    if ((percorsa || scelta) != (giro == 1)) continue;
                    tubo(t, nodo_x(r) + NODO_W / 2, nodo_y(s, r, p.colonna), nodo_x(r + 1) - NODO_W / 2, nodo_y(s, r + 1, c), percorsa ? verde_ : scelta ? ambra_ : aperta ? grigio_ : fumo_, percorsa ? verde_ : ferro_, scelta ? 5 : 3, scelta ? 8 : 6);
                }
    for (int r = 0; r < Spedizione::RIGHE; ++r)
        for (const Piano& p : s.piani[static_cast<std::size_t>(r)]) {
            const bool sua = fatta(r, p.colonna), apre = r == s.riga && s.aperto(p.colonna), qui = apre && p.colonna == colonna, persa = (r < s.riga && !sua) || (r == s.riga && !apre);
            const int x = nodo_x(r) - NODO_W / 2, y = nodo_y(s, r, p.colonna) - NODO_H / 2, salto = qui ? 1 : 0;
            targa(t, x, y - salto, NODO_W, NODO_H, qui ? (std::fmod(ora, 0.8) < 0.5 ? bianco_ : ambra_) : sua ? verde_ : apre ? ambra_ : p.capo() && !persa ? rosso_ : persa ? fumo_ : grigio_, persa ? roccia_ : apre || sua ? ferro_ : lamiera_);
            t.imposta_ritaglio({x + 2, y + 1 - salto, NODO_W - 4, NODO_H - 2});
            imm(t, INSEGNA[static_cast<std::size_t>(p.carattere)], x + (NODO_W - 40) / 2 - (p.capo() ? 0 : 3), y - 5 - salto, 1, persa);
            t.togli_ritaglio();
            if (!p.capo()) for (int k = 0; k < p.grandezza; ++k) t.rettangolo_pieno(x + NODO_W - 7, y + NODO_H - 8 - k * 6 - salto, 3, 4, persa ? fumo_ : osso_);      // quanto è grande
            if (p.incarico != Incarico::nessuno) {          // l'incarico, appuntato sull'angolo: verde se è stato fatto
                const bool fatto = sua && s.compiuti[static_cast<std::size_t>(r)] != Incarico::nessuno;
                const std::uint8_t c = fatto ? verde_ : apre ? ambra_ : persa || sua ? grigio_ : osso_;
                t.rettangolo_pieno(x - 4, y - 4 - salto, 11, 11, inchiostro_), t.cornice(x - 4, y - 4 - salto, 11, 11, c), segno(t, p.incarico, x - 2, y - 2 - salto, 1, c);
            }
            if (sua) for (int k = 0; k < 7; ++k) t.rettangolo_pieno(x + NODO_W - 12 + k, y + 4 + (k < 3 ? k : 5 - k + 1) + 2, 2, 2, verde_);
        }
    if (s.stato != Spedizione::Stato::mappa) return;
    // --- la scheda del piano scelto
    t.rettangolo_pieno(0, FONDO, W, H - FONDO, inchiostro_), t.linea_orizzontale(0, W - 1, FONDO, grigio_), t.linea_orizzontale(0, W - 1, FONDO + 1, nero_);
    const Piano& p = s.piano(riga, std::clamp(colonna, 0, static_cast<int>(s.piani[static_cast<std::size_t>(riga)].size()) - 1));
    const Comandante& capo = comandante(p.quartiere);
    targa(t, 12, FONDO + 8, 108, 100, p.capo() ? rosso_ : grigio_, lamiera_);
    t.imposta_ritaglio({14, FONDO + 10, 104, 96});
    if (p.capo()) imm(t, RITRATTO[static_cast<std::size_t>(p.quartiere)], 14, FONDO + 12);
    else imm(t, INSEGNA[static_cast<std::size_t>(p.carattere)], 26, FONDO + 18, 2);
    t.togli_ritaglio();
    const int x = 134;
    const std::string dove = p.quartiere == Quartiere::castello ? "nel castello" : p.quartiere == Quartiere::bunker ? "nel bunker" : p.quartiere == Quartiere::cisterne ? "nelle cisterne" : p.quartiere == Quartiere::scalo ? "nello scalo" : "nelle officine";
    int fine = grande_.disegna(t, x, FONDO + 8, p.capo() ? capo.nome : titolo(p.carattere), bianco_, Allinea::sinistra, nero_);
    fine = medio_.disegna(t, fine + 12, FONDO + 13, p.capo() ? capo.titolo : dove, p.capo() ? ambra_ : osso_, Allinea::sinistra, nero_);
    // quanto dura sta accanto al titolo se ci sta; le righe sotto si stringono solo quando sono tante
    char r[160];
    std::snprintf(r, sizeof r, "Piano %d di %d, %s, %d minuti: ne esci alle %s", riga + 1, Spedizione::RIGHE, MISURA[static_cast<std::size_t>(std::clamp(p.grandezza, 1, 3) - 1)], p.durata(), s.ora(p.durata()).c_str());
    struct Riga { const char* capo; std::string testo; std::uint8_t c; };
    std::vector<Riga> righe;
    if (const int l = piccolo_.misura(r); fine + 24 + l < 686) piccolo_.disegna(t, 684, FONDO + 18, r, ambra_, Allinea::destra);
    else righe.push_back({"", r, ambra_});
    righe.push_back({"PRESIDIO", p.capo() ? capo.avviso : rischio(p.carattere), osso_});
    righe.push_back({"CI TROVI", guadagno(p.carattere), osso_});
    if (p.incarico != Incarico::nessuno) righe.push_back({"INCARICO", mansione(p.incarico).titolo, ambra_}), righe.push_back({"E POI", std::string(mansione(p.incarico).dono) + ": " + mansione(p.incarico).dopo, osso_});
    if (const Incarico d = s.dono(); d != Incarico::nessuno) righe.push_back({"DA SOTTO", std::string(mansione(d).dono) + ": " + mansione(d).dopo, verde_});
    if (!avviso.empty()) righe.push_back({"", avviso.substr(avviso.rfind('\n') + 1), verde_});      // qui c'è posto per l'ultima cosa detta
    else if (p.capo() && s.ferite > 0) righe.push_back({"", "L'hai già ferito: gli manca " + std::to_string(s.ferite) + "% della vita.", verde_});
    else if (!s.nemesi.nome.empty()) righe.push_back({"", s.nemesi.intero() + " ti ha visto in faccia e ti cerca.", rosso_});
    if (s.contratto >= 0) {
        const Avanzo a = avanzo(s.contratto, s);
        righe.push_back({"CONTRATTO", std::string(contratto(s.contratto).nome) + ": " + (a.perduto ? "mancato" : contratto(s.contratto).limite ? contratto(s.contratto).quanto ? std::to_string(a.fatto) + " su " + std::to_string(a.quanto) + " al massimo" : "ancora in piedi" : std::to_string(a.fatto) + " su " + std::to_string(a.quanto)), a.perduto ? rosso_ : verde_});
    }
    if (const std::string v = dicono(s.fama); !v.empty()) righe.push_back({"SI DICE", v, ambra_});
    const int grado = s.grado(p), passo = std::clamp(70 / static_cast<int>(righe.size()), 9, 13);
    for (int k = 0; const Riga& q : righe) {
        const int y = FONDO + 36 + k++ * passo;
        piccolo_.disegna(t, x, y, q.capo, grigio_);
        const bool forza = std::string_view(q.capo) == "PRESIDIO";
        if (forza) for (int g = 0; g < 7; ++g) t.rettangolo_pieno(x + 58 + g * 9, y, 7, 7, g <= grado ? (grado > 4 ? rosso_ : grado > 2 ? ambra_ : verde_) : fumo_);
        const int dx = forza ? 130 : *q.capo ? (std::string_view(q.capo) == "CONTRATTO" ? 66 : 58) : 0;
        if (std::string_view(q.capo) == "INCARICO") segno(t, p.incarico, x + 58, y, 1, ambra_), piccolo_.disegna(t, x + 70, y, q.testo, q.c);
        else piccolo_.disegna(t, x + dx, y, q.testo, q.c);
    }
    piccolo_.disegna(t, x, FONDO + 106, "FRECCE scegli   INVIO entra   E bottega   F fascicolo   R riposa   C riepilogo   ESC titolo", grigio_);
    // --- chi sei adesso
    const Corredo& c = s.corredo;
    const int q = 700;
    t.linea_verticale(q - 14, FONDO + 8, H - 9, fumo_);
    piccolo_.disegna(t, q, FONDO + 12, "SALUTE", grigio_);
    t.rettangolo_pieno(q + 50, FONDO + 11, 102, 9, fumo_), t.rettangolo_pieno(q + 51, FONDO + 12, c.salute, 7, c.salute < 35 ? rosso_ : c.salute < 70 ? ambra_ : verde_);
    piccolo_.disegna(t, q + 160, FONDO + 12, std::to_string(c.salute), osso_);
    std::snprintf(r, sizeof r, "Corti %d   Lunghi %d   Granate %d", c.scorta[0], c.scorta[1], c.granate);
    piccolo_.disegna(t, q, FONDO + 28, r, osso_);
    int y = FONDO + 42;
    for (const Arma& a : c.armi)
        if (a.c_e()) {
            const Calibro che = scheda(a).calibro;
            if (speciale(che)) piccolo_.disegna(t, q + piccolo_.misura(nome(a)) + 12, y, std::string(nome(che)) + " " + std::to_string(c.riserva(che)), grigio_);      // la scorta che serve solo a lei
            piccolo_.disegna(t, q, y, nome(a), a.rarita == Rarita::unico ? rosso_ : static_cast<int>(a.rarita) == 3 ? ambra_ : static_cast<int>(a.rarita) == 2 ? azzurro_ : static_cast<int>(a.rarita) == 1 ? verde_ : osso_), y += 12;
        }
    imm(t, "insegna.bottega", W - 60, FONDO + 60);
    grande_.disegna(t, W - 64, FONDO + 78, migliaia(c.monete), ambra_, Allinea::destra, nero_);
    std::snprintf(r, sizeof r, "Nemici %d   Cadute %d", s.abbattuti, s.cadute);
    piccolo_.disegna(t, q, FONDO + 100, r, grigio_);
}

void Notte::copertina(Tela& t, const Spedizione& s, double ora, const std::vector<std::pair<std::string, std::string>>& voci, int voce, const std::vector<std::string>& aiuto, const std::string& avviso) {
    panorama(t, s, ora);
    t.rettangolo_pieno(0, 0, W, BARRA, inchiostro_), t.linea_orizzontale(0, W - 1, BARRA - 1, fumo_);
    const int libero = W - 14 - 24 - medio_.disegna(t, 14, 5, "UNA NOTTE NEL COMPLESSO", ambra_, Allinea::sinistra, nero_);
    const bool accanto = avviso.find('\n') == std::string::npos && piccolo_.misura(avviso) <= libero;
    piccolo_.disegna(t, W - 14, 9, avviso.empty() || !accanto ? "960 x 540, 256 COLORI" : avviso, avviso.empty() || !accanto ? grigio_ : ambra_, Allinea::destra);
    if (!accanto) {                                         // tante cose da dire, o una lunga: sotto la barra, una per riga
        std::istringstream s_(avviso);
        int y = BARRA;
        for (std::string riga; std::getline(s_, riga) && y < BARRA + 120;) t.rettangolo_pieno(0, y, W, 15 + piccolo_.misura(riga) / (W - 40) * 11, inchiostro_), y = a_capo(t, piccolo_, riga, 14, y + 4, W - 28, ambra_, 11);
        t.rettangolo_pieno(0, y, W, 3, inchiostro_), t.linea_orizzontale(0, W - 1, y + 3, fumo_);
    }
    t.rettangolo_pieno(0, FONDO, W, H - FONDO, inchiostro_), t.linea_orizzontale(0, W - 1, FONDO, grigio_), t.linea_orizzontale(0, W - 1, FONDO + 1, nero_);
    // il nome, a lettere grandi ritagliate dallo stampino: pixel interi, ombra e filo di luce
    const std::string nome = "OFFICINA";
    Tela q(grande_.misura(nome) + 4, 30);
    q.riempi(0), grande_.disegna(q, 1, 1, nome, 1);
    const int x0 = 26, y0 = FONDO + 16;
    for (int giro = 0; giro < 2; ++giro)
        for (int y = 0; y < q.altezza(); ++y)
            for (int x = 0; x < q.larghezza(); ++x)
                if (q.at(x, y)) {
                    if (!giro) t.rettangolo_pieno(x0 + x * 3 + 3, y0 + y * 3 + 3, 3, 3, nero_);
                    else {
                        t.rettangolo_pieno(x0 + x * 3, y0 + y * 3, 3, 3, y < 8 ? bianco_ : y < 16 ? osso_ : grigio_);
                        if (y == 0 || !q.at(x, y - 1)) t.linea_orizzontale(x0 + x * 3, x0 + x * 3 + 2, y0 + y * 3, bianco_);
                        if (y + 1 >= q.altezza() || !q.at(x, y + 1)) t.linea_orizzontale(x0 + x * 3, x0 + x * 3 + 2, y0 + y * 3 + 2, fumo_);
                    }
                }
    // con tante voci, due colonne: prima ciò che si gioca, poi il resto
    const int n = static_cast<int>(voci.size()), righe = n > 5 ? (n + 1) / 2 : n, passo = 24, cima = BARRA + 292 + (116 - passo * righe) / 2;
    for (int k = 0; k < n; ++k) {
        const auto& [che, quanto] = voci[static_cast<std::size_t>(k)];
        const bool qui = k == voce;
        const int l = 380, x = n > 5 ? W / 2 + (k < righe ? -l - 6 : 6) : W / 2 - l / 2, y = cima + k % righe * passo;
        if (qui) t.rettangolo_pieno(x, y - 3, l, passo - 2, lamiera_), t.rettangolo_pieno(x, y - 3, 3, passo - 2, ambra_), t.rettangolo_pieno(x + l - 3, y - 3, 3, passo - 2, ambra_);
        medio_.disegna(t, x + 16, y, che, qui ? bianco_ : osso_, Allinea::sinistra, nero_);
        if (!quanto.empty()) piccolo_.disegna(t, x + l - 14, y + 5, quanto, qui ? ambra_ : grigio_, Allinea::destra, nero_);
    }
    for (std::size_t k = 0; k < aiuto.size(); ++k) piccolo_.disegna(t, W - 20, FONDO + 22 + static_cast<int>(k) * 20, aiuto[k], k + 1 == aiuto.size() ? grigio_ : osso_, Allinea::destra);
}

void Notte::finale(Tela& t, const Spedizione& s, double ora, int voce, const std::vector<std::string>& voci) {
    mappa(t, s, -1, ora);
    const Finale f = officina::finale(s);
    orologio(t, s, "LA NOTTE È FINITA");
    t.rettangolo_pieno(0, FONDO, W, H - FONDO, inchiostro_), t.linea_orizzontale(0, W - 1, FONDO, ambra_), t.linea_orizzontale(0, W - 1, FONDO + 1, nero_);
    grande_.disegna(t, 24, FONDO + 10, f.titolo, s.alba() ? ambra_ : bianco_, Allinea::sinistra, nero_);
    int y = a_capo(t, piccolo_, f.testo, 24, FONDO + 40, 390, osso_, 11) + 3;
    for (std::size_t k = 0; k < voci.size(); ++k, y += 11) {
        const bool qui = static_cast<int>(k) == voce;
        if (qui) t.rettangolo_pieno(14, y - 1, 3, 9, ambra_);
        piccolo_.disegna(t, 24, y, voci[k], qui ? bianco_ : grigio_);
    }
    t.linea_verticale(434, FONDO + 8, H - 9, fumo_);
    auto cento = [](int a, int b) { return b ? 100 * a / b : 100; };
    char r[12][64];
    int possibili = 0;
    for (int k = 0; k < Spedizione::RIGHE; ++k) possibili += !s.piani[static_cast<std::size_t>(k)][0].capo();
    std::snprintf(r[0], 64, "%d:%02d:%02d", s.tempo / 3600, s.tempo / 60 % 60, s.tempo % 60), std::snprintf(r[1], 64, "%s", s.ora().c_str());
    std::snprintf(r[2], 64, "%d su %d", s.abbattuti, s.nemici), std::snprintf(r[3], 64, "%d", s.silenziose);
    std::snprintf(r[4], 64, "%d%%", cento(s.segreti, s.segreti_totali)), std::snprintf(r[5], 64, "%d%%", cento(s.tesori, s.tesori_totali));
    std::snprintf(r[6], 64, "%d su %d", s.incarichi(), possibili), std::snprintf(r[7], 64, "%s", migliaia(s.corredo.monete).c_str());
    std::snprintf(r[8], 64, "%d", s.cadute), std::snprintf(r[9], 64, "%d", s.soste), std::snprintf(r[10], 64, "%d", s.rigore), std::snprintf(r[11], 64, "%s", migliaia(s.punti).c_str());
    constexpr std::array<const char*, 12> CHE{"TEMPO GIOCATO", "USCITA ALLE", "NEMICI ABBATTUTI", "IN SILENZIO", "SEGRETI", "TESORI", "INCARICHI", "MONETA", "PIANI PERSI", "SOSTE", "RIGORE", "PUNTI"};
    for (std::size_t k = 0; k < CHE.size(); ++k) {
        const int x = 454 + static_cast<int>(k % 4) * 124, z = FONDO + 9 + static_cast<int>(k / 4) * 35;
        const bool pieno = (k == 8 && s.cadute == 0) || (k == 6 && s.incarichi() == possibili);
        piccolo_.disegna(t, x, z, CHE[k], grigio_);
        medio_.disegna(t, x, z + 11, r[k], pieno ? verde_ : bianco_, Allinea::sinistra, nero_);
    }
}

}  // namespace officina
