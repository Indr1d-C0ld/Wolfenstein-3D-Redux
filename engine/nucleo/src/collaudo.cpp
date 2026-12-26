// Il controllo di una mappa generata. Legge soltanto la mappa finita, con le stesse regole di cammino del gioco: chi la disegna non può barare.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "nucleo/conti.hpp"
#include "nucleo/generatore.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};

// Che cosa si è già ottenuto: chiavi, leva, corrente staccata
struct Avuto { bool oro = false, argento = false, leva = false, magnete = false; };

// Gli oggetti che fanno riconoscere una sala: ne servono almeno due diversi
const std::map<std::string, std::set<std::string>>& tipici() {
    static const std::map<std::string, std::set<std::string>> v = {
        {"ingresso", {"armatura", "stendardo", "fusto", "lavabo", "vaso", "alberello", "barile", "caricatore"}}, {"montacarichi", {"barile", "fusto", "botte", "lampada", "cura", "caricatore"}},
        {"refettorio", {"tavola", "lampadario", "pasto", "calice", "stendardo"}}, {"cucina", {"stufa", "pentole", "botte", "lavabo", "pasto", "giara"}}, {"studio", {"tavolo", "vaso", "spighe", "alberello", "armatura", "scrigno", "calice"}},
        {"caserma", {"branda", "lavabo", "lance", "tavolo"}}, {"celle", {"branda", "scheletro", "gabbia", "gabbia_ossa", "appeso", "ossa", "ciotola"}}, {"laboratorio", {"lavabo", "fusto", "tavolo", "gabbia", "cura"}},
        {"infermeria", {"branda", "lavabo", "cura"}}, {"armeria", {"lance", "armatura", "mitra", "fucile", "rotante", "doppietta", "balestra", "segnalatore", "lanciafiamme", "caricatore", "cartucce", "cassa1", "cassa2"}}, {"magazzino", {"botte", "fusto", "barile", "giara"}}, {"caldaia", {"stufa", "fusto", "vapore", "barile"}},
        {"cripta", {"ossa", "scheletro", "resti", "pozzo_secco", "colonna", "gabbia_ossa", "croce"}}, {"cortile", {"pozzo", "alberello", "rampicanti", "piantana", "spighe"}},
        {"tesoreria", {"croce", "calice", "scrigno", "corona", "vita"}}, {"cabina", {"fusto", "barile", "lampada", "lavabo", "caricatore"}},
        {"arena", {"armatura", "lance", "stendardo", "branda", "lavabo", "gabbia", "fusto", "barile", "caricatore", "bombole", "scafandro", "remi", "valvola", "boa", "panca", "valigie", "carrello", "gru_idrica"}},
        {"cisterna", {"barca", "boa", "cima", "cavo", "valvola", "scafandro", "remi", "bombole"}}, {"pompe", {"idrovora", "valvola", "bombole", "fusto"}},
        {"stazione", {"panca", "valigie", "carrello", "semaforo", "campana", "lampione", "gru_idrica"}}, {"rimessa", {"carrello", "respingente", "gru_idrica", "semaforo", "campana", "fusto"}}};
    return v;
}
bool appeso(const std::string& t) { return t == "lume" || t == "lampada" || t == "lampadario" || t == "pentole" || t == "gabbia" || t == "gabbia_ossa" || t == "appeso"; }
bool premio(const std::string& t) { return t == "croce" || t == "calice" || t == "scrigno" || t == "corona" || t == "vita" || t == "caricatore" || t == "cartucce" || t == "mitra" || t == "fucile" || t == "rotante" || t == "doppietta" || t == "balestra" || t == "segnalatore" || t == "lanciafiamme" || t == "pallettoni" || t == "dardi" || t == "razzi" || t == "tanica" || t == "cura" || t == "chiave_oro" || t == "chiave_argento" || t == "reperto" || t == "veste" || t.starts_with("cassa"); }
bool porta(const Posto& p, const char* che) { return std::find(p.addosso.begin(), p.addosso.end(), che) != p.addosso.end(); }

class Esame {
public:
    Esame(const Mappa& m, int grandezza, bool libera = false) : m_(m), libera_(libera), g_(grandezza), largo_(m.larghezza()), alto_(m.altezza()) {
        Mappa a = m, s = m;
        for (int y = 0; y < alto_; ++y)
            for (int x = 0; x < largo_; ++x) {
                if (m.at(x, y).uso == Uso::saracinesca) a.at(x, y).c = s.at(x, y).c = 1.0f;
                if (m.at(x, y).uso == Uso::segreto && !m.at(x, y).muro) s.at(x, y).f = 0.0f;
            }
        mondi_.emplace_back(m, 1, 0), mondi_.emplace_back(a, 1, 0), mondi_.emplace_back(s, 1, 0);
        partenza_ = mondi_[0].nodo(m.partenza);
    }
    Rapporto esegui() {
        misure();
        cammino();
        if (!libera_) sale();
        oggetti();
        nemici();
        incarico();
        return r_;
    }

private:
    template <class... T> void grave(const T&... pezzi) { std::string s; ((s += pezzi), ...); r_.difetti.push_back(s); }
    template <class... T> void difetto(const T&... pezzi) { std::string s; ((s += pezzi), ...); (libera_ ? r_.avvisi : r_.difetti).push_back(s); }
    std::string qui(float x, float y) const { return " in " + std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y)); }
    int sala(int x, int y) const {
        for (std::size_t i = 0; i < m_.sale.size(); ++i) if (const Sala& s = m_.sale[i]; x >= s.x && y >= s.y && x < s.x + s.w && y < s.y + s.h) return static_cast<int>(i);
        return -1;
    }
    std::vector<std::int16_t> passi(const Avuto& a, bool segreti = false) {
        Mondo& w = mondi_[segreti ? 2 : a.leva ? 1 : 0];
        w.g.chiavi = (a.oro ? 1 : 0) | (a.argento ? 2 : 0), w.sganciata = a.magnete;
        return w.distanze(partenza_, Passo::giocatore);
    }
    // quanti passi per prendere una cosa in quel punto: dentro la cella oppure da una accanto; -1 se non ci si arriva
    int fino_a(const std::vector<std::int16_t>& d, const Punto& p) const {
        const int x = static_cast<int>(p.x), y = static_cast<int>(p.y), n = mondi_[0].nodo(p);
        if (d[static_cast<std::size_t>(n)] >= 0) return d[static_cast<std::size_t>(n)];
        int v = -1;
        for (int k = 0; k < 4; ++k)
            if (m_.dentro(x + DX[k], y + DY[k]))
                if (const int q = m_.indice(x + DX[k], y + DY[k]) * 2, t = d[static_cast<std::size_t>(q)]; t >= 0 && std::abs(p.z - mondi_[0].centro(q).z) <= 0.6f && (v < 0 || t + 1 < v)) v = t + 1;
        return v;
    }
    bool uscita_in(const Sala& s) const {
        for (int y = s.y - 1; y <= s.y + s.h; ++y) for (int x = s.x - 1; x <= s.x + s.w; ++x) if (m_.dentro(x, y) && m_.at(x, y).uso == Uso::uscita) return true;
        return false;
    }
    int comando(const std::vector<std::int16_t>& d, Uso u, Sup s) const {
        int v = -1;
        for (int y = 0; y < alto_; ++y)
            for (int x = 0; x < largo_; ++x)
                if (m_.at(x, y).uso == u)
                    for (int k = 0; k < 4; ++k)
                        for (int liv = 0; liv < 2 && m_.dentro(x + DX[k], y + DY[k]); ++liv) {
                            const int n = m_.indice(x + DX[k], y + DY[k]) * 2 + liv, t = d[static_cast<std::size_t>(n)];
                            if (t >= 0 && m_.at(x, y).fascia(mondi_[0].centro(n).z + 0.7f, k) == s && (v < 0 || t < v)) v = t;
                        }
        return v;
    }

    // si gioca la mappa a tavolino, una serratura alla volta; `senza` è quella che si finge impossibile da aprire
    bool esce(int senza, std::vector<Avuto>* storia, int* lungo) {
        Avuto a;
        for (;;) {
            const auto d = passi(a);
            if (storia) storia->push_back(a);
            Avuto n = a;
            int strada = 0;
            auto prova = [&](int t, bool& voce, int quale) { if (t >= 0 && !voce && quale != senza) voce = true, strada = std::max(strada, t); };
            for (const Oggetto& o : m_.oggetti)
                if (o.tipo == "chiave_oro") prova(fino_a(d, o.p), n.oro, 0);
                else if (o.tipo == "chiave_argento") prova(fino_a(d, o.p), n.argento, 1);
            for (const Posto& p : m_.posti)                 // una chiave addosso a qualcuno: basta poterlo raggiungere
                if (!p.rinforzo && porta(p, "chiave_oro")) prova(d[static_cast<std::size_t>(mondi_[0].nodo(p.p))], n.oro, 0);
                else if (!p.rinforzo && porta(p, "chiave_argento")) prova(d[static_cast<std::size_t>(mondi_[0].nodo(p.p))], n.argento, 1);
            prova(comando(d, Uso::leva, Sup::leva), n.leva, 2);
            prova(comando(d, Uso::quadro, Sup::quadro), n.magnete, 3);
            if (const int t = comando(d, Uso::uscita, Sup::uscita); t >= 0) { if (lungo) *lungo += t; return true; }
            if (n.oro == a.oro && n.argento == a.argento && n.leva == a.leva && n.magnete == a.magnete) return false;
            if (lungo) *lungo += strada;
            a = n;
        }
    }

    void misure() {
        std::set<Sup> famiglie;
        for (int y = 0; y < alto_; ++y)
            for (int x = 0; x < largo_; ++x) {
                const Cella& c = m_.at(x, y);
                if (!c.muro) ++r_.celle;
                if (!c.muro && c.pav == Sup::grata) difetto("pavimento traforato", qui(static_cast<float>(x), static_cast<float>(y)));
                else for (Sup s : c.pelle) if (s != Sup::niente) ++quante_[s];
                r_.segreti += !c.muro && c.uso == Uso::segreto;
            }
        for (const auto& [s, n] : quante_) if (n >= 12) famiglie.insert(s);
        r_.famiglie = static_cast<int>(famiglie.size());
        std::set<std::string> tipi, ruoli;
        for (const Oggetto& o : m_.oggetti) tipi.insert(o.tipo);
        for (const Sala& s : m_.sale) if (s.nome != "corridoio") ruoli.insert(s.nome);
        r_.oggetti = static_cast<int>(m_.oggetti.size()), r_.tipi = static_cast<int>(tipi.size()), r_.ruoli = static_cast<int>(ruoli.size()), r_.sale = static_cast<int>(m_.sale.size());
        constexpr int TIPI[] = {16, 25, 27}, RUOLI[] = {4, 6, 7};
        const auto k = static_cast<std::size_t>(std::clamp(g_, 1, 3) - 1);
        if (libera_) return;
        if (r_.tipi < TIPI[k]) difetto("solo ", std::to_string(r_.tipi), " tipi di oggetti");
        if (r_.ruoli < RUOLI[k]) difetto("solo ", std::to_string(r_.ruoli), " mestieri");
        if (r_.famiglie < 3) difetto("solo ", std::to_string(r_.famiglie), " famiglie di muri");
    }

    void cammino() {
        if (m_.at(static_cast<int>(m_.partenza.x), static_cast<int>(m_.partenza.y)).muro) return grave("partenza nel muro", qui(m_.partenza.x, m_.partenza.y));
        if (libera_) {
            bool c_e = false;
            for (int y = 0; y < alto_; ++y) for (int x = 0; x < largo_; ++x) c_e = c_e || m_.at(x, y).uso == Uso::uscita;
            if (!c_e) return grave("manca il montacarichi: senza non si esce");
        }
        if (!esce(-1, &storia_, &r_.percorso)) {
            tutto_ = passi({true, true, true, true}), segreti_ = tutto_;
            return grave("l'uscita non si raggiunge");
        }
        std::array<bool, 4> usata{};
        for (int y = 0; y < alto_; ++y)
            for (int x = 0; x < largo_; ++x) {
                const Cella& c = m_.at(x, y);
                if (c.muro) continue;
                if (c.serra == Serra::oro) usata[0] = true;
                if (c.serra == Serra::argento) usata[1] = true;
                if (c.uso == Uso::saracinesca) usata[2] = true;
                if (c.serra == Serra::magnete) usata[3] = true;
            }
        for (int k = 0; k < 4; ++k) {
            if (!usata[static_cast<std::size_t>(k)]) continue;
            ++r_.serrature;
            if (esce(k, nullptr, nullptr)) difetto("la serratura ", std::to_string(k), " si può saltare");
        }
        if (m_.allagabile() && comando(passi({true, true, true, true}), Uso::pompa, Sup::pompa) < 0) difetto("l'acqua sale e scende, ma il comando delle pompe non si raggiunge");
        if (!mondi_[0].linee.empty() && comando(passi({true, true, true, true}), Uso::segnale, Sup::segnale) < 0) difetto("i treni passano, ma il comando del segnale non si raggiunge");
        if (r_.serrature < 2 && !libera_) difetto("meno di due serrature");
        tutto_ = passi({true, true, true, true}), segreti_ = passi({true, true, true, true}, true);
        if (libera_) return;
        if (r_.segreti == 0) difetto("nessun segreto");
        // lo spazio che si vede ma non si raggiunge è un errore; le casse e gli ingombri no
        for (const Sala& s : m_.sale) {
            bool dentro = false;
            for (int y = s.y; y < s.y + s.h && !dentro; ++y) for (int x = s.x; x < s.x + s.w && !dentro; ++x) dentro = segreti_[static_cast<std::size_t>(m_.indice(x, y) * 2)] >= 0;
            if (!dentro) difetto("sala irraggiungibile: ", s.nome, qui(static_cast<float>(s.x), static_cast<float>(s.y)));
        }
    }

    void sale() {
        if (tutto_.empty()) return;
        const auto n = m_.sale.size();
        std::vector<std::set<int>> vicine(n);
        std::vector<int> porte(n, 0), libere(n, 0), cose(n, 0), luci(n, 0);
        std::vector<std::set<std::string>> che(n);
        for (int y = 1; y < alto_ - 1; ++y)
            for (int x = 1; x < largo_ - 1; ++x) {
                const Cella& c = m_.at(x, y);
                if (c.muro) continue;
                if (const int s = sala(x, y); s >= 0) { ++libere[static_cast<std::size_t>(s)]; continue; }
                int a = sala(x - 1, y), b = sala(x + 1, y);
                if (a < 0 || b < 0) a = sala(x, y - 1), b = sala(x, y + 1);
                if (a < 0 || b < 0 || a == b) { difetto("passaggio che non porta da nessuna parte", qui(static_cast<float>(x), static_cast<float>(y))); continue; }
                if (vicine[static_cast<std::size_t>(a)].insert(b).second && c.uso != Uso::segreto) ++porte[static_cast<std::size_t>(a)], ++porte[static_cast<std::size_t>(b)];
                vicine[static_cast<std::size_t>(b)].insert(a);
            }
        int lati = 0;
        for (const auto& v : vicine) lati += static_cast<int>(v.size());
        r_.anelli = lati / 2 - static_cast<int>(n) + 1;
        if (r_.anelli < g_) difetto("solo ", std::to_string(r_.anelli), " anelli");
        std::vector<int> premi(n, 0);
        for (const Oggetto& o : m_.oggetti) {
            const int s = sala(static_cast<int>(o.p.x), static_cast<int>(o.p.y));
            if (s < 0) continue;
            ++cose[static_cast<std::size_t>(s)], che[static_cast<std::size_t>(s)].insert(o.tipo), premi[static_cast<std::size_t>(s)] += premio(o.tipo);
        }
        for (const Posto& p : m_.posti) if (const int s = sala(static_cast<int>(p.p.x), static_cast<int>(p.p.y)); s >= 0) premi[static_cast<std::size_t>(s)] += porta(p, "chiave_oro") || porta(p, "chiave_argento");
        for (const Luce& l : m_.luci) if (const int s = sala(static_cast<int>(l.p.x), static_cast<int>(l.p.y)); s >= 0 && l.gruppo != Gruppo::emergenza) ++luci[static_cast<std::size_t>(s)];
        for (int y = 0; y < alto_; ++y)
            for (int x = 0; x < largo_; ++x)
                if (const Uso u = m_.at(x, y).uso; u == Uso::leva || u == Uso::quadro || u == Uso::uscita || u == Uso::pompa || u == Uso::segnale)
                    for (int k = 0; k < 4; ++k)
                        if (const int s = sala(x + DX[k], y + DY[k]); s >= 0 && !m_.at(x + DX[k], y + DY[k]).muro) ++premi[static_cast<std::size_t>(s)];
        for (std::size_t i = 0; i < n; ++i) {
            const Sala& s = m_.sale[i];
            const std::string dove = s.nome + qui(static_cast<float>(s.x), static_cast<float>(s.y));
            const float d = static_cast<float>(libere[i]) / static_cast<float>(std::max(1, cose[i]));
            r_.densita = std::max(r_.densita, d);
            if (d > 6.0f) difetto("sala spoglia: ", dove);
            if (!luci[i]) difetto("sala al buio: ", dove);
            if (const auto t = tipici().find(s.nome); t != tipici().end()) {
                int noti = 0;
                for (const std::string& q : che[i]) noti += t->second.contains(q) ? 1 : 0;
                if (noti < 2) difetto("mestiere irriconoscibile: ", dove);
                for (int v : vicine[i]) if (m_.sale[static_cast<std::size_t>(v)].nome == s.nome && static_cast<std::size_t>(v) > i) difetto("due sale uguali vicine: ", dove);
            } else if (s.nome != "corridoio") {
                difetto("mestiere sconosciuto: ", dove);
            }
            const bool prima = sala(static_cast<int>(m_.partenza.x), static_cast<int>(m_.partenza.y)) == static_cast<int>(i);
            if (porte[i] <= 1 && !premi[i] && !prima) difetto("vicolo cieco senza ricompensa: ", dove);
        }
        // da ogni cella calpestabile, quanto manca alla prima cosa che spezza il cammino: un oggetto, un passaggio, un comando, un nemico
        std::vector<int> d(static_cast<std::size_t>(largo_ * alto_), -1), coda;
        auto segna = [&](int x, int y) { if (int& v = d[static_cast<std::size_t>(m_.indice(x, y))]; v < 0) v = 0, coda.push_back(m_.indice(x, y)); };
        for (const Oggetto& o : m_.oggetti) if (!appeso(o.tipo)) segna(static_cast<int>(o.p.x), static_cast<int>(o.p.y));
        for (const Posto& p : m_.posti) segna(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
        for (int y = 1; y < alto_ - 1; ++y) for (int x = 1; x < largo_ - 1; ++x) if (!m_.at(x, y).muro && (sala(x, y) < 0 || m_.at(x, y).pav == Sup::cassa)) segna(x, y);
        for (std::size_t k = 0; k < coda.size(); ++k)
            for (int f = 0; f < 4; ++f) {
                const int x = coda[k] % largo_ + DX[f], y = coda[k] / largo_ + DY[f];
                if (!m_.dentro(x, y) || m_.at(x, y).muro || d[static_cast<std::size_t>(m_.indice(x, y))] >= 0) continue;
                d[static_cast<std::size_t>(m_.indice(x, y))] = d[static_cast<std::size_t>(coda[k])] + 1, coda.push_back(m_.indice(x, y));
            }
        r_.vuoto = 2 * std::max(0, *std::max_element(d.begin(), d.end()));
        if (r_.vuoto > 8) difetto("tratto vuoto di ", std::to_string(r_.vuoto), " celle");
    }

    void oggetti() {
        if (tutto_.empty()) return;
        for (std::size_t i = 0; i < m_.oggetti.size(); ++i) {
            const Oggetto& o = m_.oggetti[i];
            const int x = static_cast<int>(o.p.x), y = static_cast<int>(o.p.y);
            if (!m_.dentro(x, y) || m_.at(x, y).muro) { difetto("oggetto nel muro: ", o.tipo, qui(o.p.x, o.p.y)); continue; }
            if (m_.at(x, y).tondo) difetto("oggetto in una colonna: ", o.tipo, qui(o.p.x, o.p.y));
            if (o.tipo == "croce" || o.tipo == "calice" || o.tipo == "scrigno" || o.tipo == "corona") ++r_.tesori;
            if (o.tipo == "caricatore" || o.tipo == "munizioni") r_.munizioni += SERBATOIO;
            if (o.tipo.starts_with("cassa")) {
                ++r_.casse;
                if (fino_a(tutto_, o.p) >= 0) ++r_.scelte;
                int spazio = 0;                             // davanti bisogna poterci stare in piedi
                for (int k = 0; k < 4; ++k) spazio += m_.dentro(x + DX[k], y + DY[k]) && tutto_[static_cast<std::size_t>(m_.indice(x + DX[k], y + DY[k]) * 2)] >= 0;
                if (!spazio && fino_a(segreti_, o.p) < 0) difetto("cassa irraggiungibile", qui(o.p.x, o.p.y));
            }
            if ((premio(o.tipo) || o.tipo == "pasto") && fino_a(segreti_, o.p) < 0) difetto("non si può prendere: ", o.tipo, qui(o.p.x, o.p.y));
            const float q = o.tipo == "barile" ? 0.24f : ingombro(o.tipo);
            if (q <= 0) continue;
            for (int k = 0; k < 4; ++k) {                   // non deve entrare nei muri
                const float sx = o.p.x + static_cast<float>(DX[k]) * (q - 0.02f), sy = o.p.y + static_cast<float>(DY[k]) * (q - 0.02f);
                if (m_.at(static_cast<int>(sx), static_cast<int>(sy)).muro) { difetto("oggetto che entra nel muro: ", o.tipo, qui(o.p.x, o.p.y)); break; }
            }
            for (std::size_t j = 0; j < i; ++j) {
                const Oggetto& v = m_.oggetti[j];
                const float s = v.tipo == "barile" ? 0.24f : ingombro(v.tipo);
                if (o.tipo == "cassetta" && v.tipo == o.tipo && std::abs(v.p.z - o.p.z) > 0.34f) continue;       // una pila
                if (s > 0 && std::abs(v.p.z - o.p.z) < 0.4f && conti::ipotenusa(v.p.x - o.p.x, v.p.y - o.p.y) < (q + s) * 0.8f) difetto("oggetti sovrapposti: ", o.tipo, " e ", v.tipo, qui(o.p.x, o.p.y));
            }
        }
    }

    // Ciò che serve all'incarico si deve poter raggiungere; che sia facile no
    void incarico() {
        r_.incarico = incarico_di(m_);
        if (tutto_.empty() || r_.incarico == Incarico::nessuno) return;
        std::set<Incarico> quali;
        int cariche = 0;
        for (const Oggetto& o : m_.oggetti) {
            const Incarico i = incarico_di(o.tipo);
            if (i != Incarico::nessuno) quali.insert(i);
            if (o.tipo == "carica" && fino_a(tutto_, o.p) >= 0) ++cariche;
            if (i != r_.incarico) continue;
            int spazio = 0;                                 // si lavora in piedi, da una delle celle accanto
            for (int k = 0; k < 4; ++k) spazio += m_.dentro(static_cast<int>(o.p.x) + DX[k], static_cast<int>(o.p.y) + DY[k]) && tutto_[static_cast<std::size_t>(m_.indice(static_cast<int>(o.p.x) + DX[k], static_cast<int>(o.p.y) + DY[k]) * 2)] >= 0;
            if (!spazio) difetto("incarico irraggiungibile: ", o.tipo, qui(o.p.x, o.p.y));
        }
        for (const Posto& p : m_.posti) if (!p.rinforzo && porta(p, "dispaccio")) quali.insert(Incarico::dispaccio);
        if (quali.size() > 1) difetto("più di un incarico: vale solo il primo, ", nome(r_.incarico));
        if (r_.incarico == Incarico::deposito && !cariche) difetto("un deposito senza una carica: resta solo una granata");
    }

    void nemici() {
        if (tutto_.empty()) return;
        std::vector<std::pair<const Posto*, int>> veri;
        const Punto occhi{m_.partenza.x, m_.partenza.y, m_.partenza.z + 0.7f};
        for (const Posto& p : m_.posti) {
            const int n = mondi_[0].nodo(p.p), t = tutto_[static_cast<std::size_t>(n)];
            if (t < 0) { difetto("nemico irraggiungibile: ", nome(p.tipo), qui(p.p.x, p.p.y)); continue; }
            if (p.rinforzo) continue;
            ++r_.nemici;
            if (capo(p.tipo)) {                             // chi comanda sta nella sala da cui si esce, e ci sta comodo
                ++r_.capi;
                const int s = sala(static_cast<int>(p.p.x), static_cast<int>(p.p.y));
                if (libera_) {}
                else if (s < 0 || m_.sale[static_cast<std::size_t>(s)].nome != "arena") difetto("comandante fuori dall'arena", qui(p.p.x, p.p.y));
                else if (const Sala& q = m_.sale[static_cast<std::size_t>(s)]; !uscita_in(q)) difetto("arena senza uscita", qui(p.p.x, p.p.y));
            }
            if (t < 8) difetto("nemico troppo vicino alla partenza", qui(p.p.x, p.p.y));
            if (m_.vede(occhi, {p.p.x, p.p.y, p.p.z + 0.6f})) difetto("nemico in vista della partenza", qui(p.p.x, p.p.y));
            if (!m_.dentro(static_cast<int>(p.p.x), static_cast<int>(p.p.y))) continue;
            if (!p.ronda.empty()) {
                const auto d = mondi_[1].distanze(n, Passo::guardie);
                for (const Punto& q : p.ronda) if (d[static_cast<std::size_t>(mondi_[1].nodo(q))] < 0) difetto("ronda interrotta", qui(q.x, q.y));
            }
        }
        if (libera_) {
            if (r_.nemici == 0) difetto("nessun nemico");
            if (r_.capi > 1) difetto("più di un comandante: ne basta uno vivo per bloccare l'uscita");
        }
        const float densita = libera_ ? 40.0f : static_cast<float>(r_.celle) / static_cast<float>(std::max(1, r_.nemici));
        if (densita > 62.0f) difetto("pochi nemici: ", std::to_string(r_.nemici));
        if (densita < 20.0f) difetto("troppi nemici: ", std::to_string(r_.nemici));
        const bool arena = std::any_of(m_.sale.begin(), m_.sale.end(), [](const Sala& s) { return s.nome == "arena"; });
        if (!libera_ && r_.capi != (arena ? 1 : 0)) difetto("comandanti: ", std::to_string(r_.capi));
        if (!libera_ && r_.scelte < 2) difetto("meno di due casse in vista");
        // Mai a secco: contano solo i colpi corti, quelli che la pistola spara sempre. Fino a ogni serratura, otto a testa,
        // partendo dalla scorta minima con cui si entra in ogni livello; armi, casse e segreti non si contano
        for (const Avuto& a : storia_) {
            const auto d = passi(a);
            int colpi = SCORTA_MINIMA + 8, contro = 0;
            for (const Oggetto& o : m_.oggetti) if ((o.tipo == "caricatore" || o.tipo == "munizioni") && fino_a(d, o.p) >= 0) colpi += SERBATOIO;
            for (const Posto& p : m_.posti)
                if (!p.rinforzo && d[static_cast<std::size_t>(mondi_[0].nodo(p.p))] >= 0) contro += capo(p.tipo) ? 9 : 1, colpi += 3 * static_cast<int>(std::count(p.addosso.begin(), p.addosso.end(), "serbatoio"));       // la metà: qualcuno si può aggirare
            if (colpi < contro * 8) difetto("pochi colpi: ", std::to_string(colpi), " per ", std::to_string(contro), " nemici");
        }
    }

    const Mappa& m_;
    bool libera_;
    int g_, largo_, alto_, partenza_ = 0;
    std::vector<Mondo> mondi_;                              // come si trova, con le saracinesche alzate, con anche i segreti aperti
    std::vector<Avuto> storia_;
    std::vector<std::int16_t> tutto_, segreti_;
    std::map<Sup, int> quante_;
    Rapporto r_;
};
}  // namespace

Rapporto collauda(const Mappa& m, int grandezza) { return Esame(m, grandezza).esegui(); }
Rapporto esamina(const Mappa& m) { return Esame(m, 1, true).esegui(); }

}  // namespace officina
