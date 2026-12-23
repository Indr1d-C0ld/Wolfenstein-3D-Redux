#include "scena.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#include "nucleo/penombra.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265f;
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
// altezza vera delle figure: quante celle vale un punto dell'immagine
constexpr float FIGURA = 0.0043f;
// le SS del 1992 sono le più alte, il mutante il più basso
constexpr float STATURA[] = {1.0f, 1.10f, 1.05f, 0.98f, 1.0f};
}  // namespace

int vista_di(float ang, const Punto& p, const Punto& occhio, int viste) {
    const int v = static_cast<int>(std::lround((ang - std::atan2(occhio.y - p.y, occhio.x - p.x)) / (2.0f * PI / static_cast<float>(viste))));
    return ((v % viste) + viste) % viste;
}

Aspetto_nemico figura_nemico(const Guardia& a, std::size_t quale, bool classica, int vista16) {
    const bool davanti = classica && vista16 == 0;
    auto tempo = [](int k) { return std::to_string(k); };
    if (a.tipo == Tipo::cane) {
        if (a.fase == Fase::morto) return {a.tempo < 9 ? "oggetto.cane_cade0" : a.tempo < 18 ? "oggetto.cane_cade1" : "oggetto.cane_cade2"};
        if (a.fase == Fase::spara) return {a.tempo < 7 ? "oggetto.cane_fuoco0" : a.tempo < 15 ? "oggetto.cane_fuoco1" : "oggetto.cane_mira"};
        if (a.fase == Fase::mira) return {"oggetto.cane_mira"};
        if (a.fase == Fase::dolore) return {"oggetto.cane_dolore"};
        if (classica) return {a.cammina ? "cane.passo" + tempo(static_cast<int>(a.passo / 0.24f) % 4) : "cane.fermo", true};
        return {a.cammina ? "oggetto.cane_passo" + tempo(static_cast<int>(a.passo / 0.30f) % 6) : "oggetto.cane_fermo"};
    }
    const std::string chi = nome(a.tipo), nostra = "n." + chi + ".", sua = chi + ".";
    const bool mostro = a.tipo == Tipo::mutante, lunga = a.tipo == Tipo::ss;
    const bool una_mano = !mostro && a.braccio == 1 && (!lunga || a.arma.modello == Modello::pistola);        // le SS perdono il mitra e tirano con la pistola di riserva
    switch (a.fase) {
        case Fase::morto: return {nostra + (a.bocconi ? "cadeb" : "cade") + tempo(std::min(3, a.tempo / 8))};
        case Fase::lancia: return {nostra + (mostro ? "mira" : a.tempo < 36 ? "lancia0" : "lancia1")};
        case Fase::mira: case Fase::spara:
            if (a.fase == Fase::spara && a.da_sparo < 6) {
                if (una_mano) return {nostra + (a.da_sparo < 4 ? "fuocob" : "mirab")};
                return {(davanti ? sua : nostra) + "fuoco" + tempo(a.da_sparo / 3), davanti};
            }
            if (una_mano) return {nostra + "mirab"};
            if (a.fase == Fase::mira && a.tempo < 9 && a.da_sparo > 600) { if (davanti) return {sua + "estrae", true}; if (!mostro) return {nostra + "estrae"}; }
            return {(davanti ? sua : nostra) + "mira", davanti};
        case Fase::dolore:
            if (a.braccio == 2 && !mostro) return {nostra + "disarmato"};
            return {(davanti ? sua : nostra) + "dolore" + tempo(static_cast<int>(quale % 2)), davanti};
        case Fase::ricarica:
            if (mostro) return {nostra + "fermo"};
            return {nostra + (a.braccio == 2 ? "disarmato" : "ricarica" + tempo(a.tempo / 24 % 2))};
        default: break;
    }
    if (a.cammina) {
        if (a.gamba) return {nostra + "zoppo" + tempo(static_cast<int>(a.passo / 0.13f) % 4)};
        const int sei = static_cast<int>(a.passo / (a.allertata ? 0.16f : 0.12f)) % 6;
        if (lunga && a.braccio == 2) return {nostra + "nudo" + tempo(sei)};
        if (classica) return {sua + "passo" + tempo(static_cast<int>(a.passo / 0.24f) % 4), true};
        return {nostra + (a.allertata && !mostro && a.braccio < 2 ? "corsa" : "passo") + tempo(sei)};
    }
    if (mostro || !a.allertata) return {(classica ? sua : nostra) + "fermo", classica};
    return {nostra + (a.braccio == 2 ? "disarmato" : "pronto")};
}

Scena::Scena(const std::string& dati, const Mappa& m, int fili)
    : piccolo(*(new Carattere(Carattere::carica(dati + "/caratteri/fosforo_5x7.fnt")))), medio(*(new Carattere(Carattere::carica(dati + "/caratteri/stampino16.fnt")))),
      grande(*(new Carattere(Carattere::carica(dati + "/caratteri/stampino24.fnt")))), dati_(dati), squadra_(fili), resa_(m, squadra_) {
    // con i file di Wolfenstein 3D in casa la guardia è quella classica ridisegnata; senza, quella della serie distribuibile
    const std::string nostra = dati + "/palette/" + m.palette + ".pal", vecchia = dati + "/locale/wl6.pal";
    if (std::filesystem::exists(dati + "/locale/guardia.pak") && std::filesystem::exists(dati + "/locale/cast.pak")) {
        aspetti_.push_back({"Serie classica · palette del quartiere", "classica", nostra});
        if (std::filesystem::exists(vecchia)) aspetti_.push_back({"Serie classica · palette 1992", "classica", vecchia});
    }
    aspetti_.push_back({"Serie libera · palette del quartiere", "libera", nostra});
    aspetto(0);
}

void Scena::aspetto(int i) {
    i = std::clamp(i, 0, static_cast<int>(aspetti_.size()) - 1);
    if (i == attuale_) return;
    attuale_ = i;
    const Aspetto& a = aspetti_[static_cast<std::size_t>(i)];
    pal_ = Palette::carica(a.palette);
    pal_.imposta(VUOTO, {255, 0, 255});
    tab_.prepara(pal_);
    ris_ = Risorse();
    ris_.leggi(dati_ + "/serie/originale.pak");
    ris_.leggi(dati_ + "/serie/oggetti.pak");
    ris_.leggi(dati_ + "/serie/soldati.pak");
    if (a.serie == "classica") ris_.leggi(dati_ + "/locale/guardia.pak"), ris_.leggi(dati_ + "/locale/cast.pak");
    if (a.serie == "classica" && std::filesystem::exists(dati_ + "/locale/pareti.pak")) ris_.leggi(dati_ + "/locale/pareti.pak");
    constexpr const char* muri[][2] = {{"pietra", "cemento"}, {"pietra_alta", "cemento"}, {"muschio", "cemento"}, {"marmo", "cemento"}, {"marmo_crepa", "cemento"}, {"marmo_scarico", "cemento"}, {"carta", "cemento"}, {"blu", "cemento"}, {"blu_alta", "cemento"}, {"cella_blu", "saracinesca"}, {"cella_ossa", "saracinesca"}, {"legno", "cassa"}, {"acciaio", "lamiera"}, {"divieto", "lamiera"}, {"porta_acciaio", "rivetti"}, {"mattone_rosso", "mattone"}, {"mattone_misto", "mattone"}, {"roccia", "cemento"}, {"tessera", "mattone"}, {"intonaco", "cemento"}, {"grigio", "pavimento"}, {"binario", "lamiera"}};
    for (const auto& k : muri) ris_.ripiego(k[0], k[1]);
    ris_.colora(pal_);
    resa_.prepara(ris_, tab_);
    const int c[COLORI][3] = {{0, 0, 0}, {250, 248, 238}, {196, 190, 176}, {120, 114, 104}, {56, 52, 50}, {24, 22, 24}, {232, 44, 30}, {255, 196, 60}, {96, 224, 128}, {120, 214, 232}, {92, 156, 255}};
    for (std::size_t k = 0; k < COLORI; ++k) ui_[k] = tab_.vicino(c[k][0], c[k][1], c[k][2]);
    const int g[8][3] = {{255, 226, 140}, {168, 156, 140}, {140, 14, 12}, {226, 178, 84}, {255, 140, 40}, {150, 172, 204}, {70, 64, 66}, {255, 246, 206}};
    for (std::size_t k = 0; k < 8; ++k) grani_[k] = tab_.vicino(g[k][0], g[k][1], g[k][2]);
}

void Scena::nuova() { resa_.pulisci_segni(), scoppi_.clear(), prima_.clear(), ora_.clear(), messaggio_.clear(), viste_.clear(), chiavi_ = tesori_ = 0, rivelata_ = false; }

float Scena::esposizione(const Mondo& m, const Punto& p) const {
    const Lume l = resa_.luci().volume({p.x, p.y, p.z + 0.4f}, m.corrente);
    return officina::esposizione(static_cast<float>(l.livello));
}

void Scena::tic(Mondo& m) {
    ++da_messaggio_;
    prima_.swap(ora_), ora_.clear();
    ora_.push_back(m.g.occhio());
    for (const Guardia& a : m.guardie) ora_.push_back(a.p);
    for (const Segno& s : m.segni) resa_.segna(s);
    for (const Evento& e : m.eventi) {
        if (e.suono == Suono::scoppio) scoppi_.push_back({e.p, 0});
        if (e.suono == Suono::leva) messaggio(m.mappa().sale.empty() ? "Saracinesca in apertura. Raggiungi il montacarichi." : "La saracinesca si alza.");
        if (e.suono == Suono::quadro) messaggio(m.corrente ? "Corrente ripristinata." : std::any_of(m.porte.begin(), m.porte.end(), [&](const Porta& p) { return m.mappa().at(p.x, p.y).serra == Serra::magnete; }) ? "Corrente staccata: le porte magnetiche sono libere." : "Corrente staccata: le guardie vedono meno lontano.");
        if (e.suono == Suono::segreto) messaggio("Un passaggio segreto.");
        if (e.suono == Suono::chiusa) messaggio(m.serratura() == Serra::oro ? "Chiusa. Serve la chiave d'oro." : m.serratura() == Serra::argento ? "Chiusa. Serve la chiave d'argento." : "Serratura magnetica: va staccata la corrente al quadro.");
        if (e.suono == Suono::chiave && m.g.chiavi != chiavi_) messaggio((m.g.chiavi & ~chiavi_) == 1 ? "Chiave d'oro." : "Chiave d'argento."), chiavi_ = m.g.chiavi;
        if (e.suono == Suono::tesoro && m.g.tesori != tesori_) messaggio("Tesoro " + std::to_string(m.g.tesori) + " di " + std::to_string(m.tesori)), tesori_ = m.g.tesori;
    }
    if (!m.notizia.empty()) messaggio(m.notizia), m.notizia.clear();
    if (m.pianta_trovata && !rivelata_) rivelata_ = true, rivela(m);
    for (Scoppio& s : scoppi_) ++s.da;
    std::erase_if(scoppi_, [](const Scoppio& s) { return s.da > 47; });
    m.esposizione(esposizione(m));
    for (Guardia& a : m.guardie) if (!a.viva() && (a.tempo < 3 || m.tempo % 20 == 0)) a.luce = esposizione(m, a.p);       // un caduto al buio lo trovano solo da vicino
    if (m.tempo % 6 == 0) scopri(m);
}

// La mappa di un ufficiale: tutto ciò che si raggiunge senza passare da una parete segreta, muri compresi
void Scena::rivela(const Mondo& m) {
    const Mappa& a = m.mappa();
    viste_.resize(static_cast<std::size_t>(a.larghezza() * a.altezza()), 0);
    std::vector<int> coda{a.indice(static_cast<int>(a.partenza.x), static_cast<int>(a.partenza.y))};
    std::vector<std::uint8_t> fatto(viste_.size(), 0);
    fatto[static_cast<std::size_t>(coda[0])] = 1;
    for (std::size_t k = 0; k < coda.size(); ++k) {
        const int x = coda[k] % a.larghezza(), y = coda[k] / a.larghezza();
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                if (!a.dentro(x + dx, y + dy)) continue;
                const int q = a.indice(x + dx, y + dy);
                viste_[static_cast<std::size_t>(q)] = 1;
                const Cella& c = a.at(x + dx, y + dy);
                if (!dx == !dy || fatto[static_cast<std::size_t>(q)] || c.muro || (c.uso == Uso::segreto && c.f > 0.5f)) continue;
                fatto[static_cast<std::size_t>(q)] = 1, coda.push_back(q);
            }
    }
}

// Un ventaglio di sguardi segna le celle viste: muri, porte chiuse e casse alte fermano l'occhio
void Scena::scopri(const Mondo& m) {
    const Mappa& a = m.mappa();
    viste_.resize(static_cast<std::size_t>(a.larghezza() * a.altezza()), 0);
    const Punto o = m.g.occhio();
    for (int k = -24; k <= 24; ++k) {
        const float ang = m.g.ang + static_cast<float>(k) * 0.034f, dx = std::cos(ang), dy = std::sin(ang);
        for (float t = 0; t < 20.0f; t += 0.2f) {
            const int x = static_cast<int>(o.x + dx * t), y = static_cast<int>(o.y + dy * t);
            if (!a.dentro(x, y)) break;
            viste_[static_cast<std::size_t>(a.indice(x, y))] = 1;
            const Cella& c = a.at(x, y);
            if (c.muro || c.chiusa() || c.tondo || (!c.cielo && c.c <= o.z) || c.f >= o.z) break;
        }
    }
}

void Scena::pianta(Tela& t, const Mondo& m) const {
    const Mappa& a = m.mappa();
    const int w = a.larghezza(), h = a.altezza(), q = std::clamp(std::min((W - 60) / w, (H - 130) / h), 3, 12), x0 = (W - w * q) / 2, y0 = 24 + (H - 130 - h * q) / 2;
    vela(t, 0, 0, W, H);
    if (viste_.empty()) return;
    auto vista = [&](int x, int y) { return a.dentro(x, y) && viste_[static_cast<std::size_t>(a.indice(x, y))]; };
    constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            if (!vista(x, y)) continue;
            const Cella& c = a.at(x, y);
            const int px = x0 + x * q, py = y0 + y * q;
            const bool segreta = c.uso == Uso::segreto && c.f > 0.5f;      // una parete segreta chiusa resta un muro anche qui
            if (!c.muro && !segreta) {
                const bool cancello = c.uso == Uso::saracinesca && c.c < 0.9f;
                t.rettangolo_pieno(px, py, q, q, ui_[c.tondo || c.pav == Sup::cassa ? grigio : c.cielo ? inchiostro : fumo]);
                if (c.porta != Cella::piana || cancello) {
                    const std::uint8_t k = cancello ? ui_[bianco] : c.serra == Serra::oro ? ui_[ambra] : c.serra == Serra::argento ? ui_[ciano] : c.serra == Serra::magnete ? ui_[rosso] : ui_[grigio];
                    const bool lx = c.porta == Cella::lungo_x || (cancello && !a.at(x - 1, y).muro);
                    if (lx) t.rettangolo_pieno(px + q / 2 - 1, py, 2, q, k);
                    else t.rettangolo_pieno(px, py + q / 2 - 1, q, 2, k);
                }
                continue;
            }
            // dei muri si traccia solo il bordo verso ciò che si è visto; i comandi si accendono
            for (int f = 0; f < 4; ++f) {
                const int nx = x + DX[f], ny = y + DY[f];
                if (!vista(nx, ny) || a.at(nx, ny).muro) continue;
                const Sup s = c.pelle[static_cast<std::size_t>(f)] != Sup::niente ? c.pelle[static_cast<std::size_t>(f)] : c.lato;
                const std::uint8_t k = s == Sup::uscita ? ui_[verde] : s == Sup::leva ? ui_[bianco] : s == Sup::quadro ? ui_[rosso] : ui_[osso];
                const int g = s == Sup::uscita || s == Sup::leva || s == Sup::quadro ? std::max(3, q / 2) : 1;
                if (f == 0) t.rettangolo_pieno(px, py, g, q, k);
                else if (f == 1) t.rettangolo_pieno(px + q - g, py, g, q, k);
                else if (f == 2) t.rettangolo_pieno(px, py, q, g, k);
                else t.rettangolo_pieno(px, py + q - g, q, g, k);
            }
        }
    for (const Cosa& c : m.cose)
        if (c.presente && c.tipo == Cosa::chiave && vista(static_cast<int>(c.p.x), static_cast<int>(c.p.y))) t.rettangolo_pieno(x0 + static_cast<int>(c.p.x * static_cast<float>(q)) - 2, y0 + static_cast<int>(c.p.y * static_cast<float>(q)) - 2, 5, 5, ui_[c.quanto == 1 ? ambra : ciano]);
    for (const Cosa& c : m.cose)                            // le casse ancora chiuse, un quadrato vuoto
        if (c.presente && c.tipo == Cosa::cassa && !c.aperta && vista(static_cast<int>(c.p.x), static_cast<int>(c.p.y))) t.cornice(x0 + static_cast<int>(c.p.x * static_cast<float>(q)) - 3, y0 + static_cast<int>(c.p.y * static_cast<float>(q)) - 3, 7, 7, ui_[verde]);
    // il giocatore: una freccia piena
    const float px = static_cast<float>(x0) + m.g.p.x * static_cast<float>(q), py = static_cast<float>(y0) + m.g.p.y * static_cast<float>(q), cs = std::cos(m.g.ang), sn = std::sin(m.g.ang);
    for (float l = -5; l <= 7; l += 0.5f)
        for (float s = -(7 - l) * 0.42f; s <= (7 - l) * 0.42f; s += 0.5f) t.pixel(static_cast<int>(px + cs * l - sn * s), static_cast<int>(py + sn * l + cs * s), ui_[verde]);
    medio.disegna(t, 48, H - 112, a.titolo, ui_[ambra], Allinea::sinistra, ui_[nero]);
    char r[120];
    std::snprintf(r, sizeof r, "NEMICI %d SU %zu    SEGRETI %d SU %d    TESORI %d SU %d    CASSE %d SU %d", m.g.abbattuti, m.guardie.size(), m.segreti_trovati, m.segreti, m.g.tesori, m.tesori, m.casse_aperte, m.casse);
    piccolo.disegna(t, W - 48, H - 106, r, ui_[osso], Allinea::destra);
}

void Scena::vela(Tela& t, int x, int y, int w, int h) const {
    for (int j = y; j < y + h; ++j) {
        std::uint8_t* r = t.riga(j);
        for (int i = x; i < x + w; ++i) r[i] = tab_.meta(tab_.meta(r[i], ui_[inchiostro]), ui_[inchiostro]);
    }
}

void Scena::disegna(Tela& t, const Mondo& m, float fra, bool in_mano) {
    // fra un passo e l'altro ci si muove con continuità; i salti di posizione non si interpolano
    auto media = [&](std::size_t i, const Punto& q) {
        if (i >= prima_.size() || i >= ora_.size()) return q;
        const Punto &a = prima_[i], &b = ora_[i];
        if (std::hypot(a.x - b.x, a.y - b.y) > 0.6f || std::hypot(q.x - b.x, q.y - b.y) > 0.01f) return q;
        return Punto{a.x + (b.x - a.x) * fra, a.y + (b.y - a.y) * fra, a.z + (b.z - a.z) * fra};
    };
    const Giocatore& g = m.g;
    Camera cam;
    cam.p = media(0, g.occhio());
    cam.ang = g.ang + gira, cam.alzo = std::clamp(g.alzo + alza, -0.55f, 0.55f), cam.fov = fov;
    const float vel = std::min(1.0f, std::hypot(g.vx, g.vy) * TIC / 5.0f);
    cam.p.z += std::sin(g.passo * PI / 1.15f * 2.0f) * 0.012f * vel * dondolio;

    figure_.clear(), lampi_.clear();
    const bool classica = aspetti_[static_cast<std::size_t>(attuale_)].serie == "classica";
    const float cs = std::cos(cam.ang), sn = std::sin(cam.ang);
    // un alone sta appena davanti alla sua lampada
    auto alone = [&](const Punto& p, int quale, float largo, float avanti = 0.12f) {
        const float dx = cam.p.x - p.x, dy = cam.p.y - p.y, d = std::max(0.2f, std::hypot(dx, dy));
        figure_.push_back({&resa_.alone(quale), {p.x + dx / d * avanti, p.y + dy / d * avanti, p.z}, largo / 96.0f, Figura::somma});
    };
    // un modello intero ha sedici viste; un solido di rotazione ne ha una sola
    auto arredo = [&](const std::string& n, const Punto& p, float ang) -> const Immagine& {
        if (const Immagine* q = ris_.trova("oggetto." + n)) return *q;
        return im("oggetto." + n + "." + std::to_string(vista_di(ang, p, cam.p, 16)));
    };
    // il bagliore dice il livello prima che si riconosca la forma; più il pezzo è raro, più è largo e respira
    auto bagliore = [&](const Punto& p, Rarita r, float seme) {
        const float k = static_cast<float>(r), onda = std::sin(static_cast<float>(m.tempo) * 0.06f + seme * 7.0f);
        alone({p.x, p.y, p.z + 0.12f}, 4 + static_cast<int>(r), 0.62f + 0.15f * k + 0.04f * k * onda, -0.10f);      // dietro al pezzo: ne segna il profilo senza coprirlo
        if (r >= Rarita::cimelio)                           // scintille che salgono
            for (int j = 0; j < 5; ++j) {
                const float u = std::fmod(static_cast<float>(m.tempo) * 0.011f + static_cast<float>(j) * 0.2f, 1.0f), a = static_cast<float>(j) * 2.4f + seme;
                figure_.push_back({nullptr, {p.x + std::cos(a) * 0.16f, p.y + std::sin(a) * 0.16f, p.z + 0.05f + 0.5f * u}, 0, Figura::accesa, ui_[r == Rarita::unico ? rosso : ambra], 0.012f * (1 - u), 0.02f * (1 - u)});
            }
    };
    for (const Cosa& c : m.cose) {
        if (!c.presente) continue;
        const bool sospesa = c.gruppo >= 0;                 // le offerte di una cassa stanno sollevate, a portata d'occhio
        const Punto posto{c.p.x, c.p.y, c.p.z + (sospesa ? 0.03f * std::sin(static_cast<float>(m.tempo) * 0.05f + c.p.x) : 0.0f)};
        switch (c.tipo) {
            case Cosa::munizioni: case Cosa::medicina: case Cosa::tesoro: case Cosa::vita: case Cosa::granata: figure_.push_back({&arredo(c.nome, c.p, c.nome == "medaglia" ? c.ang + static_cast<float>(m.tempo) * 0.02f : c.ang), c.p, FIGURA, Figura::piena, 0, 0, 0, 6}); break;
            case Cosa::arma: case Cosa::modulo: case Cosa::siero: case Cosa::mappa: {
                const bool mia = m.vicina() >= 0 && &m.cose[static_cast<std::size_t>(m.vicina())] == &c;
                figure_.push_back({&arredo(c.nome, posto, c.ang), posto, FIGURA, Figura::piena, 0, 0, 0, mia ? 16 : 8});
                bagliore(posto, c.tipo == Cosa::arma ? c.pezzo.rarita : c.tipo == Cosa::mappa ? Rarita::scelto : Rarita::campo, c.p.x + c.p.y);
                break;
            }
            case Cosa::cassa:
                figure_.push_back({&arredo(c.aperta ? "cassa_aperta" : "cassa", c.p, c.ang), c.p, FIGURA, Figura::piena, 0, 0, 0, 4});
                if (!c.aperta) alone({c.p.x, c.p.y, c.p.z + 0.20f}, 4 + c.quanto, 1.25f, -0.30f);
                break;
            case Cosa::chiave: figure_.push_back({&arredo(c.nome, c.p, c.ang + static_cast<float>(m.tempo) * 0.02f), c.p, FIGURA, Figura::piena, 0, 0, 0, 14}); break;
            case Cosa::barile: figure_.push_back({&im(c.danno > 0 ? "barile_rotto" : "barile"), c.p, 0.0088f}); break;
            case Cosa::lampada: {
                const bool su = m.corrente;
                figure_.push_back({&im("lampada"), c.p, 0.0085f, Figura::piena, 0, 0, 0, su ? 14 : 0});
                if (su) alone({c.p.x, c.p.y, c.p.z - 0.40f}, 0, 1.5f);
                break;
            }
            case Cosa::fiamma: figure_.push_back({&im("fiamma." + std::to_string(m.tempo / 5 % 12)), c.p, 0.006f, Figura::accesa}); break;
            case Cosa::vapore: figure_.push_back({&im("vapore." + std::to_string(m.tempo / 5 % 16)), c.p, 0.0085f, Figura::meta, 0, 0, 0, 6}); break;
            case Cosa::tubo: break;
            case Cosa::arredo: figure_.push_back({&arredo(c.nome, c.p, c.ang), c.p, FIGURA}); break;
        }
    }
    for (const Bomba& b : m.bombe) {                        // in aria gira su se stessa, a terra rotola e si ferma
        if (b.ferma) figure_.push_back({&arredo("granata", b.p, b.ang), b.p, FIGURA * 0.62f, Figura::piena, 0, 0, 0, 8});
        else {
            const int v = static_cast<int>(b.ang / (PI / 8.0f)) % 16;
            figure_.push_back({&im("oggetto.granata_volo." + std::to_string(v)), {b.p.x, b.p.y, b.p.z - 0.10f}, FIGURA * 0.62f, Figura::piena, 0, 0, 0, 8});
        }
        const int ritmo = b.miccia > 70 ? 14 : b.miccia > 30 ? 8 : 4;                       // lampeggia sempre piu' in fretta
        if (b.miccia / (ritmo / 2) % 2) alone({b.p.x, b.p.y, b.p.z + 0.10f}, b.nemica ? 8 : 7, 0.55f, 0.05f);
    }
    for (std::size_t i = 0; i < m.guardie.size(); ++i) {
        const Guardia& a = m.guardie[i];
        const Punto dove = media(i + 1, a.p);
        const int v = vista_di(a.ang, dove, cam.p, 16);
        const Aspetto_nemico f = figura_nemico(a, i, classica, v);
        const Immagine* quadro = nullptr;
        if (f.vecchia) quadro = ris_.trova(f.nome + "." + std::to_string(vista_di(a.ang, dove, cam.p, 8)));      // le viste del 1992 sono otto; i gesti frontali non hanno numero
        else quadro = ris_.trova(f.nome + "." + std::to_string(v));
        if (!quadro) quadro = &im(f.vecchia ? f.nome : f.nome + "." + std::to_string(vista_di(a.ang, dove, cam.p, 8) * 2));       // i gesti brevi hanno un angolo sì e uno no
        figure_.push_back({quadro, dove, FIGURA * (f.vecchia ? 1.0f : STATURA[static_cast<std::size_t>(a.tipo)]), Figura::piena, 0, 0, 0, a.da_sparo < 5 ? 12 : 0});
        if (a.fase == Fase::lancia && a.tempo < 36 && a.tempo / 5 % 2) {      // la granata alzata lampeggia: è l'avviso
            const float w = a.ang + 1.75f, k = STATURA[static_cast<std::size_t>(a.tipo)];
            alone({dove.x + std::cos(w) * 0.16f, dove.y + std::sin(w) * 0.16f, dove.z + 0.98f * k}, 8, 0.60f, 0.05f);
        }
        // chi porta qualcosa che conta lo mostra alla cintura
        if (a.viva() && (std::abs(a.p.x - cam.p.x) + std::abs(a.p.y - cam.p.y)) < 16.0f) {
            const Punto q = media(i + 1, a.p);
            // alla cintura, girata verso chi guarda: si deve riconoscere anche da lontano
            const float dx = cam.p.x - q.x, dy = cam.p.y - q.y, d = std::max(0.2f, std::hypot(dx, dy));
            int lato = 0;
            for (const std::string& che : a.addosso) {
                const bool chiave = che.starts_with("chiave");
                if (!chiave && che != "mappa" && che != "modulo" && che != "siero" && che != "granata") continue;
                const float l = lato++ % 2 ? -0.15f : 0.15f;
                const Punto h{q.x + dx / d * 0.14f - dy / d * l, q.y + dy / d * 0.14f + dx / d * l, q.z + (chiave ? 0.38f : 0.40f)};
                figure_.push_back({&arredo(che == "chiave_argento" ? "chiave_arg" : che, h, std::atan2(dy, dx)), h, FIGURA * (chiave ? 0.72f : 0.55f), Figura::piena, 0, 0, 0, 14});
                if (che != "granata") alone({h.x, h.y, h.z + 0.05f}, chiave ? (che == "chiave_oro" ? 7 : 6) : 5, chiave ? 0.42f : 0.30f, -0.03f);
            }
        }
        if (a.da_sparo < 4) {
            const Punto q{a.p.x + std::cos(a.ang) * 0.35f, a.p.y + std::sin(a.ang) * 0.35f, a.p.z + 0.66f};
            lampi_.push_back({q, 3.4f, 26 - a.da_sparo * 5});
            alone(q, 0, 0.9f, 0.05f);
        }
    }
    for (const Scoppio& s : scoppi_) {
        figure_.push_back({&im("scoppio." + std::to_string(std::min(11, s.da / 4))), {s.p.x, s.p.y, s.p.z - 0.3f}, 0.0125f, Figura::accesa});
        if (s.da < 26) alone(s.p, 0, 3.6f * (1.0f - static_cast<float>(s.da) / 30.0f), 0.3f), lampi_.push_back({s.p, 6.5f, 54 - 2 * s.da});
    }
    for (const Particella& p : m.grani) {
        const float eta = static_cast<float>(p.vita) / static_cast<float>(p.durata);
        Figura f;
        f.p = p.p;
        switch (p.tipo) {
            case Grana::scintilla: f.modo = Figura::accesa, f.colore = grani_[eta > 0.5f ? 7 : 0], f.largo = f.alto = 0.012f; break;
            case Grana::polvere: f.modo = eta > 0.45f ? Figura::piena : Figura::meta, f.colore = grani_[1], f.largo = f.alto = 0.03f + 0.03f * (1 - eta); break;
            case Grana::sangue: f.colore = grani_[2], f.largo = f.alto = 0.022f, f.piu = 6; break;
            case Grana::bossolo: {                           // esce accanto all'occhio: da vicino non deve diventare un mattone
                const float k = std::min(1.0f, std::hypot(p.p.x - cam.p.x, p.p.y - cam.p.y) / 0.9f);
                f.colore = grani_[3], f.largo = 0.022f * k, f.alto = 0.012f * k, f.piu = 6;
                break;
            }
            case Grana::brace: f.modo = Figura::accesa, f.colore = grani_[eta > 0.6f ? 0 : 4], f.largo = f.alto = 0.014f; break;
            case Grana::pioggia: f.modo = Figura::meta, f.colore = grani_[5], f.largo = 0.006f, f.alto = 0.16f; break;
            case Grana::fumo: f.modo = Figura::meta, f.colore = grani_[6], f.largo = f.alto = 0.10f + 0.22f * (1 - eta); break;
        }
        figure_.push_back(f);
    }
    for (const Tracciante& r : m.traccianti)
        for (int k = 0; k < 36; ++k) {
            const float u = (static_cast<float>(k) + 0.5f) / 36.0f;
            figure_.push_back({nullptr, {r.a.x + (r.b.x - r.a.x) * u, r.a.y + (r.b.y - r.a.y) * u, r.a.z + (r.b.z - r.a.z) * u}, 0, Figura::accesa, grani_[r.nemico ? 0 : 7], 0.010f, 0.008f});
        }
    const bool muta = g.arma().ha(Modulo::silenziatore);
    if (g.da_sparo < (muta ? 2 : 4)) lampi_.push_back({{cam.p.x + cs * 0.5f, cam.p.y + sn * 0.5f, cam.p.z}, muta ? 2.0f : 5.0f, (muta ? 8 : 24) - g.da_sparo * 5});

    resa_.disegna(t, m.mappa(), cam, {m.corrente, m.leva, m.tempo}, figure_, lampi_);
    if (in_mano && m.esito != Esito::persa) arma(t, m, fra);
}

void Scena::arma(Tela& t, const Mondo& m, float) {
    const Giocatore& g = m.g;
    const float vel = std::min(1.0f, std::hypot(g.vx, g.vy) * TIC / 5.0f) * dondolio, k = g.passo * PI / 1.15f;
    int x = static_cast<int>(std::sin(k) * 9.0f * vel), y = static_cast<int>(std::abs(std::cos(k)) * 7.0f * vel);
    y += static_cast<int>(g.scalino * 60.0f);
    const float calcio = std::max(0.0f, 1.0f - static_cast<float>(g.da_sparo) / 9.0f);
    Lume l = resa_.luci().volume({g.p.x, g.p.y, g.p.z + 0.5f}, m.corrente);
    int liv = std::clamp(l.livello + 6 + (g.da_sparo < 4 ? 16 - g.da_sparo * 4 : 0), 14, 60), tinta = g.da_sparo < 4 ? 2 : l.tinta;
    const std::uint8_t* tavola = tab_.luce(resa_.smorza(tinta), liv);
    const Arma& mia = g.arma();
    const Scheda scheda_arma = scheda(mia);
    const std::string base = "arma." + std::string(immagine(mia.modello)) + ".";
    // ogni arma ha i suoi quadri: ricarica, rinculo, e per il fucile e la rotante il giro dell'otturatore e delle canne
    constexpr int QUADRI[] = {1, 18, 24, 22, 24}, CICLO = 12;
    std::string n = base + "ferma";
    if (g.ricarica > 0) {
        const int q = QUADRI[static_cast<std::size_t>(mia.modello)];
        n = base + "carica" + std::to_string(std::clamp(q - 1 - g.ricarica * q / std::max(1, g.durata), 0, q - 1));
    } else if (mia.modello == Modello::rotante) {
        const int passo = g.giri >= scheda_arma.avvio ? 1 : g.giri > 12 ? 2 : 4, q = g.giri > 0 ? m.tempo / passo % 4 : 0;
        if (q) n = base + "gira" + std::to_string(q);
    } else if (g.da_sparo < 6) {
        n = base + (g.da_sparo < 3 ? "colpo0" : "colpo1");
    } else if (mia.modello == Modello::fucile && g.da_sparo < scheda_arma.cadenza) {
        n = base + "ciclo" + std::to_string(std::clamp((g.da_sparo - 8) * CICLO / (scheda_arma.cadenza - 8), 0, CICLO - 1));
    }
    const Immagine &a = im(n), &volata = im("volata." + std::string(immagine(mia.modello))), &fiamma = im("vampa." + std::to_string(g.sparati % 3));
    // nel cambio la vecchia scende e la nuova sale
    const float giu = g.cambio > CAMBIO / 2 ? static_cast<float>(CAMBIO - g.cambio) / (CAMBIO * 0.5f) : static_cast<float>(g.cambio) / (CAMBIO * 0.5f);
    // con il coltello, la granata o un corpo per le mani l'arma si abbassa; la pistola resta in vista, le altre vogliono due mani
    const int gesto = g.lama > 0 ? g.lama : g.lancio, dura = g.lama > 0 ? LAMA : LANCIO;
    const float via = g.trascina >= 0 ? 1.0f : gesto > 0 ? std::min({1.0f, static_cast<float>(dura - gesto) / 7.0f, static_cast<float>(gesto) / 7.0f}) : 0.0f;
    const int fondo = g.trascina >= 0 || !mia.corta() ? 330 : 90;
    x += W / 2, y += H + static_cast<int>(calcio * 5.0f * std::max(1.0f, scheda_arma.calcio)) + static_cast<int>(giu * giu * 320.0f + via * static_cast<float>(fondo));
    if (g.da_sparo < 3 && g.cambio == 0 && !mia.ha(Modulo::silenziatore)) Resa::immagine(t, fiamma, x + volata.ax - fiamma.ax, y - volata.ay - fiamma.ay, 1, nullptr);
    Resa::immagine(t, a, x - a.ax, y - a.ay, 1, tavola);
    if (gesto > 0) {
        constexpr int GESTO = 12;
        const Immagine& mano = im((g.lama > 0 ? "arma.coltello.taglio" : "arma.granata.lancia") + std::to_string(std::clamp((dura - gesto) * GESTO / dura, 0, GESTO - 1)));
        const int px = W / 2 + static_cast<int>(std::sin(k) * 5.0f * vel);
        Resa::immagine(t, mano, px - mano.ax, H - mano.ay, 1, tavola);
    }
}

// Ciò che succede vicino al mirino: la finestra della ricarica, dove è andato il colpo, da che parte è caduta una granata
void Scena::gesti(Tela& t, const Mondo& m) const {
    const Giocatore& g = m.g;
    const int cx = W / 2, cy = H / 2;
    if (g.ricarica > 0) {
        const int w = 132, x = cx - w / 2, y = cy + 40;
        const float u = 1.0f - static_cast<float>(g.ricarica) / static_cast<float>(std::max(1, g.durata)), f = scheda(g.arma()).finestra;
        const std::uint8_t c = g.tentata == 1 ? ui_[verde] : g.tentata == 2 ? ui_[rosso] : ui_[bianco];
        targa(t, x - 5, y - 5, w + 10, 16);
        t.rettangolo_pieno(x, y, w, 6, ui_[fumo]);
        t.rettangolo_pieno(x, y, static_cast<int>(u * static_cast<float>(w)), 6, g.tentata ? c : ui_[grigio]);
        t.rettangolo_pieno(x + static_cast<int>(f * static_cast<float>(w)), y, static_cast<int>(FINESTRA * static_cast<float>(w)), 6, g.tentata == 0 ? ui_[ambra] : g.tentata == 1 ? ui_[verde] : ui_[grigio]);
        t.rettangolo_pieno(x + static_cast<int>(u * static_cast<float>(w)) - 1, y - 3, 3, 12, c);
        if (g.tentata == 2 && g.intoppo > 0) piccolo.disegna(t, cx, y + 16, "INCEPPATA", ui_[rosso], Allinea::centro);
        else if (g.tentata == 0 && u > f - 0.12f && u < f + FINESTRA) piccolo.disegna(t, cx, y + 16, "R", ui_[ambra], Allinea::centro);
    }
    if (g.da_centro < 42 && g.parte != Parte::corpo) {
        const char* s = g.parte == Parte::testa ? "TESTA" : g.parte == Parte::braccio ? "BRACCIO" : "GAMBA";
        piccolo.disegna(t, cx, cy - 34, s, ui_[g.parte == Parte::testa ? ambra : ciano], Allinea::centro, ui_[nero]);
    }
    for (const Bomba& b : m.bombe) {
        const float dx = b.p.x - g.p.x, dy = b.p.y - g.p.y, d = std::hypot(dx, dy);
        if (d > 4.6f || (!b.nemica && b.da < 25)) continue;
        const float a = std::atan2(dy, dx) - g.ang;
        const int x = cx + static_cast<int>(std::sin(a) * 104.0f), y = cy - static_cast<int>(std::cos(a) * 104.0f);
        const std::uint8_t c = ui_[d < 3.0f ? rosso : ambra];
        const bool su = b.miccia / (b.miccia > 60 ? 8 : 4) % 2 == 0;
        targa(t, x - 17, y - 17, 35, 35);
        if (su) t.cornice(x - 17, y - 17, 35, 35, c), t.cornice(x - 16, y - 16, 33, 33, c);
        for (int q = -11; q <= 11; ++q)                     // la sagoma di sbieco: testa, collare, manico, tappo
            for (int l = -4; l <= 4; ++l)
                if (std::abs(l) <= (q < -2 ? 4 : q < 0 ? 2 : q < 9 ? 1 : 2)) t.pixel(x + (q * 7 - l * 7) / 10, y + (q * 7 + l * 7) / 10, q < -2 ? c : ui_[q < 9 ? osso : grigio]), t.pixel(x + (q * 7 - l * 7) / 10 + 1, y + (q * 7 + l * 7) / 10, q < -2 ? c : ui_[q < 9 ? osso : grigio]);
        for (int r = 20; r < 28; ++r)                       // la punta che dice da che parte
            for (int q = -(28 - r); q <= 28 - r; ++q) t.pixel(x + static_cast<int>(std::sin(a) * static_cast<float>(r + 4) + std::cos(a) * static_cast<float>(q)), y - static_cast<int>(std::cos(a) * static_cast<float>(r + 4) - std::sin(a) * static_cast<float>(q)), c);
    }
}

void Scena::interfaccia(Tela& t, const Mondo& m, bool mirino) {
    const Giocatore& g = m.g;
    // salute a sinistra, colpi a destra
    targa(t, 16, H - 60, 168, 44);
    const std::uint8_t cs = g.salute > 50 ? ui_[bianco] : g.salute > 25 ? ui_[ambra] : ui_[rosso];
    grande.disegna(t, 28, H - 50, std::to_string(g.salute), cs, Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, 96, H - 50, "SALUTE", ui_[osso]);
    for (int k = 0; k < 20; ++k) t.rettangolo_pieno(96 + k * 4, H - 36, 3, 8, k * 5 < g.salute ? cs : ui_[fumo]);
    const Arma& mia = g.arma();
    const Scheda sch = scheda(mia);
    targa(t, W - 200, H - 60, 184, 44);
    t.rettangolo_pieno(W - 200, H - 60, 3, 44, colore(mia.rarita));
    grande.disegna(t, W - 188, H - 50, std::to_string(mia.colpi), mia.colpi * 4 > sch.caricatore ? ui_[bianco] : ui_[ambra], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, W - 146, H - 44, "/ " + std::to_string(g.riserva()), ui_[osso], Allinea::sinistra, ui_[nero]);
    if (sch.caricatore <= 36) {                             // un segno per colpo finché ci stanno, poi una barra
        const int righe = sch.caricatore > 12 ? sch.caricatore > 24 ? 3 : 2 : 1, alto = righe == 1 ? 20 : righe == 2 ? 9 : 6;
        for (int k = 0; k < sch.caricatore; ++k) t.rettangolo_pieno(W - 80 + (k % 12) * 5, H - 48 + (k / 12) * (alto + 2 + (righe == 2)), 3, alto, k < mia.colpi ? ui_[ambra] : ui_[fumo]);
    } else {
        for (int k = 0; k < 30; ++k) t.rettangolo_pieno(W - 80 + (k % 15) * 4, H - 48 + (k / 15) * 12, 3, 9, k * sch.caricatore < mia.colpi * 30 ? ui_[ambra] : ui_[fumo]);
    }
    // il nome dell'arma e le tre che si portano
    targa(t, W - 200, H - 84, 184, 22);
    piccolo.disegna(t, W - 188, H - 77, nome(mia), colore(mia.rarita));
    for (int k = 0; k < 3; ++k) {
        const Arma& a = g.armi[static_cast<std::size_t>(k)];
        const int x = W - 66 + k * 15;
        if (k == g.mano) t.rettangolo_pieno(x - 3, H - 80, 11, 13, ui_[fumo]);
        piccolo.disegna(t, x, H - 77, std::to_string(k + 1), a.c_e() ? colore(a.rarita) : ui_[fumo]);
    }
    // chiavi in tasca: una targa accanto ai colpi, vuota finché non se ne trova una
    if (std::any_of(m.porte.begin(), m.porte.end(), [&](const Porta& p) { const Serra s = m.mappa().at(p.x, p.y).serra; return s == Serra::oro || s == Serra::argento; })) {
        targa(t, W - 200, H - 104, 184, 18);
        piccolo.disegna(t, W - 188, H - 98, "CHIAVI", ui_[osso]);
        for (int k = 0; k < 2; ++k) {
            const bool ha = (g.chiavi >> k & 1) != 0;
            const std::uint8_t c = ha ? (k ? ui_[ciano] : ui_[ambra]) : ui_[fumo];
            const int x = W - 132 + k * 34, y = H - 98;
            t.rettangolo_pieno(x, y, 7, 7, c), t.rettangolo_pieno(x + 2, y + 2, 3, 3, ui_[inchiostro]);      // anello, canna e dentini
            t.rettangolo_pieno(x + 7, y + 3, 11, 2, c), t.rettangolo_pieno(x + 13, y + 5, 2, 2, c), t.rettangolo_pieno(x + 16, y + 5, 2, 3, c);
        }
    }
    // quanto si è visibili
    targa(t, 16, H - 84, 168, 18);
    piccolo.disegna(t, 28, H - 78, "LUCE", ui_[osso]);
    const int luce = static_cast<int>(m.esposizione() * 20.0f + 0.5f);
    for (int k = 0; k < 20; ++k) t.rettangolo_pieno(96 + k * 4, H - 78, 3, 6, k < luce ? ui_[ambra] : ui_[fumo]);
    if (g.basso) piccolo.disegna(t, 60, H - 78, "BASSO", ui_[ciano]);
    tasche(t, m);

    if (mirino && m.esito == Esito::in_corso) {
        const float vel = std::hypot(g.vx, g.vy) * TIC;
        const int a = 5 + static_cast<int>((sch.cono + sch.apre * g.rinculo * g.rinculo + sch.moto * vel) * (g.basso ? 0.6f : 1.0f) * (g.siero > 0 ? 0.6f : 1.0f) * resa_.focale(fov)), cx = W / 2, cy = H / 2;
        const std::uint8_t c = g.da_centro < 9 ? ui_[g.parte == Parte::testa ? ambra : g.parte == Parte::corpo ? rosso : ciano] : ui_[bianco];
        for (int k = 0; k < 6; ++k) {
            t.pixel(cx - a - k, cy, c), t.pixel(cx + a + k, cy, c), t.pixel(cx, cy + a + k, c), t.pixel(cx, cy - a - k, c);
            t.pixel(cx - a - k, cy + 1, ui_[nero]), t.pixel(cx + a + k, cy + 1, ui_[nero]), t.pixel(cx + 1, cy + a + k, ui_[nero]), t.pixel(cx + 1, cy - a - k, ui_[nero]);
        }
        t.pixel(cx, cy, c);
    }
    if (m.esito == Esito::in_corso) gesti(t, m);
    // da dove arriva il colpo
    if (g.da_ferita < 60 && m.esito == Esito::in_corso) {
        const float a = g.ferita_da - g.ang;
        for (int k = -16; k <= 16; ++k)
            for (int r = 118; r < 128 - std::abs(k) / 3; ++r) {
                const float b = a + static_cast<float>(k) * 0.016f;
                t.pixel(W / 2 + static_cast<int>(std::sin(b) * static_cast<float>(r)), H / 2 - static_cast<int>(std::cos(b) * static_cast<float>(r)), ui_[rosso]);
            }
        if (g.da_ferita < 14) {
            const int s = 14 - g.da_ferita;
            for (int y = 0; y < H; ++y) {
                std::uint8_t* r = t.riga(y);
                const int bordo = s * 2 + (y * 7 % 5);
                for (int x = 0; x < W; ++x)
                    if (x < bordo || x >= W - bordo || y < s || y >= H - s) r[x] = tab_.meta(r[x], ui_[rosso]);
            }
        }
    }
    const bool alle_spalle = m.preda() >= 0 && g.lama == 0;
    const char* invito = alle_spalle ? "V  Elimina in silenzio" : g.trascina >= 0 ? "X  Lascia il corpo" : m.davanti() == Uso::leva ? "E  Apri la saracinesca" : m.davanti() == Uso::quadro ? (m.corrente ? "E  Stacca la corrente" : "E  Riattacca la corrente") : m.davanti() == Uso::uscita ? "E  Sali sul montacarichi"
                         : m.davanti() == Uso::saracinesca ? (m.mappa().sale.empty() ? "Chiusa. La leva è sul ballatoio, accanto all'altoforno" : "Saracinesca chiusa. Cerca la leva")
                         : m.davanti() == Uso::porta ? (m.serratura() == Serra::oro ? "Serve la chiave d'oro" : m.serratura() == Serra::argento ? "Serve la chiave d'argento" : m.serratura() == Serra::magnete ? "Porta magnetica. Stacca la corrente al quadro" : "E  Apri") : nullptr;
    if (!invito && m.vicina() < 0 && m.corpo() >= 0 && m.allarme == 0) invito = "X  Trascina il corpo";
    if (!invito && m.esito == Esito::in_corso) targhetta(t, m);
    if (invito && m.esito == Esito::in_corso) {
        const int w = medio.misura(invito) + 24;
        targa(t, W / 2 - w / 2, H / 2 + 60, w, 28);
        medio.disegna(t, W / 2, H / 2 + 67, invito, ui_[bianco], Allinea::centro, ui_[nero]);
    }
    if (da_messaggio_ < 320 && !messaggio_.empty()) {
        const int w = medio.misura(messaggio_) + 28;
        targa(t, W / 2 - w / 2, 34, w, 28);
        medio.disegna(t, W / 2, 41, messaggio_, ui_[osso], Allinea::centro, ui_[nero]);
    }
    if (m.allarme > 0 && m.tempo / 18 % 2 == 0) grande.disegna(t, W - 24, 24, "ALLARME", ui_[rosso], Allinea::destra, ui_[nero]);
}

}  // namespace officina
