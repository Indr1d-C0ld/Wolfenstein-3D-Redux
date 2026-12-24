#include "nucleo/lezioni.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace officina {

namespace {
using I = Istruttore;
using M = Mondo;
constexpr int BERSAGLI = 3;

bool dentro(const Sala& s, const Punto& p) { return p.x >= static_cast<float>(s.x) && p.y >= static_cast<float>(s.y) && p.x < static_cast<float>(s.x + s.w) && p.y < static_cast<float>(s.y + s.h); }
bool sgombra(const Mondo& m, const char* sala) {
    const auto& v = m.mappa().sale;
    const auto s = std::find_if(v.begin(), v.end(), [&](const Sala& q) { return q.nome == sala; });
    return s != v.end() && std::none_of(m.guardie.begin(), m.guardie.end(), [&](const Guardia& a) { return a.viva() && dentro(*s, a.p); });
}

constexpr std::array<Lezione, LEZIONI> TAVOLA{{
    {"cantina", "Guardati intorno", "Il mouse gira la testa, le lettere muovono i piedi. Fai due passi.", "MOUSE W A S D", "LEVE", [](const I& i, const M& m) { return i.girato > 1.2f && m.g.passo > 1.5f; }},
    {"cantina", "Apri la porta", "Mettiti davanti alla porta e usala. Si richiude da sola.", "E", "Y", [](const I&, const M& m) {
        return std::any_of(m.porte.begin(), m.porte.end(), [&](const Porta& p) { return p.stato != Porta::chiusa && std::hypot(static_cast<float>(p.x) + 0.5f - m.g.p.x, static_cast<float>(p.y) + 0.5f - m.g.p.y) < 2.5f; }); }},
    {"poligono", "Rompi tre cose", "Vasi e giare, ma anche le lampade: quasi tutto si rompe. Più ti muovi, più la mira si apre.", "TASTO_SINISTRO", "RT", [](const I&, const M& m) { return m.rotti >= BERSAGLI; }},
    {"poligono", "Ricarica a tempo", "Ricarica, poi premi ancora lo stesso tasto quando la tacca passa sul tratto dorato: la ricarica si chiude subito.", "R R", "X X", [](const I&, const M& m) { return m.g.perfette > 0; }},
    {"infermeria", "Curati", "Raccogli la cassetta passandoci sopra. Se non ti serve tutta resta in tasca: usala quando vuoi.", "H", "SU", [](const I& i, const M&) { return i.curato > 0; }},
    {"infermeria", "Scegli da una cassa", "Aprila, guarda i due pezzi e prendine uno. L'altro è perso.", "E", "Y", [](const I&, const M& m) {
        return m.casse_aperte > 0 && std::none_of(m.cose.begin(), m.cose.end(), [](const Cosa& c) { return c.presente && c.gruppo >= 0; }); }},
    {"infermeria", "Guarda che cosa hai", "L'inventario ferma il tempo: armi, tasche e abiti. Un pezzo in tasca si monta da lì.", "I", "BACK", [](const I& i, const M&) { return i.ha_aperto(I::zaino); }},
    {"guardiola", "Resta al buio", "La barra LUCE dice quanto ti si vede. Abbassati e tieniti dove è buio.", "CTRL", "B", [](const I&, const M& m) { return m.g.basso && m.esposizione() < 0.30f; }},
    {"guardiola", "Alle spalle", "Avvicinati piano da dietro: il coltello non sveglia nessuno.", "V", "LB", [](const I&, const M& m) { return m.g.silenziose > 0; }},
    {"guardiola", "Sposta il corpo", "Un caduto alla luce si nota da lontano. Prendilo, trascinalo, e lascialo con lo stesso tasto.", "X", "R3", [](const I&, const M& m) { return m.g.trascina >= 0; }},
    {"deposito", "Lancia una granata", "Ce ne sono due dietro la porta, vicino ai barili. Apri, lancia, e togliti di mezzo.", "G", "RB", [](const I&, const M& m) { return std::any_of(m.bombe.begin(), m.bombe.end(), [](const Bomba& b) { return !b.nemica; }); }},
    {"deposito", "Finisci il lavoro", "Chi è sotto tiro cerca riparo. Fallo anche tu, e sporgiti solo per sparare.", "TASTO_SINISTRO", "RT", [](const I&, const M& m) { return sgombra(m, "deposito"); }},
    {"radio", "Un incarico", "Su ogni piano c'è un lavoro facoltativo. Tieni premuto finché la radio tace: al piano dopo nessuno chiamerà aiuto.", "E", "Y", [](const I&, const M& m) { return m.impegno.stato == Impegno::fatto; }},
    {"radio", "Consulta la pianta", "Mostra ciò che hai già visto: porte, chiavi e incarico.", "TAB", "GIU", [](const I& i, const M&) { return i.ha_aperto(I::pianta); }},
    {"armeria", "Prendi la doppietta", "Un'arma a terra si raccoglie come le altre cose, poi si sceglie e si tiene in mano.", "E 3", "Y DESTRA", [](const I&, const M& m) { return m.g.arma().modello == Modello::doppietta; }},
    {"armeria", "Bussa forte", "Da un passo, spara alla porta chiusa: la doppietta la spalanca e stordisce chi c'è dietro.", "TASTO_SINISTRO", "RT", [](const I&, const M& m) { return m.g.sfondate > 0; }},
    {"corpo_di_guardia", "Adesso sul serio", "Sono in tre e sanno sparare. Usa le colonne, cambia posto, ricarica a tempo.", "TASTO_SINISTRO R", "RT X", [](const I&, const M& m) { return sgombra(m, "corpo_di_guardia"); }},
    {"corpo_di_guardia", "Esci di qui", "La leva apre la saracinesca. Il montacarichi, in fondo, porta alla notte vera.", "E", "Y", [](const I&, const M& m) { return m.esito == Esito::vinta; }},
}};
}  // namespace

const Lezione& lezione(int k) { return TAVOLA[static_cast<std::size_t>(std::clamp(k, 0, LEZIONI - 1))]; }

Corredo Istruttore::corredo() {
    Corredo c;
    c.salute = 75, c.granate = 2;                           // una cassetta vale trenta: a 75 finisce in tasca, e si impara H
    return c;
}
int Istruttore::fatte() const { return static_cast<int>(std::count(stati_.begin(), stati_.end(), fatta)); }

int Istruttore::stanza(const Mappa& m, const Punto& p) const {
    for (const Sala& s : m.sale)
        if (dentro(s, p)) for (int k = 0; k < LEZIONI; ++k) if (s.nome == TAVOLA[static_cast<std::size_t>(k)].sala) return k;
    return -1;
}

bool Istruttore::tic(const Mondo& m) {
    if (salute_ < 0) ang_ = m.g.ang, salute_ = m.g.salute;
    girato += std::abs(std::remainder(m.g.ang - ang_, 6.2831853f)), ang_ = m.g.ang;
    curato += std::max(0, m.g.salute - salute_), salute_ = m.g.salute;
    ++da_;
    if (m.esito == Esito::persa) return false;
    // una stanza nuova: ciò che resta di quelle prima si salta, e da qui si riprende se va male
    if (const int k = stanza(m.mappa(), m.g.p); k > apre_) {
        apre_ = k, entrando_ = m.g, porta_ = m.g.p, verso_ = m.g.ang;
        entrando_.salute = std::max(entrando_.salute, 60), entrando_.granate = std::max(entrando_.granate, 1);
        for (int i = 0; i < k; ++i) if (stato(i) == da_fare && !TAVOLA[static_cast<std::size_t>(i)].fatta(*this, m)) stati_[static_cast<std::size_t>(i)] = saltata;
    }
    bool una = false;
    attuale_ = -1;
    for (int k = 0; k < LEZIONI; ++k) {
        const Lezione& l = TAVOLA[static_cast<std::size_t>(k)];
        const bool arrivata = k <= apre_ || (apre_ >= 0 && !std::strcmp(l.sala, TAVOLA[static_cast<std::size_t>(apre_)].sala));
        if (!arrivata) break;
        if (stato(k) == fatta) continue;
        if (l.fatta(*this, m)) stati_[static_cast<std::size_t>(k)] = fatta, ultima_ = k, da_ = 0, una = true;      // anche una saltata, se la si fa più tardi
        else if (stato(k) == da_fare && attuale_ < 0) attuale_ = k;
    }
    return una;
}

Mondo Istruttore::riprende(const Mappa& mappa, std::uint32_t seme) const {
    Mappa m = mappa;
    if (apre_ > 0) {
        m.partenza = porta_, m.partenza_ang = verso_;
        std::erase_if(m.posti, [&](const Posto& p) { const int k = stanza(mappa, p.p); return k >= 0 && k < apre_; });
        m.presidio = static_cast<int>(m.posti.size());
    }
    Corredo c = apre_ > 0 ? entrando_ : corredo();
    rifornisci(c);
    return Mondo(m, seme, 7, c);
}

}  // namespace officina
