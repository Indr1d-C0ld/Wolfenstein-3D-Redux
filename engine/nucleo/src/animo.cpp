// Che cosa fa ognuno del proprio carattere: scappare, approfittare, aggirare, aspettare al varco, frugare, vendicare.
#include "nucleo/animo.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
float giro(float a) {
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
constexpr auto TEMPRE = static_cast<std::size_t>(Tempra::QUANTE);
}  // namespace

const Recinto& recinto(Tipo t) {
    //                                  coraggio furia prudenza disciplina acume occhio mano
    constexpr static Recinto guardia{{0.12f, 0.15f, 0.20f, 0.20f, 0.12f, 0.20f, 0.18f}, {0.72f, 0.75f, 0.88f, 0.80f, 0.66f, 0.80f, 0.66f}};
    constexpr static Recinto ss{{0.42f, 0.35f, 0.22f, 0.45f, 0.30f, 0.35f, 0.38f}, {0.95f, 0.92f, 0.76f, 0.96f, 0.84f, 0.85f, 0.88f}};
    constexpr static Recinto ufficiale{{0.35f, 0.18f, 0.40f, 0.60f, 0.55f, 0.45f, 0.45f}, {0.90f, 0.66f, 0.92f, 1.00f, 1.00f, 0.92f, 0.92f}};
    constexpr static Recinto mutante{{0.90f, 0.40f, 0.00f, 0.00f, 0.00f, 0.10f, 0.20f}, {1.00f, 1.00f, 0.12f, 0.20f, 0.28f, 0.55f, 0.62f}};
    constexpr static Recinto cane{{0.55f, 0.50f, 0.00f, 0.30f, 0.15f, 0.55f, 0.50f}, {1.00f, 1.00f, 0.45f, 0.95f, 0.75f, 1.00f, 0.50f}};
    constexpr static Recinto capo{{1, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, {1, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}};
    switch (t) {
        case Tipo::guardia: return guardia;
        case Tipo::ss: return ss;
        case Tipo::ufficiale: return ufficiale;
        case Tipo::mutante: return mutante;
        case Tipo::cane: return cane;
        default: return capo;
    }
}

Tempra tempra(Tipo t, Caso& c) {
    //                              spavaldo cauto ligio nervoso cacciatore vendicativo freddo svogliato
    constexpr static int PESI[][TEMPRE] = {{10, 18, 16, 18, 5, 10, 5, 18}, {18, 10, 22, 4, 14, 14, 16, 2}, {8, 22, 22, 4, 14, 6, 24, 0}, {40, 0, 0, 25, 0, 35, 0, 0}, {40, 0, 22, 0, 38, 0, 0, 0}};
    if (capo(t)) return Tempra::freddo;
    const auto& p = PESI[t == Tipo::guardia ? 0 : t == Tipo::ss ? 1 : t == Tipo::ufficiale ? 2 : t == Tipo::mutante ? 3 : 4];
    int k = c.fino(100);
    for (std::size_t q = 0; q < TEMPRE; ++q) if ((k -= p[q]) < 0) return static_cast<Tempra>(q);
    return Tempra::ligio;
}

Animo animo(Tipo t, Tempra q, int grado, Caso& c) {
    // dove cade ogni dote dentro il recinto della classe, da 0 a 1
    constexpr static float DOVE[TEMPRE][Animo::DOTI] = {{.90f, .95f, .08f, .30f, .40f, .50f, .50f}, {.40f, .12f, .95f, .60f, .60f, .70f, .60f}, {.60f, .40f, .50f, 1.0f, .40f, .60f, .50f}, {.08f, .40f, .60f, .12f, .20f, .95f, .10f},
        {.70f, .60f, .60f, .35f, 1.0f, .90f, .70f}, {.60f, .60f, .30f, .40f, .50f, .50f, .50f}, {.85f, .25f, .55f, .80f, .75f, .60f, 1.0f}, {.40f, .10f, .40f, .05f, .10f, .02f, .30f}};
    const Recinto& r = recinto(t);
    Animo a;
    for (int k = 0; k < Animo::DOTI; ++k) {
        const auto i = static_cast<std::size_t>(k);
        const float dove = DOVE[static_cast<std::size_t>(q)][k] + c.fra(-0.14f, 0.14f) + 0.03f * static_cast<float>(grado);
        a.dote(k) = r.da[i] + (r.a[i] - r.da[i]) * std::clamp(dove, 0.0f, 1.0f);
    }
    return a;
}

std::string cognome(Tipo t, std::uint32_t quale) {
    constexpr static const char* UOMINI[] = {"Holm", "Reuter", "Vogt", "Lenz", "Harms", "Thiel", "Falk", "Kessel", "Brandt", "Ruhl", "Seidel", "Marten", "Oster", "Pohl", "Hagen", "Drexl", "Winkel", "Lorenz", "Stahl", "Moser",
        "Adler", "Bauer", "Conrad", "Dietz", "Ebert", "Frings", "Gerke", "Hauser", "Imhof", "Jansen", "Kolb", "Lindt", "Maurer", "Nagel", "Ohl", "Prinz", "Rasch", "Sauter", "Tietz", "Ulmer", "Weiss", "Zander", "Busch", "Krell", "Rode", "Wirth", "Hase", "Timm"};
    constexpr static const char* CANI[] = {"Argo", "Brenno", "Greif", "Hasso", "Rolf", "Senta", "Alma", "Bruno", "Kora", "Lupo", "Nero", "Tasso"};
    if (t == Tipo::cane) return CANI[quale % std::size(CANI)];
    if (t == Tipo::mutante) return "Soggetto " + std::to_string(11 + quale % 88);
    return UOMINI[quale % std::size(UOMINI)];
}

Ritratto descrivi(Tipo t, Tempra q) {
    if (t == Tipo::cane) return q == Tempra::cacciatore ? Ritratto{"astuto", "Morde, si stacca e torna da un altro lato."} : q == Tempra::ligio ? Ritratto{"fedele", "Resta vicino ai suoi e abbaia prima di mordere."} : Ritratto{"mordace", "Corre dritto alla gola."};
    if (t == Tipo::mutante) return q == Tempra::nervoso ? Ritratto{"instabile", "Spara appena ti vede, e male."} : q == Tempra::vendicativo ? Ritratto{"rabbioso", "Se ne cade un altro, accelera."} : Ritratto{"inarrestabile", "Viene avanti. Non si ferma per un colpo."};
    if (capo(t)) return {"", ""};
    constexpr static Ritratto V[] = {{"spavaldo", "Ti viene addosso, soprattutto se ricarichi."}, {"cauto", "Spara dall'angolo e tiene la distanza."}, {"ligio", "Esegue gli ordini. Senza ufficiale si perde."}, {"nervoso", "Sente tutto, spara male, può scappare."},
        {"cacciatore", "Capisce dove vai, ti gira attorno e non chiama."}, {"vendicativo", "Se cade un compagno non ragiona più."}, {"freddo", "Aspetta al varco con l'arma puntata. Mira bene."}, {"svogliato", "Guarda poco e smette presto di cercare."}};
    return V[static_cast<std::size_t>(q)];
}

std::string dicono(const Condotta& c) {
    constexpr static const char* V[] = {"«Si apposta: girategli attorno, e tirate granate.»", "«Corre addosso: aspettatelo al varco.»", "«Non lo si sente arrivare: guardatevi alle spalle.»", "«Tira da lontano: state al coperto e stringete.»", "«Usa le granate: non state vicini.»"};
    int k = 0;
    for (int i = 1; i < Condotta::ABITUDINI; ++i) if (c.voce(i) > c.voce(k)) k = i;
    return c.voce(k) < 0.30f ? "" : V[k];
}

// --- nel mondo --------------------------------------------------------------------------------------------------------

void Mondo::da_un_carattere(Guardia& a, std::uint32_t quale) {
    Caso c(seme_ ^ (quale + 1u) * 0x9e3779b1u);             // un caso a parte: chi ha un carattere non sposta il resto della partita
    c.intero();
    a.tempra = officina::tempra(a.tipo, c), a.animo = officina::animo(a.tipo, a.tempra, a.grado, c);
    a.cognome = officina::cognome(a.tipo, seme_ % 97u + quale * 7u + (a.tipo == Tipo::mutante ? c.intero() % 60u : 0u));
    a.morale = 45.0f + 45.0f * a.animo.coraggio;
}

void Mondo::riconosci(const std::string& nome, Tempra q) {
    for (Guardia& a : guardie)
        if (!a.chi.empty() && !capo(a.tipo)) {
            Caso c(seme_ ^ 0x77e1u);
            a.cognome = nome, a.tempra = q, a.animo = officina::animo(a.tipo, q, 2 + a.grado, c);       // con ogni grado conosce meglio il mestiere
        }
}

void Mondo::impara(const Condotta& c) {
    fama = c;
    Caso q(seme_ ^ 0x3c6ef35fu);
    if (c.appostato > 0.35f)                                // contro chi si apposta si distribuiscono granate
        for (Guardia& a : guardie)
            if ((a.tipo == Tipo::guardia || a.tipo == Tipo::ss || a.tipo == Tipo::ufficiale) && q.uno() < 0.45f * c.appostato && std::find(a.addosso.begin(), a.addosso.end(), "granata") == a.addosso.end()) a.addosso.push_back("granata");
}

// Di quello che il presidio sa, ognuno sfrutta quanto ne capisce
float Mondo::sa(const Guardia& a, int abitudine) const {
    return std::min(1.0f, ora.voce(abitudine) + 0.6f * fama.voce(abitudine)) * (0.4f + 0.6f * a.animo.acume);
}

Condotta Mondo::eredita() const {
    const bool testimoni = esito == Esito::persa || std::any_of(guardie.begin(), guardie.end(), [](const Guardia& a) { return a.viva() && a.conosce && !capo(a.tipo); });
    const float peso = testimoni ? 0.55f : 0.18f, t = static_cast<float>(std::max(1, tempo_scontro_));
    Condotta visto;
    visto.appostato = std::min(1.0f, 1.6f * somma_.appostato / t), visto.irruento = std::min(1.0f, 2.2f * somma_.irruento / t);
    visto.silenzioso = g.abbattuti ? std::min(1.0f, 1.8f * static_cast<float>(g.silenziose) / static_cast<float>(g.abbattuti)) : 0.0f;
    visto.lontano = ora.lontano, visto.granate = std::min(1.0f, 0.3f * static_cast<float>(lanciate_));
    Condotta c;
    for (int k = 0; k < Condotta::ABITUDINI; ++k) c.voce(k) = std::clamp(fama.voce(k) * (1.0f - 0.7f * peso) + visto.voce(k) * peso, 0.0f, 1.0f);
    return c;
}

// Ogni passo: che cosa vede chi sta combattendo
void Mondo::osserva() {
    const Guardia* vicino = nullptr;
    float d = 1e9f;
    for (const Guardia& a : guardie)
        if (a.viva() && a.allertata && a.da_vista < 8 * TIC)
            if (const float q = lontano(a.p, g.p); q < d) d = q, vicino = &a;
    auto verso = [](float& v, float meta, float svelto) { v += (meta - v) * svelto; };
    ora.granate = std::max(0.0f, ora.granate - 0.0002f), ora.silenzioso = std::max(0.0f, ora.silenzioso - 0.0001f);
    if (!vicino) { verso(ora.appostato, 0, 0.002f), verso(ora.irruento, 0, 0.002f), ancora_ = g.p, fermo_ = 0; return; }
    if (lontano(g.p, ancora_) > 2.2f) ancora_ = g.p, fermo_ = 0;
    else ++fermo_;
    const float vx = vicino->p.x - g.p.x, vy = vicino->p.y - g.p.y, incontro = (g.vx * vx + g.vy * vy) / std::max(0.1f, d) * TIC;
    verso(ora.appostato, fermo_ > 4 * TIC ? 1.0f : 0.0f, 0.006f), verso(ora.irruento, incontro > 1.6f && d < 10.0f ? 1.0f : 0.0f, 0.006f);
    ++tempo_scontro_, somma_.appostato += ora.appostato, somma_.irruento += ora.irruento;
}

// Chi si guarda per un momento, senza che si allarmi, si lascia capire
void Mondo::studia() {
    osservato = -1;
    const Punto o = g.occhio();
    float meglio = 0.045f;
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        const Guardia& a = guardie[i];
        if (!a.viva() || capo(a.tipo) || a.dorme) continue;
        const float d = lontano(a.p, o), alto = a.tipo == Tipo::cane ? 0.35f : 0.6f;
        if (d > 18.0f || d < 0.4f) continue;
        const float fuori = std::max(std::abs(giro(std::atan2(a.p.y - o.y, a.p.x - o.x) - g.ang)) - 0.16f / d, std::abs(std::atan2(a.p.z + alto - o.z, d) - g.alzo) - 0.45f / d);
        if (fuori < meglio && m_.vede(o, {a.p.x, a.p.y, a.p.z + alto})) meglio = fuori, osservato = static_cast<int>(i);
    }
    if (osservato >= 0) if (Guardia& a = guardie[static_cast<std::size_t>(osservato)]; a.studiato < Guardia::CAPITO && ++a.studiato == Guardia::CAPITO) merita(Merito::studio, 4);
}

Animo Mondo::adesso(const Guardia& a) const {               // le doti di sempre, mosse dal momento
    Animo q = a.animo;
    q.coraggio = std::clamp(q.coraggio + (a.morale - 45.0f - 45.0f * q.coraggio) * 0.006f, 0.0f, 1.0f);
    if (a.ira > 0) q.coraggio = 1, q.furia = 1, q.prudenza = 0, q.disciplina *= 0.3f;
    return q;
}
float Mondo::distanza_cara(const Guardia& a) const {        // a che distanza preferisce combattere
    const Animo q = adesso(a);
    return std::clamp(6.0f + 6.0f * (q.prudenza - 0.5f) - 5.0f * (q.furia - 0.5f) - 2.0f * sa(a, 3), 2.4f, 11.0f);
}

// Un compagno cade: chi lo vede ne resta scosso, e qualcuno perde la testa
void Mondo::lutto(const Guardia& caduto) {
    for (Guardia& b : guardie) {
        if (&b == &caduto || !b.viva() || !b.allertata || capo(b.tipo) || b.tipo == Tipo::cane) continue;
        const float d = lontano(b.p, caduto.p);
        const bool suoi = b.squadra >= 0 && b.squadra == caduto.squadra;
        if (d > (suoi ? 14.0f : 9.0f) || (d > 5.0f && !m_.vede({b.p.x, b.p.y, b.p.z + 0.78f}, {caduto.p.x, caduto.p.y, caduto.p.z + 0.4f}))) continue;
        b.morale = std::max(0.0f, b.morale - (suoi ? 26.0f : 15.0f) * (1.25f - b.animo.coraggio));
        if (b.tempra == Tempra::vendicativo && b.ira == 0) {
            b.ira = 9 * TIC, ++gesti[ire], suona(Suono::grido, b.p, 1.2f);
            if (b.studiato >= Guardia::CAPITO && b.tipo != Tipo::mutante) notizia = b.cognome + " ha perso la testa.";
        }
    }
}

bool Mondo::assalta(Guardia& a) {
    vai(a, nodo(fuori(a.da_vista < 40 ? g.p : a.ultimo)));
    if (a.cammino.empty()) return false;
    ++gesti[assalti], a.assalto = 4 * TIC, a.da_assalto = 0, a.in_riparo = a.cieco = a.fianco = false;
    suona(Suono::grido, a.p, 0.8f);
    fase(a, Fase::sposta);
    return true;
}

// Aspettare al varco: un punto da cui si vede dove è sparito, non troppo vicino, e lì l'arma puntata
bool Mondo::al_varco(Guardia& a, int quanto) {
    const Punto meta{a.ultimo.x, a.ultimo.y, a.ultimo.z + 0.6f};
    auto tiene = [&](const Punto& q) { const float d = lontano(q, a.ultimo); return d > 3.0f && d < 11.0f && m_.vede({q.x, q.y, q.z + 0.78f}, meta); };
    if (tiene(a.p)) return ++gesti[varchi], fase(a, Fase::agguato, quanto), true;
    const auto d = distanze(nodo(a.p), Passo::guardie, 8);
    float migliore = -1e9f;
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 1) continue;
        const Punto q = centro(static_cast<int>(n));
        if (!tiene(q)) continue;
        float voto = -0.5f * static_cast<float>(d[n]) - 0.4f * std::abs(lontano(q, a.ultimo) - distanza_cara(a));
        for (const Guardia& b : guardie) if (&b != &a && b.viva() && (lontano(b.p, q) < 1.2f || (!b.cammino.empty() && b.cammino.front() == static_cast<int>(n)))) voto -= 4.0f;
        if (voto > migliore) migliore = voto, scelto = static_cast<int>(n);
    }
    if (scelto < 0) return false;
    vai(a, scelto);
    if (a.cammino.empty()) return false;
    ++gesti[varchi], a.varco = quanto, a.fianco = true;                      // ci va senza fermarsi a sparare
    fase(a, Fase::sposta);
    return true;
}

// Chi non regge più corre dai compagni che ancora non sanno niente; se non ce ne sono, il più lontano possibile
bool Mondo::fugge(Guardia& a, bool vede) {
    const auto d = distanze(nodo(a.p), Passo::guardie, 36);
    int amico = -1, meglio = 37;
    for (const Guardia& b : guardie)
        if (&b != &a && b.viva() && !b.allertata && !b.dorme && !capo(b.tipo) && b.tipo != Tipo::cane && b.tipo != Tipo::mutante)
            if (const int q = d[static_cast<std::size_t>(nodo(b.p))]; q > 2 && q < meglio) meglio = q, amico = nodo(b.p);
    if (amico < 0) {
        float voto = -1e9f;
        for (std::size_t n = 0; n < d.size(); ++n) {
            if (d[n] < 5 || d[n] > 18) continue;
            const Punto q = centro(static_cast<int>(n));
            const float v = lontano(q, g.p) - 0.25f * static_cast<float>(d[n]) + (m_.vede(g.occhio(), {q.x, q.y, q.z + 0.55f}) ? 0.0f : 6.0f);
            if (v > voto) voto = v, amico = static_cast<int>(n);
        }
    }
    if (amico < 0) return false;
    vai(a, amico);
    if (a.cammino.empty()) return false;
    ++gesti[fughe], a.rotta = 14 * TIC, a.assalto = a.varco = 0, a.in_riparo = a.cieco = a.fianco = false;
    suona(Suono::grido, a.p);
    if (vede) notizia = (a.cognome.empty() ? "Uno" : a.cognome) + (meglio < 37 ? " scappa a chiamare gli altri." : " scappa.");
    fase(a, Fase::sposta);
    return true;
}
void Mondo::arriva(Guardia& a) {                            // la corsa è finita: chi trova lo mette in allarme, e riprende fiato
    a.rotta = 0, a.morale = std::max(a.morale, 55.0f);
    bool qualcuno = false;
    for (Guardia& b : guardie)
        if (&b != &a && b.viva() && !b.allertata && !b.dorme && !capo(b.tipo) && lontano(a.p, b.p) < 6.0f) {
            b.ultimo = a.ultimo, b.allertata = true, b.sospetto = 100, b.da_vista = TIC, qualcuno = true;
            fase(b, Fase::sposta), vai(b, nodo(fuori(a.ultimo)));
        }
    if (qualcuno) suona(Suono::fischietto, a.p), allarme = std::max(allarme, 10 * TIC);
}

// Che cosa gli suggerisce il carattere, prima delle regole comuni. Vero se ha deciso
bool Mondo::reagisce(Guardia& a, bool vede, float d) {
    const Animo q = adesso(a);
    if (vede && !a.in_riparo && si_ripara(a, d)) return true;
    if (a.morale < 24.0f && a.ira == 0 && a.rotta == 0 && a.chi.empty() && a.tipo != Tipo::ufficiale && !a.gamba && fugge(a, vede)) return true;
    // hai le mani occupate, o sei messo male: chi ne ha voglia viene avanti
    const bool scoperto = g.ricarica > 25 || g.intoppo > 0 || g.salute < 30;
    if (scoperto && d < 11.0f && a.da_vista < 4 * TIC && a.da_assalto > 7 * TIC && !a.gamba && q.furia + 0.5f * q.acume > 0.86f && caso_.uno() < q.furia) return assalta(a);
    // troppo vicino per i suoi gusti: torna alla distanza che preferisce
    if (vede && d < 0.5f * distanza_cara(a) && q.prudenza > 0.58f && q.coraggio < 0.7f && caso_.fino(100) < 60 && scegli_posizione(a, false)) return fase(a, Fase::sposta), true;
    if (vede || a.da_vista > 20 * TIC || a.da_vista < 20) return false;
    const float fermo = sa(a, 0), corre = sa(a, 1);
    if (q.acume > 0.6f && a.da_giro > 9 * TIC && !a.gamba && (fermo > 0.30f || a.tempra == Tempra::cacciatore) && prendi_di_lato(a)) return ++gesti[giri], a.da_giro = 0, a.fianco = true, fase(a, Fase::sposta), true;
    if (q.furia > 0.66f && a.da_assalto > 9 * TIC && (a.ira > 0 || caso_.uno() < q.furia) && assalta(a)) return true;
    if ((a.tempra == Tempra::freddo || q.prudenza > 0.70f || std::max(fermo, corre) > 0.42f) && a.da_varco > (a.tempra == Tempra::freddo || a.tempra == Tempra::cauto ? 2 : 12) * TIC && q.furia < 0.7f) return a.da_varco = 0, al_varco(a, static_cast<int>((3.0f + 5.0f * q.disciplina) * TIC));
    return false;
}

// Dove è probabile che sia andato: chi è sveglio non corre dove eri, ma dove stavi andando
void Mondo::prevede(Guardia& a) {
    const float v = std::sqrt(a.corsa.x * a.corsa.x + a.corsa.y * a.corsa.y) * TIC;
    if (v < 0.8f || a.animo.acume < 0.55f) return;
    const auto d = distanze(nodo(a.ultimo), Passo::guardie, 7);
    const float ux = a.corsa.x * TIC / v, uy = a.corsa.y * TIC / v;
    float migliore = 1.5f;
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 2) continue;
        const Punto q = centro(static_cast<int>(n));
        const float lungo = (q.x - a.ultimo.x) * ux + (q.y - a.ultimo.y) * uy, largo = std::abs((q.x - a.ultimo.x) * uy - (q.y - a.ultimo.y) * ux);
        if (const float voto = lungo - 0.8f * largo; voto > migliore) migliore = voto, scelto = static_cast<int>(n);
    }
    if (scelto >= 0) a.ultimo = centro(scelto);
}

// Finito di guardare dove ti ha perso, prova i nascondigli intorno: angoli che da qui non vede
bool Mondo::fruga(Guardia& a) {
    if (a.cerca <= 0) return false;
    --a.cerca;
    const auto d = distanze(nodo(a.p), Passo::guardie, 9);
    const Punto occhi{a.p.x, a.p.y, a.p.z + 0.78f};
    float migliore = -1e9f;
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 3) continue;
        const Punto q = centro(static_cast<int>(n));
        const float voto = (m_.vede(occhi, {q.x, q.y, q.z + 0.4f}) ? 0.0f : 3.0f) - 0.25f * static_cast<float>(d[n]) + caso_.fra(0, 3.0f);
        if (voto > migliore) migliore = voto, scelto = static_cast<int>(n);
    }
    if (scelto < 0) return false;
    vai(a, scelto);
    return ++gesti[frugate], !a.cammino.empty();
}

// Di ronda, chi è sulle spine ogni tanto si volta. Vero finché sta guardando dietro
bool Mondo::si_volta(Guardia& a, std::size_t i) {
    const float vigile = 0.55f * a.animo.occhio + 0.5f * std::min(1.0f, ora.silenzioso + fama.silenzioso) + (a.tempra == Tempra::nervoso ? 0.15f : 0.0f);
    if (vigile < 0.45f || a.tipo == Tipo::mutante) return false;
    const int periodo = static_cast<int>((13.0f - 7.0f * std::min(1.0f, vigile)) * TIC), t = (tempo + static_cast<int>(i) * 97) % periodo;
    if (t == 0) a.verso = a.ang, a.guarda = true;
    if (!a.guarda || t > 78) return a.guarda = false;
    const float meta = t < 48 ? a.verso + PI * 0.92f : a.verso;
    a.ang = giro(a.ang + std::clamp(giro(meta - a.ang), -0.085f, 0.085f));
    return true;
}

}  // namespace officina
