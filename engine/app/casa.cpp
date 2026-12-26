#include "casa.hpp"

#include <algorithm>

#include "nucleo/fogge.hpp"
#include "scena.hpp"

namespace officina {
namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
std::string migliaia(std::int64_t v) {
    std::string s = std::to_string(v);
    for (int k = static_cast<int>(s.size()) - 3; k > 0; k -= 3) s.insert(static_cast<std::size_t>(k), ".");
    return s;
}
std::string intero(const Arma& a) { return nome(a) + (epiteto(a).empty() ? "" : " " + epiteto(a)); }
}  // namespace

std::string data_scritta(int d) {
    constexpr const char* M[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    return std::to_string(d % 100) + " " + M[std::clamp(d / 100 % 100, 1, 12) - 1] + " " + std::to_string(d / 10000);
}
std::vector<Arma> da_tiro(const Carriera& c) {
    std::vector<Arma> v;
    for (const Arma& a : c.casa.rastrelliera) if (Tiro::adatta(a)) v.push_back(a);
    for (int k = 1; k <= MODELLI; ++k) if (const Arma a{static_cast<Modello>(k), Rarita::comune, {}, {}, 0}; Tiro::adatta(a)) v.push_back(a);
    return v;
}

// ------------------------------------------------------------------------------------------------ le scelte

void Pannello::apri(Che c, int quale) { che = c, voce = quale, riga = 0, destra = sicuro = false, prova = 0, detto.clear(); }
std::vector<Pannello::Partenza> Pannello::partenze() const {
    std::vector<Partenza> v;
    if (aperta) v.push_back(p_continua);
    v.insert(v.end(), {p_parti, p_rigore, p_seme, p_giorno});
    return v;
}
int Pannello::voci(const Carriera& c) const {
    switch (che) {
        case partenza: return static_cast<int>(partenze().size());
        case lavori: return STANZE + 1;
        case rastrelliera: case banco: return static_cast<int>(c.casa.rastrelliera.size());
        case poligono: return static_cast<int>(da_tiro(c).size());
        case radio: return static_cast<int>(bacheca(c).size());
        case dispensa: return PACCHI;
        default: return 0;
    }
}
int Pannello::righe(const Carriera& c) const {
    if (che == lavori) return voce == STANZE ? 3 + ANGOLI : c.casa.gradi[static_cast<std::size_t>(voce)] ? 4 : 1;
    if (che == banco && !c.casa.rastrelliera.empty()) return 2 + static_cast<int>(c.casa.cassetto.size());
    return 0;
}

Pannello::Esito Pannello::tasto(Tasto t, Carriera& c) {
    if (che == nessuno) return niente;
    if (che == rientro) { if (t == su || t == giu || t == sx || t == dx) return niente; che = nessuno; return chiuso; }
    auto chiede = [&](const std::string& s) { sicuro = true, detto = s; return scatto; };
    if (t == indietro) {
        if (destra) { destra = sicuro = false, detto.clear(); return scatto; }
        che = nessuno;
        return chiuso;
    }
    const int n = voci(c), m = righe(c);
    if (t == passa) { if (!m) return niente; destra = !destra, riga = std::clamp(riga, 0, m - 1), sicuro = false, detto.clear(); return scatto; }
    if (t == su || t == giu) {
        const int d = t == su ? -1 : 1;
        if (destra && m) riga = (riga + d + m) % m;
        else if (n) voce = (voce + d + n) % n, riga = 0;
        else return niente;
        if (che == lavori && voce == STANZE && riga >= 3) prova = c.casa.angoli[static_cast<std::size_t>(riga - 3)];
        sicuro = false, detto.clear();
        return scatto;
    }
    if (!n) return negato;
    voce = std::clamp(voce, 0, n - 1), riga = m ? std::clamp(riga, 0, m - 1) : 0;
    const auto k = static_cast<std::size_t>(voce);
    Rifugio& r = c.casa;
    switch (che) {
        case partenza: {
            const Partenza p = partenze()[k];
            if (t == sx || t == dx) {
                const int d = t == sx ? -1 : 1;
                sicuro = false;
                if (p == p_rigore) return rigore = std::clamp(rigore + d, 0, c.aperti() - 1), scatto;
                if (p == p_seme) return seme = std::clamp(seme + d, 0, 999999999), scatto;
                return niente;
            }
            if (t != conferma) return niente;
            if (p == p_continua) return continua;
            if (p != p_parti && p != p_giorno) return niente;
            if (aperta && preziosa && !sicuro) return chiede("Perdi la notte cominciata: INVIO per partire lo stesso.");
            return p == p_parti ? parte : giorno;
        }
        case lavori: {
            if (!destra) { if (t == dx || t == conferma) return destra = true, riga = 0, scatto; return niente; }
            const auto s = static_cast<Stanza>(voce);
            Tinteggio& q = r.stile[k];
            const bool sala = voce == STANZE;
            const int cosa = sala ? riga + 1 : riga;        // 0 i lavori, 1 il muro, 2 il pavimento, 3 la luce, poi gli angoli
            if (cosa == 0) {
                if (t != conferma) return t == sx ? (destra = false, scatto) : niente;
                if (!costo(c, s)) { detto = "Qui non c'è altro da fare."; return negato; }
                if (!costruisci(c, s)) { detto = "Mancano " + migliaia(costo(c, s) - r.marchi) + " marchi."; return negato; }
                rifai = true, detto = std::string(lavoro(s).nome) + ": fatto.";
                return speso;
            }
            const int d = t == sx ? -1 : 1;
            if (cosa <= 3) {
                if (t != sx && t != dx && t != conferma) return niente;
                auto gira = [d](std::uint8_t& v, int quanti) { v = static_cast<std::uint8_t>((v + d + quanti) % quanti); };
                cosa == 1 ? gira(q.muro, PELLI) : cosa == 2 ? gira(q.pavimento, SUOLI) : gira(q.luce, LUMI);
                rifai = true;
                return scatto;
            }
            if (t == sx || t == dx) return prova = (prova + d + ORNAMENTI) % ORNAMENTI, detto.clear(), scatto;
            if (t != conferma) return niente;
            if (r.angoli[static_cast<std::size_t>(cosa - 4)] == prova) return niente;
            if (!arreda_angolo(c, cosa - 4, prova)) { detto = "Non bastano i marchi."; return negato; }
            rifai = true, detto = "Sistemato.";
            return speso;
        }
        case rastrelliera:
            if (t == conferma) {
                scegli(c, k);
                detto = r.scelta < 0 ? "Resta a casa." : spesa(c) > r.marchi ? "Scelta, ma i marchi non bastano: resterebbe a casa." : "Viene con te la prossima notte.";
                return fatto;
            }
            if (t == getta) {
                if (!sicuro) return chiede("Vendi per " + migliaia(stima(c, r.rastrelliera[k])) + " marchi? CANC per confermare.");
                detto = "Venduta per " + migliaia(stima(c, r.rastrelliera[k])) + " marchi.", vendi(c, k), sicuro = false, voce = std::clamp(voce, 0, std::max(0, voci(c) - 1));
                return speso;
            }
            return niente;
        case banco:
            if (!destra) { if (t == dx || t == conferma) return destra = true, riga = 0, scatto; return niente; }
            if (t == sx) return destra = false, scatto;
            if (t != conferma) return niente;
            if (r.rastrelliera[k].rarita == Rarita::unico) { detto = "Un'arma unica resta com'è."; return negato; }
            if (riga < 2) {
                if (r.rastrelliera[k].moduli[static_cast<std::size_t>(riga)] == Modulo::niente) { detto = "Qui non c'è niente da smontare."; return negato; }
                if (!smonta(c, k, riga)) { detto = "Il cassetto è pieno."; return negato; }
                detto = "Il pezzo è nel cassetto.";
                return fatto;
            }
            if (!rimonta(c, k, static_cast<std::size_t>(riga - 2))) { detto = "Su quest'arma non va."; return negato; }
            detto = "Montato.", riga = std::min(riga, righe(c) - 1);
            return fatto;
        case poligono: return t == conferma ? tira : niente;
        case radio:
            if (t != conferma) return niente;
            firma(c, bacheca(c)[k]), detto = r.contratto < 0 ? "Nessun impegno." : "Preso: vale per la prossima notte.";
            return fatto;
        case dispensa:
            if (t != conferma) return niente;
            if (!prepara(c, static_cast<Pacco>(voce))) { detto = "Non ne porti altri: togline uno."; return negato; }
            detto = spesa(c) > r.marchi ? "I marchi non bastano per tutto: qualcosa resterebbe a casa." : "";
            return fatto;
        default: return niente;
    }
}

// ------------------------------------------------------------------------------------------------ il disegno

void Scena::casa(Tela& t, const Carriera& c, const Pannello& p) const {
    if (p.che == Pannello::nessuno) return;
    const Rifugio& r = c.casa;
    constexpr const char* TITOLI[] = {"", "IL TAVOLO DELLE CARTE", "LAVORI E ASPETTO", "LA RASTRELLIERA", "IL BANCO", "IL POLIGONO", "LA RADIO", "LA DISPENSA", "SEI A CASA"};
    constexpr int X1 = 32, L1 = 300, X2 = 344, L2 = 584, Y = 96;
    vela(t, 0, 0, W, H), vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 28, TITOLI[p.che], ui_[bianco], Allinea::sinistra, ui_[nero]);
    grande.disegna(t, W - 32, 28, migliaia(r.marchi), ui_[ambra], Allinea::destra, ui_[nero]);
    piccolo.disegna(t, W - 32, 56, "marchi di casa", ui_[grigio], Allinea::destra);
    auto sotto = [&](const std::string& s) { medio.disegna(t, 32, 60, s, ui_[osso], Allinea::sinistra, ui_[nero]); };
    auto aiuto = [&](const std::string& s) {
        if (!p.detto.empty()) medio.disegna(t, 32, H - 50, p.detto, ui_[p.sicuro ? rosso : ambra], Allinea::sinistra, ui_[nero]);
        piccolo.disegna(t, 32, H - 24, s, ui_[grigio]);
    };
    auto a_sinistra = [&](int k, int y, int alto) {
        const bool qui = k == p.voce;
        targa(t, X1, y, L1, alto);
        if (qui) t.cornice(X1 - 2, y - 2, L1 + 4, alto + 4, ui_[p.destra ? grigio : ambra]);
        return qui;
    };
    auto tacche = [&](int x, int y, int n, int su) { for (int k = 0; k < su; ++k) t.rettangolo_pieno(x + k * 13, y, 10, 5, ui_[k < n ? verde : fumo]); };
    // quante righe ci stanno, e da quale si comincia
    auto finestra = [&](int quante, int stanno) { return std::clamp(p.voce - stanno / 2, 0, std::max(0, quante - stanno)); };
    auto elenco_armi = [&](const std::vector<Arma>& v, bool casa_) {
        constexpr int RIGA = 32, STANNO = 12;
        const int da = finestra(static_cast<int>(v.size()), STANNO);
        for (int k = da; k < std::min(da + STANNO, static_cast<int>(v.size())); ++k) {
            const Arma& a = v[static_cast<std::size_t>(k)];
            const int y = Y + (k - da) * RIGA;
            const bool qui = a_sinistra(k, y, RIGA - 5);
            t.rettangolo_pieno(X1, y, 3, RIGA - 5, colore(a.rarita));
            icona(t, immagine(a.modello), X1 + 34, y + 13, 52, 22);
            piccolo.disegna(t, X1 + 68, y + 5, nome(a), ui_[qui ? bianco : osso]);
            const std::string e = casa_ && k == r.scelta ? "viene con te" : casa_ && k >= r.posti() ? "di troppo: si vende alla partenza" : epiteto(a).empty() ? nome(a.rarita) : epiteto(a);
            piccolo.disegna(t, X1 + 68, y + 16, e, casa_ && k == r.scelta ? ui_[ambra] : casa_ && k >= r.posti() ? ui_[rosso] : ui_[grigio]);
        }
        if (static_cast<int>(v.size()) > STANNO) piccolo.disegna(t, X1 + L1, Y - 13, std::to_string(p.voce + 1) + " di " + std::to_string(v.size()), ui_[grigio], Allinea::destra);
    };
    auto scheda_arma = [&](const Arma& a, int y) {          // il ritratto e le misure
        constexpr int XD = X2 + 328, LD = L2 - 328;
        targa(t, XD, y, LD, 144, 2), t.rettangolo_pieno(XD, y, 3, 144, colore(a.rarita));
        ritratto(t, a, XD + LD / 2, y + 6, LD - 12, 120);
        if (a.caduti) piccolo.disegna(t, XD + 12, y + 130, std::to_string(a.caduti) + (a.caduti == 1 ? " tacca sul calcio" : " tacche sul calcio"), ui_[grigio]);
        chi_ = Corredo{}, chi_.doti = c.vantaggi(), chi_.mestiere = c.mestiere();
        targa(t, X2, y, 320, 382);
        carta(t, a, nullptr, X2 + 12, y + 12, 296);
    };

    switch (p.che) {
        case Pannello::partenza: {
            sotto("Da qui si parte, sempre di notte");
            const auto v = p.partenze();
            const Giornata* g = r.del(p.oggi);
            for (std::size_t k = 0; k < v.size(); ++k) {
                const int y = Y + static_cast<int>(k) * 52;
                const bool qui = a_sinistra(static_cast<int>(k), y, 46);
                std::string a, b;
                switch (v[k]) {
                    case Pannello::p_continua: a = "Continua la notte", b = p.resto; break;
                    case Pannello::p_parti: a = "Parti", b = "nove piani, da qui all'alba"; break;
                    case Pannello::p_rigore: a = "Rigore", b = "< " + std::to_string(p.rigore) + ", " + rigore(p.rigore).nome + " >"; break;
                    case Pannello::p_seme: a = "Seme della notte", b = p.seme ? "< " + std::to_string(p.seme) + " >" : "< a sorte >   le cifre lo scrivono"; break;
                    default: a = "La notte del giorno", b = g ? "già finita oggi: " + migliaia(g->punti) + " punti" : data_scritta(p.oggi); break;
                }
                medio.disegna(t, X1 + 14, y + 7, a, ui_[qui ? bianco : osso], Allinea::sinistra, ui_[nero]), piccolo.disegna(t, X1 + 14, y + 29, b, ui_[qui ? ambra : grigio]);
            }
            const auto quale = v[static_cast<std::size_t>(std::clamp(p.voce, 0, static_cast<int>(v.size()) - 1))];
            if (quale == Pannello::p_giorno) {
                targa(t, X2, Y, L2, 360);
                medio.disegna(t, X2 + 16, Y + 14, "La notte del " + data_scritta(p.oggi), ui_[bianco], Allinea::sinistra, ui_[nero]);
                int y = a_capo(t, "La stessa per tutti: i piani, i comandanti e il rigore vengono dalla data, senza rete. Si parte con il corredo di sempre: niente armi della rastrelliera, pacchi o contratti. Vale la prima volta che la finisci.", X2 + 16, Y + 40, L2 - 32, ui_[osso]) + 10;
                const int rg = rigore_del_giorno(p.oggi);
                piccolo.disegna(t, X2 + 16, y, "Rigore " + std::to_string(rg) + ", " + rigore(rg).nome + ": " + rigore(rg).testo, ui_[ambra]);
                const int ora = r.di_fila(p.oggi);
                piccolo.disegna(t, X2 + 16, y + 20, "Di seguito: " + std::to_string(ora) + (ora == 1 ? " giorno" : " giorni") + "    La striscia più lunga: " + std::to_string(r.fila), ui_[ora ? verde : grigio]);
                y += 48, piccolo.disegna(t, X2 + 16, y, "LE ULTIME", ui_[grigio]), y += 16;
                if (r.giorni.empty()) piccolo.disegna(t, X2 + 16, y, "Non ne hai ancora finita nessuna.", ui_[osso]);
                for (int k = 0; k < std::min(10, static_cast<int>(r.giorni.size())); ++k, y += 15) {
                    const Giornata& q = r.giorni[r.giorni.size() - 1 - static_cast<std::size_t>(k)];
                    piccolo.disegna(t, X2 + 16, y, data_scritta(q.data), ui_[q.data == p.oggi ? bianco : osso]), piccolo.disegna(t, X2 + 260, y, migliaia(q.punti) + " punti", ui_[ambra], Allinea::destra);
                }
            } else {
                targa(t, X2, Y, L2, 360);
                medio.disegna(t, X2 + 16, Y + 14, "Che cosa porti", ui_[bianco], Allinea::sinistra, ui_[nero]);
                int y = Y + 44;
                auto riga = [&](const char* capo, const std::string& che, const std::string& quanto, bool si) {
                    piccolo.disegna(t, X2 + 16, y, capo, ui_[grigio]), piccolo.disegna(t, X2 + 120, y, che, ui_[si ? osso : grigio]);
                    if (!quanto.empty()) piccolo.disegna(t, X2 + L2 - 16, y, quanto, ui_[ambra], Allinea::destra);
                    y += 18;
                };
                const bool arma = r.scelta >= 0 && r.scelta < static_cast<int>(r.rastrelliera.size());
                if (arma) { const Arma& a = r.rastrelliera[static_cast<std::size_t>(r.scelta)]; riga("DALLA PARETE", intero(a), std::to_string(uscita(c, a)), true); }
                else riga("DALLA PARETE", "nessuna arma scelta", "", false);
                bool offerto = abita(c, Abitante::ada), uno = false;
                for (int k = 0; k < PACCHI; ++k)
                    if (r.ha(static_cast<Pacco>(k))) riga(uno ? "" : "DALLA DISPENSA", provvista(static_cast<Pacco>(k)).nome, offerto ? "offre Ada" : std::to_string(COSTO_PACCO), true), offerto = false, uno = true;
                if (!uno) riga("DALLA DISPENSA", r.grado(Stanza::dispensa) ? "nessun pacco" : "la dispensa è ancora una rovina", "", false);
                if (r.contratto >= 0) riga("CONTRATTO", std::string(contratto(r.contratto).nome) + ": " + contratto(r.contratto).testo, std::string("+") + std::to_string(contratto(r.contratto).premio), true);
                else riga("CONTRATTO", r.grado(Stanza::radio) ? "nessun impegno preso" : "la radio è ancora muta", "", false);
                const int tutto = spesa(c);
                t.linea_orizzontale(X2 + 16, X2 + L2 - 17, y + 4, ui_[fumo]), y += 14;
                riga("SPENDI", tutto ? migliaia(tutto) + " marchi" : "niente", "", true);
                if (tutto > r.marchi) piccolo.disegna(t, X2 + 120, y, "Non bastano: ciò che non puoi pagare resta a casa.", ui_[rosso]), y += 18;
                if (quale == Pannello::p_rigore) y += 10, a_capo(t, std::string(rigore(p.rigore).nome) + ": " + rigore(p.rigore).testo + " Valgono anche quelli più bassi.", X2 + 16, y, L2 - 32, ui_[ambra]);
                else y += 10, a_capo(t, "Se arrivi in fondo riporti le armi che hai addosso, i pezzi in tasca, un decimo della moneta e cento marchi per piano. Se lasci la notte a metà, la metà dei marchi e niente armi.", X2 + 16, y, L2 - 32, ui_[grigio]);
            }
            aiuto("FRECCE scegli e cambia   INVIO conferma   ESC torna indietro");
            break;
        }
        case Pannello::lavori: {
            sotto(abita(c, Abitante::bruno) ? "Bruno ha già tirato fuori la cazzuola" : "Un pezzo alla volta");
            for (int k = 0; k <= STANZE; ++k) {
                const int y = Y + k * 48;
                const bool qui = a_sinistra(k, y, 42);
                const int g = k < STANZE ? r.gradi[static_cast<std::size_t>(k)] : 0;
                medio.disegna(t, X1 + 14, y + 6, k < STANZE ? lavoro(static_cast<Stanza>(k)).nome : "La sala", ui_[qui ? bianco : g || k == STANZE ? osso : grigio], Allinea::sinistra, ui_[nero]);
                if (k == STANZE) { piccolo.disegna(t, X1 + 14, y + 27, "aspetto e angoli da arredare", ui_[grigio]); continue; }
                tacche(X1 + 14, y + 29, g, GRADI_STANZA);
                const int q = costo(c, static_cast<Stanza>(k));
                piccolo.disegna(t, X1 + L1 - 12, y + 27, q ? migliaia(q) : "finita", ui_[!q ? verde : q <= r.marchi ? ambra : grigio], Allinea::destra);
            }
            targa(t, X2, Y, L2, 378);
            const bool sala = p.voce == STANZE;
            int y = Y + 14;
            medio.disegna(t, X2 + 16, y, sala ? "La sala" : lavoro(static_cast<Stanza>(p.voce)).nome, ui_[bianco], Allinea::sinistra, ui_[nero]), y += 26;
            int fila = 0;
            auto scelta = [&](const std::string& a, const std::string& b, const std::string& fine = "") {
                const bool qui = p.destra && p.riga == fila++;
                if (qui) t.rettangolo_pieno(X2 + 8, y - 2, 3, 20, ui_[ambra]);
                medio.disegna(t, X2 + 18, y, a, ui_[qui ? bianco : osso], Allinea::sinistra, ui_[nero]), medio.disegna(t, X2 + 172, y, (qui ? "< " : "") + b + (qui ? " >" : ""), ui_[qui ? ambra : grigio], Allinea::sinistra, ui_[nero]);
                if (!fine.empty()) piccolo.disegna(t, X2 + L2 - 16, y + 4, fine, ui_[grigio], Allinea::destra);
                y += 25;
            };
            if (!sala) {
                const auto s = static_cast<Stanza>(p.voce);
                const int g = r.grado(s);
                if (!g) y = a_capo(t, lavoro(s).rovina, X2 + 16, y, L2 - 32, ui_[osso]) + 6;
                for (int k = 0; k < GRADI_STANZA; ++k, y += 17) t.rettangolo_pieno(X2 + 18, y + 1, 6, 6, ui_[k < g ? verde : fumo]), piccolo.disegna(t, X2 + 32, y, lavoro(s).opera[static_cast<std::size_t>(k)], ui_[k < g ? osso : k == g ? bianco : grigio]);
                y += 12;
                const bool qui = p.destra && p.riga == fila++;
                const int q = costo(c, s);
                if (qui) t.rettangolo_pieno(X2 + 8, y - 2, 3, 20, ui_[ambra]);
                medio.disegna(t, X2 + 18, y, !q ? "Non c'è altro da fare" : g ? "Ingrandisci" : "Rimetti in piedi", ui_[qui ? bianco : osso], Allinea::sinistra, ui_[nero]);
                if (q) medio.disegna(t, X2 + 190, y, migliaia(q) + " marchi", ui_[q <= r.marchi ? ambra : rosso], Allinea::sinistra, ui_[nero]);
                y += 34;
                if (!g) { aiuto("DESTRA o INVIO entra nella stanza   INVIO costruisci   ESC indietro"); break; }
            }
            const Tinteggio& q = r.stile[static_cast<std::size_t>(p.voce)];
            const int y0 = y;
            scelta("Muri", pelle(q.muro).nome), scelta("Pavimento", suolo(q.pavimento).nome), scelta("Luce", lume(q.luce).nome);
            {                                               // un campione: muro, pavimento, luce
                const Immagine &a = superficie(pelle(q.muro).lato), &b = superficie(suolo(q.pavimento).pav);
                const std::uint8_t* tono = tab_.luce(0, Tabelle::NORMALE);
                for (const auto& [im_, x] : {std::pair<const Immagine*, int>{&a, X2 + 404}, {&b, X2 + 490}})
                    for (int i = 0; i < 78; ++i) for (int j = 0; j < 72; ++j) if (const std::uint8_t e = im_->pix[static_cast<std::size_t>(i * im_->w / 78 * im_->h + j * im_->h / 72)]; e != VUOTO) t.pixel(x + i, y0 + j, tono[e]);
            }
            if (sala)
                for (int k = 0; k < ANGOLI; ++k) {
                    constexpr const char* DOVE[] = {"Nord-ovest", "Nord-est", "Sud-ovest", "Sud-est", "Cortile ovest", "Cortile est"};
                    const int ora = r.angoli[static_cast<std::size_t>(k)], v = p.destra && p.riga == 3 + k ? p.prova : ora;
                    const int diff = ornamento(v).costo - ornamento(ora).costo / 2;
                    scelta(DOVE[k], ornamento(v).nome, v == ora ? "" : diff > 0 ? "INVIO: " + migliaia(diff) + " marchi" : "INVIO: ne riprendi " + migliaia(-diff));
                    if (p.destra && p.riga == 3 + k && *ornamento(v).oggetto) icona(t, ornamento(v).oggetto, X2 + 490, Y + 250, 150, 170);
                }
            aiuto("DESTRA o INVIO scegli la riga   FRECCE cambia   INVIO conferma   ESC indietro");
            break;
        }
        case Pannello::rastrelliera: {
            sotto(std::to_string(r.rastrelliera.size()) + " armi, " + std::to_string(r.posti()) + " posti");
            if (r.rastrelliera.empty()) {
                targa(t, X1, Y, W - 64, 60), a_capo(t, "Ancora niente. Quando finisci una notte, le armi che hai addosso arrivano qui, se non sono di serie.", X1 + 16, Y + 16, W - 96, ui_[osso]);
                aiuto("ESC indietro");
                break;
            }
            elenco_armi(r.rastrelliera, true);
            const Arma& a = r.rastrelliera[static_cast<std::size_t>(std::clamp(p.voce, 0, static_cast<int>(r.rastrelliera.size()) - 1))];
            scheda_arma(a, Y);
            targa(t, X2 + 328, Y + 150, L2 - 328, 232);
            const int x = X2 + 342, w = L2 - 356;
            int y = Y + 162;
            piccolo.disegna(t, x, y, "PORTARLA VIA", ui_[grigio]), medio.disegna(t, x, y + 13, migliaia(uscita(c, a)) + " marchi", ui_[ambra], Allinea::sinistra, ui_[nero]);
            y = a_capo(t, "Parte carica. Se la notte resta a metà è persa" + std::string(abita(c, Abitante::nora) ? ", a meno di averla in mano: Nora sa la strada." : "."), x, y + 36, w, ui_[osso]) + 12;
            piccolo.disegna(t, x, y, "VENDERLA", ui_[grigio]), medio.disegna(t, x, y + 13, "+" + migliaia(stima(c, a)) + " marchi", ui_[osso], Allinea::sinistra, ui_[nero]);
            aiuto("SU e GIÙ scegli   INVIO portala via la prossima notte   CANC vendi   ESC indietro");
            break;
        }
        case Pannello::banco: {
            sotto("Cassetto: " + std::to_string(r.cassetto.size()) + " pezzi su " + std::to_string(r.cassetti()));
            if (r.rastrelliera.empty()) {
                targa(t, X1, Y, W - 64, 60), a_capo(t, "Il banco è pronto. Mancano le armi: si riportano finendo una notte.", X1 + 16, Y + 16, W - 96, ui_[osso]);
                aiuto("ESC indietro");
                break;
            }
            elenco_armi(r.rastrelliera, true);
            const Arma& a = r.rastrelliera[static_cast<std::size_t>(std::clamp(p.voce, 0, static_cast<int>(r.rastrelliera.size()) - 1))];
            scheda_arma(a, Y);
            targa(t, X2 + 328, Y + 150, L2 - 328, 232);
            const int x = X2 + 342;
            int y = Y + 160;
            auto pezzo = [&](int k, Modulo m, const char* vuoto) {
                const bool qui = p.destra && p.riga == k, va = k < 2 || adatto(a.modello, m);
                if (qui) t.rettangolo_pieno(x - 8, y - 1, 3, 11, ui_[ambra]);
                piccolo.disegna(t, x, y, m == Modulo::niente ? vuoto : nome(m), ui_[qui ? bianco : m == Modulo::niente || !va ? grigio : osso]), y += 13;
            };
            piccolo.disegna(t, x, y, "SULL'ARMA", ui_[grigio]), y += 14;
            for (int k = 0; k < 2; ++k) pezzo(k, a.moduli[static_cast<std::size_t>(k)], "attacco libero");
            y += 6, piccolo.disegna(t, x, y, "NEL CASSETTO", ui_[grigio]), y += 14;
            for (std::size_t k = 0; k < r.cassetto.size(); ++k) pezzo(2 + static_cast<int>(k), r.cassetto[k], "");
            if (r.cassetto.empty()) piccolo.disegna(t, x, y, "vuoto: i pezzi in tasca a fine notte", ui_[fumo]);
            const int k = p.riga;
            const Modulo m = !p.destra ? Modulo::niente : k < 2 ? a.moduli[static_cast<std::size_t>(k)] : k - 2 < static_cast<int>(r.cassetto.size()) ? r.cassetto[static_cast<std::size_t>(k - 2)] : Modulo::niente;
            if (m != Modulo::niente && p.detto.empty()) medio.disegna(t, 32, H - 50, spiega(m), ui_[osso], Allinea::sinistra, ui_[nero]);
            aiuto("DESTRA vai ai pezzi   INVIO smonta o monta   ESC indietro");
            break;
        }
        case Pannello::poligono: {
            sotto(lavoro(Stanza::poligono).opera[static_cast<std::size_t>(std::max(0, r.grado(Stanza::poligono) - 1))]);
            const auto v = da_tiro(c);
            elenco_armi(v, false);
            const Arma& a = v[static_cast<std::size_t>(std::clamp(p.voce, 0, static_cast<int>(v.size()) - 1))];
            scheda_arma(a, Y);
            targa(t, X2 + 328, Y + 150, L2 - 328, 232);
            const int x = X2 + 342;
            int y = Y + 162;
            piccolo.disegna(t, x, y, "I TUOI PRIMATI", ui_[grigio]), y += 18;
            for (int k = 1; k <= MODELLI; ++k) {
                const auto m = static_cast<Modello>(k);
                if (!Tiro::adatta({m, Rarita::comune, {}, {}, 0})) continue;
                const int n = r.tiro[static_cast<std::size_t>(k)];
                piccolo.disegna(t, x, y, nome(m), ui_[m == a.modello ? bianco : osso]), piccolo.disegna(t, X2 + L2 - 16, y, n ? std::to_string(n) : "-", ui_[n ? ambra : grigio], Allinea::destra), y += 17;
            }
            a_capo(t, "Dieci punti al centro, uno in meno per ogni anello.", x, y + 10, L2 - 356, ui_[grigio]);
            aiuto("SU e GIÙ scegli l'arma   INVIO comincia   ESC indietro");
            break;
        }
        case Pannello::radio: {
            sotto("Un impegno per la prossima notte. Se non lo mantieni, non perdi niente");
            const auto v = bacheca(c);
            for (std::size_t k = 0; k < v.size(); ++k) {
                const Contratto& q = contratto(v[k]);
                const int y = Y + static_cast<int>(k) * 66;
                const bool qui = static_cast<int>(k) == p.voce, preso = r.contratto == v[k];
                targa(t, X1, y, W - 64, 58);
                if (qui) t.cornice(X1 - 2, y - 2, W - 60, 62, ui_[ambra]);
                if (preso) t.rettangolo_pieno(X1, y, 4, 58, ui_[verde]);
                medio.disegna(t, X1 + 18, y + 10, q.nome, ui_[qui ? bianco : osso], Allinea::sinistra, ui_[nero]), piccolo.disegna(t, X1 + 18, y + 35, q.testo, ui_[osso]);
                const int premio = q.premio * (abita(c, Abitante::tito) ? 120 : 100) / 100, volte = r.onorati[static_cast<std::size_t>(v[k])];
                medio.disegna(t, W - 50, y + 10, migliaia(premio) + " marchi", ui_[ambra], Allinea::destra, ui_[nero]);
                piccolo.disegna(t, W - 50, y + 35, preso ? "PRESO" : volte ? "onorato " + std::to_string(volte) + (volte == 1 ? " volta" : " volte") : "mai provato", ui_[preso ? verde : grigio], Allinea::destra);
            }
            aiuto("SU e GIÙ scegli   INVIO prendi o lascia   ESC indietro");
            break;
        }
        case Pannello::dispensa: {
            int presi = 0;
            for (int k = 0; k < PACCHI; ++k) presi += r.ha(static_cast<Pacco>(k));
            sotto(std::to_string(presi) + (presi == 1 ? " pacco su " : " pacchi su ") + std::to_string(quanti_pacchi(c)) + ", " + std::to_string(COSTO_PACCO) + " marchi l'uno" + (abita(c, Abitante::ada) ? ": il primo lo offre Ada" : ""));
            for (int k = 0; k < PACCHI; ++k) {
                const Provvista& q = provvista(static_cast<Pacco>(k));
                const int x = X1 + k % 2 * 452, y = Y + k / 2 * 104;
                const bool mio = r.ha(static_cast<Pacco>(k));
                targa(t, x, y, 444, 96);
                if (k == p.voce) t.cornice(x - 2, y - 2, 448, 100, ui_[ambra]);
                if (mio) t.rettangolo_pieno(x, y, 4, 96, ui_[verde]);
                icona(t, q.immagine, x + 62, y + 48, 92, 80);
                medio.disegna(t, x + 126, y + 22, q.nome, ui_[k == p.voce ? bianco : osso], Allinea::sinistra, ui_[nero]), piccolo.disegna(t, x + 126, y + 46, q.testo, ui_[osso]);
                if (mio) piccolo.disegna(t, x + 126, y + 66, "nel sacco", ui_[verde]);
            }
            aiuto("SU e GIÙ scegli   INVIO metti o togli   ESC indietro");
            break;
        }
        default: {                                          // rientro
            if (!p.tornato) break;
            const Rientro& e = *p.tornato;
            sotto(e.finita ? "La notte è finita, e la stufa è accesa" : "Hai lasciato la notte a metà");
            targa(t, X1, Y, 420, 200);
            int y = Y + 16;
            auto riga = [&](const std::string& a, int n, bool forte = false) { (forte ? medio : piccolo).disegna(t, X1 + 16, y, a, ui_[forte ? bianco : osso]), (forte ? medio : piccolo).disegna(t, X1 + 404, y, "+" + migliaia(n), ui_[ambra], Allinea::destra), y += 20; };
            riga(e.finita ? "Un decimo della moneta" : "Un ventesimo della moneta", e.moneta), riga("I piani superati", e.piani);
            if (e.contratto >= 0) {
                if (e.onorato) riga(std::string("Contratto onorato: ") + contratto(e.contratto).nome, e.premio);
                else piccolo.disegna(t, X1 + 16, y, std::string("Contratto mancato: ") + contratto(e.contratto).nome, ui_[grigio]), y += 20;
            }
            t.linea_orizzontale(X1 + 16, X1 + 403, y + 2, ui_[fumo]), y += 12;
            riga("In tutto, marchi", e.totale(), true);
            if (e.pezzi) piccolo.disegna(t, X1 + 16, y + 4, std::to_string(e.pezzi) + (e.pezzi == 1 ? " pezzo" : " pezzi") + " nel cassetto del banco", ui_[verde]);
            const int x = X1 + 432;
            targa(t, x, Y, W - 32 - x, 340);
            piccolo.disegna(t, x + 16, Y + 14, "ALLA RASTRELLIERA", ui_[grigio]);
            if (e.armi.empty()) a_capo(t, "Nessuna arma da riportare: quelle di serie restano dove sono.", x + 16, Y + 36, W - 64 - x, ui_[osso]);
            for (std::size_t k = 0; k < e.armi.size(); ++k) {
                const Arma& a = e.armi[k];
                const int yy = Y + 34 + static_cast<int>(k) * 100;
                t.rettangolo_pieno(x + 16, yy, 3, 88, colore(a.rarita)), ritratto(t, a, x + 330, yy, 200, 88);
                medio.disegna(t, x + 28, yy + 8, nome(a), colore(a.rarita), Allinea::sinistra, ui_[nero]), piccolo.disegna(t, x + 28, yy + 32, epiteto(a), ui_[ambra]);
                if (a.caduti) piccolo.disegna(t, x + 28, yy + 50, std::to_string(a.caduti) + " tacche", ui_[grigio]);
            }
            if (e.del_giorno && e.finita) piccolo.disegna(t, X1 + 16, Y + 216, "Notte del giorno: " + std::to_string(r.di_fila(p.oggi)) + " di seguito.", ui_[verde]);
            if (const int n = in_attesa(c)) piccolo.disegna(t, X1 + 16, Y + 236, n == 1 ? "C'è qualcuno sulla porta: gli serve un letto nel dormitorio." : std::to_string(n) + " persone aspettano un letto nel dormitorio.", ui_[ambra]);
            aiuto("INVIO entra in casa");
            break;
        }
    }
}

// L'invito davanti a qualcosa, e ciò che risponde chi ci abita
void Scena::invito(Tela& t, const Carriera& c, const Postazione* q, const std::string& battuta, int chi) const {
    if (!battuta.empty() && chi >= 0) {
        const Persona& p = persona(static_cast<Abitante>(chi));
        const int w = std::max(300, medio.misura("«" + battuta + "»") + 36), x = (W - w) / 2, y = H - 150;
        targa(t, x, y, w, 66, 2);
        piccolo.disegna(t, x + 18, y + 9, std::string(p.nome) + ", " + p.mestiere, ui_[ambra]), medio.disegna(t, x + 18, y + 23, "«" + battuta + "»", ui_[bianco], Allinea::sinistra, ui_[nero]);
        piccolo.disegna(t, x + 18, y + 48, p.aiuto, ui_[verde]);
    }
    if (!q) return;
    std::string s;
    switch (q->che) {
        case Postazione::partenza: s = "Il tavolo delle carte"; break;
        case Postazione::lavori: s = q->quale < STANZE ? std::string(lavoro(static_cast<Stanza>(q->quale)).nome) + ", in rovina: " + migliaia(costo(c, static_cast<Stanza>(q->quale))) + " marchi" : "Lavori e aspetto"; break;
        case Postazione::stanza: { constexpr const char* n[] = {"Guarda le armi", "Lavora al banco", "Spara trenta secondi", "Ascolta la radio", "Prepara un pacco", "", ""}; s = n[q->quale]; break; }
        case Postazione::abitante: s = std::string("Parla con ") + persona(static_cast<Abitante>(q->quale)).nome; break;
        case Postazione::album: s = "La raccolta"; break;
    }
    const std::string frase = legenda.frase("E  " + s, col_pad);
    const int w = medio.misura(frase) + 28, x = (W - w) / 2;
    targa(t, x, H - 74, w, 28, 2), medio.disegna(t, W / 2, H - 68, frase, ui_[bianco], Allinea::centro, ui_[nero]);
}

// Durante la serie: tempo, punti, l'ultimo colpo
void Scena::al_tiro(Tela& t, const Carriera& c, const Tiro& q) const {
    if (!q.aperto()) return;
    const int resta = q.resta(), primato = c.casa.tiro[static_cast<std::size_t>(q.con())];
    targa(t, W / 2 - 150, 14, 300, 58, 2);
    if (resta > Tiro::DURATA) medio.disegna(t, W / 2, 34, "Pronti", ui_[ambra], Allinea::centro, ui_[nero]);
    else {
        grande.disegna(t, W / 2 - 134, 24, std::to_string((resta + TIC - 1) / TIC), ui_[resta < 5 * TIC ? rosso : bianco], Allinea::sinistra, ui_[nero]);
        grande.disegna(t, W / 2 + 134, 24, std::to_string(q.punti()), ui_[q.punti() > primato ? ambra : bianco], Allinea::destra, ui_[nero]);
        piccolo.disegna(t, W / 2, 26, primato ? "primato " + std::to_string(primato) : "prima serie", ui_[grigio], Allinea::centro);
        for (int k = 0; k < 90; ++k) t.linea_verticale(W / 2 - 45 + k, 46, 49, ui_[k * Tiro::DURATA < resta * 90 ? verde : fumo]);
        if (q.da_ultimo() < 40 && q.ultimo() >= 0) medio.disegna(t, W / 2, H / 2 + 28, q.ultimo() == 10 ? "DIECI" : std::to_string(q.ultimo()), ui_[q.ultimo() >= 9 ? ambra : osso], Allinea::centro, ui_[nero]);
    }
}
}  // namespace officina
