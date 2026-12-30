// Le guardie: ronda, sospetto, ricerca, scontro. Regole riprese dalle note 022 (ripari e ricariche), 026 (richiami),
// 037 (portata della vista secondo la luce, rumori lungo i varchi) e 038 (sospetto individuale).
#include <algorithm>
#include <cmath>

#include "nucleo/angoli.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr int CARICATORE = 8, RICARICA = 76, POSTI_DI_TIRO = 2;
constexpr float PASSO = 1.5f / TIC, CORSA = 3.1f / TIC;
float lontano(const Punto& a, const Punto& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }
void volta(Guardia& a, float verso, float svelto) { a.ang = giro(a.ang + std::clamp(giro(verso - a.ang), -svelto, svelto)); }
}  // namespace

int Mondo::impegnate() const {
    return static_cast<int>(std::count_if(guardie.begin(), guardie.end(), [](const Guardia& a) { return a.fase == Fase::mira || a.fase == Fase::spara; }));
}

void Mondo::fase(Guardia& a, Fase f, int attesa) { a.fase = f, a.tempo = 0, a.attesa = attesa, a.cammina = false; }

void Mondo::vai(Guardia& a, int n) { a.cammino = cammino(nodo(a.p), n, a.tipo == Tipo::cane ? Passo::cane : Passo::guardie); }

bool Mondo::avanza(Guardia& a, float velocita) {
    velocita *= tratti(a.tipo).svelto * (0.92f + 0.16f * a.animo.furia) * (a.ira > 0 ? 1.12f : 1.0f) * (a.gamba ? 0.55f : 1.0f) * (a.fuga > 0 ? 1.15f : 1.0f) * (a.tipo == Tipo::palombaro ? 1.0f : impaccio(a.p));
    if (a.cammino.empty()) return false;
    const Punto q = centro(a.cammino.back());
    if (const int k = a.cammino.back() / 2; m_.at(k % m_.larghezza(), k / m_.larghezza()).chiusa()) {      // davanti a una porta: la si apre e si aspetta
        Porta& p = porte[static_cast<std::size_t>(porta_di(k))];
        volta(a, std::atan2(q.y - a.p.y, q.x - a.p.x), 0.14f);
        if (a.tipo != Tipo::cane && apribile(p, false)) return apri(p), true;
        a.cammino.clear();
        return false;
    }
    if (a.brucia == 0 && a.tipo != Tipo::mutante && !capo(a.tipo))       // nel fuoco non ci si infila: si cerca un'altra strada, o si aspetta
        for (const Fuoco& f : fuochi)
            if (lontano(q, f.p) < f.raggio + 0.12f && std::abs(q.z - f.p.z) < 0.5f && lontano(a.p, f.p) > f.raggio) return a.cammino.clear(), false;
    if (a.tipo != Tipo::mutante && !linee.empty())         // davanti ai binari si aspetta che il treno passi; chi comanda, se ti ha a due passi, non guarda
        if (const Linea* l = pericolo(q); l && !pericolo(a.p, 0.55f) && !(capo(a.tipo) && lontano(a.p, g.p) < 4.5f)) return volta(a, std::atan2(q.y - a.p.y, q.x - a.p.x), 0.14f), true;
    const float dx = q.x - a.p.x, dy = q.y - a.p.y, d = std::sqrt(dx * dx + dy * dy);
    if (d < velocita * 1.5f) {
        a.cammino.pop_back();
        a.p.z = q.z;
        return true;
    }
    if (a.cammino.size() == 1)             // la meta può essere la cella di un tavolo: ci si ferma al bordo, non ci si entra
        for (const Cosa& c : cose)
            if (c.raggio > 0 && c.presente && std::abs(c.p.z - q.z) < 0.5f && lontano(c.p, q) < c.raggio + 0.2f && lontano(c.p, a.p) < c.raggio + 0.3f) return a.cammino.clear(), false;
    volta(a, std::atan2(dy, dx), 0.14f);
    for (const Guardia& b : guardie)      // non ci si attraversa: chi segue aspetta
        if (&b != &a && b.viva() && std::abs(b.p.z - a.p.z) < 0.5f && lontano(a.p, b.p) < 0.55f && dx * (b.p.x - a.p.x) + dy * (b.p.y - a.p.y) > 0) {
            if (a.tempo % 50 == 49) a.cammino.clear();
            return true;
        }
    if (lontano(a.p, g.p) < 0.5f && std::abs(a.p.z - g.p.z) < 0.5f) return true;
    a.p.x += dx / d * velocita, a.p.y += dy / d * velocita;
    const float s = m_.appoggio(static_cast<int>(a.p.x), static_cast<int>(a.p.y), a.p.z, 0.35f);
    if (s > -999.0f) a.p.z += (s - a.p.z) * 0.3f;
    const float prima = a.passo;
    a.passo += velocita, a.cammina = true;
    if (std::floor(prima / 0.9f) != std::floor(a.passo / 0.9f)) suona(Suono::passo_nemico, a.p, (velocita > PASSO * 1.5f ? 0.8f : 0.4f) * (a.tempra == Tempra::cacciatore ? 0.45f : 1.0f));      // chi caccia mette i piedi piano
    return true;
}

void Mondo::rumore(const Punto& dove, float portata) {
    const Punto p = fuori(dove);                            // la leva sta nel muro: il rumore nasce da chi la tira, e lì si va a vedere
    const float arriva = (sordi ? 0.5f * portata : portata) * (1.0f - 0.75f * fragore(p));       // sotto il treno non si sente quasi niente
    const auto d = distanze(nodo(p), Passo::suono, static_cast<int>(arriva));
    for (Guardia& a : guardie) {
        if (!a.viva() || a.dorme) continue;
        const int quanto = d[static_cast<std::size_t>(nodo(a.p))];
        if (quanto < 0 || static_cast<float>(quanto) > arriva * (0.7f + 0.6f * a.animo.occhio) * sensi(a.turno.fa).udito) continue;      // chi è svogliato lascia correre, chi dorme non sente
        if (a.allertata) { if (a.da_vista > 40) a.ultimo = p; continue; }
        a.ultimo = p;
        if (portata >= 25.0f && quanto < 9) {
            allerta(a, false);
        } else if (a.fase == Fase::ronda || a.fase == Fase::indaga) {
            a.sospetto = std::max(a.sospetto, portata >= 25.0f ? 80.0f : 55.0f);
            if (a.fase == Fase::ronda) fase(a, Fase::sospetto, 30 + caso_.fino(25));
            else a.cammino.clear();
        }
    }
}

void Mondo::allerta(Guardia& a, bool chiama) {
    if (a.allertata) return;
    if (std::none_of(guardie.begin(), guardie.end(), [](const Guardia& b) { return b.viva() && b.allertata; })) ++allarmi;
    a.allertata = notato = true, a.sospetto = 100;
    allarme = std::max(allarme, 10 * TIC);
    a.dorme = false;
    if (capo(a.tipo)) {                                     // si presenta: un momento per capire chi si ha davanti
        fase(a, Fase::sospetto, 58), suona(Suono::ordine, a.p, 1.4f);
        return;
    }
    fase(a, Fase::mira, 38 + tratti(a.tipo).mira + static_cast<int>(16.0f * (0.5f - a.animo.mano)) + caso_.fino(18));          // il primo colpo lascia il tempo di reagire
    if (!chiama || (a.tempra == Tempra::cacciatore && a.tipo != Tipo::cane && a.squadra >= 0 && lontano(a.p, g.p) > 4.0f)) return;       // chi caccia da solo non avvisa
    suona(a.tipo == Tipo::cane ? Suono::abbaio : Suono::fischietto, a.p);
    const auto d = distanze(nodo(a.p), Passo::suono, 15);
    for (Guardia& b : guardie)
        if (const int q = d[static_cast<std::size_t>(nodo(b.p))]; &b != &a && b.viva() && !b.allertata && !b.dorme && !capo(b.tipo) && q >= 0 && static_cast<float>(q) < 15.0f * (0.5f + 0.5f * sensi(b.turno.fa).udito)) {
            b.ultimo = a.ultimo, b.allertata = true, b.sospetto = 100;
            fase(b, Fase::sposta);
            vai(b, nodo(fuori(a.ultimo)));
        }
}

void Mondo::colpisci(Guardia& a, int danno, const Punto& da, Parte parte, int sorpresa, bool zitto) {
    const bool testa = parte == Parte::testa, cane = a.tipo == Tipo::cane;
    const bool sorpreso = !a.allertata && !a.dorme, mio = causa_ != Causa::altrui;
    if (!a.allertata) danno = mio ? g.doti.piu(Vantaggio::agguato, danno * sorpresa) : danno * sorpresa;      // chi non se l'aspetta cade prima
    if (mio && g.doti[Vantaggio::clinico] && a.studiato >= Guardia::CAPITO) danno = danno * 5 / 4;
    if (capo(a.tipo)) danno = incassa(a, danno, da, parte);
    a.vita -= danno;
    a.ultimo = da;
    if (!zitto && !capo(a.tipo)) {                          // il colpo sposta: di più chi pesa poco, e chi cade
        const float l = std::max(0.1f, lontano(da, a.p)), forte = static_cast<float>(std::min(danno, 140)) * 0.00055f * (cane ? 1.5f : a.tipo == Tipo::mutante ? 0.7f : 1.0f) * (a.vita <= 0 ? 1.7f : 1.0f);
        a.spinta.x += (a.p.x - da.x) / l * forte, a.spinta.y += (a.p.y - da.y) / l * forte;
    }
    if (a.vita <= 0) {
        if (mio && !a.allertata && a.turno.fa != Faccenda::nessuna) ++g.occupati, g.nel_sonno += a.turno.fa == Faccenda::dorme && !cane;
        g.falene += mio && !a.allertata && (a.turno.fa == Faccenda::riaccende || a.turno.va == Faccenda::riaccende);
        if (!a_letto(a)) a.turno.fa = Faccenda::nessuna; else a.spinta = {};       // chi dormiva resta dov'è, e sembra che dorma ancora
        a.turno.va = Faccenda::nessuna, a.turno.alza = a.turno.saluta = 0;
        fase(a, Fase::morto);
        a.bocconi = std::cos(std::atan2(da.y - a.p.y, da.x - a.p.x) - a.ang) < -0.1f || (!testa && tempo % 4 == 0);
        a.cammino.clear();
        if (!zitto) suona(cane ? Suono::guaito : Suono::morte_nemico, a.p);
        if (!zitto && !testa) rumore(a.p, 6.0f);             // chi cade grida, a meno di un colpo alla testa o di una lama alle spalle
        ++g.abbattuti, vanta(a, testa, sorpreso, zitto, lontano(da, a.p));
        if (a.tipo == Tipo::ufficiale) scomponi(a.squadra);
        if (!a.chi.empty()) notizia = a.chi + (capo(a.tipo) ? " è a terra. Il montacarichi è libero." : " non tornerà."), g.punti += capo(a.tipo) ? 5000 : 1500;
        if (testa) ++g.alla_testa;
        const float z = m_.appoggio(static_cast<int>(a.p.x), static_cast<int>(a.p.y), a.p.z, 0.35f);
        if (z > -999.0f) a.p.z = z;
        if (g.arma().ha(Tratto::recupero)) g.arma().colpi = std::max(g.arma().colpi, std::min(g.mia().caricatore, g.arma().colpi + 3));
        lutto(a);
        bottino(a);
        return;
    }
    const bool nuova = !a.allertata;
    if (nuova) allerta(a, true);
    if (capo(a.tipo)) {                                     // non si ferma per un colpo, ma per tanti di fila sì
        a.barcolla += danno;
        if (a.barcolla * 7 >= a.massima && a.calma < 5 * TIC && a.fase != Fase::dolore) a.barcolla = 0, a.calma += 2 * TIC, a.cammino.clear(), fase(a, Fase::dolore, 30), suona(Suono::dolore_nemico, a.p, 1.3f);
        return;
    }
    const Tratti& t = tratti(a.tipo);
    a.pressione = std::min(100.0f, a.pressione + static_cast<float>(danno) * t.saldo);
    if (t.saldo > 0) a.morale = std::max(0.0f, a.morale - static_cast<float>(danno) * 0.5f * (1.2f - a.animo.coraggio));
    if (parte == Parte::gamba && !a.gamba) a.gamba = true;
    if (parte == Parte::braccio && a.braccio < 2) {         // un colpo forte, o il secondo, e l'arma cade
        if (danno >= 30 || a.braccio == 1) disarma(a);
        else a.braccio = 1;
    }
    // ognuno incassa a modo suo: il mutante quasi non si ferma
    if (testa || a.braccio == 2 || caso_.fino(100) < static_cast<int>(static_cast<float>(t.piega) * (1.3f - 0.6f * a.animo.coraggio)) + (danno >= 20 ? 40 : 0)) {
        fase(a, Fase::dolore, 14 + caso_.fino(8) + (parte == Parte::gamba ? 10 : 0));
        a.cammino.clear(), a.cieco = a.fianco = false;
        suona(cane ? Suono::guaito : Suono::dolore_nemico, a.p);
    }
}

void Mondo::sparo_nemico(Guardia& a) {
    a.da_sparo = 0, --a.colpi;
    suona(Suono::sparo_nemico, a.p);
    const Punto o{a.p.x + std::cos(a.ang) * 0.3f, a.p.y + std::sin(a.ang) * 0.3f, a.p.z + 0.62f};
    grani.push_back({{o.x, o.y, o.z}, {-std::sin(a.ang) * 0.020f + vista_.fra(-0.004f, 0.004f), std::cos(a.ang) * 0.020f + vista_.fra(-0.004f, 0.004f), vista_.fra(0.010f, 0.020f)}, Grana::bossolo, 300, 300, Materia::ferro, 0});
    if (a.colpi % 3 == 0) grana({o.x + std::cos(a.ang) * 0.2f, o.y + std::sin(a.ang) * 0.2f, o.z + 0.05f}, Grana::fumo, 1, 0.006f, {std::cos(a.ang), std::sin(a.ang), 0.8f});
    const Punto meta = a.cieco ? a.ultimo : g.p;            // chi copre tira dove ha visto l'ultima volta
    const float alto = g.basso ? 0.46f : 0.82f, d = std::max(0.3f, lontano(o, meta));
    const float vel = std::sqrt(g.vx * g.vx + g.vy * g.vy) * TIC;
    const float cono = (0.040f + 0.0012f * d) * (1.25f - 0.5f * a.animo.mano) + 0.011f * vel + 0.03f * (1.0f - visto()) + (a.ira > 0 ? 0.02f : 0.0f) + (a.braccio ? 0.045f : 0.0f) + 0.0009f * a.pressione + (a.cieco ? 0.03f : 0.0f);
    const float r = cono * std::sqrt(caso_.uno()), k = caso_.fra(0, 2 * PI);
    const float ang = std::atan2(meta.y - o.y, meta.x - o.x) + r * std::cos(k);
    const float alzo = (meta.z + alto * 0.62f - o.z) / d + r * std::sin(k), n = std::sqrt(1.0f + alzo * alzo);
    const Punto dir{std::cos(ang) / n, std::sin(ang) / n, alzo / n};
    const Colpito muro = m_.raggio(o, dir, 50.0f);
    const float piano = 1.0f / n, ex = g.p.x - o.x, ey = g.p.y - o.y, t = (ex * dir.x + ey * dir.y) / (piano * piano);
    const float z = o.z + dir.z * t - g.p.z, fuori = std::abs(ex * dir.y - ey * dir.x) / piano;
    const bool arriva = t > 0 && (!muro.preso || muro.t > t);
    const bool preso = arriva && fuori < 0.22f && z > 0 && z < alto;
    const float fine = preso ? t - 0.3f : muro.preso ? muro.t : 50.0f;
    traccianti.push_back({o, {o.x + dir.x * fine, o.y + dir.y * fine, o.z + dir.z * fine}, 4, true});
    const int danno = tratti(a.tipo).danno + caso_.fino(7);
    const float resta = attraversa(o, dir, preso ? t : muro.preso ? muro.t : 50.0f, danno);      // un arredo di mezzo ne ferma una parte
    if (preso) ferisci(std::max(1, static_cast<int>(static_cast<float>(danno) * resta)), a.p, colpa_di(a.tipo));
    else if (muro.preso) impatto(muro, dir), causa_ = Causa::altrui, logora(muro, danno);
    if (!preso && arriva && fuori < 0.8f && z > -0.2f && z < 1.2f) suona(Suono::sfiora, g.p, 0.5f);
}

// Cerca un posto a pochi passi: al riparo dal giocatore, oppure con una linea di tiro da un angolo diverso
bool Mondo::scegli_posizione(Guardia& a, bool riparo) {
    const auto d = distanze(nodo(a.p), Passo::guardie, 9);
    const Punto occhio = g.occhio();
    const float cara = distanza_cara(a), sparsi = sa(a, 4);
    float migliore = -1e9f;
    int scelto = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 2 || d[n] > 9) continue;
        const Punto q = centro(static_cast<int>(n));
        const float dg = lontano(q, g.p);
        if (dg < 2.0f || dg > 15.0f) continue;
        bool preso = false;
        for (const Guardia& b : guardie) preso = preso || (&b != &a && b.viva() && (nodo(b.p) == static_cast<int>(n) || (!b.cammino.empty() && b.cammino.front() == static_cast<int>(n))));
        if (preso) continue;
        const bool coperto = !m_.vede(occhio, {q.x, q.y, q.z + 0.55f});
        if (riparo != coperto) continue;
        float voto = -0.6f * static_cast<float>(d[n]) + caso_.fra(0, 2.0f);
        if (sparsi > 0.2f) for (const Guardia& b : guardie) if (&b != &a && b.viva() && lontano(b.p, q) < 3.2f) voto -= 3.0f * sparsi;      // sa che tiri granate
        if (a.animo.acume > 0.45f) for (const Cosa& c : cose) if (c.tipo == Cosa::barile && c.presente && lontano(c.p, q) < 2.6f) voto -= 2.5f;
        if (!riparo) {
            voto -= 0.35f * std::abs(dg - cara);
            const float mio = std::atan2(q.y - g.p.y, q.x - g.p.x);
            for (const Guardia& b : guardie)
                if (&b != &a && b.viva() && b.allertata) voto += 0.9f * std::min(1.2f, std::abs(giro(mio - std::atan2(b.p.y - g.p.y, b.p.x - g.p.x))));
        }
        if (voto > migliore) migliore = voto, scelto = static_cast<int>(n);
    }
    if (scelto < 0) return false;
    vai(a, scelto);
    a.in_riparo = riparo;
    return !a.cammino.empty();
}

void Mondo::guardia(std::size_t i) {
    Guardia& a = guardie[i];
    ++a.tempo, ++a.da_sparo, ++a.da_vista;
    if (!a.viva() || a.dorme) return;
    a.cammina = false;
    if (Turno& t = a.turno; t.fa != Faccenda::nessuna || t.va != Faccenda::nessuna)
        if (a.fase != Fase::ronda || a.allertata || a.scansa > 0 || a.brucia > 0) smette(a);
    if (a.brucia > 0) a.turno.alza = 0;
    if (a.turno.alza > 0) { --a.turno.alza, --a.tempo; return; }        // si tira su, e intanto non può fare altro
    a.pressione = std::max(0.0f, a.pressione - 0.45f);
    ++a.da_ordine;
    if (a.smarrito > 0) --a.smarrito;
    if (a.fuga > 0) --a.fuga;
    if (a.ira > 0) --a.ira;
    if (a.abbagliato > 0) --a.abbagliato;
    if (a.brucia > 0 && arde(a)) return;
    if (a.investito > 0) --a.investito;
    if (a.scansa > 0) {                                     // prima via dai binari, poi il resto
        --a.scansa;
        if (a.cammino.empty() || a.fase == Fase::dolore) a.scansa = 0;
        else { avanza(a, CORSA); return; }
    }
    ++a.da_assalto, ++a.da_giro, ++a.da_varco;
    a.morale += (45.0f + 45.0f * a.animo.coraggio - a.morale) * 0.0006f;      // si riprende in una mezza minuta
    const float giu_la_testa = a.ira > 0 ? 101.0f : 35.0f + 50.0f * a.animo.coraggio;

    // --- vista
    const Punto occhi{a.p.x, a.p.y, a.p.z + 0.78f}, suo = g.occhio();
    const float d = lontano(a.p, g.p), verso = std::atan2(g.p.y - a.p.y, g.p.x - a.p.x), scarto = std::abs(giro(verso - a.ang));
    float portata;
    if (g.da_sparo < 35 && !g.arma().muta()) portata = 30.0f;            // la vampata si vede da ovunque
    else {
        const float e = visto() * 3.0f;      // 5, 8, 13 e 21 caselle da buio pieno a luce piena; 3, 5, 8 e 13 abbassati
        const float su[] = {5, 8, 13, 21, 21}, giu[] = {3, 5, 8, 13, 13};
        const int k = std::clamp(static_cast<int>(e), 0, 3);
        const float f = std::clamp(e - static_cast<float>(k), 0.0f, 1.0f);
        portata = g.basso ? giu[k] + (giu[k + 1] - giu[k]) * f : su[k] + (su[k + 1] - su[k]) * f;
        if (g.vx * g.vx + g.vy * g.vy > 0.0004f) portata += 2.0f;
        if (g.da_sparo < 20) portata += 3.0f;                // col silenziatore resta solo il gesto
    }
    if (a.allertata) portata = std::max(portata, 24.0f);
    const Sensi& come = sensi(a.allertata ? Faccenda::nessuna : a.turno.fa);       // chi ha la testa altrove vede meno
    portata *= come.vista;
    const bool vede = esito == Esito::in_corso && a.abbagliato == 0 && d < portata && (scarto < (a.allertata ? 1.9f : 1.15f * come.angolo) || d < (a.allertata ? 0.9f : 0.5f)) && m_.vede(occhi, suo) && !in_mezzo(occhi, suo);
    if (vede) {
        a.da_vista = 0, a.ultimo = g.p, a.corsa = {g.vx, g.vy, 0}, a.previsto = false, a.conosce = a.conosce || a.allertata;
        if (!a.allertata) {
            a.sospetto += (0.45f + 3.2f * (1.0f - d / portata) + (d < 2.5f ? 3.0f : 0.0f)) * (0.7f + 0.6f * a.animo.occhio);      // da un secondo e mezzo, lontano e al buio, a un quarto, sotto il naso
            if (a.sospetto >= 100.0f) allerta(a, true);
            else if (a.sospetto >= 40.0f && a.fase == Fase::ronda) fase(a, Fase::sospetto, 45);
        }
    } else if (!a.allertata && a.sospetto > 0) {
        a.sospetto -= 0.12f;
    }

    if (!vede && a.allertata && !a.previsto && a.da_vista == 25 && !capo(a.tipo)) a.previsto = true, a.cerca = static_cast<int>(0.4f + 2.2f * a.animo.disciplina + 3.4f * a.animo.acume), prevede(a);
    if (a.tipo == Tipo::cane) return cane(a, vede, d);
    if (capo(a.tipo)) return sfascia_davanti(a), capo_agisce(a, vede, d);
    if (!a.allertata && a.tempo % 10 == static_cast<int>(i) % 10) scorge(a, i);
    // una granata a portata: chi ha la testa a posto scappa, dopo il tempo di accorgersene
    if (a.fuga == 0 && a.tipo != Tipo::mutante && a.fase != Fase::dolore)
        for (const Bomba& b : bombe)
            if (b.da > 16 + static_cast<int>(i) * 7 % 18 && lontano(a.p, b.p) < 3.4f && m_.vede(occhi, {b.p.x, b.p.y, b.p.z + 0.08f})) { scappa(a, b.p); break; }
    if (a.fuga == 0 && a.tipo != Tipo::mutante && a.fase != Fase::dolore)
        for (const Fuoco& f : fuochi)
            if (lontano(a.p, f.p) < f.raggio + 0.45f && std::abs(a.p.z - f.p.z) < 0.5f) { scappa(a, f.p); break; }
    if (a.tipo == Tipo::ufficiale && a.allertata) comanda(a);

    auto decidi = [&] {
        a.cieco = false;
        if (a.colpi <= 0) {                                 // a secco, o senza più l'arma in mano: al riparo, e chi l'ha persa tira fuori la pistola
            if (!a.in_riparo && a.tipo != Tipo::mutante && a.ira == 0 && scegli_posizione(a, true)) fase(a, Fase::sposta);
            else fase(a, Fase::ricarica, a.braccio == 2 ? 5 * TIC : RICARICA);
            return;
        }
        if (a.tipo == Tipo::mutante) {                      // avanza e basta: né ripari né ordini
            if (vede && d < 8.0f && impegnate() < POSTI_DI_TIRO + 1 && caso_.fino(100) < 65) return fase(a, Fase::mira, 14 + caso_.fino(12));
            if (a.da_vista < 14 * TIC && d > 1.6f) {
                vai(a, nodo(fuori(vede ? g.p : a.ultimo)));
                if (!a.cammino.empty()) return fase(a, Fase::sposta);
            }
        }
        if (a.varco > 0 && !vede) { const int quanto = a.varco; a.varco = 0, a.fianco = false; return fase(a, Fase::agguato, quanto); }
        a.varco = 0;
        if (a.tipo != Tipo::mutante && a.pressione >= giu_la_testa) {
            if (!a.in_riparo && scegli_posizione(a, true)) return fase(a, Fase::sposta);
            if (a.in_riparo) return fase(a, Fase::sospetto, 24);          // resta giù finché gli fischiano i colpi intorno
        }
        // chi ha una granata in tasca e davanti qualcuno che si nasconde ci pensa prima di correre o di appostarsi: più è acuto, più spesso
        if (!vede && a.da_vista < 8 * TIC && std::find(a.addosso.begin(), a.addosso.end(), "granata") != a.addosso.end() && caso_.uno() < 0.25f + 0.6f * a.animo.acume && tira_granata(a)) return;
        if (a.tipo != Tipo::mutante && reagisce(a, vede, d)) return;
        if (a.smarrito > 0 && !a.in_riparo && caso_.fino(100) < 55 && scegli_posizione(a, true)) return fase(a, Fase::sposta);
        a.in_riparo = false;
        if (a.compito == Compito::aggira) {
            a.compito = Compito::libero;
            if (caso_.uno() < 0.35f + 0.8f * a.animo.disciplina && prendi_di_lato(a)) { a.fianco = true; return fase(a, Fase::sposta); }
        }
        if (!vede && (a.animo.acume > 0.25f || ora.appostato > 0.5f) && tira_granata(a)) return;
        if (a.compito == Compito::copre && !vede && a.da_vista < 8 * TIC && m_.vede(occhi, {a.ultimo.x, a.ultimo.y, a.ultimo.z + 0.6f})) { a.cieco = true; return fase(a, Fase::mira, 16 + caso_.fino(14)); }
        if (vede && impegnate() < POSTI_DI_TIRO && caso_.fino(100) < 80) return fase(a, Fase::mira, 24 + tratti(a.tipo).mira + (a.tempra == Tempra::freddo ? 10 : a.tempra == Tempra::nervoso ? -6 : 0) + caso_.fino(18));
        if (vede && scegli_posizione(a, false)) return fase(a, Fase::sposta);
        const int tenace = static_cast<int>((8.0f + 6.0f * (a.animo.disciplina + a.animo.acume)) * TIC);
        if (!vede && a.da_vista > 30 && a.da_vista < tenace && lontano(a.p, a.ultimo) < 1.4f && fruga(a)) return fase(a, Fase::sposta);      // qui non c'è: si guarda dietro gli angoli vicini
        if (!vede && a.da_vista < tenace) {
            vai(a, nodo(fuori(a.ultimo)));
            if (!a.cammino.empty()) return fase(a, Fase::sposta);
        }
        if (a.da_vista >= tenace) {
            a.allertata = false, a.sospetto = 60, a.cerca = static_cast<int>(1.0f + 2.5f * (a.animo.disciplina + a.animo.acume) - 1.5f);
            return fase(a, Fase::indaga);
        }
        fase(a, Fase::sospetto, 30);
    };

    switch (a.fase) {
        case Fase::ronda:
            if (a.allertata) { decidi(); break; }
            if (vive_la_notte(a, i) || si_volta(a, i)) break;
            if (a.ronda.empty()) {
                if (a.tempo % 210 == 0) a.sospetto = std::max(0.0f, a.sospetto - 10.0f);
                a.ang = giro(a.ang + (0.002f + 0.008f * a.animo.occhio) * std::sin(static_cast<float>(a.tempo) * 0.012f));
            } else if (a.cammino.empty()) {
                if (a.tempo > (a.tempra == Tempra::svogliato ? 260 : 90) + static_cast<int>(i) * 13 % 80) {
                    a.tappa = (a.tappa + 1) % a.ronda.size();
                    a.turno.giri += a.tappa == 0;
                    vai(a, nodo(fuori(a.ronda[a.tappa])));
                    a.tempo = 0;
                }
            } else {
                avanza(a, PASSO);
                if (a.cammino.empty()) a.tempo = 0;
            }
            break;
        case Fase::sospetto:
            volta(a, std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x), 0.07f);
            if (a.tempo >= a.attesa) {
                if (a.allertata) { decidi(); break; }
                vai(a, nodo(fuori(a.ultimo)));
                fase(a, Fase::indaga);
            }
            break;
        case Fase::indaga:
            if (a.cammino.empty() && a.tempo < 2) vai(a, nodo(fuori(a.ultimo)));
            if (!a.cammino.empty()) {
                avanza(a, PASSO * 1.35f);
                a.attesa = a.tempo;
            } else {
                a.ang = giro(a.ang + 0.03f * std::sin(static_cast<float>(a.tempo - a.attesa) * 0.045f));
                if (a.tempo - a.attesa > 100 && a.cerca > 0 && fruga(a)) break;
                if (a.tempo - a.attesa > 150) a.sospetto = 0, a.cerca = 0, fase(a, Fase::ronda);
            }
            break;
        case Fase::sposta:
            if (a.rotta > 0) {                              // scappa: non spara e non si ferma
                if (--a.rotta == 0 || a.cammino.empty()) { arriva(a), decidi(); break; }
                avanza(a, CORSA * 1.12f);
                break;
            }
            if (a.cammino.empty()) { a.assalto = 0, decidi(); break; }
            if (a.assalto > 0) {                            // addosso, finché non ti ha davanti
                --a.assalto;
                if (vede && a.tempo % 12 == 0) vai(a, nodo(fuori(g.p)));
                avanza(a, CORSA * 1.08f);
                if (vede && (d < 3.4f || a.assalto == 0) && impegnate() < POSTI_DI_TIRO + 1) a.assalto = 0, a.cammino.clear(), fase(a, Fase::mira, 12 + caso_.fino(10));
                break;
            }
            avanza(a, !vede && a.animo.prudenza > 0.7f && a.da_vista > 60 && !a.in_riparo ? CORSA * 0.62f : CORSA);      // chi è cauto non corre incontro a un angolo
            if (a.cammino.empty()) a.fianco = false;
            if (vede && !a.in_riparo && !a.fianco && a.fuga == 0 && a.tempo > 45 && a.tempo % 20 == 0 && impegnate() < POSTI_DI_TIRO && caso_.fino(100) < 55) a.cammino.clear(), fase(a, Fase::mira, 22 + caso_.fino(12));
            break;
        case Fase::mira:
            volta(a, a.cieco ? std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x) : verso, 0.11f);
            if (vede) a.cieco = false;
            if ((!vede && !a.cieco && a.tempo > 12) || (a.pressione >= giu_la_testa && a.tempo % 8 == 7)) { decidi(); break; }
            if (a.tempo >= a.attesa) a.raffica = std::max(1, tratti(a.tipo).raffica + caso_.fino(2) + (a.cieco ? 2 : 0) + (a.tempra == Tempra::nervoso || a.ira > 0 ? 2 : a.tempra == Tempra::freddo ? -1 : 0)), fase(a, Fase::spara);
            break;
        case Fase::spara:
            if (!a.cieco) volta(a, verso, 0.04f);
            if (a.tempo % 10 == 1) {
                if (a.raffica <= 0 || a.colpi <= 0 || a.pressione >= giu_la_testa + 25.0f) {
                    if (a.colpi > 0 && a.tipo != Tipo::mutante && a.ira == 0 && caso_.fino(100) < 30 + static_cast<int>(50.0f * a.animo.prudenza) && scegli_posizione(a, caso_.fino(100) < 10 + static_cast<int>(60.0f * a.animo.prudenza))) fase(a, Fase::sposta);
                    else decidi();
                    break;
                }
                --a.raffica;
                sparo_nemico(a);
            }
            break;
        case Fase::ricarica:
            if (a.tempo < a.attesa) break;
            a.colpi = CARICATORE;
            if (a.braccio == 2) a.braccio = 1, a.colpi = 5, a.arma = {Modello::pistola, Rarita::comune, {}, {}, 3};      // la pistola di riserva
            a.in_riparo = false, decidi();
            break;
        case Fase::dolore:
            if (a.tempo >= a.attesa) decidi();
            break;
        case Fase::lancia:
            volta(a, std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x), 0.14f);
            if (a.tempo >= a.attesa) {
                const float lungo = std::max(0.5f, lontano(a.p, a.ultimo) * 0.88f), volo = (0.55f + 0.07f * lungo) * TIC, v = lungo / volo;
                const Punto o{a.p.x + std::cos(a.ang) * 0.25f, a.p.y + std::sin(a.ang) * 0.25f, a.p.z + 0.85f};
                const float verso_ultimo = std::atan2(a.ultimo.y - o.y, a.ultimo.x - o.x) + caso_.fra(-0.06f, 0.06f);
                lancia(o, {std::cos(verso_ultimo) * v, std::sin(verso_ultimo) * v, (a.ultimo.z - o.z) / volo + 4.5f / (TIC * TIC) * volo}, true);
                if (const auto q = std::find(a.addosso.begin(), a.addosso.end(), "granata"); q != a.addosso.end()) a.addosso.erase(q);
                decidi();
            }
            break;
        case Fase::agguato:                                 // l'arma puntata dove sei sparito
            volta(a, std::atan2(a.ultimo.y - a.p.y, a.ultimo.x - a.p.x), 0.10f);
            if (vede && impegnate() < POSTI_DI_TIRO + 1) { fase(a, Fase::mira, 10 + caso_.fino(8) + static_cast<int>(14.0f * (0.6f - a.animo.mano))); break; }
            if (a.tempo >= a.attesa || a.pressione >= giu_la_testa || (vede && a.tempo % 30 == 29)) decidi();
            break;
        case Fase::morto: break;
    }
}

}  // namespace officina
