// Le regole degli incarichi. Ognuno si può fare piano, tenendo premuto E, o alla svelta, rompendo: cambia il rumore, e a volte il risultato.
#include "nucleo/incarichi.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/conti.hpp"
#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr const char* NOMI[] = {"nessuno", "radio", "carte", "deposito", "prigioniero", "dispaccio", "centrale", "colture"};
constexpr std::array<Mansione, static_cast<std::size_t>(Incarico::QUANTI)> TAVOLA{{
    {"Nessun incarico", "", "", "", nullptr, nullptr, "", 0, 0},
    {"Far tacere la radio", "Stacca le valvole dell'apparecchio, o fallo a pezzi: si sente gracchiare da lontano.", "Silenzio radio", "Nessuno può chiamare aiuto, e di te si sa la metà.",
     "radio", "radio_muta", "Stacca le valvole", 1, 150},
    {"Le carte nel forziere", "Ascolta gli scatti e aprilo. Un ufficiale ha la combinazione; con l'esplosivo le carte bruciano.", "Pianta in mano", "La pianta è completa, passaggi segreti compresi.",
     "forziere", "forziere_aperto", "Cerca la combinazione", 1, 420},
    {"Far saltare il deposito", "Trova la carica, posala fra le munizioni e allontanati: hai trenta secondi. Anche una granata basta, ma non aspetta.", "Scorte in fumo", "Un uomo su cinque manca all'appello, e nessuno ha granate.",
     "munizionamento", "munizionamento_innescato", "Posa la carica", 1, 105},
    {"Il prigioniero", "Taglia le corde a chi tengono legato quaggiù. Poi se la cava da solo.", "Un amico nei muri", "Ti cura le ferite, e al bivio apre tutte le strade.",
     "prigioniero", "prigioniero_libero", "Taglia le corde", 1, 175},
    {"Il dispaccio", "Lo porta un ufficiale. Se scopre che ci sei e lo lasci fare, lo brucia.", "Ordini falsi", "Gli ufficiali sono altrove: al loro posto, guardie semplici.",
     nullptr, nullptr, "", 1, 0},
    {"Fermare i generatori", "Chiudi il carburante a ogni motore, o spaccalo. Quando tacciono tutti, le porte magnetiche si sganciano.", "Niente corrente", "Le lampade sono quasi tutte spente.",
     "generatore", "generatore_fermo", "Chiudi il carburante", 3, 95},
    {"Distruggere le colture", "Svuota i cilindri, o rompili da lontano: ciò che c'è dentro non va respirato.", "Sonno senza sogni", "I mutanti dormono in piedi, e gli altri sentono la metà.",
     "coltura", "coltura_rotta", "Apri lo scarico", 3, 115},
}};
float lontano(const Punto& a, const Punto& b) { return conti::ipotenusa(a.x - b.x, a.y - b.y); }
bool porta(const std::vector<std::string>& v, const char* che) { return std::find(v.begin(), v.end(), che) != v.end(); }
}  // namespace

const char* nome(Incarico i) { return NOMI[static_cast<std::size_t>(i)]; }
const Mansione& mansione(Incarico i) { return TAVOLA[static_cast<std::size_t>(i)]; }
Incarico incarico_di(const std::string& oggetto) {
    for (std::size_t k = 1; k < TAVOLA.size(); ++k) if (TAVOLA[k].oggetto && oggetto == TAVOLA[k].oggetto) return static_cast<Incarico>(k);
    return Incarico::nessuno;
}
Incarico incarico_di(const Mappa& m) {
    for (const Oggetto& o : m.oggetti) if (const Incarico i = incarico_di(o.tipo); i != Incarico::nessuno) return i;
    return std::any_of(m.posti.begin(), m.posti.end(), [](const Posto& p) { return !p.rinforzo && porta(p.addosso, "dispaccio"); }) ? Incarico::dispaccio : Incarico::nessuno;
}
int posati(const Mappa& m, Incarico i) {
    if (i == Incarico::dispaccio) return static_cast<int>(std::count_if(m.posti.begin(), m.posti.end(), [](const Posto& p) { return !p.rinforzo && porta(p.addosso, "dispaccio"); }));
    return static_cast<int>(std::count_if(m.oggetti.begin(), m.oggetti.end(), [i](const Oggetto& o) { return i != Incarico::nessuno && incarico_di(o.tipo) == i; }));
}

int Impegno::durata() const { return quale == Incarico::carte && combinazione ? TIC : mansione(quale).durata; }

int Mondo::ufficiale_col_dispaccio() const {
    const auto q = std::find_if(guardie.begin(), guardie.end(), [](const Guardia& a) { return a.viva() && porta(a.addosso, "dispaccio"); });
    return q == guardie.end() ? -1 : static_cast<int>(q - guardie.begin());
}

void Mondo::conclude(bool bene, const std::string& perche) {
    Impegno& q = impegno;
    if (!q.in_corso()) return;
    q.stato = bene ? Impegno::fatto : Impegno::mancato, q.quando = tempo, q.di_nascosto = !notato, q.mani = -1, q.gesto = 0;
    if (bene) merita(Merito::incarico, 50);
    suona(bene ? Suono::incarico : Suono::mancato, g.p);
    notizia = perche;
}

// La miccia corre: chi l'ha accesa ha il tempo di andarsene, chi ha tirato una granata molto meno
void Mondo::innesca(std::size_t i, int fra) {
    Cosa& c = cose[i];
    c.aperta = true, c.nome = mansione(Incarico::deposito).finito;
    impegno.innesco = impegno.innesco < 0 ? fra : std::min(impegno.innesco, fra);
}

// Una delle cose da sistemare è sistemata: smontata con calma, oppure rotta
void Mondo::compie(std::size_t i, bool rotta) {
    Cosa& c = cose[i];
    Impegno& q = impegno;
    if (c.tipo != Cosa::lavoro || c.aperta || !q.in_corso() || incarico_di(c.nome) != q.quale) return;
    const Punto p{c.p.x, c.p.y, c.p.z + 0.4f};
    if (q.quale == Incarico::deposito) {
        innesca(i, Impegno::INNESCO), q.carica = false;
        suona(Suono::monta, p), notizia = "La miccia corre: trenta secondi.";
        return;
    }
    c.aperta = true, c.nome = mansione(q.quale).finito, q.spaccati += rotta;
    switch (q.quale) {
        case Incarico::radio: suona(rotta ? Suono::sfrigola : Suono::monta, p); break;
        case Incarico::carte: suona(Suono::cassa, p); break;
        case Incarico::prigioniero: suona(Suono::lama, p, 0.5f); break;
        case Incarico::centrale: suona(rotta ? Suono::crollo : Suono::quadro, p), rumore(p, rotta ? 12.0f : 4.0f); break;
        case Incarico::colture: rotta ? versa(p) : suona(Suono::spruzzo, p); break;
        default: break;
    }
    const char* detto[] = {"", rotta ? "La radio è a pezzi." : "La radio tace.", "Le carte sono tue: piante, passaggi, turni.", "", "\"Vai avanti tu. Di qui in poi la strada la conosco.\"", "", "I generatori sono fermi: è tutto buio, e le porte magnetiche cedono.", "Le colture sono perdute."};
    if (++q.fatti >= q.serve) {
        conclude(true, detto[static_cast<std::size_t>(q.quale)]);
        if (q.quale == Incarico::centrale) corrente = false, sganciata = true;
    } else {
        notizia = std::string(q.quale == Incarico::centrale ? "Generatori fermi" : q.quale == Incarico::colture ? "Cilindri vuoti" : mansione(q.quale).titolo) + ": " + std::to_string(q.fatti) + " su " + std::to_string(q.serve) + ".";
    }
}

void Mondo::lavora(const Comandi& c) {
    Impegno& q = impegno;
    for (std::size_t k = 0; k < botti_.size();) {           // gli scoppi che seguono il primo
        if (--botti_[k].fra > 0) { ++k; continue; }
        const Botto b = botti_[k];
        botti_.erase(botti_.begin() + static_cast<std::ptrdiff_t>(k));
        scoppia(b.p, b.danno, b.raggio, b.suo);
    }
    if (q.quale == Incarico::nessuno) return;
    // ciò che si sente prima di vederlo
    for (std::size_t k = 0; k < cose.size(); ++k) {
        const Cosa& l = cose[k];
        if (l.tipo != Cosa::lavoro || !l.presente || l.aperta || incarico_di(l.nome) != q.quale) continue;
        const int t = tempo + static_cast<int>(k) * 37;
        const Punto p{l.p.x, l.p.y, l.p.z + 0.4f};
        if (q.quale == Incarico::radio && t % 300 == 0) suona(Suono::morse, p, 0.8f);
        else if (q.quale == Incarico::centrale && t % 56 == 0) suona(Suono::motore, p, 0.6f);
        else if (q.quale == Incarico::colture && t % 230 == 0) suona(Suono::gorgoglio, p, 0.6f);
        else if (q.quale == Incarico::prigioniero && t % 520 == 0) suona(Suono::bussa, p, 0.7f);
    }
    // l'amico liberato se ne va quando nessuno lo guarda
    if (q.quale == Incarico::prigioniero && q.stato == Impegno::fatto && tempo - q.quando > 4 * TIC && tempo % 20 == 0)
        for (Cosa& l : cose)
            if (l.tipo == Cosa::lavoro && l.presente && l.aperta && (lontano(l.p, g.p) > 9.0f || !m_.vede(g.occhio(), {l.p.x, l.p.y, l.p.z + 0.6f}))) l.presente = false, l.raggio = 0;
    if (q.innesco >= 0 && q.in_corso()) {
        const auto k = std::find_if(cose.begin(), cose.end(), [](const Cosa& l) { return l.tipo == Cosa::lavoro && l.presente && l.aperta; });
        const Punto p = k == cose.end() ? g.p : Punto{k->p.x, k->p.y, k->p.z + 0.3f};
        if (q.innesco > 0 && q.innesco % (q.innesco > 7 * TIC ? TIC : TIC / 3) == 0) suona(Suono::innesco, p, 1.1f);
        if (q.innesco-- == 0) {
            q.innesco = -1;
            conclude(true, "Il deposito non c'è più.");
            if (k != cose.end()) k->presente = false, k->raggio = 0;
            constexpr float DX[] = {0.9f, -0.7f, 0.2f, -0.4f}, DY[] = {0.3f, 0.8f, -0.9f, -0.5f};
            for (int n = 0; n < 4; ++n) {                   // le casse una dopo l'altra
                const Punto v{p.x + DX[n], p.y + DY[n], p.z + 0.1f};
                if (m_.vede(p, v)) botti_.push_back({v, 9 + 11 * n, 110, 3.4f, 45});
            }
            scoppia(p, 210, 5.0f, 95), rumore(p, 60.0f), allarme = std::max(allarme, 20 * TIC);
        }
    }
    if (q.quale == Incarico::dispaccio && q.in_corso())
        if (const int chi = ufficiale_col_dispaccio(); chi >= 0) {
            Guardia& a = guardie[static_cast<std::size_t>(chi)];
            const bool combatte = a.fase == Fase::mira || a.fase == Fase::spara || a.fase == Fase::ricarica || a.rotta > 0, prima = q.fuoco < Impegno::ACCORTO;
            if (a.allertata) q.fuoco += a.fase == Fase::dolore || a.smarrito > 0 ? 0 : combatte ? 1 : 2;       // sotto tiro fatica a trovare i fiammiferi
            else if (q.fuoco > 0 && tempo % 2 == 0) --q.fuoco;
            if (a.allertata && prima && q.fuoco >= Impegno::ACCORTO) notizia = "L'ufficiale sta bruciando il dispaccio!", suona(Suono::fuoco_vivo, a.p, 0.8f);
            if (q.fuoco >= Impegno::FUOCO) {
                std::erase(a.addosso, "dispaccio");
                grana({a.p.x, a.p.y, a.p.z + 0.7f}, Grana::fumo, 6, 0.01f, {0, 0, 0.6f});
                conclude(false, "Il dispaccio è cenere.");
            }
        }
    // le mani: E tenuto premuto, senza farsi colpire
    const auto v = static_cast<std::size_t>(std::max(0, vicina_));
    const bool lavora_ora = c.usa && q.in_corso() && vicina_ >= 0 && cose[v].tipo == Cosa::lavoro && !cose[v].aperta && g.lama == 0 && g.lancio == 0 && g.da_ferita > 12;
    if (!lavora_ora) {
        if (q.mani < 0) return;
        if (q.gesto > 20) q.d_un_fiato = false;
        if ((q.gesto -= 2) <= 0) q.mani = -1, q.gesto = 0;
        return;
    }
    if (q.quale == Incarico::deposito && !q.carica) {
        if (!usa_prima_) notizia = "Serve una carica: da qualche parte ce n'è una.", suona(Suono::chiusa, g.p, 0.6f);
        return;
    }
    if (q.mani != vicina_) q.mani = vicina_, q.gesto = 0;
    if (++q.gesto % 14 == 1) suona(q.quale == Incarico::carte ? Suono::scasso : Suono::scatto, cose[v].p, 0.6f);
    if (q.gesto % 70 == 0) rumore(cose[v].p, 3.0f);
    if (q.gesto >= q.durata()) q.mani = -1, q.gesto = 0, compie(v, false);
}

// Ciò che è stato fatto al piano di sotto si sente quassù. Si chiama a partita appena preparata, prima del primo tic
void Mondo::frutta(Incarico che) {
    switch (che) {
        case Incarico::radio: muta = true, rinforzi_.clear(); break;
        case Incarico::carte: pianta_trovata = segreti_noti = true; break;
        case Incarico::deposito: {
            int quale = 0;
            std::erase_if(guardie, [&](const Guardia& a) {
                if (capo(a.tipo) || a.dorme || !a.chi.empty() || a.tipo == Tipo::cane || a.chiave() || porta(a.addosso, "dispaccio") || porta(a.addosso, "combinazione") || quale++ % 5 != 2) return false;
                tesori -= static_cast<int>(std::count(a.addosso.begin(), a.addosso.end(), "medaglia"));
                return true;
            });
            for (auto* v : {&guardie, &rinforzi_}) for (Guardia& a : *v) std::erase(a.addosso, "granata");
            break;
        }
        case Incarico::dispaccio:
            for (Guardia& a : guardie)
                if (a.tipo == Tipo::ufficiale && a.chi.empty() && !porta(a.addosso, "dispaccio")) a.tipo = Tipo::guardia, a.vita = a.massima = vita_di(a.tipo, a.grado, false);
            break;
        case Incarico::colture: sordi = true; for (Guardia& a : guardie) if (a.tipo == Tipo::mutante) a.dorme = true; break;
        default: break;                                     // il prigioniero e la corrente li conosce la notte: spedizione.cpp
    }
}

}  // namespace officina
