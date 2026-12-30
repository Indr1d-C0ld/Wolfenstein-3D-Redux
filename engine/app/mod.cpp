#include "mod.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

#include "archivio.hpp"
#include "grafica/png.hpp"
#include "nucleo/mappa.hpp"
#include "scena.hpp"

namespace officina {

namespace fs = std::filesystem;

namespace {
constexpr int W = LARGHEZZA_TELA, H = ALTEZZA_TELA;
constexpr std::size_t PESO = 16u << 20, QUANTI_FILE = 6000;
constexpr const char* CADUTA = "con questa accesa l'ultimo avvio si è fermato: l'ho spenta";
std::mutex serratura;
std::shared_ptr<const Coperte>& in_uso() { static std::shared_ptr<const Coperte> c = std::make_shared<const Coperte>(); return c; }

std::string testo_di(const fs::path& p) { const std::u8string s = p.u8string(); return {s.begin(), s.end()}; }      // su Windows i nomi sono a sedici bit
std::vector<std::uint8_t> byte_di(const fs::path& p) {
    std::error_code e;
    const auto n = fs::file_size(p, e);
    if (e) throw std::runtime_error("non si legge");
    if (n > PESO) throw std::runtime_error("pesa più di 16 MB");
    std::ifstream f(p, std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    if (!f && b.empty() && n) throw std::runtime_error("non si legge");
    return b;
}
std::string lettere_di(const fs::path& p) { const auto b = byte_di(p); std::string s(b.begin(), b.end()); return s.starts_with("\xef\xbb\xbf") ? s.substr(3) : s; }
// I file di una cartella con una di queste estensioni, in ordine di nome: lo stesso su ogni sistema
std::vector<fs::path> elenco(const fs::path& c, std::initializer_list<const char*> quali) {
    std::vector<fs::path> v;
    std::error_code e;
    for (fs::directory_iterator k(c, e), fine; !e && k != fine && v.size() < QUANTI_FILE; k.increment(e)) {
        std::error_code q;
        if (k->is_regular_file(q) && std::any_of(quali.begin(), quali.end(), [&](const char* x) { return k->path().extension() == x; })) v.push_back(k->path());
    }
    std::sort(v.begin(), v.end());
    return v;
}
std::string pulito(std::string s, std::size_t massimo) {    // una riga sola, senza segni che sciupino lo schermo
    std::erase_if(s, [](char c) { return static_cast<unsigned char>(c) < 32; });
    while (!s.empty() && s.back() == ' ') s.pop_back();
    if (s.size() > massimo) { s.resize(massimo); while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xc0) == 0x80) s.pop_back(); if (!s.empty() && static_cast<unsigned char>(s.back()) >= 0xc0) s.pop_back(); }
    return s;
}
std::string quante(int n, const char* una, const char* tante) { return std::to_string(n) + " " + (n == 1 ? una : tante); }
}  // namespace

std::shared_ptr<const Coperte> coperte() { const std::lock_guard<std::mutex> l(serratura); return in_uso(); }
void coperte(std::shared_ptr<const Coperte> c) {
    in_vigore(c ? c->regole : di_serie());
    const std::lock_guard<std::mutex> l(serratura);
    in_uso() = c ? std::move(c) : std::make_shared<const Coperte>();
}

bool prima_di(const std::string& a, const std::string& b) {
    auto numeri = [](const std::string& s) { std::array<int, 3> v{}; const char* p = s.data(); const char* f = p + s.size(); for (int& n : v) { p = std::from_chars(p, f, n).ptr; if (p == f || *p != '.') break; ++p; } return v; };
    return numeri(a) < numeri(b);
}

Palette leggi_palette(const std::string& file) {
    const fs::path p(file);
    const auto b = byte_di(p);
    Palette r;
    if (p.extension() == ".pal") {
        if (b.size() != 768) throw std::runtime_error("un .pal ha 768 byte, tre per colore");
        for (std::size_t i = 0; i < 256; ++i) r.imposta(static_cast<int>(i), {b[3 * i], b[3 * i + 1], b[3 * i + 2]});
        return r;
    }
    std::istringstream in(std::string(b.begin(), b.end()));
    std::string riga;
    std::getline(in, riga);
    if (!riga.starts_with("GIMP Palette")) throw std::runtime_error("non è una palette di GIMP");
    int n = 0;
    while (n < 256 && std::getline(in, riga)) {
        std::istringstream q(riga);
        int c[3];
        if (!(q >> c[0] >> c[1] >> c[2])) continue;
        for (const int k : c) if (k < 0 || k > 255) throw std::runtime_error("ha un colore fuori da 0-255");
        r.imposta(n++, {static_cast<std::uint8_t>(c[0]), static_cast<std::uint8_t>(c[1]), static_cast<std::uint8_t>(c[2])});
    }
    if (n < 16) throw std::runtime_error("ha " + std::to_string(n) + " colori: ne servono almeno 16");
    for (int k = n; k < 256; ++k) r.imposta(k, r.rgb(k % n));
    return r;
}

Risorse::Grezza riduci(const std::vector<std::uint8_t>& rgba, int w, int h) {
    Risorse::Grezza g{};
    g.w = w, g.h = h, g.ax = w / 2, g.ay = h;
    const std::size_t n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    g.pix.assign(n, VUOTO);
    for (int passo = 0;; ++passo) {                         // finché i colori non ci stanno, si fondono i più vicini
        const int taglio = passo ? 1 << passo : 1;
        auto stringi = [&](std::uint8_t c) { return passo ? static_cast<std::uint32_t>(std::min(255, (c + taglio / 2) / taglio * taglio)) : std::uint32_t{c}; };
        std::unordered_map<std::uint32_t, std::uint8_t> voce;
        g.pal.clear();
        bool troppi = false;
        for (std::size_t i = 0; i < n && !troppi; ++i) {
            const std::uint8_t* q = &rgba[4 * i];
            std::uint8_t dove = VUOTO;
            if (q[3] >= 128) {
                const std::uint32_t c = stringi(q[0]) << 16 | stringi(q[1]) << 8 | stringi(q[2]);
                const auto [k, nuovo] = voce.try_emplace(c, static_cast<std::uint8_t>(voce.size()));
                if (nuovo && voce.size() > 250) { troppi = true; break; }
                if (nuovo) for (int s : {16, 8, 0}) g.pal.push_back(static_cast<std::uint8_t>(c >> s));
                dove = k->second;
            }
            g.pix[i % static_cast<std::size_t>(w) * static_cast<std::size_t>(h) + i / static_cast<std::size_t>(w)] = dove;
        }
        if (!troppi) break;
    }
    if (g.pal.empty()) g.pal = {0, 0, 0};
    return g;
}

Officina_mod::Officina_mod(std::string sua, std::string del_gioco, std::string scelte, std::string versione)
    : sua_(std::move(sua)), del_gioco_(std::move(del_gioco)), scelte_(std::move(scelte)), versione_(std::move(versione)) { cerca(); }

void Officina_mod::guaio(std::size_t k, const std::string& s) {
    if (k >= v_.size()) return;
    auto& g = v_[k].guai;
    if (g.size() < 40 && std::find(g.begin(), g.end(), s) == g.end()) g.push_back(s);
}

Mod Officina_mod::leggi(const std::string& cartella, bool del_gioco) const {
    Mod m;
    const fs::path c(cartella);
    m.cartella = cartella, m.del_gioco = del_gioco, m.id = m.nome = testo_di(c.filename());
    std::error_code e;
    if (fs::exists(c / "mod.txt", e)) {
        try {
            std::istringstream in(lettere_di(c / "mod.txt"));
            int n = 0;
            for (std::string riga; std::getline(in, riga);) {
                ++n;
                std::istringstream p(riga);
                std::string che, v;
                if (!(p >> che) || che[0] == ';') continue;
                std::getline(p >> std::ws, v);
                v = pulito(v, che == "descrizione" ? 400 : 60);
                if (che == "nome") { if (!v.empty()) m.nome = pulito(v, 34); }
                else if (che == "autore") m.autore = v;
                else if (che == "versione") m.versione = pulito(v, 16);
                else if (che == "gioco") m.gioco = v;
                else if (che == "descrizione") m.descrizione += (m.descrizione.empty() ? "" : " ") + v;
                else if (che == "richiede") { if (!v.empty()) m.richiede.push_back(v); }
                else m.guai.push_back("mod.txt, riga " + std::to_string(n) + ": non conosco «" + pulito(che, 30) + "»");
            }
        } catch (const std::exception& q) { m.guai.push_back(std::string("mod.txt: ") + q.what()); }
    } else m.guai.push_back("manca mod.txt: il nome è quello della cartella");
    m.immagini = static_cast<int>(elenco(c / "immagini", {".png"}).size()), m.suoni = static_cast<int>(elenco(c / "suoni", {".wav"}).size());
    m.palette = static_cast<int>(elenco(c / "palette", {".pal", ".gpl"}).size()), m.mappe = static_cast<int>(elenco(c / "mappe", {".map"}).size());
    if (fs::exists(c / "regole.txt", e)) try {                // un file tutto spento, come quello di una mod nuova, non conta
        Regole prova = di_serie();
        const Esito_regole r = applica(prova, lettere_di(c / "regole.txt"));
        m.regole = r.cambiate > 0 || !r.guai.empty();
    } catch (const std::exception& q) { m.guai.push_back(std::string("regole.txt: ") + q.what()); }
    if (fs::exists(c / "voci.txt", e)) try {
        Copione prova;
        const auto guai = leggi_voci(lettere_di(c / "voci.txt"), prova);
        m.voci = static_cast<int>(prova.dialoghi.size() + !guai.empty());      // anche se è tutto sbagliato va letto, per dirlo
    } catch (const std::exception& q) { m.guai.push_back(std::string("voci.txt: ") + q.what()); }
    if (!m.gioco.empty() && prima_di(versione_, m.gioco)) m.rotta = true, m.guai.push_back("vuole Officina " + m.gioco + " o successiva: questa è la " + versione_);
    return m;
}

void Officina_mod::cerca() {
    std::vector<Mod> trovate;
    for (const auto& [dove, nostra] : {std::pair<std::string, bool>{del_gioco_, true}, {sua_, false}}) {
        if (dove.empty()) continue;
        std::vector<fs::path> c;
        std::error_code e;
        for (fs::directory_iterator k(dove, e), fine; !e && k != fine && c.size() < 500; k.increment(e)) { std::error_code q; if (k->is_directory(q)) c.push_back(k->path()); }
        std::sort(c.begin(), c.end());
        for (const fs::path& p : c) {
            Mod m = leggi(p.string(), nostra);
            if (const auto k = std::find_if(trovate.begin(), trovate.end(), [&](const Mod& q) { return q.id == m.id; }); k != trovate.end()) *k = m;      // chi gioca può rifare una mod del gioco
            else trovate.push_back(std::move(m));
        }
    }
    std::vector<std::pair<std::string, bool>> ordine;       // com'erano, o com'erano l'ultima volta
    if (!v_.empty()) for (const Mod& m : v_) ordine.push_back({m.id, m.accesa});
    else if (std::ifstream f(scelte_); f) for (std::string r; std::getline(f, r);) if (r.size() > 2 && (r[0] == '+' || r[0] == '-')) ordine.push_back({r.substr(2), r[0] == '+'});
    v_.clear();
    for (const auto& [id, si] : ordine)
        if (const auto k = std::find_if(trovate.begin(), trovate.end(), [&](const Mod& q) { return q.id == id; }); k != trovate.end()) k->accesa = si && !k->rotta, v_.push_back(std::move(*k)), trovate.erase(k);
    for (Mod& m : trovate) v_.push_back(std::move(m));
    legami();
}

void Officina_mod::legami() {
    for (std::size_t k = 0; k < v_.size(); ++k) {
        std::erase_if(v_[k].guai, [](const std::string& s) { return s.starts_with("richiede "); });
        if (!v_[k].accesa) continue;
        for (const std::string& r : v_[k].richiede) {
            const auto q = std::find_if(v_.begin(), v_.end(), [&](const Mod& m) { return m.id == r; });
            if (q == v_.end()) guaio(k, "richiede «" + r + "», che non c'è");
            else if (!q->accesa) guaio(k, "richiede «" + q->nome + "», che è spenta");
            else if (static_cast<std::size_t>(q - v_.begin()) > k) guaio(k, "richiede «" + q->nome + "», che deve stare più in alto");
        }
    }
}

bool Officina_mod::cambia(std::size_t k) {
    if (k >= v_.size() || (v_[k].rotta && !v_[k].accesa)) return false;
    v_[k].accesa = !v_[k].accesa, legami();
    std::erase_if(v_[k].guai, [](const std::string& s) { return s == CADUTA; });      // chi la riaccende lo sa
    return true;
}
std::vector<std::string> Officina_mod::spegni(const std::vector<std::string>& chi) {
    std::vector<std::string> nomi;
    for (std::size_t k = 0; k < v_.size(); ++k)
        if (v_[k].accesa && std::find(chi.begin(), chi.end(), v_[k].id) != chi.end()) v_[k].accesa = false, nomi.push_back(v_[k].nome), guaio(k, CADUTA);
    legami();
    return nomi;
}
std::vector<std::string> Officina_mod::chi_accese() const {
    std::vector<std::string> v;
    for (const Mod& m : v_) if (m.accesa) v.push_back(m.id);
    return v;
}
bool Officina_mod::sposta(std::size_t k, int verso) {
    const std::size_t a = k + static_cast<std::size_t>(verso);
    if (k >= v_.size() || a >= v_.size()) return false;
    std::swap(v_[k], v_[a]), legami();
    return true;
}
void Officina_mod::rapporto() const {
    std::error_code e;
    if (!fs::exists(sua_, e)) return;
    std::ofstream f(fs::path(sua_) / "avvisi.txt", std::ios::binary);
    f << "Officina " << versione_ << "\n";
    for (const Mod& m : v_) if (m.accesa || m.rotta) { f << "\n" << m.nome << " (" << m.id << ")\n"; for (const std::string& s : m.guai) f << "  " << s << "\n"; if (m.guai.empty()) f << "  tutto a posto\n"; }
}
bool Officina_mod::scrivi() const {
    if (scelte_.empty()) return false;
    std::string s;
    for (const Mod& m : v_) s += (m.accesa ? "+ " : "- ") + m.id + "\n";
    return scrivi_sicuro(scelte_, s).empty();
}
std::string Officina_mod::accese(bool solo_regole) const {
    std::string s;
    for (const Mod& m : v_) if (m.accesa && (!solo_regole || m.regole)) s += (s.empty() ? "" : ", ") + m.nome;
    return s;
}

std::shared_ptr<const Coperte> Officina_mod::prepara(const std::function<void(const std::string&)>& prima) {
    auto c = std::make_shared<Coperte>();
    for (std::size_t k = 0; k < v_.size(); ++k) {
        Mod& m = v_[k];
        if (!m.accesa) continue;
        if (prima) prima(m.id);
        const fs::path d(m.cartella);
        // il punto che sta a terra o nella mano: nome x y, in punti dall'angolo in alto a sinistra; «luce» se brilla al buio
        struct Ancora { int x, y; bool viva; };
        std::map<std::string, Ancora> ancore;
        std::error_code e;
        if (fs::exists(d / "immagini/ancore.txt", e)) {
            try {
                std::istringstream in(lettere_di(d / "immagini/ancore.txt"));
                int n = 0;
                for (std::string riga; std::getline(in, riga);) {
                    ++n;
                    std::istringstream p(riga);
                    std::string nome, luce;
                    Ancora a{};
                    if (!(p >> nome) || nome[0] == ';') continue;
                    if (!(p >> a.x >> a.y) || std::abs(a.x) > PNG_LATO || std::abs(a.y) > PNG_LATO) { guaio(k, "ancore.txt, riga " + std::to_string(n) + ": servono nome, x e y"); continue; }
                    a.viva = p >> luce && luce == "luce", ancore[nome] = a;
                }
            } catch (const std::exception& q) { guaio(k, std::string("ancore.txt: ") + q.what()); }
        }
        std::size_t punti = 0;
        for (const fs::path& p : elenco(d / "immagini", {".png"})) {
            try {
                const Png q = leggi_png(byte_di(p));
                punti += static_cast<std::size_t>(q.w) * static_cast<std::size_t>(q.h);
                if (punti > 200u << 20) { guaio(k, "immagini: sono troppe, oltre 200 milioni di punti"); break; }
                Coperte::Figura f{testo_di(p.stem()), riduci(q.rgba, q.w, q.h), false, k};
                if (const auto a = ancore.find(f.nome); a != ancore.end()) f.g.ax = a->second.x, f.g.ay = a->second.y, f.g.viva = a->second.viva, f.ancora = true;
                c->figure.push_back(std::move(f));
            } catch (const std::exception& q) { guaio(k, "immagini/" + testo_di(p.filename()) + ": " + q.what()); }
        }
        for (const fs::path& p : elenco(d / "suoni", {".wav"})) c->suoni[testo_di(p.stem())] = p.string();
        for (const fs::path& p : elenco(d / "palette", {".pal", ".gpl"})) try { c->palette[testo_di(p.stem())] = leggi_palette(p.string()); } catch (const std::exception& q) { guaio(k, "palette/" + testo_di(p.filename()) + ": " + q.what()); }
        for (const fs::path& p : elenco(d / "mappe", {".map"}))
            try { const Mappa q = Mappa::carica(p.string()); c->mappe.push_back({p.string(), pulito(q.titolo.empty() ? testo_di(p.stem()) : q.titolo, 40)}); } catch (const std::exception& q) { guaio(k, "mappe/" + testo_di(p.filename()) + ": " + q.what()); }
        if (m.regole) try {
            const Esito_regole r = applica(c->regole, lettere_di(d / "regole.txt"));
            for (const std::string& s : r.guai) guaio(k, s);
            c->cambia_regole |= r.cambiate > 0;
        } catch (const std::exception& q) { guaio(k, std::string("regole.txt: ") + q.what()); }
        if (m.voci) try {
            for (const std::string& s : leggi_voci(lettere_di(d / "voci.txt"), c->voci)) guaio(k, s);
        } catch (const std::exception& q) { guaio(k, std::string("voci.txt: ") + q.what()); }
    }
    return c;
}
std::vector<std::string> usa_voci(const std::string& dati, const Coperte& c) {
    Copione tutto;
    std::vector<std::string> guai;
    try { guai = leggi_voci(lettere_di(fs::path(dati) / "voci.txt"), tutto); } catch (const std::exception& q) { guai.push_back(std::string("voci.txt: ") + q.what()); }
    for (const Dialogo& d : c.voci.dialoghi)
        if (const int k = tutto.quale(d.sigla); k >= 0) tutto.dialoghi[static_cast<std::size_t>(k)] = d;
        else tutto.dialoghi.push_back(d);
    copione(std::move(tutto));
    return guai;
}

// Tabelle e strati di lavoro, che nessuna mod può coprire: non si offrono e non si copiano
static bool interna(const std::string& n) { return n.starts_with("tinta.") || n.starts_with("veste.") || n.starts_with("sg."); }
int estrai(const std::string& dati, const std::string& prefisso, const std::string& cartella, bool gruppo) {
    Risorse r;
    for (const char* s : FILE_SERIE) r.leggi(dati + "/serie/" + s);      // solo ciò che il gioco distribuisce
    fs::create_directories(cartella);
    int n = 0;
    std::map<std::string, std::string> righe;               // chi copia due gruppi nella stessa cartella tiene le ancore di tutti e due
    if (std::ifstream f(cartella + "/ancore.txt", std::ios::binary); f) for (std::string s; std::getline(f, s);) if (!s.empty()) righe[s.substr(0, s.find(' '))] = s;
    for (const std::string& nome : r.nomi()) {
        if (!nome.starts_with(prefisso) || (gruppo && nome.size() > prefisso.size() && nome[prefisso.size()] != '.') || interna(nome)) continue;
        const Risorse::Grezza& g = *r.grezza(nome);
        Png p{g.w, g.h, std::vector<std::uint8_t>(static_cast<std::size_t>(g.w) * static_cast<std::size_t>(g.h) * 4)};
        for (std::size_t x = 0, i = 0; x < static_cast<std::size_t>(g.w); ++x)
            for (std::size_t y = 0; y < static_cast<std::size_t>(g.h); ++y, ++i) {
                const std::size_t q = 3 * static_cast<std::size_t>(g.pix[i]), o = 4 * (y * static_cast<std::size_t>(g.w) + x);
                if (g.pix[i] == VUOTO || q + 2 >= g.pal.size()) continue;
                p.rgba[o] = g.pal[q], p.rgba[o + 1] = g.pal[q + 1], p.rgba[o + 2] = g.pal[q + 2], p.rgba[o + 3] = 255;
            }
        const auto b = scrivi_png(p);
        std::ofstream f(cartella + "/" + nome + ".png", std::ios::binary);
        if (!f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()))) throw std::runtime_error("non riesco a scrivere in " + cartella);
        righe[nome] = nome + " " + std::to_string(g.ax) + " " + std::to_string(g.ay) + (g.viva ? " luce" : ""), ++n;
    }
    std::ofstream ancore(cartella + "/ancore.txt", std::ios::binary);
    for (const auto& [nome, s] : righe) ancore << s << "\n";
    return n;
}

std::vector<Raccolta_m> materiali(const std::string& dati) {
    std::vector<Raccolta_m> v;
    for (const auto& [che, est] : {std::pair{"suoni", ".wav"}, {"palette", ".pal"}, {"mappe", ".map"}}) {
        Raccolta_m g{che, {}, false};
        for (const fs::path& p : elenco(fs::path(dati) / che, {est})) g.voci.push_back(testo_di(p.stem()));
        if (!g.voci.empty()) v.push_back(std::move(g));
    }
    if (std::error_code e; fs::exists(fs::path(dati) / "voci.txt", e)) v.push_back({"voci", {"voci"}, false});
    Risorse r;
    for (const char* s : FILE_SERIE) r.leggi(dati + "/serie/" + s);
    std::map<std::string, std::vector<std::string>> m;
    for (std::string& n : r.nomi()) {                       // «arma.fucile.colpo0» sta in «arma.fucile», «mattone.v1» in «mattone»
        const auto a = n.find('.'), b = a == n.npos ? a : n.find('.', a + 1);
        const bool numero = a != n.npos && (std::isdigit(static_cast<unsigned char>(n[a + 1])) || (n[a + 1] == 'v' && n.size() == a + 3));
        if (!interna(n)) m[numero ? n.substr(0, a) : n.substr(0, b)].push_back(std::move(n));
    }
    for (auto& [n, voci] : m) v.push_back({n, std::move(voci)});
    return v;
}
int copia(const std::string& dati, const Raccolta_m& g, const std::string& cartella) {
    if (g.immagini) return estrai(dati, g.nome, cartella, true);
    fs::create_directories(cartella);
    if (g.nome == "voci") return fs::copy_file(fs::path(dati) / "voci.txt", fs::path(cartella) / "voci.txt", fs::copy_options::overwrite_existing);
    const std::string est = g.nome == "suoni" ? ".wav" : g.nome == "palette" ? ".pal" : ".map";
    int n = 0;
    for (const std::string& s : g.voci) n += fs::copy_file(fs::path(dati) / g.nome / (s + est), fs::path(cartella) / (s + est), fs::copy_options::overwrite_existing);
    return n;
}

std::string Officina_mod::nuova() {
    std::error_code e;
    fs::create_directories(sua_, e);
    fs::path d;
    int n = 1;
    do d = fs::path(sua_) / ("mia-mod-" + std::to_string(n)); while (fs::exists(d, e) && ++n < 1000);
    for (const char* s : {"immagini", "suoni", "palette", "mappe"}) if (fs::create_directories(d / s, e); e) return "";
    std::ofstream f(d / "mod.txt", std::ios::binary);
    f << "nome La mia mod " << n << "\nautore \nversione 1.0\ngioco " << versione_ << "\ndescrizione Che cosa cambia, in due righe.\n; richiede nome-di-una-cartella\n";
    std::ofstream r(d / "regole.txt", std::ios::binary);
    r << "; Le misure di armi, nemici, ambiente e fisica, com'è il gioco adesso. Togli il ; davanti a ciò che vuoi cambiare.\n; I tempi sono in settantesimi di secondo, le distanze in caselle, i decimali col punto.\n\n" << officina::scrivi(di_serie(), true);
    std::ofstream l(d / "LEGGIMI.txt", std::ios::binary);
    l << "Una mod di Officina\n\n"
         "mod.txt      nome, autore, versione e descrizione, come si leggono nel gioco\n"
         "immagini/    PNG col nome dell'immagine che coprono, per esempio mattone.png\n"
         "             Le superfici sono 128 x 128. ancore.txt dice il punto d'appoggio: nome x y\n"
         "suoni/       WAV a 16 bit col nome del suono che coprono, per esempio leva.wav\n"
         "palette/     .pal di 768 byte o .gpl di GIMP, per esempio castello.gpl\n"
         "mappe/       le mappe fatte con l'editor: compaiono in Un livello solo\n"
         "regole.txt   le misure di armi, nemici, ambiente e fisica\n"
         "voci.txt     quello che i soldati si dicono, scritto come il voci.txt del gioco\n\n"
         "I materiali del gioco da cui partire si guardano e si copiano dalla pagina Mod, tasto C:\n"
         "finiscono nella cartella «materiali», accanto a quella delle mod, col nome giusto e le ancore.\n"
         "Da terminale fa lo stesso  officina --estrai arma.fucile\n\n"
         "Il gioco dice nella pagina Mod che cosa non va, file per file. R rilegge le cartelle.\n";
    return f.flush() && r.flush() && l.flush() ? d.string() : "";
}

// --- la pagina ----------------------------------------------------------------------------------------------------------
int Scena::sotto_m(int quanti, int riga, int scorre, int x, int y) const {
    if (x < 20 || x >= 400 || y < 78 || y >= 78 + RIGHE_M * RIGA_M) return -1;
    const int k = scorre + (y - 78) / riga;
    return k < quanti ? k : -1;
}
void Scena::materiali(Tela& t, const std::vector<Raccolta_m>& v, int voce, int scorre, double ora, const std::string& detto) const {
    vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 30, "I MATERIALI DEL GIOCO", ui_[bianco], Allinea::sinistra, ui_[nero]);
    targa(t, 20, 70, 380, RIGHE_M * RIGA_M + 16, 2), targa(t, 412, 70, W - 436, RIGHE_M * RIGA_M + 16, 2);
    const int n = static_cast<int>(v.size()), alto = RIGHE_M * RIGA_M;
    for (int k = scorre; k < std::min(n, scorre + RIGHE_C); ++k) {
        const Raccolta_m& g = v[static_cast<std::size_t>(k)];
        const int y = 78 + (k - scorre) * RIGA_C;
        const bool qui = k == voce;
        if (qui) t.rettangolo_pieno(20, y, 372, RIGA_C - 1, ui_[fumo]), t.rettangolo_pieno(20, y, 3, RIGA_C - 1, ui_[ambra]);
        piccolo.disegna(t, 36, y + 5, g.nome, ui_[qui ? bianco : g.immagini ? osso : ambra]);
        piccolo.disegna(t, 384, y + 5, g.immagini ? quante(static_cast<int>(g.voci.size()), "immagine", "immagini") : quante(static_cast<int>(g.voci.size()), "file", "file"), ui_[grigio], Allinea::destra);
    }
    if (n > RIGHE_C) t.rettangolo_pieno(394, 78, 3, alto, ui_[inchiostro]), t.rettangolo_pieno(394, 78 + (alto - 12) * scorre / std::max(1, n - RIGHE_C), 3, 12, ui_[grigio]);
    if (voce >= 0 && voce < n) {
        const Raccolta_m& g = v[static_cast<std::size_t>(voce)];
        constexpr int X = 430, L = W - 472;
        medio.disegna(t, X, 84, g.nome, ui_[bianco], Allinea::sinistra, ui_[nero]);
        if (g.immagini) {
            std::size_t k = static_cast<std::size_t>(ora * 4.0) % g.voci.size();
            for (std::size_t q = 0; q < g.voci.size(); ++q, k = (k + 1) % g.voci.size()) if (const Immagine* im = ris_.trova(g.voci[k]); im && im->w > 2) break;      // i fotogrammi vuoti si saltano
            const std::string& nome = g.voci[k];
            if (const Immagine* im = ris_.trova(nome)) {
                const int s = std::clamp(std::min(L / std::max(1, im->w), 290 / std::max(1, im->h)), 1, 4), x = X + L / 2 - im->w * s / 2, y = 116 + 145 - im->h * s / 2;
                if (im->w <= L && im->h <= 300) Resa::immagine(t, *im, x, y, s, nullptr);
                else {                                       // le più grandi si vedono ridotte, un punto ogni tanti
                    const int d = std::max((im->w + L - 1) / L, (im->h + 299) / 300);
                    for (int i = 0; i < im->w / d; ++i) for (int j = 0; j < im->h / d; ++j) if (const std::uint8_t e = im->colonna(i * d)[j * d]; e != VUOTO) t.pixel(X + L / 2 - im->w / d / 2 + i, 261 - im->h / d / 2 + j, e);
                }
                piccolo.disegna(t, X, 426, nome, ui_[osso]);
                piccolo.disegna(t, X + L, 426, std::to_string(im->w) + " x " + std::to_string(im->h) + "   ancora " + std::to_string(im->ax) + " " + std::to_string(im->ay), ui_[grigio], Allinea::destra);
            }
        } else {
            std::string s;
            for (const std::string& q : g.voci) s += (s.empty() ? "" : "  ") + q;
            a_capo(t, s, X, 116, L, ui_[osso]);
        }
    }
    targa(t, 20, 446, W - 44, 58, 2);
    a_capo(t, detto.empty() ? "Queste sono le cose che una mod può coprire, col nome che deve avere il file. INVIO ne copia un gruppo in una cartella, da ritoccare." : detto, 34, 456, W - 76, ui_[detto.empty() ? osso : ambra]);
    piccolo.disegna(t, 32, H - 20, "SU E GIÙ  scegli   PAG SU e PAG GIÙ  venti alla volta   INVIO  copia il gruppo   O  apri la cartella   ESC  torna alle mod", ui_[osso]);
}
void Scena::mod(Tela& t, const std::vector<Mod>& v, int voce, int scorre, const std::string& detto, bool cambiate, bool regole) const {
    vela(t, 0, 0, W, H);
    grande.disegna(t, 32, 30, "MOD", ui_[bianco], Allinea::sinistra, ui_[nero]);
    const auto accese = std::count_if(v.begin(), v.end(), [](const Mod& m) { return m.accesa; });
    medio.disegna(t, 100, 38, v.empty() ? "nessuna" : std::to_string(accese) + " di " + std::to_string(v.size()) + (accese == 1 ? " accesa" : " accese"), ui_[ambra], Allinea::sinistra, ui_[nero]);
    targa(t, 20, 70, 380, RIGHE_M * RIGA_M + 16, 2), targa(t, 412, 70, W - 436, RIGHE_M * RIGA_M + 16, 2);
    const int n = static_cast<int>(v.size());
    if (v.empty()) a_capo(t, "Una mod è una cartella con immagini, suoni, palette, mappe e regole tue. Premi N per farne una da cui partire, O per aprire la cartella dove si mettono quelle degli altri.", 36, 86, 340, ui_[osso]);
    for (int k = scorre; k < std::min(n, scorre + RIGHE_M); ++k) {
        const Mod& m = v[static_cast<std::size_t>(k)];
        const int y = 78 + (k - scorre) * RIGA_M;
        const bool qui = k == voce;
        if (qui) t.rettangolo_pieno(20, y, 378, RIGA_M - 2, ui_[fumo]), t.rettangolo_pieno(20, y, 3, RIGA_M - 2, ui_[ambra]);
        t.cornice(34, y + 8, 14, 14, ui_[m.rotta ? fumo : qui ? bianco : osso]);
        if (m.accesa) t.rettangolo_pieno(37, y + 11, 8, 8, ui_[verde]);
        medio.disegna(t, 58, y + 1, m.nome, ui_[m.rotta ? grigio : m.accesa ? bianco : osso]);
        piccolo.disegna(t, 58, y + 22, m.rotta ? "non si può accendere" : m.del_gioco ? "del gioco" : m.autore.empty() ? m.id : m.autore, ui_[grigio]);
        if (!m.guai.empty()) piccolo.disegna(t, 386, y + 22, quante(static_cast<int>(m.guai.size()), "avviso", "avvisi"), ui_[m.accesa || m.rotta ? rosso : grigio], Allinea::destra);
        else if (m.regole) piccolo.disegna(t, 386, y + 22, "regole", ui_[grigio], Allinea::destra);
    }
    if (n > RIGHE_M) { const int alto = RIGHE_M * RIGA_M; t.rettangolo_pieno(394, 78, 3, alto, ui_[inchiostro]), t.rettangolo_pieno(394, 78 + alto * scorre / n, 3, std::max(6, alto * RIGHE_M / n), ui_[grigio]); }
    if (voce >= 0 && voce < n) {
        const Mod& m = v[static_cast<std::size_t>(voce)];
        constexpr int X = 430, L = W - 472;
        medio.disegna(t, X, 84, m.nome, ui_[bianco], Allinea::sinistra, ui_[nero]);
        std::string chi = m.autore.empty() ? "" : "di " + m.autore;
        if (!m.versione.empty()) chi += (chi.empty() ? "versione " : ", versione ") + m.versione;
        piccolo.disegna(t, X, 106, chi.empty() ? "cartella " + m.id : chi, ui_[grigio]);
        int y = a_capo(t, m.descrizione.empty() ? "Nessuna descrizione." : m.descrizione, X, 126, L, ui_[osso]) + 8;
        std::string che;
        auto voci = [&](int quanti, const char* una, const char* tante) { if (quanti) che += (che.empty() ? "" : ", ") + quante(quanti, una, tante); };
        voci(m.immagini, "immagine", "immagini"), voci(m.suoni, "suono", "suoni"), voci(m.palette, "palette", "palette"), voci(m.mappe, "mappa", "mappe"), voci(m.voci, "dialogo", "dialoghi");
        if (m.regole) che += che.empty() ? "regole" : " e regole";
        t.linea_orizzontale(X, X + L - 1, y, ui_[fumo]);
        y = a_capo(t, che.empty() ? "La cartella è ancora vuota." : "Contiene " + che + ".", X, y + 10, L, ui_[bianco]) + 4;
        if (m.regole) y = a_capo(t, "Cambia le misure di armi, nemici, ambiente o fisica: con le regole accese si gioca su una copia della carriera, e la tua resta com'è.", X, y, L, ui_[ambra]) + 4;
        if (!m.guai.empty()) {
            piccolo.disegna(t, X, y + 6, "CHE COSA NON VA", ui_[rosso]), y += 22;
            const int fondo = 70 + RIGHE_M * RIGA_M - 14;
            for (std::size_t k = 0; k < m.guai.size(); ++k) {
                if (y > fondo - 24 && k + 1 < m.guai.size()) { piccolo.disegna(t, X, y, "e " + quante(static_cast<int>(m.guai.size() - k), "altro", "altri") + ": l'elenco intero è in avvisi.txt", ui_[grigio]); break; }
                y = a_capo(t, m.guai[k], X, y, L, ui_[osso]) + 3;
            }
        }
    }
    targa(t, 20, 446, W - 44, 58, 2);
    a_capo(t, !detto.empty() ? detto : cambiate ? "Le scelte entrano in vigore quando esci da questa pagina: il livello di sfondo si prepara da capo." : "Se due mod cambiano la stessa cosa vale quella più in basso.", 34, 456, W - 76, ui_[detto.empty() && !cambiate ? osso : ambra]);
    if (regole) piccolo.disegna(t, W - 40, 38, "regole cambiate: si gioca su una copia della carriera", ui_[ambra], Allinea::destra);
    piccolo.disegna(t, 32, H - 20, "SU E GIÙ  scegli   INVIO  accendi o spegni   PAG SU e PAG GIÙ  ordine   N  nuova   C  materiali   O  apri la cartella   R  rileggi   ESC  fatto", ui_[osso]);
}

}  // namespace officina
