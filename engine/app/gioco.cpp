// Officina: finestra, comandi, menu, suoni, scelta e preparazione del livello.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include "nucleo/carriera.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/incarichi.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"
#include "archivio.hpp"
#include "editor.hpp"
#include "mod.hpp"
#include "notte.hpp"
#include "piattaforma/audio.hpp"
#include "piattaforma/finestra.hpp"
#include "gesti.hpp"
#include "scena.hpp"
#include "segni.hpp"

using namespace officina;

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;

// Dove si gioca: una mappa disegnata a mano oppure un livello nuovo dal seme
struct Scelta {
    std::string mappa;                                      // vuota: si genera; una mappa di chi gioca è il percorso intero del file
    int seme = 1, grandezza = 2, quartiere = -1;
    Dosi dosi;                                              // quanto mettere di ogni cosa in un livello solo
    int incarico = -1;                                      // -1: lo decide il seme; 0 nessuno
    Incarico dono = Incarico::nessuno;                      // di livello in livello: ciò che si è fatto in quello prima
    std::shared_ptr<const Mappa> disegno;                   // ciò che l'editor sta facendo provare: vale più di tutto
    bool scuola = false;                                    // la prima notte: vale più della mappa e del seme
    bool casa = false;                                      // il Mulino: `disegno` è la sua pianta
    std::optional<Richiesta> piano;                         // un piano della notte: vale più del resto
    bool operator==(const Scelta&) const = default;
    bool mia() const { return !scuola && mappa.ends_with(".map"); }
    Incarico lavoro() const {                               // quello che si troverà, per dirlo già nell'attesa
        if (piano) return piano->incarico;
        if (disegno || scuola || !mappa.empty()) return Incarico::nessuno;
        return static_cast<Incarico>(incarico < 0 ? 1 + seme % (static_cast<int>(Incarico::QUANTI) - 1) : incarico);
    }
    Mappa prepara(const std::string& dati) const {
        if (disegno) return *disegno;
        if (piano) return genera(*piano);
        if (scuola) return Mappa::carica(dati + "/mappe/addestramento.map");
        if (mia()) return Mappa::carica(mappa);
        Richiesta r{static_cast<std::uint32_t>(seme), grandezza, quartiere};
        r.dosi = dosi, r.incarico = lavoro(), r.al_buio = dono == Incarico::centrale;
        return mappa.empty() ? genera(r) : Mappa::carica(dati + "/mappe/" + mappa + ".map");
    }
};
constexpr std::array<const char*, 3> LUOGHI{"", "fonderia", "quartieri"}, NOMI_LUOGHI{"Livello nuovo", "Fonderia", "Quartieri"}, MISURE{"piccolo", "medio", "grande"};
constexpr std::array<const char*, 6> NOMI_QUARTIERI{"a sorte", "castello", "bunker", "officine", "cisterne", "scalo"};
std::string nome_incarico(int k) { return k < 0 ? "a sorte" : k == 0 ? "nessuno" : mansione(static_cast<Incarico>(k)).titolo; }
struct Dose { const char* nome; int Dosi::*quale; const char* testo; };
constexpr std::array<Dose, 9> DOSI{{{"Nemici", &Dosi::nemici, "Quanti sono."}, {"Scelti e ufficiali", &Dosi::scelti, "Quanti di loro valgono di più."}, {"Cani", &Dosi::cani, "Quanti cani."}, {"Colpi", &Dosi::colpi, "Munizioni a terra."}, {"Cure", &Dosi::cure, "Cassette e pasti."},
                                   {"Tesori", &Dosi::tesori, "Valori, abiti e reperti."}, {"Casse", &Dosi::casse, "Casse di armi."}, {"Luci", &Dosi::luci, "Quante lampade sono accese."}, {"Serrature", &Dosi::serrature, "Quante porte chiuse prima dell'uscita."}}};
constexpr int SEME_MASSIMO = 999999999;
std::string scelta_in_breve(const Scelta& s) {              // quanto basta a rifare lo stesso livello
    if (s.casa) return "preparo il Mulino";
    if (s.scuola) return "preparo la prima notte";
    if (s.disegno) return "preparo una mappa dell'editor: " + s.disegno->titolo;
    if (s.piano) return "preparo un piano della notte: seme " + std::to_string(s.piano->seme) + ", grandezza " + std::to_string(s.piano->grandezza) + ", quartiere " + std::to_string(s.piano->quartiere) + ", grado " + std::to_string(s.piano->grado);
    if (!s.mappa.empty()) return "preparo la mappa " + std::filesystem::path(s.mappa).filename().string();
    return "preparo un livello: seme " + std::to_string(s.seme) + ", grandezza " + std::to_string(s.grandezza) + ", quartiere " + std::to_string(s.quartiere) + ", incarico " + std::to_string(s.incarico);
}

struct Opzioni {
    Scelta scelta;
    Impostazioni imp;
    std::string file;
    void leggi() {
        std::ifstream f(file, std::ios::binary);
        std::stringstream testo;
        testo << f.rdbuf();
        leggi_righe(testo.str(), [&](const std::string& n, const std::string& s) {
            if (n == "mia") { if (!s.empty()) scelta.mappa = cartella() + "/" + s + ".map"; return; }
            int v = 0;
            if (!numero(s, v) || imp.leggi(n, v)) return;   // una riga storta: resta il valore di serie, e si va avanti
            if (n == "luogo") scelta.mappa = LUOGHI[static_cast<std::size_t>(std::clamp(v, 0, 2))];
            if (n == "seme") scelta.seme = std::clamp(v, 1, SEME_MASSIMO);
            if (n == "grandezza") scelta.grandezza = std::clamp(v, 1, 3);
            if (n == "quartiere") scelta.quartiere = std::clamp(v, -1, Spedizione::QUARTIERI - 1);
            if (n == "incarico") scelta.incarico = std::clamp(v, -1, static_cast<int>(Incarico::QUANTI) - 1);
            if (n.size() == 2 && n[0] == 'd' && n[1] >= '0' && n[1] <= '8') scelta.dosi.*DOSI[static_cast<std::size_t>(n[1] - '0')].quale = std::clamp(v, 0, n[1] == '8' ? 4 : Dosi::MASSIMO);
        });
    }
    std::string cartella() const { return file.empty() ? "mappe" : file.substr(0, file.size() - 11) + "mappe"; }      // le mappe di chi gioca
    int luogo() const { return static_cast<int>(std::find(LUOGHI.begin(), LUOGHI.end(), scelta.mappa) - LUOGHI.begin()) % 3; }
    std::string scrivi() const {                            // il guaio, o niente
        if (file.empty()) return "";
        std::ostringstream f;
        imp.scrivi(f), f << "luogo " << luogo() << "\nseme " << scelta.seme << "\ngrandezza " << scelta.grandezza << "\nquartiere " << scelta.quartiere << "\nincarico " << scelta.incarico << "\n";
        for (std::size_t k = 0; k < DOSI.size(); ++k) f << "d" << k << " " << scelta.dosi.*DOSI[k].quale << "\n";
        if (scelta.mia() && std::filesystem::path(scelta.mappa).parent_path() == std::filesystem::path(cartella())) f << "mia " << std::filesystem::path(scelta.mappa).stem().string() << "\n";
        return scrivi_sicuro(file, f.str());
    }
};

// Le istantanee: in Immagini, cartella Officina; se il sistema non dice dov'è, nella cartella corrente
std::string cartella_foto() {
    const char* p = SDL_GetUserFolder(SDL_FOLDER_PICTURES);
    if (!p) return "";
    std::error_code e;
    std::filesystem::create_directories(std::string(p) + "Officina", e);
    return e ? "" : std::string(p) + "Officina/";
}

// Dove stanno i dati: accanto all'eseguibile, sopra di lui, dove li mette il pacchetto Debian, o nella cartella corrente
std::string trova_dati(int n, char** a) {
    if (n > 1 && a[1][0] != '-') return a[1];
    const char* base = SDL_GetBasePath();
    const std::string b = base ? base : "";
    for (const std::string& p : {b + "data", b + "../data", b + "../../data", b + "../share/officina/data", std::string("data")})
        if (std::filesystem::exists(p + "/mappe/fonderia.map")) return p;
    return "data";
}

// Come si chiama un tasto su questa tastiera: la stessa posizione è una Q o una A secondo il paese
std::string lettera(int codice) {
    const SDL_Keycode k = SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(codice), SDL_KMOD_NONE, false);
    if (k <= 32 || k >= 0x250 || k == 127 || (codice >= 84 && codice <= 99)) return "";
    return SDL_GetKeyName(k);
}
Schermo schermo(const Impostazioni& i) {
    Schermo s;
    s.intero = i.intero != 0, s.sincrono = i.sincrono != 0, s.monitor = i.monitor, s.grandezza = i.grandezza, s.riempi = i.riempi, s.pixel = i.pixel, s.righe = i.righe, s.limite = i.limite;
    s.luce = i.luce, s.contrasto = i.contrasto, s.colore = i.colore, s.gamma = i.gamma;
    return s;
}

class Gioco {
public:
    Gioco(const std::string& dati, Opzioni& o, Audio& a, int fili) : opz(o), scelta(o.scelta), mappa(scelta.prepara(dati)), scena(dati, mappa, fili), audio(a), mondo(mappa, 1, 7) {}

    void applica() {
        Impostazioni& i = opz.imp;
        i.aspetto = std::clamp(i.aspetto, 0, static_cast<int>(scena.aspetti().size()) - 1);
        if (scena.aspetto() != i.aspetto) scena.aspetto(i.aspetto);
        scena.imp = i, scena.legenda.aggiorna(i, lettera);
        auto cento = [](int v) { return static_cast<float>(v) / 100.0f; };
        audio.livelli({cento(i.tutto), 0.75f * cento(i.musica), cento(i.effetti), cento(i.ambiente), cento(i.voci), cento(i.menu), cento(i.larghezza), cento(i.eco)});
        mondo.ricarica_sola = i.sola != 0;
    }
    // Lo sfondo del menu: la sala più caratteristica, inquadrata con calma
    Mappa::Vista vetrina() const {
        if (!scelta.scuola && scelta.mappa == "fonderia") return {"", {8.6f, 13.4f, 0.55f}, -0.62f, 0.05f, true};
        for (const char* n : {"refettorio", "caldaia", "celle", "studio", "sala"})
            for (const Mappa::Vista& v : mappa.viste) if (v.nome == n) return v;
        return mappa.viste.empty() ? Mappa::Vista{"", mappa.partenza, mappa.partenza_ang, 0, true} : mappa.viste.front();
    }
    void riparti(const Corredo& corredo, const Spedizione* notte = nullptr) {      // con ciò che si aveva entrando, e con ciò che la notte ricorda
        seme = seme * 1664525u + 1013904223u;
        if (scelta.scuola) scuola.emplace(), mondo = scuola->riprende(mappa, seme);
        else mondo = Mondo(mappa, seme, opz.imp.nemici, corredo);
        da_capo(notte);
    }
    void riprendi() {                                       // la prima notte, dalla stanza in cui si è caduti
        seme = seme * 1664525u + 1013904223u;
        mondo = scuola->riprende(mappa, seme), da_capo(nullptr);
    }
    void da_capo(const Spedizione* notte) {
        mondo.ricarica_sola = opz.imp.sola != 0;
        if (notte) notte->prepara(mondo);
        else if (!scelta.scuola && scelta.mappa.empty() && !scelta.disegno && scelta.dono != Incarico::nessuno) mondo.frutta(scelta.dono);
        if (scelta.casa) mondo.casa = true;
        scena.dono = notte ? notte->dono() : scelta.dono, scena.segue = notte || (scelta.mappa.empty() && !scelta.disegno);
        scena.scuola = scuola ? &*scuola : nullptr;
        teso = 0, da_teso = 0;
        scena.nuova();
        passi = 0;
    }

    // Un evento del mondo diventa un suono: distanza, lato, muri in mezzo
    void suoni() {
        const Punto o = mondo.g.occhio();
        for (const Evento& e : mondo.eventi) {
            const float dx = e.p.x - o.x, dy = e.p.y - o.y, d = std::sqrt(dx * dx + dy * dy + (e.p.z - o.z) * (e.p.z - o.z));
            const float lato = d < 0.5f ? 0.0f : std::clamp((dy * std::cos(mondo.g.ang) - dx * std::sin(mondo.g.ang)) / d, -1.0f, 1.0f) * 0.8f;
            const bool coperto = d > 1.0f && !mondo.mappa().vede(o, {e.p.x, e.p.y, e.p.z + 0.5f});
            const float portata = e.suono == Suono::sparo_nemico || e.suono == Suono::scoppio || e.suono == Suono::frana || e.suono == Suono::fischietto || e.suono == Suono::saracinesca || e.suono == Suono::abbaio || e.suono == Suono::ordine || e.suono == Suono::grido || e.suono == Suono::schianto || e.suono == Suono::sveglia || e.suono == Suono::giri || e.suono == Suono::crollo || e.suono == Suono::morse || e.suono == Suono::motore || e.suono == Suono::innesco ? 9.0f : 4.0f;
            float v = e.forza * (d < 1.0f ? 1.0f : 1.0f / (1.0f + (d - 1.0f) * (d - 1.0f) / (portata * portata) + (d - 1.0f) / portata));
            if (coperto) v *= 0.6f;
            std::string n = nome(e.suono);
            float tono = 0.96f + 0.08f * static_cast<float>(std::rand() % 100) / 100.0f;
            switch (e.suono) {
                case Suono::passo: case Suono::passo_metallo: v *= 0.45f, n += std::to_string(std::rand() % 3); break;
                case Suono::passo_nemico: v *= 0.8f, n += std::to_string(std::rand() % 3); break;
                case Suono::colpo_muro: case Suono::colpo_metallo: v *= 0.6f, n += std::to_string(std::rand() % 3); break;
                case Suono::bossolo: v *= 1.4f, n += std::to_string(std::rand() % 2); break;
                case Suono::colpo_legno: v *= 0.7f, n += std::to_string(std::rand() % 3); break;
                case Suono::vetro: case Suono::coccio: v *= 0.9f, n += std::to_string(std::rand() % 2); break;
                case Suono::spruzzo: v *= 0.55f, n += std::to_string(std::rand() % 2); break;
                case Suono::sparo: case Suono::sparo_pistola: case Suono::sparo_fucile: case Suono::sparo_rotante: v *= 0.62f; break;
                case Suono::vuoto: case Suono::ricarica: case Suono::vittoria: case Suono::otturatore: case Suono::cassa: case Suono::raro0: case Suono::raro1: case Suono::raro2: case Suono::raro3: case Suono::raro4: case Suono::incarico: case Suono::mancato: case Suono::innesco: tono = 1; break;
                default: break;
            }
            // gli spari: ogni nemico con la sua arma, ogni esemplare con la sua voce, e da lontano la ripresa lontana
            const Arma& mia = mondo.g.arma();
            const bool proprio = d < 1.0f;
            if (e.suono == Suono::sparo_nemico) {
                const char* suo = "nemico_fucile";
                for (const Guardia& a : mondo.guardie) if (a.da_sparo == 0 && a.p.x == e.p.x && a.p.y == e.p.y) suo = arma_di(a.tipo);
                if (audio.c_e(suo)) n = suo;
            }
            if (proprio && (e.suono == Suono::smorzato || (e.suono >= Suono::sparo_pistola && e.suono <= Suono::sparo_rotante) || e.suono == Suono::sparo || e.suono == Suono::sparo_doppietta))
                tono = voce_arma(mia) * (0.99f + 0.02f * static_cast<float>(std::rand() % 100) / 100.0f);
            if (proprio && ((e.suono == Suono::ricarica && !audio.coperto("ricarica")) || (e.suono == Suono::otturatore && !audio.coperto("otturatore")))) continue;      // ci pensano le mani, gesto per gesto
            const float ovatta = coperto ? 0.85f : std::min(0.6f, d / 40.0f);
            if (e.suono == Suono::voce || e.suono == Suono::brusio || e.suono == Suono::russa || e.suono == Suono::tosse) {        // ognuno ha la sua voce, e non la cambia
                int chi = 0;
                float meglio = 9;
                for (std::size_t k = 0; k < mondo.guardie.size(); ++k) if (const float q = std::hypot(mondo.guardie[k].p.x - e.p.x, mondo.guardie[k].p.y - e.p.y); q < meglio) meglio = q, chi = static_cast<int>(k);
                const int suo = chi * 7 % 11;
                audio.voce(n + std::to_string((e.suono == Suono::voce ? std::rand() : chi) % (e.suono == Suono::voce ? 6 : e.suono == Suono::brusio ? 3 : 2)), v * 1.3f, lato, ovatta, 0.86f + 0.028f * static_cast<float>(suo));
                continue;
            }
            if (const std::string l = n + ".lontano"; !proprio && audio.c_e(l)) {
                const float w = std::max(std::clamp((d - 5.0f) / 11.0f, 0.0f, 1.0f), coperto ? 0.5f : 0.0f);
                audio.nel_mondo(l, v * std::sqrt(w), lato, ovatta * 0.7f, tono), v *= std::sqrt(1.0f - w);
            }
            audio.nel_mondo(n, v, lato, ovatta, tono);
        }
        // rumori continui: il più vicino di ogni specie
        float forno = 99, pioggia = 99, vent = 99;
        for (int y = 0; y < mappa.altezza(); ++y)
            for (int x = 0; x < mappa.larghezza(); ++x) {
                const Cella& c = mappa.at(x, y);
                const float d = std::hypot(static_cast<float>(x) + 0.5f - o.x, static_cast<float>(y) + 0.5f - o.y);
                if (c.colata || c.lato == Sup::forno || std::find(c.pelle.begin(), c.pelle.end(), Sup::forno) != c.pelle.end()) forno = std::min(forno, d);
                if (c.cielo && !c.muro) pioggia = std::min(pioggia, d);
                if (c.alto == Sup::ventola) vent = std::min(vent, d);
            }
        audio.continuo("forno", 0.55f / (1.0f + forno * forno / 14.0f));
        audio.continuo("pioggia", 0.40f / (1.0f + pioggia * pioggia / 9.0f));
        audio.continuo("ventola", mondo.corrente ? 0.28f / (1.0f + vent * vent / 9.0f) : 0.0f);
    }

    static const char* arma_di(Tipo t) { return t == Tipo::ss || t == Tipo::mutante ? "nemico_mitra" : t == Tipo::ufficiale ? "nemico_pistola" : "nemico_fucile"; }
    // Due esemplari dello stesso modello non hanno la stessa voce; una canna lunga la abbassa
    static float voce_arma(const Arma& a) { return (0.97f + 0.06f * static_cast<float>((a.seme * 2654435761u) >> 24) / 255.0f) * (a.ha(Modulo::canna) ? 0.95f : 1.0f); }
    void mani() {
        const Arma& a = mondo.g.arma();
        const float tono = voce_arma(a);
        mani_.tic(mondo.g, [&](const Gesto& q) {
            if (audio.coperto(&q >= gesti_otturatore().data() && &q < gesti_otturatore().data() + gesti_otturatore().size() ? "otturatore" : "ricarica")) return;
            const bool pesa = a.ha(Modulo::caricatore) && (std::string(q.suono) == "mec_sgancio" || std::string(q.suono) == "mec_innesto");
            audio.nel_mondo(q.suono, 0.55f * q.forza, 0.12f, 0, q.tono * tono * (pesa ? 0.88f : 1.0f));
        });
    }
    // Che stanza è: si guarda in otto direzioni e in alto, quattro volte al secondo
    void eco() {
        const Punto o = mondo.g.occhio();
        const Mappa& m = mondo.mappa();
        float somma = 0;
        int aperte = 0;
        for (int k = 0; k < 8; ++k) {
            const float a = static_cast<float>(k) * 0.785398f, x = std::cos(a), y = std::sin(a);
            float d = 0;
            while (d < 14.0f) {
                d += 0.5f;
                const int cx = static_cast<int>(o.x + x * d), cy = static_cast<int>(o.y + y * d);
                if (cx < 0 || cy < 0 || cx >= m.larghezza() || cy >= m.altezza() || m.at(cx, cy).muro) break;
                if (m.at(cx, cy).cielo) ++aperte;
            }
            somma += d;
        }
        const Cella& qui = m.at(std::clamp(static_cast<int>(o.x), 0, m.larghezza() - 1), std::clamp(static_cast<int>(o.y), 0, m.altezza() - 1));
        const float media = somma / 8.0f, alto = std::clamp(qui.c - qui.f, 0.8f, 3.0f), grande = media * std::sqrt(alto);
        const float fuori = qui.cielo ? 1.0f : std::min(1.0f, static_cast<float>(aperte) / 60.0f);
        audio.stanza(0.28f + 0.17f * grande, (0.20f + 0.012f * std::min(10.0f, grande)) * (1.0f - 0.75f * fuori), 0.30f + 0.25f * std::clamp(media / 8.0f, 0.0f, 1.0f));
    }

    // Quanto è tesa la scena, da 0 a 3: sale subito, scende con calma
    void musica() {
        int t = 0;
        bool comando = false;
        for (const Guardia& a : mondo.guardie) {
            if (!a.viva() || a.dorme) continue;
            if (capo(a.tipo) && a.allertata) comando = true, t = 3;
            if (a.allertata && a.da_vista < 6 * TIC) t = std::max(t, a.fase == Fase::mira || a.fase == Fase::spara || a.fase == Fase::dolore ? 3 : 2);
            else if (a.allertata || a.sospetto >= 40) t = std::max(t, 1);
        }
        if (mondo.allarme > 0) t = std::max(t, 1);
        if (mondo.g.salute < 25 && t == 2) t = 3;
        if (t >= teso) teso = t, da_teso = 0;
        else if (++da_teso > 5 * TIC) --teso, da_teso = 0;
        audio.musica(comando ? Brano::comando : mappa.palette == "castello" || mappa.palette == "quartieri" ? Brano::castello : mappa.palette == "bunker" ? Brano::bunker : mappa.palette == "cisterne" ? Brano::cisterne : mappa.palette == "scalo" ? Brano::scalo : Brano::officine, teso);
    }

    void tic(const Comandi& c) { mondo.tic(c), scena.tic(mondo), suoni(), mani(), ++passi; if (passi % 18 == 1) eco(); if (scuola && scuola->tic(mondo)) audio.suona("incarico", 0.5f); if (passi % 10 == 0) musica(); }
    // Un gesto dall'inventario, a tempo fermo: si sentono solo i suoni che ha fatto lui
    template <class F> void gesto(F f) { mondo.eventi.clear(), f(), suoni(), mondo.eventi.clear(); if (!mondo.notizia.empty()) scena.messaggio(mondo.notizia), mondo.notizia.clear(); }

    Opzioni& opz;
    const Scelta scelta;
    Mappa mappa;
    Scena scena;
    Audio& audio;
    Mondo mondo;
    std::optional<Istruttore> scuola;
    std::uint32_t seme = static_cast<std::uint32_t>(SDL_GetTicksNS());
    int passi = 0, teso = 0, da_teso = 0;
    Mani mani_;
};

enum class Quadro { titolo, gioco, pausa, zaino, fine, bottega, mappa, finale, fascicolo, editor, impostazioni, mod, materiali, casa };

// Mentre il livello si prepara: disegno, collaudo e luce di ogni parete prendono qualche secondo
class Attesa {
public:
    explicit Attesa(const std::string& dati) : medio_(Carattere::carica(dati + "/caratteri/stampino16.fnt")), grande_(Carattere::carica(dati + "/caratteri/stampino24.fnt")), pal_(Palette::carica(dati + "/palette/fonderia.pal")) {
        const Vicino v(pal_);
        nero_ = v(0, 0, 0), chiaro_ = v(196, 190, 176), fumo_ = v(56, 52, 50), ambra_ = v(255, 196, 60), bianco_ = v(250, 248, 238);
    }
    void disegna(Finestra& f, Tela& t, const Scelta& s, double da) const {
        constexpr std::array<const char*, 25> CONSIGLI{"Una parete che cede è spesso un poco diversa dalle vicine.", "Sulla pianta: giallo oro, chiaro argento, rosso corrente.", "Ogni zona ha i corridoi di un materiale: il muro dice dove sei.",
                                                      "TAB apre la pianta di ciò che hai già visto.", "Chi sente uno sparo viene a vedere. Le porte attutiscono.", "In fondo a ogni vicolo cieco c'è qualcosa.",
                                                       "Una cassa offre due pezzi e ne dà uno solo.", "Chi porta una chiave la tiene alla cintura: si vede.", "Il colore del bagliore dice il livello: verde, azzurro, oro, rosso.",
                                                       "Un pezzo da montare si aggiunge dall'inventario, tasto I.", "Il silenziatore vale più di dieci colpi, se nessuno ti ha visto.", "I tesori di un piano comprano il seguente.",
                                                       "Premi R una seconda volta nel tratto dorato: la ricarica si chiude subito.", "Alle spalle, abbassati e in silenzio: V non sveglia nessuno.", "Un corpo al buio si nota molto meno. X lo sposta.",
                                                       "Tre colpi vicini alla testa e chi ragiona si mette al riparo.", "Il fucile passa il legno delle casse. La pietra no.", "Senza l'ufficiale la squadra non sa più che fare.",
                                                       "Un cane non apre le porte.", "Chi vede arrivare una granata lascia il riparo.",
                                                       "L'incarico di un piano si può lasciare lì. Ma cambia il piano dopo.", "Il gesto di un incarico si tiene premuto. Un colpo addosso lo interrompe.", "Una radio che gracchia, un motore, un gorgoglio: il lavoro si sente da lontano.",
                                                       "L'ufficiale col dispaccio lo brucia, se gli lasci il tempo.", "Rotto o smontato vale lo stesso. Il rumore no."};
        t.riempi(nero_);
        const std::string che = s.piano ? std::string(titolo(s.piano->carattere)) + ", " + NOMI_QUARTIERI[static_cast<std::size_t>(s.piano->quartiere + 1)] + (s.piano->capo.empty() ? "" : ". Ti aspetta " + s.piano->capo) : s.scuola ? "La prima notte: un avamposto, prima del complesso" : s.mappa.empty() ? "Seme " + std::to_string(s.seme) + ", " + MISURE[static_cast<std::size_t>(s.grandezza - 1)] + ", quartiere " + NOMI_QUARTIERI[static_cast<std::size_t>(s.quartiere + 1)] : NOMI_LUOGHI[s.mappa == "fonderia" ? 1 : 2];
        grande_.disegna(t, 48, 66, s.piano ? "IL MONTACARICHI SCENDE" : "SI PREPARA IL LIVELLO", bianco_);
        medio_.disegna(t, 48, 104, che, ambra_);
        if (const Incarico lavoro = s.lavoro(); lavoro != Incarico::nessuno) {
            const Mansione& a = mansione(lavoro);
            segno(t, lavoro, 48, 199, 2, ambra_), medio_.disegna(t, 72, 198, a.titolo, bianco_);
            medio_.disegna(t, 48, 222, std::string("Al piano dopo: ") + a.dopo, chiaro_);
        }
        for (int k = 0; k < 24; ++k) t.rettangolo_pieno(48 + k * 12, 150, 9, 14, (static_cast<int>(da * 12) - k + 48) % 24 < 6 ? ambra_ : fumo_);
        medio_.disegna(t, 48, H - 80, CONSIGLI[static_cast<std::size_t>(s.seme + static_cast<int>(da / 5)) % CONSIGLI.size()], chiaro_);
        f.presenta(t, pal_);
    }

private:
    Carattere medio_, grande_;
    Palette pal_;
    std::uint8_t nero_, chiaro_, fumo_, ambra_, bianco_;
};
}  // namespace

namespace {
std::optional<Registro> quaderno;                           // globale: deve sapere anche che cosa ha fatto uscire da main
void annota(const std::string& s) { if (quaderno) quaderno->nota(s); }
}  // namespace

int main(int n, char** a) try {
    constexpr std::array NOTE{"--mappa", "--genera", "--grandezza", "--quartiere", "--incarico", "--notte", "--scuola", "--mostra", "--prova", "--prova-salva", "--dove", "--avanti", "--pilota", "--istantanea", "--tasti", "--estrai", "--senza-mod"};
#ifdef _WIN32                                                // senza console sua: se lo si chiama da un terminale, scrive lì
    if (!GetStdHandle(STD_OUTPUT_HANDLE) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        SetConsoleOutputCP(CP_UTF8);
        for (std::FILE* f : {stdout, stderr}) if (std::freopen("CONOUT$", "w", f)) std::setvbuf(f, nullptr, _IONBF, 0);
    }
#endif
    for (int i = 1; i < n; ++i) {                           // un'opzione sbagliata si dice, prima di aprire la finestra
        const std::string v = a[i];
        if (!v.starts_with("--") || std::find(NOTE.begin(), NOTE.end(), v) != NOTE.end()) continue;
        if (v == "--versione" || v == "--version") return std::puts("Officina " VERSIONE), 0;
        const bool aiuto = v == "--aiuto" || v == "--help";
        if (!aiuto) std::printf("opzione sconosciuta: %s\n", v.c_str());
        std::puts("uso: officina [cartella dei dati] [opzioni]\n"
                  "  --notte SEME                          la notte di quel seme, sotto «Continua la notte»\n"
                  "  --scuola 1                            la prima notte, per imparare\n"
                  "  --genera SEME                         un livello solo\n"
                  "  --grandezza 1|2|3                     piccolo, medio, grande\n"
                  "  --quartiere castello|bunker|officine|cisterne|scalo\n"
                  "  --incarico nessuno|radio|carte|deposito|prigioniero|dispaccio|centrale|colture\n"
                  "  --mappa fonderia|quartieri|FILE.map   una mappa scritta a mano\n"
                  "  --mostra casa|editor|fascicolo        apre subito quella pagina\n"
                  "  --estrai NOME                         copia come PNG le immagini che cominciano così, per farne una mod\n"
                  "  --senza-mod                           parte con tutte le mod spente\n"
                  "  --versione                            quale versione è questa\n"
                  "Per le prove: --prova IMMAGINI, --prova-salva, --dove X,Y,GRADI, --avanti SECONDI, --pilota SEME, --istantanea FILE.bmp, --tasti LETTERE");
        return aiuto ? 0 : 2;
    }
    for (int i = 1; i + 1 < n; ++i)
        if (std::string(a[i]) == "--estrai") {               // senza finestra: scrive i file e finisce
            const std::string qui = "estratte";
            const int quante = estrai(trova_dati(n, a), a[i + 1], qui);
            std::printf(quante ? "%d immagini nella cartella «%s», con le loro ancore\n" : "%d immagini: nessuna comincia così\n", quante, qui.c_str());
            return quante ? 0 : 1;
        }
    SDL_SetAppMetadata("Officina", VERSIONE, "officina");   // con questo nome il desktop trova l'icona
    Finestra finestra("Officina");
    int prova = 0;                                          // --prova N: gioca da solo per N immagini, per verificare la finestra
    bool scrive_notte = false;
    int seme_notte = 0;                                     // --notte N: la notte di quel seme al posto di quella salvata
    int da_solo = 0;                                        // --pilota N: con --prova, una notte intera giocata dal programma vero, menu compresi; N è la mano del pilota
    int avanti = 0;                                         // --avanti S: prima fa giocare il pilota per S secondi
    std::string fermo_a, mostra, istantanea = (std::filesystem::temp_directory_path() / "officina-prova.bmp").string(), premi;      // --mostra titolo|attesa|pianta|fine|lavoro|conto|compiuto, --istantanea file.bmp, --tasti (vedi sotto)
    for (int i = 1; i + 1 < n; ++i) {
        const std::string v = a[i];
        if (v == "--dove") fermo_a = a[i + 1];                   // --dove X,Y,GRADI: fermo in quel punto, per guardare un posto preciso
        if (v == "--prova") prova = std::atoi(a[i + 1]);
        if (v == "--prova-salva") scrive_notte = true;        // nelle prove il salvataggio resta fermo, a meno di chiederlo
        if (v == "--notte") seme_notte = std::clamp(std::atoi(a[i + 1]), 1, SEME_MASSIMO);
        if (v == "--avanti") avanti = std::atoi(a[i + 1]);
        if (v == "--pilota") da_solo = std::max(1, std::atoi(a[i + 1]));
        if (v == "--mostra") mostra = a[i + 1];
        if (v == "--istantanea") istantanea = a[i + 1];
        if (v == "--tasti") premi = a[i + 1];
    }
    Opzioni opz;
    if (char* p = SDL_GetPrefPath("Officina", "stanza042")) opz.file = std::string(p) + "opzioni.txt", SDL_free(p);
    opz.leggi();
    const std::string accanto = opz.file.empty() ? "" : opz.file.substr(0, opz.file.size() - 11);
    std::string avviso;                                     // al titolo e sulla mappa della notte; una riga per ogni cosa da dire
    const bool tocca = !prova || scrive_notte;              // nelle prove i file di chi gioca restano com'erano, a meno di chiederlo
    if (!accanto.empty() && tocca) quaderno.emplace(accanto + "officina.log");
    annota(std::string("Officina " VERSIONE ", ") + SDL_GetPlatform() + ", SDL " + std::to_string(SDL_VERSIONNUM_MAJOR(SDL_GetVersion())) + "." + std::to_string(SDL_VERSIONNUM_MINOR(SDL_GetVersion())) + "." + std::to_string(SDL_VERSIONNUM_MICRO(SDL_GetVersion())) + ", video " + (SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "-") + ", " + std::to_string(SDL_GetNumLogicalCPUCores()) + " processori");
    auto avvisa = [&avviso](const std::string& s) { annota("avviso: " + s); if (avviso.find(s) == std::string::npos) avviso += (avviso.empty() ? "" : "\n") + s; };
    Archivio archivio(tocca);
    // Se l'ultimo avvio è caduto leggendo le mod o la mappa propria, il segno è ancora lì: ciò che nomina non si riapre da solo
    Segno_avvio segno(accanto.empty() || !tocca ? "" : accanto + "avvio.txt");
    int col_segno = 0;                                      // immagini mostrate da quando c'è: dopo qualcuna si toglie
    if (!segno.rimasto().mappa.empty() && segno.rimasto().mappa == opz.scelta.mappa) opz.scelta.mappa.clear(), opz.scrivi(), avvisa("Con la tua mappa l'ultimo avvio si è fermato: riparto da un livello nuovo.");
    finestra.regola(schermo(opz.imp));
    const int fili = std::clamp(SDL_GetNumLogicalCPUCores() / 2, 2, 12);
    const std::string dati = trova_dati(n, a);
    if (!std::filesystem::exists(dati + "/mappe/fonderia.map")) throw std::runtime_error("Non trovo la cartella «data», che deve stare accanto al programma. Se il gioco viene da uno zip, va estratto tutto.");
    for (int i = 1; i + 1 < n; ++i) {                       // --mappa quartieri, oppure --genera 1234 [--grandezza 1..3] [--quartiere castello|bunker|officine|cisterne|scalo]
        const std::string v = a[i], q = a[i + 1];
        if (v == "--mappa") opz.scelta.mappa = q;
        if (v == "--scuola") opz.scelta.scuola = q != "0";
        if (v == "--genera") opz.scelta.mappa.clear(), opz.scelta.seme = std::clamp(std::atoi(q.c_str()), 1, SEME_MASSIMO);
        if (v == "--grandezza") opz.scelta.grandezza = std::clamp(std::atoi(q.c_str()), 1, 3);
        if (v == "--quartiere") for (int k = 0; k < static_cast<int>(NOMI_QUARTIERI.size()); ++k) if (q == NOMI_QUARTIERI[static_cast<std::size_t>(k)]) opz.scelta.quartiere = k - 1;
        if (v == "--incarico") for (int k = 0; k < static_cast<int>(Incarico::QUANTI); ++k) if (q == nome(static_cast<Incarico>(k))) opz.scelta.incarico = k;
    }
    Audio audio(dati + "/suoni");
    // Le mod di chi gioca, accanto alle opzioni. Si leggono prima di tutto il resto: possono cambiare anche le regole
    Officina_mod mods(accanto + "mod", dati + "/mod", accanto.empty() ? "" : accanto + "mod.txt", VERSIONE);
    if (const std::vector<std::string> spente = mods.spegni(segno.rimasto().mod); !spente.empty()) {
        mods.scrivi();                                      // subito: se no al prossimo avvio si ricadrebbe
        std::string nomi;
        for (const std::string& s : spente) nomi += (nomi.empty() ? "«" : ", «") + s + "»";
        avvisa(spente.size() == 1 ? "Con la mod " + nomi + " l'ultimo avvio si è fermato: l'ho spenta." : "Con queste mod l'ultimo avvio si è fermato, e le ho spente: " + nomi + ".");
    }
    bool con_mod = true;
    for (int i = 1; i < n; ++i) if (std::string(a[i]) == "--senza-mod") con_mod = false;
    if (!con_mod) for (Mod& m : mods.tutte()) m.accesa = false;
    auto metti_mod = [&] {
        col_segno = 0;
        coperte(mods.prepara([&](const std::string& id) { segno.metti({{id}, ""}); }));      // finché se ne legge una, la colpa può essere solo sua
        for (const std::string& s : usa_voci(dati, *coperte())) annota(s);
        segno.metti({mods.chi_accese(), opz.scelta.mia() ? opz.scelta.mappa : ""});
        for (const auto& [file, perche] : audio.copri(coperte()->suoni))
            for (std::size_t k = 0; k < mods.tutte().size(); ++k) if (std::filesystem::path(file).parent_path().parent_path() == std::filesystem::path(mods.tutte()[k].cartella)) mods.guaio(k, "suoni/" + std::filesystem::path(file).filename().string() + ": " + perche);
    };
    metti_mod();
    const Attesa attesa(dati);

    Tela tela;
    std::unique_ptr<Gioco> partita;
    Corredo viaggio;                                        // ciò che si aveva entrando nel livello: Ricomincia riparte da qui
    Corredo cliente;                                        // in bottega, prima di ripartire
    std::vector<Offerta> banco;
    // La notte: nove piani, con la sua mappa e il suo salvataggio accanto alle opzioni
    Notte cartina(dati);
    std::optional<Spedizione> notte;
    bool in_notte = false, sovrascrive = false;             // sovrascrive: si è già chiesto una volta se perdere la notte salvata
    int colonna = 0;
    // con le regole di una mod notte e carriera sono altre: quelle vere non si toccano
    auto file_notte = [&]() -> std::string { return accanto.empty() ? "" : accanto + (coperte()->cambia_regole ? "notte-mod.txt" : "notte.txt"); };
    auto salva = [&] {
        if (!notte || file_notte().empty() || (prova && !scrive_notte)) return;
        if (const std::string e = archivio.scrivi(file_notte(), notte->scrivi()); !e.empty()) avvisa("Non riesco a salvare la notte: " + e + ".");
    };
    auto leggi_notte = [&] {
        notte.reset();
        if (accanto.empty()) return;
        const Archivio::Esito come = archivio.leggi(file_notte(), [&](const std::string& s) { return (notte = Spedizione::leggi(s)).has_value(); });
        if (come == Archivio::Esito::da_parte) avvisa("La notte salvata non si legge: non la cancello, la metto da parte.");
        if (come == Archivio::Esito::chiuso) avvisa("La notte salvata non si apre: per ora resta dov'è.");
    };
    leggi_notte();
    if (seme_notte) notte = Spedizione(static_cast<std::uint32_t>(seme_notte));
    // La carriera: ciò che resta quando la notte finisce
    Carriera carriera;
    std::optional<Pagella> pagella;                         // del piano appena chiuso
    double da_pagella = 0;
    auto file_profilo = [&]() -> std::string { return accanto.empty() ? "" : accanto + (coperte()->cambia_regole ? "profilo-mod.txt" : "profilo.txt"); };
    auto salva_profilo = [&] {
        if (file_profilo().empty() || (prova && !scrive_notte)) return;
        if (const std::string e = archivio.scrivi(file_profilo(), carriera.scrivi()); !e.empty()) avvisa("Non riesco a salvare il fascicolo: " + e + ".");
    };
    auto leggi_profilo = [&] {
        carriera = Carriera{};
        if (accanto.empty()) return;
        auto capisce = [&](const std::string& s) { const auto c = Carriera::leggi(s); if (c) carriera = *c; return c.has_value(); };
        Archivio::Esito come = archivio.leggi(file_profilo(), capisce);
        if (come == Archivio::Esito::manca && coperte()->cambia_regole) come = archivio.leggi(accanto + "profilo.txt", capisce);      // la prima volta si parte da una copia della carriera vera
        if (come == Archivio::Esito::da_parte) avvisa("Il fascicolo non si legge: ne comincio uno nuovo e tengo da parte il vecchio.");
        if (come == Archivio::Esito::chiuso) avvisa("Il fascicolo non si apre: ne comincio uno nuovo, il vecchio non si perde.");
    };
    leggi_profilo();
    if (seme_notte) ++carriera.conti[static_cast<std::size_t>(Conto::notti)];       // anche questa è una notte cominciata
    // Gli obiettivi: chi li controlla, e chi li annuncia uno alla volta
    Cronista cronista(carriera);
    Annunci annunci;
    auto oggi = [&] {
        SDL_Time adesso = 0;
        SDL_DateTime d{};
        if (SDL_GetCurrentTime(&adesso) && SDL_TimeToDateTime(adesso, &d, true)) cronista.data(d.year * 10000 + d.month * 100 + d.day);
    };
    oggi();
    if (cronista.carriera()) {                              // un profilo di prima che ci fossero: ciò che è già fatto vale, e si dice una volta sola
        const std::size_t k = cronista.nuovi.size();
        avvisa(k == 1 ? "Un obiettivo l'avevi già raggiunto: sta nel fascicolo." : std::to_string(k) + " obiettivi li avevi già raggiunti: stanno nel fascicolo.");
        cronista.nuovi.clear(), salva_profilo();
    }
    auto annuncia = [&](bool uno) { if (uno) annunci.aggiungi(cronista.nuovi), salva_profilo(); };
    auto istruisci = [&](Corredo& c, int rigore) { c.innati = carriera.vantaggi(rigore), c.raccolta = carriera.raccolta(), c.mestiere = carriera.mestiere(), c.rivesti(); };
    auto aggiorna = [&] { if (notte) istruisci(notte->corredo, notte->rigore); istruisci(viaggio, in_notte && notte ? notte->rigore : 0); };
    aggiorna();
    // Il livello si prepara in un filo a parte, così la finestra resta viva; vero se si può giocare
    auto prepara_ = [&](auto&& prepara) -> bool {
        std::unique_ptr<Gioco> nuovo;
        std::exception_ptr guaio;
        std::atomic<bool> pronto{false};
        bool chiudi = false;
        partita.reset();
        annota(scelta_in_breve(opz.scelta) + (mods.accese().empty() ? "" : ", mod: " + mods.accese()));
        std::thread lavoro([&] {
            try { nuovo = std::make_unique<Gioco>(dati, opz, audio, fili); } catch (...) { guaio = std::current_exception(); }
            pronto = true;
        });
        for (const double da = Finestra::secondi(); !pronto;) {
            for (SDL_Event e; SDL_PollEvent(&e);) chiudi |= e.type == SDL_EVENT_QUIT;
            attesa.disegna(finestra, tela, opz.scelta, Finestra::secondi() - da);
            SDL_Delay(8);
        }
        lavoro.join();
        if (guaio && !opz.scelta.disegno && !opz.scelta.piano && (opz.scelta.mia() || opz.scelta.dosi != Dosi{})) {      // una mappa tolta o guastata, o dosi impossibili, non devono impedire di giocare
            try { std::rethrow_exception(guaio); } catch (const std::exception& e) { avvisa(std::string(opz.scelta.mia() ? "La tua mappa non si apre: " : "Con quelle dosi non riesce: ") + e.what() + "."); }
            opz.scelta.mappa.clear(), opz.scelta.dosi = {};
            return prepara(prepara);
        }
        if (guaio && mods.accese() != "") {                  // una mod che riesce a rompere il livello si spegne con le altre, e si dice
            for (Mod& m : mods.tutte()) m.accesa = false;
            const bool regole = coperte()->cambia_regole;
            metti_mod();
            if (regole) leggi_notte(), leggi_profilo(), aggiorna(), in_notte = false, opz.scelta.piano.reset();
            try { std::rethrow_exception(guaio); } catch (const std::exception& e) { avvisa(std::string("Ho spento le mod: ") + e.what() + "."); }
            return prepara(prepara);
        }
        if (guaio) std::rethrow_exception(guaio);
        partita = std::move(nuovo);
        annota("pronto: " + partita->mappa.titolo);
        for (const auto& [k, s] : partita->scena.guai_mod) mods.guaio(k, s);
        if (mods.accese() != "") mods.rapporto();
        partita->applica(), partita->riparti(viaggio, in_notte && notte ? &*notte : nullptr);
        return !chiudi;
    };
    auto prepara = [&] { return prepara_(prepara_); };
    if (!prepara()) return 0;
    opz.scelta.scuola = false;                              // chiesta da riga di comando, vale per questa partita soltanto
    if (avanti) {
        Pilota pilota(7);
        partita->mondo.invulnerabile = true;
        const Impegno& q = partita->mondo.impegno;          // --mostra lavoro, conto o compiuto: ci si ferma a metà del gesto, con la miccia accesa, a cosa fatta
        auto qui = [&] {
            return (mostra == "lavoro" && q.mani >= 0 && q.gesto > q.durata() * 3 / 5) || (mostra == "conto" && ((q.innesco >= 0 && q.innesco < 26 * TIC) || q.fuoco > Impegno::ACCORTO * 3 / 2)) || (mostra == "compiuto" && !q.in_corso() && partita->mondo.tempo - q.quando > TIC);
        };
        for (int i = 0; i < avanti * TIC && partita->mondo.esito == Esito::in_corso && !qui(); ++i) {
            partita->mondo.tic(pilota.decidi(partita->mondo));
            partita->scena.tic(partita->mondo), ++partita->passi;
            if (partita->scuola) partita->scuola->tic(partita->mondo);
        }
    }
    if (mostra == "attesa") {
        attesa.disegna(finestra, tela, opz.scelta, 1.3), tela.salva_bmp(istantanea, Palette::carica(dati + "/palette/fonderia.pal"));
        return 0;
    }
    Quadro quadro = mostra == "titolo" ? Quadro::titolo : mostra == "fine" ? Quadro::fine : mostra == "zaino" ? Quadro::zaino : prova && mostra != "mappa" && mostra != "finale" && !mostra.starts_with("casa") ? Quadro::gioco : Quadro::titolo;
    int voce = 0, immagini = 0, da_fine = 0;
    int da_solo_passo = 0, da_solo_tasto = 0, in_menu = 0;
    bool rilascio = false;                                  // nell'editor: il tasto del mouse è stato lasciato
    Pilota chi_guida(1);
    bool scrive = false;                                    // si sta battendo un seme: la prima cifra lo ricomincia
    bool vivo = true, basso_fisso = false, pianta = mostra == "pianta";
    float mx = 0, my = 0;
    const double avvio = Finestra::secondi();
    double prima = avvio, resto = 0, ms_disegno = 0, ms_giro = 0;
    Comandi tasti;                                          // le pressioni brevi restano finché un passo non le legge
    bool tiene = false;                                     // E è ancora giù da quando lo si è premuto giocando: gli incarichi vogliono un gesto lungo
    SDL_Gamepad* pad = nullptr;
    auto cattura = [&](bool s) { SDL_SetWindowRelativeMouseMode(SDL_GetKeyboardFocus() ? SDL_GetKeyboardFocus() : SDL_GetWindows(nullptr)[0], s); };
    int foglio = 0;                                         // del menu: 0 le voci principali, 1 il livello solo, 2 le opzioni, 3 una notte nuova
    int rigore_scelto = std::clamp(carriera.rigore_vinto + 1, 0, carriera.aperti() - 1), seme_scelto = 0;       // seme 0: a sorte
    int pagina = Scena::fg_grado, scelto = 0;               // del fascicolo
    bool conferma = false;
    Quadro ritorno = Quadro::titolo, ritorno_i = Quadro::titolo;
    int capitolo = 0, scorre = 0, posto = 0;                // delle impostazioni: la pagina, la prima riga in vista, la colonna dei tasti
    bool attende = false;                                   // si aspetta il tasto nuovo
    std::string detto;                                      // e che cosa è successo, al posto della spiegazione
    std::array<bool, static_cast<std::size_t>(AZIONI)> tenuti{};       // ciò che è tenuto premuto, da qualunque parte venga
    bool mira_ferma = false, da_pad = false;
    double coltello_da = -1;                                // «breve o lungo»: da quando è giù il tasto del coltello
    int grilletti = 0;
    auto passa = [&](Quadro q) { quadro = q, voce = 0, foglio = 0, sovrascrive = false, cattura(q == Quadro::gioco), mx = my = 0, tiene = false, coltello_da = -1; if (q != Quadro::gioco) tenuti.fill(false), mira_ferma = false; if (q != Quadro::gioco && !prova) opz.scrivi(); };
    if (prova) cattura(false);
    const bool a_mano = prova && !premi.empty();            // con --tasti comanda chi scrive: niente passeggiata da soli, e la E resta giù

    // L'editor: tiene la mappa finché il programma è aperto; ciò che non è salvato resta anche in un file a parte
    std::unique_ptr<Editor> editor;
    bool in_editor = false, a_zonzo = false;                // a_zonzo: il giro in 3D, senza nemici
    // Il Mulino: si cammina come in un livello, ma davanti alle cose si apre un pannello
    bool in_casa = false;
    Pannello pannello;
    Tiro tiro;
    std::vector<Postazione> luoghi_casa;
    std::string battuta;
    int chi_parla = -1, da_battuta = 0, quante_battute = 0;
    std::optional<Rientro> rientro;                         // da raccontare appena si rimette piede in casa
    const std::string file_bozza = opz.file.empty() ? "" : opz.file.substr(0, opz.file.size() - 11) + "bozza.map";
    std::uint32_t serbata = 1;                              // la versione della mappa che sta già nel file, e da quando
    double da_serbata = 0;
    auto serba = [&] {
        if (!editor || file_bozza.empty() || (prova && !scrive_notte)) return;
        if (editor->bozza().cambiata()) archivio.scrivi(file_bozza, editor->bozza().mappa().scrivi()); else archivio.togli(file_bozza);
        serbata = editor->bozza().versione(), da_serbata = Finestra::secondi();
    };
    // le mappe fra cui scegliere: quelle del gioco, poi quelle di chi gioca
    std::vector<std::pair<std::string, std::string>> luoghi;
    auto cerca_luoghi = [&] {
        luoghi.clear();
        for (std::size_t k = 0; k < LUOGHI.size(); ++k) luoghi.push_back({LUOGHI[k], NOMI_LUOGHI[k]});
        for (const Disegnata& d : disegnate(opz.cartella())) luoghi.push_back({opz.cartella() + "/" + d.file + ".map", d.titolo});
        for (const auto& p : coperte()->mappe) luoghi.push_back(p);
    };
    auto luogo = [&] { const auto k = std::find_if(luoghi.begin(), luoghi.end(), [&](const auto& p) { return p.first == opz.scelta.mappa; }); return k == luoghi.end() ? 0 : static_cast<int>(k - luoghi.begin()); };
    cerca_luoghi();
    struct Voce { std::string nome, valore; };
    auto fascicolo_voce = [&]() -> Voce { const int k = carriera.liberi(); return {"Fascicolo", k > 0 ? std::to_string(k) + (k == 1 ? " punto" : " punti") : std::string(nome_grado(carriera.grado())) + ", livello " + std::to_string(carriera.livello())}; };
    auto voci = [&]() -> std::vector<Voce> {
        std::vector<Voce> v;
        const Scelta& q = opz.scelta;
        const bool vinta = partita->mondo.esito == Esito::vinta;
        if (quadro == Quadro::pausa && in_casa) return {{"Riprendi", ""}, {"Impostazioni", ""}, {"Torna al titolo", ""}, {"Esci", ""}};
        if (quadro == Quadro::fine) {                       // a partita finita si sceglie solo che cosa fare dopo
            if (in_editor) return {{"Torna all'editor", ""}, {"Ricomincia", ""}};
            if (partita->scelta.scuola) return vinta ? std::vector<Voce>{{"Una notte nuova", ""}, {"Ricomincia", ""}, {"Torna al titolo", ""}} : std::vector<Voce>{{"Riprendi da questa stanza", ""}, {"Ricomincia", ""}, {"Torna al titolo", ""}};
            if (in_notte) {
                v.push_back({vinta ? notte->stato == Spedizione::Stato::finita ? "Fuori, all'aria" : "Sali di un piano" : "Torna alla sosta", ""});
                if (carriera.liberi() > 0) v.push_back(fascicolo_voce());
                v.push_back({"Torna al titolo", ""});
                return v;
            }
            if (vinta && partita->scelta.mappa.empty()) v.push_back({"Bottega e livello seguente", ""});
            if (carriera.liberi() > 0) v.push_back(fascicolo_voce());
            v.push_back({"Ricomincia", ""}), v.push_back({"Torna al titolo", ""}), v.push_back({"Esci", ""});
            return v;
        }
        if (foglio == 3) {
            v.push_back({"Comincia", sovrascrive ? "perdi quella salvata: INVIO" : ""});
            v.push_back({"Rigore", std::to_string(rigore_scelto) + ", " + rigore(rigore_scelto).nome});
            v.push_back({"Seme della notte", seme_scelto ? std::to_string(seme_scelto) : "a sorte"}), v.push_back({"Indietro", ""});
            return v;
        }
        if (foglio == 4) {
            for (const Dose& d : DOSI) { const int dose = q.dosi.*d.quale; v.push_back({d.nome, d.quale == &Dosi::serrature ? dose ? std::to_string(dose) : "a sorte" : std::to_string(dose) + "%"}); }
            v.push_back({"Come sempre", ""}), v.push_back({"Indietro", ""});
            return v;
        }
        if (foglio == 1) {
            v.push_back({"Gioca", ""}), v.push_back({"Luogo", luoghi[static_cast<std::size_t>(luogo())].second});
            if (q.mappa.empty()) v.push_back({"Seme", std::to_string(q.seme)}), v.push_back({"Grandezza", MISURE[static_cast<std::size_t>(q.grandezza - 1)]}), v.push_back({"Quartiere", NOMI_QUARTIERI[static_cast<std::size_t>(q.quartiere + 1)]}), v.push_back({"Incarico", nome_incarico(q.incarico)}), v.push_back({"Dosi", q.dosi == Dosi{} ? "di sempre" : "tue"});
            v.push_back({"Indietro", ""});
            return v;
        }
        if (quadro == Quadro::pausa) {
            v.push_back({"Riprendi", ""});
            if (in_editor) v.push_back({"Torna all'editor", ""}), v.push_back({"Ricomincia", ""});
            else if (in_notte) v.push_back({"Ritirati alla sosta", "mezz'ora"});
            else v.push_back({"Ricomincia", ""});
        } else {
            if (notte && notte->stato != Spedizione::Stato::finita) v.push_back({"Continua la notte", "piano " + std::to_string(notte->riga + 1) + ", ore " + notte->ora()});
            const bool nuovo = !carriera.addestrato && !carriera.conto(Conto::piani);      // a chi non ha mai giocato si propone per prima
            if (nuovo) v.push_back({"La prima notte", "comincia da qui"});
            v.push_back({"Una notte nuova", ""});
            if (!nuovo) v.push_back({"Il Mulino", std::to_string(carriera.casa.marchi) + " marchi"}), v.push_back({"La prima notte", "per imparare"});
            v.push_back({"Un livello solo", ""}), v.push_back({"Editor di mappe", editor && editor->bozza().cambiata() ? "aperto" : ""}), v.push_back(fascicolo_voce());
        }
        v.push_back({"Impostazioni", ""});
        if (quadro == Quadro::titolo) { const auto k = std::count_if(mods.tutte().begin(), mods.tutte().end(), [](const Mod& m) { return m.accesa; }); v.push_back({"Mod", k ? std::to_string(k) + (k == 1 ? " accesa" : " accese") : ""}); }
        if (quadro == Quadro::pausa && !in_editor) v.push_back({"Torna al titolo", ""});
        v.push_back({"Esci", ""});
        return v;
    };
    auto cambia = [&](int d) {
        const std::string q = voci()[static_cast<std::size_t>(voce)].nome;
        if (foglio == 4) {
            for (const Dose& p : DOSI) if (q == p.nome) { int& dose = opz.scelta.dosi.*p.quale; dose = p.quale == &Dosi::serrature ? (dose + d + 5) % 5 : std::clamp(dose + 25 * d, 0, Dosi::MASSIMO), audio.suona("scatto", 0.6f); }
            return;
        }
        if (q == "Luogo") { const int quanti = static_cast<int>(luoghi.size()); opz.scelta.mappa = luoghi[static_cast<std::size_t>((luogo() + d + quanti) % quanti)].first; }
        else if (q == "Seme") opz.scelta.seme = std::clamp(opz.scelta.seme + d, 1, SEME_MASSIMO);
        else if (q == "Rigore") rigore_scelto = std::clamp(rigore_scelto + d, 0, carriera.aperti() - 1), sovrascrive = false;
        else if (q == "Seme della notte") seme_scelto = std::clamp(seme_scelto + d, 0, SEME_MASSIMO), sovrascrive = false;
        else if (q == "Grandezza") opz.scelta.grandezza = (opz.scelta.grandezza - 1 + d + 3) % 3 + 1;
        else if (q == "Incarico") { constexpr int N = static_cast<int>(Incarico::QUANTI) + 1; opz.scelta.incarico = (opz.scelta.incarico + 1 + d + N) % N - 1; }
        else if (q == "Quartiere") opz.scelta.quartiere = (opz.scelta.quartiere + 1 + d + 6) % 6 - 1;
        else return;
        partita->applica(), audio.suona("scatto", 0.6f);
    };
    auto cronaca = [&] {                                    // provare la propria mappa non conta mai; giocarla dal menu vale solo per il capitolo dell'editor
        const Scelta& q = partita->scelta;
        oggi(), cronista.comincia(in_editor || in_casa || q.scuola ? Origine::prova : in_notte ? Origine::notte : q.mia() ? Origine::propria : !q.mappa.empty() || q.dosi != Dosi{} ? Origine::ritoccata : Origine::livello);
    };
    cronaca();
    std::size_t sentite = 0;                                // quante conversazioni di questo piano sono già nella raccolta
    auto passo = [&](const Comandi& c) {
        Mondo& m = partita->mondo;
        if (m.tempo == 0) m.gia_udite = carriera.voci;      // le conversazioni che si conoscono già vengono dopo le altre
        partita->tic(c);
        for (; sentite < m.udite.size(); ++sentite) if (carriera.sente(m.udite[sentite])) salva_profilo();      // subito nella raccolta: capita di rado
        sentite = std::min(sentite, m.udite.size());
        annuncia(cronista.tic(partita->mondo, in_notte ? &*notte : nullptr));
    };
    auto gioca = [&] {
        aggiorna(), pagella.reset();
        if (opz.scelta != partita->scelta && !prepara()) { vivo = false; return; }
        partita->riparti(viaggio, in_notte ? &*notte : nullptr), pianta = false, cronaca(), passa(Quadro::gioco);
    };
    // --- la notte: dalla mappa si entra in un piano, dal piano si torna alla mappa
    auto alla_mappa = [&] {
        colonna = 0;
        while (colonna < 2 && !notte->aperto(colonna)) ++colonna;
        in_notte = true, passa(notte->stato == Spedizione::Stato::finita ? Quadro::finale : Quadro::mappa);
    };
    auto apri_piano = [&] { in_casa = opz.scelta.casa = false, opz.scelta.disegno.reset(), opz.scelta.piano = notte->richiesta(notte->attuale()), viaggio = notte->corredo, in_notte = true, avviso.clear(), gioca(); };
    auto lascia_notte = [&] { salva(), in_notte = false, opz.scelta.piano.reset(), avviso.clear(); };
    // I conti si chiudono appena il piano finisce, così spegnere sulla schermata dei risultati non cambia niente
    auto conto = [&] {
        if (pagella || in_editor || in_casa) return;                   // provare la propria mappa non conta: si può rifare cento volte
        const Scelta& q = partita->scelta;
        if (q.scuola) {                                     // qui si impara: niente esperienza, niente obiettivi, niente statistiche
            if (partita->mondo.esito == Esito::vinta && !carriera.addestrato) carriera.addestrato = true, salva_profilo();
            return;
        }
        const bool di_notte = in_notte && notte->stato == Spedizione::Stato::dentro;
        pagella = carriera.chiudi(partita->mondo, partita->passi, q.piano ? q.piano->grandezza : q.mappa.empty() ? q.grandezza : 1, q.piano ? q.piano->grado : 0, di_notte ? notte->rigore : 0, !q.mappa.empty() || (!q.piano && q.dosi != Dosi{}));
        da_pagella = Finestra::secondi();
        bool uno = cronista.chiude(partita->mondo, *pagella, di_notte ? &*notte : nullptr);
        if (di_notte) {
            const char voto = pagella->voto;
            if (partita->mondo.esito == Esito::vinta) notte->superato(partita->mondo, partita->passi);
            else notte->caduto(partita->mondo), avviso = notte->rigore >= 4 ? "Ti riporti alla sosta. È passata un'ora." : "Ti riporti alla sosta. È passata mezz'ora.";
            notte->vota(voto);
            if (notte->stato == Spedizione::Stato::finita) carriera.registra(*notte), rientro = rincasa(carriera, *notte);
            uno = cronista.notte(*notte) || uno;
            salva();
        }
        aggiorna(), salva_profilo(), annuncia(uno);
    };
    auto in_bottega = [&] {
        cliente = partita->mondo.g, ++cliente.livello, istruisci(cliente, 0);
        if (partita->mondo.compiuto() && partita->mondo.impegno.quale == Incarico::prigioniero) cliente.salute = std::min(100, cliente.salute + Spedizione::CURA_AMICO);
        banco = bottega(cliente, partita->seme), passa(Quadro::bottega);
    };
    auto riparte = [&] { rifornisci(cliente), viaggio = cliente, opz.scelta = partita->scelta, opz.scelta.dono = partita->mondo.compiuto() ? partita->mondo.impegno.quale : Incarico::nessuno, opz.scelta.seme = opz.scelta.seme % SEME_MASSIMO + 1, gioca(); };
    if (mostra == "fucile") {                               // per le prove: il K98 con il cannocchiale già in mano
        Giocatore& g = partita->mondo.g;
        g.armi[1] = Arma{Modello::fucile, Rarita::scelto, {Modulo::mirino}, {}, 5}, g.scorta[1] = 20, g.mano = g.prossima = 1;
    }
    if (mostra == "bottega") in_bottega();
    if (mostra == "fine") conto();
    if (mostra == "fascicolo") quadro = Quadro::fascicolo;
    if (mostra == "mappa" || mostra == "finale") {          // per le istantanee: una notte già a metà, o già finita
        if (!notte || !seme_notte) notte = Spedizione(7);
        for (int k = 0; k < (mostra == "finale" ? 9 : 4); ++k) { colonna = 0; while (!notte->aperto(colonna)) ++colonna; notte->entra(colonna), notte->superato(partita->mondo, 90 * TIC); }
        cartina.salta_orologio(), alla_mappa();
    }
    auto data_oggi = [] {
        SDL_Time adesso = 0;
        SDL_DateTime d{};
        return SDL_GetCurrentTime(&adesso) && SDL_TimeToDateTime(adesso, &d, true) ? d.year * 10000 + d.month * 100 + d.day : 20000101;
    };
    auto notte_nuova = [&](int seme, int rigore, bool del_giorno = false) {
        if (notte && notte->stato != Spedizione::Stato::finita && notte->riga > 0) carriera.registra(*notte), rincasa(carriera, *notte);      // quella lasciata a metà va comunque nell'albo
        if (del_giorno) notte = notte_del_giorno(data_oggi());
        else {
            notte = Spedizione(seme ? static_cast<std::uint32_t>(seme) : 1 + static_cast<std::uint32_t>(SDL_GetTicksNS() / 1000 % 999983), rigore);
            carriera.arma_la_notte(notte->corredo), istruisci(notte->corredo, rigore), parti(carriera, *notte);      // ciò che si è preparato al Mulino
        }
        ++carriera.conti[static_cast<std::size_t>(Conto::notti)];
        cartina.salta_orologio(), avviso.clear(), aggiorna(), salva(), salva_profilo(), alla_mappa();
    };
    auto al_fascicolo = [&] { ritorno = quadro, passa(Quadro::fascicolo), pagina = carriera.liberi() > 0 ? Scena::fg_perizie : Scena::fg_grado, scelto = 0, conferma = false; };
    // --- il Mulino
    auto disegna_casa = [&](bool dove_ero) {                // costruisce la pianta di adesso; dopo un lavoro si resta dov'eri
        const Giocatore prima_ = partita->mondo.g;
        opz.scelta.casa = true, opz.scelta.piano.reset(), opz.scelta.disegno = std::make_shared<const Mappa>(mulino(carriera)), viaggio = Corredo{}, in_casa = true, tiro = {};
        gioca();
        if (!vivo) return;
        Mondo& m = partita->mondo;
        if (dove_ero && !m.mappa().at(static_cast<int>(prima_.p.x), static_cast<int>(prima_.p.y)).muro) m.g.p = prima_.p, m.g.ang = prima_.ang;
        m.invulnerabile = true, arreda(m, carriera), luoghi_casa = postazioni(carriera), battuta.clear(), chi_parla = -1;
    };
    auto apri_pannello = [&](Pannello::Che che, int quale = 0) {
        pannello.apri(che, quale), pannello.oggi = data_oggi(), pannello.tornato = rientro;
        pannello.rigore = rigore_scelto, pannello.seme = seme_scelto;
        pannello.aperta = notte && notte->stato != Spedizione::Stato::finita, pannello.preziosa = pannello.aperta && (notte->riga > 0 || notte->cadute > 0);
        if (pannello.aperta) pannello.resto = "piano " + std::to_string(notte->riga + 1) + ", ore " + notte->ora() + (notte->contratto >= 0 ? std::string(", ") + contratto(notte->contratto).nome : "");
        passa(Quadro::casa);
    };
    auto al_mulino = [&] {
        in_notte = false, avviso.clear(), disegna_casa(false);
        if (vivo && rientro) apri_pannello(Pannello::rientro), rientro.reset();
    };
    auto lascia_casa = [&] { tiro = {}, in_casa = opz.scelta.casa = false, opz.scelta.disegno.reset(), viaggio = Corredo{}; };
    auto davanti_a = [&]() -> const Postazione* {
        if (!in_casa || tiro.aperto() || partita->mondo.davanti() == Uso::porta) return nullptr;
        const int k = davanti(luoghi_casa, partita->mondo.g.p, partita->mondo.g.ang);
        return k < 0 ? nullptr : &luoghi_casa[static_cast<std::size_t>(k)];
    };
    auto usa_in_casa = [&](const Postazione& q) {
        audio.suona("scatto", 0.7f);
        constexpr Pannello::Che CHE[] = {Pannello::rastrelliera, Pannello::banco, Pannello::poligono, Pannello::radio, Pannello::dispensa, Pannello::nessuno, Pannello::nessuno};
        switch (q.che) {
            case Postazione::partenza: apri_pannello(Pannello::partenza); break;
            case Postazione::lavori: apri_pannello(Pannello::lavori, q.quale); break;
            case Postazione::stanza: if (CHE[q.quale] != Pannello::nessuno) apri_pannello(CHE[q.quale]); break;
            case Postazione::album: al_fascicolo(), pagina = Scena::fg_raccolta, scelto = 0; break;
            case Postazione::abitante: battuta = persona(static_cast<Abitante>(q.quale)).battute[static_cast<std::size_t>(quante_battute++ % 4)], chi_parla = q.quale, da_battuta = 0; break;
        }
    };
    auto al_pannello = [&](Pannello::Tasto t) {
        const Pannello::Che era = pannello.che;
        const auto k = static_cast<std::size_t>(pannello.voce);
        const Pannello::Esito e = pannello.tasto(t, carriera);
        rigore_scelto = pannello.rigore, seme_scelto = pannello.seme;
        switch (e) {
            case Pannello::niente: break;
            case Pannello::scatto: audio.suona("scatto", 0.5f); break;
            case Pannello::fatto: audio.suona("monta", 0.6f), salva_profilo(), arreda(partita->mondo, carriera); break;
            case Pannello::speso: audio.suona("tesoro", 0.7f), salva_profilo(), arreda(partita->mondo, carriera), annuncia(cronista.carriera()); break;
            case Pannello::negato: audio.suona("chiusa", 0.5f); break;
            case Pannello::parte: case Pannello::giorno: lascia_casa(), notte_nuova(pannello.seme, pannello.rigore, e == Pannello::giorno); break;
            case Pannello::continua: lascia_casa(); if (cartina.salta_orologio(); notte->stato == Spedizione::Stato::dentro) apri_piano(); else alla_mappa(); break;
            case Pannello::tira: {
                Mondo& m = partita->mondo;
                if (const auto v = da_tiro(carriera); k < v.size() && tiro.comincia(m, carriera, v[k])) m.g.p = {13.5f, 17.0f, 0}, m.g.ang = 3.1415927f, m.g.alzo = 0, passa(Quadro::gioco), audio.suona("impugna", 0.7f);
                break;
            }
            case Pannello::chiuso:
                audio.suona("scatto", 0.5f), salva_profilo();
                if (era == Pannello::lavori && pannello.rifai) pannello.rifai = false, disegna_casa(true); else passa(Quadro::gioco);
                break;
        }
    };
    if (mostra.starts_with("casa")) {                       // per le istantanee: casa, oppure casa1..8 con il pannello già aperto
        al_mulino();
        if (mostra.size() > 4) { if (mostra[4] == '8' && !pannello.tornato) rientro = Rientro{}; apri_pannello(static_cast<Pannello::Che>(std::clamp(mostra[4] - '0', 1, 8))); }
    }
    if (float x = 0, y = 0, q = 0; partita && std::sscanf(fermo_a.c_str(), "%f,%f,%f", &x, &y, &q) == 3) partita->mondo.g.p = {x, y, 0}, partita->mondo.g.ang = q * 3.1415927f / 180;
    auto lascia_scuola = [&] { opz.scelta.scuola = false; };
    auto copia_riepilogo = [&] {                            // negli appunti; se il sistema non li ha, in un file accanto ai salvataggi
        const std::string testo = riepilogo(*notte, {VERSIONE + (mods.accese() == "" ? std::string() : ", mod: " + mods.accese()), carriera.livello()});
        if (prova) { std::fputs(testo.c_str(), stdout), avviso = "Riepilogo copiato: incollalo dove vuoi."; return; }
        if (SDL_SetClipboardText(testo.c_str())) avviso = "Riepilogo copiato: incollalo dove vuoi.";
        else if (const std::string f = accanto.empty() ? "" : accanto + "riepilogo.txt"; !f.empty() && scrivi_sicuro(f, testo).empty()) avviso = "Riepilogo scritto in " + f;
        else avviso = "Non riesco a copiare il riepilogo.";
    };
    auto alle_impostazioni = [&] { ritorno_i = quadro, passa(Quadro::impostazioni), scorre = posto = 0, attende = false, detto.clear(); };
    // --- le mod: si scelgono qui, entrano in vigore uscendo
    std::string mod_prima;                                  // com'erano entrando
    auto firma = [&] { std::string s; for (const Mod& m : mods.tutte()) if (m.accesa) s += m.id + "/"; return s; };
    bool mod_rilette = false;
    auto alle_mod = [&] { passa(Quadro::mod), scorre = 0, detto.clear(), mod_prima = firma(), mod_rilette = false; };
    auto apri_cartella = [&](const std::string& c) {
        std::error_code e;
        std::filesystem::create_directories(c, e);
        std::string u = "file://";
        if (!c.starts_with("/")) u += "/";
        for (const char q : c) {
            const auto b = static_cast<unsigned char>(q);
            char r[4];
            if (q == '\\') u += '/';
            else if (std::isalnum(b) || std::strchr("/-_.~:", q)) u += q;
            else std::snprintf(r, sizeof r, "%%%02X", b), u += r;
        }
        return !prova && SDL_OpenURL(u.c_str());
    };
    auto lascia_mod = [&] {
        if (!prova || scrive_notte) mods.scrivi();
        const bool cambiate = firma() != mod_prima || mod_rilette;
        passa(Quadro::titolo);
        if (!cambiate) return;
        const bool regole = coperte()->cambia_regole;
        if (in_notte) in_notte = false, opz.scelta.piano.reset();
        salva_profilo(), metti_mod(), cerca_luoghi();
        if (regole != coperte()->cambia_regole) leggi_notte(), leggi_profilo(), annunci.fila.clear(), cronista.nuovi.clear();
        aggiorna(), viaggio = Corredo{}, aggiorna();
        rigore_scelto = std::clamp(rigore_scelto, 0, carriera.aperti() - 1);
        if (std::none_of(luoghi.begin(), luoghi.end(), [&](const auto& p) { return p.first == opz.scelta.mappa; })) opz.scelta.mappa.clear();      // la sua mod non c'è più
        if (!prepara()) { vivo = false; return; }
        cronaca();
        std::size_t guai = 0;
        for (const Mod& m : mods.tutte()) if (m.accesa) guai += m.guai.size();
        if (guai && avviso.empty()) avviso = guai == 1 ? "Le mod hanno un avviso: si legge nella loro pagina" : "Le mod hanno " + std::to_string(guai) + " avvisi: si leggono nella loro pagina";
    };
    // --- l'editor: usa la scena della partita in corso, che si rifà solo se cambia la palette
    auto scena_editor = [&] {
        opz.scelta.disegno.reset(), opz.scelta.piano.reset();
        if (partita->mappa.palette == editor->bozza().mappa().palette) return;
        opz.scelta.disegno = std::make_shared<const Mappa>(editor->bozza().mappa());
        if (!prepara()) vivo = false;
        opz.scelta.disegno.reset();
    };
    auto all_editor = [&] {
        if (!editor) {
            editor = std::make_unique<Editor>(opz.cartella());
            editor->comincia(Editor::prima());
            std::string perche;
            const Archivio::Esito come = file_bozza.empty() ? Archivio::Esito::manca : archivio.leggi(file_bozza, [&](const std::string& s) {
                try { editor->comincia(Mappa::leggi(s)); return true; } catch (const std::exception& e) { perche = e.what(); return false; }
            });
            if (come == Archivio::Esito::letto) editor->avvisa("Ripresa la mappa che non avevi salvato.");
            if (come == Archivio::Esito::da_parte) editor->avvisa("La mappa non salvata non si legge, la metto da parte: " + perche + ".");
            if (come == Archivio::Esito::chiuso) editor->avvisa("La mappa non salvata non si apre: per ora resta dov'è.");
        }
        in_editor = true, in_notte = false, a_zonzo = false, scena_editor(), passa(Quadro::editor);
    };
    auto dall_editor = [&](bool zonzo) {                    // zonzo: cammina e basta
        Mappa m = editor->bozza().mappa();
        serba();
        if (zonzo) m.posti.clear();
        if (zonzo || editor->da_qui()) m.partenza = editor->mirata();
        opz.scelta.disegno = std::make_shared<const Mappa>(std::move(m)), a_zonzo = zonzo, viaggio = Corredo{}, gioca();
        if (zonzo && vivo) partita->mondo.g.chiavi = 3, partita->mondo.invulnerabile = true;
    };
    auto torna_all_editor = [&] {
        const Mondo& m = partita->mondo;
        char r[160];
        std::snprintf(r, sizeof r, "%s dopo %d:%02d. %d nemici su %zu, salute %d.", m.esito == Esito::vinta ? "Finita" : m.esito == Esito::persa ? "Caduto" : "Interrotta", partita->passi / TIC / 60, partita->passi / TIC % 60, m.g.abbattuti, m.guardie.size(), std::max(0, m.g.salute));
        editor->centra(m.g.p.x, m.g.p.y);
        if (!a_zonzo) editor->avvisa(r);
        opz.scelta.disegno.reset(), a_zonzo = false, passa(Quadro::editor);
    };
    if (mostra == "editor") all_editor();
    // --- le impostazioni: ogni cambiamento vale subito
    auto vale = [&] { partita->applica(), finestra.regola(schermo(opz.imp)); };
    auto in_vista = [&] { const int righe = capitolo == static_cast<int>(Capitolo_i::comandi) ? Scena::RIGHE_I - 1 : Scena::RIGHE_I; scorre = std::clamp(scorre, std::max(0, voce - righe + 1), voce); };
    auto scorri = [&](int d) { const int k = partita->scena.voci_i(capitolo); voce = (voce + d + k) % k, in_vista(), detto.clear(), audio.suona("scatto", 0.5f); };
    auto pagina_i = [&](int k) { capitolo = k, voce = scorre = 0, detto.clear(), audio.suona("scatto", 0.7f); };
    auto regola_i = [&](int d) {
        const auto v = regole(static_cast<Capitolo_i>(capitolo));
        if (voce >= static_cast<int>(v.size())) return;
        const Regola& q = *v[static_cast<std::size_t>(voce)];
        if (q.quale == &Impostazioni::aspetto) { const int k = static_cast<int>(partita->scena.aspetti().size()); opz.imp.aspetto = (opz.imp.aspetto + d + k) % k; }
        else if (q.quale == &Impostazioni::monitor) { const int k = Finestra::monitor() + 1; opz.imp.monitor = (std::min(opz.imp.monitor, k - 1) + d + k) % k; }
        else officina::cambia(q, opz.imp, d);
        detto.clear(), vale(), audio.suona("scatto", 0.6f);
    };
    auto serie_i = [&] {                                    // una voce sola torna di serie; per un tasto, si toglie
        const auto v = regole(static_cast<Capitolo_i>(capitolo));
        if (voce == partita->scena.voci_i(capitolo) - 1) return;
        if (capitolo == static_cast<int>(Capitolo_i::comandi)) opz.imp.tasti[static_cast<std::size_t>(voce)].at(posto) = 0;
        else opz.imp.*v[static_cast<std::size_t>(voce)]->quale = Impostazioni{}.*v[static_cast<std::size_t>(voce)]->quale;
        detto.clear(), vale(), audio.suona("chiusa", 0.4f);
    };
    auto conferma_i = [&] {
        if (voce == partita->scena.voci_i(capitolo) - 1) {
            const Impostazioni serie;
            if (capitolo == static_cast<int>(Capitolo_i::comandi)) opz.imp.tasti = serie.tasti;
            for (const Regola* q : regole(static_cast<Capitolo_i>(capitolo))) opz.imp.*q->quale = serie.*q->quale;
            detto = "Fatto: questa pagina è come di serie.", vale(), audio.suona("monta", 0.6f);
        } else if (capitolo == static_cast<int>(Capitolo_i::comandi)) attende = true, detto.clear(), audio.suona("leva", 0.4f);
        else regola_i(1);
    };
    auto accendi_mod = [&] {
        if (mods.tutte().empty()) return;
        const auto k = static_cast<std::size_t>(voce);
        const bool fatto = mods.cambia(k);
        detto = fatto ? "" : "Questa non si può accendere: a destra c'è il perché.", audio.suona(fatto ? mods.tutte()[k].accesa ? "monta" : "leva" : "chiusa", 0.5f);
    };
    if (mostra == "mod") alle_mod();
    // i materiali del gioco, da guardare e copiare
    std::vector<Raccolta_m> gruppi;
    int voce_mod = 0;
    auto ai_materiali = [&] { if (gruppi.empty()) gruppi = materiali(dati); voce_mod = voce, passa(Quadro::materiali), scorre = 0, detto.clear(); };
    auto copia_gruppo = [&] {
        const Raccolta_m& g = gruppi[static_cast<std::size_t>(voce)];
        const std::string dove = (accanto.empty() ? std::string() : accanto) + "materiali/" + g.nome;
        try { const int q = copia(dati, g, dove); detto = (q == 1 ? std::string("Copiato un file in ") : "Copiati " + std::to_string(q) + " file in ") + dove, audio.suona("raccogli", 0.6f); }
        catch (const std::exception& e) { detto = "Non riesco a scrivere in " + dove, audio.suona("chiusa", 0.5f); }
    };
    if (mostra == "materiali") ai_materiali();
    if (mostra.starts_with("impostazioni")) alle_impostazioni(), capitolo = mostra.size() > 12 ? std::clamp(mostra[12] - '0', 0, 6) : 0;
    auto scegli = [&] {
        const std::string q = voci()[static_cast<std::size_t>(voce)].nome;
        audio.suona("scatto", 0.8f);
        if (q == "Riprendi") passa(Quadro::gioco);
        else if (q == "Continua la notte") { if (cartina.salta_orologio(); notte->stato == Spedizione::Stato::dentro) apri_piano(); else alla_mappa(); }
        else if (q == "La prima notte") lascia_casa(), in_notte = false, opz.scelta.piano.reset(), opz.scelta.scuola = true, viaggio = Corredo{}, gioca();
        else if (q == "Riprendi da questa stanza") partita->riprendi(), pianta = false, cronaca(), passa(Quadro::gioco);
        else if (q == "Una notte nuova") {
            if (partita->scelta.scuola) lascia_scuola(), passa(Quadro::titolo);
            foglio = 3, voce = 0, sovrascrive = false;
        } else if (q == "Comincia") {
            if (notte && notte->stato == Spedizione::Stato::mappa && notte->riga == 0 && notte->cadute == 0) sovrascrive = true;       // una notte appena cominciata si può buttare
            if (notte && notte->stato != Spedizione::Stato::finita && !sovrascrive) { sovrascrive = true; return; }
            notte_nuova(seme_scelto, rigore_scelto);
        }
        else if (q == "Fascicolo") al_fascicolo();
        else if (q == "Un livello solo") cerca_luoghi(), foglio = 1, voce = 0;
        else if (q == "Dosi") foglio = 4, voce = 0;
        else if (q == "Come sempre") opz.scelta.dosi = {};
        else if (q == "Editor di mappe") all_editor();
        else if (q == "Torna all'editor") torna_all_editor();
        else if (q == "Impostazioni") alle_impostazioni();
        else if (q == "Mod") alle_mod();
        else if (q == "Indietro") { if (foglio == 4) foglio = 1, voce = 6; else foglio = 0, voce = 0; }
        else if (q == "Gioca") lascia_casa(), viaggio = Corredo{}, opz.scelta.dono = Incarico::nessuno, in_notte = false, opz.scelta.piano.reset(), gioca();
        else if (q == "Ritirati alla sosta") conto(), alla_mappa();
        else if (q == "Torna alla sosta" || q == "Sali di un piano" || q == "Fuori, all'aria") alla_mappa();
        else if (q == "Ricomincia") { opz.scelta = partita->scelta, gioca(); if (a_zonzo) partita->mondo.g.chiavi = 3, partita->mondo.invulnerabile = true; }
        else if (q == "Bottega e livello seguente") in_bottega();
        else if (q == "Il Mulino") al_mulino();
        else if (q == "Torna al titolo") { if (in_casa) lascia_casa(); if (in_notte) lascia_notte(); lascia_scuola(), viaggio = Corredo{}, partita->riparti(viaggio), passa(Quadro::titolo); }
        else if (q == "Seme") opz.scelta.seme = 1 + static_cast<int>(SDL_GetTicksNS() / 1000 % 999983);      // Invio: un seme a sorte; le cifre lo scrivono
        else if (q == "Esci") vivo = false;
        else cambia(1);
    };

    while (vivo) {
        const double ora = Finestra::secondi(), dt = std::min(0.1, ora - prima);
        prima = ora, ms_giro += (dt * 1000 - ms_giro) * 0.05;
        if (prova && !premi.empty()) {                       // un tasto per immagine: i invio, u d l r frecce, e esc, t tab, z inventario, h cura, x canc, g usa, v coltello, n granata, k trascina, p prova, q giro, cifre
            constexpr std::string_view SEGNI = "iudlretzhxgvnk1234567890pqom";
            constexpr SDL_Scancode TASTI[] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_TAB, SDL_SCANCODE_I, SDL_SCANCODE_H, SDL_SCANCODE_DELETE, SDL_SCANCODE_E, SDL_SCANCODE_V, SDL_SCANCODE_G, SDL_SCANCODE_X, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0, SDL_SCANCODE_F5, SDL_SCANCODE_F6, SDL_SCANCODE_O, SDL_SCANCODE_N};
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            if (const auto k = SEGNI.find(premi.front()); k != std::string_view::npos) e.key.scancode = TASTI[k], SDL_PushEvent(&e);
            // il mouse e i tasti tenuti: Z e S mira giù e su, A e B tasto destro giù e su, W e V rotella
            if (const auto k = std::string_view("ZSABWV").find(premi.front()); k != std::string_view::npos) {
                SDL_Event m{};
                if (k < 2) m.type = k == 0 ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP, m.key.scancode = SDL_SCANCODE_Z;
                else if (k < 4) m.type = k == 2 ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP, m.button.button = SDL_BUTTON_RIGHT;
                else m.type = SDL_EVENT_MOUSE_WHEEL, m.wheel.y = k == 4 ? 1.0f : -1.0f;
                SDL_PushEvent(&m);
            }
            premi.erase(0, 1);
        }
        if (prova && da_solo && (in_menu = quadro == Quadro::gioco ? 0 : in_menu + 1) > 6000) {
            std::printf("pilota: FERMO nel menu %d, voce %d, notte %u riga %d, ore %s\n", static_cast<int>(quadro), voce, notte ? notte->seme : 0u, notte ? notte->riga : -1, notte ? notte->ora().c_str() : "-");
            da_solo = 0, prova = immagini + 2;
        }
        if (prova && da_solo && immagini % 2 == 0 && quadro != Quadro::gioco) {     // il pilota usa gli stessi tasti di chi gioca
            auto premi_ = [](SDL_Scancode t) { SDL_Event e{}; e.type = SDL_EVENT_KEY_DOWN, e.key.scancode = t, SDL_PushEvent(&e); };
            if (quadro == Quadro::mappa) {
                constexpr SDL_Scancode GIRO[] = {SDL_SCANCODE_E, SDL_SCANCODE_F, SDL_SCANCODE_DOWN, SDL_SCANCODE_R, SDL_SCANCODE_RETURN};
                premi_(GIRO[da_solo_passo++ % 5]), da_solo_tasto = 0;
            } else if (quadro == Quadro::bottega) {
                constexpr SDL_Scancode GIRO[] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN, SDL_SCANCODE_DOWN, SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE};
                premi_(GIRO[da_solo_tasto++ % 6]);
            } else if (quadro == Quadro::fascicolo) {
                constexpr SDL_Scancode GIRO[] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN};
                premi_(da_solo_tasto > 8 ? SDL_SCANCODE_ESCAPE : pagina != Scena::fg_perizie ? SDL_SCANCODE_TAB : GIRO[da_solo_tasto % 3]), ++da_solo_tasto;
            } else if (quadro == Quadro::finale) {
                std::printf("pilota: finita alle %s, %d cadute, %d punti, livello %d, %d perizie, %s\n", notte->ora().c_str(), notte->cadute, notte->punti, carriera.livello(), carriera.addestramento.spesi(), finale(*notte).titolo.c_str());
                premi_(SDL_SCANCODE_RETURN);                // e poi a casa
            } else if (quadro == Quadro::casa) {
                std::printf("pilota: al Mulino con %d marchi, %zu armi e %zu pezzi\n", carriera.casa.marchi, carriera.casa.rastrelliera.size(), carriera.casa.cassetto.size());
                da_solo = 0, prova = immagini + 20;
            } else if (quadro == Quadro::fine) {
                if (immagini % 12 == 0) std::printf("pilota: riga %d, %s in %d s, %s\n", notte ? notte->riga : -1, partita->mondo.esito == Esito::vinta ? "superato" : "caduto", partita->passi / TIC, pagella ? std::string(1, pagella->voto).c_str() : "-"), std::fflush(stdout), premi_(SDL_SCANCODE_RETURN);
            } else premi_(SDL_SCANCODE_RETURN);
        }
        Ingresso mano;                                      // ciò che arriva all'editor in questo giro
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) vivo = false;
            if (quadro == Quadro::editor) {
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) finestra.converti(e);
                // conta dov'era il mouse premendo, non dov'è adesso
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) mano.preme = true, mano.x = static_cast<int>(std::floor(e.button.x)), mano.y = static_cast<int>(std::floor(e.button.y));
                if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) rilascio = true;
                if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.y != 0) mano.rotella += e.wheel.y > 0 ? 1 : -1;
                if (e.type == SDL_EVENT_TEXT_INPUT) mano.testo += e.text.text;
                if (e.type == SDL_EVENT_KEY_DOWN) {
                    constexpr std::pair<SDL_Scancode, int> SPECIALI[] = {{SDL_SCANCODE_RETURN, t_invio}, {SDL_SCANCODE_KP_ENTER, t_invio}, {SDL_SCANCODE_ESCAPE, t_esc}, {SDL_SCANCODE_DELETE, t_canc}, {SDL_SCANCODE_BACKSPACE, t_indietro}, {SDL_SCANCODE_TAB, t_tab}, {SDL_SCANCODE_F1, t_f1}, {SDL_SCANCODE_F5, t_f5}, {SDL_SCANCODE_F6, t_f6}, {SDL_SCANCODE_F7, t_f7}, {SDL_SCANCODE_KP_PLUS, t_piu}, {SDL_SCANCODE_KP_MINUS, t_meno}};
                    const auto q = std::find_if(std::begin(SPECIALI), std::end(SPECIALI), [&](const auto& p) { return p.first == e.key.scancode; });
                    const SDL_Keycode c = SDL_GetKeyFromScancode(e.key.scancode, SDL_KMOD_NONE, false);      // la lettera della tastiera di chi disegna, senza maiuscole
                    if (q != std::end(SPECIALI)) mano.tasti.push_back(q->second); else if (c > 32 && c < 127) mano.tasti.push_back(static_cast<int>(c));
                    if (e.key.scancode != SDL_SCANCODE_F2 && e.key.scancode != SDL_SCANCODE_F3 && e.key.scancode != SDL_SCANCODE_F11 && e.key.scancode != SDL_SCANCODE_F12) continue;
                }
            }
            if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad) pad = SDL_OpenGamepad(e.gdevice.which);
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED && pad) SDL_CloseGamepad(pad), pad = nullptr;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && quadro == Quadro::gioco && !prova && opz.imp.pausa) passa(Quadro::pausa);
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) tenuti.fill(false), audio.sordina(opz.imp.sordina && !prova);
            if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED) audio.sordina(false);
            if (e.type == SDL_EVENT_MOUSE_MOTION && quadro == Quadro::gioco) mx += e.motion.xrel, my += e.motion.yrel;
            // ogni comando fisico diventa un numero, e il numero un'azione: quella che chi gioca gli ha dato
            int codice = 0;
            bool premuto = false, col_pad = false;
            if ((e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) || e.type == SDL_EVENT_KEY_UP) codice = static_cast<int>(e.key.scancode), premuto = e.type == SDL_EVENT_KEY_DOWN;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) codice = tasto::MOUSE + e.button.button, premuto = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            if (e.type == SDL_EVENT_MOUSE_WHEEL && e.wheel.y != 0) codice = e.wheel.y > 0 ? tasto::ROTELLA_SU : tasto::ROTELLA_GIU, premuto = true;
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) codice = 1 + e.gbutton.button, premuto = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN, col_pad = true;
            if (e.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) {      // un grilletto è un tasto: scatta a un terzo, torna su più in alto
                const int quale = e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? 1 : 2;
                const bool era = (grilletti & quale) != 0, ora_giu = e.gaxis.value > (era ? 6000 : 10000);
                if (ora_giu != era) grilletti ^= quale, codice = quale == 1 ? tasto::GRILLETTO_S : tasto::GRILLETTO_D, premuto = ora_giu, col_pad = true;
            }
            if (quadro == Quadro::impostazioni && attende && codice && premuto) {       // il tasto nuovo
                if (codice == SDL_SCANCODE_ESCAPE || (col_pad && codice == 1 + SDL_GAMEPAD_BUTTON_START)) attende = false, detto.clear();
                else if ((posto == 2) != col_pad) detto = posto == 2 ? "In questa colonna va un pulsante del gamepad." : "In questa colonna va un tasto della tastiera o del mouse.";
                else if (!col_pad && ((codice >= SDL_SCANCODE_F1 && codice <= SDL_SCANCODE_F12) || codice == SDL_SCANCODE_LGUI || codice == SDL_SCANCODE_RGUI)) detto = "I tasti funzione servono al programma: scegline un altro.";
                else {
                    const int di = opz.imp.di_chi(codice, col_pad), io = voce;
                    opz.imp.assegna(static_cast<Azione>(io), posto, codice), attende = false, partita->applica(), audio.suona("monta", 0.6f);
                    detto = di >= 0 && di != io ? std::string("Era di «") + nome(static_cast<Azione>(di)) + "»: adesso è qui." : "";
                    if (const int s = opz.imp.senza(); s >= 0) detto += std::string(detto.empty() ? "" : " ") + "«" + nome(static_cast<Azione>(s)) + "» è rimasta senza tasto.";
                }
                continue;
            }
            if (const int az = codice ? opz.imp.di_chi(codice, col_pad) : -1; az >= 0 && (quadro == Quadro::gioco || !premuto)) {
                using A = Azione;
                const auto che = static_cast<A>(az);
                const bool rotella = codice == tasto::ROTELLA_SU || codice == tasto::ROTELLA_GIU;
                tenuti[static_cast<std::size_t>(az)] = premuto && !rotella;
                if (quadro == Quadro::gioco) {
                    const Giocatore& g = partita->mondo.g;
                    if (che == A::coltello && opz.imp.destro && g.arma().modello == Modello::fucile && !rotella) {
                        if (premuto) coltello_da = ora;
                        else if (coltello_da >= 0) { if (ora - coltello_da < 0.18) tasti.coltello = true; coltello_da = -1; }
                    } else if (premuto) switch (che) {
                        case A::spara: tasti.spara = true; break;
                        case A::mira: if (opz.imp.mira) mira_ferma = !mira_ferma; if (g.arma().modello != Modello::fucile) partita->scena.messaggio("Si prende la mira solo con il fucile"); break;
                        case A::coltello: tasti.coltello = true; break;
                        case A::granata: tasti.granata = true; break;
                        case A::ricarica: tasti.ricarica = true; break;
                        case A::usa: if (const Postazione* q = davanti_a()) usa_in_casa(*q); else tasti.usa = tiene = true; break;
                        case A::salta: tasti.salta = true; break;
                        case A::alterna: basso_fisso = !basso_fisso; break;
                        case A::cura: tasti.cura = true; break;
                        case A::trascina: tasti.trascina = true; break;
                        case A::arma1: case A::arma2: case A::arma3: tasti.impugna = az - static_cast<int>(A::arma1); break;
                        case A::precedente: case A::seguente: {          // con l'occhio alla lente cambiano l'ingrandimento, non l'arma
                            const int verso = che == A::seguente ? 1 : -1;
                            if (g.ottica > 0.5f && g.lenti() > 1) tasti.lente = -verso; else tasti.impugna = g.seguente(verso);
                            break;
                        }
                        case A::pianta: pianta = !pianta; if (partita->scuola) partita->scuola->gesto(Istruttore::pianta); break;
                        case A::zaino:
                            if (partita->mondo.esito != Esito::in_corso || in_casa) break;
                            if (partita->scuola) partita->scuola->gesto(Istruttore::zaino);
                            audio.suona("impugna", 0.5f), passa(Quadro::zaino), voce = partita->mondo.g.mano;
                            break;
                        default: break;
                    }
                    if (premuto) partita->scena.col_pad = da_pad = col_pad;
                    if (codice != SDL_SCANCODE_ESCAPE) continue;
                }
            }
            if (quadro == Quadro::materiali && (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL)) {
                float x = 0, y = 0;
                finestra.mouse(x, y);
                const int quanti = static_cast<int>(gruppi.size()), q = partita->scena.sotto_m(quanti, Scena::RIGA_C, scorre, static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL) scorre = std::clamp(scorre + (e.wheel.y > 0 ? -3 : 3), 0, std::max(0, quanti - Scena::RIGHE_C));
                else if (q >= 0) voce = q, detto.clear(), audio.suona("scatto", 0.5f);
                continue;
            }
            if (quadro == Quadro::mod && (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL)) {
                float x = 0, y = 0;
                finestra.mouse(x, y);
                const int quanti = static_cast<int>(mods.tutte().size()), q = partita->scena.sotto_m(quanti, Scena::RIGA_M, scorre, static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL) scorre = std::clamp(scorre + (e.wheel.y > 0 ? -1 : 1), 0, std::max(0, quanti - Scena::RIGHE_M));
                else if (q >= 0) {
                    const bool gia = q == voce;
                    voce = q, detto.clear();
                    if (gia || x < 54) accendi_mod(); else audio.suona("scatto", 0.5f);
                }
                continue;
            }
            if (quadro == Quadro::impostazioni && (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL)) {
                float x = 0, y = 0;
                finestra.mouse(x, y);
                const Scena::Punto_i q = partita->scena.sotto_i(opz.imp, capitolo, scorre, static_cast<int>(x), static_cast<int>(y));
                if (e.type == SDL_EVENT_MOUSE_WHEEL) { scorri(e.wheel.y > 0 ? -1 : 1); continue; }
                if (q.capitolo >= 0) pagina_i(q.capitolo);
                else if (q.voce >= 0) {
                    voce = q.voce, detto.clear();
                    if (capitolo == static_cast<int>(Capitolo_i::comandi)) { if (q.posto >= 0) posto = q.posto, conferma_i(); else if (voce == partita->scena.voci_i(capitolo) - 1) conferma_i(); }
                    else if (voce == partita->scena.voci_i(capitolo) - 1) conferma_i();
                    else if (q.posto) regola_i(e.button.button == SDL_BUTTON_RIGHT ? -q.posto : q.posto);
                }
                continue;
            }
            SDL_Scancode t = SDL_SCANCODE_UNKNOWN;
            if (e.type == SDL_EVENT_KEY_DOWN) t = e.key.scancode;
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                switch (e.gbutton.button) {                  // nei menu; giocando i pulsanti sono già diventati azioni
                    case SDL_GAMEPAD_BUTTON_DPAD_UP: t = SDL_SCANCODE_UP; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: t = SDL_SCANCODE_DOWN; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: t = SDL_SCANCODE_LEFT; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: t = SDL_SCANCODE_RIGHT; break;
                    case SDL_GAMEPAD_BUTTON_BACK: t = SDL_SCANCODE_I; break;
                    case SDL_GAMEPAD_BUTTON_START: t = SDL_SCANCODE_ESCAPE; break;
                    case SDL_GAMEPAD_BUTTON_SOUTH: t = SDL_SCANCODE_RETURN; break;
                    case SDL_GAMEPAD_BUTTON_WEST: t = SDL_SCANCODE_DELETE; break;
                    case SDL_GAMEPAD_BUTTON_NORTH: t = SDL_SCANCODE_E; break;
                    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: t = SDL_SCANCODE_PAGEUP; break;
                    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: t = SDL_SCANCODE_PAGEDOWN; break;
                    case SDL_GAMEPAD_BUTTON_EAST: t = SDL_SCANCODE_ESCAPE; break;
                    default: break;
                }
            }
            if (t == SDL_SCANCODE_E && e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && quadro == Quadro::fascicolo) t = SDL_SCANCODE_DELETE;
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e.type == SDL_EVENT_KEY_DOWN) partita->scena.col_pad = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            if (t == SDL_SCANCODE_UNKNOWN) continue;
            if (t == SDL_SCANCODE_F11 || (t == SDL_SCANCODE_RETURN && (e.type == SDL_EVENT_KEY_DOWN && (e.key.mod & SDL_KMOD_ALT)))) { opz.imp.intero = !opz.imp.intero, finestra.regola(schermo(opz.imp)); continue; }
            if (t == SDL_SCANCODE_F2) {                       // confronto immediato delle palette e delle serie
                opz.imp.aspetto = (opz.imp.aspetto + 1) % static_cast<int>(partita->scena.aspetti().size()), partita->applica();
                partita->scena.messaggio(partita->scena.aspetti()[static_cast<std::size_t>(opz.imp.aspetto)].nome);
            }
            if (t == SDL_SCANCODE_F3) opz.imp.misure = !opz.imp.misure;
            if (t == SDL_SCANCODE_F12) {
                const std::string f = "officina-" + std::to_string(std::time(nullptr)) + ".bmp";
                const Palette& tinte = quadro == Quadro::mappa || quadro == Quadro::finale || (quadro == Quadro::titolo && foglio == 0) ? cartina.palette() : partita->scena.palette();
                try { tela.salva_bmp(cartella_foto() + f, tinte), partita->scena.messaggio("Salvata fra le immagini: " + f); }
                catch (const std::exception&) { partita->scena.messaggio("Non riesco a salvare l'istantanea"); }
            }
            if (quadro == Quadro::gioco) {
                if (a_zonzo && (t == SDL_SCANCODE_ESCAPE || t == SDL_SCANCODE_F6)) { torna_all_editor(); continue; }
                if (t == SDL_SCANCODE_ESCAPE && tiro.aperto()) tiro.smetti(partita->mondo), audio.suona("chiusa", 0.5f);
                else if (t == SDL_SCANCODE_ESCAPE) passa(Quadro::pausa);
            } else if (quadro == Quadro::casa) {
                using P = Pannello;
                if (pannello.che == P::partenza && pannello.partenze()[static_cast<std::size_t>(pannello.voce)] == P::p_seme) {
                    const int cifra = t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_0 ? (t - SDL_SCANCODE_1 + 1) % 10 : t >= SDL_SCANCODE_KP_1 && t <= SDL_SCANCODE_KP_0 ? (t - SDL_SCANCODE_KP_1 + 1) % 10 : -1;
                    if (cifra >= 0 && pannello.seme <= SEME_MASSIMO / 10) pannello.seme = std::min(SEME_MASSIMO, pannello.seme * 10 + cifra), audio.suona("scatto", 0.4f);
                    if (t == SDL_SCANCODE_BACKSPACE) pannello.seme /= 10;
                }
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) al_pannello(P::su);
                else if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) al_pannello(P::giu);
                else if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) al_pannello(P::sx);
                else if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) al_pannello(P::dx);
                else if (t == SDL_SCANCODE_TAB || t == SDL_SCANCODE_PAGEUP || t == SDL_SCANCODE_PAGEDOWN) al_pannello(P::passa);
                else if (t == SDL_SCANCODE_DELETE || (t == SDL_SCANCODE_BACKSPACE && pannello.che != P::partenza)) al_pannello(P::getta);
                else if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE || t == SDL_SCANCODE_E) al_pannello(P::conferma);
                else if (t == SDL_SCANCODE_ESCAPE) al_pannello(P::indietro);
                if (!vivo) break;
            } else if (quadro == Quadro::zaino) {            // tre armi sopra, sei tasche sotto; nel secondo foglio, quattro abiti
                Mondo& m = partita->mondo;
                const int era = voce;
                if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) voce = voce < 3 ? (voce + 2) % 3 : voce < 9 ? 3 + (voce - 3 + 5) % 6 : 9 + (voce - 9 + 3) % 4;
                if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) voce = voce < 3 ? (voce + 1) % 3 : voce < 9 ? 3 + (voce - 3 + 1) % 6 : 9 + (voce - 9 + 1) % 4;
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = voce < 3 ? 3 + voce * 2 : voce < 9 ? 9 + (voce - 3) * 2 / 3 : std::min(2, voce - 9);
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = voce < 3 ? 9 + voce : voce < 9 ? (voce - 3) / 2 : 3 + (voce - 9) * 3 / 2;
                if (t == SDL_SCANCODE_TAB || t == SDL_SCANCODE_PAGEUP || t == SDL_SCANCODE_PAGEDOWN) voce = voce < 9 ? 9 : m.g.mano;
                if (t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_3) voce = t - SDL_SCANCODE_1;
                if (voce != era) audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE || t == SDL_SCANCODE_E) {
                    if (voce >= 9) {}
                    else if (voce >= 3) partita->gesto([&] { m.usa_tasca(voce - 3); });
                    else if (m.g.armi[static_cast<std::size_t>(voce)].c_e()) tasti.impugna = voce, passa(Quadro::gioco);
                }
                if (t == SDL_SCANCODE_DELETE || t == SDL_SCANCODE_BACKSPACE) partita->gesto([&] { if (voce >= 9) m.lascia_veste(voce - 9); else if (voce >= 3) m.lascia_tasca(voce - 3); else m.lascia_arma(voce); });
                if (t == SDL_SCANCODE_ESCAPE || (premuto && (codice == opz.imp.tasti[static_cast<std::size_t>(Azione::zaino)].at(col_pad ? 2 : 0) || codice == opz.imp.tasti[static_cast<std::size_t>(Azione::zaino)].at(col_pad ? 2 : 1)))) passa(Quadro::gioco);
            } else if (quadro == Quadro::fascicolo) {
                const int era = pagina * 100 + scelto, righe = pagina == Scena::fg_perizie ? 5 : 6, capitoli = static_cast<int>(Capitolo::QUANTI);
                const bool su = t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W, giu = t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S, sx = t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A, dx = t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D;
                const bool indietro = t == SDL_SCANCODE_PAGEUP || (t == SDL_SCANCODE_TAB && (e.key.mod & SDL_KMOD_SHIFT)), avanti_ = t == SDL_SCANCODE_TAB || t == SDL_SCANCODE_PAGEDOWN;
                const bool armi = pagina == Scena::fg_armi, griglia = armi || pagina == Scena::fg_perizie || pagina == Scena::fg_raccolta;
                if (indietro || avanti_ || (!griglia && (sx || dx))) pagina = (pagina + (indietro || (!griglia && sx) ? Scena::FOGLI - 1 : 1)) % Scena::FOGLI, scelto = 0;
                else if (armi) {                            // su e giù l'arma, di lato la finitura fra quelle guadagnate
                    if (su || giu) scelto = scelto / MODELLI * MODELLI + (scelto % MODELLI + (giu ? 1 : MODELLI - 1)) % MODELLI;
                    if (t == SDL_SCANCODE_E) scelto = (scelto + MODELLI) % (2 * MODELLI);       // l'arma, o il catalogo delle sue sezioni
                    const auto m = static_cast<Modello>(scelto % MODELLI + 1);
                    if ((sx || dx) && scelto < MODELLI) {
                        const int quante = carriera.confidenza(m) + 1;
                        carriera.rifinisci(m, (carriera.finiture[static_cast<std::size_t>(m)] + (dx ? 1 : quante - 1)) % quante), salva_profilo(), audio.suona(quante > 1 ? "monta" : "chiusa", 0.45f);
                    }
                    if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) {
                        if (scelto < MODELLI && carriera.preferisci(m)) audio.suona("impugna", 0.7f), salva_profilo();
                        else audio.suona("chiusa", 0.5f);
                    }
                }
                else if (griglia) {                         // le perizie si leggono per colonne, i reperti per righe
                    int riga = pagina == Scena::fg_perizie ? scelto % 5 : scelto / 5, col = pagina == Scena::fg_perizie ? scelto / 5 : scelto % 5;
                    riga = (riga + (giu ? 1 : su ? righe - 1 : 0)) % righe, col = (col + (dx ? 1 : sx ? 4 : 0)) % 5;
                    scelto = pagina == Scena::fg_perizie ? col * 5 + riga : riga * 5 + col;
                }
                else if (pagina == Scena::fg_obiettivi && (su || giu)) scelto = (scelto + (giu ? 1 : capitoli - 1)) % capitoli;
                else if (const int quante = pagina == Scena::fg_voci ? static_cast<int>(Scena::raccolte(carriera).size()) : 0; quante && (su || giu)) scelto = (scelto + (giu ? 1 : quante - 1)) % quante;
                if (era != pagina * 100 + scelto) audio.suona("scatto", 0.5f), conferma = false;
                if (pagina == Scena::fg_perizie && (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE)) {
                    if (carriera.impara(scelto)) audio.suona("raro2", 0.6f), aggiorna(), salva_profilo(), salva(), annuncia(cronista.carriera());
                    else audio.suona("chiusa", 0.5f);
                    conferma = false;
                }
                if (pagina == Scena::fg_perizie && (t == SDL_SCANCODE_DELETE || t == SDL_SCANCODE_BACKSPACE) && carriera.addestramento.spesi()) {
                    if (conferma) carriera.dimentica(), aggiorna(), salva_profilo(), salva(), audio.suona("monta", 0.6f);
                    conferma = !conferma;
                }
                if (t == SDL_SCANCODE_ESCAPE || t == SDL_SCANCODE_F) passa(ritorno);
            } else if (quadro == Quadro::mappa) {
                const int k = static_cast<int>(notte->piani[static_cast<std::size_t>(notte->riga)].size());
                const int d = t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W || t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A ? k - 1 : t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S || t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D ? 1 : 0;
                if (d) { do colonna = (colonna + d) % k; while (!notte->aperto(colonna)); audio.suona("scatto", 0.5f), avviso.clear(); }
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) audio.suona("leva", 0.7f), notte->entra(colonna), salva(), apri_piano();
                else if (t == SDL_SCANCODE_E) banco = notte->banco(), passa(Quadro::bottega);
                else if (t == SDL_SCANCODE_F || t == SDL_SCANCODE_PAGEDOWN) al_fascicolo();
                else if (t == SDL_SCANCODE_C) audio.suona("scatto", 0.7f), copia_riepilogo();
                else if (t == SDL_SCANCODE_R || t == SDL_SCANCODE_DELETE) {
                    if (notte->riposa()) audio.suona("riposo", 0.8f), avviso = "Dormi tre quarti d'ora con la schiena al muro.", salva();
                    else audio.suona("chiusa", 0.5f), avviso = "Sei già in piedi: non ti serve riposo.";
                } else if (t == SDL_SCANCODE_ESCAPE) lascia_notte(), viaggio = Corredo{}, passa(Quadro::titolo);
                if (!vivo) break;
            } else if (quadro == Quadro::materiali) {
                const int quanti = static_cast<int>(gruppi.size());
                auto vai = [&](int d, bool gira) { voce = gira ? (voce + d + quanti) % quanti : std::clamp(voce + d, 0, quanti - 1), detto.clear(), audio.suona("scatto", 0.5f); };
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) vai(-1, true);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) vai(1, true);
                if (t == SDL_SCANCODE_PAGEUP) vai(-Scena::RIGHE_C, false);
                if (t == SDL_SCANCODE_PAGEDOWN) vai(Scena::RIGHE_C, false);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) copia_gruppo();
                if (t == SDL_SCANCODE_O && !apri_cartella(accanto + "materiali")) detto = "La cartella è " + accanto + "materiali";
                scorre = std::clamp(scorre, std::max(0, voce - Scena::RIGHE_C + 1), voce);
                if (t == SDL_SCANCODE_ESCAPE) passa(Quadro::mod), voce = std::max(0, std::min(voce_mod, static_cast<int>(mods.tutte().size()) - 1)), scorre = std::max(0, voce - Scena::RIGHE_M + 1), detto.clear();
            } else if (quadro == Quadro::mod) {
                const int quanti = static_cast<int>(mods.tutte().size());
                auto vai = [&](int d) { if (quanti) voce = (voce + d + quanti) % quanti, detto.clear(), audio.suona("scatto", 0.5f); };
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) vai(-1);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) vai(1);
                if (t == SDL_SCANCODE_PAGEUP && mods.sposta(static_cast<std::size_t>(voce), -1)) --voce, audio.suona("leva", 0.4f);
                if (t == SDL_SCANCODE_PAGEDOWN && mods.sposta(static_cast<std::size_t>(voce), 1)) ++voce, audio.suona("leva", 0.4f);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) accendi_mod();
                if (t == SDL_SCANCODE_R) {
                    const std::string id = quanti ? mods.tutte()[static_cast<std::size_t>(voce)].id : "";
                    mods.cerca(), mod_rilette = true, voce = 0, detto = "Cartelle rilette.";
                    for (std::size_t k = 0; k < mods.tutte().size(); ++k) if (mods.tutte()[k].id == id) voce = static_cast<int>(k);
                    audio.suona("scatto", 0.7f);
                }
                if (t == SDL_SCANCODE_N) {
                    const std::string c = mods.nuova();
                    if (c.empty()) detto = "Non riesco a scrivere in " + mods.cartella(), audio.suona("chiusa", 0.5f);
                    else {
                        mods.cerca(), detto = "Fatta: " + c + ". Dentro c'è LEGGIMI.txt.", audio.suona("monta", 0.6f);
                        for (std::size_t k = 0; k < mods.tutte().size(); ++k) if (std::filesystem::path(mods.tutte()[k].cartella) == std::filesystem::path(c)) voce = static_cast<int>(k);
                    }
                }
                if (t == SDL_SCANCODE_C) { ai_materiali(); continue; }
                if (t == SDL_SCANCODE_O && !apri_cartella(mods.cartella())) detto = "La cartella è " + mods.cartella();
                scorre = std::clamp(scorre, std::max(0, voce - Scena::RIGHE_M + 1), voce);
                if (t == SDL_SCANCODE_ESCAPE) lascia_mod();
            } else if (quadro == Quadro::impostazioni) {
                const bool comandi = capitolo == static_cast<int>(Capitolo_i::comandi);
                const int k = static_cast<int>(Capitolo_i::QUANTI);
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) scorri(-1);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) scorri(1);
                if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) { if (comandi) posto = (posto + 2) % 3, audio.suona("scatto", 0.4f); else regola_i(-1); }
                if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) { if (comandi) posto = (posto + 1) % 3, audio.suona("scatto", 0.4f); else regola_i(1); }
                if (t == SDL_SCANCODE_PAGEUP || (t == SDL_SCANCODE_TAB && (e.key.mod & SDL_KMOD_SHIFT))) pagina_i((capitolo + k - 1) % k);
                else if (t == SDL_SCANCODE_PAGEDOWN || t == SDL_SCANCODE_TAB) pagina_i((capitolo + 1) % k);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) conferma_i();
                if (t == SDL_SCANCODE_DELETE || t == SDL_SCANCODE_BACKSPACE) serie_i();
                if (t == SDL_SCANCODE_ESCAPE) passa(ritorno_i);
            } else if (quadro == Quadro::editor) {          // ha già avuto i suoi tasti
            } else if (quadro == Quadro::finale) {
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = (voce + 2) % 3, audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = (voce + 1) % 3, audio.suona("scatto", 0.5f);
                const bool conferma_ = t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE;
                if (conferma_ && voce == 1) audio.suona("scatto", 0.7f), copia_riepilogo();
                else if (conferma_ || t == SDL_SCANCODE_ESCAPE) {
                    const bool a_casa = voce == 0 && t != SDL_SCANCODE_ESCAPE;
                    lascia_notte(), viaggio = Corredo{}, rigore_scelto = std::clamp(rigore_scelto, 0, carriera.aperti() - 1);
                    if (a_casa) { al_mulino(); if (!vivo) break; } else passa(Quadro::titolo);
                }
            } else if (quadro == Quadro::bottega) {
                auto prosegui = [&] { if (in_notte) salva(), passa(Quadro::mappa); else riparte(); };
                const int k = static_cast<int>(banco.size()) + 1;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = (voce + k - 1) % k, audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = (voce + 1) % k, audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE || t == SDL_SCANCODE_E) {
                    if (voce == k - 1) prosegui();
                    else if (Offerta& o = banco[static_cast<std::size_t>(voce)]; in_notte ? notte->acquista(banco, static_cast<std::size_t>(voce)) : compra(cliente, o)) audio.suona(o.tipo == Offerta::arma ? "raro" + std::to_string(static_cast<int>(o.pezzo.rarita)) : "tesoro", 0.7f), annuncia(in_notte ? cronista.notte(*notte, true) : cronista.compra());
                    else audio.suona("chiusa", 0.5f);
                }
                if (t == SDL_SCANCODE_ESCAPE) prosegui();
                if (!vivo) break;
            } else {
                const int k = static_cast<int>(voci().size());
                if (const std::string che = voci()[static_cast<std::size_t>(voce)].nome; che == "Seme" || che == "Seme della notte") {
                    int& numero = che == "Seme" ? opz.scelta.seme : seme_scelto;
                    const int minimo = che == "Seme" ? 1 : 0;
                    const int cifra = t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_0 ? (t - SDL_SCANCODE_1 + 1) % 10 : t >= SDL_SCANCODE_KP_1 && t <= SDL_SCANCODE_KP_0 ? (t - SDL_SCANCODE_KP_1 + 1) % 10 : -1;
                    if (cifra >= 0 && (!scrive || numero <= SEME_MASSIMO / 10)) numero = std::clamp((scrive ? numero * 10 : 0) + cifra, minimo, SEME_MASSIMO), scrive = true;
                    if (t == SDL_SCANCODE_BACKSPACE) numero = std::max(minimo, numero / 10), scrive = numero > minimo;
                }
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_RETURN) scrive = false;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_DOWN) sovrascrive = false;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = (voce + k - 1) % k;
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = (voce + 1) % k;
                if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) cambia(-1);
                if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) cambia(1);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) scegli();
                if (t == SDL_SCANCODE_ESCAPE && foglio == 4) foglio = 1, voce = 6;
                else if (t == SDL_SCANCODE_ESCAPE && foglio) foglio = 0, voce = 0;
                else if (t == SDL_SCANCODE_ESCAPE && quadro == Quadro::pausa) passa(Quadro::gioco);
            }
        }

        // --- comandi tenuti premuti
        Comandi c = tasti;
        if (quadro == Quadro::gioco) {
            using A = Azione;
            const Impostazioni& i = opz.imp;
            auto tenuto = [&](A q) { return tenuti[static_cast<std::size_t>(q)]; };
            auto cento = [](int v) { return static_cast<float>(v) / 100.0f; };
            const Giocatore& g = partita->mondo.g;
            c.avanti = static_cast<float>(tenuto(A::avanti)) - static_cast<float>(tenuto(A::indietro));
            c.lato = static_cast<float>(tenuto(A::destra)) - static_cast<float>(tenuto(A::sinistra));
            c.corri = tenuto(A::cammina) == (i.corsa != 0);  // si corre di norma, Maiusc per camminare in silenzio; o il contrario
            c.trattiene = tenuto(A::cammina);
            c.abbassati = tenuto(A::abbassati) || basso_fisso;
            c.spara |= tenuto(A::spara);
            if (g.arma().modello != Modello::fucile || partita->mondo.esito != Esito::in_corso) mira_ferma = false, coltello_da = -1;
            c.mira = i.mira ? mira_ferma : tenuto(A::mira);
            c.mira |= coltello_da >= 0 && ora - coltello_da >= 0.18;
            tiene = tiene && (a_mano || tenuto(A::usa));
            c.usa |= tiene;
            const float freccia = (static_cast<float>(tenuto(A::gira_destra)) - static_cast<float>(tenuto(A::gira_sinistra))) * 2.4f * static_cast<float>(dt), s = 0.0022f;
            const float nella_lente = g.ottica > 0 ? (1.0f + (cento(i.mouse_lente) - 1.0f) * g.ottica) / g.zoom() : 1.0f;       // a schermo la vista scorre uguale a ogni ingrandimento
            partita->scena.gira += (mx * s * cento(i.mouse_x) + freccia) * nella_lente, partita->scena.alza -= my * s * cento(i.mouse_y) * nella_lente * (i.mouse_giu ? -1.0f : 1.0f);
            mx = my = 0;
            if (pad) {
                const float morta = cento(i.pad_zona);
                auto asse = [&](SDL_GamepadAxis q) { const float v = static_cast<float>(SDL_GetGamepadAxis(pad, q)) / 32767.0f; return std::abs(v) < morta ? 0.0f : (v - std::copysign(morta, v)) / (1.0f - morta); };
                const bool sc = i.pad_scambia != 0;
                c.lato = std::clamp(c.lato + asse(sc ? SDL_GAMEPAD_AXIS_RIGHTX : SDL_GAMEPAD_AXIS_LEFTX), -1.0f, 1.0f), c.avanti = std::clamp(c.avanti - asse(sc ? SDL_GAMEPAD_AXIS_RIGHTY : SDL_GAMEPAD_AXIS_LEFTY), -1.0f, 1.0f);
                const float rx = asse(sc ? SDL_GAMEPAD_AXIS_LEFTX : SDL_GAMEPAD_AXIS_RIGHTX), ry = asse(sc ? SDL_GAMEPAD_AXIS_LEFTY : SDL_GAMEPAD_AXIS_RIGHTY) * (i.pad_giu ? -1.0f : 1.0f);
                partita->scena.gira += rx * std::abs(rx) * 3.4f * cento(i.pad_x) * nella_lente * static_cast<float>(dt), partita->scena.alza -= ry * std::abs(ry) * 1.8f * cento(i.pad_y) * nella_lente * static_cast<float>(dt);
                if (i.vibra && da_pad) {                     // il calcio dell'arma, la ferita, lo scoppio
                    const auto forte = [&](float v) { return static_cast<Uint16>(65535.0f * v * cento(i.vibra)); };
                    if (g.da_ferita < 3) SDL_RumbleGamepad(pad, forte(0.7f), forte(0.4f), 160);
                    else if (g.da_sparo < 2) SDL_RumbleGamepad(pad, forte(std::min(0.6f, 0.12f * g.mia().calcio)), forte(0.35f), 70);
                }
            }
        }
        if (prova && da_solo && quadro == Quadro::gioco) {
            if (partita->passi == 0) chi_guida = Pilota(static_cast<std::uint32_t>(da_solo + 31 * immagini));
            for (int i = 0; i < TIC && partita->mondo.esito == Esito::in_corso; ++i) passo(chi_guida.decidi(partita->mondo));
            if (partita->passi > 15 * 60 * TIC) {           // un piano così lungo vuol dire che qualcosa lo tiene fermo: si dice dove, e la prova finisce
                const Mondo& m = partita->mondo;
                std::printf("pilota: FERMO, notte %u riga %d, in %.2f %.2f %.2f, %d vivi, salute %d, chiavi %d, leva %d\n", notte ? notte->seme : 0u, notte ? notte->riga : -1, m.g.p.x, m.g.p.y, m.g.p.z, m.vive(), m.g.salute, m.g.chiavi, m.leva);
                da_solo = 0, prova = immagini + 2;
            }
        } else if (prova && quadro == Quadro::gioco && !avanti && !a_mano && fermo_a.empty()) c.avanti = 0.6f, c.spara = immagini % 90 > 50, partita->scena.gira += 0.02f;

        // --- passi di simulazione
        if (quadro == Quadro::gioco) {
            resto += dt * TIC * opz.imp.velocita / 100.0;   // il tic resta quello: ne passano di più o di meno al secondo
            for (; resto >= 1.0; resto -= 1.0) {
                c.gira = partita->scena.gira, c.alza = partita->scena.alza, partita->scena.gira = partita->scena.alza = 0;
                passo(c);
                if (in_casa) {
                    saluta(partita->mondo);
                    if (++da_battuta > 6 * TIC) battuta.clear(), chi_parla = -1;
                    if (tiro.tic(partita->mondo)) {
                        const bool primato = segna_tiro(carriera, tiro);
                        partita->scena.messaggio(std::to_string(tiro.punti()) + " punti con " + std::to_string(tiro.colpi()) + (tiro.colpi() == 1 ? " colpo" : " colpi") + (primato ? ". Il tuo primato." : ".")), audio.suona(primato ? "raro3" : "raro0", 0.7f), salva_profilo(), annuncia(cronista.carriera());
                    }
                }
                c.salta = c.ricarica = c.usa = c.cura = c.coltello = c.granata = c.trascina = tasti.spara = tasti.salta = tasti.ricarica = tasti.usa = tasti.cura = tasti.coltello = tasti.granata = tasti.trascina = false;
                c.lente = tasti.lente = 0, c.impugna = c.tasca = tasti.impugna = tasti.tasca = -1, c.usa = tiene;
            }
            if (partita->mondo.esito != Esito::in_corso) { if (++da_fine > 110) da_fine = 0, conto(), passa(Quadro::fine); } else da_fine = 0;
        } else {
            partita->scena.gira = partita->scena.alza = 0;
        }

        // --- immagine
        const double d0 = Finestra::secondi();
        if (quadro == Quadro::editor && vivo) {
            if (editor->bozza().versione() != serbata && Finestra::secondi() - da_serbata > 20) serba();      // se il gioco cade, si perdono venti secondi di disegno
            const bool* q = SDL_GetKeyboardState(nullptr);
            const SDL_Keymod mod = SDL_GetModState();
            float x = 0, y = 0;
            finestra.mouse(x, y);
            const SDL_MouseButtonFlags b = SDL_GetMouseState(nullptr, nullptr);
            if (!mano.preme) mano.x = static_cast<int>(std::floor(x)), mano.y = static_cast<int>(std::floor(y));
            mano.sin = (b & SDL_BUTTON_LMASK) != 0, mano.des = (b & SDL_BUTTON_RMASK) != 0, mano.med = (b & SDL_BUTTON_MMASK) != 0;
            mano.maiusc = (mod & SDL_KMOD_SHIFT) != 0, mano.ctrl = (mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0, mano.spazio = q[SDL_SCANCODE_SPACE];
            mano.fx = q[SDL_SCANCODE_RIGHT] - q[SDL_SCANCODE_LEFT], mano.fy = q[SDL_SCANCODE_DOWN] - q[SDL_SCANCODE_UP];
            if (mano.preme) mano.sin = true;                 // un clic più corto di un'immagine: prima si preme, al giro dopo si lascia
            else if (rilascio) mano.lascia = true, rilascio = false;
            const Editor::Chiede che = editor->giro(tela, partita->scena, mano, ora);
            finestra.scrittura(editor->scrive());
            if (editor->appena_salvata()) oggi(), annuncia(cronista.disegna(esamina(editor->bozza().mappa()), static_cast<int>(disegnate(opz.cartella()).size())));
            if (che == Editor::Chiede::scena) scena_editor();
            else if (che == Editor::Chiede::prova) dall_editor(false);
            else if (che == Editor::Chiede::giro) dall_editor(true);
            else if (che == Editor::Chiede::esce) { serba(), editor.reset(), in_editor = false, opz.scelta.disegno.reset(), cerca_luoghi(), passa(Quadro::titolo); }
            if (!vivo) break;
        }
        partita->scena.finiture = carriera.finiture;
        const bool copertina = quadro == Quadro::titolo && foglio == 0, fuori = quadro == Quadro::mappa || quadro == Quadro::finale || copertina;
        const bool sfondo = quadro == Quadro::titolo || (quadro == Quadro::impostazioni && ritorno_i == Quadro::titolo) || quadro == Quadro::mod || quadro == Quadro::materiali;
        if (sfondo) audio.musica(Brano::titolo, 0);
        else if (quadro == Quadro::editor) audio.musica(Brano::mappa, 0);
        else if (quadro == Quadro::finale || (quadro == Quadro::fine && partita->mondo.esito == Esito::vinta)) audio.musica(Brano::uscita, 0);
        else if (quadro == Quadro::casa || (in_casa && quadro == Quadro::gioco)) audio.musica(Brano::mappa, 0);
        else if (quadro == Quadro::mappa || quadro == Quadro::bottega || quadro == Quadro::fine || quadro == Quadro::fascicolo) audio.musica(Brano::mappa, 0);
        if (quadro == Quadro::mappa) cartina.mappa(tela, *notte, colonna, ora, avviso);
        else if (quadro == Quadro::finale) cartina.finale(tela, *notte, ora, voce, {"Torna al Mulino", avviso.find("iepilogo") == std::string::npos ? "Copia il riepilogo" : avviso, "Torna al titolo"});
        else if (copertina) {
            static const Spedizione qualsiasi(1992);
            std::vector<std::pair<std::string, std::string>> v;
            for (const Voce& q : voci()) v.push_back({q.nome, q.valore});
            cartina.copertina(tela, notte ? *notte : qualsiasi, ora, v, voce, {"W A S D  muovi   MOUSE  mira e spara   R  ricarica   E  usa", "V  coltello   G  granata   X  afferra   H  cura   I  inventario", "SPAZIO  salta   CTRL  abbassati   MAIUSC  cammina   TAB  pianta", "F2 aspetto   F11 schermo intero   F12 istantanea   gli altri tasti: Impostazioni"}, avviso);
        } else if (sfondo) {                      // dietro al titolo, una sala del livello
            const Giocatore vero = partita->mondo.g;
            const Mappa::Vista v = partita->vetrina();
            partita->mondo.g.p = v.p, partita->mondo.g.ang = v.ang + 0.20f * std::sin(static_cast<float>(ora) * 0.17f), partita->mondo.g.alzo = v.alzo, partita->mondo.g.da_sparo = 1000;
            ++partita->mondo.tempo;
            partita->scena.disegna(tela, partita->mondo, 1, false);
            partita->mondo.g = vero;
        } else if (quadro != Quadro::fascicolo && quadro != Quadro::editor) {
            partita->scena.disegna(tela, partita->mondo, static_cast<float>(resto), !a_zonzo && (!in_casa || tiro.aperto()));
            if (pianta && quadro == Quadro::gioco) partita->scena.pianta(tela, partita->mondo);
            if (a_zonzo) partita->scena.piccolo.disegna(tela, W / 2, H - 16, "W A S D cammina   E apre   ESC torna all'editor", partita->scena.colore(Scena::osso), Allinea::centro, partita->scena.colore(Scena::nero));
            else if (in_casa && !tiro.aperto()) {
                if (quadro == Quadro::gioco) partita->scena.invito(tela, carriera, davanti_a(), battuta, chi_parla);
            }
            else if (quadro == Quadro::gioco || quadro == Quadro::pausa) {
                partita->scena.interfaccia(tela, partita->mondo, quadro == Quadro::gioco && !pianta);
                if (in_casa) partita->scena.al_tiro(tela, carriera, tiro);
            }
        }
        using S = Scena;
        const S& s = partita->scena;
        if (quadro == Quadro::impostazioni) {
            if (ritorno_i == Quadro::pausa) partita->scena.interfaccia(tela, partita->mondo, true);
            s.impostazioni(tela, opz.imp, capitolo, voce, posto, scorre, attende, detto, lettera);
        }
        else if (quadro == Quadro::materiali) s.materiali(tela, gruppi, voce, scorre, ora, detto);
        else if (quadro == Quadro::mod) {
            bool regole = false;
            for (const Mod& m : mods.tutte()) regole |= m.accesa && m.regole;
            s.mod(tela, mods.tutte(), voce, scorre, detto, firma() != mod_prima || mod_rilette, regole);
        }
        else if (quadro == Quadro::fascicolo) {
            const Fatti f = cronista.fatti(ritorno == Quadro::pausa && !pagella ? &partita->mondo : nullptr, notte ? &*notte : nullptr);
            s.fascicolo(tela, carriera, pagina, scelto, conferma, &f);
        }
        else if (fuori || quadro == Quadro::editor) {}
        else if (quadro == Quadro::casa) s.casa(tela, carriera, pannello);
        else if (quadro == Quadro::zaino) s.zaino(tela, partita->mondo, voce);
        else if (quadro == Quadro::bottega) in_notte ? s.bottega(tela, notte->corredo, banco, voce, notte->riga + 1, "Torna alla mappa") : s.bottega(tela, cliente, banco, voce, cliente.livello);
        else if (quadro != Quadro::gioco) {
            partita->scena.vela(tela, 0, 0, quadro == Quadro::titolo ? 480 : W, H);
            const char* t = foglio == 3 ? "UNA NOTTE NUOVA" : foglio == 4 ? "DOSI" : quadro == Quadro::titolo ? "UN LIVELLO SOLO" : quadro == Quadro::pausa ? "PAUSA" : partita->mondo.esito == Esito::vinta ? partita->scelta.scuola ? "ADESSO SAI COME SI FA" : "SEI FUORI" : "SEI CADUTO";
            s.grande.disegna(tela, 48, 66, t, s.colore(quadro == Quadro::fine && partita->mondo.esito == Esito::persa ? S::rosso : S::bianco), Allinea::sinistra, s.colore(S::nero));
            s.medio.disegna(tela, 48, 98, foglio == 3 ? "Nove piani, tre comandanti, otto ore" : foglio == 4 ? "Cento è come sempre" : partita->mappa.titolo, s.colore(S::ambra), Allinea::sinistra, s.colore(S::nero));
            int y = quadro == Quadro::fine ? 226 : 140;
            const bool scuola = partita->scelta.scuola && quadro == Quadro::fine;
            if (scuola) s.piccolo.disegna(tela, 48, 130, partita->mondo.esito == Esito::vinta ? "Il montacarichi scende: sotto c'è il complesso, e nove piani." : "Le stanze che hai già passato restano vuote.", s.colore(S::osso), Allinea::sinistra, s.colore(S::nero)), s.quaderno(tela, *partita->scuola, 540, 54);
            if (quadro == Quadro::fine && !scuola) {
                const Giocatore& q = partita->mondo.g;
                const Mondo& m = partita->mondo;
                const int sec = partita->passi / TIC, mira = q.sparati ? 100 * q.a_segno / q.sparati : 0;
                char r[160];
                std::snprintf(r, sizeof r, "Tempo %d:%02d    Mira %d%%    Alla testa %d    Moneta %d", sec / 60, sec % 60, mira, q.alla_testa, q.monete);
                s.piccolo.disegna(tela, 48, 130, r, s.colore(S::osso), Allinea::sinistra, s.colore(S::nero));
                // le tre percentuali del 1992
                const std::array<std::pair<const char*, std::pair<int, int>>, 3> conti{{{"NEMICI", {q.abbattuti, static_cast<int>(m.guardie.size())}}, {"SEGRETI", {m.segreti_trovati, m.segreti}}, {"TESORI", {q.tesori, m.tesori}}}};
                for (std::size_t i = 0; i < conti.size(); ++i) {
                    const auto [fatti, totale] = conti[i].second;
                    const int x = 48 + static_cast<int>(i) * 150, cento = totale ? 100 * fatti / totale : 100;
                    s.piccolo.disegna(tela, x, 160, conti[i].first, s.colore(S::osso));
                    s.grande.disegna(tela, x, 174, std::to_string(cento) + "%", s.colore(cento == 100 ? S::ambra : S::bianco), Allinea::sinistra, s.colore(S::nero));
                }
            }
            const auto v = voci();
            for (std::size_t i = 0; i < v.size(); ++i, y += 26) {
                const bool qui = static_cast<int>(i) == voce;
                if (qui) tela.rettangolo_pieno(34, y - 2, 4, 20, s.colore(S::ambra));
                s.medio.disegna(tela, 48, y, v[i].nome, s.colore(qui ? S::bianco : S::osso), Allinea::sinistra, s.colore(S::nero));
                if (!v[i].valore.empty() && v[i].nome != "Aspetto") s.medio.disegna(tela, 300, y, (qui ? "< " : "") + v[i].valore + (qui ? " >" : ""), s.colore(qui ? S::ambra : S::grigio), Allinea::sinistra, s.colore(S::nero));
                if (foglio == 3 && v[i].nome == "Rigore" && qui) y += 20, s.piccolo.disegna(tela, 64, y, rigore(rigore_scelto).testo, s.colore(S::osso));
                if (foglio == 1 && v[i].nome == "Dosi" && opz.scelta.dosi != Dosi{}) y += 20, s.piccolo.disegna(tela, 64, y - 2, "Con le dosi cambiate l'esperienza è un quarto, e i reperti non restano.", s.colore(S::osso));
                if (foglio == 1 && v[i].nome == "Luogo" && opz.scelta.mia()) y += 20, s.piccolo.disegna(tela, 64, y - 2, "Una mappa fatta a mano: l'esperienza è un quarto, e i reperti non restano.", s.colore(S::osso));
                if (v[i].nome == "Aspetto") y += 20, s.medio.disegna(tela, 64, y, v[i].valore, s.colore(qui ? S::ambra : S::grigio), Allinea::sinistra, s.colore(S::nero));
            }
            const char* aiuto[] = {"W A S D  muovi   MOUSE  mira e spara   R  ricarica   E  usa e prendi   1 2 3 o rotella  arma",
                                   "V o tasto destro  coltello   G o tasto centrale  granata   X  afferra, trascina   H  cura",
                                   "SPAZIO  salta   CTRL o C  abbassati   MAIUSC  cammina   I  inventario   TAB  pianta",
                                   "F2  aspetto   F3  misure   F11  schermo intero   F12  istantanea"};
            if (quadro == Quadro::fine && pagella) s.pagella(tela, partita->mondo, *pagella, ora - da_pagella);
            else if (!scuola) for (int r = 0; r < 4; ++r) s.piccolo.disegna(tela, 48, H - 76 + r * 14, aiuto[r], s.colore(S::osso), Allinea::sinistra, s.colore(S::nero));
        }
        // l'avviso di un obiettivo sta dove non copre niente; sulla mappa della notte, nell'inventario e al titolo aspetta
        const bool a_vista = quadro == Quadro::gioco || quadro == Quadro::pausa || quadro == Quadro::fine || quadro == Quadro::bottega || quadro == Quadro::fascicolo || quadro == Quadro::editor || quadro == Quadro::casa;
        if (a_vista && annunci.giro(dt)) audio.suona(obiettivo(annunci.fila.front()).metallo == Metallo::oro ? "obiettivo_oro" : "obiettivo", 0.7f);
        const bool in_fondo = quadro == Quadro::casa || quadro == Quadro::bottega || quadro == Quadro::fascicolo;
        if (a_vista) s.traguardo(tela, annunci, in_fondo ? W - 32 - Annunci::LARGO : quadro == Quadro::editor ? 48 : 16, in_fondo ? H - 66 : quadro == Quadro::editor ? 452 : quadro == Quadro::gioco ? 148 : 4);
        ms_disegno += ((Finestra::secondi() - d0) * 1000 - ms_disegno) * 0.05;
        if (opz.imp.misure) {
            char r[120];
            bool usati[256] = {};
            for (int i = 0; i < W * H; ++i) usati[tela.dati()[i]] = true;
            std::snprintf(r, sizeof r, "%.0f immagini/s   disegno %.1f ms   %d colori   seme %u", 1000.0 / std::max(1.0, ms_giro), ms_disegno, static_cast<int>(std::count(usati, usati + 256, true)), partita->seme);
            s.piccolo.disegna(tela, 18, 14, r, s.colore(S::verde), Allinea::sinistra, s.colore(S::nero));
        }
        const Palette& colori = fuori ? cartina.palette() : s.palette();
        finestra.presenta(tela, colori);
        if (segno.messo() && ++col_segno >= 20) segno.togli();      // si vede e si muove: l'avvio è riuscito
        if (prova && ++immagini >= prova) {
            std::printf("%s | ", partita->mappa.titolo.c_str());
            if (mostra == "fucile") std::printf("fucile: ottica %.2f, ingrandimento %.1f, lama %d, arma %d, tic %d in %.1f s\n", partita->mondo.g.ottica, partita->mondo.g.zoom(), partita->mondo.g.lama, partita->mondo.g.mano, partita->passi, ora - avvio);
            std::printf("prova: %d immagini, giro %.1f ms, disegno %.1f ms, audio %s, %zu suoni\n", immagini, ms_giro, ms_disegno, audio.attivo() ? "attivo" : "assente", audio.quanti());
            tela.salva_bmp(istantanea, colori);
            vivo = false;
        }
    }
    serba();
    if (!prova) if (const std::string e = opz.scrivi(); !e.empty()) annota("Le impostazioni non si salvano: " + e);
    annota("chiuso da chi giocava");
    return 0;
} catch (const std::exception& e) {
    annota(std::string("CHIUSO: ") + e.what());
    std::fprintf(stderr, "Officina: %s\n", e.what());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Officina", e.what(), nullptr);
    return 1;
}
