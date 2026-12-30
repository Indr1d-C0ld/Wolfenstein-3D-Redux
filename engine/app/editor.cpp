#include "editor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "nucleo/mondo.hpp"
#include "nucleo/spedizione.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};
constexpr float PI = 3.14159265358979f;
bool comando(Sup s) { return s == Sup::leva || s == Sup::quadro || s == Sup::uscita || s == Sup::pompa || s == Sup::segnale; }
const std::vector<const char*> NOMI_STRUMENTI{"Seleziona", "Sala", "Muro", "Passaggi", "Comandi", "Superfici", "Quote", "Oggetti", "Nemici", "Luci", "Partenza"};
}  // namespace

std::vector<Disegnata> disegnate(const std::string& cartella) {
    std::vector<Disegnata> v;
    std::error_code e;
    for (std::filesystem::directory_iterator k(cartella, e), fine; !e && k != fine; k.increment(e)) {
        if (k->path().extension() != ".map") continue;
        Disegnata d{k->path().stem().string(), ""};
        std::ifstream f(k->path());
        for (std::string riga; d.titolo.empty() && std::getline(f, riga) && !riga.starts_with("cella");) {
            if (!riga.empty() && riga.back() == '\r') riga.pop_back();      // scritta con Windows
            if (riga.starts_with("titolo ")) d.titolo = riga.substr(7);
        }
        if (d.titolo.empty()) d.titolo = d.file;
        v.push_back(d);
    }
    std::sort(v.begin(), v.end(), [](const Disegnata& a, const Disegnata& b) { return a.titolo < b.titolo; });
    return v;
}

Editor::Editor(std::string cartella) : cartella_(std::move(cartella)) {
    posto_.p = {}, posto_.ang = PI / 2;
    rich_.quartiere = 0;
    comincia(Bozza().mappa());
}

Mappa Editor::prima() {
    Bozza b(40, 32);
    Materiale m;
    m.c = 1.25f, b.scava({8, 11, 9, 8}, m), m.c = 1.0f, m.volta = Cella::lungo_x, m.pav = Sup::selciato, b.scava({18, 13, 12, 4}, m);
    b.passaggio(17, 14, Passaggio::porta), b.comando(30, 14, Uso::uscita, 0);
    b.partenza(10.5f, 14.5f, 0);
    b.posa("lume", 12.5f, 14.5f, 0), b.posa("piantana", 24.5f, 13.3f, 0), b.posa("tavolo", 13.5f, 12.4f, 0), b.posa("caricatore", 13.5f, 12.4f, 0.6f);
    b.cambia().titolo = "Senza nome";
    return b.mappa();
}

void Editor::comincia(Mappa m, const std::string& file) {
    b_ = Bozza(std::move(m)), file_ = file, preso_ = {}, area_ = {}, incolla_ = false, esaminata_ = 0, larga_ = b_.mappa().larghezza(), alta_ = b_.mappa().altezza(), conferma_ = 0, riga_ = 0;
    q_ = larga_ * 32 <= CW && alta_ * 32 <= CH ? 32 : 16;
    centra(static_cast<float>(larga_) / 2, static_cast<float>(alta_) / 2);
    mira_ = b_.mappa().partenza;
    for (int k = 0; k < Spedizione::QUARTIERI; ++k) if (b_.mappa().palette == nome(static_cast<Quartiere>(k))) rich_.quartiere = riemp_.quartiere = k;
}

bool Editor::apri(const std::string& file) {
    try {
        comincia(Mappa::carica(cartella_ + "/" + file + ".map"), file);
        return true;
    } catch (const std::exception& e) {
        avvisa(std::string("Non si apre: ") + e.what() + ".");
        return false;
    }
}

// Il nome del file viene dal titolo; una mappa che non è questa non si sovrascrive mai
bool Editor::salva() {
    std::string n;
    for (char k : b_.mappa().titolo) if (const auto u = static_cast<unsigned char>(k); u < 128 && std::isalnum(u)) n += static_cast<char>(std::tolower(u)); else if (!n.empty() && n.back() != '-') n += '-';
    while (!n.empty() && n.back() == '-') n.pop_back();
    if (n.empty()) n = "mappa";
    std::error_code e;
    std::filesystem::create_directories(cartella_, e);
    std::string file = n;
    for (int k = 2; file != file_ && std::filesystem::exists(cartella_ + "/" + file + ".map"); ++k) file = n + "-" + std::to_string(k);
    const std::string dove = cartella_ + "/" + file + ".map";
    { std::ofstream f(dove + ".nuovo", std::ios::binary); f << b_.mappa().scrivi(); if (!f.flush()) return avvisa("Non riesco a salvare: controlla lo spazio su disco."), false; }
    std::filesystem::rename(dove + ".nuovo", dove, e);
    if (e) return avvisa("Non riesco a salvare: " + e.message() + "."), false;
    if (!file_.empty() && file_ != file) std::filesystem::remove(cartella_ + "/" + file_ + ".map", e);      // ha cambiato titolo: resta un file solo
    file_ = file, b_.salvata(), elenco_letto_ = false, salvata_ = true, avvisa("Salvata: " + file + ".map");
    return true;
}

void Editor::strumento(Strumento s) { strumento_ = s, pannello_ = p_strumento, incolla_ = false, tappe_ = false, campo_ = 0, posto_sup_ = -1, preso_ = {}; if (s != seleziona) area_ = {}; }
void Editor::centra(float x, float y) { ox_ = static_cast<int>(x * static_cast<float>(q_)) - CW / 2, oy_ = static_cast<int>(y * static_cast<float>(q_)) - CH / 2; }
void Editor::scala(int q) {
    const float x = (static_cast<float>(ox_) + CW / 2.0f) / static_cast<float>(q_), y = (static_cast<float>(oy_) + CH / 2.0f) / static_cast<float>(q_);
    q_ = std::clamp(q, 8, 64), centra(x, y);
}

Editor::Chiede Editor::giro(Tela& t, const Scena& s, const Ingresso& in, double ora) {
    t_ = &t, s_ = &s, in_ = in, ora_ = ora, chiede_ = Chiede::niente, aiuto_.clear(), da_qui_ = false;
    if (vista_ != b_.versione()) vista_ = b_.versione(), da_modifica_ = ora;
    // il controllo si rifà da solo, poco dopo l'ultima modifica
    if (esaminata_ != b_.versione() && ora - da_modifica_ > 0.5 && !in.sin) esame_ = esamina(b_.mappa()), esaminata_ = b_.versione();
    if (preso_.che == Preso::oggetto && preso_.quale >= static_cast<int>(b_.mappa().oggetti.size())) preso_ = {};
    if (preso_.che == Preso::nemico && preso_.quale >= static_cast<int>(b_.mappa().posti.size())) preso_ = {};
    if (preso_.che == Preso::luce && preso_.quale >= static_cast<int>(b_.mappa().luci.size())) preso_ = {};
    scorciatoie(in), tela(in);
    t.riempi(c(Scena::nero));
    t.imposta_ritaglio({CX, CY, CW, CH}), pianta(), t.togli_ritaglio();
    barra(), attrezzi(), pannelli(), stato();
    return chiede_;
}

// --- tastiera ---------------------------------------------------------------------------------------------------------

void Editor::scorciatoie(const Ingresso& in) {
    if (campo_) return;                                     // sta scrivendo: i tasti sono del testo
    ox_ += in.fx * 12, oy_ += in.fy * 12;
    for (int k : in.tasti) {
        if (in.ctrl) {
            if (k == 'z' && in.maiusc) k = 'y';
            if (k == 'z') { if (b_.annulla()) preso_ = {}, avvisa("Annullato."); else avvisa("Non c'è altro da annullare."); }
            if (k == 'y') { if (b_.ripeti()) preso_ = {}, avvisa("Rifatto."); }
            if (k == 's') salva();
            if ((k == 'c' || k == 'x') && !area_.vuota()) {
                appunti_ = b_.copia(area_), avvisa("Copiate " + std::to_string(appunti_.w) + " × " + std::to_string(appunti_.h) + " celle. CTRL V per incollarle.");
                if (k == 'x') b_.gesto("taglia"), b_.mura(area_, Sup::pietra, Sup::pietra_alta);
            }
            if (k == 'v' && appunti_.w) strumento(seleziona), incolla_ = true;
            if (k == 'a') strumento(seleziona), area_ = {0, 0, b_.mappa().larghezza(), b_.mappa().altezza()};
            if (k == 'd' && preso_) { b_.gesto("raddoppia"); if (const Preso q = b_.doppia(preso_, 0.5f, 0.0f)) preso_ = q; else avvisa(b_.perche()); }
            continue;
        }
        const float giro = in.maiusc ? -PI / 12 : PI / 12;
        switch (k) {
            case 'v': strumento(seleziona); break;
            case 's': strumento(sala); break;
            case 'w': strumento(muro); break;
            case 'p': strumento(passaggi); break;
            case 'k': strumento(comandi); break;
            case 't': strumento(superfici); break;
            case 'h': strumento(quote); break;
            case 'o': strumento(oggetti); break;
            case 'n': strumento(nemici); break;
            case 'l': strumento(luci); break;
            case 'b': strumento(partenza); break;
            case '1': case '2': case '3': case '4': case '5': case '6': case '7': if (strumento_ == oggetti) gruppo_ = k - '1'; break;      // le famiglie degli oggetti
            case 'g': nomi_ = !nomi_; break;
            case 'r':
                if (incolla_) appunti_ = Bozza::ruota(appunti_);
                else if (preso_) b_.gesto("gira", 7000 + preso_.quale), b_.gira(preso_, b_.verso(preso_) + giro);
                else ang_ += giro, posto_.ang += giro;
                break;
            case 'm': if (incolla_) appunti_ = Bozza::specchia(appunti_); break;
            case 'c': {                                     // contagocce: prende ciò che c'è sotto il mouse
                if (!su_) break;
                const Preso q = b_.cerca(mx_, my_, 0.45f, vedi_luci_);
                const Cella& e = b_.mappa().at(cx_, cy_);
                if (q.che == Preso::oggetto && strumento_ != sala && strumento_ != superfici) oggetto_ = b_.mappa().oggetti[static_cast<std::size_t>(q.quale)].tipo, ang_ = b_.verso(q), strumento(oggetti);
                else if (q.che == Preso::nemico && strumento_ != sala && strumento_ != superfici) posto_ = b_.mappa().posti[static_cast<std::size_t>(q.quale)], posto_.ronda.clear(), strumento(nemici);
                else if (strumento_ == superfici) { const Materiale m = b_.campione(cx_, cy_); sup_ = dove_ == 0 ? m.lato : dove_ == 1 ? m.alto : dove_ == 2 ? m.pav : m.sof; }
                else { const Materiale m = b_.campione(cx_, cy_); if (e.muro) mat_.lato = m.lato, mat_.alto = m.alto; else mat_ = m; preset_ = -1; if (strumento_ != sala && strumento_ != muro) strumento(sala); }
                avvisa("Preso.");
                break;
            }
            case 'f': if (area_.vuota()) centra(static_cast<float>(b_.mappa().larghezza()) / 2, static_cast<float>(b_.mappa().altezza()) / 2); else centra(static_cast<float>(area_.x) + static_cast<float>(area_.w) / 2, static_cast<float>(area_.y) + static_cast<float>(area_.h) / 2); break;
            case t_piu: case '+': scala(q_ * 2); break;
            case t_meno: case '-': scala(q_ / 2); break;
            case t_canc: case t_indietro:
                if (preso_) { if (preso_.che != Preso::partenza) b_.gesto("togli"), b_.togli(preso_), preso_ = {}; else avvisa("La partenza si sposta, non si toglie."); }
                else if (!area_.vuota()) { b_.gesto("svuota"); if (!b_.svuota(area_)) b_.mura(area_, Sup::pietra, Sup::pietra_alta); }
                break;
            case t_esc:
                if (incolla_) incolla_ = false;
                else if (tappe_) tappe_ = false;
                else if (preso_ || !area_.vuota()) preso_ = {}, area_ = {};
                else if (pannello_ != p_strumento) pannello_ = p_strumento;
                else pannello_ = p_mappe, avvisa("Per uscire, in fondo al pannello: Torna al titolo.");
                break;
            case t_f1: pannello_ = pannello_ == p_aiuto ? p_strumento : p_aiuto; break;
            case t_f5: chiede_ = Chiede::prova, da_qui_ = in.maiusc && su_; break;
            case t_f6: chiede_ = Chiede::giro; break;
            case t_f7: pannello_ = p_controllo, riga_ = 0; break;
            default: break;
        }
    }
}

// --- il mouse sulla pianta --------------------------------------------------------------------------------------------

Punto Editor::accosta(const std::string& tipo, float x, float y) const {
    if (in_.ctrl) return {std::floor(x) + 0.5f, std::floor(y) + 0.5f, 0};
    const float r = (tipo.empty() ? 0.28f : std::max(0.10f, ingombro(tipo))) + 0.02f;
    const int a = static_cast<int>(std::floor(x)), b = static_cast<int>(std::floor(y));
    auto pieno = [&](int u, int v) { return !b_.mappa().dentro(u, v) || b_.mappa().at(u, v).muro; };
    const float fa = static_cast<float>(a), fb = static_cast<float>(b);
    if (pieno(a - 1, b)) x = std::max(x, fa + r);           // contro un muro ci si appoggia, non ci si entra
    if (pieno(a + 1, b)) x = std::min(x, fa + 1 - r);
    if (pieno(a, b - 1)) y = std::max(y, fb + r);
    if (pieno(a, b + 1)) y = std::min(y, fb + 1 - r);
    return {std::round(x * 32) / 32, std::round(y * 32) / 32, 0};
}

void Editor::tela(const Ingresso& in) {
    su_ = in.x >= CX && in.y >= CY && in.x < CX + CW && in.y < CY + CH;
    if (su_ && in.rotella && !preso_giu_) {                 // la rotella ingrandisce attorno al mouse
        const float x = static_cast<float>(in.x - CX + ox_) / static_cast<float>(q_), y = static_cast<float>(in.y - CY + oy_) / static_cast<float>(q_);
        const int n = std::clamp(in.rotella > 0 ? q_ * 2 : q_ / 2, 8, 64);
        ox_ = static_cast<int>(x * static_cast<float>(n)) - in.x + CX, oy_ = static_cast<int>(y * static_cast<float>(n)) - in.y + CY, q_ = n;
    }
    // si trascina la pianta col tasto destro, col centrale, o con la barra spaziatrice
    const bool pan = in.des || in.med || (in.spazio && in.sin);
    if (pan && su_ && !trascina_) trascina_ = true, sx_ = in.x, sy_ = in.y, x0_ = ox_, y0_ = oy_;
    if (trascina_) { ox_ = x0_ - (in.x - sx_), oy_ = y0_ - (in.y - sy_); if (!pan) trascina_ = false; }
    const Mappa& m = b_.mappa();
    const int margine = 120;
    ox_ = std::clamp(ox_, -CW + margine, m.larghezza() * q_ - margine), oy_ = std::clamp(oy_, -CH + margine, m.altezza() * q_ - margine);
    mx_ = std::clamp((static_cast<float>(in.x - CX + ox_) + 0.5f) / static_cast<float>(q_), 0.0f, static_cast<float>(m.larghezza()) - 0.01f);
    my_ = std::clamp((static_cast<float>(in.y - CY + oy_) + 0.5f) / static_cast<float>(q_), 0.0f, static_cast<float>(m.altezza()) - 0.01f);
    cx_ = static_cast<int>(mx_), cy_ = static_cast<int>(my_);
    const float u = mx_ - static_cast<float>(cx_), v = my_ - static_cast<float>(cy_);
    faccia_ = std::abs(u - 0.5f) > std::abs(v - 0.5f) ? (u < 0.5f ? 0 : 1) : (v < 0.5f ? 2 : 3);
    if (su_ && !m.at(cx_, cy_).muro) mira_ = {mx_, my_, m.at(cx_, cy_).piede()};
    if (!trascina_ && !(in.spazio && in.sin)) lavora(in);
}

void Editor::tocca(int x, int y) {
    const Mappa& m = b_.mappa();
    if (strumento_ == superfici) {
        const Dove d = static_cast<Dove>(dove_);
        if (!secchio_) { b_.stende({x, y, 1, 1}, sup_, d, m.at(x, y).muro ? faccia_ : -1); return; }
        // il secchio: tutta la zona che aveva la stessa superficie, fermandosi a muri e passaggi
        if (m.at(x, y).muro) return avvisa("Il secchio si versa dentro una sala.");
        auto quale = [&](const Cella& k) { return d == Dove::parete ? k.lato : d == Dove::alto ? k.alto : d == Dove::pavimento ? k.pav : k.sof; };
        const Sup era = quale(m.at(x, y));
        if (era == sup_ && d != Dove::parete) return;
        std::vector<char> visto(static_cast<std::size_t>(m.larghezza() * m.altezza()), 0);
        std::vector<std::pair<int, int>> v{{x, y}};
        visto[static_cast<std::size_t>(m.indice(x, y))] = 1;
        for (std::size_t k = 0; k < v.size(); ++k)
            for (int f = 0; f < 4; ++f) {
                const int a = v[k].first + DX[f], b = v[k].second + DY[f];
                if (!m.dentro(a, b) || visto[static_cast<std::size_t>(m.indice(a, b))] || m.at(a, b).muro || m.at(a, b).uso != Uso::niente || quale(m.at(a, b)) != era) continue;
                visto[static_cast<std::size_t>(m.indice(a, b))] = 1, v.push_back({a, b});
            }
        for (const auto& [a, b] : v) b_.stende({a, b, 1, 1}, sup_, d);
    }
}

void Editor::applica(const Area& a) {
    int n = 0;
    if (strumento_ == sala) b_.gesto("scava una sala"), n = b_.scava(a, mat_), avvisa(n ? std::to_string(a.w) + " × " + std::to_string(a.h) + " celle libere." : b_.perche());
    else if (strumento_ == muro) b_.gesto("alza un muro"), b_.mura(a, mat_.lato, mat_.alto);
    else if (strumento_ == quote) {
        const float s = in_.maiusc ? -passo_ : passo_;
        b_.gesto("quote");
        switch (forma_) {
            case 0: n = b_.quota(a, s, 0); break;
            case 1: n = b_.quota(a, 0, s); break;
            case 2: n = b_.scala(a, verso_, b_.mappa().at(std::clamp(verso_ == 0 ? a.x + a.w : a.x - (verso_ == 1), 0, b_.mappa().larghezza() - 1), std::clamp(verso_ == 2 ? a.y + a.h : a.y - (verso_ == 3), 0, b_.mappa().altezza() - 1)).muro ? 0.0f : b_.mappa().at(std::clamp(verso_ == 0 ? a.x + a.w : a.x - (verso_ == 1), 0, b_.mappa().larghezza() - 1), std::clamp(verso_ == 2 ? a.y + a.h : a.y - (verso_ == 3), 0, b_.mappa().altezza() - 1)).piede(), gradino_); break;
            case 5: n = b_.volta(a, in_.maiusc ? Cella::piana : a.w >= a.h ? Cella::lungo_x : Cella::lungo_y, rialzo_); break;
            case 6: n = b_.soletta(a, sotto_, in_.maiusc ? sotto_ : sopra_, sol_); break;
            case 7: n = b_.bagna(a, !in_.maiusc); break;
            case 8: n = b_.scopre(a, !in_.maiusc); break;
            default: break;
        }
        if (!n) avvisa("Qui non c'è niente da cambiare.");
    }
}

void Editor::lavora(const Ingresso& in) {
    const Mappa& m = b_.mappa();
    if (in.preme && su_) {
        preso_giu_ = true, gia_ = false, x0_ = cx_, y0_ = cy_, fx0_ = mx_, fy0_ = my_, sx_ = in.x, sy_ = in.y, ++tratto_, campo_ = 0, conferma_ = 0;
        if (incolla_) { b_.gesto("incolla"); if (!b_.incolla(appunti_, cx_ - appunti_.w / 2, cy_ - appunti_.h / 2)) avvisa(b_.perche()); preso_giu_ = false; return; }
        if (tappe_ && preso_.che == Preso::nemico) {        // una tappa della ronda
            const Cella& k = m.at(cx_, cy_);
            if (k.muro || k.tondo) avvisa("La ronda passa solo da celle libere.");
            else b_.gesto("ronda"), b_.cambia().posti[static_cast<std::size_t>(preso_.quale)].ronda.push_back({static_cast<float>(cx_) + 0.5f, static_cast<float>(cy_) + 0.5f, k.piede()});
            preso_giu_ = false;
            return;
        }
        if (strumento_ == seleziona) {
            const Preso q = b_.cerca(mx_, my_, std::max(0.30f, 7.0f / static_cast<float>(q_)), vedi_luci_);
            preso_ = q, sposta_ = false, pannello_ = p_strumento, tappe_ = false;
            if (q) { const Punto p = b_.punto(q); dx_ = p.x - mx_, dy_ = p.y - my_, area_ = {}; } else area_ = {cx_, cy_, 0, 0};
        }
        if (strumento_ == passaggi) { b_.gesto("passaggio"); constexpr Serra S[] = {Serra::nessuna, Serra::oro, Serra::argento, Serra::magnete}; if (!b_.passaggio(cx_, cy_, passaggio_ < 4 ? Passaggio::porta : static_cast<Passaggio>(passaggio_ - 3), passaggio_ < 4 ? S[passaggio_] : Serra::nessuna)) avvisa(b_.perche()); }
        if (strumento_ == comandi) { b_.gesto("comando"); constexpr Uso U[] = {Uso::leva, Uso::quadro, Uso::uscita, Uso::pompa, Uso::segnale}; if (!b_.comando(cx_, cy_, U[comando_], faccia_)) avvisa(b_.perche()); }
        if (strumento_ == quote && forma_ == 3) { b_.gesto("colonna"); if (!b_.colonna(cx_, cy_)) avvisa(b_.perche()); }
        if (strumento_ == quote && forma_ == 4) { b_.gesto("ringhiera"); if (!b_.ringhiera(cx_, cy_, faccia_)) avvisa(b_.perche()); }
        if (strumento_ == luci) { b_.gesto("luce"); Luce l = luce_; l.p.x = mx_, l.p.y = my_; if (!m.at(cx_, cy_).muro) l.p.z = std::min(l.p.z + m.at(cx_, cy_).piede(), m.at(cx_, cy_).sopra(mx_, my_) - 0.1f); if (b_.luce(l) < 0) avvisa(b_.perche()); }
    }
    if (preso_giu_ && in.sin) {
        if (strumento_ == superfici && !(gia_ && secchio_)) { if (!gia_ || cx_ != dx_ || cy_ != dy_) b_.gesto("superfici", 1000 + tratto_), tocca(cx_, cy_), gia_ = true, dx_ = static_cast<float>(cx_), dy_ = static_cast<float>(cy_); }
        if (strumento_ == seleziona && preso_ && (sposta_ || std::abs(in.x - sx_) + std::abs(in.y - sy_) > 3)) {
            sposta_ = true;
            const std::string tipo = preso_.che == Preso::oggetto ? m.oggetti[static_cast<std::size_t>(preso_.quale)].tipo : "";
            const Punto p = preso_.che == Preso::luce ? Punto{mx_ + dx_, my_ + dy_, 0} : accosta(tipo, mx_ + dx_, my_ + dy_);
            b_.gesto("sposta", 1000 + tratto_), b_.sposta(preso_, p.x, p.y);
        }
        if (strumento_ == seleziona && !preso_ && std::abs(in.x - sx_) + std::abs(in.y - sy_) > 3) area_ = Area::tra(x0_, y0_, cx_, cy_);
    }
    if (preso_giu_ && in.lascia) {
        preso_giu_ = false, b_.posa_penna();
        const bool tirato = std::hypot(static_cast<float>(in.x - sx_), static_cast<float>(in.y - sy_)) > 8;      // premi e trascina: il verso
        const float verso = std::atan2(my_ - fy0_, mx_ - fx0_);
        if (strumento_ == sala || strumento_ == muro || (strumento_ == quote && forma_ != 3 && forma_ != 4)) applica(Area::tra(x0_, y0_, cx_, cy_));
        if (strumento_ == oggetti) { const Punto p = accosta(oggetto_, fx0_, fy0_); b_.gesto("posa"); if (b_.posa(oggetto_, p.x, p.y, tirato ? verso : ang_) < 0) avvisa(b_.perche()); else if (tirato) ang_ = verso; }
        if (strumento_ == nemici) {
            Posto p = posto_;
            const Punto q = accosta("", fx0_, fy0_);
            p.p = q, p.ang = tirato ? verso : posto_.ang, posto_.ang = p.ang;
            b_.gesto("nemico");
            if (b_.nemico(p) < 0) avvisa(b_.perche());
        }
        if (strumento_ == partenza) { const Punto p = accosta("", fx0_, fy0_); b_.gesto("partenza"); if (!b_.partenza(p.x, p.y, tirato ? verso : m.partenza_ang)) avvisa(b_.perche()); }
        sposta_ = false;
    }
    if (!in.sin && !in.lascia) preso_giu_ = false;
}

// --- la pianta --------------------------------------------------------------------------------------------------------

// Un ritaglio di superficie alla copia ridotta giusta: pixel veri del gioco, mai interpolati
void Editor::tessera(int x0, int y0, int w, int h, const Immagine& im, int tinta, int livello, int du, int dv) {
    const Rettangolo& r = t_->ritaglio();
    const std::uint8_t* tav = s_->tabelle().luce(tinta, std::clamp(livello, 0, Tabelle::LIVELLI - 1), im.viva);
    const int k = q_ >= 64 ? 0 : q_ >= 32 ? 1 : 2;
    const bool ridotta = q_ < 128 && im.rw[k] > 0;
    const std::uint8_t* pix = ridotta ? im.ridotta[k].data() : im.pix.data();
    const int iw = ridotta ? im.rw[k] : im.w, ih = ridotta ? im.rh[k] : im.h, salto = std::max(1, iw / q_);
    for (int y = std::max(y0, r.y); y < std::min(y0 + h, r.y + r.h); ++y) {
        std::uint8_t* riga = t_->riga(y);
        const int v = ((y - y0 + dv) * salto) % ih;
        for (int x = std::max(x0, r.x); x < std::min(x0 + w, r.x + r.w); ++x)
            if (const std::uint8_t c0 = pix[static_cast<std::size_t>((((x - x0 + du) * salto) % iw) * ih + v)]; c0 != VUOTO) riga[x] = tav[c0];
    }
}

void Editor::freccia(int cx, int cy, float ang, int r, std::uint8_t col) {
    const float cs = std::cos(ang), sn = std::sin(ang), f = static_cast<float>(r);
    for (float l = -0.6f * f; l <= f; l += 0.5f)
        for (float w = -(f - l) * 0.42f; w <= (f - l) * 0.42f; w += 0.5f) t_->pixel(cx + static_cast<int>(std::lround(cs * l - sn * w)), cy + static_cast<int>(std::lround(sn * l + cs * w)), col);
}

void Editor::cella(int x, int y, int x0, int y0) {
    const Mappa& m = b_.mappa();
    const Cella& k = m.at(x, y);
    static const int NEUTRA = Tabelle::tinta(1, 1, 1), BAGNATA = Tabelle::tinta(0.45f, 1.0f, 1.15f), LUNA = Tabelle::tinta(0.6f, 0.8f, 1.3f);
    auto aperta = [&](int a, int b) { return m.dentro(a, b) && !m.at(a, b).muro; };
    if (k.muro) {
        bool vicino = false;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) vicino |= aperta(x + i, y + j);
        if (!vicino) { t_->rettangolo_pieno(x0, y0, q_, q_, c(Scena::inchiostro)); return; }
        tessera(x0, y0, q_, q_, s_->superficie(k.lato), NEUTRA, 13);
        const int g = std::max(2, q_ / 4);
        for (int f = 0; f < 4; ++f) {                       // la faccia che si vede, di taglio
            if (!aperta(x + DX[f], y + DY[f])) continue;
            const auto i = static_cast<std::size_t>(f);
            const Sup p = k.pelle[i] != Sup::niente ? k.pelle[i] : k.lato;
            const Immagine& im = s_->superficie(p);
            const int bx = f == 1 ? x0 + q_ - g : x0, by = f == 3 ? y0 + q_ - g : y0;
            if (f < 2) tessera(bx, y0, g, q_, im, NEUTRA, 46, q_ / 4);
            else tessera(x0, by, q_, g, im, NEUTRA, 46, 0, q_ / 4);
            const std::uint8_t filo = p == Sup::uscita ? c(Scena::verde) : p == Sup::leva ? c(Scena::bianco) : p == Sup::quadro ? c(Scena::rosso) : p == Sup::pompa ? c(Scena::ciano) : p == Sup::segnale ? c(Scena::ambra) : c(Scena::nero);
            const int n = comando(p) ? std::max(2, q_ / 8) : 1;
            if (f == 0) t_->rettangolo_pieno(x0, y0, n, q_, filo);
            else if (f == 1) t_->rettangolo_pieno(x0 + q_ - n, y0, n, q_, filo);
            else if (f == 2) t_->rettangolo_pieno(x0, y0, q_, n, filo);
            else t_->rettangolo_pieno(x0, y0 + q_ - n, q_, n, filo);
        }
        return;
    }
    const float piede = k.soletta() ? k.s1 : k.fondo();
    const int luce = std::clamp(static_cast<int>(31 + piede * 11), 12, 52);
    if (k.uso == Uso::segreto) {                            // sembra un muro, ma un filo dorato lo dice a chi disegna
        tessera(x0, y0, q_, q_, s_->superficie(k.lato), NEUTRA, 26);
        for (int i = 0; i < q_; i += 4) t_->rettangolo_pieno(x0 + i, y0, 2, 1, c(Scena::ambra)), t_->rettangolo_pieno(x0 + i, y0 + q_ - 1, 2, 1, c(Scena::ambra)), t_->rettangolo_pieno(x0, y0 + i, 1, 2, c(Scena::ambra)), t_->rettangolo_pieno(x0 + q_ - 1, y0 + i, 1, 2, c(Scena::ambra));
        return;
    }
    tessera(x0, y0, q_, q_, s_->superficie(k.soletta() ? k.sol : k.colata ? Sup::colata : k.pav), !k.soletta() && m.allagabile() && k.fondo() < m.acqua_alta ? BAGNATA : k.cielo ? LUNA : NEUTRA, k.colata ? 50 : luce);
    if (k.tondo) {
        const int r = q_ * 2 / 5, cx = x0 + q_ / 2, cy = y0 + q_ / 2;
        for (int j = -r; j <= r; ++j) { const int l = static_cast<int>(std::sqrt(static_cast<float>(r * r - j * j))); t_->linea_orizzontale(cx - l, cx + l, cy + j, c(j < -r / 3 ? Scena::osso : j < r / 3 ? Scena::grigio : Scena::fumo)); }
    }
    if (k.porta != Cella::piana || k.uso == Uso::saracinesca) {
        const bool lx = k.porta == Cella::lungo_x || (k.uso == Uso::saracinesca && aperta(x - 1, y));
        const int g = std::max(3, q_ / 4);
        if (lx) tessera(x0 + (q_ - g) / 2, y0, g, q_, s_->superficie(k.lato), NEUTRA, 48, q_ / 3);
        else tessera(x0, y0 + (q_ - g) / 2, q_, g, s_->superficie(k.lato), NEUTRA, 48, 0, q_ / 3);
        const std::uint8_t segno = k.uso == Uso::saracinesca ? c(Scena::bianco) : k.serra == Serra::oro ? c(Scena::ambra) : k.serra == Serra::argento ? c(Scena::ciano) : k.serra == Serra::magnete ? c(Scena::rosso) : c(Scena::nero);
        const int l = std::max(2, q_ / 6);
        if (k.serra != Serra::nessuna || k.uso == Uso::saracinesca) t_->rettangolo_pieno(x0 + (q_ - l) / 2 - 1, y0 + (q_ - l) / 2 - 1, l + 2, l + 2, c(Scena::nero)), t_->rettangolo_pieno(x0 + (q_ - l) / 2, y0 + (q_ - l) / 2, l, l, segno);
    }
    // un salto di quota si legge dal bordo: chiaro sopra, scuro sotto
    for (int f = 0; f < 4; ++f) {
        const int a = x + DX[f], b = y + DY[f];
        if (k.ringhiera >> f & 1) {
            if (f < 2) t_->rettangolo_pieno(f == 0 ? x0 : x0 + q_ - 2, y0, 2, q_, c(Scena::osso));
            else t_->rettangolo_pieno(x0, f == 2 ? y0 : y0 + q_ - 2, q_, 2, c(Scena::osso));
        }
        if (!m.dentro(a, b)) continue;
        const Cella& v = m.at(a, b);
        if (v.muro) { if (f == 0) t_->linea_verticale(x0, y0, y0 + q_ - 1, c(Scena::nero)); if (f == 2) t_->linea_orizzontale(x0, x0 + q_ - 1, y0, c(Scena::nero)); continue; }
        const float d = piede - (v.soletta() ? v.s1 : v.fondo());
        if (d < 0.05f || v.uso != Uso::niente) continue;
        const std::uint8_t e = c(d > 0.38f ? Scena::bianco : Scena::osso);
        if (f == 0) t_->linea_verticale(x0, y0, y0 + q_ - 1, e);
        else if (f == 1) t_->linea_verticale(x0 + q_ - 1, y0, y0 + q_ - 1, e);
        else if (f == 2) t_->linea_orizzontale(x0, x0 + q_ - 1, y0, e);
        else t_->linea_orizzontale(x0, x0 + q_ - 1, y0 + q_ - 1, e);
    }
    if (k.soletta()) t_->cornice(x0 + 1, y0 + 1, q_ - 2, q_ - 2, c(Scena::grigio));
    if (strumento_ == quote && q_ >= 32) {
        char r[16];
        const bool soffitti = forma_ == 1 || forma_ == 5;
        std::snprintf(r, sizeof r, "%.2f", static_cast<double>(soffitti ? k.c : piede));
        if (soffitti || piede != 0 || q_ >= 64) s_->piccolo.disegna(*t_, x0 + q_ / 2, y0 + q_ / 2 - 3, r, c(soffitti ? Scena::ciano : Scena::bianco), Allinea::centro, c(Scena::nero));
    } else if (q_ >= 16) t_->pixel(x0, y0, c(Scena::grigio));
}

void Editor::soldato(const Posto& p, bool scelto) {
    const int cx = px(p.p.x), cy = py(p.p.y), r = std::clamp(q_ / 2, 4, 14);
    const Scena::Colore k = capo(p.tipo) ? Scena::rosso : p.tipo == Tipo::ss ? Scena::azzurro : p.tipo == Tipo::ufficiale ? Scena::bianco : p.tipo == Tipo::mutante ? Scena::verde : p.tipo == Tipo::cane ? Scena::ambra : Scena::osso;
    if (scelto || tappe_) {                                  // il giro di ronda
        Punto da = p.p;
        for (std::size_t i = 0; scelto && i < p.ronda.size(); ++i) t_->linea(px(da.x), py(da.y), px(p.ronda[i].x), py(p.ronda[i].y), c(Scena::ambra)), da = p.ronda[i];
        if (scelto && p.ronda.size() > 1) t_->linea(px(da.x), py(da.y), px(p.ronda[0].x), py(p.ronda[0].y), c(Scena::ambra));
        for (std::size_t i = 0; scelto && i < p.ronda.size(); ++i) t_->rettangolo_pieno(px(p.ronda[i].x) - 2, py(p.ronda[i].y) - 2, 5, 5, c(Scena::ambra));
    }
    freccia(cx + static_cast<int>(std::cos(p.ang) * static_cast<float>(r) * 0.9f), cy + static_cast<int>(std::sin(p.ang) * static_cast<float>(r) * 0.9f), p.ang, std::max(3, r / 2), c(k));
    if (q_ >= 32) {
        const std::string n = p.tipo == Tipo::cane ? "oggetto.cane_fermo.0" : figura(p.tipo) + ".fermo.0";
        s_->icona(*t_, n, cx, cy, q_ - 2, q_ - 2);
    } else {
        for (int j = -r / 2; j <= r / 2; ++j) t_->linea_orizzontale(cx - r / 2 + (std::abs(j) == r / 2), cx + r / 2 - (std::abs(j) == r / 2), cy + j, c(k));
        t_->pixel(cx, cy, c(Scena::nero));
    }
    if (p.rinforzo) t_->cornice(cx - r - 1, cy - r - 1, 2 * r + 3, 2 * r + 3, c(Scena::rosso));
    if (p.dorme && q_ >= 16) s_->piccolo.disegna(*t_, cx + r - 2, cy - r - 2, "z", c(Scena::ciano), Allinea::sinistra, c(Scena::nero));
    int n = 0;
    for (const std::string& a : p.addosso)
        if (a.starts_with("chiave") || a == "dispaccio" || a == "combinazione") t_->rettangolo_pieno(cx - r + 4 * n, cy + r - 3, 3, 3, c(a == "chiave_oro" ? Scena::ambra : a == "chiave_argento" ? Scena::ciano : a == "dispaccio" ? Scena::bianco : Scena::verde)), ++n;
}

void Editor::cose() {
    const Mappa& m = b_.mappa();
    auto vede = [&](const Punto& p) { const int x = px(p.x), y = py(p.y); return x > CX - 40 && y > CY - 40 && x < CX + CW + 40 && y < CY + CH + 40; };
    // prima ciò che sta a terra, poi ciò che pende
    for (const bool alto : {false, true})
        for (const Oggetto& o : m.oggetti) {
            if (!vede(o.p) || sta_appeso(o.tipo) != alto) continue;
            const int x = px(o.p.x), y = py(o.p.y);
            if (q_ < 16) { t_->rettangolo_pieno(x - 1, y - 1, 3, 3, c(alto ? Scena::ambra : ingombro(o.tipo) > 0 ? Scena::osso : Scena::verde)); continue; }
            const int l = ingombro(o.tipo) > 0.2f || alto ? q_ - 2 : std::max(12, q_ * 2 / 3);
            s_->icona(*t_, o.tipo.starts_with("cassa") ? "cassa" : o.tipo == "chiave_argento" ? "chiave_arg" : o.tipo == "munizioni" ? "caricatore" : o.tipo == "medicina" ? "cura" : o.tipo == "fiamma" ? "fiamma.3" : o.tipo == "vapore" ? "vapore.5" : o.tipo == "reperto" ? "r_clessidra" : o.tipo == "veste" || o.tipo == "giubba" ? "giubba_tela" : figura_lavoro(o.tipo, 0), x, y, l, l);
        }
    for (std::size_t k = 0; k < m.posti.size(); ++k) if (vede(m.posti[k].p) || preso_ == Preso{Preso::nemico, static_cast<int>(k)}) soldato(m.posti[k], preso_ == Preso{Preso::nemico, static_cast<int>(k)});
    if (vedi_luci_ && q_ >= 16)
        for (std::size_t k = 0; k < m.luci.size(); ++k) {
            const Luce& l = m.luci[k];
            if (!vede(l.p)) continue;
            const bool scelta = preso_ == Preso{Preso::luce, static_cast<int>(k)};
            const float f = std::max({l.r, l.g, l.b, 0.1f});
            const std::uint8_t col = s_->tabelle().vicino(static_cast<int>(255 * l.r / f), static_cast<int>(255 * l.g / f), static_cast<int>(255 * l.b / f));
            const int x = px(l.p.x), y = py(l.p.y), r = strumento_ == luci || scelta ? 4 : 2;
            t_->linea_orizzontale(x - r, x + r, y, col), t_->linea_verticale(x, y - r, y + r, col);
            if (r == 4) t_->linea(x - 3, y - 3, x + 3, y + 3, col), t_->linea(x - 3, y + 3, x + 3, y - 3, col);
            if (scelta) for (int a = 0; a < 180; ++a) if (a % 3) t_->pixel(x + static_cast<int>(std::cos(static_cast<float>(a) * PI / 90) * l.raggio * static_cast<float>(q_)), y + static_cast<int>(std::sin(static_cast<float>(a) * PI / 90) * l.raggio * static_cast<float>(q_)), col);
        }
    if (vede(m.partenza)) {
        const int r = std::clamp(q_ / 2, 5, 14), x = px(m.partenza.x), y = py(m.partenza.y);
        freccia(x, y, m.partenza_ang, r + 2, c(Scena::nero)), freccia(x, y, m.partenza_ang, r, c(Scena::verde));
    }
}

void Editor::spettro() {
    const bool passo = static_cast<int>(ora_ * 6) % 2;
    auto formiche = [&](const Area& a, std::uint8_t col) {     // il tratteggio che cammina
        const int x0 = CX + a.x * q_ - ox_, y0 = CY + a.y * q_ - oy_, w = a.w * q_, h = a.h * q_, da = static_cast<int>(ora_ * 12) % 8;
        for (int i = 0; i < w; ++i) if ((i + da) % 8 < 5) t_->pixel(x0 + i, y0, col), t_->pixel(x0 + w - 1 - i, y0 + h - 1, col);
        for (int i = 0; i < h; ++i) if ((i + da) % 8 < 5) t_->pixel(x0 + w - 1, y0 + i, col), t_->pixel(x0, y0 + h - 1 - i, col);
    };
    if (!area_.vuota()) formiche(area_, c(Scena::ambra));
    if (preso_) { const Punto p = b_.punto(preso_); const int r = std::max(6, q_ / 2 + 2); if (passo || !preso_giu_) t_->cornice(px(p.x) - r, py(p.y) - r, 2 * r + 1, 2 * r + 1, c(Scena::ambra)); }
    if (!su_ || trascina_) return;
    const Mappa& m = b_.mappa();
    const int x0 = CX + cx_ * q_ - ox_, y0 = CY + cy_ * q_ - oy_;
    auto misura = [&](const Area& a) { s_->piccolo.disegna(*t_, std::min(in_.x + 14, CX + CW - 60), std::max(CY + 4, in_.y - 12), std::to_string(a.w) + " × " + std::to_string(a.h), c(Scena::bianco), Allinea::sinistra, c(Scena::nero)); };
    if (incolla_) {
        const int ax = cx_ - appunti_.w / 2, ay = cy_ - appunti_.h / 2;
        for (int y = 0; y < appunti_.h; ++y)
            for (int x = 0; x < appunti_.w; ++x)
                if (const Cella& k = appunti_.celle[static_cast<std::size_t>(y * appunti_.w + x)]; !k.muro) tessera(CX + (ax + x) * q_ - ox_, CY + (ay + y) * q_ - oy_, q_, q_, s_->superficie(k.pav), Tabelle::tinta(1, 1, 1), 40);
        formiche({ax, ay, appunti_.w, appunti_.h}, c(Scena::ambra)), misura({0, 0, appunti_.w, appunti_.h});
        return;
    }
    const bool trascinabile = strumento_ == sala || strumento_ == muro || (strumento_ == quote && forma_ != 3 && forma_ != 4);
    if (trascinabile) {
        const Area a = preso_giu_ ? Area::tra(x0_, y0_, cx_, cy_) : Area{cx_, cy_, 1, 1};
        formiche(a, c(strumento_ == muro ? Scena::rosso : Scena::verde));
        if (preso_giu_) misura(a);
    } else if (strumento_ == passaggi) {
        auto libera = [&](int a, int b) { return m.dentro(a, b) && !m.at(a, b).muro; };
        const bool ox = libera(cx_ - 1, cy_) && libera(cx_ + 1, cy_) && !libera(cx_, cy_ - 1) && !libera(cx_, cy_ + 1), oy = libera(cx_, cy_ - 1) && libera(cx_, cy_ + 1) && !libera(cx_ - 1, cy_) && !libera(cx_ + 1, cy_);
        t_->cornice(x0, y0, q_, q_, c(ox || oy ? Scena::verde : Scena::rosso));
    } else if (strumento_ == comandi || (strumento_ == superfici && m.at(cx_, cy_).muro) || (strumento_ == quote && forma_ == 4)) {
        const int g = std::max(2, q_ / 5);
        t_->cornice(x0, y0, q_, q_, c(Scena::grigio));
        if (faccia_ < 2) t_->rettangolo_pieno(faccia_ ? x0 + q_ - g : x0, y0, g, q_, c(Scena::verde));
        else t_->rettangolo_pieno(x0, faccia_ == 3 ? y0 + q_ - g : y0, q_, g, c(Scena::verde));
    } else if (strumento_ == oggetti || strumento_ == nemici || strumento_ == partenza) {
        const std::string tipo = strumento_ == oggetti ? oggetto_ : "";
        const Punto p = preso_giu_ ? accosta(tipo, fx0_, fy0_) : accosta(tipo, mx_, my_);
        const float a = preso_giu_ && std::hypot(static_cast<float>(in_.x - sx_), static_cast<float>(in_.y - sy_)) > 8 ? std::atan2(my_ - fy0_, mx_ - fx0_) : strumento_ == oggetti ? ang_ : strumento_ == nemici ? posto_.ang : m.partenza_ang;
        if (strumento_ == nemici) { Posto q = posto_; q.p = p, q.ang = a, soldato(q, false); }
        else {
            const int l = std::max(12, q_ - 2);
            if (strumento_ == oggetti) s_->icona(*t_, oggetto_.starts_with("cassa") ? "cassa" : oggetto_ == "chiave_argento" ? "chiave_arg" : oggetto_ == "fiamma" ? "fiamma.3" : oggetto_ == "vapore" ? "vapore.5" : oggetto_ == "reperto" ? "r_clessidra" : oggetto_ == "veste" ? "giubba_tela" : oggetto_, px(p.x), py(p.y), l, l);
            freccia(px(p.x) + static_cast<int>(std::cos(a) * static_cast<float>(l) * 0.7f), py(p.y) + static_cast<int>(std::sin(a) * static_cast<float>(l) * 0.7f), a, 5, c(Scena::verde));
        }
    } else t_->cornice(x0, y0, q_, q_, c(Scena::osso));
}

void Editor::pianta() {
    const Mappa& m = b_.mappa();
    const int a = std::max(0, ox_ / q_), b = std::max(0, oy_ / q_), d = std::min(m.larghezza() - 1, (ox_ + CW) / q_), e = std::min(m.altezza() - 1, (oy_ + CH) / q_);
    for (int y = b; y <= e; ++y) for (int x = a; x <= d; ++x) cella(x, y, CX + x * q_ - ox_, CY + y * q_ - oy_);
    t_->cornice(CX - ox_ - 1, CY - oy_ - 1, m.larghezza() * q_ + 2, m.altezza() * q_ + 2, c(Scena::fumo));
    cose();
    if (nomi_ && q_ >= 16)
        for (const Sala& s : m.sale) if (s.w * q_ > s_->piccolo.misura(s.nome) + 4) s_->piccolo.disegna(*t_, CX + (2 * s.x + s.w) * q_ / 2 - ox_, CY + s.y * q_ - oy_ + 4, s.nome, c(Scena::osso), Allinea::centro, c(Scena::nero));
    spettro();
}

// --- la riga in fondo -------------------------------------------------------------------------------------------------

void Editor::stato() {
    Tela& t = *t_;
    t.rettangolo_pieno(0, CY + CH, LARGHEZZA_TELA, ALTEZZA_TELA - CY - CH, c(Scena::inchiostro)), t.linea_orizzontale(0, LARGHEZZA_TELA - 1, CY + CH, c(Scena::fumo));
    const Mappa& m = b_.mappa();
    const Cella& k = m.at(cx_, cy_);
    char r[160];
    if (k.muro) std::snprintf(r, sizeof r, "%d,%d  muro di %s", cx_, cy_, nome(b_.campione(cx_, cy_).lato));
    else std::snprintf(r, sizeof r, "%d,%d  da %.2f a %.2f  %s", cx_, cy_, static_cast<double>(k.piede()), static_cast<double>(k.c + (k.volta != Cella::piana ? k.rialzo : 0)), nome(k.pav));
    if (su_) s_->piccolo.disegna(t, 8, CY + CH + 7, r, c(Scena::grigio));
    if (da_avviso_ < 0) da_avviso_ = ora_;
    const bool fresco = !avviso_.empty() && ora_ - da_avviso_ < 4.0;
    static const std::vector<std::string> COME{
        "Clic su una cosa: la scegli e la trascini. Trascina sul vuoto: scegli un'area.", "Trascina un rettangolo per scavare. C copia il materiale sotto il mouse.", "Trascina un rettangolo: torna muro, con tutto ciò che c'era.",
        "Clic su un muro sottile fra due sale.", "Clic sulla faccia del muro, dal lato della sala.", "Passa col mouse premuto. Sui muri conta il lato più vicino.", "Trascina un'area. Con MAIUSC il contrario.",
        "Clic per posare, trascina per dare il verso. R gira, CTRL al centro della cella.", "Clic per posare, trascina per dire dove guarda.", "Clic per accendere. Le lampade posate hanno già la loro luce.", "Clic, e trascina nel verso in cui si guarda."};
    const std::string testo = fresco ? avviso_ : !aiuto_.empty() ? aiuto_ : incolla_ ? "Clic per incollare. R gira, M specchia, ESC lascia." : tappe_ ? "Clic sulle tappe della ronda, nell'ordine. ESC finisce." : COME[static_cast<std::size_t>(strumento_)];
    s_->piccolo.disegna(t, LARGHEZZA_TELA - 12, CY + CH + 7, testo, c(fresco ? Scena::ambra : Scena::osso), Allinea::destra);
}

}  // namespace officina
