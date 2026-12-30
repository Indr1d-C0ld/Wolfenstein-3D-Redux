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
constexpr float STATURA[] = {1.0f, 1.10f, 1.05f, 0.98f, 1.0f, 1.24f, 1.16f, 1.28f, 1.24f, 1.20f};         // chi comanda li guarda tutti dall'alto
static_assert(std::size(STATURA) == static_cast<std::size_t>(Tipo::QUANTI));
}  // namespace

const char* in_mano(Modello m) { constexpr const char* n[] = {"", "pistola", "mitra", "fucile", "rotante", "doppietta", "balestra", "segnale", "fiamme"}; return n[static_cast<std::size_t>(m)]; }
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
    if (capo(a.tipo)) {                                     // chi comanda ha figure solo sue, uguali nelle due serie
        const std::string suo = a.tipo == Tipo::castellano ? a.stadio > 0 || !a.viva() ? "n.spogliato." : "n.castellano." : figura(a.tipo) + ".";
        switch (a.fase) {
            case Fase::morto: return {suo + "cade" + tempo(std::min(3, a.tempo / 11))};
            case Fase::mira: return {suo + "mira"};
            case Fase::spara:
                if (a.tipo == Tipo::primario) return {suo + (a.tempo < 11 ? "taglio0" : "taglio1")};
                return {suo + (a.da_sparo < 3 ? "fuoco0" : a.da_sparo < 6 ? "fuoco1" : "mira")};
            case Fase::lancia:
                if (a.tipo == Tipo::primario) return {suo + (a.da_sparo < 12 ? "lancia1" : "mira")};
                if (a.tipo == Tipo::palombaro) return {suo + (a.tempo < 54 ? "scarica0" : "scarica1")};
                if (a.tipo == Tipo::capostazione) return {suo + (a.tempo < 24 || (a.stadio == 2 && a.tempo > 32 && a.tempo < 44) ? "lancia0" : "lancia1")};
                return {suo + (a.tempo < 38 ? "martello0" : a.tempo < 44 ? "martello1" : "martello2")};
            case Fase::agguato: if (a.tipo == Tipo::capostazione) return {suo + (a.tempo < 14 || a.tempo > 40 ? "fischio0" : "fischio1")}; break;
            case Fase::dolore: return {suo + "dolore0"};
            case Fase::ricarica: return {suo + "scoperto"};
            default: break;
        }
        if (!a.cammina && a.tipo == Tipo::castellano && a.stadio > 0) return {suo + "mira"};
        return {suo + (a.cammina ? "passo" + tempo(static_cast<int>(a.passo / 0.21f) % 6) : "fermo")};
    }
    const std::string chi = nome(a.tipo), nostra = figura(a.tipo) + ".", sua = chi + ".";
    const bool mostro = a.tipo == Tipo::mutante, lunga = a.tipo == Tipo::ss;
    const bool una_mano = !mostro && a.braccio == 1 && (!lunga || a.arma.modello == Modello::pistola);        // le SS perdono il mitra e tirano con la pistola di riserva
    switch (a.fase) {
        case Fase::morto: return {nostra + (a.bocconi ? "cadeb" : "cade") + tempo(std::min(3, a.tempo / 8))};
        case Fase::lancia: return {nostra + (mostro ? "mira" : a.tempo < 36 ? "lancia0" : "lancia1")};
        case Fase::agguato: return {(davanti ? sua : nostra) + "mira", davanti};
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
    : piccolo(Carattere::carica(dati + "/caratteri/fosforo_5x7.fnt")), medio(Carattere::carica(dati + "/caratteri/stampino16.fnt")),
      grande(Carattere::carica(dati + "/caratteri/stampino24.fnt")), dati_(dati), mod_(coperte()), palette_(m.palette), squadra_(fili), resa_(m, squadra_) {
    // con i file di Wolfenstein 3D in casa la guardia è quella classica ridisegnata; senza, quella della serie distribuibile
    const std::string nostra = mod_->palette.contains(m.palette) ? "" : dati + "/palette/" + m.palette + ".pal", vecchia = dati + "/locale/wl6.pal";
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
    pal_ = a.palette.empty() ? mod_->palette.at(palette_) : Palette::carica(a.palette);
    pal_.imposta(VUOTO, {255, 0, 255});
    tab_.prepara(pal_);
    ris_ = Risorse();
    for (const char* s : FILE_SERIE) ris_.leggi(dati_ + "/serie/" + s);
    if (a.serie == "classica") ris_.leggi(dati_ + "/locale/guardia.pak"), ris_.leggi(dati_ + "/locale/cast.pak");
    if (a.serie == "classica" && std::filesystem::exists(dati_ + "/locale/pareti.pak")) ris_.leggi(dati_ + "/locale/pareti.pak");
    constexpr const char* muri[][2] = {{"breccia", "mattone"}, {"breccia_pietra", "cemento"}, {"breccia_legno", "cassa"}, {"calcinacci", "pavimento"}, {"pietra", "sasso"}, {"pietra_alta", "sasso"}, {"muschio", "cemento"}, {"marmo", "cemento"}, {"marmo_crepa", "cemento"}, {"marmo_scarico", "cemento"}, {"carta", "parato"}, {"blu", "cemento"}, {"blu_alta", "cemento"}, {"cella_blu", "saracinesca"}, {"cella_ossa", "saracinesca"}, {"legno", "tavolato"}, {"acciaio", "lamiera"}, {"divieto", "lamiera"}, {"porta_acciaio", "rivetti"}, {"mattone_rosso", "cotto"}, {"mattone_misto", "mattone"}, {"roccia", "sasso"}, {"tessera", "mattone"}, {"intonaco", "calce"}, {"grigio", "pavimento"}, {"binario", "lamiera"}};
    for (const auto& k : muri) ris_.ripiego(k[0], k[1]);
    if (!solidi_.c_e("rocchio")) solidi_.leggi(dati_ + "/serie/solidi.pnt");
    for (const char* n : {"rocchio", "cassetta"}) for (int k = 0; k < 16; ++k) ris_.aggiungi("oggetto." + std::string(n) + "." + std::to_string(k), solidi_.grezza(n, {(k * 3 + 1) / 2 % Posa::GIRI, 0, 0}));
    guai_mod.clear(), barile_suo_ = false;
    for (const Coperte::Figura& f : mod_->figure) if (const std::string s = ris_.copri(f.nome, f.g, f.ancora); !s.empty()) guai_mod.push_back({f.di, "immagini/" + f.nome + ".png: " + s});
    for (const Coperte::Figura& f : mod_->figure) barile_suo_ = barile_suo_ || f.nome.starts_with("barile");
    ris_.colora(pal_), solidi_.colora(pal_);
    resa_.prepara(ris_, tab_);
    const int c[COLORI][3] = {{0, 0, 0}, {250, 248, 238}, {196, 190, 176}, {120, 114, 104}, {56, 52, 50}, {24, 22, 24}, {232, 44, 30}, {255, 196, 60}, {96, 224, 128}, {120, 214, 232}, {92, 156, 255}, {214, 138, 70}};
    for (std::size_t k = 0; k < COLORI; ++k) ui_[k] = tab_.vicino(c[k][0], c[k][1], c[k][2]);
    const int g[10][3] = {{255, 226, 140}, {168, 156, 140}, {140, 14, 12}, {226, 178, 84}, {255, 140, 40}, {150, 172, 204}, {70, 64, 66}, {255, 246, 206}, {84, 176, 58}, {176, 236, 96}};
    constexpr std::uint8_t F[8][3] = {{9, 11, 14}, {20, 23, 28}, {33, 37, 44}, {50, 55, 63}, {71, 77, 86}, {98, 104, 113}, {133, 139, 146}, {186, 190, 194}};
    for (std::size_t k = 0; k < acciaio_.size(); ++k) acciaio_[k] = tab_.vicino(F[k][0], F[k][1], F[k][2]);
    for (std::size_t k = 0; k < 10; ++k) grani_[k] = tab_.vicino(g[k][0], g[k][1], g[k][2]);
    constexpr int P[static_cast<std::size_t>(Materia::QUANTE)][3] = {{156, 150, 142}, {176, 104, 76}, {196, 188, 172}, {168, 116, 66}, {150, 156, 162}, {164, 204, 206}, {150, 136, 128}, {198, 144, 108}, {70, 116, 50}, {116, 98, 76}, {206, 190, 158}, {124, 158, 178}, {120, 22, 46}, {200, 204, 206}, {255, 166, 52}, {140, 14, 12}, {34, 28, 30}};
    for (std::size_t k = 0; k < static_cast<std::size_t>(Materia::QUANTE); ++k) pezzi_[k] = tab_.vicino(P[k][0], P[k][1], P[k][2]);
}

void Scena::nuova() { resa_.pulisci_segni(), resa_.riaccendi(), buie_ = cambiate_ = 0, sbuffi_.clear(), scossa_ = calore_ = 0, scoppi_.clear(), prima_.clear(), ora_.clear(), messaggio_.clear(), avvisi_.clear(), viste_.clear(), chiavi_ = tesori_ = 0, rivelata_ = false; }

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
        if (e.suono == Suono::scoppio) scoppi_.push_back({e.p, 0}), scossa_ = std::min(1.6f, scossa_ + std::max(0.0f, 1.3f - std::hypot(e.p.x - m.g.p.x, e.p.y - m.g.p.y) / 8.0f));
        if (e.suono == Suono::leva) messaggio(m.mappa().sale.empty() ? "Saracinesca in apertura. Raggiungi il montacarichi." : "La saracinesca si alza.");
        if (e.suono == Suono::quadro) messaggio(m.corrente ? "Corrente ripristinata." : std::any_of(m.porte.begin(), m.porte.end(), [&](const Porta& p) { return m.mappa().at(p.x, p.y).serra == Serra::magnete; }) ? "Corrente staccata: le porte magnetiche sono libere." : "Corrente staccata: le guardie vedono meno lontano.");
        if (e.suono == Suono::segreto) messaggio("Un passaggio segreto.");
        if (e.suono == Suono::chiusa) messaggio(m.serratura() == Serra::oro ? "Chiusa. Serve la chiave d'oro." : m.serratura() == Serra::argento ? "Chiusa. Serve la chiave d'argento." : "Serratura magnetica: va staccata la corrente al quadro.");
        if (e.suono == Suono::chiave && m.g.chiavi != chiavi_) messaggio((m.g.chiavi & ~chiavi_) == 1 ? "Chiave d'oro." : "Chiave d'argento."), chiavi_ = m.g.chiavi;
        if (e.suono == Suono::tesoro && m.g.tesori != tesori_) messaggio("Tesoro " + std::to_string(m.g.tesori) + " di " + std::to_string(m.tesori)), tesori_ = m.g.tesori;
    }
    for (Avviso& a : avvisi_) ++a.da;
    std::erase_if(avvisi_, [](const Avviso& a) { return a.da > 190; });
    for (const Merito& q : m.meriti) {                      // due volte la stessa cosa di seguito: una riga sola
        const auto k = std::find_if(avvisi_.begin(), avvisi_.end(), [&](const Avviso& a) { return a.che == q.tipo && a.da < 90; });
        if (k == avvisi_.end()) avvisi_.push_back({q.tipo, 1, q.punti, 0});
        else ++k->quante, k->punti += q.punti, k->da = 0;
    }
    if (avvisi_.size() > 7) avvisi_.erase(avvisi_.begin(), avvisi_.end() - 7);
    if (!m.notizia.empty()) messaggio(m.notizia), m.notizia.clear();
    if (m.pianta_trovata && !rivelata_) rivelata_ = true, rivela(m);
    for (Scoppio& s : scoppi_) ++s.da;
    std::erase_if(scoppi_, [](const Scoppio& s) { return s.da > 63; });
    for (Sbuffo& q : sbuffi_) ++q.da;
    std::erase_if(sbuffi_, [](const Sbuffo& q) { return q.da >= (q.forza > 1.9f ? 32 : 24); });
    for (const Urto& u : m.urti) if (sbuffi_.size() < 96) sbuffi_.push_back({u.p, u.che, u.forza, 0, u.seme % 2 == 1});
    for (; buie_ < m.buie.size(); ++buie_) resa_.spegni(m.buie[buie_]);
    for (const int w = m.mappa().larghezza(); cambiate_ < m.cambiate.size(); ++cambiate_) resa_.cambia(m.cambiate[cambiate_], m.mappa().at(m.cambiate[cambiate_] % w, m.cambiate[cambiate_] / w));
    scossa_ *= 0.92f, calore_ *= 0.988f;
    if (m.g.da_sparo == 0) { constexpr float SCALDA[] = {0, 0.20f, 0.13f, 0.62f, 0.07f, 0.75f, 0, 0.55f, 0.02f};
        static_assert(std::size(SCALDA) == MODELLI + 1);
        calore_ = std::min(1.5f, calore_ + SCALDA[static_cast<std::size_t>(m.g.arma().modello)]); }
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
                if (!dx == !dy || fatto[static_cast<std::size_t>(q)] || c.muro || (c.uso == Uso::segreto && c.f > 0.5f && !m.segreti_noti)) continue;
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
    if (const int naso = m.g.doti[Vantaggio::fiuto]; naso > 0)        // chi ha fiuto sa dov'è il buono anche senza averlo visto
        for (const Cosa& c : m.cose) {
            const bool cassa = c.tipo == Cosa::cassa && !c.aperta, raro = naso > 1 && (c.tipo == Cosa::reperto || c.tipo == Cosa::veste);
            if (!c.presente || c.gruppo >= 0 || !(cassa || raro)) continue;
            const int cx = x0 + static_cast<int>(c.p.x * static_cast<float>(q)), cy = y0 + static_cast<int>(c.p.y * static_cast<float>(q));
            const std::uint8_t k = cassa ? ui_[verde] : colore(c.tipo == Cosa::veste ? c.capo.rarita : reperto(c.quanto).rarita);
            for (int r = 0; r < 4; ++r) t.pixel(cx - r, cy - 3 + r, k), t.pixel(cx + r, cy - 3 + r, k), t.pixel(cx - r, cy + 3 - r, k), t.pixel(cx + r, cy + 3 - r, k);
        }
    pianta_incarico(t, m, x0, y0, q);
    pianta_note(t, m, x0, y0, q);
    // il giocatore: una freccia piena
    const float px = static_cast<float>(x0) + m.g.p.x * static_cast<float>(q), py = static_cast<float>(y0) + m.g.p.y * static_cast<float>(q), cs = std::cos(m.g.ang), sn = std::sin(m.g.ang);
    for (float l = -5; l <= 7; l += 0.5f)
        for (float s = -(7 - l) * 0.42f; s <= (7 - l) * 0.42f; s += 0.5f) t.pixel(static_cast<int>(px + cs * l - sn * s), static_cast<int>(py + sn * l + cs * s), ui_[verde]);
    medio.disegna(t, 48, H - 122, a.titolo, ui_[ambra], Allinea::sinistra, ui_[nero]);
    char r[120];
    std::snprintf(r, sizeof r, "NEMICI %d SU %zu    SEGRETI %d SU %d    TESORI %d SU %d    CASSE %d SU %d", m.g.abbattuti, m.guardie.size(), m.segreti_trovati, m.segreti, m.g.tesori, m.tesori, m.casse_aperte, m.casse);
    piccolo.disegna(t, W - 48, H - 118, r, ui_[osso], Allinea::destra);
}

const Immagine& Scena::superficie(Sup s) const {
    const std::string n = nome(s);
    if (const Immagine* q = ris_.trova(n)) return *q;
    if (const Immagine* q = ris_.trova(n + ".0")) return *q;
    return ris_.prendi("cemento");
}

void Scena::vela(Tela& t, int x, int y, int w, int h) const {
    for (int j = std::max(0, y); j < std::min(H, y + h); ++j) {
        std::uint8_t* r = t.riga(j);
        for (int i = std::max(0, x); i < std::min(W, x + w); ++i) r[i] = tab_.meta(tab_.meta(r[i], ui_[inchiostro]), ui_[inchiostro]);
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
    cam.ang = g.ang + gira, cam.alzo = std::clamp(g.alzo + alza, -0.55f, 0.55f) + g.onda_y, cam.fov = campo(g);
    cam.ang += g.onda_x;
    const float dondolio = static_cast<float>(imp.dondolio) / 100.0f * (1.0f - g.ottica), sussulto = static_cast<float>(imp.scossa) / 100.0f;
    const float vel = std::min(1.0f, std::hypot(g.vx, g.vy) * TIC / 5.0f);
    cam.p.z += std::sin(g.passo * PI / 1.15f * 2.0f) * 0.012f * vel * dondolio;
    if (scossa_ * sussulto > 0.02f) {
        const float q = static_cast<float>(m.tempo) + fra, k = scossa_ * sussulto / g.zoom();
        cam.ang += std::sin(q * 1.13f) * 0.011f * k, cam.alzo += std::sin(q * 1.57f + 1.0f) * 0.016f * k;
    }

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
    // lo stesso arredo, ma con i colpi che ha preso: 1 e 2 sono i danni, 3 il moncone, 4 un lampadario a terra
    auto rovinato = [&](const std::string& n, const Punto& p, float ang, int stadio, int seme) -> const Immagine& {
        const int v = vista_di(ang, p, cam.p, 16);
        const std::string intero = "oggetto." + n;
        return ris_.rovinata(ris_.trova(intero) ? intero : intero + "." + std::to_string(v), stadio, seme % 3, v);
    };
    // ciò che è inclinato, coricato o in volo si disegna dal suo modello; in piedi vale la figura di sempre
    solidi_.quadro();
    auto girato = [&](const Cosa& c, int quale, int stadio, bool sempre) -> const Immagine* {
        const Corpo* b = m.corpo_di(c);
        const std::string& n = c.tipo == Cosa::barile ? "barile" : c.era.empty() ? c.nome : c.era;
        if (!solidi_.c_e(n) || (!sempre && (!b || b->inv <= 0 || b->a.z.z > 0.985f))) return nullptr;
        Posa p = posa(b ? b->q : Verso::piano(c.ang), std::atan2(cam.p.y - c.p.y, cam.p.x - c.p.x));
        p.colpi = std::min(stadio, 2);
        return &solidi_.figura(n, p, quale);
    };
    std::vector<std::pair<float, int>> pezzi;               // di muro, le assi, le lamiere
    for (std::size_t k = 0; k < m.fisica.corpi.size(); ++k) if (const Corpo& b = m.fisica.corpi[k]; !b.tolto && b.cosa < 0) pezzi.emplace_back(std::hypot(b.p.x - cam.p.x, b.p.y - cam.p.y), static_cast<int>(k));
    if (static_cast<int>(pezzi.size()) > imp.pezzi) std::sort(pezzi.begin(), pezzi.end()), pezzi.resize(static_cast<std::size_t>(imp.pezzi));
    for (const auto& [quanto, k] : pezzi) {
        const Corpo& b = m.fisica.corpi[static_cast<std::size_t>(k)];
        const Punto o = b.centro();
        if ((o.x - cam.p.x) * cs + (o.y - cam.p.y) * sn < -0.3f || quanto > 22.0f) continue;
        figure_.push_back({&solidi_.figura(Mondo::nome_pezzo(b.pezzo), posa(b.q, std::atan2(cam.p.y - o.y, cam.p.x - o.x), 2), -1 - k), {o.x, o.y, b.sotto()}, FIGURA});
    }
    // ciò che è a portata di E o di X si schiarisce appena
    const int sotto_mano = m.esito == Esito::in_corso && imp.inviti && g.tiene < 0 ? std::max(m.cosa_davanti(false), m.cosa_davanti(true)) : -1;
    for (std::size_t n = 0; n < m.cose.size(); ++n) {
        const Cosa& c = m.cose[n];
        if (!c.presente && c.resti && c.nome != "macerie") {
            figure_.push_back({&rovinato(c.nome, c.p, c.ang, c.resti == 2 ? 4 : 3, static_cast<int>(n)), c.p, FIGURA, Figura::piena, 0, 0, 0, -4, true});
            continue;
        }
        if (!c.presente) continue;
        const bool sospesa = c.gruppo >= 0;                 // le offerte di una cassa stanno sollevate, a portata d'occhio
        const float trema = c.trema > 0 ? std::sin(static_cast<float>(m.tempo) * 2.1f) * 0.0022f * static_cast<float>(c.trema) : 0.0f;       // un colpo lo fa oscillare
        const Punto posto{c.p.x - sn * trema, c.p.y + cs * trema, c.p.z + (sospesa ? 0.03f * std::sin(static_cast<float>(m.tempo) * 0.05f + c.p.x) : 0.0f)};
        switch (c.tipo) {
            case Cosa::munizioni: case Cosa::medicina: case Cosa::tesoro: case Cosa::vita: case Cosa::granata: figure_.push_back({&arredo(c.nome, c.p, c.nome == "medaglia" ? c.ang + static_cast<float>(m.tempo) * 0.02f : c.ang), c.p, FIGURA, Figura::piena, 0, 0, 0, 6}); break;
            case Cosa::reperto:                             // gira piano, come in una vetrina
                figure_.push_back({&arredo(c.nome, posto, c.ang + static_cast<float>(m.tempo) * 0.014f), posto, FIGURA, Figura::piena, 0, 0, 0, 14});
                bagliore(posto, reperto(c.quanto).rarita, c.p.x + c.p.y);
                break;
            case Cosa::arma: case Cosa::modulo: case Cosa::siero: case Cosa::mappa: case Cosa::veste: {
                const bool mia = m.vicina() >= 0 && &m.cose[static_cast<std::size_t>(m.vicina())] == &c;
                figure_.push_back({&arredo(c.nome, posto, c.ang), posto, FIGURA, Figura::piena, 0, 0, 0, mia ? 16 : 8});
                bagliore(posto, c.tipo == Cosa::arma ? c.pezzo.rarita : c.tipo == Cosa::veste ? c.capo.rarita : c.tipo == Cosa::mappa ? Rarita::scelto : Rarita::campo, c.p.x + c.p.y);
                break;
            }
            case Cosa::cassa:
                figure_.push_back({&arredo(c.aperta ? "cassa_aperta" : "cassa", c.p, c.ang), c.p, FIGURA, Figura::piena, 0, 0, 0, 4});
                if (!c.aperta) alone({c.p.x, c.p.y, c.p.z + 0.20f}, 4 + c.quanto, 1.25f, -0.30f);
                break;
            case Cosa::chiave: figure_.push_back({&arredo(c.nome, c.p, c.ang + static_cast<float>(m.tempo) * 0.02f), c.p, FIGURA, Figura::piena, 0, 0, 0, 14}); break;
            case Cosa::ordigno: case Cosa::foglio:          // servono all'incarico: girano piano e si vedono da lontano
                figure_.push_back({&arredo(c.nome, posto, c.ang + static_cast<float>(m.tempo) * 0.02f), posto, FIGURA, Figura::piena, 0, 0, 0, 14});
                bagliore(posto, Rarita::scelto, c.p.x + c.p.y);
                break;
            case Cosa::lavoro: {
                const bool mia = m.vicina() >= 0 && &m.cose[static_cast<std::size_t>(m.vicina())] == &c, motore = c.nome == "generatore", vetro = c.nome == "coltura";
                const Punto q{posto.x, posto.y, posto.z + (motore ? 0.0022f * std::sin(static_cast<float>(m.tempo) * 2.3f) : 0.0f)};       // il motore fa tremare anche il basamento
                figure_.push_back({&arredo(figura_lavoro(c.nome, m.tempo), c.p, c.ang), q, FIGURA, Figura::piena, 0, 0, 0, mia ? 12 : vetro ? 8 : 4});
                if (vetro) alone({c.p.x, c.p.y, c.p.z + 0.55f}, 5, 1.25f + 0.10f * std::sin(static_cast<float>(m.tempo) * 0.05f + c.p.x), -0.05f);
                if (c.nome == "radio") alone({c.p.x, c.p.y, c.p.z + 0.74f}, 0, 0.50f + 0.05f * std::sin(static_cast<float>(m.tempo) * 0.31f), -0.10f);      // le valvole
                if (motore)                                 // lo scarico sta dalla parte destra di chi lo guarda in faccia
                    for (int j = 0; j < 3; ++j) {
                        const float u = std::fmod(static_cast<float>(m.tempo) * 0.013f + static_cast<float>(j) * 0.333f, 1.0f);
                        const Punto s{c.p.x + std::sin(c.ang) * 0.24f, c.p.y - std::cos(c.ang) * 0.24f, c.p.z + 0.86f + 0.55f * u};
                        figure_.push_back({&im("nube." + std::to_string(j % 2) + "." + std::to_string(std::min(7, 1 + static_cast<int>(u * 7)))), s, 0.0022f + 0.0032f * u, Figura::meta});
                    }
                if (c.nome == "munizionamento_innescato" && m.impegno.innesco >= 0) {      // la spia corre insieme alla miccia
                    const int ritmo = m.impegno.innesco > 15 * TIC ? 36 : m.impegno.innesco > 6 * TIC ? 18 : 8;
                    if (m.impegno.innesco / (ritmo / 2) % 2) alone({c.p.x, c.p.y, c.p.z + 0.62f}, 8, 0.9f, 0.10f), lampi_.push_back({{c.p.x, c.p.y, c.p.z + 0.9f}, 2.6f, 10});
                }
                break;
            }
            case Cosa::barile:
                if (const Immagine* q = girato(c, static_cast<int>(n), c.danno > 0, !barile_suo_)) figure_.push_back({q, posto, FIGURA, Figura::piena, 0, 0, 0, static_cast<int>(n) == sotto_mano ? 5 : 0});
                else figure_.push_back({&im(c.danno > 0 ? "barile_rotto" : "barile"), posto, 0.0088f});
                break;
            case Cosa::lampada: {
                const bool su = m.corrente && !c.rotta;
                figure_.push_back({&im("lampada"), posto, 0.0085f, Figura::piena, 0, 0, 0, su ? 14 : 0, c.rotta});
                if (su) alone({c.p.x, c.p.y, c.p.z - 0.40f}, 0, 1.5f);
                break;
            }
            case Cosa::fiamma: figure_.push_back({&im("fiamma." + std::to_string(m.tempo / 5 % 12)), c.p, 0.006f, Figura::accesa}); break;
            case Cosa::vapore: figure_.push_back({&im("vapore." + std::to_string(m.tempo / 5 % 16)), c.p, 0.0085f, Figura::meta, 0, 0, 0, 6}); break;
            case Cosa::tubo: break;
            case Cosa::arredo:
                if (c.nome == "cavo" || c.nome == "boa" || c.nome == "idrovora") {      // il capo che frizza, il lume della boa, il volano che gira
                    const auto q = std::find_if(m.cavi.begin(), m.cavi.end(), [&](const Mondo::Cavo& k) { return &m.cose[static_cast<std::size_t>(k.cosa)] == &c; });
                    const int fase = q != m.cavi.end() ? q->tempo : 0;
                    const bool frizza = fase > Mondo::AVVISO && fase < Mondo::SCARICA + 8, lume = m.tempo / 40 % 3 == 0, altra = c.nome == "cavo" ? frizza && m.tempo / 4 % 2 : c.nome == "boa" ? lume : m.aspira() && m.tempo / 5 % 2;
                    const Punto su{posto.x, posto.y, posto.z + (c.nome == "boa" ? 0.012f * std::sin(static_cast<float>(m.tempo) * 0.035f + c.p.x) : 0.0f)};
                    figure_.push_back({&arredo(altra ? c.nome + "_b" : c.nome, c.p, c.ang), su, FIGURA, Figura::piena, 0, 0, 0, frizza ? 14 : 0});
                    if (frizza) alone({su.x, su.y, std::max(su.z, m.livello) + 0.10f}, 6, 1.1f + 0.3f * std::sin(static_cast<float>(m.tempo) * 0.9f)), lampi_.push_back({{su.x, su.y, m.livello + 0.3f}, 3.2f, fase >= Mondo::SCARICA ? 34 : 8 + m.tempo % 7});
                    if (c.nome == "boa" && lume) alone({su.x, su.y, su.z + 0.78f}, 8, 0.8f, 0.05f);
                    break;
                }
                if (c.nome == "locomotiva" || c.nome == "vagone" || c.nome == "pianale") {      // le bielle girano con la strada; il fanale illumina i binari davanti
                    const float strada = std::abs(std::cos(c.ang)) > 0.5f ? c.p.x : c.p.y, dx = std::cos(c.ang), dy = std::sin(c.ang);
                    const bool prima = c.nome == "locomotiva";
                    figure_.push_back({&arredo(prima && static_cast<int>(std::floor(strada * 5.0f)) % 2 ? "locomotiva_b" : c.nome, c.p, c.ang), {posto.x, posto.y, posto.z + 0.006f * std::sin(strada * 6.3f)}, FIGURA, Figura::piena, 0, 0, 0, prima ? 6 : 2});
                    if (prima) alone({c.p.x + dx * 0.47f, c.p.y + dy * 0.47f, c.p.z + 0.62f}, 0, 1.5f, 0.08f), lampi_.push_back({{c.p.x + dx * 1.6f, c.p.y + dy * 1.6f, c.p.z + 0.5f}, 4.2f, 22}), lampi_.push_back({{c.p.x - dx * 0.4f, c.p.y - dy * 0.4f, c.p.z + 0.6f}, 2.2f, 14 + m.tempo % 5});
                    break;
                }
                if (c.nome == "semaforo") {                 // verde: si passa. Rosso che lampeggia: arriva il treno. Senza corrente è spento
                    const bool arriva = std::any_of(m.linee.begin(), m.linee.end(), [&](const Mondo::Linea& l) { return l.stato != Mondo::Linea::attesa && std::hypot(c.p.x - l.punto(std::clamp(l.su(c.p), l.da, l.a)).x, c.p.y - l.punto(std::clamp(l.su(c.p), l.da, l.a)).y) < 3.5f; }), lampo = m.tempo / 18 % 2;
                    const char* come = !m.corrente || (arriva && !lampo) ? "semaforo" : arriva ? "semaforo_b" : "semaforo_c";
                    figure_.push_back({&arredo(come, c.p, c.ang), posto, FIGURA, Figura::piena, 0, 0, 0, 2});
                    const Punto lume{c.p.x + std::cos(c.ang) * 0.09f, c.p.y + std::sin(c.ang) * 0.09f, c.p.z + (arriva ? 1.02f : 0.84f)};
                    if (m.corrente && arriva && lampo) alone(lume, 8, 0.9f, 0.05f), lampi_.push_back({lume, 2.6f, 9});
                    else if (m.corrente && !arriva) alone(lume, 5, 0.45f, 0.05f);
                    break;
                }
                if (c.nome == "branda" && std::any_of(m.guardie.begin(), m.guardie.end(), [&](const Guardia& a) { return m.a_letto(a) && a.turno.cosa == static_cast<int>(n); })) break;      // la disegna chi ci dorme
                {
                    std::string come = c.nome;
                    if (c.nome == "tavola") {               // chi si è seduto porta con sé la sua sedia
                        bool una = false, altra = false;
                        for (const Guardia& a : m.guardie) if (a.viva() && a.turno.seduto() && a.turno.cosa == static_cast<int>(n)) (std::cos(c.ang) * (a.p.y - c.p.y) - std::sin(c.ang) * (a.p.x - c.p.x) > 0 ? una : altra) = true;
                        if (una || altra) come = una && altra ? "tavola0" : una ? "tavola2" : "tavola1";
                    }
                    const int regge = c.fatta ? tiene(*c.fatta) : 0, stadio = c.danno <= 0 || regge <= 0 ? 0 : 3 * c.danno >= 2 * regge ? 2 : 4 * c.danno >= regge ? 1 : 0;
                    const int luce = c.rotta ? -12 : static_cast<int>(n) == sotto_mano ? 5 : 0;
                    if (c.nome == "lampadario") if (const Corpo* b = m.corpo_di(c); b && (!b->dorme || c.rotta)) {      // dondola, o sta cadendo
                        const Punto o = b->centro();
                        figure_.push_back({&solidi_.figura(c.nome, posa(b->q, std::atan2(cam.p.y - o.y, cam.p.x - o.x)), static_cast<int>(n)), {o.x, o.y, b->sotto()}, FIGURA, Figura::piena, 0, 0, 0, luce, c.rotta});
                        break;
                    }
                    if (const Immagine* q = girato(c, static_cast<int>(n), stadio, false)) { figure_.push_back({q, posto, FIGURA, Figura::piena, 0, 0, 0, luce, c.rotta}); break; }
                    figure_.push_back({stadio ? &rovinato(come, c.p, c.ang, stadio, static_cast<int>(n)) : &arredo(come, c.p, c.ang), posto, FIGURA, Figura::piena, 0, 0, 0, luce, c.rotta}); break;
                }
        }
    }
    for (const Bomba& b : m.bombe) {                        // in aria gira su se stessa, a terra rotola e si ferma
        if (b.fiala) {                                      // gira in aria e lascia una scia di vapore
            const int v = static_cast<int>(static_cast<float>(b.da) * 0.42f) % 16;
            if (b.lanterna) {                               // la fiamma dentro il vetro si vede arrivare
                figure_.push_back({&im("oggetto.lanterna." + std::to_string(v)), {b.p.x, b.p.y, b.p.z - 0.10f}, FIGURA * 1.1f, Figura::piena, 0, 0, 0, 18});
                alone(b.p, 0, 0.85f, -0.05f), lampi_.push_back({b.p, 2.8f, 16});
                continue;
            }
            figure_.push_back({&im("oggetto.siero." + std::to_string(v)), {b.p.x, b.p.y, b.p.z - 0.08f}, FIGURA * 1.15f, Figura::piena, 0, 0, 0, 16});
            alone(b.p, 5, 0.75f, -0.05f);
            continue;
        }
        if (b.ferma) figure_.push_back({&arredo("granata", b.p, b.ang), b.p, FIGURA * 0.62f, Figura::piena, 0, 0, 0, 8});
        else {
            const int v = (static_cast<int>(std::floor(b.ang / (PI / 8.0f))) % 16 + 16) % 16;       // si può lanciare anche verso angoli negativi
            figure_.push_back({&im("oggetto.granata_volo." + std::to_string(v)), {b.p.x, b.p.y, b.p.z - 0.10f}, FIGURA * 0.62f, Figura::piena, 0, 0, 0, 8});
        }
        const int ritmo = b.miccia > 70 ? 14 : b.miccia > 30 ? 8 : 4;                       // lampeggia sempre piu' in fretta
        if (b.miccia / (ritmo / 2) % 2) alone({b.p.x, b.p.y, b.p.z + 0.10f}, b.nemica ? 8 : 7, 0.55f, 0.05f);
    }
    for (std::size_t i = 0; i < m.guardie.size(); ++i) {
        const Guardia& a = m.guardie[i];
        const Punto dove = media(i + 1, a.p);
        const int v = vista_di(a.ang, dove, cam.p, 16);
        const std::string gesto = figura_faccenda(m, i);
        const Aspetto_nemico f = gesto.empty() ? figura_nemico(a, i, classica, v) : Aspetto_nemico{gesto};
        const Immagine* quadro = nullptr;
        if (f.vecchia) quadro = ris_.trova(f.nome + "." + std::to_string(vista_di(a.ang, dove, cam.p, 8)));      // le viste del 1992 sono otto; i gesti frontali non hanno numero
        else quadro = ris_.trova(f.nome + "." + std::to_string(v));
        if (!quadro) quadro = &im(f.vecchia ? f.nome : f.nome + "." + std::to_string(vista_di(a.ang, dove, cam.p, 8) * 2));       // i gesti brevi hanno un angolo sì e uno no
        figure_.push_back({quadro, dove, FIGURA * (f.vecchia || m.a_letto(a) ? 1.0f : STATURA[static_cast<std::size_t>(a.tipo)]), Figura::piena, 0, 0, 0, a.arso ? -20 : a.brucia > 0 ? 14 : a.da_sparo < 5 ? 12 : 0});
        if (a.viva() && !gesto.empty() && (a.turno.fa == Faccenda::fuma || a.turno.fa == Faccenda::riaccende)) {      // la brace che si ravviva, il fumo che sale; il cerino
            const bool cerino = a.turno.fa == Faccenda::riaccende, tira = gesto.ends_with("1");
            const float k = STATURA[static_cast<std::size_t>(a.tipo)], w = a.ang + (cerino ? 0.25f : tira ? 0.30f : 0.80f), l = cerino ? 0.24f : tira ? 0.17f : 0.19f;
            const Punto b{dove.x + std::cos(w) * l, dove.y + std::sin(w) * l, dove.z + (cerino ? 0.80f : tira ? 0.74f : 0.46f) * k};
            alone(b, cerino ? 0 : 8, cerino ? 0.9f : tira ? 0.34f : 0.16f, 0.05f);
            if (cerino) lampi_.push_back({b, 2.4f, 14 + m.tempo % 4});
            else for (int j = 0; j < 3; ++j) {
                const float u = std::fmod(static_cast<float>(m.tempo + static_cast<int>(i) * 37) * 0.007f + static_cast<float>(j) * 0.333f, 1.0f);
                figure_.push_back({&im("nube." + std::to_string(j % 2) + "." + std::to_string(std::min(7, 2 + static_cast<int>(u * 6)))), {b.x + 0.03f * std::sin(u * 7 + static_cast<float>(j)), b.y, b.z + 0.03f + 0.42f * u}, 0.0008f + 0.0016f * u, Figura::meta});
            }
        }
        if (a.brucia > 0) {                                 // le fiamme addosso: basse, alte, e davanti a chi guarda
            const float dx = cam.p.x - dove.x, dy = cam.p.y - dove.y, d = std::max(0.3f, std::hypot(dx, dy));
            for (int j = 0; j < 3; ++j) {
                const float lato = (static_cast<float>(j) - 1.0f) * 0.12f;
                figure_.push_back({&im("fuoco." + std::to_string((i + static_cast<std::size_t>(j)) % 3) + "." + std::to_string((m.tempo / 4 + j * 3) % 10)), {dove.x + dx / d * 0.09f - dy / d * lato, dove.y + dy / d * 0.09f + dx / d * lato, dove.z + (j == 1 ? 0.30f : 0.06f)}, 0.0052f, Figura::accesa});
            }
            alone({dove.x, dove.y, dove.z + 0.5f}, 0, 1.6f, 0.1f), lampi_.push_back({{dove.x, dove.y, dove.z + 0.6f}, 3.0f, 20 + m.tempo % 5});
        }
        if (a.abbagliato > 0 && a.viva())                   // chi non vede si riconosce: tre luci che gli girano attorno alla testa
            for (int j = 0; j < 3; ++j) {
                const float w = static_cast<float>(m.tempo) * 0.11f + static_cast<float>(j) * 2.094f;
                figure_.push_back({nullptr, {dove.x + std::cos(w) * 0.19f, dove.y + std::sin(w) * 0.19f, dove.z + 0.95f * STATURA[static_cast<std::size_t>(a.tipo)] + 0.02f * std::sin(w * 2)}, 0, Figura::accesa, ui_[j ? ambra : bianco], 0.022f, 0.022f});
            }
        if (a.fase == Fase::lancia && a.tempo < 36 && a.tempo / 5 % 2) {      // la granata alzata lampeggia: è l'avviso
            const float w = a.ang + 1.75f, k = STATURA[static_cast<std::size_t>(a.tipo)];
            alone({dove.x + std::cos(w) * 0.16f, dove.y + std::sin(w) * 0.16f, dove.z + 0.98f * k}, 8, 0.60f, 0.05f);
        }
        // chi porta qualcosa che conta lo mostra alla cintura
        if (a.viva() && (std::abs(a.p.x - cam.p.x) + std::abs(a.p.y - cam.p.y)) < 16.0f) {
            const Punto q = media(i + 1, a.p);
            // alla cintura, girata verso chi guarda: si deve riconoscere anche da lontano
            const float dx = cam.p.x - q.x, dy = cam.p.y - q.y, d = std::max(0.2f, std::hypot(dx, dy));
            // di profilo i fianchi sono stretti; da seduto la cintura è più in basso; di chi dorme pende dalla sponda della branda
            const bool letto = m.a_letto(a);
            const float fianco = letto ? 0.12f : 0.15f * (0.40f + 0.60f * std::abs(std::cos(std::atan2(dy, dx) - a.ang))), fuori = letto ? 0.24f : 0.14f, giu = letto ? 0.27f : a.turno.seduto() ? 0.12f : 0.0f;
            int lato = 0;
            for (const std::string& che : a.addosso) {
                const bool chiave = che.starts_with("chiave");
                if (!chiave && che != "mappa" && che != "modulo" && che != "siero" && che != "granata" && che != "dispaccio" && che != "combinazione") continue;
                const float l = lato++ % 2 ? -fianco : fianco;
                const Punto h{q.x + dx / d * fuori - dy / d * l, q.y + dy / d * fuori + dx / d * l, q.z + (chiave ? 0.38f : 0.40f) - giu};
                figure_.push_back({&arredo(che == "chiave_argento" ? "chiave_arg" : che, h, std::atan2(dy, dx)), h, FIGURA * (chiave ? 0.72f : 0.55f), Figura::piena, 0, 0, 0, 14});
                if (che != "granata") alone({h.x, h.y, h.z + 0.05f}, chiave ? (che == "chiave_oro" ? 7 : 6) : che == "dispaccio" || che == "combinazione" ? 7 : 5, chiave ? 0.42f : 0.30f, -0.03f);
            }
        }
        if (a.da_sparo < 4) {
            const Punto q{a.p.x + std::cos(a.ang) * 0.35f, a.p.y + std::sin(a.ang) * 0.35f, a.p.z + 0.66f};
            lampi_.push_back({q, 3.4f, 26 - a.da_sparo * 5});
            alone(q, 0, 0.9f, 0.05f);
        }
    }
    for (const Scoppio& q : scoppi_) {
        figure_.push_back({&im("boato." + std::to_string(std::min(15, q.da / 4))), {q.p.x, q.p.y, q.p.z - 0.3f}, 0.0125f, q.da < 44 ? Figura::accesa : Figura::meta});
        if (q.da < 26) alone(q.p, 0, 3.6f * (1.0f - static_cast<float>(q.da) / 30.0f), 0.3f), lampi_.push_back({q.p, 6.5f, 54 - 2 * q.da});
    }
    // dove arriva un colpo: lo sbuffo del suo materiale, sempre appena davanti a ciò che ha colpito
    for (const Sbuffo& q : sbuffi_) {
        const float dx = cam.p.x - q.p.x, dy = cam.p.y - q.p.y, dz = cam.p.z - q.p.z, d = std::max(0.25f, std::sqrt(dx * dx + dy * dy + dz * dz)), avanti = std::min(0.12f, d * 0.3f);
        const bool grosso = q.forza > 1.9f, acceso = q.che == Materia::ferro || q.che == Materia::fuso || q.che == Materia::vetro;
        const int quadro = std::min(7, q.da / (grosso ? 4 : 3));
        const float scala = (q.che == Materia::carne ? 0.0062f : 0.0070f) * std::clamp(0.55f + 0.45f * q.forza, 0.6f, 1.7f);
        const bool velata = quadro >= 5 && !acceso && q.che != Materia::carne;
        figure_.push_back({&im("urto." + std::string(nome(q.che)) + "." + std::to_string(quadro)), {q.p.x + dx / d * avanti, q.p.y + dy / d * avanti, q.p.z + dz / d * avanti}, scala, velata ? Figura::meta : acceso ? Figura::accesa : Figura::piena, 0, 0, 0, 6});
        if (acceso && q.da < 5) alone(q.p, q.che == Materia::vetro ? 1 : 0, 0.55f * q.forza, 0.14f);
    }
    for (std::size_t n = 0; n < m.grani.size(); ++n) {
        const Particella& p = m.grani[n];
        if ((p.tipo == Grana::scheggia || p.tipo == Grana::polvere) && static_cast<int>(p.forma) * 37 % 100 >= imp.detriti) continue;       // la forma resta la stessa finché vive: chi manca manca sempre
        const float eta = static_cast<float>(p.vita) / static_cast<float>(p.durata), grezza = static_cast<float>(p.forma) / 255.0f;
        const auto che = static_cast<std::size_t>(p.che);
        const bool ferma = p.v.x == 0 && p.v.y == 0 && p.v.z == 0;
        const float lontano = std::abs(p.p.x - cam.p.x) + std::abs(p.p.y - cam.p.y);
        Figura f;
        f.p = p.p;
        switch (p.tipo) {
            case Grana::scintilla:                          // un tratto: la testa bianca e la coda che si raffredda
                f.modo = Figura::accesa, f.colore = grani_[eta > 0.6f ? 7 : eta > 0.3f ? 0 : 4], f.largo = f.alto = 0.010f * std::min(1.0f, 0.2f + lontano * 0.6f);
                if (!ferma)
                    for (int k = 1; k < 4; ++k) {
                        Figura coda = f;
                        coda.p = {p.p.x - p.v.x * 0.35f * static_cast<float>(k), p.p.y - p.v.y * 0.35f * static_cast<float>(k), p.p.z - p.v.z * 0.35f * static_cast<float>(k)};
                        coda.colore = grani_[k == 1 && eta > 0.5f ? 0 : 4], coda.largo = coda.alto = f.largo * 0.75f;
                        figure_.push_back(coda);
                    }
                break;
            case Grana::scheggia:
                if (lontano < 9.0f) {                       // gira in aria, a terra resta com'è caduta
                    f.im = &im("pezzo." + std::string(nome(p.che)) + "." + std::to_string((p.forma + (ferma ? 0 : (p.durata - p.vita) / 3)) % 6));
                    f.scala = (0.0042f + 0.0040f * grezza) * std::min(1.0f, 0.3f + lontano), f.piu = 4;
                    if (p.vita < 12 && p.vita % 2) continue;
                } else f.colore = pezzi_[che], f.largo = 0.03f, f.alto = 0.02f;
                break;
            case Grana::polvere: f.modo = eta > 0.6f ? Figura::piena : Figura::meta, f.colore = pezzi_[che], f.largo = f.alto = (0.007f + 0.013f * grezza * (1 - eta)) * std::min(1.0f, 0.25f + lontano * 0.5f), f.piu = -4; break;
            case Grana::sangue: f.colore = grani_[2], f.largo = (0.007f + 0.012f * grezza) * std::min(1.0f, 0.3f + lontano * 0.6f), f.alto = f.largo * (ferma ? 1.0f : 1.0f + std::min(1.2f, std::abs(p.v.z) * 40.0f)), f.piu = 6; break;
            case Grana::goccia: f.colore = pezzi_[che], f.largo = 0.006f + 0.008f * grezza, f.alto = f.largo * (ferma ? 1.0f : 1.8f), f.piu = 8; break;
            case Grana::bossolo: {                           // esce accanto all'occhio: da vicino non deve diventare un mattone
                const float k = std::min(1.0f, std::hypot(p.p.x - cam.p.x, p.p.y - cam.p.y) / 0.9f) * (p.che == Materia::vino ? 1.5f : 1.0f);
                const bool dritto = !ferma && (p.durata - p.vita) / 4 % 2;
                f.colore = grani_[3], f.largo = (dritto ? 0.011f : 0.024f) * k, f.alto = (dritto ? 0.024f : 0.011f) * k, f.piu = 6;
                Figura luce = f;                            // il riflesso lungo il fianco
                luce.colore = grani_[7], luce.largo *= dritto ? 0.35f : 0.8f, luce.alto *= dritto ? 0.8f : 0.35f, luce.p.z += f.alto * 0.45f;
                figure_.push_back(f), f = luce;
                break;
            }
            case Grana::brace: f.modo = Figura::accesa, f.colore = grani_[eta > 0.6f ? 0 : 4], f.largo = f.alto = 0.010f + 0.010f * grezza * eta; break;
            case Grana::pioggia: f.modo = Figura::meta, f.colore = grani_[5], f.largo = 0.006f, f.alto = 0.16f; break;
            case Grana::veleno:                             // il vapore delle fiale: tre nuvole diverse che ribollono, più grandi man mano che si aprono
                if (lontano < 0.5f) continue;
                f.modo = Figura::meta, f.im = &im("veleno." + std::to_string(p.forma % 3) + "." + std::to_string(std::min(9, static_cast<int>((1 - eta) * 10.0f)))), f.scala = 0.0088f + 0.0050f * grezza, f.piu = 11;
                break;
            case Grana::vampa: {                            // il getto: nasce stretto e si allarga
                const int k = std::min(7, static_cast<int>((1 - eta) * 8.0f));
                f.modo = Figura::accesa, f.im = &im("lingua." + std::to_string(p.forma % 3) + "." + std::to_string(k)), f.scala = 0.0044f + 0.0092f * (1 - eta) + 0.0016f * grezza;
                if (lontano < 0.95f) continue;
                break;
            }
            case Grana::fumo: {
                const int k = std::min(7, static_cast<int>((1 - eta) * 8.0f));
                f.modo = Figura::meta, f.im = p.che == Materia::vapore ? &im("urto.vapore." + std::to_string(std::min(6, k))) : &im("nube." + std::to_string(p.forma % 2) + "." + std::to_string(k));
                f.scala = p.che == Materia::vapore ? 0.0050f + 0.0045f * (1 - eta) : 0.0085f + 0.0060f * grezza, f.piu = p.che == Materia::vapore ? 10 : 0;
                if (lontano < 0.7f) continue;               // un velo a un palmo dagli occhi coprirebbe tutto
                break;
            }
        }
        figure_.push_back(f);
    }
    for (const Tracciante& r : m.traccianti)
        for (int k = 0; k < 36; ++k) {
            const float u = (static_cast<float>(k) + 0.5f) / 36.0f;
            figure_.push_back({nullptr, {r.a.x + (r.b.x - r.a.x) * u, r.a.y + (r.b.y - r.a.y) * u, r.a.z + (r.b.z - r.a.z) * u}, 0, Figura::accesa, grani_[r.nemico ? 0 : 7], 0.010f, 0.008f});
        }
    for (const Volo& v : m.voli) {                          // ciò che è partito e non è ancora arrivato
        if (v.tipo == Volo::dardo) { figure_.push_back({&arredo("dardo", v.p, std::atan2(v.v.y, v.v.x) + PI / 2), {v.p.x, v.p.y, v.p.z - 0.02f}, FIGURA * 1.15f, Figura::piena, 0, 0, 0, 12}); continue; }
        const float forte = v.fermo ? std::min(1.0f, static_cast<float>(v.resta) / 90.0f) * (0.88f + 0.12f * std::sin(static_cast<float>(m.tempo) * 0.9f)) : std::min(1.0f, 0.15f + static_cast<float>(v.tempo) / 14.0f);       // appena partito non deve accecare chi l'ha sparato
        figure_.push_back({&im("razzo." + std::to_string(m.tempo / 2 % 4)), {v.p.x, v.p.y, v.p.z - 0.17f * forte}, 0.0072f * (0.45f + 0.55f * forte), Figura::accesa});
        alone(v.p, 8, 2.3f * forte, 0.10f), alone(v.p, 0, 0.9f * forte, 0.12f);
        lampi_.push_back({{v.p.x, v.p.y, v.p.z + 0.1f}, 6.2f * (0.35f + 0.65f * forte), static_cast<int>(34.0f * forte)});
    }
    // il fuoco a terra: più lingue secondo quanto è largo, e una luce che trema. Di luci se ne fanno poche, le più vicine
    std::vector<std::pair<float, const Fuoco*>> focolai;
    for (const Fuoco& q : m.fuochi) {
        const float vivo = std::min({1.0f, static_cast<float>(q.durata - q.vita) / 9.0f + 0.35f, static_cast<float>(q.vita) / 40.0f + 0.15f}), dx = q.p.x - cam.p.x, dy = q.p.y - cam.p.y;
        for (int j = 0; j < (q.raggio > 0.45f ? 4 : 3); ++j) {
            const float w = static_cast<float>(q.forma) * 0.7f + static_cast<float>(j) * 2.1f, l = j ? q.raggio * 0.58f : 0.0f, alta = (j ? 0.72f : 1.0f) * vivo * (0.8f + q.raggio * 0.7f);
            figure_.push_back({&im("fuoco." + std::to_string((q.forma + j) % 3) + "." + std::to_string((m.tempo / 5 + q.forma + j * 3) % 10)), {q.p.x + std::cos(w) * l, q.p.y + std::sin(w) * l, q.p.z}, 0.0052f * alta, Figura::accesa});
        }
        alone({q.p.x, q.p.y, q.p.z + 0.18f}, 0, 1.5f * vivo * (0.7f + q.raggio), 0.05f);
        focolai.push_back({dx * dx + dy * dy, &q});
    }
    std::sort(focolai.begin(), focolai.end());
    for (std::size_t i = 0; i < std::min<std::size_t>(5, focolai.size()); ++i) {
        const Fuoco& q = *focolai[i].second;
        lampi_.push_back({{q.p.x, q.p.y, q.p.z + 0.4f}, 2.6f + q.raggio, static_cast<int>(20.0f * std::min(1.0f, static_cast<float>(q.vita) / 50.0f + 0.2f)) + static_cast<int>(2.6f * std::sin(static_cast<float>(m.tempo) * 0.41f + static_cast<float>(q.forma)))});
    }
    const bool muta = g.arma().muta();
    if (g.da_sparo < (muta ? 2 : 4)) {                      // ogni arma rischiara la stanza a modo suo
        constexpr float ARRIVA[] = {0, 4.0f, 4.6f, 7.2f, 6.0f, 7.6f, 0, 4.8f, 5.4f};
        constexpr int FORTE[] = {0, 19, 22, 36, 28, 42, 0, 26, 30};
        static_assert(std::size(ARRIVA) == MODELLI + 1 && std::size(FORTE) == MODELLI + 1);
        const auto quale = static_cast<std::size_t>(g.arma().modello);
        if (ARRIVA[quale] > 0) lampi_.push_back({{cam.p.x + cs * 0.5f, cam.p.y + sn * 0.5f, cam.p.z}, muta ? 2.0f : ARRIVA[quale], (muta ? 8 : FORTE[quale]) - g.da_sparo * 5});
    }

    for (const Nube& n : m.nubi)                            // un barlume nel cuore del vapore: si trova anche al buio. Fin dove arriva lo dicono i banchi
        alone({n.p.x, n.p.y, n.p.z + 0.42f}, 5, 0.95f * std::min(1.0f, static_cast<float>(n.vita) / 60.0f), 0.0f);
    if (imp.lampi < 100) for (Lampo& l : lampi_) l.forza = l.forza * imp.lampi / 100;
    resa_.disegna(t, m.mappa(), cam, {m.corrente, m.leva, m.tempo, m.mappa().allagabile() ? m.livello : -9.0f, m.pompe, m.via_libera}, figure_, lampi_);
    if (in_mano && m.esito != Esito::persa) {
        if (imp.arma && !(g.cannocchiale() && g.ottica > 0.45f)) arma(t, m, fra);
        if (g.cannocchiale() && g.ottica > 0.45f) lente(t, m);
    }
}

// L'ingrandimento stringe il campo, non lo ritaglia: ciò che si vede nella lente è disegnato da capo, con tutti i suoi punti
float Scena::campo(const Giocatore& g) const {
    constexpr float G = PI / 180.0f;
    return 2.0f * std::atan(std::tan(static_cast<float>(imp.fov) * 0.5f * G) / g.zoom()) / G;
}

// Il tubo del cannocchiale: nero fuori, l'anello d'acciaio con la luce di sbieco, il bordo della lente che si spegne,
// e il reticolo tedesco: un palo a punta dal basso e due barre ai lati
void Scena::lente(Tela& t, const Mondo& m) const {
    const Giocatore& g = m.g;
    const float su = std::clamp((g.ottica - 0.45f) / 0.55f, 0.0f, 1.0f);
    const float botta = std::max(0.0f, 1.0f - static_cast<float>(g.da_sparo) / 11.0f);
    const int R = static_cast<int>(120.0f + 126.0f * su), cx = W / 2 + static_cast<int>(g.deriva * botta * 7.0f), cy = H / 2 + static_cast<int>((1 - su) * (1 - su) * 210.0f - botta * 10.0f);
    constexpr int ANELLO = 17;
    for (int y = 0; y < H; ++y) {
        std::uint8_t* q = t.riga(y);
        const int dy = y - cy;
        for (int x = 0; x < W; ++x) {
            const int dx = x - cx, d2 = dx * dx + dy * dy;
            if (d2 < (R - 26) * (R - 26)) continue;
            const float d = std::sqrt(static_cast<float>(d2));
            const int f = static_cast<int>(d) - R;
            if (f < 0) {                                    // tre fasce sempre più scure verso il bordo: gradini netti, non una sfumatura
                const int veli = f >= -5 ? 3 : f >= -13 ? 2 : 1;
                for (int k = 0; k < veli; ++k) q[x] = tab_.meta(q[x], ui_[nero]);
            } else if (f < ANELLO) {
                const float luce = (static_cast<float>(-dx) * 0.55f - static_cast<float>(dy) * 0.83f) / d;       // viene da sopra, a sinistra
                const float riga = f < 2 ? -0.9f : f < 5 ? 0.35f : f < 7 ? 1.0f : f < 12 ? 0.1f : f < 14 ? -0.4f : -0.8f;
                const float v = 0.34f + 0.40f * luce * (f < 5 ? -1.0f : 1.0f) + 0.22f * riga;
                q[x] = acciaio_[static_cast<std::size_t>(std::clamp(static_cast<int>(v * 8.0f), 0, 7))];
            } else q[x] = ui_[nero];
        }
    }
    // il riflesso del vetro: due archi sottili in alto a sinistra
    for (int k = 0; k < 2; ++k)
        for (int j = 0; j < 260; ++j) {
            const float w = PI + 0.42f + static_cast<float>(j) * (k ? 0.0016f : 0.0028f), r = static_cast<float>(R - 32 - k * 7);
            const int x = cx + static_cast<int>(std::cos(w) * r), y = cy + static_cast<int>(std::sin(w) * r);
            if (x >= 0 && y >= 0 && x < W && y < H) t.riga(y)[x] = tab_.meta(t.riga(y)[x], ui_[ciano]);
        }
    const bool colto = g.da_centro < 9;
    const std::uint8_t filo = ui_[nero], bordo = ui_[fumo], segno = colto ? ui_[g.parte == Parte::testa ? ambra : rosso] : filo;
    auto dentro = [&](int x, int y) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) < R * R; };
    auto barra = [&](int x0, int y0, int w, int h) {        // un filo chiaro da un lato lo stacca anche dal buio
        for (int y = y0 - 1; y <= y0 + h; ++y) for (int x = x0 - 1; x <= x0 + w; ++x) if (dentro(x, y)) t.pixel(x, y, x >= x0 && y >= y0 && x < x0 + w && y < y0 + h ? filo : bordo);
    };
    barra(cx - R, cy - 2, R - 74, 5), barra(cx + 74, cy - 2, R - 74, 5);
    for (int y = cy + 2; y < cy + R; ++y) {                 // il palo, con la punta sul bersaglio
        const int l = y < cy + 60 ? 0 : std::min(3, (y - cy - 60) / 4);       // sottile vicino al bersaglio: non deve coprirlo
        for (int x = cx - l - 1; x <= cx + l + 1; ++x) if (dentro(x, y)) t.pixel(x, y, std::abs(x - cx) <= l ? filo : bordo);
    }
    for (int k = 10; k < 74; ++k) t.pixel(cx - k, cy, filo), t.pixel(cx + k, cy, filo), t.pixel(cx - k, cy + 1, bordo), t.pixel(cx + k, cy + 1, bordo);
    t.rettangolo_pieno(cx - 1, cy - 1, 3, 3, segno), t.pixel(cx, cy, colto ? ui_[bianco] : ui_[rosso]);
    if (su < 1 || imp.quadro == 2) return;
    // sull'anello, in basso: l'ingrandimento e il fiato che resta
    char s[16];
    std::snprintf(s, sizeof s, "%.1f x", static_cast<double>(g.ingrandisce()));
    piccolo.disegna(t, W - 204, H - 104, s, ui_[osso], Allinea::destra, ui_[nero]);
    const int pieni = g.fiato * 24 / Giocatore::FIATO;
    for (int k = 0; k < 24; ++k) t.rettangolo_pieno(W - 276 + k * 3, H - 74, 2, 5, k < pieni ? ui_[g.affanno ? rosso : ciano] : ui_[fumo]);
    piccolo.disegna(t, W - 204, H - 88, g.affanno ? "SENZA FIATO" : "FIATO", ui_[g.affanno ? rosso : osso], Allinea::destra, ui_[nero]);
}

Abito Scena::abito(const Arma& a, const std::string& quadro) const {
    const Fattura f = fattura(a);
    Abito v{in_mano(a.modello), quadro, {}, finitura(a), f.veste, f.grana, imp.segni < 2 ? tacche(a) : 0};
    if (imp.segni > 0) v.veste.usura = 0;
    for (std::size_t k = 0; k < SEZIONI; ++k)               // le sezioni non di serie, poi i pezzi montati: sempre dal più lontano al più vicino
        if (const int q = in_opera(a, f, static_cast<Sezione>(k))) v.strati.push_back("sz." + v.arma + "." + std::to_string(indice(static_cast<Sezione>(k), q)));
    for (const Modulo q : {Modulo::canna, Modulo::silenziatore, Modulo::caricatore, Modulo::calcio, Modulo::mirino, Modulo::molla})
        if (a.ha(q)) v.strati.push_back("pz." + v.arma + "." + std::to_string(static_cast<int>(q)));
    return v;
}
// Nell'inventario e in bottega non basta il modello: si guarda quella che si ha, o che si compra
void Scena::ritratto(Tela& t, const Arma& a, int cx, int y, int largo, int alto, bool intera) const {
    if (a.c_e()) ritratto(t, abito(a, "ferma"), cx, y, largo, alto, intera);
}
void Scena::ritratto(Tela& t, const Abito& a, int cx, int y, int largo, int alto, bool intera, const std::uint8_t* tavola) const {
    const Immagine& q = ris_.vestita(a);
    const int w = intera ? q.w : q.rw[0], h = intera ? q.h : q.rh[0], x = std::max(cx - w / 2, cx - largo / 2), giu = std::max(0, alto - h);       // la mano esce dal bordo di sotto
    const std::vector<std::uint8_t>& p = intera ? q.pix : q.ridotta[0];
    for (int i = 0; i < std::min(w, largo); ++i)
        for (int j = 0; j < std::min(h, alto); ++j)
            if (const std::uint8_t e = p[static_cast<std::size_t>(i * h + j)]; e != VUOTO) t.pixel(x + i, y + giu + j, tavola ? tavola[e] : e);
}

void Scena::arma(Tela& t, const Mondo& m, float) {
    const Giocatore& g = m.g;
    const float vel = std::min(1.0f, std::hypot(g.vx, g.vy) * TIC / 5.0f) * static_cast<float>(imp.dondolio) / 100.0f * (1.0f - g.ottica), k = g.passo * PI / 1.15f;
    int x = static_cast<int>(std::sin(k) * 9.0f * vel), y = static_cast<int>(std::abs(std::cos(k)) * 7.0f * vel);
    y += static_cast<int>(g.scalino * 60.0f);
    if (g.ottica > 0) y += g.cannocchiale() ? static_cast<int>(g.ottica * g.ottica * 260.0f) : -static_cast<int>(g.ottica * 34.0f);      // alla guancia: si alza, o si fa da parte per la lente
    const float calcio = std::max(0.0f, 1.0f - static_cast<float>(g.da_sparo) / 9.0f);
    Lume l = resa_.luci().volume({g.p.x, g.p.y, g.p.z + 0.5f}, m.corrente);
    int liv = std::clamp(l.livello + 6 + (g.da_sparo < 4 ? 16 - g.da_sparo * 4 : 0), 14, 60), tinta = g.da_sparo < 4 ? 2 : l.tinta;
    const std::uint8_t* tavola = tab_.luce(resa_.smorza(tinta), liv);
    const Arma& mia = g.arma();
    const Scheda scheda_arma = g.mia();
    const std::string quale = in_mano(mia.modello), base = "arma." + quale + ".";
    // ogni arma ha i suoi quadri: ricarica, rinculo, e per il fucile e la rotante il giro dell'otturatore e delle canne
    constexpr int QUADRI[] = {1, 18, 24, 22, 24, 24, 24, 20, 24}, CICLO = 12;
    static_assert(std::size(QUADRI) == MODELLI + 1);
    std::string n = "ferma";
    if (g.ricarica > 0) {
        const int q = QUADRI[static_cast<std::size_t>(mia.modello)];
        n = "carica" + std::to_string(std::clamp(q - 1 - g.ricarica * q / std::max(1, g.durata), 0, q - 1));
    } else if (mia.modello == Modello::rotante) {
        const int passo = g.giri >= scheda_arma.avvio ? 1 : g.giri > 12 ? 2 : 4, q = g.giri > 0 ? m.tempo / passo % 4 : 0;
        if (q) n = "gira" + std::to_string(q);
    } else if (g.da_sparo < 6) {
        n = mia.modello == Modello::lanciafiamme ? (m.tempo / 2 % 2 ? "colpo0" : "colpo1") : g.da_sparo < 3 ? "colpo0" : "colpo1";
    } else if (mia.modello == Modello::fucile && g.da_sparo < scheda_arma.cadenza) {
        n = "ciclo" + std::to_string(std::clamp((g.da_sparo - 8) * CICLO / (scheda_arma.cadenza - 8), 0, CICLO - 1));
    } else if (mia.colpi == 0 && (mia.modello == Modello::balestra || mia.modello == Modello::segnalatore)) n = "vuota";       // corda a riposo, cane abbassato
    // dove esce il colpo: il silenziatore e la canna pesante spostano la volata
    const Immagine* bocca = nullptr;
    for (Modulo q : {Modulo::silenziatore, Modulo::canna}) if (!bocca && mia.ha(q)) bocca = ris_.trova("volata." + quale + "." + std::to_string(static_cast<int>(q)));
    if (const int q = mia.c_e() ? in_opera(mia, fattura(mia), Sezione::canna) : 0; q && !bocca) bocca = ris_.trova("volata." + quale + "." + std::to_string(9 + q));
    const Immagine &a = im(base + n), &volata = bocca ? *bocca : im("volata." + quale);
    // nel cambio la vecchia scende e la nuova sale
    const float giu = g.cambio > CAMBIO / 2 ? static_cast<float>(CAMBIO - g.cambio) / (CAMBIO * 0.5f) : static_cast<float>(g.cambio) / (CAMBIO * 0.5f);
    // con il coltello, la granata o un corpo per le mani l'arma si abbassa; la pistola resta in vista, le altre vogliono due mani
    const int gesto = g.lama > 0 ? g.lama : g.lancio, dura = g.lama > 0 ? LAMA : LANCIO;
    const float via = g.trascina >= 0 ? 1.0f : gesto > 0 ? std::min({1.0f, static_cast<float>(dura - gesto) / 7.0f, static_cast<float>(gesto) / 7.0f}) : 0.0f;
    const int fondo = g.trascina >= 0 || !mia.lesta() ? 330 : 90;
    x += W / 2, y += H + static_cast<int>(calcio * 5.0f * std::max(1.0f, scheda_arma.calcio)) + static_cast<int>(giu * giu * 320.0f + via * static_cast<float>(fondo));
    // la vampata: due istanti, il gas che esce e le lingue che si staccano; col silenziatore resta uno sbuffo grigio
    // l'ancora è presa ad arma ferma: nel rinculo la canna sale, e la vampa con lei
    auto cima = [](const Immagine& q) {                     // il mirino, cioè il punto più alto della figura, rispetto all'appoggio
        long somma = 0, quanti = 0;
        for (int i = 0; i < q.w; ++i)
            for (int j = 0; j < std::min(4, q.h); ++j) if (q.pix[static_cast<std::size_t>(i * q.h + j)] != VUOTO) somma += i, ++quanti;
        return std::pair<int, int>{quanti ? static_cast<int>(somma / quanti) - q.ax : 0, -q.ay};
    };
    const auto ferma = cima(im(base + "ferma")), ora = g.da_sparo < 6 && g.ricarica == 0 ? cima(a) : ferma;
    const int bx = x + volata.ax + ora.first - ferma.first, by = y - volata.ay + ora.second - ferma.second;
    const bool muta = mia.muta(), getto = mia.modello == Modello::lanciafiamme;
    if (getto && g.ricarica == 0 && g.trascina < 0 && mia.colpi > 0) {                  // la fiammella d'innesco, sempre accesa
        const Immagine& q = im("innesco." + std::to_string(m.tempo / 4 % 6));
        Resa::immagine(t, q, bx - 20 - q.ax, by - 17 - q.ay, 1, nullptr);
    }
    if (g.da_sparo < (getto ? 5 : 4) && g.cambio == 0 && !muta && mia.c_e()) {
        const Immagine& fiamma = getto ? im("getto." + std::to_string(m.tempo / 8 % 3) + "." + std::to_string(m.tempo / 2 % 4)) : im("vampa." + quale + "." + std::to_string(g.sparati * 7 / 3 % 3) + "." + (g.da_sparo < 2 ? "0" : "1"));
        const Immagine& luce = resa_.alone(0);
        for (int j = 0; j < luce.h; ++j)                    // l'alone sull'aria attorno alla volata, raddoppiato
            for (int i = 0; i < luce.w; ++i)
                if (const std::uint8_t e = luce.pix[static_cast<std::size_t>(i * luce.h + j)]; e != VUOTO)
                    for (int q = 0; q < 4; ++q) {
                        const int px = bx + (i - luce.ax) * 2 + q % 2, py = by + (j - luce.ay) * 2 + q / 2;
                        if (px >= 0 && py >= 0 && px < W && py < H) t.riga(py)[px] = tab_.somma(t.riga(py)[px], e);
                    }
        Resa::immagine(t, fiamma, bx - fiamma.ax, by - fiamma.ay, 1, nullptr);
    } else if (g.da_sparo < 14 && g.cambio == 0 && mia.c_e() && mia.modello != Modello::balestra) {                                        // poi resta il fumo dello sparo
        const Immagine& sbuffo = im("nube." + std::to_string(g.sparati % 2) + "." + std::to_string(std::min(7, 1 + g.da_sparo / 2)));
        velo(t, sbuffo, bx - sbuffo.ax + g.sparati % 3 * 3 - 3, by - sbuffo.ay - g.da_sparo * 2);
    }
    if (calore_ > 0.45f && g.da_sparo > 10 && g.cambio == 0 && mia.c_e()) {                             // la canna calda fuma finché non si raffredda
        const Immagine& filo = im("filo." + std::to_string(m.tempo / 6 % 10));
        velo(t, filo, bx - filo.ax, by - filo.ay + 4);
    }
    const Immagine& tutta = ris_.vestita(abito(mia, n));
    Resa::immagine(t, tutta, x - tutta.ax, y - tutta.ay, 1, tavola);
    if (getto && g.ricarica == 0) {                         // la lancetta del manometro dice quanta miscela resta
        const Immagine& perno = im("ago." + quale);
        const float w = -2.1f + 4.2f * static_cast<float>(mia.colpi) / static_cast<float>(std::max(1, scheda_arma.caricatore)) + 0.05f * std::sin(static_cast<float>(m.tempo) * 0.7f) * (g.da_sparo < 6 ? 1.0f : 0.2f);
        const int cx = x + perno.ax + ora.first - ferma.first, cy = y - perno.ay + ora.second - ferma.second;
        for (int u = -3; u <= 24; ++u)
            for (int s = 0; s < 2; ++s) t.pixel(cx + static_cast<int>(std::lround(std::sin(w) * static_cast<float>(u) * 0.5f + std::cos(w) * static_cast<float>(s))), cy - static_cast<int>(std::lround(std::cos(w) * static_cast<float>(u) * 0.5f - std::sin(w) * static_cast<float>(s))), tavola[ui_[u < 18 ? rosso : inchiostro]]);
        t.rettangolo_pieno(cx - 2, cy - 2, 5, 5, tavola[ui_[fumo]]), t.pixel(cx - 1, cy - 1, tavola[ui_[osso]]);
    }
    if (gesto > 0) {
        constexpr int GESTO = 12;
        const Immagine& mano = im((g.lama > 0 ? "arma.coltello.taglio" : "arma.granata.lancia") + std::to_string(std::clamp((dura - gesto) * GESTO / dura, 0, GESTO - 1)));
        const int px = W / 2 + static_cast<int>(std::sin(k) * 5.0f * vel);
        Resa::immagine(t, mano, px - mano.ax, H - mano.ay, 1, tavola);
    }
}

void Scena::velo(Tela& t, const Immagine& im, int x, int y) const {
    for (int i = std::max(0, -x); i < std::min(im.w, W - x); ++i) {
        const std::uint8_t* c = im.pix.data() + static_cast<std::ptrdiff_t>(i) * im.h;
        for (int j = std::max(0, -y); j < std::min(im.h, H - y); ++j)
            if (c[j] != VUOTO) { std::uint8_t& q = t.riga(y + j)[x + i]; q = tab_.meta(q, c[j]); }
    }
}

// Ciò che succede vicino al mirino: la finestra della ricarica, dove è andato il colpo, da che parte è caduta una granata
void Scena::gesti(Tela& t, const Mondo& m) const {
    const Giocatore& g = m.g;
    const int cx = W / 2, cy = H / 2;
    if (g.ricarica > 0) {
        const int w = 132, x = cx - w / 2, y = cy + 40;
        const float u = 1.0f - static_cast<float>(g.ricarica) / static_cast<float>(std::max(1, g.durata)), f = g.mia().finestra;
        const std::uint8_t c = g.tentata == 1 ? ui_[verde] : g.tentata == 2 ? ui_[rosso] : ui_[bianco];
        targa(t, x - 5, y - 5, w + 10, 16);
        t.rettangolo_pieno(x, y, w, 6, ui_[fumo]);
        t.rettangolo_pieno(x, y, static_cast<int>(u * static_cast<float>(w)), 6, g.tentata ? c : ui_[grigio]);
        t.rettangolo_pieno(x + static_cast<int>(f * static_cast<float>(w)), y, static_cast<int>(g.mia().larga * static_cast<float>(w)), 6, g.tentata == 0 ? ui_[ambra] : g.tentata == 1 ? ui_[verde] : ui_[grigio]);
        t.rettangolo_pieno(x + static_cast<int>(u * static_cast<float>(w)) - 1, y - 3, 3, 12, c);
        if (g.tentata == 2 && g.intoppo > 0) piccolo.disegna(t, cx, y + 16, "INCEPPATA", ui_[rosso], Allinea::centro);
        else if (g.tentata == 0 && u > f - 0.12f && u < f + g.mia().larga) piccolo.disegna(t, cx, y + 16, legenda.segno("R", col_pad), ui_[ambra], Allinea::centro);
    }
    if (imp.centro && g.da_centro < 42 && g.parte != Parte::corpo) {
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
    const Arma& mia = g.arma();
    const Scheda sch = g.mia();
    if (imp.quadro < 2) {
    // salute a sinistra, colpi a destra
    targa(t, 16, H - 60, 168, 44);
    const std::uint8_t cs = g.salute > 50 ? ui_[bianco] : g.salute > 25 ? ui_[ambra] : ui_[rosso];
    grande.disegna(t, 28, H - 50, std::to_string(g.salute), cs, Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, 96, H - 50, "SALUTE", ui_[osso]);
    for (int k = 0; k < 20; ++k) t.rettangolo_pieno(96 + k * 4, H - 36, 3, 8, k * 5 < g.salute ? cs : ui_[fumo]);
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
    if (imp.quadro < 1) {
    // il nome dell'arma e le tre che si portano
    targa(t, W - 200, H - 84, 184, 22);
    piccolo.disegna(t, W - 188, H - 77, nome(mia), colore(mia.rarita));
    for (int k = 0; k < 3; ++k) {
        const Arma& a = g.armi[static_cast<std::size_t>(k)];
        const int x = W - 66 + k * 15;
        if (k == g.mano) t.rettangolo_pieno(x - 3, H - 80, 11, 13, ui_[fumo]);
        piccolo.disegna(t, x, H - 77, std::to_string(k + 1), a.c_e() ? colore(a.rarita) : ui_[fumo]);
    }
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
    if (imp.quadro < 1) {
    // quanto si è visibili
    targa(t, 16, H - 84, 168, 18);
    piccolo.disegna(t, 28, H - 78, "LUCE", ui_[osso]);
    const int luce = static_cast<int>(m.esposizione() * 20.0f + 0.5f);
    for (int k = 0; k < 20; ++k) t.rettangolo_pieno(96 + k * 4, H - 78, 3, 6, k < luce ? ui_[ambra] : ui_[fumo]);
    if (g.basso) piccolo.disegna(t, 60, H - 78, "BASSO", ui_[ciano]);
    tasche(t, m);
    }
    }
    if (m.esito == Esito::in_corso && imp.punti) avvisi(t);

    if (mirino && m.esito == Esito::in_corso && !(g.cannocchiale() && g.ottica > 0.45f)) {
        const float vel = std::hypot(g.vx, g.vy) * TIC;
        const int a = 5 + static_cast<int>((sch.cono + sch.apre * g.rinculo * g.rinculo + sch.moto * vel) * (g.basso ? 0.6f : 1.0f) * (g.siero > 0 ? 0.6f : 1.0f) * g.ferma() * resa_.focale(campo(g)) * static_cast<float>(imp.mirino_vivo));
        segno_mirino(t, imp, W / 2, H / 2, a, g.da_centro < 9 ? ui_[g.parte == Parte::testa ? ambra : g.parte == Parte::corpo ? rosso : ciano] : tinta_mirino(imp));
    }
    if (m.esito == Esito::in_corso && imp.indole) indole(t, m);
    if (m.esito == Esito::in_corso) gesti(t, m), incarico(t, m), conto_alla_rovescia(t, m);
    // da dove arriva il colpo
    if (g.da_ferita < 60 && m.esito == Esito::in_corso) {
        const float a = g.ferita_da - g.ang;
        for (int k = -16; k <= 16; ++k)
            for (int r = 118; r < 128 - std::abs(k) / 3; ++r) {
                const float b = a + static_cast<float>(k) * 0.016f;
                t.pixel(W / 2 + static_cast<int>(std::sin(b) * static_cast<float>(r)), H / 2 - static_cast<int>(std::cos(b) * static_cast<float>(r)), ui_[rosso]);
            }
        if (g.da_ferita < 14 && imp.ferita) {
            const int s = 14 - g.da_ferita;
            for (int y = 0; y < H; ++y) {
                std::uint8_t* r = t.riga(y);
                const int bordo = s * 2 + (y * 7 % 5);
                for (int x = 0; x < W; ++x)
                    if (x < bordo || x >= W - bordo || y < s || y >= H - s) r[x] = tab_.meta(r[x], ui_[rosso]);
            }
        }
    }
    // chi ha un nome ha anche una barra: il comandante quando lo si affronta, l'ufficiale che ritorna quando lo si vede
    for (const Guardia& a : m.guardie) {
        if (a.chi.empty() || !a.viva() || !a.allertata || m.esito != Esito::in_corso) continue;
        const bool grosso = capo(a.tipo);
        if (!grosso && a.da_vista > 6 * TIC) continue;
        const int w = grosso ? 380 : 220, x = W / 2 - w / 2, y = 70, pieni = std::clamp((w - 8) * a.vita / std::max(1, a.massima), 1, w - 8);
        targa(t, x, y, w, 30);
        medio.disegna(t, W / 2, y + 3, a.chi, ui_[grosso ? bianco : osso], Allinea::centro, ui_[nero]);
        t.rettangolo_pieno(x + 4, y + 21, w - 8, 5, ui_[nero]), t.rettangolo_pieno(x + 4, y + 21, pieni, 5, ui_[a.fase == Fase::ricarica && grosso ? ambra : rosso]);      // dorata quando e' scoperto
        if (grosso) for (int k = 1; k < 3; ++k) t.rettangolo_pieno(x + 4 + (w - 8) * k / 3, y + 21, 1, 5, ui_[bianco]);
        break;
    }
    const bool alle_spalle = m.preda() >= 0 && g.lama == 0;
    const char* invito = alle_spalle ? "V  Elimina in silenzio" : g.trascina >= 0 ? "X  Lascia il corpo" : g.tiene >= 0 ? (m.carico() <= 15 ? "X  Posa    SPARA  Scaglia" : "X  Lascia    SPARA  Spingi via") : m.davanti() == Uso::leva ? "E  Apri la saracinesca" : m.davanti() == Uso::quadro ? (m.corrente ? "E  Stacca la corrente" : "E  Riattacca la corrente") : m.davanti() == Uso::pompa ? (m.pompe ? "E  Ferma le pompe: l'acqua sale" : "E  Accendi le pompe: l'acqua scende") : m.davanti() == Uso::segnale ? (m.via_libera ? "E  Chiudi la linea: i treni si fermano" : "E  Dai via libera: arriva un treno") : m.davanti() == Uso::uscita ? "E  Sali sul montacarichi"
                         : m.davanti() == Uso::saracinesca ? (m.mappa().sale.empty() ? "Chiusa. La leva è sul ballatoio, accanto all'altoforno" : "Saracinesca chiusa. Cerca la leva")
                         : m.davanti() == Uso::porta ? (m.serratura() == Serra::oro ? "Serve la chiave d'oro" : m.serratura() == Serra::argento ? "Serve la chiave d'argento" : m.serratura() == Serra::magnete ? "Porta magnetica. Stacca la corrente al quadro" : "E  Apri") : nullptr;
    if (!invito && m.vicina() < 0 && m.corpo() >= 0 && m.allarme == 0) invito = "X  Trascina il corpo";
    if (!invito && m.vicina() < 0 && g.tiene < 0) {         // gli arredi: prima quello che ci si fa, poi se si può prendere
        if (const int k = m.cosa_davanti(false); k >= 0) {
            constexpr const char* GESTI[] = {nullptr, "E  Rovescia", "E  Spegni", "E  Bevi", "E  Suona", "E  Butta giù", "E  Rimetti in piedi"};
            invito = GESTI[static_cast<std::size_t>(m.maneggio(m.cose[static_cast<std::size_t>(k)]))];
        } else if (const int p = m.cosa_davanti(true); p >= 0) {
            const Cosa& c = m.cose[static_cast<std::size_t>(p)];
            invito = peso(c.tipo == Cosa::barile ? "barile" : c.nome) <= 15 ? "X  Raccogli" : "X  Sposta";
        }
    }
    if (!invito && m.esito == Esito::in_corso) targhetta(t, m);
    if (invito && imp.inviti && m.esito == Esito::in_corso) {
        const std::string detto = legenda.frase(invito, col_pad);
        const int w = medio.misura(detto) + 24;
        targa(t, W / 2 - w / 2, H / 2 + 60, w, 28);
        medio.disegna(t, W / 2, H / 2 + 67, detto, ui_[bianco], Allinea::centro, ui_[nero]);
    }
    int fine = 0;                                           // fin dove arriva il messaggio
    if (imp.avvisi && da_messaggio_ < 320 && !messaggio_.empty()) {
        // un messaggio lungo va su due righe: il fatto in grande, il resto sotto in piccolo
        const auto taglio = medio.misura(messaggio_) > 520 ? messaggio_.find(". ") : std::string::npos;
        const std::string primo = messaggio_.substr(0, taglio), resto = taglio == std::string::npos ? "" : messaggio_.substr(taglio + 2);
        const bool stretto = medio.misura(primo) > W - 60;
        const int w = std::max((stretto ? piccolo : medio).misura(primo), resto.empty() ? 0 : piccolo.misura(resto)) + 28;
        const int libero = largo_incarico(m) + 24, cx = std::max(W / 2, std::min(libero + w / 2, W - 16 - w / 2));       // il riquadro dell'incarico, quando è aperto, sta a sinistra
        fine = cx + w / 2;
        targa(t, cx - w / 2, 34, w, resto.empty() ? 28 : 42);
        (stretto ? piccolo : medio).disegna(t, cx, stretto ? 44 : 41, primo, ui_[osso], Allinea::centro, ui_[nero]);
        if (!resto.empty()) piccolo.disegna(t, cx, 61, resto, ui_[grigio], Allinea::centro, ui_[nero]);
    }
    sottotitoli(t, m);
    if (m.allarme > 0 && m.tempo / 18 % 2 == 0) grande.disegna(t, W - 24, fine > W - 160 ? 82 : 24, "ALLARME", ui_[rosso], Allinea::destra, ui_[nero]);
}

}  // namespace officina
