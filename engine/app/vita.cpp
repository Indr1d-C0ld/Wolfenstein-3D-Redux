// La vita del complesso, vista e ascoltata: quale gesto disegnare per ogni faccenda, i sottotitoli di chi parla, le notizie sulla pianta.
#include <algorithm>
#include <cmath>

#include "scena.hpp"

namespace officina {

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
// Spezza un testo in righe che stanno in `largo`
std::vector<std::string> righe(const Carattere& f, const std::string& testo, int largo) {
    std::vector<std::string> v(1);
    for (std::size_t i = 0; i < testo.size();) {
        const std::size_t j = std::min(testo.find(' ', i), testo.size());
        const std::string parola = testo.substr(i, j - i);
        if (!v.back().empty() && f.misura(v.back() + " " + parola) > largo) v.emplace_back();
        v.back() += (v.back().empty() ? "" : " ") + parola, i = j + 1;
    }
    return v;
}
}  // namespace

// Il nome della figura senza la vista. Ognuno ha il suo ritmo: due che mangiano alla stessa tavola non alzano il cucchiaio insieme
std::string figura_faccenda(const Mondo& m, std::size_t i) {
    const Guardia& a = m.guardie[i];
    const Turno& t = a.turno;
    if (a.tipo == Tipo::mutante || capo(a.tipo)) return "";
    const int qui = m.tempo + static_cast<int>(i) * 97;
    auto due = [&](int giro, int alto) { return qui % giro < alto ? "1" : "0"; };         // `alto` tic su `giro` nel secondo quadro
    if (a.tipo == Tipo::cane) return a.viva() && t.fa == Faccenda::dorme && !a.cammina ? std::string("oggetto.cane_cuccia") + due(190, 80) : "";
    const std::string suo = figura(a.tipo) + ".";
    if (m.a_letto(a)) return suo + (a.viva() ? std::string("letto") + due(210, 95) : "letto0");
    if (!a.viva() || a.brucia > 0) return "";
    if (t.alza > 6 && (t.da == Faccenda::dorme || t.da == Faccenda::siede || t.da == Faccenda::mangia || t.da == Faccenda::scrive || t.da == Faccenda::ripara)) return suo + "alza";
    if (a.fase != Fase::ronda || a.allertata || a.cammina || a.braccio || a.gamba) return "";
    if (t.saluta > 0) return suo + "saluta";
    const std::string su = t.cosa >= 0 ? m.cose[static_cast<std::size_t>(t.cosa)].nome : "";
    // chi sta parlando muove le mani, chi ascolta no
    int voce = 0;                                           // 0 non parla con nessuno, 1 ascolta, 2 parla
    for (const Colloquio& c : m.colloqui)
        if (c.a == static_cast<int>(i) || c.b == static_cast<int>(i)) voce = c.righe.empty() ? ((m.tempo / 160 + c.a) % 2 ? c.a : c.b) == static_cast<int>(i) ? 2 : 1 : c.di_chi() == static_cast<int>(i) ? 2 : 1;
    const std::string discorso = voce < 2 ? "parla0" : m.tempo / 46 % 3 ? "parla1" : "parla2";
    switch (t.fa) {
        case Faccenda::siede:
            if (su == "panca") return suo + "panca" + (voce ? "0" : qui % 1900 < 1200 ? "1" : "0");
            return suo + (su == "tavola" ? std::string("siede") + due(520, 150) : discorso);
        case Faccenda::mangia: return suo + (su == "tavola" ? "mangia" : "rancio") + due(130, 46);
        case Faccenda::scrive: return suo + (su == "tavola" ? "scrive" : "carte") + (su == "tavola" ? due(48, 22) : due(260, 90));
        case Faccenda::beve: return suo + (qui % 150 < 96 ? "beve" : "fermo");
        case Faccenda::scalda: return suo + "scalda" + due(230, 80);
        case Faccenda::fuma: return suo + "fuma" + due(300, 62);
        case Faccenda::parla: return suo + discorso;
        case Faccenda::lava: return suo + "lava" + due(110, 44);
        case Faccenda::ripara: return suo + "ripara" + due(64, 24);
        case Faccenda::riaccende: return suo + "accende";
        case Faccenda::ispeziona: case Faccenda::cambio: return voce ? suo + discorso : "";
        default: return voce == 2 ? suo + discorso : "";
    }
}

void Scena::sottotitoli(Tela& t, const Mondo& m) const {
    const Colloquio* c = m.ascoltato();
    if (!c || imp.sottotitoli == 0 || c->righe.empty()) return;
    const Carattere& f = imp.sottotitoli == 1 ? piccolo : medio;
    const int passo = imp.sottotitoli == 1 ? 11 : 19, largo = imp.sottotitoli == 1 ? 420 : 620;
    auto chi = [&](const Dialogo::Riga& r) -> const Guardia& { return m.guardie[static_cast<std::size_t>(r.altro && c->b >= 0 ? c->b : c->a)]; };
    int y = H - 118;
    // quella di adesso sotto, quella di prima sopra, spenta: si segue il filo anche se si è guardato altrove
    for (int k = c->riga; k >= std::max(0, c->riga - 1); --k) {
        const Dialogo::Riga& r = c->righe[static_cast<std::size_t>(k)];
        const bool ora = k == c->riga;
        const std::string nome = chi(r).cognome + ":";
        const int rientro = f.misura(nome + " "), n = f.misura(r.testo);
        const std::vector<std::string> v = righe(f, r.testo, largo - rientro);
        int w = 0;
        for (const std::string& s : v) w = std::max(w, f.misura(s));
        const int h = static_cast<int>(v.size()) * passo + 8, x = W / 2 - (std::min(w, n) + rientro) / 2;
        y -= h;
        vela(t, x - 10, y - 2, w + rientro + 20, h - 2);
        if (ora && r.svela) t.rettangolo_pieno(x - 10, y - 2, 2, h - 2, ui_[verde]);      // questa vale la pena di sentirla
        f.disegna(t, x, y + 2, nome, ui_[ora ? (r.altro ? ciano : ambra) : grigio], Allinea::sinistra, ui_[nero]);
        for (std::size_t j = 0; j < v.size(); ++j) f.disegna(t, x + rientro, y + 2 + static_cast<int>(j) * passo, v[j], ui_[ora ? bianco : grigio], Allinea::sinistra, ui_[nero]);
        y -= 2;
    }
}

// Un orecchio per ogni notizia: verde finché serve, grigio quando ci si è arrivati. Accanto, che cosa si è saputo
void Scena::pianta_note(Tela& t, const Mondo& m, int x0, int y0, int q) const {
    constexpr const char* ORECCHIO[] = {".#####.", "#.....#", "#.###.#", "#.#..##", "...##..", "...#...", "..##..."};
    int riga = 0;
    for (const Nota& n : m.note) {
        const std::uint8_t c = ui_[n.usata ? grigio : verde];
        const int x = x0 + static_cast<int>(n.p.x * static_cast<float>(q)), y = y0 + static_cast<int>(n.p.y * static_cast<float>(q));
        auto segna = [&](int px, int py) { for (int j = 0; j < 7; ++j) for (int i = 0; i < 7; ++i) if (ORECCHIO[j][i] == '#') t.pixel(px + i, py + j, c); };
        t.rettangolo_pieno(x - 5, y - 5, 11, 11, ui_[inchiostro]), t.cornice(x - 5, y - 5, 11, 11, c), segna(x - 3, y - 3);
        if (n.usata) continue;
        const auto k = static_cast<std::size_t>(std::max(0, n.dato));
        std::string s;
        switch (n.di) {
            case Argomento::chiave: s = "chiave: " + m.guardie[k].cognome; break;
            case Argomento::cassa: s = "cassa"; break;
            case Argomento::segreto: s = "passaggio"; break;
            case Argomento::leva: s = "leva"; break;
            case Argomento::lavoro: s = mansione(m.impegno.quale).titolo; break;
            case Argomento::comando: s = m.guardie[k].chi; break;
            default: break;
        }
        const std::string dove = m.dove(n.p);
        segna(W - 48 - 7, H - 99 + riga * 11), piccolo.disegna(t, W - 60, H - 99 + riga * 11, s + ", " + dove, ui_[bianco], Allinea::destra, ui_[nero]), ++riga;
    }
}

std::vector<int> Scena::raccolte(const Carriera& c) {
    std::vector<int> v;
    const Copione& q = copione();
    for (int a = 0; a < static_cast<int>(Argomento::QUANTI); ++a)
        for (std::size_t k = 0; k < q.dialoghi.size(); ++k)
            if (static_cast<int>(q.dialoghi[k].di) == a && std::binary_search(c.voci.begin(), c.voci.end(), q.dialoghi[k].sigla)) v.push_back(static_cast<int>(k));
    return v;
}

// A sinistra gli argomenti con le conversazioni sentite, a destra quella scelta. I nomi e le stanze erano di quella notte: qui restano nel vago
void Scena::voci(Tela& t, const Carriera& c, int voce) const {
    const Copione& q = copione();
    const std::vector<int> v = raccolte(c);
    const std::vector<std::pair<std::string, std::string>> vaghe = {{"chi", "quel tale"}, {"colore", "d'oro"}, {"dove", "laggiù"}, {"capo", "il comandante"}, {"quale", "quella cosa"}, {"ora", "2:40"}};
    constexpr int X = 372, L = W - X - 48, ALTO = 392, RIGA = 13;
    targa(t, 32, 60, 316, ALTO + 16, 2), targa(t, X - 12, 60, L + 28, ALTO + 16, 2);
    // ogni argomento ha la sua riga, anche se non se n'è sentita nessuna: si vede quante ne mancano
    struct Riga { int argomento, dialogo; };
    std::vector<Riga> righe_;
    int qui = 0;
    for (int a = 0, n = 0; a < static_cast<int>(Argomento::QUANTI); ++a) {
        righe_.push_back({a, -1});
        for (const int k : v) if (static_cast<int>(q.dialoghi[static_cast<std::size_t>(k)].di) == a) { if (n++ == voce) qui = static_cast<int>(righe_.size()); righe_.push_back({a, k}); }
    }
    const int quante = ALTO / RIGA, da = std::clamp(qui - quante / 2, 0, std::max(0, static_cast<int>(righe_.size()) - quante));
    for (int r = da; r < std::min(static_cast<int>(righe_.size()), da + quante); ++r) {
        const Riga& g = righe_[static_cast<std::size_t>(r)];
        const int y = 70 + (r - da) * RIGA;
        const auto a = static_cast<Argomento>(g.argomento);
        if (g.dialogo < 0) {
            const auto sentiti = std::count_if(v.begin(), v.end(), [&](int k) { return q.dialoghi[static_cast<std::size_t>(k)].di == a; });
            piccolo.disegna(t, 44, y, titolo(a), ui_[sentiti ? ambra : grigio]), piccolo.disegna(t, 334, y, std::to_string(sentiti) + " di " + std::to_string(q.quanti(a)), ui_[sentiti == q.quanti(a) ? verde : grigio], Allinea::destra);
            continue;
        }
        if (r == qui) t.rettangolo_pieno(40, y - 3, 300, RIGA, ui_[fumo]), t.rettangolo_pieno(40, y - 3, 3, RIGA, ui_[ambra]);
        std::string s = riempi(q.dialoghi[static_cast<std::size_t>(g.dialogo)].righe.front().testo, vaghe);
        if (piccolo.misura(s) > 270) {                      // tagliata, senza spezzare una lettera accentata
            do s.pop_back(); while (!s.empty() && (piccolo.misura(s + "...") > 270 || s.back() == ' ' || (static_cast<unsigned char>(s.back()) & 0x80)));
            s += "...";
        }
        piccolo.disegna(t, 54, y, s, ui_[r == qui ? bianco : osso]);
    }
    medio.disegna(t, 32, 474, std::to_string(v.size()) + " di " + std::to_string(q.dialoghi.size()) + " conversazioni", ui_[ambra], Allinea::sinistra, ui_[nero]);
    piccolo.disegna(t, W - 32, 480, std::to_string(c.conto(Conto::ascoltate)) + " ascoltate in tutto, " + std::to_string(c.conto(Conto::notizie)) + " notizie andate a segno", ui_[grigio], Allinea::destra);
    if (v.empty() || voce < 0 || voce >= static_cast<int>(v.size())) {
        a_capo(t, "Ancora nessuna. Quando non sanno che ci sei, i soldati parlano: di turni, di chiavi, di chi comanda, di te. Avvicinati al buio, senza farti vedere, e lasciali finire. Chi rivela qualcosa di vero te lo segna sulla pianta.", X, 74, L, ui_[osso]);
        return;
    }
    const Dialogo& d = q.dialoghi[static_cast<std::size_t>(v[static_cast<std::size_t>(voce)])];
    medio.disegna(t, X, 74, titolo(d.di), ui_[ambra], Allinea::sinistra, ui_[nero]);
    int y = 104;
    for (const Dialogo::Riga& r : d.righe) {
        const std::string s = riempi(r.testo, vaghe);
        const int rientro = r.altro ? 40 : 0;
        const std::vector<std::string> pezzi = righe(medio, s, L - 52);
        t.rettangolo_pieno(X + rientro, y, 2, static_cast<int>(pezzi.size()) * 19 - 4, ui_[r.svela ? verde : r.altro ? ciano : ambra]);
        for (const std::string& p : pezzi) medio.disegna(t, X + rientro + 10, y, p, ui_[r.svela ? bianco : osso], Allinea::sinistra, ui_[nero]), y += 19;
        y += 9;
    }
    if (notizia(d.di)) piccolo.disegna(t, X, 60 + ALTO, "In verde ciò che valeva la pena di sentire.", ui_[grigio]);
}

}  // namespace officina
