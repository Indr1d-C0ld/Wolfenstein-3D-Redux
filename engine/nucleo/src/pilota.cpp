#include "nucleo/angoli.hpp"
#include "nucleo/pilota.hpp"

#include <algorithm>
#include <cmath>

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
// Quanti colpi bastano per fidarsi di un'arma, e quanto piace a chi gioca così: la balestra a chi si nasconde, il fuoco a chi va addosso
int abbastanza(const Arma& a) { const Calibro c = scheda(a).calibro; return speciale(c) ? MINIMI[static_cast<std::size_t>(c)] / 2 : 20; }
bool carica(const Giocatore& g, const Arma& a) { return a.c_e() && a.colpi + g.riserva(scheda(a).calibro) >= abbastanza(a); }
int gradita(const Arma& a, Stile s) {
    const int v = pregio(a);
    switch (a.modello) {
        case Modello::balestra: return v + (s == Stile::ombra ? 60 : s == Stile::assalto ? -70 : -25);
        case Modello::segnalatore: return v - 45;           // serve a far luce e confusione, non a vincere uno scontro
        case Modello::lanciafiamme: return v + (s == Stile::assalto ? 8 : s == Stile::ombra ? -60 : -6);
        case Modello::doppietta: return v + (s == Stile::ombra ? -40 : 0);
        default: return v;
    }
}
}  // namespace

void Pilota::verso(const Mondo& m, const Punto& q, Comandi& c, bool corri) {
    const float a = std::atan2(q.y - m.g.p.y, q.x - m.g.p.x), d = giro(a - m.g.ang);
    c.avanti = std::cos(d), c.lato = std::sin(d), c.corri = corri;
}

Pilota::Meta Pilota::scegli(const Mondo& m) const {
    const Giocatore& g = m.g;
    const Mappa& mappa = m.mappa();
    const auto d = m.distanze(m.nodo(g.p), Passo::giocatore);
    constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1}, LONTANO = 30000;
    // un oggetto su un tavolo o su una cassa si prende dalla cella accanto: quanti passi e dove fermarsi
    auto fino_a = [&](const Punto& p) {
        const int n = m.nodo(p), x = static_cast<int>(p.x), y = static_cast<int>(p.y);
        std::pair<int, int> r{d[static_cast<std::size_t>(n)] >= 0 ? d[static_cast<std::size_t>(n)] : LONTANO, n};
        for (int k = 0; k < 4 && r.first == LONTANO; ++k)
            if (mappa.dentro(x + DX[k], y + DY[k]))
                if (const int q = mappa.indice(x + DX[k], y + DY[k]) * 2, v = d[static_cast<std::size_t>(q)]; v >= 0 && std::abs(p.z - m.centro(q).z) <= 0.6f && v + 1 < r.first) r = {v + 1, q};
        return r;
    };
    int vicino = LONTANO;
    Meta r;
    auto cerca = [&](Cosa::Tipo t, int entro, auto&& vale) {
        for (const Cosa& k : m.cose)
            if (const int i = static_cast<int>(&k - m.cose.data()); k.presente && k.tipo == t && !scartate_.contains(i) && vale(k))
                if (const auto [v, n] = fino_a(k.p); v < std::min(vicino, i == meta_.quale ? std::min(LONTANO, entro * 4) : entro)) vicino = v, r = {n, k.p, 0, false}, r.quale = i;
    };
    auto sempre = [](const Cosa&) { return true; };
    // prima cio' che tiene in vita, poi quello che capita sulla strada
    if (g.salute < 45) cerca(Cosa::medicina, 60, sempre), cerca(Cosa::vita, 60, sempre);
    const Calibro mio = scheda(g.arma()).calibro;
    const int colpi = g.riserva() + g.arma().colpi;
    auto buone = [mio, &g](const Cosa& k) { return (k.calibro == mio || (speciale(mio) && !speciale(k.calibro))) && (g.riserva(mio) < g.massima(mio) || g.riserva(k.calibro) < g.massima(k.calibro)); };      // a scorta piena restano a terra
    if (colpi < (speciale(mio) ? abbastanza(g.arma()) : 30) && r.nodo < 0) cerca(Cosa::munizioni, 60, buone);
    if (r.nodo < 0) cerca(Cosa::munizioni, 4, [&g](const Cosa& k) { return k.nome == "dardo" && g.usa(Calibro::dardi) && g.riserva(Calibro::dardi) < g.massima(Calibro::dardi); });
    if (r.nodo < 0 && g.salute < 85) cerca(Cosa::medicina, 9, sempre);
    if (r.nodo < 0 && (colpi < 100 || g.riserva(Calibro::corto) < 60)) cerca(Cosa::munizioni, 9, buone);
    if (r.nodo < 0) cerca(Cosa::tesoro, 5, sempre), cerca(Cosa::reperto, 9, sempre), cerca(Cosa::siero, 5, sempre), cerca(Cosa::chiave, 9, [&g](const Cosa& k) { return (g.chiavi & k.quanto) == 0; });
    // casse e armi migliori: ci si ferma davanti, si guarda e si preme E
    if (r.nodo < 0 && colpi >= (speciale(mio) ? 1 : 30)) {
        auto merita = [&](const Cosa& k) {
            if (k.tipo == Cosa::veste) return pregio(k.capo) > pregio(g.vesti[k.capo.posto()]);
            if (stile_ == Stile::ombra && k.tipo == Cosa::arma) return k.pezzo.corta() && k.pezzo.ha(Modulo::silenziatore) && pregio(k.pezzo) > pregio(g.armi[0]);
            if (k.tipo == Cosa::cassa) return !k.aperta;
            const Scheda q = scheda(k.pezzo);
            return gradita(k.pezzo, stile_) > gradita(g.armi[static_cast<std::size_t>(g.posto(k.pezzo))], stile_) && (q.calibro == Calibro::corto || g.riserva(q.calibro) + k.pezzo.colpi + k.quanto >= abbastanza(k.pezzo));
        };
        // quella scelta prima resta la meta anche se la strada si allunga un poco: altrimenti si va avanti e indietro
        for (std::size_t i = 0; i < m.cose.size(); ++i) {
            const Cosa& k = m.cose[i];
            const bool mia = static_cast<int>(i) == meta_.cosa;
            if (!k.presente || (k.tipo != Cosa::cassa && k.tipo != Cosa::arma && k.tipo != Cosa::veste) || scartate_.contains(static_cast<int>(i)) || !merita(k)) continue;
            if (const auto [v, n] = fino_a(k.p); v < (mia ? 60 : k.tipo == Cosa::cassa ? 14 : 6) && (mia || v < vicino)) {
                vicino = mia ? -1 : v, r = {n, k.p, 0, false, static_cast<int>(i)};
                if (mia) break;
            }
        }
        if (r.nodo >= 0) {
            const Punto o = r.oggetto;
            float meglio = 9.0f;                            // la cella libera da cui la si raggiunge con la mano
            for (int n = 0; n < static_cast<int>(d.size()); ++n)
                if (d[static_cast<std::size_t>(n)] >= 0)
                    if (const Punto q = m.centro(n); std::abs(q.z - o.z) <= 0.6f && std::hypot(q.x - o.x, q.y - o.y) < meglio) meglio = std::hypot(q.x - o.x, q.y - o.y), r.nodo = n;
            const Punto q = m.centro(r.nodo);
            r.comando = true, r.guarda = meglio < 0.2f ? g.ang : std::atan2(o.y - q.y, o.x - q.x);
        }
    }
    if (r.nodo >= 0) return r;
    // l'incarico, appena la strada è aperta: prima ciò che serve, poi le mani sulla cosa
    if (const Impegno& q = m.impegno; svolge_ && q.in_corso() && q.innesco < 0) {
        cerca(Cosa::foglio, LONTANO, [](const Cosa& k) { return k.nome == "dispaccio"; });
        if (q.quale == Incarico::deposito && !q.carica) cerca(Cosa::ordigno, LONTANO, sempre);
        else if (const int chi = m.ufficiale_col_dispaccio(); r.nodo < 0 && chi >= 0 && q.quale == Incarico::dispaccio) {
            const Guardia& a = m.guardie[static_cast<std::size_t>(chi)];
            if (const int n = m.nodo(a.p); d[static_cast<std::size_t>(n)] >= 0) r = {n, a.p, 0, false};
        } else if (r.nodo < 0) {
            for (std::size_t i = 0; i < m.cose.size(); ++i) {
                const Cosa& k = m.cose[i];
                if (k.tipo != Cosa::lavoro || !k.presente || k.aperta || incarico_di(k.nome) != q.quale || scartate_.contains(static_cast<int>(i))) continue;
                if (const auto [v, n] = fino_a(k.p); v < vicino) {
                    vicino = v, r = {n, k.p, 0, true, static_cast<int>(i)}, r.tieni = true;
                    float meglio = 9.0f;
                    for (int c = 0; c < static_cast<int>(d.size()); ++c)
                        if (d[static_cast<std::size_t>(c)] >= 0)
                            if (const Punto p = m.centro(c); std::abs(p.z - k.p.z) <= 0.6f && std::hypot(p.x - k.p.x, p.y - k.p.y) < meglio) meglio = std::hypot(p.x - k.p.x, p.y - k.p.y), r.nodo = c;
                    const Punto p = m.centro(r.nodo);
                    r.guarda = std::atan2(k.p.y - p.y, k.p.x - p.x);
                }
            }
        }
        if (r.nodo >= 0) return r;
    }
    // i comandi si guardano dal lato e dal piano da cui si usano
    bool magnete = false, cancello = false;
    for (int y = 0; y < mappa.altezza(); ++y)
        for (int x = 0; x < mappa.larghezza(); ++x) magnete |= mappa.at(x, y).serra == Serra::magnete, cancello |= mappa.at(x, y).uso == Uso::saracinesca;
    auto comando = [&](Uso u, Sup s) {
        for (int y = 0; y < mappa.altezza(); ++y)
            for (int x = 0; x < mappa.larghezza(); ++x) {
                if (mappa.at(x, y).uso != u) continue;
                for (int k = 0; k < 4; ++k)
                    for (int liv = 0; liv < 2 && mappa.dentro(x + DX[k], y + DY[k]); ++liv) {
                        const int n = mappa.indice(x + DX[k], y + DY[k]) * 2 + liv, v = d[static_cast<std::size_t>(n)];
                        if (v < 0 || v >= vicino || mappa.at(x, y).fascia(m.centro(n).z + 0.7f, k == 0 ? 1 : k == 1 ? 3 : k == 2 ? 0 : 2) != s) continue;
                        vicino = v, r = {n, m.centro(n), std::atan2(static_cast<float>(-DY[k]), static_cast<float>(-DX[k])), true};
                    }
            }
    };
    comando(Uso::uscita, Sup::uscita);
    if (const int chi = m.comandante(); r.nodo >= 0 && chi >= 0) {               // finché chi comanda è vivo il montacarichi non parte: si va da lui
        const Guardia& a = m.guardie[static_cast<std::size_t>(chi)];
        const int n = m.nodo(a.p);
        if (d[static_cast<std::size_t>(n)] >= 0) r = {n, a.p, 0, false};
    }
    if (r.nodo >= 0) return r;
    cerca(Cosa::chiave, LONTANO, [&g](const Cosa& k) { return (g.chiavi & k.quanto) == 0; });
    for (const Guardia& a : m.guardie)                      // chi porta una chiave che manca: lo si va a cercare
        if (a.viva() && (a.chiave() & ~g.chiavi))
            if (const int n = m.nodo(a.p), v = d[static_cast<std::size_t>(n)]; v >= 0 && v < vicino) vicino = v, r = {n, a.p, 0, false};
    if (cancello && !m.leva) comando(Uso::leva, Sup::leva);
    if (magnete && !m.sganciata) comando(Uso::quadro, Sup::quadro);
    return r;
}

std::vector<int> Pilota::strada(const Mondo& m, int da, int a) const {
    if (stile_ != Stile::ombra) return m.cammino(da, a, Passo::giocatore);
    const Mappa& mappa = m.mappa();
    std::vector<std::uint8_t> costo(static_cast<std::size_t>(mappa.larghezza() * mappa.altezza()) * 2, 0);
    for (const Guardia& q : m.guardie) {
        if (!q.viva() || q.allertata) continue;
        for (int y = std::max(0, static_cast<int>(q.p.y) - 9); y <= std::min(mappa.altezza() - 1, static_cast<int>(q.p.y) + 9); ++y)
            for (int x = std::max(0, static_cast<int>(q.p.x) - 9); x <= std::min(mappa.larghezza() - 1, static_cast<int>(q.p.x) + 9); ++x) {
                const float dx = static_cast<float>(x) + 0.5f - q.p.x, dy = static_cast<float>(y) + 0.5f - q.p.y, d = std::hypot(dx, dy);
                if (mappa.at(x, y).muro || d > 9.0f || (std::abs(giro(std::atan2(dy, dx) - q.ang)) > 1.25f && d > 1.2f)) continue;
                const auto n = static_cast<std::size_t>(mappa.indice(x, y) * 2);
                if (mappa.vede({q.p.x, q.p.y, q.p.z + 0.78f}, {q.p.x + dx, q.p.y + dy, m.centro(static_cast<int>(n)).z + 0.5f})) costo[n] = costo[n + 1] = static_cast<std::uint8_t>(std::max<int>(costo[n], d < 5.0f ? 12 : 7));
            }
    }
    return m.cammino(da, a, Passo::giocatore, &costo);
}

Comandi Pilota::decidi(const Mondo& m) {
    Comandi c;
    const Giocatore& g = m.g;
    const Mappa& mappa = m.mappa();
    // bersaglio: la guardia sveglia più vicina in vista, altrimenti una ignara a tiro
    const Guardia* b = nullptr;
    float vicino = 14.0f;
    for (const Guardia& a : m.guardie) {
        if (!a.viva() || (!a.allertata && (lasciata_ == TUTTI || &a - m.guardie.data() == lasciata_) && m.tempo < lasciata_fino_)) continue;
        const float d = std::hypot(a.p.x - g.p.x, a.p.y - g.p.y) + (a.allertata ? 0.0f : 4.0f);
        if (d < vicino && mappa.vede(g.occhio(), {a.p.x, a.p.y, a.p.z + 0.6f})) vicino = d, b = &a;
    }
    const int io = m.nodo(g.p);
    const bool ombra = stile_ == Stile::ombra;
    bool ignari = false;                                    // qualcuno che non sa ancora nulla è vicino: si va piano
    for (const Guardia& a : m.guardie) ignari |= a.viva() && !a.allertata && std::hypot(a.p.x - g.p.x, a.p.y - g.p.y) < 13.0f;
    if (--ripensa_ <= 0 || (!meta_.comando && io == meta_.nodo)) {
        Meta nuova = scegli(m);
        if (nuova.nodo < 0 && !scartate_.empty() && chiuso_ == 0) scartate_.clear(), nuova = scegli(m);              // non resta altro: si torna su ciò che si era lasciato
        const bool stesso = nuova.nodo == meta_.nodo;       // due cose nella stessa cella contano come una
        if (!stesso) strada_.clear();
        meta_ = nuova, ripensa_ = 14;
        if (nuova.nodo >= 0) buono_ = io;
        const int voglio = meta_.cosa >= 0 ? meta_.cosa : meta_.quale;
        pazienza_ = voglio >= 0 && (voglio == voluta_ || stesso) ? pazienza_ + 1 : 0, voluta_ = voglio;
        if (pazienza_ > (meta_.tieni ? 500 : meta_.cosa >= 0 ? 60 : 150)) scartate_.insert(voglio), pazienza_ = 0;      // dodici secondi bastano, trenta se è lontano
        if (voglio >= 0 && !meta_.tieni && ++insistito_[voglio] > 400) scartate_.insert(voglio), insistito_[voglio] = 0;
    }
    const int meta = meta_.nodo;
    visto_ = b ? visto_ + 1 : 0;
    if (visto_ % 14 == 1) {                                  // la mano non sta mai ferma sul bersaglio
        const float r = mano_ * std::sqrt(-2.0f * std::log(1.0f - caso_.uno() * 0.999f)), k = caso_.fra(0, 2 * PI);
        ex_ = r * std::cos(k), ey_ = r * std::sin(k) * 0.7f;
    }
    if (b && visto_ > riflessi_) {
        // su chi non sospetta si prende tempo e si cerca la testa
        const bool calma = ombra && !b->allertata;
        const float ferma = calma ? std::max(0.12f, 1.0f - static_cast<float>(visto_ - riflessi_) / 45.0f) : 1.0f, punto = b->tipo == Tipo::cane ? 0.28f : calma ? 0.81f : 0.58f;
        const float a = std::atan2(b->p.y - g.p.y, b->p.x - g.p.x), d = std::max(0.3f, std::hypot(b->p.x - g.p.x, b->p.y - g.p.y)), alzo = (b->p.z + punto - g.occhio().z) / d;
        const Scheda mia = scheda(g.arma());
        // un dardo cala lungo la strada: si mira un po' più in alto
        const float cala = mia.modo == Scheda::dardo ? 1.2f * d / 900.0f : mia.modo == Scheda::razzo ? 1.0f * d / 256.0f : 0.0f;
        const float e = giro(a + ex_ * ferma - g.ang), h = alzo + cala + ey_ * ferma - g.alzo;
        c.gira = std::clamp(e * 0.22f, -0.075f, 0.075f), c.alza = std::clamp(h * 0.22f, -0.04f, 0.04f);
        c.spara = std::abs(e) < 0.06f && std::abs(h) < 0.06f && g.rinculo < 0.6f;
        const float giusto = std::clamp(0.10f / d, 0.012f, 0.05f);          // quanto è larga una testa vista da qui
        if (calma) c.spara = c.spara && visto_ > riflessi_ + 10 && std::abs(e) < giusto && std::abs(h) < giusto && d < 11.0f;
        if (mia.gittata < 10.0f && d > mia.gittata * 0.95f) c.spara = false;       // da qui non arriva
        // la rotante si tiene premuta: le canne devono girare già prima di avere la mira, e la raffica tiene giù le teste
        if (scheda(g.arma()).avvio > 0) c.spara = std::abs(e) < (g.giri < scheda(g.arma()).avvio ? 0.9f : 0.16f) && std::abs(h) < 0.25f;
        if (!scheda(g.arma()).automatica && g.attesa <= 1 && ++grilletto_ % 2) c.spara = false;     // un colpo di dito per volta
        if (--schiva_ <= 0) schiva_ = 25 + caso_.fino(45), lato_ = caso_.fino(2) ? 1.0f : -1.0f;
        c.lato = lato_ * 0.9f, c.avanti = d > 7 ? 0.4f : d < 3 ? -0.6f : 0.0f;
        if (mia.gittata < 10.0f) {                           // con un'arma corta ci si avvicina, o la si cambia
            c.avanti = d > mia.gittata * 0.7f ? 1.0f : d < 1.6f ? -0.6f : 0.0f, c.lato = lato_ * (d > mia.gittata * 0.7f ? 0.5f : 0.9f);
            if (d > mia.gittata * 1.3f && g.cambio == 0 && !calma)
                for (int k : {1, 2, 0}) if (const Arma& q = g.armi[static_cast<std::size_t>(k)]; k != g.mano && carica(g, q) && scheda(q).gittata > 20.0f) { c.impugna = k; break; }
        }
        if (capo(b->tipo)) {                                // con chi comanda si gira largo, sempre dalla stessa parte finché si può
            schiva_ = std::max(schiva_, 2);
            if (fermo_ > 6) lato_ = -lato_, fermo_ = 0;
            c.lato = lato_, c.corri = true, c.avanti = d > 8 ? 0.5f : d < 4.5f ? -0.7f : 0.0f;
            if (b->tipo == Tipo::fonditore && b->fase == Fase::lancia && d < 4.0f) c.avanti = -1.0f, c.salta = b->tempo > 28 && b->tempo < 42 && caso_.fino(100) < 40;
        }
        if (b->tipo == Tipo::palombaro && b->fase == Fase::lancia && m.immerso(g.p) > 0.0f && b->tempo < 54) c.salta = b->tempo > 44, c.avanti = -1.0f;       // la scarica corre sull'acqua: via di lì, o in aria
        strada_.clear();
        if (calma) {                                        // fermi e bassi se è di fronte; se dà le spalle ci si avvicina con il coltello
            const float tiro = std::min(9.0f, mia.gittata * 0.8f);          // con un'arma corta prima ci si avvicina
            c.lato = 0, c.avanti = d > tiro ? 0.5f : 0.0f, c.corri = false, c.abbassati = d < 9.0f;
            const int chi = static_cast<int>(b - m.guardie.data());
            if (visto_ == riflessi_ + 1) calma_ = 0, incerto_ = false;
            else incerto_ |= chi != agguato_;                // uno si vede in piedi e l'altro da abbassati: la pazienza è una sola, o si resta lì a scegliere
            if (chi != agguato_) agguato_ = chi, tenta_ = 0;
            if (++calma_ > 14 * TIC) lasciata_ = incerto_ ? TUTTI : chi, lasciata_fino_ = m.tempo + 20 * TIC, calma_ = 0;         // il tiro buono non viene: si passa oltre
            const bool dietro = std::abs(giro(std::atan2(g.p.y - b->p.y, g.p.x - b->p.x) - b->ang)) > 1.8f;
            if (dietro && b->tipo != Tipo::cane && ++tenta_ < 12 * TIC && std::abs(b->p.z - g.p.z) < 0.4f) c.avanti = 1.0f, c.spara = false;
        }
        if (d < 1.2f && (b->allertata ? g.arma().colpi == 0 || g.ricarica > 0 : m.preda() >= 0) && g.lama == 0 && std::abs(giro(a - g.ang)) < 0.5f) c.coltello = m.tempo % 2 == 0;
        // una granata dove stanno in due, o contro chi ha più ferro
        if (b->allertata && g.granate > 0 && d > 4.2f && d < 8.5f && std::abs(e) < 0.12f && g.lancio == 0) {
            int insieme = 0;
            for (const Guardia& q : m.guardie) insieme += q.viva() && std::hypot(q.p.x - b->p.x, q.p.y - b->p.y) < 2.4f;
            if (insieme >= 2 && caso_.fino(100) < (stile_ == Stile::assalto ? 12 : 4)) c.granata = true;
        }
    } else if (ombra && b && !b->allertata) {                // appena scorge qualcuno si abbassa e si ferma
        c.abbassati = true;
        c.gira = std::clamp(giro(std::atan2(b->p.y - g.p.y, b->p.x - g.p.x) - g.ang) * 0.22f, -0.075f, 0.075f);
    } else if (meta >= 0) {
        c.ricarica = g.arma().colpi * 5 < scheda(g.arma()).caricatore * 2 && g.riserva() > 0;
        if (io == meta && meta_.comando) {                   // davanti al comando
            const Punto q = m.centro(meta);
            const float guarda = meta_.guarda;
            c.gira = std::clamp(giro(guarda - g.ang), -0.09f, 0.09f), c.alza = std::clamp(-g.alzo, -0.04f, 0.04f);
            if (std::hypot(q.x - g.p.x, q.y - g.p.y) > 0.15f) verso(m, q, c, false);
            c.usa = std::abs(giro(guarda - g.ang)) < 0.1f && ++attesa_ % 12 == 0;
            if (meta_.tieni) c.usa = std::abs(giro(guarda - g.ang)) < 0.35f, fermo_ = 0;
        } else if (io == meta) {                             // nella cella dell'oggetto: ci si va sopra
            verso(m, meta_.oggetto, c, false);
            // se c'è un arredo di mezzo gli si gira intorno, prima da una parte e poi dall'altra
            if (++intorno_ > 35) { const float s = intorno_ / 90 % 2 ? 1.0f : -1.0f, a = c.avanti, l = c.lato; c.avanti = a * 0.35f - l * s, c.lato = l * 0.35f + a * s; }
        } else {
            if (strada_.empty()) strada_ = strada(m, io, meta);
            if (fermo_ == 40) {                              // incastrato contro una colonna o un arredo: prima il centro libero piu' vicino
                const auto d = m.distanze(io, Passo::giocatore, 2);
                float meglio = 9.0f;
                int via = -1;
                for (int n = 0; n < static_cast<int>(d.size()); ++n)
                    if (d[static_cast<std::size_t>(n)] == 1)
                        if (const float q = std::hypot(m.centro(n).x - g.p.x, m.centro(n).y - g.p.y); q < meglio) meglio = q, via = n;
                if (via >= 0) strada_.assign(1, via);
            }
            while (!strada_.empty() && std::hypot(m.centro(strada_.back()).x - g.p.x, m.centro(strada_.back()).y - g.p.y) < 0.35f) strada_.pop_back();
            if (!strada_.empty()) {
                const int k = strada_.back() / 2;
                const Punto q = m.centro(strada_.back());
                const float a = giro(std::atan2(q.y - g.p.y, q.x - g.p.x) - g.ang);
                c.gira = std::clamp(a, -0.09f, 0.09f), c.alza = std::clamp(-g.alzo, -0.03f, 0.03f);
                const bool porta = mappa.at(k % mappa.larghezza(), k / mappa.larghezza()).chiusa();
                if (!porta || std::hypot(q.x - g.p.x, q.y - g.p.y) > 0.95f) verso(m, q, c, !(ombra && ignari && m.allarme == 0));
                else c.usa = std::abs(a) < 0.12f && ++attesa_ % 12 == 0;
                if (porta) fermo_ = 0;
            }
        }
    }
    // un arredo finito di traverso in uno scontro chiude il passaggio: se da un po' non c'è dove andare, lo si spacca
    chiuso_ = !b && meta < 0 ? chiuso_ + 1 : 0;
    if (chiuso_ > 8 * TIC && (chiuso_ - 1) % (12 * TIC) >= 8 * TIC) {
        const auto resta = [&](int i) { return i >= 0 && m.cose[static_cast<std::size_t>(i)].presente && m.cose[static_cast<std::size_t>(i)].raggio > 0; };
        if (!resta(sbarra_) || chiuso_ % (12 * TIC) == 8 * TIC + 1) {
            float meglio = 5.0f;
            sbarra_ = -1;
            for (std::size_t i = 0; i < m.cose.size(); ++i)
                if (const Cosa& k = m.cose[i]; k.tipo == Cosa::arredo && k.fatta && resta(static_cast<int>(i)) && !scartate_.contains(static_cast<int>(i)) && std::abs(k.p.z - g.p.z) < 0.6f)
                    if (const float v = std::hypot(k.p.x - g.p.x, k.p.y - g.p.y); v < meglio && mappa.vede(g.occhio(), {k.p.x, k.p.y, k.p.z + 0.3f})) meglio = v, sbarra_ = static_cast<int>(i);
        }
        if (sbarra_ >= 0) {
            const Punto q = m.cose[static_cast<std::size_t>(sbarra_)].p;
            const float d = std::hypot(q.x - g.p.x, q.y - g.p.y), a = giro(std::atan2(q.y - g.p.y, q.x - g.p.x) - g.ang), h = (q.z + 0.25f - g.occhio().z) / std::max(0.4f, d) - g.alzo;
            c.gira = std::clamp(a, -0.09f, 0.09f), c.alza = std::clamp(h, -0.04f, 0.04f);
            if (d > 2.0f) verso(m, q, c, false);
            c.spara = std::abs(a) < 0.08f && std::abs(h) < 0.10f && (scheda(g.arma()).automatica || ++grilletto_ % 2);
            c.coltello = d < 1.1f && m.tempo % 30 == 0;
            if (chiuso_ % (12 * TIC) == 0) scartate_.insert(sbarra_), sbarra_ = -1;       // non cede: si prova con un altro
        }
    } else if (!b && meta < 0 && buono_ >= 0 && buono_ != io) {     // infilato dietro una botte, dove le celle dicono che non si passa: si torna da dove si è venuti
        verso(m, m.centro(buono_), c, false);
        if (++intorno_ > 35) { const float s = intorno_ / 90 % 2 ? 1.0f : -1.0f, a = c.avanti, l = c.lato; c.avanti = a * 0.35f - l * s, c.lato = l * 0.35f + a * s; }
    }
    // mette mano a tasche e armi quando serve
    if (g.salute < 45) c.cura = m.tempo % 20 == 0;
    if (b && g.salute < 70 && m.tempo % 35 == 0) { for (int k = 0; k < 6; ++k) if (g.tasche[static_cast<std::size_t>(k)].tipo == Tasca::siero) c.tasca = k; }
    else if (!b && m.tempo % 70 == 0) { for (int k = 0; k < 6; ++k) if (const Tasca& t = g.tasche[static_cast<std::size_t>(k)]; t.tipo == Tasca::modulo && adatto(g.arma().modello, t.quale) && !g.arma().ha(t.quale) && g.arma().moduli[1] == Modulo::niente) c.tasca = k; }
    if (!b && !meta_.tieni && g.cambio == 0 && g.ricarica == 0 && m.tempo % 70 == 35 && !(ombra && !g.arma().muta() && g.armi[0].ha(Modulo::silenziatore) && g.armi[0].colpi + g.riserva(Calibro::corto) > 0)) {          // con calma, l'arma migliore che ha di che sparare
        int meglio = g.mano;
        for (int k = 0; k < 3; ++k)
            if (const Arma& a = g.armi[static_cast<std::size_t>(k)]; carica(g, a) && (a.muta() || !(ombra && ignari && m.allarme == 0 && g.arma().muta())) && (stile_ != Stile::assalto || scheda(a).automatica || !scheda(g.arma()).automatica) && (gradita(a, stile_) > gradita(g.armi[static_cast<std::size_t>(meglio)], stile_) || !carica(g, g.arma()))) meglio = k;
        if (meglio != g.mano) c.impugna = meglio;
    }
    if (g.arma().colpi == 0 && g.riserva() == 0 && g.cambio == 0)
        for (int k : {2, 1, 0}) if (const Arma& a = g.armi[static_cast<std::size_t>(k)]; a.c_e() && a.colpi + g.riserva(scheda(a).calibro) > 0) { c.impugna = k; break; }
    if (b && b->allertata && !scheda(g.arma()).automatica && scheda(g.arma()).caricatore == 1 && g.arma().colpi == 0 && g.cambio == 0)       // un colpo solo, e adesso lo sanno: si passa a qualcosa di più svelto
        for (const int almeno : {2, 1}) for (int k : {1, 2, 0}) if (const Arma& a = g.armi[static_cast<std::size_t>(k)]; c.impugna < 0 && k != g.mano && carica(g, a) && scheda(a).caricatore >= almeno) c.impugna = k;      // non dalla balestra al lanciarazzi e ritorno
    if (ombra && ignari && m.allarme == 0 && !b && g.mano != 0 && g.cambio == 0 && !g.arma().muta() && g.armi[0].ha(Modulo::silenziatore)) c.impugna = 0;
    if (ombra && !b && m.allarme == 0)                       // con qualcuno a pochi passi si va bassi anche senza vederlo
        for (const Guardia& q : m.guardie) c.abbassati |= q.viva() && !q.allertata && std::hypot(q.p.x - g.p.x, q.p.y - g.p.y) < 6.5f;
    if (ombra && !b && m.tempo % 50 == 0 && ignari) strada_.clear();        // le ronde si spostano: la strada si ripensa
    // ricarica attiva: qualcuno la azzecca, qualcuno no
    if (g.ricarica > 0) {
        if (gesto_ == 0) { const int v = caso_.fino(100); gesto_ = v < 55 ? 1 : v < 67 ? 2 : 3, premuto_ = false; c.ricarica = false; }
        else {
            const float u = 1.0f - static_cast<float>(g.ricarica) / static_cast<float>(std::max(1, g.durata)), f = scheda(g.arma()).finestra;
            c.ricarica = !premuto_ && gesto_ < 3 && u > (gesto_ == 1 ? f + 0.05f : f - 0.10f);
            premuto_ |= c.ricarica;
        }
    } else gesto_ = 0;
    // quando le rotanti girano ci si mette dietro qualcosa, e si torna fuori quando fumano
    if (const int chi = m.comandante(); chi >= 0) {
        const Guardia& a = m.guardie[static_cast<std::size_t>(chi)];
        const float quanto = std::hypot(a.p.x - g.p.x, a.p.y - g.p.y);
        if (a.tipo == Tipo::castellano && a.allertata && (a.fase == Fase::mira || a.fase == Fase::spara) && quanto < 15.0f) {
            const Punto canne{a.p.x, a.p.y, a.p.z + 0.7f};
            auto coperto = [&](const Punto& p) { return !mappa.vede(canne, {p.x, p.y, p.z + 0.55f}); };
            if (riparo_ < 0 || m.tempo % 20 == 0) {
                const auto d = m.distanze(io, Passo::giocatore, 7);
                float meglio = 1e9f;
                riparo_ = -1;
                for (int n = 0; n < static_cast<int>(d.size()); ++n)
                    if (d[static_cast<std::size_t>(n)] >= 0)
                        if (const Punto p = m.centro(n); coperto(p))
                            if (const float v = static_cast<float>(d[static_cast<std::size_t>(n)]) + (std::hypot(p.x - a.p.x, p.y - a.p.y) < 2.5f ? 4.0f : 0.0f); v < meglio) meglio = v, riparo_ = n;
            }
            if (riparo_ >= 0) {
                Punto q = m.centro(riparo_);
                if (io != riparo_) if (const auto via = m.cammino(io, riparo_, Passo::giocatore); !via.empty()) q = m.centro(via.back());
                const float dd = std::hypot(q.x - g.p.x, q.y - g.p.y);
                c.avanti = c.lato = 0, c.abbassati = false, fermo_ = std::min(fermo_, 40);
                if (dd > 0.12f) verso(m, q, c, true);
                if (io == riparo_ && g.arma().colpi * 2 < scheda(g.arma()).caricatore && g.ricarica == 0 && g.riserva() > 0) c.ricarica = m.tempo % 2 == 0;
            }
        } else riparo_ = -1;
    }
    for (const Nube& q : m.nubi)                            // fuori dal vapore, dalla parte più corta
        if (const float dx = g.p.x - q.p.x, dy = g.p.y - q.p.y, d = std::hypot(dx, dy); d < q.raggio + 0.35f) {
            const float a = giro(std::atan2(dy, dx) - g.ang);
            c.avanti = std::cos(a), c.lato = std::sin(a), c.corri = true, c.abbassati = false;
        }
    for (const Fuoco& q : m.fuochi) {                       // dal fuoco si esce, e se sta sulla strada si aspetta che cali
        const float dx = g.p.x - q.p.x, dy = g.p.y - q.p.y, d = std::hypot(dx, dy);
        if (std::abs(g.p.z - q.p.z) > 0.6f || d > q.raggio + 0.75f) continue;
        const float a = giro(std::atan2(dy, dx) - g.ang);
        if (d < q.raggio + 0.18f) c.avanti = std::cos(a), c.lato = std::sin(a), c.corri = true, c.abbassati = false;
        else if (c.avanti * std::cos(a) + c.lato * std::sin(a) < -0.35f) c.avanti = c.lato = 0, fermo_ = 0;
    }
    // dai binari ci si toglie alla campana; con il treno in arrivo si aspetta sul marciapiede
    for (const Mondo::Linea& l : m.linee) {
        if (l.stato == Mondo::Linea::attesa) continue;
        const float f = l.fuori(g.p), u = l.su(g.p), via = f < 0 ? -1.0f : 1.0f;
        if (std::abs(f) > 1.3f || u < l.da - 0.2f || u > l.a + 0.2f || std::abs(g.p.z - l.z) > 0.9f) continue;
        const float a = giro((l.lungo_x ? via * PI / 2 : via > 0 ? 0.0f : PI) - g.ang), verso_ = c.avanti * std::cos(a) + c.lato * std::sin(a);       // a: dalla parte di fuori
        if (std::abs(f) < 0.78f && (l.stato == Mondo::Linea::corre || l.tempo > 35)) c.avanti = std::cos(a), c.lato = std::sin(a), c.corri = true, c.abbassati = false;
        else if (m.pericolo(l.punto(u)) && verso_ < 0) c.avanti -= std::cos(a) * verso_, c.lato -= std::sin(a) * verso_, fermo_ = 0;
    }
    // via dalle granate degli altri
    for (const Bomba& q : m.bombe)
        if (const float dx = g.p.x - q.p.x, dy = g.p.y - q.p.y, d = std::hypot(dx, dy); d < 3.4f && q.da > 20 && !q.fiala && mappa.vede(g.occhio(), {q.p.x, q.p.y, q.p.z + 0.1f})) {
            const float a = giro(std::atan2(dy, dx) - g.ang);
            c.avanti = std::cos(a), c.lato = std::sin(a), c.corri = true, c.abbassati = false;
        }
    if (meta >= 0 && (io != meta || meta_.comando)) intorno_ = 0;
    fermo_ = std::hypot(g.p.x - prima_.x, g.p.y - prima_.y) < 0.004f ? fermo_ + 1 : 0;
    if (b && !b->allertata && ombra) fermo_ = 0;             // chi prende la mira sta fermo apposta
    if (fermo_ > 60) {                                       // si scuote: un passo di lato, uno dall'altro, poi di nuovo dritto
        const int k = fermo_ / 20 % 3;
        c.salta = true, c.lato = k == 0 ? lato_ : k == 1 ? -lato_ : c.lato;
        if (fermo_ % 60 == 1) strada_.clear();
    }
    prima_ = g.p;
    // mezzo minuto davanti a chi non sospetta, senza il tiro buono: magari in piedi lo vede e abbassato no. Si passa oltre
    if (!b || b->allertata || std::hypot(g.p.x - posto_.x, g.p.y - posto_.y) > 1.0f) { if (std::hypot(g.p.x - posto_.x, g.p.y - posto_.y) > 1.0f || (b && b->allertata)) posto_ = g.p, da_posto_ = 0; }
    else if (++da_posto_ > 30 * TIC) lasciata_ = TUTTI, lasciata_fino_ = m.tempo + 20 * TIC, da_posto_ = 0;
    // venticinque secondi nello stesso posto, e nessuno in vista: la strada disegnata sulle celle non è quella vera. Si gira a caso finché se ne esce
    if (b || std::hypot(g.p.x - ancora_.x, g.p.y - ancora_.y) > 1.5f) ancora_ = g.p, da_ancora_ = 0;
    else if (++da_ancora_ > 25 * TIC) vaga_ = 160, da_ancora_ = 12 * TIC;
    if (b) vaga_ = 0;
    if (vaga_ > 0) {
        if (vaga_-- % 40 == 0) rotta_ = caso_.fra(-PI, PI);
        const float d = giro(rotta_ - g.ang);
        c = Comandi{}, c.avanti = std::cos(d), c.lato = std::sin(d), c.corri = true, c.salta = vaga_ % 40 == 20;
        strada_.clear();
    }
    return c;
}

}  // namespace officina
