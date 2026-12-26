// Ciò che si trova, si raccoglie, si sceglie e si lascia: dotazione dei nemici, casse, tasche.
#include <algorithm>
#include <cmath>

#include "nucleo/fogge.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr int CASSETTE = 3;                                 // oltre queste le cure restano a terra: le tasche servono anche ad altro
float norma(float x, float y) { return std::sqrt(x * x + y * y); }
float giro(float a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
int primi(const Arma& a) { return PRIMI[static_cast<std::size_t>(scheda(a).calibro)]; }      // un'arma speciale si trova con un po' di ciò che vuole
Suono tono(Rarita r) { return static_cast<Suono>(static_cast<int>(Suono::raro0) + static_cast<int>(r)); }
}  // namespace

void Giocatore::prova(const Arma& a) {
    const Fattura f = fattura(a);
    if (f.di_serie()) return;
    case_viste = static_cast<std::uint8_t>(case_viste | 1u << static_cast<int>(f.casa));
    std::uint16_t& v = provate[static_cast<std::size_t>(a.modello)];
    for (std::size_t k = 0; k < SEZIONI; ++k) if (f.sezioni[k]) v = static_cast<std::uint16_t>(v | 1u << indice(static_cast<Sezione>(k), f.sezioni[k]));
}
int Guardia::chiave() const {
    int v = 0;
    for (const std::string& q : addosso) v |= q == "chiave_oro" ? 1 : q == "chiave_argento" ? 2 : 0;
    return v;
}

std::vector<std::string> inventario(Tipo t, int zona, Caso& c) {
    std::vector<std::string> v;
    auto forse = [&](const char* che, float quanto) { if (c.uno() < quanto) v.emplace_back(che); };
    const float piu = 0.03f * static_cast<float>(std::clamp(zona, 0, 4));
    switch (t) {
        case Tipo::guardia: v = {"serbatoio"}, forse("pasto", 0.22f); break;
        case Tipo::ss: v = {"serbatoio", "serbatoio"}, forse("modulo", 0.10f + piu), forse("granata", 0.22f + 2 * piu); break;
        case Tipo::ufficiale: v = {"serbatoio", "medaglia"}, forse("modulo", 0.12f + piu), forse("granata", 0.10f + piu); break;
        case Tipo::mutante: v = {"cartucce"}, forse("siero", 0.40f); break;
        default: break;
    }
    return v;
}

const char* nome(Merito::Tipo t) {
    constexpr const char* n[] = {"A terra", "Colpo alla testa", "In silenzio", "Colto di sorpresa", "Tiro lungo", "Scoppio", "Per mano loro", "Disarmato", "Di fila", "Carattere capito", "Segreto", "Cassa", "Tesoro", "Reperto", "Chi ti cercava", "Comandante", "Incarico", "Con quel che c'era", "Breccia"};
    return n[t];
}
void Mondo::merita(Merito::Tipo t, int punti) { meriti.push_back({t, punti}), ++g.meriti[t], g.esperienza += punti; }

// Un nemico vale quello che costa; il modo in cui cade aggiunge il resto
void Mondo::vanta(const Guardia& a, bool testa, bool sorpreso, bool zitto, float d) {
    constexpr int VALE[] = {10, 18, 25, 22, 8, 500, 500, 500, 500, 500};
    static_assert(std::size(VALE) == static_cast<std::size_t>(Tipo::QUANTI));
    if (causa_ < Causa::lama) {                             // una tacca in più sull'arma che è stata
        Arma* sua = nullptr;
        for (Arma& q : g.armi) if (q.c_e() && causa_di(q.modello) == causa_ && (!sua || &q == &g.arma())) sua = &q;
        if (sua) ++sua->caduti;
    }
    ++g.per_tipo[static_cast<std::size_t>(a.tipo)], ++g.per_causa[static_cast<std::size_t>(causa_)];
    if (capo(a.tipo)) return merita(Merito::comandante, VALE[static_cast<std::size_t>(a.tipo)] + 60 * a.grado);
    merita(Merito::caduto, VALE[static_cast<std::size_t>(a.tipo)] * (100 + 6 * a.grado) / 100);
    if (!a.chi.empty()) merita(Merito::nemesi, 120);
    if (testa) merita(Merito::testa, 5);
    if (zitto) merita(Merito::silenzio, 12);
    else if (sorpreso && causa_ < Causa::scoppio) merita(Merito::sorpresa, 5);
    if (causa_ == Causa::scoppio) merita(Merito::scoppio, 6);
    if (causa_ == Causa::altrui) merita(Merito::altrui, 15);
    if (causa_ == Causa::ambiente) merita(Merito::ambiente, 12);
    if (causa_ < Causa::lama && d > 12.0f) merita(Merito::lontano, 6);
    fila_ = tempo - ultimo_caduto_ < 4 * TIC ? fila_ + 1 : 1, ultimo_caduto_ = tempo;
    if (fila_ > 1) merita(Merito::fila, 4 * std::min(5, fila_));
    if (sorpreso && !zitto && causa_ < Causa::lama && fragore(g.p) > 0.35f) ++g.coperti;
}

Cosa Mondo::crea(const std::string& tipo, const Punto& p, float ang) {
    Cosa c;
    c.tipo = Cosa::arredo, c.p = p, c.nome = tipo, c.ang = ang;
    c.fatta = fibra(tipo);
    if (tipo == "lampada") { c.tipo = Cosa::lampada; return c; }
    if (tipo == "fiamma") { c.tipo = Cosa::fiamma; return c; }
    if (tipo == "vapore") { c.tipo = Cosa::vapore; return c; }
    if (tipo == "tubo") { c.tipo = Cosa::tubo; return c; }
    if (tipo == "barile") { c.tipo = Cosa::barile, c.raggio = 0.24f; return c; }
    // ciò che si raccoglie; i punti dei tesori sono quelli del 1992
    struct Voce { const char* nome; Cosa::Tipo tipo; int quanto; const char* immagine; };
    static constexpr Voce VOCI[] = {
        {"munizioni", Cosa::munizioni, SERBATOIO, "caricatore"}, {"caricatore", Cosa::munizioni, SERBATOIO, "caricatore"}, {"serbatoio", Cosa::munizioni, 6, "caricatore"}, {"cartucce", Cosa::munizioni, 10, "cartucce"},
        {"medicina", Cosa::medicina, 30, "cura"}, {"cura", Cosa::medicina, 30, "cura"}, {"pasto", Cosa::medicina, 10, "pasto"}, {"vita", Cosa::vita, 48, "vita"}, {"siero", Cosa::siero, 1, "siero"},
        {"chiave_oro", Cosa::chiave, 1, "chiave_oro"}, {"chiave_argento", Cosa::chiave, 2, "chiave_arg"}, {"mappa", Cosa::mappa, 1, "mappa"}, {"modulo", Cosa::modulo, 1, "modulo"}, {"granata", Cosa::granata, 1, "granata"},
        {"medaglia", Cosa::tesoro, 250, "medaglia"}, {"croce", Cosa::tesoro, 100, "croce"}, {"calice", Cosa::tesoro, 500, "calice"}, {"scrigno", Cosa::tesoro, 1000, "scrigno"}, {"corona", Cosa::tesoro, 5000, "corona"},
        {"pistola", Cosa::arma, 1, "pistola"}, {"mitra", Cosa::arma, 2, "mitra"}, {"fucile", Cosa::arma, 3, "fucile"}, {"rotante", Cosa::arma, 4, "rotante"},
        {"doppietta", Cosa::arma, 5, "doppietta"}, {"balestra", Cosa::arma, 6, "balestra"}, {"segnalatore", Cosa::arma, 7, "segnalatore"}, {"lanciafiamme", Cosa::arma, 8, "lanciafiamme"},
        {"pallettoni", Cosa::munizioni, 8, "pallettoni"}, {"dardi", Cosa::munizioni, 5, "dardi"}, {"razzi", Cosa::munizioni, 3, "razzi"}, {"tanica", Cosa::munizioni, 80, "tanica"}, {"dardo", Cosa::munizioni, 1, "dardo"},
        {"veste", Cosa::veste, -1, ""}, {"giubba", Cosa::veste, 0, ""}, {"stivali", Cosa::veste, 1, ""}, {"cintura", Cosa::veste, 2, ""}, {"amuleto", Cosa::veste, 3, ""}, {"reperto", Cosa::reperto, 0, ""},
        {"carica", Cosa::ordigno, 1, "carica"}, {"dispaccio", Cosa::foglio, 1, "dispaccio"}, {"combinazione", Cosa::foglio, 2, "combinazione"},
        {"cassa1", Cosa::cassa, 1, "cassa"}, {"cassa2", Cosa::cassa, 2, "cassa"}, {"cassa3", Cosa::cassa, 3, "cassa"}};
    const auto q = std::find_if(std::begin(VOCI), std::end(VOCI), [&tipo](const Voce& k) { return tipo == k.nome; });
    c.raggio = ingombro(tipo);
    if (tipo.starts_with("r_"))                             // un reperto preciso, chiesto per nome
        if (const int k = reperto_di(tipo.substr(2)); k >= 0) { c.tipo = Cosa::reperto, c.quanto = k; return c; }
    if (incarico_di(tipo) != Incarico::nessuno) { c.tipo = Cosa::lavoro; return c; }
    if (q == std::end(VOCI)) return c;
    c.tipo = q->tipo, c.quanto = q->quanto, c.nome = q->immagine;
    if (c.tipo == Cosa::munizioni) c.calibro = tipo == "cartucce" ? Calibro::lungo : tipo == "pallettoni" ? Calibro::pallettoni : tipo == "dardi" || tipo == "dardo" ? Calibro::dardi : tipo == "razzi" ? Calibro::razzi : tipo == "tanica" ? Calibro::miscela : Calibro::corto;
    if (c.tipo == Cosa::arma) c.pezzo = forgia(static_cast<Modello>(c.quanto), sorteggia(Rarita::comune, 0, false, fortuna_), fortuna_), c.quanto = primi(c.pezzo);
    if (c.tipo == Cosa::modulo) c.quale = static_cast<Modulo>(1 + fortuna_.fino(static_cast<int>(Modulo::QUANTI) - 1));
    if (c.tipo == Cosa::veste) c.capo = cuci(q->quanto, sorteggia(Rarita::campo, 0, false, fortuna_, g.doti[Vantaggio::fortuna]), fortuna_), c.nome = immagine(c.capo);
    if (c.tipo == Cosa::reperto) c.quanto = reperto_a_sorte(Rarita::comune, g.doti[Vantaggio::fortuna], fortuna_), c.nome = std::string("r_") + reperto(c.quanto).sigla;
    return c;
}

// Posa una cosa vicino a un punto senza mandarla dentro un muro o giù da un ballatoio
void Mondo::lascia(Cosa c, const Punto& p, float ang, float quanto) {
    c.p = p, c.presente = true;
    auto posa = [&](float v, float d) {
        const Punto q{p.x + std::cos(v) * d, p.y + std::sin(v) * d, p.z};
        const int x = static_cast<int>(q.x), y = static_cast<int>(q.y);
        if (!m_.dentro(x, y) || m_.at(x, y).muro || m_.at(x, y).chiusa() || !libero({q.x, q.y, p.z}, 0.10f, 0.3f, 0.2f)) return false;
        const float z = m_.appoggio(x, y, p.z, 0.35f);
        if (std::abs(z - p.z) > 0.4f || !a_portata({q.x, q.y, z}) || !m_.vede({p.x, p.y, p.z + 0.5f}, {q.x, q.y, z + 0.5f})) return false;
        c.p = {q.x, q.y, z};
        return true;
    };
    bool giu = false;
    for (float d = quanto; d > 0.05f && !giu; d -= 0.12f) giu = posa(ang, d);
    // sotto un tavolo o in un angolo stretto nessuno lo prenderebbe più, e poteva essere una chiave: si cerca intorno
    for (float d = 0.2f; d < 1.8f && !giu; d += 0.15f)
        for (int k = 0; k < 16 && !giu; ++k) giu = posa(ang + static_cast<float>(k) * PI / 8, d);
    cose.push_back(std::move(c));
}

// Quello che un nemico portava cade attorno a lui: prima l'arma, poi il resto a ventaglio
void Mondo::bottino(Guardia& a) {
    // qualcuno indossa di meglio dell'uniforme, qualcuno ha rubato prima di te; chi ha un nome, sempre
    const bool grande = capo(a.tipo), noto = !a.chi.empty();
    constexpr float VESTE[] = {0.03f, 0.07f, 0.13f, 0.02f, 0, 1, 1, 1, 1, 1}, PREZIOSO[] = {0.005f, 0.012f, 0.04f, 0.012f, 0, 1, 1, 1, 1, 1};
    static_assert(std::size(VESTE) == static_cast<std::size_t>(Tipo::QUANTI) && std::size(PREZIOSO) == std::size(VESTE));
    const float buona = g.doti.piu(Vantaggio::fortuna);
    std::vector<Cosa> piu;
    if (noto || fortuna_.uno() < VESTE[static_cast<std::size_t>(a.tipo)] * buona) {
        Cosa c = crea("veste", a.p, fortuna_.fra(0, 2 * PI));
        const Rarita r = sorteggia(grande ? Rarita::cimelio : noto ? Rarita::scelto : Rarita::campo, 0, noto && g.unici == 0, fortuna_, g.doti[Vantaggio::fortuna]);
        c.capo = cuci(-1, r, fortuna_), c.nome = immagine(c.capo);
        if (r == Rarita::unico) g.unici = static_cast<std::uint16_t>(g.unici | 1u << (c.capo.modello - 1));
        piu.push_back(c);
    }
    if (noto || fortuna_.uno() < PREZIOSO[static_cast<std::size_t>(a.tipo)] * buona) {
        Cosa c = crea("reperto", a.p, 0);
        c.quanto = reperto_a_sorte(grande ? Rarita::scelto : noto ? Rarita::campo : Rarita::comune, g.doti[Vantaggio::fortuna], fortuna_), c.nome = std::string("r_") + reperto(c.quanto).sigla;
        piu.push_back(c);
    }
    const auto tutto = static_cast<float>(a.addosso.size() + piu.size() + (a.arma.c_e() ? 1u : 0u));
    float k = 0;
    const float inizio = fortuna_.fra(0, 2 * PI);
    auto giu = [&](Cosa c) { const float v = inizio + 2 * PI * k++ / std::max(1.0f, tutto); lascia(std::move(c), a.p, v, 0.36f + 0.08f * fortuna_.uno()); };
    if (a.arma.c_e()) {
        Cosa c = crea("arredo", a.p, fortuna_.fra(0, 2 * PI));
        c.tipo = Cosa::arma, c.pezzo = a.arma, c.nome = immagine(a.arma.modello), c.raggio = 0, c.quanto = primi(a.arma);
        giu(c);
    }
    for (const std::string& q : a.addosso) giu(crea(q, a.p, fortuna_.fra(0, 2 * PI)));
    for (const Cosa& c : piu) giu(c);
    a.arma = {}, a.addosso.clear();
}

// Che cosa si può prendere con E: la cassa o il pezzo più vicino al centro dello sguardo
void Mondo::cerca_vicina() {
    vicina_ = -1;
    if (davanti_ != Uso::niente || casa) return;
    float meglio = 1e6f;
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& c = cose[i];
        if (!c.presente || c.aperta || !(c.tipo == Cosa::cassa || c.tipo == Cosa::arma || c.tipo == Cosa::veste || (c.tipo == Cosa::modulo && c.gruppo >= 0) || (c.tipo == Cosa::lavoro && impegno.in_corso() && incarico_di(c.nome) == impegno.quale))) continue;
        const float dx = c.p.x - g.p.x, dy = c.p.y - g.p.y, d = norma(dx, dy), lato = std::abs(giro(std::atan2(dy, dx) - g.ang));
        if (d > 1.35f || std::abs(c.p.z - g.p.z) > 0.9f || (d > 0.4f && lato > 0.7f)) continue;
        const float v = (d > 0.4f ? lato : 0.3f) + d * 0.25f;
        if (v < meglio && m_.vede(g.occhio(), {c.p.x, c.p.y, c.p.z + 0.12f})) meglio = v, vicina_ = static_cast<int>(i);
    }
}

void Mondo::prendi(std::size_t i) {
    Cosa c = cose[i];
    if (c.tipo == Cosa::modulo) {
        if (!g.intasca({Tasca::modulo, c.quale})) { suona(Suono::piene, g.p), notizia = "Tasche piene."; return; }
        suona(Suono::raro1, g.p), notizia = std::string(nome(c.quale)) + " in tasca";
    } else if (c.tipo == Cosa::veste) {
        const Indumento vecchio = g.indossa(c.capo);
        if (vecchio.c_e()) {
            Cosa v = crea("arredo", c.p, g.ang + 1.2f);
            v.tipo = Cosa::veste, v.capo = vecchio, v.nome = immagine(vecchio), v.raggio = 0;
            lascia(v, g.p, g.ang, 0.62f);
        }
        suona(Suono::scatto, g.p), suona(tono(c.capo.rarita), g.p);
        notizia = nome(c.capo) + (c.capo.rarita == Rarita::unico ? std::string(". ") + storia(c.capo) : std::string(", ") + nome(c.capo.rarita));
    } else {
        const int k = g.posto(c.pezzo);
        Arma vecchia = g.armi[static_cast<std::size_t>(k)];
        g.armi[static_cast<std::size_t>(k)] = c.pezzo;
        g.aggiungi(scheda(c.pezzo).calibro, c.quanto);
        // i colpi della vecchia tornano in tasca: a terra resta solo il ferro
        if (vecchia.c_e()) {
            g.aggiungi(scheda(vecchia).calibro, vecchia.colpi), vecchia.colpi = 0;
            Cosa v = crea("arredo", c.p, g.ang + 1.2f);
            v.tipo = Cosa::arma, v.pezzo = vecchia, v.nome = immagine(vecchia.modello), v.raggio = 0;
            lascia(v, g.p, g.ang, 0.62f);
        }
        // una pistola nuova va nella fondina; una lunga si prova subito
        if (k > 0 || g.mano == 0) g.mano = g.prossima = k, g.cambio = CAMBIO / 2, g.ricarica = 0, g.giri = 0, g.rinculo = 0, g.attesa = 0;
        suona(Suono::impugna, g.p), suona(tono(c.pezzo.rarita), g.p);
        notizia = nome(c.pezzo) + (c.pezzo.rarita == Rarita::unico ? std::string(". ") + storia(c.pezzo) : std::string(", ") + nome(c.pezzo.rarita));
    }
    cose[i].presente = false;
    if (c.gruppo < 0) return;
    for (Cosa& q : cose)                                    // le altre offerte della stessa cassa se ne vanno
        if (q.presente && q.gruppo == c.gruppo) q.presente = false, grana({q.p.x, q.p.y, q.p.z + 0.1f}, Grana::polvere, 6, 0.012f);
}

// Due pezzi diversi fra cui scegliere, più una scorta che non dipende dalla fortuna
void Mondo::apri_cassa(std::size_t i) {
    cose[i].aperta = true, ++casse_aperte, merita(Merito::cassa, 10 + 10 * cose[i].quanto);
    const Cosa q = cose[i];
    suona(Suono::cassa, q.p), rumore(q.p, 5.0f);
    const bool terzo = g.doti[Vantaggio::terza] > 0;
    const int buona = g.doti[Vantaggio::fortuna];
    notizia = terzo ? "Tre pezzi: se ne prende uno solo." : "Due pezzi: se ne prende uno solo.";
    const auto minima = static_cast<Rarita>(q.quanto);
    const int gruppo = casse_aperte;
    Rarita alta = Rarita::comune;
    Modello primo = Modello::niente;
    std::vector<Cosa> offerta;
    auto metti_arma = [&] {
        const Rarita r = sorteggia(minima, g.sfortuna, g.uniche == 0, fortuna_, buona);
        Modello m = primo;
        while (m == primo || m == Modello::niente) {        // la pistola esce più di rado: ce l'hanno già tutti
            const int v = fortuna_.fino(17);
            m = v < 2 ? Modello::pistola : v < 5 ? Modello::mitra : v < 8 ? Modello::fucile : v < 10 ? Modello::rotante : v < 12 ? Modello::doppietta : v < 14 ? Modello::balestra : v < 15 ? Modello::segnalatore : Modello::lanciafiamme;
        }
        primo = m;
        Cosa c = crea("arredo", q.p, q.ang);
        c.tipo = Cosa::arma, c.pezzo = forgia(m, r, fortuna_), c.nome = immagine(m), c.raggio = 0, c.quanto = primi(c.pezzo);
        if (r == Rarita::unico) g.uniche = static_cast<std::uint16_t>(g.uniche | 1 << static_cast<int>(m));
        alta = std::max(alta, r), offerta.push_back(c);
    };
    auto metti_veste = [&] {
        const Rarita r = sorteggia(minima, g.sfortuna, g.unici == 0, fortuna_, buona);
        Cosa c = crea("arredo", q.p, q.ang);
        c.tipo = Cosa::veste, c.raggio = 0, c.capo = cuci(-1, r, fortuna_);
        for (int prove = 0; prove < 8 && r != Rarita::unico && pregio(c.capo) <= pregio(g.vesti[c.capo.posto()]); ++prove) c.capo = cuci(-1, r, fortuna_);        // meglio se serve
        c.nome = immagine(c.capo);
        if (r == Rarita::unico) g.unici = static_cast<std::uint16_t>(g.unici | 1u << (c.capo.modello - 1));
        alta = std::max(alta, r), offerta.push_back(c);
    };
    metti_arma();
    const float sorte = fortuna_.uno();
    if (sorte < (q.quanto == 1 ? 0.36f : 0.45f)) {          // qualcosa da indossare
        metti_veste();
    } else if (q.quanto < 3 && sorte < 0.74f) {             // un pezzo da montare su ciò che si ha già
        Cosa c = crea("modulo", q.p, q.ang);
        for (int prove = 0; prove < 20 && !adatto(g.arma().modello, c.quale); ++prove) c.quale = static_cast<Modulo>(1 + fortuna_.fino(static_cast<int>(Modulo::QUANTI) - 1));
        offerta.push_back(c);
    } else {
        metti_arma();
    }
    if (terzo) offerta[1].tipo == Cosa::veste ? metti_arma() : metti_veste();
    g.sfortuna = alta >= Rarita::scelto ? 0 : g.sfortuna + 1;
    const float cs = std::cos(q.ang), sn = std::sin(q.ang);
    for (std::size_t k = 0; k < offerta.size(); ++k) {      // affiancati sul bordo della cassa
        const float l = terzo ? 0.33f * (static_cast<float>(k) - 1.0f) : k ? 0.27f : -0.27f;
        Cosa& c = offerta[k];
        c.gruppo = gruppo, c.p = {q.p.x - sn * l + cs * 0.12f, q.p.y + cs * l + sn * 0.12f, q.p.z + 0.36f};
        cose.push_back(c);
    }
    suona(tono(alta), q.p);
    g.aggiungi(Calibro::corto, 16), g.aggiungi(Calibro::lungo, 5 * q.quanto), g.spartisci(true);
}

bool Mondo::usa_tasca(int k) {
    if (k < 0 || k >= static_cast<int>(g.tasche.size())) return false;
    Tasca& t = g.tasche[static_cast<std::size_t>(k)];
    switch (t.tipo) {
        case Tasca::cura:
            if (g.salute >= 100) return false;
            g.cura(40), t = {}, suona(Suono::raccogli, g.p);
            return true;
        case Tasca::siero: g.siero = g.doti.piu(Vantaggio::siero, SIERO), g.cura(10), t = {}, suona(Suono::siero, g.p), notizia = "Siero: veloce e saldo per " + std::to_string(g.siero / TIC) + " secondi, poi si paga."; return true;
        case Tasca::modulo: {
            Arma& a = g.arma();
            const Montaggio r = monta(a, t.quale);
            if (!r.fatto) { suona(Suono::chiusa, g.p, 0.6f); return false; }
            t = r.tolto == Modulo::niente ? Tasca{} : Tasca{Tasca::modulo, r.tolto};
            const Scheda s = scheda(a);
            if (a.colpi > s.caricatore) g.aggiungi(s.calibro, a.colpi - s.caricatore), a.colpi = s.caricatore;
            suona(Suono::monta, g.p), notizia = std::string(nome(a.moduli[1] != Modulo::niente ? a.moduli[1] : a.moduli[0])) + " montato su " + nome(a) + (r.tolto == Modulo::niente ? "" : std::string(". Torna in tasca: ") + nome(r.tolto));
            return true;
        }
        default: return false;
    }
}
void Mondo::lascia_tasca(int k) {
    if (k < 0 || k >= static_cast<int>(g.tasche.size())) return;
    Tasca& t = g.tasche[static_cast<std::size_t>(k)];
    if (t.tipo == Tasca::vuota) return;
    Cosa c = crea(t.tipo == Tasca::cura ? "cura" : t.tipo == Tasca::siero ? "siero" : "modulo", g.p, g.ang);
    if (t.tipo == Tasca::modulo) c.quale = t.quale;
    t = {}, lascia(c, g.p, g.ang, 0.85f), suona(Suono::scatto, g.p);
}
// La pistola non si lascia mai: è quella che tiene la promessa delle munizioni
void Mondo::lascia_arma(int k) {
    if (k < 1 || k > 2 || !g.armi[static_cast<std::size_t>(k)].c_e()) return;
    Arma& a = g.armi[static_cast<std::size_t>(k)];
    g.aggiungi(scheda(a).calibro, a.colpi), a.colpi = 0;
    Cosa c = crea("arredo", g.p, g.ang + 1.2f);
    c.tipo = Cosa::arma, c.pezzo = a, c.nome = immagine(a.modello), c.raggio = 0;
    a = {}, lascia(c, g.p, g.ang, 0.85f), suona(Suono::scatto, g.p);
    if (g.mano == k || g.prossima == k) g.mano = g.prossima = g.armi[static_cast<std::size_t>(3 - k)].c_e() ? 3 - k : 0, g.ricarica = 0, g.giri = 0, g.rinculo = 0, g.cambio = CAMBIO / 2;
}

void Mondo::lascia_veste(int k) {
    if (k < 0 || k >= Indumento::POSTI || !g.vesti[static_cast<std::size_t>(k)].c_e()) return;
    Cosa c = crea("arredo", g.p, g.ang + 1.2f);
    c.tipo = Cosa::veste, c.capo = g.vesti[static_cast<std::size_t>(k)], c.nome = immagine(c.capo), c.raggio = 0;
    g.vesti[static_cast<std::size_t>(k)] = {}, g.rivesti(), lascia(c, g.p, g.ang, 0.85f), suona(Suono::scatto, g.p);
}

// Ciò che non chiede una scelta si prende camminandoci sopra
void Mondo::raccogli() {
    for (Cosa& c : cose) {
        if (!c.presente || c.gruppo >= 0 || c.tipo == Cosa::cassa || c.tipo == Cosa::veste || c.tipo == Cosa::barile || c.tipo == Cosa::arredo || c.tipo == Cosa::lampada || c.tipo == Cosa::fiamma || c.tipo == Cosa::vapore || c.tipo == Cosa::tubo || c.tipo == Cosa::lavoro) continue;
        // ciò che sta su un tavolo si prende allungando la mano
        const float sopra = c.p.z - g.p.z;
        const bool dardo = c.nome == "dardo";               // uno piantato nel muro si strappa via anche da più in alto
        if (norma(c.p.x - g.p.x, c.p.y - g.p.y) > (sopra > 0.2f || dardo || c.tipo == Cosa::chiave ? 0.95f : 0.5f) || std::abs(sopra) > (dardo ? 1.3f : 0.6f)) continue;
        Suono s = Suono::raccogli;
        switch (c.tipo) {
            case Cosa::munizioni:                           // in ogni scatola c'è qualcosa anche per le armi speciali che si portano
                if (g.aggiungi(c.calibro, c.quanto) + (speciale(c.calibro) ? 0 : g.spartisci(c.quanto > 6)) == 0) continue;
                if (c.nome == "dardo") ++g.ripresi;
                break;
            case Cosa::arma: {
                // i colpi si prendono sempre; il ferro resta, a meno che sia un doppione comune di ciò che si ha
                const int presi = g.aggiungi(scheda(c.pezzo).calibro, c.pezzo.colpi);
                const Arma* mia = g.gemella(c.pezzo.modello);
                const bool doppione = c.pezzo.rarita == Rarita::comune && fattura(c.pezzo).fuori_serie() == 0 && mia && pregio(*mia) >= pregio(c.pezzo);
                c.pezzo.colpi -= presi;
                if (!presi && !(doppione && c.pezzo.colpi == 0)) continue;
                if (doppione && c.pezzo.colpi == 0) c.presente = false;
                suona(Suono::raccogli, g.p);
                continue;
            }
            case Cosa::medicina: {
                const auto cassette = std::count_if(g.tasche.begin(), g.tasche.end(), [](const Tasca& t) { return t.tipo == Tasca::cura; });
                if (g.salute + g.doti.piu(Vantaggio::cure, c.quanto) > 100 && c.quanto >= 30 && cassette < CASSETTE && g.intasca({Tasca::cura, Modulo::niente})) { notizia = "Cassetta di cura in tasca"; break; }
                if (g.salute >= 100) continue;
                g.cura(c.quanto);
                break;
            }
            case Cosa::siero:
                if (!g.intasca({Tasca::siero, Modulo::niente})) continue;
                notizia = "Siero in tasca";
                break;
            case Cosa::modulo:
                if (!g.intasca({Tasca::modulo, c.quale})) continue;
                s = Suono::raro1, notizia = std::string(nome(c.quale)) + " in tasca";
                break;
            case Cosa::granata:
                if (g.granate >= g.granate_massime()) continue;
                ++g.granate, notizia = "Granata: " + std::to_string(g.granate) + " su " + std::to_string(g.granate_massime());
                break;
            case Cosa::mappa: pianta_trovata = true, s = Suono::raro2, notizia = "Mappa della zona: la pianta è completa, segreti esclusi."; break;
            case Cosa::ordigno: impegno.carica = true, s = Suono::impugna, notizia = "Una carica con la miccia. Il posto giusto è fra le munizioni."; break;
            case Cosa::foglio:
                s = Suono::raro2;
                if (c.quanto == 2) impegno.combinazione = true, notizia = "La combinazione del forziere, su un biglietto."; else conclude(true, "Il dispaccio è tuo: firma, timbro e carta intestata.");
                break;
            case Cosa::chiave: g.chiavi |= c.quanto, s = Suono::chiave; break;
            case Cosa::tesoro: ++g.tesori, g.punti += c.quanto, g.monete += g.doti.piu(Vantaggio::moneta, c.quanto), merita(Merito::tesoro, 3 + c.quanto / 200), s = Suono::tesoro; break;
            case Cosa::reperto: {                           // il primo va nella raccolta, i doppioni al banco dei pegni
                const Reperto& r = reperto(c.quanto);
                const bool nuovo = !(g.raccolta >> c.quanto & 1u);
                constexpr int VALE[] = {25, 40, 70, 130, 250};
                g.punti += r.valore, s = tono(r.rarita);
                if (nuovo) g.raccolta |= 1u << c.quanto, g.reperti.push_back(c.quanto), merita(Merito::reperto, VALE[static_cast<std::size_t>(r.rarita)]);
                else ++g.doppioni, g.monete += g.doti.piu(Vantaggio::moneta, r.valore), merita(Merito::tesoro, 5);
                notizia = std::string(r.nome) + (nuovo ? std::string(": nuovo nella raccolta. ") + r.testo : ": ce l'hai già, diventa " + std::to_string(g.doti.piu(Vantaggio::moneta, r.valore)) + " in moneta.");
                break;
            }
            default: g.salute = 100, g.aggiungi(Calibro::corto, c.quanto), g.aggiungi(Calibro::lungo, c.quanto / 3), g.spartisci(true), s = Suono::tesoro; break;
        }
        c.presente = false;
        suona(s, g.p);
    }
}

}  // namespace officina
