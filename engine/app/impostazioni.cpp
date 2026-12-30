#include "impostazioni.hpp"

#include <algorithm>
#include <cmath>
#include <ostream>

#include "scena.hpp"

namespace officina {

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
using C = Capitolo_i;
using I = Impostazioni;
using R = Regola;
constexpr Regola TAVOLA[] = {
    {C::schermo, "intero", "Schermo intero", "Il gioco prende tutto il monitor. F11 lo cambia in ogni momento.", &I::intero, R::sino, 0, 1, 1},
    {C::schermo, "riempi", "Riempimento", "Come l'immagine 16:9 occupa lo schermo o la finestra: a tutta grandezza senza deformarla, stirata fino ai bordi, oppure solo a multipli esatti, con le bande nere attorno.", &I::riempi, R::scelta, 0, 2, 1, "mantieni 16:9|stira fino ai bordi|multipli esatti"},
    {C::schermo, "pixel", "Pixel", "Uniformi: tutti larghi uguali a ogni misura. Netti: nessuna sfumatura, ma fuori dai multipli esatti qualcuno è più largo. Morbidi: tutta l'immagine è sfumata.", &I::pixel, R::scelta, 0, 2, 1, "uniformi|netti|morbidi"},
    {C::schermo, "monitor", "Monitor", "Su quale schermo sta il gioco, se ne hai più di uno.", &I::monitor, R::scelta, 0, 4, 1, "quello attuale|primo|secondo|terzo|quarto"},
    {C::schermo, "grandezza", "Grandezza della finestra", "Quando non è a schermo intero. I bordi si possono sempre trascinare.", &I::grandezza, R::scelta, 0, 4, 1, "la più grande esatta|960 x 540|1920 x 1080|2880 x 1620|3840 x 2160"},
    {C::schermo, "sincrono", "Sincronia verticale", "Aspetta il monitor prima di cambiare immagine: niente strappi. Spenta, i comandi arrivano un istante prima.", &I::sincrono, R::sino, 0, 1, 1},
    {C::schermo, "limite", "Immagini al secondo", "Un tetto fa lavorare meno il computer. Conta soprattutto con la sincronia spenta.", &I::limite, R::numero, 0, 240, 30, ""},
    {C::schermo, "righe", "Righe del tubo catodico", "Le righe scure dei monitor dell'epoca. Servono almeno due punti di schermo per pixel.", &I::righe, R::scelta, 0, 3, 1, "nessuna|leggere|medie|marcate"},
    {C::schermo, "luce", "Luminosità", "Quanta luce in tutto.", &I::luce, R::percento, 50, 150, 5},
    {C::schermo, "contrasto", "Contrasto", "La distanza fra i chiari e gli scuri.", &I::contrasto, R::percento, 60, 150, 5},
    {C::schermo, "colore", "Colore", "A zero si gioca in bianco e nero.", &I::colore, R::percento, 0, 160, 10},
    {C::schermo, "gamma", "Ombre", "Schiarisce le ombre senza bruciare le luci: da alzare se nei corridoi bui non si vede niente.", &I::gamma, R::percento, 60, 200, 5},

    {C::immagine, "aspetto", "Aspetto", "La palette e la serie di figure. F2 le scorre mentre giochi.", &I::aspetto, R::scelta, 0, 9, 1, ""},
    {C::immagine, "fov", "Campo visivo", "Quanto si vede ai lati. Largo dà più velocità, stretto avvicina.", &I::fov, R::numero, 60, 110, 2, "°"},
    {C::immagine, "dondolio", "Dondolio del passo", "Quanto ondeggiano la vista e l'arma camminando. A zero la vista resta ferma.", &I::dondolio, R::percento, 0, 150, 10},
    {C::immagine, "scossa", "Scossa delle esplosioni", "Quanto trema la vista quando scoppia qualcosa vicino.", &I::scossa, R::percento, 0, 150, 10},
    {C::immagine, "lampi", "Lampi", "Quanto rischiarano la stanza spari, scoppi e fuochi. Da abbassare se la luce che lampeggia ti dà fastidio.", &I::lampi, R::percento, 0, 100, 10},
    {C::immagine, "pezzi", "Macerie", "Quante assi, mattoni e lamiere si disegnano, a cominciare dalle più vicine. Ci sono comunque: rotolano e suonano anche se non si vedono.", &I::pezzi, R::numero, 0, 160, 20, ""},
    {C::immagine, "detriti", "Detriti", "Quante schegge volano e quante ne restano a terra. Meno detriti, più immagini al secondo sui computer lenti.", &I::detriti, R::percento, 0, 100, 10},
    {C::immagine, "ferita", "Bordo rosso quando ti colpiscono", "Il segno che dice da che parte arriva il colpo resta comunque.", &I::ferita, R::sino, 0, 1, 1},
    {C::immagine, "arma_in_vista", "Arma in mano", "Toglierla libera la vista, e le istantanee.", &I::arma, R::scelta, 0, 1, 1, "nascosta|in vista"},
    {C::immagine, "segni", "Segni sulle armi", "Graffi e metallo nudo dove le mani consumano, e una tacca ogni cinque nemici caduti con quell'arma.", &I::segni, R::scelta, 0, 2, 1, "tutti|solo le tacche|nessuno"},
    {C::immagine, "misure", "Misure tecniche", "Immagini al secondo, tempo di disegno, colori usati e seme. Anche con F3.", &I::misure, R::sino, 0, 1, 1},

    {C::interfaccia, "quadro", "Quadro", "Essenziale lascia salute e colpi. Nascosto toglie tutto, tranne gli inviti e la vita dei comandanti.", &I::quadro, R::scelta, 0, 2, 1, "completo|essenziale|nascosto"},
    {C::interfaccia, "mirino", "Mirino", "La forma del segno al centro.", &I::mirino, R::scelta, 0, 5, 1, "croce e punto|croce|punto|cerchio|spigoli|nessuno"},
    {C::interfaccia, "mirino_colore", "Colore del mirino", "Quando un colpo va a segno cambia colore comunque.", &I::mirino_colore, R::scelta, 0, 5, 1, "bianco|verde|ciano|ambra|rosso|nero"},
    {C::interfaccia, "mirino_grande", "Grandezza del mirino", "Quanto sono lunghi e spessi i suoi tratti.", &I::mirino_grande, R::numero, 1, 4, 1, ""},
    {C::interfaccia, "mirino_vivo", "Mirino che si apre", "Si allarga quando il tiro è impreciso: correndo, saltando, a raffica.", &I::mirino_vivo, R::sino, 0, 1, 1},
    {C::interfaccia, "centro", "Parte colpita", "Scrive TESTA, BRACCIO o GAMBA quando il colpo arriva lì.", &I::centro, R::sino, 0, 1, 1},
    {C::interfaccia, "inviti", "Inviti", "Le scritte che dicono che cosa fa il tasto davanti a porte, leve e oggetti.", &I::inviti, R::sino, 0, 1, 1},
    {C::interfaccia, "indole", "Carattere dei nemici", "Una riga su chi stai guardando: coraggioso, nervoso, cacciatore.", &I::indole, R::sino, 0, 1, 1},
    {C::interfaccia, "punti", "Esperienza guadagnata", "Le righe che compaiono a ogni impresa.", &I::punti, R::sino, 0, 1, 1},
    {C::interfaccia, "avvisi", "Messaggi", "Ciò che hai raccolto e ciò che è successo, in alto al centro.", &I::avvisi, R::sino, 0, 1, 1},
    {C::interfaccia, "sottotitoli", "Sottotitoli", "Quello che i soldati si dicono, quando sei abbastanza vicino da sentirlo. Spenti, le notizie arrivano lo stesso sulla pianta.", &I::sottotitoli, R::scelta, 0, 2, 1, "spenti|piccoli|grandi"},

    {C::audio, "a_tutto", "Volume generale", "Vale per ogni altro volume di questa pagina.", &I::tutto, R::percento, 0, 100, 5},
    {C::audio, "a_musica", "Musica", "I brani, che cambiano con la tensione.", &I::musica, R::percento, 0, 130, 5},
    {C::audio, "a_effetti", "Effetti", "Spari, passi, voci, porte.", &I::effetti, R::percento, 0, 100, 5},
    {C::audio, "a_ambiente", "Ambiente", "Forni, pioggia, ventole: ciò che non smette mai.", &I::ambiente, R::percento, 0, 100, 5},
    {C::audio, "a_voci", "Voci", "Chi parla, tossisce, russa. Abbassarle non toglie i sottotitoli.", &I::voci, R::percento, 0, 100, 5},
    {C::audio, "a_menu", "Menu e avvisi", "Gli scatti dei menu, gli obiettivi raggiunti.", &I::menu, R::percento, 0, 100, 5},
    {C::audio, "a_larghezza", "Larghezza stereo", "A zero tutto suona al centro: meglio se ascolti con un orecchio solo o con un altoparlante.", &I::larghezza, R::percento, 0, 125, 25},
    {C::audio, "a_eco", "Eco delle stanze", "Una sala rimbomba, un corridoio risuona, all'aperto quasi niente. A zero gli spari restano asciutti.", &I::eco, R::percento, 0, 150, 10},
    {C::audio, "a_sordina", "Silenzio in secondo piano", "Tace quando passi a un'altra finestra.", &I::sordina, R::sino, 0, 1, 1},

    {C::puntamento, "mouse_x", "Mouse, di lato", "Quanto gira la vista muovendo il mouse a destra e a sinistra.", &I::mouse_x, R::percento, 10, 400, 5},
    {C::puntamento, "mouse_y", "Mouse, in verticale", "Lo stesso, in su e in giù.", &I::mouse_y, R::percento, 10, 400, 5},
    {C::puntamento, "mouse_giu", "Mouse rovesciato", "Spingere in avanti abbassa lo sguardo, come in aereo.", &I::mouse_giu, R::sino, 0, 1, 1},
    {C::puntamento, "mouse_lente", "Velocità nel cannocchiale", "Con l'occhio alla lente la vista rallenta già da sé, in proporzione all'ingrandimento. Qui si corregge.", &I::mouse_lente, R::percento, 20, 200, 10},
    {C::puntamento, "pad_x", "Levetta, di lato", "La velocità della levetta dello sguardo.", &I::pad_x, R::percento, 20, 300, 10},
    {C::puntamento, "pad_y", "Levetta, in verticale", "Lo stesso, in su e in giù.", &I::pad_y, R::percento, 20, 300, 10},
    {C::puntamento, "pad_giu", "Levetta rovesciata", "In avanti abbassa lo sguardo.", &I::pad_giu, R::sino, 0, 1, 1},
    {C::puntamento, "pad_zona", "Zona morta", "Da alzare se la vista si muove da sola con la levetta ferma.", &I::pad_zona, R::percento, 5, 50, 1},
    {C::puntamento, "pad_scambia", "Levette scambiate", "Si cammina con la destra e si guarda con la sinistra.", &I::pad_scambia, R::sino, 0, 1, 1},
    {C::puntamento, "vibra", "Vibrazione", "Spari, ferite ed esplosioni, se il gamepad la prevede.", &I::vibra, R::percento, 0, 100, 10},

    {C::gioco, "velocita", "Velocità di gioco", "Rallenta o accelera tutto: nemici, colpi, movimento, treni. Il mouse e la musica restano come sono.", &I::velocita, R::percento, 50, 200, 5},
    {C::gioco, "corsa", "Andatura", "Che cosa si fa senza premere niente. Il tasto «Cammina piano» fa l'altra. Camminare fa meno rumore.", &I::corsa, R::scelta, 0, 1, 1, "si corre|si cammina"},
    {C::gioco, "mira", "Tasto della mira", "Il fucile resta alla guancia finché tieni premuto, oppure fino alla pressione seguente.", &I::mira, R::scelta, 0, 1, 1, "da tenere|una volta sì e una no"},
    {C::gioco, "destro", "Coltello con il fucile in mano", "Subito: il tasto del coltello colpisce sempre. Breve o lungo: un tocco colpisce, tenerlo premuto fa prendere la mira.", &I::destro, R::scelta, 0, 1, 1, "subito|breve o lungo"},
    {C::gioco, "sola", "Ricarica da sola", "A caricatore vuoto l'arma si ricarica senza chiedere.", &I::sola, R::sino, 0, 1, 1},
    {C::gioco, "pausa", "Pausa in secondo piano", "Il gioco si ferma quando passi a un'altra finestra.", &I::pausa, R::sino, 0, 1, 1},
    {C::gioco, "nemici", "Guardie nelle mappe a mano", "Quante sorvegliano la Fonderia e i Quartieri. Nei livelli generati le decidono il seme e le dosi.", &I::nemici, R::numero, 3, 10, 1, ""},
};
constexpr const char* NOMI_AZIONI[] = {"Avanti", "Indietro", "Passo a sinistra", "Passo a destra", "Gira a sinistra", "Gira a destra", "Spara", "Mira con il fucile", "Coltello", "Granata", "Ricarica", "Usa, apri, prendi", "Salta", "Abbassati (da tenere)", "Abbassati e resta giù", "Cammina piano, trattieni il fiato", "Cura", "Trascina un corpo", "Prima arma", "Seconda arma", "Terza arma", "Arma precedente", "Arma seguente", "Inventario", "Pianta"};
static_assert(std::size(NOMI_AZIONI) == AZIONI);
constexpr const char* CHIAVI[] = {"avanti", "indietro", "sinistra", "destra", "gira_s", "gira_d", "spara", "mira", "coltello", "granata", "ricarica", "usa", "salta", "abbassati", "alterna", "cammina", "cura", "trascina", "arma1", "arma2", "arma3", "precedente", "seguente", "zaino", "pianta"};
static_assert(std::size(CHIAVI) == AZIONI);
constexpr const char* POSTI[] = {"t1_", "t2_", "tp_"};

std::vector<std::string> spezza(const char* s) {
    std::vector<std::string> v(1);
    for (; *s; ++s) if (*s == '|') v.emplace_back(); else v.back() += *s;
    return v;
}
}  // namespace

const char* nome(Azione a) { return NOMI_AZIONI[static_cast<std::size_t>(a)]; }
const char* nome(Capitolo_i c) { constexpr const char* n[] = {"Schermo", "Immagine", "Interfaccia", "Audio", "Mouse e pad", "Comandi", "Gioco"}; return n[static_cast<std::size_t>(c)]; }

std::array<Tasti, static_cast<std::size_t>(AZIONI)> Impostazioni::di_serie() {
    constexpr int M = tasto::MOUSE;
    // SDL: SUD 0, EST 1, OVEST 2, NORD 3, BACK 4, L3 7, R3 8, LB 9, RB 10, croce su 11, giù 12, sinistra 13, destra 14
    return {{{26, 82, 0}, {22, 81, 0}, {4, 0, 0}, {7, 0, 0}, {80, 0, 0}, {79, 0, 0}, {M + 1, 0, tasto::GRILLETTO_D}, {29, M + 4, tasto::GRILLETTO_S}, {25, M + 3, 10}, {10, M + 2, 11}, {21, 0, 3}, {8, 9, 4}, {44, 0, 1},
             {224, 0, 0}, {6, 0, 2}, {225, 0, 8}, {11, 0, 12}, {27, 0, 9}, {30, 0, 0}, {31, 0, 0}, {32, 0, 0}, {tasto::ROTELLA_SU, 75, 14}, {tasto::ROTELLA_GIU, 20, 15}, {12, 0, 5}, {43, 0, 13}}};
}

std::string nome_tasto(int c) {
    if (c <= 0) return "";
    if (c >= 4 && c <= 29) return std::string(1, static_cast<char>('A' + c - 4));
    if (c >= 30 && c <= 39) return std::string(1, static_cast<char>(c == 39 ? '0' : '1' + c - 30));
    if (c >= 58 && c <= 69) return "F" + std::to_string(c - 57);
    if (c >= 89 && c <= 98) return "TASTIERINO " + std::to_string((c - 88) % 10);
    switch (c) {
        case 40: return "INVIO"; case 41: return "ESC"; case 42: return "BACKSPACE"; case 43: return "TAB"; case 44: return "SPAZIO"; case 57: return "BLOC MAIUSC";
        case 45: return "'"; case 46: return "ì"; case 47: return "è"; case 48: return "+"; case 49: return "ù"; case 51: return "ò"; case 52: return "à"; case 53: return "\\"; case 54: return ","; case 55: return "."; case 56: return "-"; case 100: return "<";
        case 73: return "INS"; case 74: return "INIZIO"; case 75: return "PAG SU"; case 76: return "CANC"; case 77: return "FINE"; case 78: return "PAG GIÙ";
        case 79: return "DESTRA"; case 80: return "SINISTRA"; case 81: return "GIÙ"; case 82: return "SU";
        case 84: return "TASTIERINO /"; case 85: return "TASTIERINO *"; case 86: return "TASTIERINO -"; case 87: return "TASTIERINO +"; case 88: return "TASTIERINO INVIO"; case 99: return "TASTIERINO .";
        case 224: return "CTRL"; case 225: return "MAIUSC"; case 226: return "ALT"; case 228: return "CTRL DESTRO"; case 229: return "MAIUSC DESTRO"; case 230: return "ALT GR";
        case tasto::MOUSE + 1: return "TASTO SINISTRO"; case tasto::MOUSE + 2: return "TASTO CENTRALE"; case tasto::MOUSE + 3: return "TASTO DESTRO"; case tasto::MOUSE + 4: return "TASTO LATERALE 1"; case tasto::MOUSE + 5: return "TASTO LATERALE 2";
        case tasto::ROTELLA_SU: return "ROTELLA SU"; case tasto::ROTELLA_GIU: return "ROTELLA GIÙ";
        default: return (c > tasto::MOUSE ? "MOUSE " : "TASTO ") + std::to_string(c > tasto::MOUSE ? c - tasto::MOUSE : c);
    }
}
std::string nome_pad(int c) {
    constexpr const char* n[] = {"", "A", "B", "X", "Y", "BACK", "GUIDA", "START", "L3", "R3", "LB", "RB", "CROCE SU", "CROCE GIÙ", "CROCE SINISTRA", "CROCE DESTRA"};
    if (c == tasto::GRILLETTO_S) return "LT";
    if (c == tasto::GRILLETTO_D) return "RT";
    return c <= 0 ? "" : c < static_cast<int>(std::size(n)) ? n[c] : "PULSANTE " + std::to_string(c - 1);
}

std::span<const Regola> regole() { return TAVOLA; }
std::vector<const Regola*> regole(Capitolo_i c) {
    std::vector<const Regola*> v;
    for (const Regola& r : TAVOLA) if (r.dove == c) v.push_back(&r);
    return v;
}
std::string valore(const Regola& r, const Impostazioni& i) {
    const int v = i.*r.quale;
    switch (r.tipo) {
        case Regola::sino: return v ? "sì" : "no";
        case Regola::percento: return std::to_string(v) + "%";
        case Regola::scelta: { const auto p = spezza(r.parole); return v >= 0 && v < static_cast<int>(p.size()) ? p[static_cast<std::size_t>(v)] : std::to_string(v); }
        case Regola::numero: break;
    }
    return r.quale == &Impostazioni::limite && v == 0 ? "senza limite" : std::to_string(v) + r.parole;
}
void cambia(const Regola& r, Impostazioni& i, int verso) {
    int& v = i.*r.quale;
    if (r.tipo == Regola::scelta || r.tipo == Regola::sino) { const int n = r.massimo - r.minimo + 1; v = r.minimo + ((v - r.minimo + verso) % n + n) % n; }
    else v = std::clamp(v + verso * r.passo, r.minimo, r.massimo);
}

bool Impostazioni::leggi(const std::string& chiave, int v) {
    // le opzioni di prima della 0.58 andavano da 0 a 10, o da 1 a 30
    if (chiave == "volume") return tutto = std::clamp(v * 10, 0, 100), true;
    if (chiave == "musica") return musica = std::clamp(v * 10, 0, 100), true;
    if (chiave == "mouse") return mouse_x = mouse_y = std::clamp(v * 10, 10, 400), true;
    for (const Regola& r : TAVOLA) if (chiave == r.chiave) return this->*r.quale = std::clamp(v, r.minimo, r.massimo), true;
    if (chiave.size() > 3 && chiave[0] == 't')
        for (int p = 0; p < 3; ++p)
            if (chiave.starts_with(POSTI[p]))
                for (std::size_t k = 0; k < tasti.size(); ++k) if (chiave.compare(3, std::string::npos, CHIAVI[k]) == 0) return tasti[k].at(p) = std::clamp(v, 0, 1200), true;
    return false;
}
void Impostazioni::scrivi(std::ostream& f) const {
    for (const Regola& r : TAVOLA) f << r.chiave << " " << this->*r.quale << "\n";
    const auto serie = di_serie();
    for (std::size_t k = 0; k < tasti.size(); ++k)          // solo ciò che è stato cambiato: chi non tocca niente avrà i tasti nuovi delle versioni nuove
        for (int p = 0; p < 3; ++p) if (tasti[k].at(p) != serie[k].at(p)) f << POSTI[p] << CHIAVI[k] << " " << tasti[k].at(p) << "\n";
}
void Impostazioni::assegna(Azione a, int posto, int codice) {
    if (codice != tasto::NIENTE)
        for (Tasti& t : tasti) {
            if (posto == 2) { if (t.pad == codice) t.pad = 0; }
            else for (int p = 0; p < 2; ++p) if (t.at(p) == codice) t.at(p) = 0;
        }
    tasti[static_cast<std::size_t>(a)].at(posto) = codice;
}
int Impostazioni::di_chi(int codice, bool pad) const {
    if (codice != tasto::NIENTE)
        for (std::size_t k = 0; k < tasti.size(); ++k) if (pad ? tasti[k].pad == codice : tasti[k].primo == codice || tasti[k].secondo == codice) return static_cast<int>(k);
    return -1;
}
int Impostazioni::senza() const {
    for (std::size_t k = 0; k < tasti.size(); ++k) if (!tasti[k].primo && !tasti[k].secondo) return static_cast<int>(k);
    return -1;
}

void Legenda::aggiorna(const Impostazioni& i, const std::function<std::string(int)>& lettera) {
    for (std::size_t k = 0; k < tastiera.size(); ++k) {
        const int c = i.tasti[k].primo ? i.tasti[k].primo : i.tasti[k].secondo;
        const std::string l = lettera && c > 0 && c < tasto::MOUSE ? lettera(c) : "";
        tastiera[k] = !c ? "?" : l.empty() ? nome_tasto(c) : l, pad[k] = i.tasti[k].pad ? nome_pad(i.tasti[k].pad) : tastiera[k];
    }
}
std::string Legenda::segno(const std::string& s, bool col_pad) const {
    using A = Azione;
    constexpr std::pair<const char*, A> SEGNI[] = {{"W", A::avanti}, {"S", A::indietro}, {"A", A::sinistra}, {"D", A::destra}, {"TASTO_SINISTRO", A::spara}, {"V", A::coltello}, {"G", A::granata}, {"R", A::ricarica}, {"E", A::usa}, {"SPAZIO", A::salta}, {"CTRL", A::abbassati}, {"C", A::alterna}, {"MAIUSC", A::cammina}, {"H", A::cura}, {"X", A::trascina}, {"Q", A::seguente}, {"I", A::zaino}, {"TAB", A::pianta}, {"Z", A::mira}, {"1", A::arma1}, {"2", A::arma2}, {"3", A::arma3}};
    if (tastiera[0].empty()) return s;                      // nessuno l'ha riempita: valgono i tasti di serie
    for (const auto& [n, a] : SEGNI) if (s == n) return (col_pad ? pad : tastiera)[static_cast<std::size_t>(a)];
    return s;
}
std::string Legenda::segno_pad(const std::string& s) const {
    const auto serie = Impostazioni::di_serie();
    const int croce = s == "SU" ? 12 : s == "GIU" ? 13 : s == "SINISTRA" ? 14 : s == "DESTRA" ? 15 : 0;
    for (std::size_t k = 0; k < serie.size() && !pad[k].empty(); ++k) if (serie[k].pad && (serie[k].pad == croce || nome_pad(serie[k].pad) == s)) return pad[k];
    return s;
}
std::string Legenda::frase(const std::string& s, bool col_pad) const {
    const auto k = s.find("  ");
    return k == std::string::npos ? s : segno(s.substr(0, k), col_pad) + s.substr(k);
}

// --- la schermata -------------------------------------------------------------------------------------------------------
// A sinistra i capitoli, a destra le voci con il loro valore, sotto che cosa fa quella scelta
Scena::Punto_i Scena::sotto_i(const Impostazioni& i, int capitolo, int scorre, int x, int y) const {
    (void)i;
    Punto_i p;
    if (x >= 24 && x < 212 && y >= 78) { const int k = (y - 78) / 30; if (k < static_cast<int>(Capitolo_i::QUANTI)) p.capitolo = k; }
    if (x >= 232 && x < W - 24 && y >= 78 + (capitolo == static_cast<int>(Capitolo_i::comandi) ? 20 : 0) && y < 430) {
        const bool tasti = capitolo == static_cast<int>(Capitolo_i::comandi);
        p.voce = scorre + (y - (tasti ? 98 : 78)) / RIGA_I;
        p.posto = !tasti ? (x > 560 ? x > 720 ? 1 : -1 : 0) : x < 480 ? -1 : std::min(2, (x - 480) / 152);
        if (p.voce >= voci_i(capitolo)) p.voce = -1;
    }
    return p;
}
int Scena::voci_i(int capitolo) const {
    const auto c = static_cast<Capitolo_i>(capitolo);
    return (c == Capitolo_i::comandi ? AZIONI : static_cast<int>(regole(c).size())) + 1;       // l'ultima rimette tutto com'era
}

void Scena::impostazioni(Tela& t, const Impostazioni& i, int capitolo, int voce, int posto, int scorre, bool attende, const std::string& detto, const std::function<std::string(int)>& lettera) const {
    const auto c = static_cast<Capitolo_i>(capitolo);
    const int voci = voci_i(capitolo), righe = c == Capitolo_i::comandi ? RIGHE_I - 1 : RIGHE_I;
    vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 30, "IMPOSTAZIONI", ui_[bianco], Allinea::sinistra, ui_[nero]);
    medio.disegna(t, 240, 38, nome(c), ui_[ambra], Allinea::sinistra, ui_[nero]);
    targa(t, 20, 70, 196, 30 * static_cast<int>(Capitolo_i::QUANTI) + 16, 2);
    for (int k = 0; k < static_cast<int>(Capitolo_i::QUANTI); ++k) {
        const int y = 78 + k * 30;
        if (k == capitolo) t.rettangolo_pieno(20, y, 196, 28, ui_[fumo]), t.rettangolo_pieno(20, y, 3, 28, ui_[ambra]);
        medio.disegna(t, 34, y + 7, nome(static_cast<Capitolo_i>(k)), ui_[k == capitolo ? bianco : osso]);
    }
    targa(t, 228, 70, W - 252, 368, 2);
    int y = 78;
    const Impostazioni serie;
    if (c == Capitolo_i::comandi) {
        piccolo.disegna(t, 480 + 6, y + 2, "TASTO", ui_[grigio]), piccolo.disegna(t, 632 + 6, y + 2, "UN ALTRO", ui_[grigio]), piccolo.disegna(t, 784 + 6, y + 2, "GAMEPAD", ui_[grigio]);
        t.linea_orizzontale(236, W - 34, y + 15, ui_[fumo]), y += 20;
    }
    const auto quali = regole(c);
    for (int k = scorre; k < std::min(voci, scorre + righe); ++k, y += RIGA_I) {
        const bool qui = k == voce;
        if (qui) t.rettangolo_pieno(232, y, W - 262, RIGA_I - 1, ui_[fumo]), t.rettangolo_pieno(232, y, 3, RIGA_I - 1, ui_[ambra]);
        const std::uint8_t tinta = ui_[qui ? bianco : osso];
        const int ty = y + 6;
        if (k == voci - 1) { piccolo.disegna(t, 246, ty, std::string("Rimetti com'era: ") + nome(c), ui_[qui ? ambra : grigio]); continue; }
        if (c == Capitolo_i::comandi) {
            const Tasti &q = i.tasti[static_cast<std::size_t>(k)], &s = serie.tasti[static_cast<std::size_t>(k)];
            piccolo.disegna(t, 246, ty, nome(static_cast<Azione>(k)), tinta);
            for (int p = 0; p < 3; ++p) {
                const int x = 480 + p * 152;
                const std::string l = p < 2 && lettera && q.at(p) > 0 && q.at(p) < tasto::MOUSE ? lettera(q.at(p)) : "";
                const bool scelto = qui && p == posto;
                if (scelto) t.cornice(x, y + 1, 148, RIGA_I - 3, ui_[ambra]);
                const std::string che = scelto && attende ? "premi..." : p == 2 ? nome_pad(q.pad) : l.empty() ? nome_tasto(q.at(p)) : l;
                piccolo.disegna(t, x + 6, ty, che.empty() ? "-" : che, ui_[scelto && attende ? ambra : che.empty() ? grigio : q.at(p) != s.at(p) ? verde : qui ? bianco : osso]);
            }
            continue;
        }
        const Regola& r = *quali[static_cast<std::size_t>(k)];
        const int v = i.*r.quale;
        const std::string che = r.quale == &Impostazioni::aspetto ? aspetti_[static_cast<std::size_t>(std::clamp(v, 0, static_cast<int>(aspetti_.size()) - 1))].nome : valore(r, i);
        const std::uint8_t suo = ui_[v != serie.*r.quale ? verde : qui ? bianco : osso];
        piccolo.disegna(t, 246, ty, r.nome, tinta);
        auto punta = [&](int x, int verso) { for (int q = 0; q < 5; ++q) t.linea_verticale(x + verso * q, y + RIGA_I / 2 - 5 + q, y + RIGA_I / 2 + 3 - q, ui_[qui ? ambra : fumo]); };
        punta(566, -1), punta(W - 42, 1);
        if (r.tipo == Regola::numero || r.tipo == Regola::percento) {      // una barra, con la tacca di dov'era
            constexpr int X = 580, L = 220;
            auto dove = [&](int q) { return X + (L - 1) * (q - r.minimo) / std::max(1, r.massimo - r.minimo); };
            t.rettangolo_pieno(X, y + 8, L, 6, ui_[inchiostro]), t.rettangolo_pieno(X, y + 8, std::max(1, dove(v) - X + 1), 6, suo);
            t.rettangolo_pieno(dove(serie.*r.quale), y + 6, 1, 10, ui_[grigio]), t.rettangolo_pieno(dove(v) - 1, y + 5, 3, 12, ui_[bianco]);
            piccolo.disegna(t, W - 56, ty, che, suo, Allinea::destra);
        } else piccolo.disegna(t, 736, ty, che, suo, Allinea::centro);
    }
    if (voci > righe) {                                     // quanto resta sopra e sotto
        const int alto = righe * RIGA_I, y0 = c == Capitolo_i::comandi ? 98 : 78;
        t.rettangolo_pieno(W - 29, y0, 3, alto, ui_[inchiostro]), t.rettangolo_pieno(W - 29, y0 + alto * scorre / voci, 3, alto * righe / voci, ui_[grigio]);
    }
    targa(t, 20, 446, W - 44, 58, 2);
    std::string testo = detto;
    if (testo.empty() && voce == voci - 1) testo = "Riporta questa sola pagina ai valori di serie. Le altre restano come le hai lasciate.";
    else if (testo.empty()) testo = c == Capitolo_i::comandi ? "INVIO cambia il tasto scelto, CANC lo toglie. Un tasto già usato passa alla voce nuova. ESC, F2, F3, F11 e F12 non si spostano." : quali[static_cast<std::size_t>(voce)]->testo;
    a_capo(t, testo, 34, 456, c == Capitolo_i::interfaccia ? 700 : W - 76, ui_[detto.empty() ? osso : ambra]);
    if (c == Capitolo_i::interfaccia) t.rettangolo_pieno(W - 150, 450, 110, 50, ui_[fumo]), segno_mirino(t, i, W - 95, 475, 8, tinta_mirino(i));      // il mirino com'è adesso
    piccolo.disegna(t, 32, H - 20, attende ? "Premi il tasto da usare   ESC  lascia com'era" : c == Capitolo_i::comandi ? "SU E GIÙ  scegli   DI LATO  colonna   TAB  pagina   INVIO  cambia   CANC  togli   ESC  indietro" : "SU E GIÙ  scegli   DI LATO  cambia   TAB  pagina   CANC  come di serie   ESC  indietro   anche col mouse", ui_[osso]);
}

void Scena::segno_mirino(Tela& t, const Impostazioni& i, int cx, int cy, int a, std::uint8_t suo) const {
    enum { croce_punto, croce, punto, cerchio, spigoli, nessuno };
    const int lungo = 4 + 2 * i.mirino_grande, grosso = (i.mirino_grande + 1) / 2;
    auto riga = [&](int x, int y, int w, int h) { t.rettangolo_pieno(x + 1, y + 1, w, h, ui_[nero]), t.rettangolo_pieno(x, y, w, h, suo); };
    const int m = grosso / 2;
    if (i.mirino == croce_punto || i.mirino == croce) riga(cx - a - lungo + 1, cy - m, lungo, grosso), riga(cx + a, cy - m, lungo, grosso), riga(cx - m, cy - a - lungo + 1, grosso, lungo), riga(cx - m, cy + a, grosso, lungo);
    if (i.mirino == cerchio) {
        const int r = a + i.mirino_grande;
        for (int k = 0; k < 8 * r; ++k) {
            const float w = static_cast<float>(k) * 0.7853982f / static_cast<float>(r);
            const int x = cx + static_cast<int>(std::lround(std::cos(w) * static_cast<float>(r))), y = cy + static_cast<int>(std::lround(std::sin(w) * static_cast<float>(r)));
            for (int p = 0; p < grosso; ++p) for (int q = 0; q < grosso; ++q) t.pixel(x + p, y + q, suo);
        }
    }
    if (i.mirino == spigoli)
        for (int sx : {-1, 1}) for (int sy : {-1, 1}) {
            const int x = cx + sx * a, y = cy + sy * a, l = lungo / 2 + 1;
            riga(sx < 0 ? x - l + 1 : x, y, l, grosso), riga(x, sy < 0 ? y - l + 1 : y, grosso, l);
        }
    if (i.mirino == croce_punto || i.mirino == cerchio) t.pixel(cx, cy, suo);
    if (i.mirino == punto) riga(cx - m - (i.mirino_grande > 1), cy - m - (i.mirino_grande > 1), grosso + 1 + (i.mirino_grande > 1), grosso + 1 + (i.mirino_grande > 1));
}

}  // namespace officina
