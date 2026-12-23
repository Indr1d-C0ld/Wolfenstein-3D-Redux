// Officina: finestra, comandi, menu, suoni, scelta e preparazione del livello.
#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>

#include "nucleo/generatore.hpp"
#include "nucleo/pilota.hpp"
#include "piattaforma/audio.hpp"
#include "piattaforma/finestra.hpp"
#include "scena.hpp"

using namespace officina;

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;

// Dove si gioca: una mappa disegnata a mano oppure un livello nuovo dal seme
struct Scelta {
    std::string mappa;                                      // vuota: si genera
    int seme = 1, grandezza = 2, quartiere = -1;
    bool operator==(const Scelta&) const = default;
    Mappa prepara(const std::string& dati) const {
        return mappa.empty() ? genera({static_cast<std::uint32_t>(seme), grandezza, quartiere}) : Mappa::carica(dati + "/mappe/" + mappa + ".map");
    }
};
constexpr std::array<const char*, 3> LUOGHI{"", "fonderia", "quartieri"}, NOMI_LUOGHI{"Livello nuovo", "Fonderia", "Quartieri"}, MISURE{"piccolo", "medio", "grande"};
constexpr std::array<const char*, 4> NOMI_QUARTIERI{"a sorte", "castello", "bunker", "officine"};
constexpr int SEME_MASSIMO = 999999999;

struct Opzioni {
    Scelta scelta;
    int aspetto = 0, nemici = 7, mouse = 10, volume = 8, fov = 82;
    std::string file;
    void leggi() {
        std::ifstream f(file);
        for (std::string n; f >> n;) {
            int v = 0;
            f >> v;
            if (n == "aspetto") aspetto = std::clamp(v, 0, 9);
            if (n == "nemici") nemici = std::clamp(v, 3, 10);
            if (n == "mouse") mouse = std::clamp(v, 1, 30);
            if (n == "volume") volume = std::clamp(v, 0, 10);
            if (n == "fov") fov = std::clamp(v, 66, 106);
            if (n == "luogo") scelta.mappa = LUOGHI[static_cast<std::size_t>(std::clamp(v, 0, 2))];
            if (n == "seme") scelta.seme = std::clamp(v, 1, SEME_MASSIMO);
            if (n == "grandezza") scelta.grandezza = std::clamp(v, 1, 3);
            if (n == "quartiere") scelta.quartiere = std::clamp(v, -1, 2);
        }
    }
    int luogo() const { return static_cast<int>(std::find(LUOGHI.begin(), LUOGHI.end(), scelta.mappa) - LUOGHI.begin()) % 3; }
    void scrivi() const {
        std::ofstream(file) << "aspetto " << aspetto << "\nnemici " << nemici << "\nmouse " << mouse << "\nvolume " << volume << "\nfov " << fov << "\nluogo " << luogo() << "\nseme " << scelta.seme << "\ngrandezza " << scelta.grandezza << "\nquartiere " << scelta.quartiere << "\n";
    }
};

// Dove stanno i dati: accanto all'eseguibile, sopra di lui, o nella cartella corrente
std::string trova_dati(int n, char** a) {
    if (n > 1 && a[1][0] != '-') return a[1];
    const char* base = SDL_GetBasePath();
    const std::string b = base ? base : "";
    for (const std::string& p : {b + "data", b + "../data", b + "../../data", std::string("data")})
        if (std::filesystem::exists(p + "/mappe/fonderia.map")) return p;
    return "data";
}

class Gioco {
public:
    Gioco(const std::string& dati, Opzioni& o, Audio& a, int fili) : opz(o), scelta(o.scelta), mappa(scelta.prepara(dati)), scena(dati, mappa, fili), audio(a), mondo(mappa, 1, 7) {}

    void applica() {
        opz.aspetto = std::clamp(opz.aspetto, 0, static_cast<int>(scena.aspetti().size()) - 1);
        scena.aspetto(opz.aspetto);
        scena.fov = static_cast<float>(opz.fov);
        audio.generale(static_cast<float>(opz.volume) / 10.0f);
    }
    // Lo sfondo del menu: la sala più caratteristica, inquadrata con calma
    Mappa::Vista vetrina() const {
        if (scelta.mappa == "fonderia") return {"", {8.6f, 13.4f, 0.55f}, -0.62f, 0.05f, true};
        for (const char* n : {"refettorio", "caldaia", "celle", "studio", "sala"})
            for (const Mappa::Vista& v : mappa.viste) if (v.nome == n) return v;
        return mappa.viste.empty() ? Mappa::Vista{"", mappa.partenza, mappa.partenza_ang, 0, true} : mappa.viste.front();
    }
    void riparti(const Corredo& corredo) {                  // con ciò che si aveva entrando
        seme = seme * 1664525u + 1013904223u;
        mondo = Mondo(mappa, seme, opz.nemici, corredo);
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
            const float portata = e.suono == Suono::sparo_nemico || e.suono == Suono::scoppio || e.suono == Suono::fischietto || e.suono == Suono::saracinesca || e.suono == Suono::abbaio || e.suono == Suono::ordine || e.suono == Suono::grido ? 9.0f : 4.0f;
            float v = e.forza * (d < 1.0f ? 1.0f : 1.0f / (1.0f + (d - 1.0f) * (d - 1.0f) / (portata * portata) + (d - 1.0f) / portata));
            if (coperto) v *= 0.6f;
            std::string n = nome(e.suono);
            float tono = 0.96f + 0.08f * static_cast<float>(std::rand() % 100) / 100.0f;
            switch (e.suono) {
                case Suono::passo: case Suono::passo_metallo: v *= 0.45f, n += std::to_string(std::rand() % 3); break;
                case Suono::passo_nemico: v *= 0.8f, n += std::to_string(std::rand() % 3); break;
                case Suono::colpo_muro: case Suono::colpo_metallo: v *= 0.6f, n += std::to_string(std::rand() % 3); break;
                case Suono::bossolo: v *= 1.4f, n += std::to_string(std::rand() % 2); break;
                case Suono::sparo: case Suono::sparo_pistola: case Suono::sparo_fucile: case Suono::sparo_rotante: v *= 0.62f; break;
                case Suono::vuoto: case Suono::ricarica: case Suono::vittoria: case Suono::otturatore: case Suono::cassa: case Suono::raro0: case Suono::raro1: case Suono::raro2: case Suono::raro3: case Suono::raro4: tono = 1; break;
                default: break;
            }
            audio.suona(n, v, lato, coperto ? 0.85f : std::min(0.6f, d / 40.0f), tono);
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

    void tic(const Comandi& c) { mondo.tic(c), scena.tic(mondo), suoni(), ++passi; }
    // Un gesto dall'inventario, a tempo fermo: si sentono solo i suoni che ha fatto lui
    template <class F> void gesto(F f) { mondo.eventi.clear(), f(), suoni(), mondo.eventi.clear(); if (!mondo.notizia.empty()) scena.messaggio(mondo.notizia), mondo.notizia.clear(); }

    Opzioni& opz;
    const Scelta scelta;
    Mappa mappa;
    Scena scena;
    Audio& audio;
    Mondo mondo;
    std::uint32_t seme = static_cast<std::uint32_t>(SDL_GetTicksNS());
    int passi = 0;
};

enum class Quadro { titolo, gioco, pausa, zaino, fine, bottega };

// Mentre il livello si prepara: disegno, collaudo e luce di ogni parete prendono qualche secondo
class Attesa {
public:
    explicit Attesa(const std::string& dati) : medio_(Carattere::carica(dati + "/caratteri/stampino16.fnt")), grande_(Carattere::carica(dati + "/caratteri/stampino24.fnt")), pal_(Palette::carica(dati + "/palette/fonderia.pal")) {
        const Vicino v(pal_);
        nero_ = v(0, 0, 0), chiaro_ = v(196, 190, 176), fumo_ = v(56, 52, 50), ambra_ = v(255, 196, 60), bianco_ = v(250, 248, 238);
    }
    void disegna(Finestra& f, Tela& t, const Scelta& s, double da) const {
        constexpr std::array<const char*, 20> CONSIGLI{"Una parete che cede è spesso un poco diversa dalle vicine.", "Sulla pianta: giallo oro, chiaro argento, rosso corrente.", "Ogni zona ha i corridoi di un materiale: il muro dice dove sei.",
                                                      "TAB apre la pianta di ciò che hai già visto.", "Chi sente uno sparo viene a vedere. Le porte attutiscono.", "In fondo a ogni vicolo cieco c'è qualcosa.",
                                                       "Una cassa offre due pezzi e ne dà uno solo.", "Chi porta una chiave la tiene alla cintura: si vede.", "Il colore del bagliore dice il livello: verde, azzurro, oro, rosso.",
                                                       "Un pezzo da montare si aggiunge dall'inventario, tasto I.", "Il silenziatore vale più di dieci colpi, se nessuno ti ha visto.", "I tesori di un piano comprano il seguente.",
                                                       "Premi R una seconda volta nel tratto dorato: la ricarica si chiude subito.", "Alle spalle, abbassati e in silenzio: V non sveglia nessuno.", "Un corpo al buio si nota molto meno. X lo sposta.",
                                                       "Tre colpi vicini alla testa e chi ragiona si mette al riparo.", "Il fucile passa il legno delle casse. La pietra no.", "Senza l'ufficiale la squadra non sa più che fare.",
                                                       "Un cane non apre le porte.", "Chi vede arrivare una granata lascia il riparo."};
        t.riempi(nero_);
        const std::string che = s.mappa.empty() ? "Seme " + std::to_string(s.seme) + ", " + MISURE[static_cast<std::size_t>(s.grandezza - 1)] + ", quartiere " + NOMI_QUARTIERI[static_cast<std::size_t>(s.quartiere + 1)] : NOMI_LUOGHI[s.mappa == "fonderia" ? 1 : 2];
        grande_.disegna(t, 48, 66, "SI PREPARA IL LIVELLO", bianco_);
        medio_.disegna(t, 48, 104, che, ambra_);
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

int main(int n, char** a) try {
    Finestra finestra("Officina");
    Opzioni opz;
    if (char* p = SDL_GetPrefPath("Officina", "stanza042")) opz.file = std::string(p) + "opzioni.txt", SDL_free(p);
    opz.leggi();
    const int fili = std::clamp(SDL_GetNumLogicalCPUCores() / 2, 2, 12);
    const std::string dati = trova_dati(n, a);
    for (int i = 1; i + 1 < n; ++i) {                       // --mappa quartieri, oppure --genera 1234 [--grandezza 1..3] [--quartiere castello|bunker|officine]
        const std::string v = a[i], q = a[i + 1];
        if (v == "--mappa") opz.scelta.mappa = q;
        if (v == "--genera") opz.scelta.mappa.clear(), opz.scelta.seme = std::clamp(std::atoi(q.c_str()), 1, SEME_MASSIMO);
        if (v == "--grandezza") opz.scelta.grandezza = std::clamp(std::atoi(q.c_str()), 1, 3);
        if (v == "--quartiere") for (int k = 0; k < 4; ++k) if (q == NOMI_QUARTIERI[static_cast<std::size_t>(k)]) opz.scelta.quartiere = k - 1;
    }
    Audio audio(dati + "/suoni");
    const Attesa attesa(dati);
    int prova = 0;                                          // --prova N: gioca da solo per N immagini, per verificare la finestra
    int avanti = 0;                                         // --avanti S: prima fa giocare il pilota per S secondi
    std::string mostra, istantanea = "/tmp/officina-prova.bmp", premi;      // --mostra titolo|attesa|pianta|fine, --istantanea file.bmp, --tasti (vedi sotto)
    for (int i = 1; i + 1 < n; ++i) {
        const std::string v = a[i];
        if (v == "--prova") prova = std::atoi(a[i + 1]);
        if (v == "--avanti") avanti = std::atoi(a[i + 1]);
        if (v == "--mostra") mostra = a[i + 1];
        if (v == "--istantanea") istantanea = a[i + 1];
        if (v == "--tasti") premi = a[i + 1];
    }

    Tela tela;
    std::unique_ptr<Gioco> partita;
    Corredo viaggio;                                        // ciò che si aveva entrando nel livello: Ricomincia riparte da qui
    Corredo cliente;                                        // in bottega, prima di ripartire
    std::vector<Offerta> banco;
    // Il livello si prepara in un filo a parte, così la finestra resta viva; vero se si può giocare
    auto prepara = [&] {
        std::unique_ptr<Gioco> nuovo;
        std::exception_ptr guaio;
        std::atomic<bool> pronto{false};
        bool chiudi = false;
        partita.reset();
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
        if (guaio) std::rethrow_exception(guaio);
        partita = std::move(nuovo);
        partita->applica(), partita->riparti(viaggio);
        return !chiudi;
    };
    if (!prepara()) return 0;
    if (avanti) {
        Pilota pilota(7);
        partita->mondo.invulnerabile = true;
        for (int i = 0; i < avanti * TIC && partita->mondo.esito == Esito::in_corso; ++i) partita->mondo.tic(pilota.decidi(partita->mondo)), partita->scena.tic(partita->mondo), ++partita->passi;
    }
    if (mostra == "attesa") {
        attesa.disegna(finestra, tela, opz.scelta, 1.3), tela.salva_bmp(istantanea, Palette::carica(dati + "/palette/fonderia.pal"));
        return 0;
    }
    Quadro quadro = mostra == "titolo" ? Quadro::titolo : mostra == "fine" ? Quadro::fine : mostra == "zaino" ? Quadro::zaino : prova ? Quadro::gioco : Quadro::titolo;
    int voce = 0, immagini = 0, da_fine = 0;
    bool scrive = false;                                    // si sta battendo un seme: la prima cifra lo ricomincia
    bool vivo = true, statistiche = false, basso_fisso = false, pianta = mostra == "pianta";
    float mx = 0, my = 0;
    double prima = Finestra::secondi(), resto = 0, ms_disegno = 0, ms_giro = 0;
    Comandi tasti;                                          // le pressioni brevi restano finché un passo non le legge
    SDL_Gamepad* pad = nullptr;
    auto cattura = [&](bool s) { SDL_SetWindowRelativeMouseMode(SDL_GetKeyboardFocus() ? SDL_GetKeyboardFocus() : SDL_GetWindows(nullptr)[0], s); };
    auto passa = [&](Quadro q) { quadro = q, voce = 0, cattura(q == Quadro::gioco), mx = my = 0; if (q != Quadro::gioco && !prova) opz.scrivi(); };
    if (prova) cattura(false);

    struct Voce { std::string nome, valore; };
    auto voci = [&]() -> std::vector<Voce> {
        std::vector<Voce> v;
        const Scelta& q = opz.scelta;
        if (quadro == Quadro::pausa) v.push_back({"Riprendi", ""});
        const bool vinta = partita->mondo.esito == Esito::vinta;
        if (quadro == Quadro::fine && vinta && partita->scelta.mappa.empty()) v.push_back({"Bottega e livello seguente", ""});
        v.push_back({quadro == Quadro::titolo ? "Gioca" : "Ricomincia", ""});
        if (quadro == Quadro::titolo) {
            v.push_back({"Luogo", NOMI_LUOGHI[static_cast<std::size_t>(opz.luogo())]});
            if (q.mappa.empty()) v.push_back({"Seme", std::to_string(q.seme)}), v.push_back({"Grandezza", MISURE[static_cast<std::size_t>(q.grandezza - 1)]}), v.push_back({"Quartiere", NOMI_QUARTIERI[static_cast<std::size_t>(q.quartiere + 1)]});
        }
        if (quadro == Quadro::fine) {                        // a partita finita si sceglie solo che cosa fare dopo
            v.push_back({"Torna al titolo", ""}), v.push_back({"Esci", ""});
            return v;
        }
        v.push_back({"Aspetto", partita->scena.aspetti()[static_cast<std::size_t>(opz.aspetto)].nome});
        v.push_back({"Guardie", std::to_string(opz.nemici)});
        v.push_back({"Velocità del mouse", std::to_string(opz.mouse)});
        v.push_back({"Volume", std::to_string(opz.volume)});
        v.push_back({"Campo visivo", std::to_string(opz.fov) + "°"});
        if (quadro != Quadro::titolo) v.push_back({"Torna al titolo", ""});
        v.push_back({"Esci", ""});
        return v;
    };
    auto cambia = [&](int d) {
        const std::string q = voci()[static_cast<std::size_t>(voce)].nome;
        const int k = static_cast<int>(partita->scena.aspetti().size());
        if (q == "Aspetto") opz.aspetto = (opz.aspetto + d + k) % k;
        else if (q == "Guardie") opz.nemici = std::clamp(opz.nemici + d, 3, 10);
        else if (q == "Velocità del mouse") opz.mouse = std::clamp(opz.mouse + d, 1, 30);
        else if (q == "Volume") opz.volume = std::clamp(opz.volume + d, 0, 10);
        else if (q == "Campo visivo") opz.fov = std::clamp(opz.fov + 4 * d, 66, 106);
        else if (q == "Luogo") opz.scelta.mappa = LUOGHI[static_cast<std::size_t>((opz.luogo() + d + 3) % 3)];
        else if (q == "Seme") opz.scelta.seme = std::clamp(opz.scelta.seme + d, 1, SEME_MASSIMO);
        else if (q == "Grandezza") opz.scelta.grandezza = (opz.scelta.grandezza - 1 + d + 3) % 3 + 1;
        else if (q == "Quartiere") opz.scelta.quartiere = (opz.scelta.quartiere + 1 + d + 4) % 4 - 1;
        else return;
        partita->applica(), audio.suona("scatto", 0.6f);
    };
    auto gioca = [&] {
        if (opz.scelta != partita->scelta && !prepara()) { vivo = false; return; }
        partita->riparti(viaggio), pianta = false, passa(Quadro::gioco);
    };
    auto in_bottega = [&] {
        cliente = partita->mondo.g, ++cliente.livello;
        banco = bottega(cliente, partita->seme), passa(Quadro::bottega);
    };
    auto prosegui = [&] { rifornisci(cliente), viaggio = cliente, opz.scelta = partita->scelta, opz.scelta.seme = opz.scelta.seme % SEME_MASSIMO + 1, gioca(); };
    if (mostra == "bottega") in_bottega();
    auto scegli = [&] {
        const std::string q = voci()[static_cast<std::size_t>(voce)].nome;
        audio.suona("scatto", 0.8f);
        if (q == "Riprendi") passa(Quadro::gioco);
        else if (q == "Gioca") viaggio = Corredo{}, gioca();
        else if (q == "Ricomincia") opz.scelta = partita->scelta, gioca();
        else if (q == "Bottega e livello seguente") in_bottega();
        else if (q == "Torna al titolo") viaggio = Corredo{}, partita->riparti(viaggio), passa(Quadro::titolo);
        else if (q == "Seme") opz.scelta.seme = 1 + static_cast<int>(SDL_GetTicksNS() / 1000 % 999983);      // Invio: un seme a sorte; le cifre lo scrivono
        else if (q == "Esci") vivo = false;
        else cambia(1);
    };

    while (vivo) {
        const double ora = Finestra::secondi(), dt = std::min(0.1, ora - prima);
        prima = ora, ms_giro += (dt * 1000 - ms_giro) * 0.05;
        if (prova && !premi.empty()) {                       // un tasto per immagine: i invio, u d l r frecce, e esc, t tab, z inventario, h cura, x canc, g usa, v coltello, n granata, k trascina, cifre
            constexpr std::string_view SEGNI = "iudlretzhxgvnk1234567890";
            constexpr SDL_Scancode TASTI[] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_TAB, SDL_SCANCODE_I, SDL_SCANCODE_H, SDL_SCANCODE_DELETE, SDL_SCANCODE_E, SDL_SCANCODE_V, SDL_SCANCODE_G, SDL_SCANCODE_X, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0};
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            if (const auto k = SEGNI.find(premi.front()); k != std::string_view::npos) e.key.scancode = TASTI[k], SDL_PushEvent(&e);
            premi.erase(0, 1);
        }
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) vivo = false;
            if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad) pad = SDL_OpenGamepad(e.gdevice.which);
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED && pad) SDL_CloseGamepad(pad), pad = nullptr;
            if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST && quadro == Quadro::gioco && !prova) passa(Quadro::pausa);
            if (e.type == SDL_EVENT_MOUSE_MOTION && quadro == Quadro::gioco) mx += e.motion.xrel, my += e.motion.yrel;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && quadro == Quadro::gioco && e.button.button == SDL_BUTTON_LEFT) tasti.spara = true;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && quadro == Quadro::gioco && e.button.button == SDL_BUTTON_RIGHT) tasti.coltello = true;
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && quadro == Quadro::gioco && e.button.button == SDL_BUTTON_MIDDLE) tasti.granata = true;
            if (e.type == SDL_EVENT_MOUSE_WHEEL && quadro == Quadro::gioco && e.wheel.y != 0) tasti.impugna = partita->mondo.g.seguente(e.wheel.y > 0 ? -1 : 1);
            SDL_Scancode t = SDL_SCANCODE_UNKNOWN;
            if (e.type == SDL_EVENT_KEY_DOWN) t = e.key.scancode;
            if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                const bool dentro = quadro == Quadro::gioco;
                switch (e.gbutton.button) {                  // la croce guida il menu; nel gioco cambia arma, cura e apre la pianta
                    case SDL_GAMEPAD_BUTTON_DPAD_UP: t = dentro ? SDL_SCANCODE_H : SDL_SCANCODE_UP; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: t = dentro ? SDL_SCANCODE_TAB : SDL_SCANCODE_DOWN; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: t = dentro ? SDL_SCANCODE_PAGEUP : SDL_SCANCODE_LEFT; break;
                    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: t = dentro ? SDL_SCANCODE_PAGEDOWN : SDL_SCANCODE_RIGHT; break;
                    case SDL_GAMEPAD_BUTTON_BACK: t = SDL_SCANCODE_I; break;
                    case SDL_GAMEPAD_BUTTON_START: t = SDL_SCANCODE_ESCAPE; break;
                    case SDL_GAMEPAD_BUTTON_SOUTH: t = quadro == Quadro::gioco ? SDL_SCANCODE_SPACE : SDL_SCANCODE_RETURN; break;
                    case SDL_GAMEPAD_BUTTON_WEST: t = dentro ? SDL_SCANCODE_R : SDL_SCANCODE_DELETE; break;
                    case SDL_GAMEPAD_BUTTON_NORTH: t = SDL_SCANCODE_E; break;
                    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: if (dentro) t = SDL_SCANCODE_V; break;
                    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: if (dentro) t = SDL_SCANCODE_G; break;
                    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: if (dentro) t = SDL_SCANCODE_X; break;
                    case SDL_GAMEPAD_BUTTON_EAST: if (dentro) basso_fisso = !basso_fisso; else t = SDL_SCANCODE_ESCAPE; break;
                    default: break;
                }
            }
            if (t == SDL_SCANCODE_UNKNOWN) continue;
            if (t == SDL_SCANCODE_F11 || (t == SDL_SCANCODE_RETURN && (e.type == SDL_EVENT_KEY_DOWN && (e.key.mod & SDL_KMOD_ALT)))) { finestra.schermo_intero(); continue; }
            if (t == SDL_SCANCODE_F2) {                       // confronto immediato delle palette e delle serie
                opz.aspetto = (opz.aspetto + 1) % static_cast<int>(partita->scena.aspetti().size()), partita->applica();
                partita->scena.messaggio(partita->scena.aspetti()[static_cast<std::size_t>(opz.aspetto)].nome);
            }
            if (t == SDL_SCANCODE_F3) statistiche = !statistiche;
            if (t == SDL_SCANCODE_F12) {
                const std::string f = "officina-" + std::to_string(SDL_GetTicks()) + ".bmp";
                tela.salva_bmp(f, partita->scena.palette()), partita->scena.messaggio("Salvata " + f);
            }
            if (quadro == Quadro::gioco) {
                if (t == SDL_SCANCODE_ESCAPE) passa(Quadro::pausa);
                if (t == SDL_SCANCODE_TAB) pianta = !pianta;
                if (t == SDL_SCANCODE_SPACE) tasti.salta = true;
                if (t == SDL_SCANCODE_R) tasti.ricarica = true;
                if (t == SDL_SCANCODE_E || t == SDL_SCANCODE_F) tasti.usa = true;
                if (t == SDL_SCANCODE_C) basso_fisso = !basso_fisso;
                if (t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_3) tasti.impugna = t - SDL_SCANCODE_1;
                if (t == SDL_SCANCODE_PAGEUP || t == SDL_SCANCODE_PAGEDOWN || t == SDL_SCANCODE_Q) tasti.impugna = partita->mondo.g.seguente(t == SDL_SCANCODE_PAGEUP ? -1 : 1);
                if (t == SDL_SCANCODE_H) tasti.cura = true;
                if (t == SDL_SCANCODE_V) tasti.coltello = true;
                if (t == SDL_SCANCODE_G) tasti.granata = true;
                if (t == SDL_SCANCODE_X) tasti.trascina = true;
                if (t == SDL_SCANCODE_I && partita->mondo.esito == Esito::in_corso) audio.suona("impugna", 0.5f), passa(Quadro::zaino), voce = partita->mondo.g.mano;
            } else if (quadro == Quadro::zaino) {            // tre armi sopra, sei tasche sotto
                Mondo& m = partita->mondo;
                const int era = voce;
                if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) voce = voce < 3 ? (voce + 2) % 3 : 3 + (voce - 3 + 5) % 6;
                if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) voce = voce < 3 ? (voce + 1) % 3 : 3 + (voce - 3 + 1) % 6;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_W || t == SDL_SCANCODE_S) voce = voce < 3 ? 3 + voce * 2 : (voce - 3) / 2;
                if (t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_3) voce = t - SDL_SCANCODE_1;
                if (voce != era) audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE || t == SDL_SCANCODE_E) {
                    if (voce >= 3) partita->gesto([&] { m.usa_tasca(voce - 3); });
                    else if (m.g.armi[static_cast<std::size_t>(voce)].c_e()) tasti.impugna = voce, passa(Quadro::gioco);
                }
                if (t == SDL_SCANCODE_DELETE || t == SDL_SCANCODE_BACKSPACE) partita->gesto([&] { if (voce >= 3) m.lascia_tasca(voce - 3); else m.lascia_arma(voce); });
                if (t == SDL_SCANCODE_ESCAPE || t == SDL_SCANCODE_I || t == SDL_SCANCODE_TAB) passa(Quadro::gioco);
            } else if (quadro == Quadro::bottega) {
                const int k = static_cast<int>(banco.size()) + 1;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = (voce + k - 1) % k, audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = (voce + 1) % k, audio.suona("scatto", 0.5f);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE || t == SDL_SCANCODE_E) {
                    if (voce == k - 1) prosegui();
                    else if (Offerta& o = banco[static_cast<std::size_t>(voce)]; compra(cliente, o)) audio.suona(o.tipo == Offerta::arma ? "raro" + std::to_string(static_cast<int>(o.pezzo.rarita)) : "tesoro", 0.7f);
                    else audio.suona("chiusa", 0.5f);
                }
                if (t == SDL_SCANCODE_ESCAPE) prosegui();
                if (!vivo) break;
            } else {
                const int k = static_cast<int>(voci().size());
                if (voci()[static_cast<std::size_t>(voce)].nome == "Seme") {
                    const int cifra = t >= SDL_SCANCODE_1 && t <= SDL_SCANCODE_0 ? (t - SDL_SCANCODE_1 + 1) % 10 : t >= SDL_SCANCODE_KP_1 && t <= SDL_SCANCODE_KP_0 ? (t - SDL_SCANCODE_KP_1 + 1) % 10 : -1;
                    if (cifra >= 0 && opz.scelta.seme <= SEME_MASSIMO / 10) opz.scelta.seme = std::max(1, (scrive ? opz.scelta.seme * 10 : 0) + cifra), scrive = true;
                    if (t == SDL_SCANCODE_BACKSPACE) opz.scelta.seme = std::max(1, opz.scelta.seme / 10), scrive = opz.scelta.seme > 1;
                }
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_RETURN) scrive = false;
                if (t == SDL_SCANCODE_UP || t == SDL_SCANCODE_W) voce = (voce + k - 1) % k;
                if (t == SDL_SCANCODE_DOWN || t == SDL_SCANCODE_S) voce = (voce + 1) % k;
                if (t == SDL_SCANCODE_LEFT || t == SDL_SCANCODE_A) cambia(-1);
                if (t == SDL_SCANCODE_RIGHT || t == SDL_SCANCODE_D) cambia(1);
                if (t == SDL_SCANCODE_RETURN || t == SDL_SCANCODE_KP_ENTER || t == SDL_SCANCODE_SPACE) scegli();
                if (t == SDL_SCANCODE_ESCAPE && quadro == Quadro::pausa) passa(Quadro::gioco);
            }
        }

        // --- comandi tenuti premuti
        Comandi c = tasti;
        const bool* k = SDL_GetKeyboardState(nullptr);
        if (quadro == Quadro::gioco) {
            c.avanti = static_cast<float>(k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) - static_cast<float>(k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]);
            c.lato = static_cast<float>(k[SDL_SCANCODE_D]) - static_cast<float>(k[SDL_SCANCODE_A]);
            c.corri = !k[SDL_SCANCODE_LSHIFT];               // si corre di norma, Maiusc per camminare in silenzio
            c.abbassati = k[SDL_SCANCODE_LCTRL] || basso_fisso;
            c.spara |= (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK) != 0;
            const float freccia = (static_cast<float>(k[SDL_SCANCODE_RIGHT]) - static_cast<float>(k[SDL_SCANCODE_LEFT])) * 2.4f * static_cast<float>(dt), s = 0.00022f * static_cast<float>(opz.mouse);
            partita->scena.gira += mx * s + freccia, partita->scena.alza -= my * s;
            mx = my = 0;
            if (pad) {
                auto asse = [&](SDL_GamepadAxis q) { const float v = static_cast<float>(SDL_GetGamepadAxis(pad, q)) / 32767.0f; return std::abs(v) < 0.18f ? 0.0f : (v - std::copysign(0.18f, v)) / 0.82f; };
                c.lato += asse(SDL_GAMEPAD_AXIS_LEFTX), c.avanti -= asse(SDL_GAMEPAD_AXIS_LEFTY);
                const float rx = asse(SDL_GAMEPAD_AXIS_RIGHTX), ry = asse(SDL_GAMEPAD_AXIS_RIGHTY);
                partita->scena.gira += rx * std::abs(rx) * 3.4f * static_cast<float>(dt), partita->scena.alza -= ry * std::abs(ry) * 1.8f * static_cast<float>(dt);
                c.spara |= SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 9000;
                if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 9000) c.corri = false;
            }
        }
        if (prova && quadro == Quadro::gioco && !avanti) c.avanti = 0.6f, c.spara = immagini % 90 > 50, partita->scena.gira += 0.02f;

        // --- passi di simulazione
        if (quadro == Quadro::gioco) {
            resto += dt * TIC;
            for (; resto >= 1.0; resto -= 1.0) {
                c.gira = partita->scena.gira, c.alza = partita->scena.alza, partita->scena.gira = partita->scena.alza = 0;
                partita->tic(c);
                c.salta = c.ricarica = c.usa = c.cura = c.coltello = c.granata = c.trascina = tasti.spara = tasti.salta = tasti.ricarica = tasti.usa = tasti.cura = tasti.coltello = tasti.granata = tasti.trascina = false;
                c.impugna = c.tasca = tasti.impugna = tasti.tasca = -1;
            }
            if (partita->mondo.esito != Esito::in_corso) { if (++da_fine > 110) da_fine = 0, passa(Quadro::fine); } else da_fine = 0;
        } else {
            partita->scena.gira = partita->scena.alza = 0;
        }

        // --- immagine
        const double d0 = Finestra::secondi();
        if (quadro == Quadro::titolo) {                      // dietro al titolo, una sala del livello
            const Giocatore vero = partita->mondo.g;
            const Mappa::Vista v = partita->vetrina();
            partita->mondo.g.p = v.p, partita->mondo.g.ang = v.ang + 0.20f * std::sin(static_cast<float>(ora) * 0.17f), partita->mondo.g.alzo = v.alzo, partita->mondo.g.da_sparo = 1000;
            ++partita->mondo.tempo;
            partita->scena.disegna(tela, partita->mondo, 1, false);
            partita->mondo.g = vero;
        } else {
            partita->scena.disegna(tela, partita->mondo, static_cast<float>(resto));
            if (pianta && quadro == Quadro::gioco) partita->scena.pianta(tela, partita->mondo);
            if (quadro == Quadro::gioco || quadro == Quadro::pausa) partita->scena.interfaccia(tela, partita->mondo, quadro == Quadro::gioco && !pianta);
        }
        using S = Scena;
        const S& s = partita->scena;
        if (quadro == Quadro::zaino) s.zaino(tela, partita->mondo, voce);
        else if (quadro == Quadro::bottega) s.bottega(tela, cliente, banco, voce, cliente.livello);
        else if (quadro != Quadro::gioco) {
            partita->scena.vela(tela, 0, 0, quadro == Quadro::titolo ? 480 : W, H);
            const char* t = quadro == Quadro::titolo ? "OFFICINA" : quadro == Quadro::pausa ? "PAUSA" : partita->mondo.esito == Esito::vinta ? "SEI FUORI" : "SEI CADUTO";
            s.grande.disegna(tela, 48, 66, t, s.colore(quadro == Quadro::fine && partita->mondo.esito == Esito::persa ? S::rosso : S::bianco), Allinea::sinistra, s.colore(S::nero));
            s.medio.disegna(tela, 48, 98, partita->mappa.titolo, s.colore(S::ambra), Allinea::sinistra, s.colore(S::nero));
            int y = quadro == Quadro::fine ? 226 : 140;
            if (quadro == Quadro::fine) {
                const Giocatore& q = partita->mondo.g;
                const Mondo& m = partita->mondo;
                const int sec = partita->passi / TIC, mira = q.sparati ? 100 * q.a_segno / q.sparati : 0;
                char r[160];
                std::snprintf(r, sizeof r, "Livello %d    Tempo %d:%02d    Mira %d%%    Alla testa %d    Punti %d    Moneta %d", q.livello, sec / 60, sec % 60, mira, q.alla_testa, q.punti, q.monete);
                s.medio.disegna(tela, 48, 126, r, s.colore(S::osso), Allinea::sinistra, s.colore(S::nero));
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
                if (v[i].nome == "Aspetto") y += 20, s.medio.disegna(tela, 64, y, v[i].valore, s.colore(qui ? S::ambra : S::grigio), Allinea::sinistra, s.colore(S::nero));
            }
            const char* aiuto[] = {"W A S D  muovi   MOUSE  mira e spara   R  ricarica   E  usa e prendi   1 2 3 o rotella  arma",
                                   "V o tasto destro  coltello   G o tasto centrale  granata   X  trascina un corpo   H  cura",
                                   "SPAZIO  salta   CTRL o C  abbassati   MAIUSC  cammina   I  inventario   TAB  pianta",
                                   "F2  aspetto   F3  misure   F11  schermo intero   F12  istantanea"};
            for (int r = 0; r < 4; ++r) s.piccolo.disegna(tela, 48, H - 76 + r * 14, aiuto[r], s.colore(S::osso), Allinea::sinistra, s.colore(S::nero));
        }
        ms_disegno += ((Finestra::secondi() - d0) * 1000 - ms_disegno) * 0.05;
        if (statistiche) {
            char r[120];
            bool usati[256] = {};
            for (int i = 0; i < W * H; ++i) usati[tela.dati()[i]] = true;
            std::snprintf(r, sizeof r, "%.0f immagini/s   disegno %.1f ms   %d colori   seme %u", 1000.0 / std::max(1.0, ms_giro), ms_disegno, static_cast<int>(std::count(usati, usati + 256, true)), partita->seme);
            s.piccolo.disegna(tela, 18, 14, r, s.colore(S::verde), Allinea::sinistra, s.colore(S::nero));
        }
        finestra.presenta(tela, s.palette());
        if (prova && ++immagini >= prova) {
            std::printf("%s | ", partita->mappa.titolo.c_str());
            std::printf("prova: %d immagini, giro %.1f ms, disegno %.1f ms, audio %s, %zu suoni\n", immagini, ms_giro, ms_disegno, audio.attivo() ? "attivo" : "assente", audio.quanti());
            tela.salva_bmp(istantanea, s.palette());
            vivo = false;
        }
    }
    if (!prova) opz.scrivi();
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "Officina: %s\n", e.what());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Officina", e.what(), nullptr);
    return 1;
}
