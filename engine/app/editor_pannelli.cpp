// L'editor, la cornice: barra in alto, attrezzi a sinistra, pannelli a destra, e i pezzi di interfaccia che usano.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#include "editor.hpp"
#include "nucleo/pregi.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
using S = Scena;
constexpr std::array<const char*, 11> NOMI{"Seleziona", "Sala", "Muro", "Passaggi", "Comandi", "Superfici", "Quote", "Oggetti", "Nemici", "Luci", "Partenza"};
constexpr std::array<const char*, 11> TASTI{"V", "S", "W", "P", "K", "T", "H", "O", "N", "L", "B"};
constexpr std::array<const char*, 7> PALETTE{"castello", "bunker", "officine", "cisterne", "scalo", "fonderia", "quartieri"};

struct Pronto { const char* nome; Sup lato, alto, pav, sof; };
constexpr Pronto PRONTI[] = {
    {"Pietra", Sup::pietra, Sup::pietra_alta, Sup::pavimento, Sup::soffitto}, {"Cripta", Sup::muschio, Sup::pietra_alta, Sup::selciato, Sup::pietra}, {"Roccia", Sup::roccia, Sup::roccia, Sup::selciato, Sup::roccia},
    {"Legno", Sup::legno, Sup::legno, Sup::legno, Sup::soffitto}, {"Marmo", Sup::marmo, Sup::marmo, Sup::pavimento, Sup::soffitto}, {"Prigione", Sup::blu, Sup::blu_alta, Sup::selciato, Sup::soffitto},
    {"Acciaio", Sup::acciaio, Sup::acciaio, Sup::pav_lamiera, Sup::lamiera}, {"Mattone rosso", Sup::mattone_rosso, Sup::mattone_rosso, Sup::pavimento, Sup::soffitto}, {"Piastrelle", Sup::tessera, Sup::tessera, Sup::pavimento, Sup::soffitto},
    {"Mattone", Sup::mattone, Sup::mattone, Sup::pavimento, Sup::soffitto}, {"Caldaia", Sup::mattone_scuro, Sup::mattone_scuro, Sup::pav_lamiera, Sup::soffitto}, {"Lamiera", Sup::lamiera, Sup::rivetti, Sup::pav_lamiera, Sup::lamiera},
    {"Cemento", Sup::cemento, Sup::cemento, Sup::pavimento, Sup::soffitto}, {"Rivetti", Sup::rivetti, Sup::rivetti, Sup::pav_lamiera, Sup::lamiera},
    {"Cisterna", Sup::calcare, Sup::calcare, Sup::piastrella, Sup::calcare}, {"Stazione", Sup::maiolica, Sup::maiolica, Sup::banchina, Sup::soffitto},
    {"Mulino", Sup::graticcio, Sup::graticcio, Sup::assito, Sup::solaio}, {"Casa", Sup::parato, Sup::calce, Sup::assito, Sup::solaio}, {"Fienile", Sup::tavolato, Sup::tavolato, Sup::ammattonato, Sup::solaio}};
constexpr Sup STESE[] = {Sup::pietra, Sup::pietra_alta, Sup::muschio, Sup::roccia, Sup::marmo, Sup::marmo_crepa, Sup::marmo_scarico, Sup::carta, Sup::legno, Sup::blu, Sup::blu_alta, Sup::cella_blu, Sup::cella_ossa, Sup::mattone_rosso, Sup::mattone_misto,
                         Sup::mattone, Sup::mattone_scuro, Sup::cemento, Sup::striscia, Sup::tessera, Sup::acciaio, Sup::divieto, Sup::lamiera, Sup::rivetti, Sup::tubi, Sup::ventola, Sup::forno, Sup::neon, Sup::pavimento, Sup::pav_lamiera, Sup::selciato, Sup::soffitto, Sup::trave,
                         Sup::gradino, Sup::pilastro, Sup::cassa, Sup::cassa_bassa, Sup::piastrella, Sup::calcare, Sup::vasca, Sup::fondo, Sup::condotta, Sup::manometri, Sup::oblo, Sup::maiolica, Sup::fuliggine, Sup::banchina, Sup::rotaie_x, Sup::rotaie_y, Sup::galleria, Sup::orologio, Sup::tabellone, Sup::cielo,
                         Sup::calce, Sup::graticcio, Sup::tavolato, Sup::sasso, Sup::cotto, Sup::parato, Sup::assito, Sup::ammattonato, Sup::solaio};

struct Famiglia { const char* nome; std::vector<const char*> che; };
const std::vector<Famiglia>& famiglie() {
    static const std::vector<Famiglia> v{
        {"Arredi", {"tavola", "tavolo", "branda", "stufa", "lavabo", "armatura", "lance", "stendardo", "colonna", "botte", "barile", "fusto", "cassetta", "giara", "vaso", "alberello", "spighe", "pozzo", "pozzo_secco", "ciotola", "resti", "ossa", "scheletro", "macerie", "rampicanti"}},
        {"Luci e appesi", {"lume", "lampadario", "lampada", "piantana", "pentole", "gabbia", "gabbia_ossa", "appeso", "fiamma", "vapore"}},
        {"Da usare", {"caricatore", "cartucce", "pallettoni", "dardi", "razzi", "tanica", "granata", "cura", "pasto", "siero", "vita", "mappa", "modulo", "chiave_oro", "chiave_argento", "pistola", "mitra", "fucile", "rotante", "doppietta", "balestra", "segnalatore", "lanciafiamme", "cassa1", "cassa2", "cassa3"}},
        {"Valori", {"croce", "medaglia", "calice", "scrigno", "corona", "veste", "reperto"}},
        {"Incarichi", {"radio", "forziere", "munizionamento", "prigioniero", "generatore", "coltura", "carica", "combinazione", "dispaccio"}},
        {"Acqua", {"idrovora", "valvola", "bombole", "scafandro", "remi", "cima", "barca", "boa", "cavo"}},
        {"Ferrovia", {"panca", "valigie", "carrello", "gru_idrica", "respingente", "lampione", "semaforo", "campana"}}};
    return v;
}
const std::vector<std::string>& valori() {                  // i tesori, gli abiti e tutti i reperti
    static const std::vector<std::string> v = [] {
        std::vector<std::string> q;
        for (const char* k : famiglie()[3].che) q.emplace_back(k);
        for (int k = 0; k < REPERTI; ++k) q.push_back(std::string("r_") + reperto(k).sigla);
        return q;
    }();
    return v;
}
std::string leggibile(const std::string& t) {
    static const std::vector<std::pair<const char*, const char*>> v{{"tavola", "Tavola imbandita"}, {"tavolo", "Tavolo"}, {"stufa", "Stufa: scalda e fa luce"}, {"lance", "Rastrelliera di lance"}, {"spighe", "Spighe secche"}, {"pozzo_secco", "Pozzo secco"}, {"barile", "Barile: esplode"}, {"appeso", "Un appeso"},
        {"lume", "Lume da soffitto, con la sua luce"}, {"lampadario", "Lampadario di candele, con la sua luce"}, {"lampada", "Lampada industriale, con la sua luce"}, {"piantana", "Piantana, con la sua luce"}, {"gabbia_ossa", "Gabbia con ossa"}, {"vapore", "Sbuffo di vapore: scotta"}, {"fiamma", "Fiamma: brucia"},
        {"caricatore", "Colpi corti"}, {"cartucce", "Colpi lunghi"}, {"pallettoni", "Pallettoni per la doppietta"}, {"dardi", "Dardi per la balestra"}, {"razzi", "Razzi per la lanciarazzi"}, {"tanica", "Miscela per il lanciafiamme"}, {"cura", "Cassetta di cura"}, {"siero", "Siero: qualche secondo più svelto"}, {"vita", "Il medico: salute piena"}, {"mappa", "Pianta del piano"}, {"modulo", "Un pezzo da montare, a sorte"}, {"chiave_oro", "Chiave d'oro"}, {"chiave_argento", "Chiave d'argento"},
        {"pistola", "Pistola, di rarità a sorte"}, {"mitra", "Mitra, di rarità a sorte"}, {"fucile", "Fucile, di rarità a sorte"}, {"rotante", "Rotante, di rarità a sorte"}, {"doppietta", "Doppietta, di rarità a sorte"}, {"balestra", "Balestra, di rarità a sorte"}, {"segnalatore", "Pistola lanciarazzi, di rarità a sorte"}, {"lanciafiamme", "Lanciafiamme, di rarità a sorte"}, {"cassa1", "Cassa comune: due pezzi, se ne prende uno"}, {"cassa2", "Cassa buona: due pezzi, se ne prende uno"}, {"cassa3", "Cassa ricca: due pezzi, se ne prende uno"},
        {"croce", "Croce, vale 100"}, {"medaglia", "Medaglia, vale 250"}, {"calice", "Calice, vale 500"}, {"scrigno", "Scrigno, vale 1000"}, {"corona", "Corona, vale 5000"}, {"veste", "Un capo d'abbigliamento a sorte"}, {"reperto", "Un reperto a sorte"},
        {"radio", "Radio: farla tacere"}, {"forziere", "Forziere con le carte: si apre ascoltandolo"}, {"munizionamento", "Deposito: vuole una carica, o una granata"}, {"prigioniero", "Prigioniero: tagliargli le corde"}, {"generatore", "Generatore: vanno fermati tutti"},
        {"coltura", "Coltura: vanno svuotate tutte"}, {"carica", "La carica per il deposito"}, {"combinazione", "La combinazione del forziere"}, {"dispaccio", "Il dispaccio: meglio addosso a un ufficiale"},
        {"idrovora", "Idrovora: gira finché le pompe vanno"}, {"scafandro", "Scafandro appeso"}, {"bombole", "Bombole d'aria"}, {"cima", "Cima arrotolata"}, {"barca", "Barca: galleggia"}, {"boa", "Boa: galleggia, con la sua luce"}, {"cavo", "Cavo scoperto: fulmina chi sta nell'acqua lì vicino"},
        {"carrello", "Carrello da facchino"}, {"gru_idrica", "Colonna idrica, per le caldaie"}, {"lampione", "Lampione da banchina"}, {"semaforo", "Semaforo: rosso quando arriva un treno"}, {"campana", "Campana: suona prima del treno"}};
    for (const auto& [a, b] : v) if (t == a) return b;
    if (t.starts_with("r_")) if (const int k = reperto_di(t.substr(2)); k >= 0) return std::string(reperto(k).nome) + ", reperto";
    std::string q = t;
    if (!q.empty()) q[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(q[0])));
    std::replace(q.begin(), q.end(), '_', ' ');
    return q;
}
std::string figura(const std::string& t) { return t.starts_with("cassa") ? "cassa" : t == "chiave_argento" ? "chiave_arg" : t == "fiamma" ? "fiamma.3" : t == "vapore" ? "vapore.5" : t == "reperto" ? "r_clessidra" : t == "veste" ? "giubba_tela" : figura_lavoro(t, 0); }
}  // namespace

// --- pezzi di interfaccia ---------------------------------------------------------------------------------------------

bool Editor::bottone(int x, int y, int w, int h, const std::string& s, bool acceso, const char* aiuto, bool abile) {
    const bool qui = sopra(x, y, w, h);
    if (qui && *aiuto) aiuto_ = aiuto;
    t_->rettangolo_pieno(x, y, w, h, c(acceso ? S::fumo : S::inchiostro));
    t_->cornice(x, y, w, h, c(!abile ? S::fumo : acceso ? S::ambra : qui ? S::osso : S::grigio));
    s_->piccolo.disegna(*t_, x + w / 2, y + (h - 7) / 2, s, c(!abile ? S::fumo : acceso || qui ? S::bianco : S::osso), Allinea::centro);
    if (qui && in_.preme && abile) { campo_ = 0; return true; }
    return false;
}

bool Editor::spunta(int x, int y, const std::string& s, bool& v, const char* aiuto) {
    const bool qui = sopra(x, y - 2, 16 + s_->piccolo.misura(s), 12);
    if (qui && *aiuto) aiuto_ = aiuto;
    t_->cornice(x, y - 1, 9, 9, c(qui ? S::bianco : S::grigio));
    if (v) t_->rettangolo_pieno(x + 2, y + 1, 5, 5, c(S::ambra));
    s_->piccolo.disegna(*t_, x + 14, y, s, c(v ? S::bianco : S::osso));
    if (qui && in_.preme) return v = !v, true;
    return false;
}

bool Editor::gradini(int x, int y, int w, const std::string& s, float& v, float passo, float minimo, float massimo, const char* aiuto, const char* dopo) {
    const bool qui = sopra(x, y - 3, w, 14);
    if (qui && *aiuto) aiuto_ = aiuto;
    s_->piccolo.disegna(*t_, x, y, s, c(S::osso));
    char r[32];
    std::snprintf(r, sizeof r, passo >= 1 ? "%.0f%s" : "%.2f%s", static_cast<double>(v), dopo);
    const float era = std::clamp(std::round(v / passo) * passo, minimo, massimo);        // arrotondare quello che si legge non è una modifica
    if (bottone(x + w - 84, y - 3, 14, 13, "-")) v -= passo;
    if (bottone(x + w - 14, y - 3, 14, 13, "+")) v += passo;
    s_->piccolo.disegna(*t_, x + w - 42, y, r, c(S::bianco), Allinea::centro);
    if (qui && in_.rotella) v += static_cast<float>(in_.rotella) * passo;
    v = std::clamp(std::round(v / passo) * passo, minimo, massimo);
    return std::abs(v - era) > 1e-4f;
}
bool Editor::gradini(int x, int y, int w, const std::string& s, int& v, int passo, int minimo, int massimo, const char* aiuto, const char* dopo) {
    float f = static_cast<float>(v);
    const int era = v;
    gradini(x, y, w, s, f, static_cast<float>(passo), static_cast<float>(minimo), static_cast<float>(massimo), aiuto, dopo);
    v = static_cast<int>(std::lround(f));
    return v != era;
}

bool Editor::giostra(int x, int y, int w, const std::string& s, int& v, const std::vector<std::string>& voci, const char* aiuto) {
    const int n = static_cast<int>(voci.size());
    const bool qui = sopra(x, y - 3, w, 14);
    if (qui && *aiuto) aiuto_ = aiuto;
    s_->piccolo.disegna(*t_, x, y, s, c(S::osso));
    int d = 0;
    if (bottone(x + w - 130, y - 3, 14, 13, "<")) d = -1;
    if (bottone(x + w - 14, y - 3, 14, 13, ">")) d = 1;
    s_->piccolo.disegna(*t_, x + w - 65, y, voci[static_cast<std::size_t>(std::clamp(v, 0, n - 1))], c(S::bianco), Allinea::centro);
    if (qui && in_.rotella) d = in_.rotella > 0 ? 1 : -1;
    if (d) v = (v + d + n) % n;
    return d != 0;
}

bool Editor::cursore(int x, int y, int w, const std::string& s, int& v, const char* aiuto) {
    const int x0 = x + 74, l = w - 74 - 40, era = v;
    const bool qui = sopra(x0 - 4, y - 3, l + 8, 13);
    if (sopra(x, y - 3, w, 13)) aiuto_ = aiuto;
    s_->piccolo.disegna(*t_, x, y, s, c(S::osso));
    if (qui && in_.sin && !preso_giu_) v = std::clamp((in_.x - x0) * 300 / l, 0, 300);
    if (sopra(x, y - 3, w, 13) && in_.rotella) v += in_.rotella * 25;
    v = std::clamp((v + 12) / 25 * 25, 0, 300);
    t_->rettangolo_pieno(x0, y + 2, l, 3, c(S::fumo)), t_->rettangolo_pieno(x0, y + 2, l * v / 300, 3, c(v == 100 ? S::osso : S::ambra));
    t_->rettangolo_pieno(x0 + l / 3, y, 1, 7, c(S::grigio)), t_->rettangolo_pieno(x0 + l * v / 300 - 1, y - 1, 3, 9, c(qui ? S::bianco : S::osso));
    s_->piccolo.disegna(*t_, x + w, y, std::to_string(v) + "%", c(v == 100 ? S::grigio : S::ambra), Allinea::destra);
    return v != era;
}

bool Editor::campo(int x, int y, int w, int id, std::string& s, const char* aiuto) {
    const bool qui = sopra(x, y, w, 15), attivo = campo_ == id;
    const std::string era = s;
    if (qui && *aiuto) aiuto_ = aiuto;
    if (in_.preme) { if (qui) campo_ = id; else if (attivo) campo_ = 0; }
    if (attivo) {
        for (char32_t k : decodifica_utf8(in_.testo))
            if ((k == 32 || (k > 32 && s_->piccolo.ha(k))) && s_->piccolo.misura(s) < w - 18) {
                if (k < 128) s += static_cast<char>(k);
                else if (k < 0x800) s += static_cast<char>(0xc0 | k >> 6), s += static_cast<char>(0x80 | (k & 63));
            }
        for (int k : in_.tasti) {
            if (k == t_indietro && !s.empty()) { while (s.size() > 1 && (static_cast<unsigned char>(s.back()) & 0xc0) == 0x80) s.pop_back(); s.pop_back(); }
            if (k == t_invio || k == t_esc) campo_ = 0;
        }
    }
    t_->rettangolo_pieno(x, y, w, 15, c(S::nero)), t_->cornice(x, y, w, 15, c(attivo ? S::ambra : qui ? S::osso : S::fumo));
    const int fine = s_->piccolo.disegna(*t_, x + 5, y + 4, s, c(S::bianco));
    if (attivo && static_cast<int>(ora_ * 3) % 2 == 0) t_->rettangolo_pieno(fine + 1, y + 3, 1, 9, c(S::ambra));
    return s != era;
}

bool Editor::quadretto(int x, int y, int l, Sup s, bool acceso, const char* aiuto) {
    const bool qui = sopra(x, y, l, l);
    if (qui) aiuto_ = *aiuto ? aiuto : nome(s);
    const int k = q_;
    q_ = l >= 120 ? 128 : l >= 40 ? 64 : l >= 28 ? 32 : 16;                  // la copia ridotta che ci sta
    tessera(x + 1, y + 1, l - 2, l - 2, s_->superficie(s), Tabelle::tinta(1, 1, 1), qui || acceso ? 52 : 42);
    q_ = k;
    t_->cornice(x, y, l, l, c(acceso ? S::ambra : qui ? S::bianco : S::fumo));
    return qui && in_.preme;
}

bool Editor::con_icona(int x, int y, int w, int h, const std::string& icona, bool acceso, const std::string& aiuto) {
    const bool qui = sopra(x, y, w, h);
    if (qui) aiuto_ = aiuto;
    t_->rettangolo_pieno(x, y, w, h, c(acceso ? S::fumo : S::inchiostro));
    s_->icona(*t_, icona, x + w / 2, y + h / 2, w - 4, h - 4);
    t_->cornice(x, y, w, h, c(acceso ? S::ambra : qui ? S::bianco : S::fumo));
    return qui && in_.preme;
}

void Editor::titolo(int y, const std::string& s) {
    s_->medio.disegna(*t_, PX + 10, y, s, c(S::ambra), Allinea::sinistra, c(S::nero));
    t_->linea_orizzontale(PX + 10, PX + PW - 10, y + 18, c(S::fumo));
}

// --- barra e attrezzi -------------------------------------------------------------------------------------------------

void Editor::barra() {
    t_->rettangolo_pieno(0, 0, LARGHEZZA_TELA, CY, c(S::inchiostro)), t_->linea_orizzontale(0, LARGHEZZA_TELA - 1, CY - 1, c(S::fumo));
    int x = 4;
    auto voce = [&](const std::string& s, Pannello p, const char* aiuto) {
        const int w = s_->piccolo.misura(s) + 12;
        if (bottone(x, 3, w, 17, s, pannello_ == p, aiuto)) { pannello_ = pannello_ == p ? p_strumento : p, riga_ = 0, conferma_ = 0; if (p == p_mappe) elenco_letto_ = false; }
        x += w + 3;
    };
    voce("Mappe", p_mappe, "Apri, salva, comincia da capo o da un livello già fatto."), voce("Mappa", p_mappa, "Titolo, palette, luce di fondo, misure.");
    voce("Genera", p_genera, "Un livello intero dal seme, da ritoccare."), voce("Riempi", p_riempi, "Arredi, nemici e bottino in una sala o dappertutto.");
    const std::size_t d = esame_.difetti.size(), a = esame_.avvisi.size();
    voce(esaminata_ != b_.versione() ? "Controllo ..." : d ? "Controllo: " + std::to_string(d) : "Controllo", p_controllo, d ? "La mappa non si può ancora finire: guarda perché." : a ? "Si può finire. Ci sono dei consigli." : "Tutto a posto.");
    t_->rettangolo_pieno(x, 8, 6, 6, c(esaminata_ != b_.versione() ? S::grigio : d ? S::rosso : a ? S::ambra : S::verde)), x += 12;
    voce("Aiuto", p_aiuto, "Tutti i tasti. F1.");
    x += 6;
    if (bottone(x, 3, 18, 17, "<", false, ("Annulla: " + b_.ultimo() + ". CTRL Z").c_str(), b_.si_annulla())) { if (b_.annulla()) preso_ = {}; }
    if (bottone(x + 20, 3, 18, 17, ">", false, "Rifai. CTRL Y", b_.si_ripete())) { if (b_.ripeti()) preso_ = {}; }
    x += 46;
    if (bottone(x, 3, 18, 17, "-", false, "Più lontano. Anche con la rotella.", q_ > 8)) scala(q_ / 2);
    if (bottone(x + 20, 3, 18, 17, "+", false, "Più vicino. Anche con la rotella.", q_ < 64)) scala(q_ * 2);
    if (bottone(LARGHEZZA_TELA - 58, 3, 54, 17, "Prova F5", false, "Gioca la mappa dalla partenza. MAIUSC F5 comincia da dove sta il mouse.")) chiede_ = Chiede::prova;
    if (bottone(LARGHEZZA_TELA - 116, 3, 55, 17, "Giro F6", false, "Cammina nella mappa senza nemici, da dove sta il mouse.")) chiede_ = Chiede::giro;
    const std::string n = b_.mappa().titolo + (b_.cambiata() ? " *" : "");
    s_->piccolo.disegna(*t_, LARGHEZZA_TELA - 126, 8, n, c(b_.cambiata() ? S::ambra : S::osso), Allinea::destra);
}

void Editor::attrezzi() {
    t_->rettangolo_pieno(0, CY, CX, CH, c(S::inchiostro)), t_->linea_verticale(CX - 1, CY, CY + CH - 1, c(S::fumo));
    for (int k = 0; k < STRUMENTI; ++k) {
        const int x = 3, y = CY + 4 + k * 44, l = 33;
        const bool qui = sopra(x, y, l, 41), acceso = strumento_ == k && pannello_ == p_strumento;
        if (qui) aiuto_ = std::string(NOMI[static_cast<std::size_t>(k)]) + ". Tasto " + TASTI[static_cast<std::size_t>(k)];
        t_->rettangolo_pieno(x, y, l, 41, c(acceso ? S::fumo : S::nero));
        const int m = q_, cx = x + l / 2, cy = y + 15;
        q_ = 16;
        auto pezzo = [&](int px0, int py0, int w, int h, Sup s, int luce) { tessera(px0, py0, w, h, s_->superficie(s), Tabelle::tinta(1, 1, 1), luce); };
        switch (k) {
            case seleziona:                                 // un puntatore, e il tratteggio dell'area
                for (int j = 0; j < 14; ++j) for (int i = 0; i <= j * 7 / 10; ++i) t_->pixel(cx - 4 + i, cy - 8 + j, c(i == 0 || i == j * 7 / 10 || j == 13 ? S::nero : S::bianco));
                for (int i = 0; i < 24; ++i) if (i % 5 < 3) t_->pixel(cx - 12 + i, cy - 12, c(S::ambra)), t_->pixel(cx - 12, cy - 12 + i, c(S::ambra)), t_->pixel(cx + 12, cy - 12 + i, c(S::ambra)), t_->pixel(cx - 12 + i, cy + 12, c(S::ambra));
                break;
            case sala: pezzo(cx - 12, cy - 12, 25, 25, Sup::pietra, 30), pezzo(cx - 8, cy - 8, 17, 17, mat_.pav, 52), t_->cornice(cx - 9, cy - 9, 19, 19, c(S::nero)); break;
            case muro: pezzo(cx - 12, cy - 12, 25, 25, Sup::mattone_rosso, 52); break;
            case passaggi: pezzo(cx - 12, cy - 12, 25, 25, Sup::pietra, 30), q_ = 16, pezzo(cx - 8, cy - 8, 16, 21, Sup::porta, 54), t_->cornice(cx - 9, cy - 9, 18, 22, c(S::nero)); break;
            case comandi: pezzo(cx - 12, cy - 12, 25, 25, Sup::acciaio, 26), pezzo(cx - 8, cy - 8, 16, 16, Sup::leva, 56); break;
            case superfici: pezzo(cx - 12, cy - 12, 12, 12, Sup::legno, 52), pezzo(cx + 1, cy - 12, 12, 12, Sup::marmo, 52), pezzo(cx - 12, cy + 1, 12, 12, Sup::blu, 52), pezzo(cx + 1, cy + 1, 12, 12, Sup::tessera, 52); break;
            case quote: for (int j = 0; j < 4; ++j) pezzo(cx - 12 + j * 6, cy + 12 - (j + 1) * 6, 25 - j * 6, 6, Sup::gradino, 30 + j * 8), t_->linea_orizzontale(cx - 12 + j * 6, cx + 12, cy + 12 - (j + 1) * 6, c(S::osso)); break;
            case oggetti: s_->icona(*t_, "tavola", cx, cy, 30, 28); break;
            case nemici: s_->icona(*t_, "n.guardia.fermo.0", cx, cy, 30, 28); break;
            case luci: s_->icona(*t_, "lampadario", cx, cy, 30, 28); break;
            default: freccia(cx, cy + 2, -PI / 2, 13, c(S::nero)), freccia(cx, cy + 2, -PI / 2, 11, c(S::verde)); break;
        }
        q_ = m;
        s_->piccolo.disegna(*t_, cx + 1, y + 31, TASTI[static_cast<std::size_t>(k)], c(acceso ? S::ambra : S::grigio), Allinea::centro);
        t_->cornice(x, y, l, 41, c(acceso ? S::ambra : qui ? S::bianco : S::fumo));
        if (qui && in_.preme) strumento(static_cast<Strumento>(k));
    }
}

// --- pannelli ---------------------------------------------------------------------------------------------------------

void Editor::pannelli() {
    t_->rettangolo_pieno(PX, CY, PW, CH, c(S::inchiostro)), t_->linea_verticale(PX, CY, CY + CH - 1, c(S::fumo));
    const int y = CY + 8;
    switch (pannello_) {
        case p_mappe: titolo(y, "Mappe"), pann_mappe(y + 26); break;
        case p_mappa: titolo(y, "Mappa"), pann_mappa(y + 26); break;
        case p_genera: titolo(y, "Genera"), pann_genera(y + 26); break;
        case p_riempi: titolo(y, "Riempi"), pann_riempi(y + 26); break;
        case p_controllo: titolo(y, "Controllo"), pann_controllo(y + 26); break;
        case p_aiuto: titolo(y, "Tasti"), pann_aiuto(y + 26); break;
        default:
            if (strumento_ == seleziona) pann_selezione(y);
            else titolo(y, NOMI[static_cast<std::size_t>(strumento_)]), pann_strumento(y + 26);
    }
}

int Editor::pann_sup(int y, Sup& s) {
    int k = 0;
    for (Sup q : STESE) { if (quadretto(PX + 10 + k % 7 * 31, y + k / 7 * 31, 28, q, s == q)) s = q; ++k; }
    return y + (k + 6) / 7 * 31 + 4;
}

void Editor::pann_strumento(int y) {
    const int x = PX + 10, w = PW - 20;
    auto nota = [&](const std::string& s) { y = s_->a_capo(*t_, s, x, y, w, c(S::grigio)) + 6; };
    auto elenco = [&](const std::vector<std::pair<std::string, std::string>>& voci, int& v, int col) {      // bottoni in colonna, con la spiegazione di quello scelto
        const int l = (w - (col - 1) * 4) / col;
        for (std::size_t k = 0; k < voci.size(); ++k) if (bottone(x + static_cast<int>(k) % col * (l + 4), y + static_cast<int>(k) / col * 20, l, 17, voci[k].first, v == static_cast<int>(k), voci[k].second.c_str())) v = static_cast<int>(k);
        y += (static_cast<int>(voci.size()) + col - 1) / col * 20 + 6;
        nota(voci[static_cast<std::size_t>(v)].second);
    };
    switch (strumento_) {
        case sala: case muro: {
            if (posto_sup_ >= 0) {
                Sup* q[] = {&mat_.lato, &mat_.alto, &mat_.pav, &mat_.sof};
                const Sup era = *q[posto_sup_];
                y = pann_sup(y, *q[posto_sup_]);
                if (era != *q[posto_sup_]) preset_ = -1;
            } else {
                int k = 0;
                for (const Pronto& p : PRONTI) {
                    if (quadretto(x + k % 5 * 43, y + k / 5 * 43, 39, p.lato, preset_ == k, p.nome)) preset_ = k, mat_.lato = p.lato, mat_.alto = p.alto, mat_.pav = p.pav, mat_.sof = p.sof;
                    ++k;
                }
                y += (k + 4) / 5 * 43 + 4;
            }
            constexpr const char* POSTI[] = {"Pareti", "Fascia", "Suolo", "Soffitto"};
            const Sup q[] = {mat_.lato, mat_.alto, mat_.pav, mat_.sof};
            for (int k = 0; k < (strumento_ == muro ? 2 : 4); ++k) {
                if (quadretto(x + k * 54, y, 48, q[k], posto_sup_ == k, "Clic per scegliere questa superficie da sola.")) posto_sup_ = posto_sup_ == k ? -1 : k;
                s_->piccolo.disegna(*t_, x + k * 54 + 24, y + 52, POSTI[k], c(posto_sup_ == k ? S::ambra : S::osso), Allinea::centro);
            }
            y += 70;
            if (strumento_ == muro) { nota("La fascia è ciò che si vede sopra i due metri, nelle sale alte."); break; }
            gradini(x, y, w, "Pavimento", mat_.f, 0.25f, -1.0f, 4.0f, "A che quota sta il pavimento. Uno vale circa due metri."), y += 18;
            gradini(x, y, w, "Soffitto", mat_.c, 0.25f, mat_.f + 0.75f, 5.0f, "A che quota sta il soffitto."), y += 18;
            int v = static_cast<int>(mat_.volta);
            if (giostra(x, y, w, "Volta", v, {"piana", "est-ovest", "nord-sud"}, "Un soffitto a botte, lungo la sala.")) mat_.volta = static_cast<Cella::Asse>(v);
            y += 18;
            if (mat_.volta != Cella::piana) gradini(x, y, w, "Rialzo", mat_.rialzo, 0.05f, 0.1f, 1.5f, "Quanto sale l'arco al centro."), y += 18;
            spunta(x, y, "Senza soffitto, sotto il cielo", mat_.cielo), y += 16;
            spunta(x, y, "Pozze d'acqua", mat_.bagnato);
            break;
        }
        case passaggi:
            elenco({{"Porta", "Si apre da sola a chi la usa. I cani non ci riescono."}, {"Porta d'oro", "Vuole la chiave d'oro: mettila a terra o addosso a qualcuno."}, {"Porta d'argento", "Vuole la chiave d'argento."}, {"Porta magnetica", "Si apre quando si stacca la corrente al quadro."},
                    {"Saracinesca", "La alza la leva, una volta sola."}, {"Parete segreta", "Sembra un muro. Chi preme USA la fa scendere."}, {"Arco", "Un'apertura libera."}}, passaggio_, 2);
            quadretto(x + 41, y, 130, passaggio_ == 0 ? Sup::porta : passaggio_ == 1 ? Sup::porta_oro : passaggio_ == 2 ? Sup::porta_arg : passaggio_ == 3 ? Sup::porta_mag : passaggio_ == 4 ? Sup::saracinesca : mat_.lato, false), y += 140;
            nota("Il muro deve essere spesso una cella, con una sala per parte e muro ai due lati.");
            break;
        case comandi:
            elenco({{"Leva", "Alza le saracinesche e dà l'allarme."}, {"Quadro", "Stacca la corrente: si apre la porta magnetica e cala il buio."}, {"Uscita", "Il montacarichi. Senza, la mappa non si finisce."}, {"Pompe", "Ferma e riaccende le pompe. L'acqua si regola nella scheda Mappa."}, {"Segnale", "Chiude la linea dei treni, e riaprendola ne chiama uno subito."}}, comando_, 2);
            quadretto(x + 41, y, 130, comando_ == 0 ? Sup::leva : comando_ == 1 ? Sup::quadro : comando_ == 2 ? Sup::uscita : comando_ == 3 ? Sup::pompa : Sup::segnale, false), y += 140;
            nota("Si mette sulla faccia del muro che guarda la sala, e porta una piccola luce sua.");
            break;
        case superfici:
            elenco({{"Parete", "La parte bassa del muro."}, {"Fascia", "Ciò che si vede sopra i due metri."}, {"Suolo", "Il pavimento."}, {"Soffitto", "Scegli il cielo per scoprire la sala."}}, dove_, 2);
            spunta(x, y - 2, "Secchio: tutta la zona uguale", secchio_, "Riempie tutte le celle vicine che hanno la stessa superficie."), y += 16;
            pann_sup(y, sup_);
            break;
        case quote:
            elenco({{"Pavimento", "Alza il pavimento di un passo. Con MAIUSC lo abbassa."}, {"Soffitto", "Alza il soffitto di un passo. Con MAIUSC lo abbassa."}, {"Scala", "Gradini che salgono verso il lato scelto."}, {"Colonna", "La mette o la toglie: copre dai colpi."}, {"Ringhiera", "Sul lato della cella più vicino al mouse."},
                    {"Volta", "Un soffitto ad arco lungo il lato più lungo. MAIUSC lo spiana."}, {"Passerella", "Un piano sospeso: ci si passa sopra e sotto. MAIUSC lo toglie."}, {"Pozze", "Bagna il pavimento. MAIUSC lo asciuga."}, {"Cielo", "Toglie il soffitto. MAIUSC lo rimette."}}, forma_, 3);
            if (forma_ < 2) { gradini(x, y, w, "Passo", passo_, 0.05f, 0.05f, 1.0f, "Quanto cambia a ogni gesto. Oltre 0,35 non si sale a piedi."), y += 18; nota("Si sale a piedi fino a 0,35. Un ripiano sotto 0,5 si raggiunge saltando."); }
            if (forma_ == 2) { giostra(x, y, w, "Sale verso", verso_, {"ovest", "est", "nord", "sud"}), y += 18; gradini(x, y, w, "Gradino", gradino_, 0.05f, 0.05f, 0.35f, "Quanto sale ogni cella."), y += 18; nota("Comincia dalla quota della cella ai piedi della scala."); }
            if (forma_ == 5) gradini(x, y, w, "Rialzo", rialzo_, 0.05f, 0.1f, 1.5f), y += 18;
            if (forma_ == 6) {
                if (gradini(x, y, w, "Sotto", sotto_, 0.05f, 0.8f, 3.0f, "Il piano visto da sotto.")) sopra_ = std::max(sopra_, sotto_ + 0.05f);
                y += 18, gradini(x, y, w, "Sopra", sopra_, 0.05f, sotto_ + 0.05f, 3.5f, "Dove si cammina."), y += 20;
                constexpr Sup PIANI[] = {Sup::grata, Sup::pav_lamiera, Sup::legno, Sup::pavimento, Sup::selciato};
                for (int k = 0; k < 5; ++k) if (quadretto(x + k * 43, y, 39, PIANI[k], sol_ == PIANI[k])) sol_ = PIANI[k];
                y += 48, nota("Ci si arriva con una scala. Una ringhiera sul bordo evita di cadere.");
            }
            nota("In questo strumento la pianta mostra le quote, da vicino.");
            break;
        case oggetti: {
            for (int k = 0; k < static_cast<int>(famiglie().size()); ++k) if (bottone(x + k % 2 * 108, y + k / 2 * 20, 104, 17, famiglie()[static_cast<std::size_t>(k)].nome, gruppo_ == k)) gruppo_ = k;
            y += (static_cast<int>(famiglie().size()) + 1) / 2 * 20 + 6;
            std::vector<std::string> v;
            if (gruppo_ == 3) v = valori(); else for (const char* k : famiglie()[static_cast<std::size_t>(gruppo_)].che) v.emplace_back(k);
            const int l = gruppo_ == 3 ? 40 : 40;
            for (std::size_t k = 0; k < v.size(); ++k) if (con_icona(x + static_cast<int>(k) % 5 * 43, y + static_cast<int>(k) / 5 * (l + 3), l, l, figura(v[k]), oggetto_ == v[k], leggibile(v[k]))) oggetto_ = v[k];
            y += (static_cast<int>(v.size()) + 4) / 5 * (l + 3) + 4;
            s_->piccolo.disegna(*t_, x, y, leggibile(oggetto_), c(S::bianco)), y += 14;
            if (gruppo_ == 4) nota("Un incarico per mappa: gli oggetti di un tipo solo. Per il deposito serve anche la carica; per il dispaccio, un ufficiale che lo porti.");
            else if (gruppo_ == 6 && y < CY + CH - 60) nota("Il treno passa dove il suolo è di rotaie da un muro all'altro, per almeno quattro celle.");
            else if (y < CY + CH - 34) nota("Le cose piccole si appoggiano da sole sui tavoli.");
            break;
        }
        case nemici: pann_posto(y, posto_); break;
        case luci: pann_luce(y, luce_), y += 6, spunta(x, y, "Mostra le luci sulla pianta", vedi_luci_); break;
        case partenza: {
            int g = static_cast<int>(std::lround(b_.mappa().partenza_ang * 180 / PI)) % 360;
            if (gradini(x, y, w, "Guarda verso", g, 15, 0, 345, "Zero è est, novanta è sud.", "°")) b_.gesto("partenza", 900), b_.gira({Preso::partenza, 0}, static_cast<float>(g) * PI / 180);
            y += 20, nota("Da qui comincia chi gioca. Conviene una stanza tranquilla, senza nemici in vista.");
            break;
        }
        default: break;
    }
}

bool Editor::pann_posto(int& y, Posto& p) {
    const int x = PX + 10, w = PW - 20;
    bool si = false;
    constexpr const char* CHI[] = {"Guardia", "Scelto: mitra, preciso", "Ufficiale: comanda la squadra", "Mutante: non sente dolore", "Cane: veloce, non apre le porte", "Il Castellano: comanda. L'uscita aspetta che cada", "Il Primario: comanda. L'uscita aspetta che cada", "Il Fonditore: comanda. L'uscita aspetta che cada", "Il Palombaro: comanda. L'uscita aspetta che cada", "Il Capostazione: comanda. L'uscita aspetta che cada"};
    static_assert(std::size(CHI) == static_cast<std::size_t>(Tipo::QUANTI));
    for (int k = 0; k < static_cast<int>(Tipo::QUANTI); ++k)
        if (con_icona(x + k % 5 * 44, y + k / 5 * 68, 41, 64, k == static_cast<int>(Tipo::cane) ? "oggetto.cane_fermo.0" : figura(static_cast<Tipo>(k)) + ".fermo.0", static_cast<int>(p.tipo) == k, CHI[k])) p.tipo = static_cast<Tipo>(k), si = true;
    y += 140;
    int g = (static_cast<int>(std::lround(p.ang * 180 / PI)) % 360 + 360) % 360;
    if (gradini(x, y, w, "Guarda verso", g, 15, 0, 345, "Zero è est, novanta è sud. Anche col tasto R.", "°")) p.ang = static_cast<float>(g) * PI / 180, si = true;
    y += 18;
    si |= gradini(x, y, w, "Grado", p.grado, 1, 0, 6, "Quanto è più forte del solito."), y += 18;
    si |= spunta(x, y, "Dorme", p.dorme, "Resta fermo finché qualcosa non lo sveglia."), si |= spunta(x + 80, y, "Rinforzo", p.rinforzo, "Arriva solo quando si tira la leva."), y += 18;
    s_->piccolo.disegna(*t_, x, y, "Addosso, oltre all'arma", c(S::osso)), y += 12;
    constexpr const char* ROBA[] = {"chiave_oro", "chiave_argento", "caricatore", "cartucce", "granata", "cura", "siero", "calice", "dispaccio", "combinazione"};
    for (int k = 0; k < 10; ++k) {
        const auto e = std::find(p.addosso.begin(), p.addosso.end(), ROBA[k]);
        if (con_icona(x + k * 22, y, 20, 25, figura(ROBA[k]), e != p.addosso.end(), leggibile(ROBA[k]) + ": lo lascia cadere")) { if (e != p.addosso.end()) p.addosso.erase(e); else p.addosso.emplace_back(ROBA[k]); si = true; }
    }
    y += 32;
    s_->piccolo.disegna(*t_, x, y + 4, "Nome", c(S::osso)), si |= campo(x + 40, y, w - 40, 31, p.chi, "Chi ha un nome si annuncia, e lascia qualcosa di buono."), y += 24;
    return si;
}

bool Editor::pann_luce(int& y, Luce& l) {
    const int x = PX + 10, w = PW - 20;
    bool si = false;
    struct Tono { const char* nome; float r, g, b; Gruppo che; };
    constexpr Tono TONI[] = {{"Calda", 2.2f, 1.72f, 1.05f, Gruppo::elettrica}, {"Fredda", 1.9f, 1.92f, 1.9f, Gruppo::elettrica}, {"Candela", 1.7f, 1.12f, 0.55f, Gruppo::tremula}, {"Brace", 2.2f, 1.0f, 0.34f, Gruppo::tremula}, {"Emergenza", 1.5f, 0.2f, 0.12f, Gruppo::emergenza}, {"Verde", 0.6f, 1.6f, 0.7f, Gruppo::fissa}, {"Azzurra", 0.7f, 1.1f, 2.0f, Gruppo::fissa}, {"Luna", 0.45f, 0.63f, 1.05f, Gruppo::fissa}};
    const float forza = std::max({l.r, l.g, l.b, 0.05f});
    int k = 0;
    for (const Tono& t : TONI) {
        const float m = std::max({t.r, t.g, t.b});
        const bool e = std::abs(l.r / forza - t.r / m) + std::abs(l.g / forza - t.g / m) + std::abs(l.b / forza - t.b / m) < 0.05f;
        const int bx = x + k % 4 * 54, by = y + k / 4 * 44;
        if (sopra(bx, by, 50, 40)) aiuto_ = t.nome;
        t_->rettangolo_pieno(bx, by, 50, 40, c(S::nero));
        for (int j = 12; j > 0; j -= 3) {                    // un alone a gradini
            const float q = 1.0f - static_cast<float>(j) / 15.0f;
            const std::uint8_t col = s_->tabelle().vicino(static_cast<int>(255 * t.r / m * q), static_cast<int>(255 * t.g / m * q), static_cast<int>(255 * t.b / m * q));
            for (int i = -j; i <= j; ++i) { const int a = static_cast<int>(std::sqrt(static_cast<float>(j * j - i * i))); t_->linea_orizzontale(bx + 25 - a, bx + 25 + a, by + 20 + i, col); }
        }
        t_->cornice(bx, by, 50, 40, c(e ? S::ambra : sopra(bx, by, 50, 40) ? S::bianco : S::fumo));
        if (sopra(bx, by, 50, 40) && in_.preme) l.r = t.r / m * forza, l.g = t.g / m * forza, l.b = t.b / m * forza, l.gruppo = t.che, si = true;
        ++k;
    }
    y += 94;
    float f = forza;
    if (gradini(x, y, w, "Forza", f, 0.1f, 0.2f, 4.0f, "Quanto è intensa.")) l.r *= f / forza, l.g *= f / forza, l.b *= f / forza, si = true;
    y += 18, si |= gradini(x, y, w, "Raggio", l.raggio, 0.5f, 1.0f, 14.0f, "Fin dove arriva, in celle."), y += 18;
    si |= gradini(x, y, w, "Altezza", l.p.z, 0.05f, -0.9f, 4.9f, "Dal pavimento."), y += 18;
    int g = static_cast<int>(l.gruppo);
    if (giostra(x, y, w, "Specie", g, {"fissa", "elettrica", "tremula", "emergenza"}, "Elettrica si spegne col quadro; emergenza si accende allora.")) l.gruppo = static_cast<Gruppo>(g), si = true;
    y += 20;
    return si;
}

void Editor::pann_selezione(int y) {
    const int x = PX + 10, w = PW - 20;
    const Mappa& m = b_.mappa();
    auto nota = [&](const std::string& s) { y = s_->a_capo(*t_, s, x, y, w, c(S::grigio)) + 6; };
    const auto i = static_cast<std::size_t>(std::max(0, preso_.quale));
    auto azioni = [&] {
        if (bottone(x, y, 104, 17, "Raddoppia", false, "Una copia accanto. CTRL D")) { b_.gesto("raddoppia"); if (const Preso q = b_.doppia(preso_, 0.5f, 0)) preso_ = q; else avvisa(b_.perche()); }
        else if (bottone(x + 108, y, 104, 17, "Togli", false, "CANC")) b_.gesto("togli"), b_.togli(preso_), preso_ = {};
        y += 24;
    };
    if (preso_.che == Preso::nemico) {
        titolo(y, "Nemico"), y += 26;
        Posto p = m.posti[i];
        if (pann_posto(y, p)) b_.gesto("nemico", 2000 + preso_.quale), b_.cambia().posti[i] = p;
        if (bottone(x, y, 104, 17, tappe_ ? "Finisci la ronda" : "Traccia la ronda", tappe_, "Poi clic sulle tappe, nell'ordine.")) tappe_ = !tappe_;
        if (bottone(x + 108, y, 104, 17, "Ferma la ronda", false, "Toglie tutte le tappe.", !m.posti[i].ronda.empty())) b_.gesto("ronda"), b_.cambia().posti[i].ronda.clear();
        y += 22;
        azioni();
    } else if (preso_.che == Preso::luce) {
        titolo(y, "Luce"), y += 26;
        Luce l = m.luci[i];
        if (pann_luce(y, l)) b_.gesto("luce", 3000 + preso_.quale), b_.cambia().luci[i] = l;
        azioni();
    } else if (preso_.che == Preso::oggetto) {
        const Oggetto o = m.oggetti[i];
        titolo(y, "Oggetto"), y += 26;
        t_->rettangolo_pieno(x, y, w, 110, c(S::nero)), s_->icona(*t_, figura(o.tipo), x + w / 2, y + 55, w - 10, 104), y += 118;
        y = s_->a_capo(*t_, leggibile(o.tipo), x, y, w, c(S::bianco)) + 6;
        int g = (static_cast<int>(std::lround(o.ang * 180 / PI)) % 360 + 360) % 360;
        if (gradini(x, y, w, "Verso", g, 15, 0, 345, "Anche col tasto R.", "°")) b_.gesto("gira", 7000 + preso_.quale), b_.gira(preso_, static_cast<float>(g) * PI / 180);
        y += 18;
        float z = o.p.z;
        if (gradini(x, y, w, "Altezza", z, 0.05f, -1.0f, 4.5f, "Si mette da sola; qui si corregge.")) b_.gesto("altezza", 8000 + preso_.quale), b_.cambia().oggetti[i].p.z = z;
        y += 22;
        azioni();
    } else if (preso_.che == Preso::partenza) {
        titolo(y, "Partenza"), y += 26, nota("Trascinala per spostarla. R la gira.");
    } else if (!area_.vuota()) {
        titolo(y, "Area " + std::to_string(area_.w) + " × " + std::to_string(area_.h)), y += 26;
        auto copia = [&] { appunti_ = b_.copia(area_); };
        auto due = [&](const char* a, const char* aa, const char* b, const char* bb) { const int r = bottone(x, y, 104, 17, a, false, aa) ? 1 : bottone(x + 108, y, 104, 17, b, false, bb) ? 2 : 0; y += 20; return r; };
        if (const int r = due("Copia", "CTRL C", "Taglia", "CTRL X")) { copia(); if (r == 2) b_.gesto("taglia"), b_.mura(area_, Sup::pietra, Sup::pietra_alta); else incolla_ = true; }
        if (const int r = due("Specchia", "Scambia est e ovest.", "Ruota", "Un quarto di giro, attorno all'angolo in alto a sinistra.")) {
            copia(), b_.gesto(r == 1 ? "specchia" : "ruota");
            const Bozza::Ritaglio q = r == 1 ? Bozza::specchia(appunti_) : Bozza::ruota(appunti_);
            if (r == 2) b_.mura(area_, Sup::pietra, Sup::pietra_alta);
            b_.incolla(q, area_.x, area_.y), area_.w = q.w, area_.h = q.h;
        }
        if (const int r = due("Svuota", "Toglie le cose e lascia i muri.", "Mura", "Torna tutto muro.")) { b_.gesto(r == 1 ? "svuota" : "mura"); if (r == 1) b_.svuota(area_); else b_.mura(area_, Sup::pietra, Sup::pietra_alta); }
        y += 6;
        int n = 0, o = 0;
        for (const Posto& p : m.posti) n += area_.dentro(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
        for (const Oggetto& p : m.oggetti) o += area_.dentro(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
        nota(std::to_string(n) + " nemici e " + std::to_string(o) + " oggetti qui dentro.");
    } else {
        titolo(y, "Seleziona"), y += 26;
        nota("Clic su una cosa per spostarla e cambiarne le proprietà."), nota("Trascina sul vuoto per prendere un'area: si copia, si specchia, si ruota.");
        spunta(x, y, "Nomi delle sale", nomi_, "Tasto G"), y += 16, spunta(x, y, "Luci", vedi_luci_), y += 22;
        // quanto c'è, in tutto
        const std::vector<std::pair<const char*, int>> v{{"Celle libere", esame_.celle}, {"Sale", static_cast<int>(m.sale.size())}, {"Nemici", static_cast<int>(m.posti.size())}, {"Oggetti", static_cast<int>(m.oggetti.size())}, {"Luci", static_cast<int>(m.luci.size())}, {"Segreti", esame_.segreti}, {"Tesori", esame_.tesori}, {"Casse", esame_.casse}, {"Colpi", esame_.munizioni}, {"Passi fino all'uscita", esame_.percorso}};
        for (const auto& [a, b] : v) s_->piccolo.disegna(*t_, x, y, a, c(S::osso)), s_->piccolo.disegna(*t_, x + w, y, std::to_string(b), c(S::bianco), Allinea::destra), y += 13;
    }
}

void Editor::pann_mappe(int y) {
    const int x = PX + 10, w = PW - 20;
    if (!elenco_letto_) elenco_ = disegnate(cartella_), elenco_letto_ = true;
    // chi butta via qualcosa lo chiede due volte
    auto certo = [&](int quale, const char* di) { if (!b_.cambiata() || conferma_ == quale) { conferma_ = 0; return true; } conferma_ = quale, avvisa(di); return false; };
    if (bottone(x, y, 104, 19, "Salva", b_.cambiata(), "Nella tua cartella, col nome del titolo. CTRL S")) salva();
    if (bottone(x + 108, y, 104, 19, "Tutta nuova", conferma_ == 1, "Una mappa di sola roccia, da scavare.") && certo(1, "Ci sono modifiche non salvate: un altro clic le butta via.")) comincia(Bozza(larga_, alta_).mappa()), pannello_ = p_strumento;
    y += 30;
    s_->piccolo.disegna(*t_, x, y, "Le tue mappe", c(S::osso)), y += 14;
    constexpr int RIGHE = 12;
    if (elenco_.empty()) y = s_->a_capo(*t_, "Ancora nessuna. Ciò che salvi compare qui e in Un livello solo.", x, y, w, c(S::grigio)) + 8;
    if (sopra(PX, y, PW, RIGHE * 20) && in_.rotella) riga_ -= in_.rotella;
    riga_ = std::clamp(riga_, 0, std::max(0, static_cast<int>(elenco_.size()) - RIGHE));
    for (int k = riga_; k < std::min(riga_ + RIGHE, static_cast<int>(elenco_.size())); ++k, y += 20) {
        const Disegnata d = elenco_[static_cast<std::size_t>(k)];
        if (bottone(x, y, w - 22, 17, d.titolo, d.file == file_ || conferma_ == 100 + k, ("Apri " + d.file + ".map").c_str()) && certo(100 + k, "Ci sono modifiche non salvate: un altro clic le butta via.")) { if (apri(d.file)) chiede_ = Chiede::scena; return; }
        if (bottone(x + w - 18, y, 18, 17, "X", conferma_ == 200 + k, "Mette da parte questa mappa. Il file resta nella cartella, con un altro nome.")) {
            if (conferma_ == 200 + k) {
                std::error_code e;
                std::filesystem::rename(cartella_ + "/" + d.file + ".map", cartella_ + "/" + d.file + ".tolta", e);
                if (d.file == file_) file_.clear();
                conferma_ = 0, elenco_letto_ = false, avvisa(e ? "Non si può spostare: " + e.message() + "." : "Tolta dall'elenco. Il file è " + d.file + ".tolta");
            } else conferma_ = 200 + k, avvisa("Un altro clic la toglie dall'elenco.");
        }
    }
    y = CY + CH - 30;
    if (bottone(x, y, w, 21, b_.cambiata() ? "Salva e torna al titolo" : "Torna al titolo", false, "")) { if (!b_.cambiata() || salva()) chiede_ = Chiede::esce; }
    if (b_.cambiata() && bottone(x, y - 24, w, 19, "Torna al titolo senza salvare", conferma_ == 2) && certo(2, "Un altro clic butta via le modifiche.")) chiede_ = Chiede::esce;
}

void Editor::pann_mappa(int y) {
    const int x = PX + 10, w = PW - 20;
    const Mappa& m = b_.mappa();
    s_->piccolo.disegna(*t_, x, y, "Titolo", c(S::osso)), y += 11;
    std::string s = m.titolo;
    if (campo(x, y, w, 11, s, "Il nome della mappa, e del suo file.")) b_.gesto("titolo", 501), b_.cambia().titolo = s;
    y += 26;
    int p = 0;
    for (int k = 0; k < static_cast<int>(PALETTE.size()); ++k) if (m.palette == PALETTE[static_cast<std::size_t>(k)]) p = k;
    if (giostra(x, y, w, "Palette", p, {"castello", "bunker", "officine", "cisterne", "scalo", "fonderia", "quartieri"}, "I 256 colori del luogo, e la sua musica.")) b_.gesto("palette", 502), b_.cambia().palette = PALETTE[static_cast<std::size_t>(p)], chiede_ = Chiede::scena;
    y += 20;
    float a = std::max({m.ambiente[0], m.ambiente[1], m.ambiente[2]});
    if (gradini(x, y, w, "Luce di fondo", a, 0.02f, 0.0f, 0.6f, "Quanto si vede dove non arriva nessuna lampada.")) {
        b_.gesto("luce di fondo", 503);
        Mappa& q = b_.cambia();
        q.ambiente = {a * 0.75f, a * 0.8f, a};
    }
    y += 20;
    float l = std::max({m.luna_colore[0], m.luna_colore[1], m.luna_colore[2]});
    if (gradini(x, y, w, "Luna", l, 0.1f, 0.0f, 2.0f, "Quanto entra dalle sale senza soffitto.")) b_.gesto("luna", 504), b_.cambia().luna_colore = {l * 0.43f, l * 0.6f, l};
    y += 20;
    if (bool acqua = m.allagabile(); spunta(x, y, "Acqua che sale e scende", acqua, "Riempie tutto ciò che sta sotto la sua quota. Serve il comando delle pompe.")) {
        b_.gesto("acqua", 505);
        Mappa& q = b_.cambia();
        const Mappa asciutta;
        q.acqua_bassa = acqua ? -0.42f : asciutta.acqua_bassa, q.acqua_alta = acqua ? -0.06f : asciutta.acqua_alta, q.acqua_ferma = false;
    }
    y += 18;
    if (m.allagabile()) {
        constexpr float PASSO = 0.02f;
        float giu = m.acqua_bassa, su = m.acqua_alta;
        bool ferma = m.acqua_ferma;
        gradini(x, y, w, "Quando pompano", giu, PASSO, -2.0f, 3.9f, "La quota dell'acqua con le pompe accese."), y += 18;
        gradini(x, y, w, "Quando sono ferme", su, PASSO, -1.9f, 4.0f, "La quota a cui arriva. Oltre 0,55 sopra il fondo si cammina molto piano."), y += 18;
        const bool a_mano = std::abs(giu - m.acqua_bassa) > PASSO * 0.9f || std::abs(su - m.acqua_alta) > PASSO * 0.9f;       // l'arrotondamento da solo non cambia la mappa
        if (a_mano && giu < su - PASSO * 0.5f) b_.gesto("quota dell'acqua", 506), b_.cambia().acqua_bassa = giu, b_.cambia().acqua_alta = su;
        if (spunta(x, y, "Si comincia con le pompe ferme", ferma)) b_.gesto("pompe", 507), b_.cambia().acqua_ferma = ferma;
        y += 18;
    }
    bool binari = false;
    for (int j = 0; j < m.altezza() && !binari; ++j) for (int i = 0; i < m.larghezza() && !binari; ++i) binari = !m.at(i, j).muro && (m.at(i, j).pav == Sup::rotaie_x || m.at(i, j).pav == Sup::rotaie_y);
    if (binari) {
        int ogni = m.treni > 0 ? m.treni : 24;
        bool ferma = m.linea_ferma;
        if (gradini(x, y, w, "Un treno ogni", ogni, 2, 6, 120, "Secondi fra un treno e l'altro, su ogni binario.", " s")) b_.gesto("treni", 508), b_.cambia().treni = ogni;
        y += 18;
        if (spunta(x, y, "Si comincia con la linea chiusa", ferma)) b_.gesto("linea", 509), b_.cambia().linea_ferma = ferma;
        y += 18;
    }
    y += 10;
    s_->piccolo.disegna(*t_, x, y, "Misure: ora " + std::to_string(m.larghezza()) + " × " + std::to_string(m.altezza()), c(S::osso)), y += 16;
    gradini(x, y, w, "Larghezza", larga_, 2, Bozza::MINIMO, Bozza::MASSIMO), y += 18, gradini(x, y, w, "Altezza", alta_, 2, Bozza::MINIMO, Bozza::MASSIMO), y += 20;
    if (bottone(x, y, w, 19, "Ridimensiona", false, "Ciò che c'è resta al centro. Quello che esce si perde, ma si può annullare.", larga_ != m.larghezza() || alta_ != m.altezza())) {
        b_.gesto("misure");
        if (b_.ridimensiona(larga_, alta_, (larga_ - m.larghezza()) / 2, (alta_ - m.altezza()) / 2)) centra(static_cast<float>(larga_) / 2, static_cast<float>(alta_) / 2);
    }
    y += 34;
    s_->a_capo(*t_, "La mappa si salva come testo: si può leggere, copiare e mandare a chi vuole giocarla.", x, y, w, c(S::grigio));
}

int Editor::pann_dosi(int y) {
    const int x = PX + 10, w = PW - 20;
    Dosi& d = rich_.dosi;
    s_->piccolo.disegna(*t_, x, y, "Dosi: cento è come sempre", c(S::grigio)), y += 14;
    for (const auto& [n, v, aiuto] : {std::tuple{"Nemici", &d.nemici, "Quanti sono."}, {"Scelti", &d.scelti, "Quanti di loro sono scelti e ufficiali."}, {"Cani", &d.cani, "Quanti cani."}, {"Colpi", &d.colpi, "Munizioni a terra."}, {"Cure", &d.cure, "Cassette e pasti."}, {"Tesori", &d.tesori, "Valori e reperti."}, {"Casse", &d.casse, "Casse di armi."}, {"Luci", &d.luci, "Quante lampade sono accese."}})
        cursore(x, y, w, n, *v, aiuto), y += 16;
    return y + 4;
}

void Editor::pann_genera(int y) {
    const int x = PX + 10, w = PW - 20;
    int s = static_cast<int>(rich_.seme);
    std::string cifre = std::to_string(s);
    s_->piccolo.disegna(*t_, x, y + 4, "Seme", c(S::osso));
    if (campo(x + 40, y, w - 94, 21, cifre, "Lo stesso seme dà sempre lo stesso livello.")) { std::string q; for (char k : cifre) if (k >= '0' && k <= '9' && q.size() < 9) q += k; rich_.seme = static_cast<std::uint32_t>(std::max(1, std::atoi(q.c_str()))); }
    if (bottone(x + w - 50, y, 50, 15, "A sorte")) rich_.seme = 1 + static_cast<std::uint32_t>(std::fmod(ora_ * 100003.0, 999983.0));
    y += 24;
    int g = rich_.grandezza - 1, q = rich_.quartiere + 1, i = static_cast<int>(rich_.carattere);
    if (giostra(x, y, w, "Grandezza", g, {"piccolo", "medio", "grande"})) rich_.grandezza = g + 1;
    y += 18;
    if (giostra(x, y, w, "Quartiere", q, {"a sorte", "castello", "bunker", "officine", "cisterne", "scalo"})) rich_.quartiere = q - 1;
    y += 18;
    if (giostra(x, y, w, "Indole", i, {"guarnigione", "arsenale", "corsia", "caveau", "buio", "comando"}, "Che cosa ha di particolare. Comando: in fondo c'è un'arena.")) rich_.carattere = static_cast<Indole>(i);
    y += 18, gradini(x, y, w, "Grado", rich_.grado, 1, 0, 6, "Quanti sono e quanto valgono."), y += 18;
    giostra(x, y, w, "Serrature", rich_.dosi.serrature, {"a sorte", "una", "due", "tre", "quattro"}), y += 22;
    y = pann_dosi(y);
    if (bottone(x, y, 104, 21, "Genera", conferma_ == 3, "Prende il posto di ciò che c'è: si può annullare.")) {
        try {
            Mappa m = genera(rich_);
            m.titolo = b_.mappa().titolo == "Senza nome" ? m.titolo : b_.mappa().titolo;
            const bool altra = m.palette != b_.mappa().palette;
            const int lw = m.larghezza(), lh = m.altezza();
            b_.gesto("genera"), b_.sostituisci(std::move(m)), preso_ = {}, area_ = {}, larga_ = lw, alta_ = lh, riemp_.quartiere = std::max(0, rich_.quartiere);
            for (int k = 0; k < Spedizione::QUARTIERI; ++k) if (b_.mappa().palette == nome(static_cast<Quartiere>(k))) riemp_.quartiere = k;
            q_ = 8, centra(static_cast<float>(lw) / 2, static_cast<float>(lh) / 2), avvisa("Fatto. CTRL Z per tornare a prima.");
            if (altra) chiede_ = Chiede::scena;
        } catch (const std::exception& e) { avvisa(std::string("Con queste dosi non riesce: ") + e.what() + "."); }
    }
    if (bottone(x + 108, y, 104, 21, "Il seguente", false, "Il seme dopo, con le stesse regole.")) ++rich_.seme, avvisa("Seme " + std::to_string(rich_.seme) + ": ora premi Genera.");
    y += 26;
    if (bottone(x, y, w, 17, "Dosi di sempre", false, "", rich_.dosi != Dosi{})) rich_.dosi = {};
}

void Editor::pann_riempi(int y) {
    const int x = PX + 10, w = PW - 20;
    y = s_->a_capo(*t_, "Mette arredi, nemici e bottino come farebbe il generatore, nelle sale che hai disegnato tu.", x, y, w, c(S::grigio)) + 8;
    std::vector<std::string> v{"adatto"};
    for (const std::string& k : mestieri()) v.push_back(k);
    giostra(x, y, w, "Mestiere", mestiere_, v, "Che stanza è. Adatto: decide dalla misura."), y += 18;
    giostra(x, y, w, "Quartiere", riemp_.quartiere, {"castello", "bunker", "officine", "cisterne", "scalo"}, "Decide arredi, materiali e presidio."), y += 18;
    gradini(x, y, w, "Grado", riemp_.grado, 1, 0, 6), y += 20;
    spunta(x, y, "Arredi e luci", riemp_.arredi), spunta(x + 112, y, "Nemici", riemp_.nemici), y += 16;
    spunta(x, y, "Bottino", riemp_.bottino), spunta(x + 112, y, "Materiali", riemp_.pelli, "Cambia anche pareti, pavimento e soffitto."), y += 16;
    spunta(x, y, "Prima svuota", riemp_.svuota, "Toglie ciò che c'era. Le chiavi e chi ha un nome restano."), y += 22;
    y = pann_dosi(y);
    const Mappa& m = b_.mappa();
    // la sala è quella dell'area scelta, o quella guardata per ultima
    const float ax = area_.vuota() ? mira_.x : static_cast<float>(area_.x) + static_cast<float>(area_.w) / 2, ay = area_.vuota() ? mira_.y : static_cast<float>(area_.y) + static_cast<float>(area_.h) / 2;
    const int sx = static_cast<int>(ax), sy = static_cast<int>(ay);
    auto fai = [&](int cx, int cy) {
        Riempimento r = riemp_;
        r.x = cx, r.y = cy, r.dosi = rich_.dosi, r.dosi.serrature = 0, r.seme = static_cast<std::uint32_t>(1 + std::fmod(ora_ * 100003.0, 999983.0)), r.mestiere = mestiere_ && cx >= 0 ? v[static_cast<std::size_t>(mestiere_)] : "";
        Mappa n = m;
        if (!riempi(n, r)) return avvisa("In quel punto non c'è una sala.");
        b_.gesto(cx < 0 ? "riempi tutto" : "riempi una sala"), b_.sostituisci(std::move(n)), preso_ = {}, avvisa("Fatto. Un altro clic ne prova uno diverso, CTRL Z torna a prima.");
    };
    if (bottone(x, y, w, 21, "Riempi la sala in " + std::to_string(sx) + "," + std::to_string(sy), false, "L'ultima sala su cui è passato il mouse.", m.dentro(sx, sy) && !m.at(sx, sy).muro)) fai(sx, sy);
    y += 24;
    if (bottone(x, y, w, 21, "Riempi tutta la mappa", conferma_ == 4, "Ogni sala, con il mestiere che le sta bene.")) fai(-1, -1);
    if (sopra(PX, CY, PW, CH) && m.dentro(sx, sy) && !m.at(sx, sy).muro) {      // dove andrebbe
        t_->imposta_ritaglio({CX, CY, CW, CH});
        const int a = px(ax), b = py(ay);
        t_->linea_orizzontale(a - 9, a + 9, b, c(S::ambra)), t_->linea_verticale(a, b - 9, b + 9, c(S::ambra)), t_->cornice(a - 5, b - 5, 11, 11, c(S::ambra));
        t_->togli_ritaglio();
    }
}

void Editor::pann_controllo(int y) {
    const int x = PX + 10, w = PW - 20;
    const std::size_t d = esame_.difetti.size(), a = esame_.avvisi.size();
    y = s_->a_capo(*t_, d ? "Così non si può finire. Clic su una riga per andarci." : a ? "La mappa si può finire. Questi sono consigli." : "La mappa si può finire, e non c'è niente da dire.", x, y, w, c(d ? S::rosso : S::verde)) + 8;
    const std::vector<std::pair<const char*, int>> v{{"Passi fino all'uscita", esame_.percorso}, {"Serrature", esame_.serrature}, {"Nemici", esame_.nemici}, {"Colpi", esame_.munizioni}, {"Casse", esame_.casse}, {"Segreti", esame_.segreti}, {"Tesori", esame_.tesori}, {"Specie", esame_.tipi}};
    for (std::size_t k = 0; k < v.size(); ++k) {
        const int cx = x + static_cast<int>(k % 2) * 110;
        s_->piccolo.disegna(*t_, k % 2 ? cx : x, y, k == 0 ? "Percorso" : v[k].first, c(S::osso)), s_->piccolo.disegna(*t_, cx + 100, y, std::to_string(v[k].second), c(S::bianco), Allinea::destra);
        if (k % 2) y += 13;
    }
    y += 6;
    const int n = static_cast<int>(d + a), fine = CY + CH - 14;
    if (sopra(PX, y, PW, fine - y) && in_.rotella) riga_ -= in_.rotella;
    riga_ = std::clamp(riga_, 0, std::max(0, n - 8));
    for (int k = riga_; k < n && y < fine - 24; ++k) {
        const std::string& s = k < static_cast<int>(d) ? esame_.difetti[static_cast<std::size_t>(k)] : esame_.avvisi[static_cast<std::size_t>(k) - d];
        const int y0 = y;
        t_->rettangolo_pieno(x, y + 1, 4, 5, c(k < static_cast<int>(d) ? S::rosso : S::ambra));
        std::string t = s;
        if (!t.empty()) t[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
        const bool qui = sopra(PX, y0 - 2, PW, 12);
        y = s_->a_capo(*t_, t, x + 10, y, w - 10, c(qui ? S::bianco : S::osso)) + 5;
        if (sopra(PX, y0 - 2, PW, y - y0) && in_.preme) {     // "... in 12,8": ci si va
            int cx = 0, cy = 0;
            if (const auto q = s.rfind(" in "); q != std::string::npos && std::sscanf(s.c_str() + q, " in %d,%d", &cx, &cy) == 2) { if (q_ < 16) q_ = 16; centra(static_cast<float>(cx) + 0.5f, static_cast<float>(cy) + 0.5f), area_ = {cx, cy, 1, 1}, strumento_ = seleziona; }
        }
    }
    if (n > 8) s_->piccolo.disegna(*t_, x, fine, "Rotella: altre righe, " + std::to_string(n) + " in tutto", c(S::grigio));
}

void Editor::pann_aiuto(int y) {
    const int x = PX + 10;
    constexpr std::pair<const char*, const char*> RIGHE[] = {
        {"V S W", "scegli, sala, muro"}, {"P K T", "passaggi, comandi, superfici"}, {"H O N", "quote, oggetti, nemici"}, {"L B", "luci, partenza"}, {"1 2 3 4 5", "le famiglie degli oggetti"}, {"", ""},
        {"Rotella", "vicino, lontano"}, {"Tasto destro", "trascina la pianta"}, {"Frecce", "scorri la pianta"}, {"F", "mappa al centro"}, {"G", "nomi delle sale"}, {"", ""},
        {"C", "prendi sotto il mouse"}, {"R", "gira. Con MAIUSC all'indietro"}, {"M", "specchia la copia"}, {"CTRL", "al centro della cella"}, {"CANC", "togli"}, {"ESC", "lascia"}, {"", ""},
        {"CTRL Z, Y", "annulla, rifai"}, {"CTRL C, X, V", "copia, taglia, incolla"}, {"CTRL D", "raddoppia"}, {"CTRL A", "tutta la mappa"}, {"CTRL S", "salva"}, {"", ""},
        {"F5", "prova la mappa"}, {"MAIUSC F5", "prova da qui"}, {"F6", "giro senza nemici"}, {"F7", "controllo"}};
    for (const auto& [a, b] : RIGHE) {
        if (*a) s_->piccolo.disegna(*t_, x, y, a, c(S::ambra)), y = std::max(y + 14, s_->a_capo(*t_, b, x + 84, y, PW - 104, c(S::osso)) + 2);
        else y += 6;
    }
}

}  // namespace officina
