#include "archivio.hpp"

#include <array>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace officina {

namespace fs = std::filesystem;

namespace {
// Vero anche per un collegamento che non porta a niente, e quando non si riesce nemmeno a guardare: nel dubbio, c'è
bool esiste(const std::string& file) {
    std::error_code e;
    return fs::symlink_status(file, e).type() != fs::file_type::not_found;
}
enum class Apertura { manca, letto, chiuso };
Apertura apri(const std::string& file, std::string& testo) {
    std::ifstream f(file, std::ios::binary);
    if (!f) return esiste(file) ? Apertura::chiuso : Apertura::manca;
    std::array<char, 16384> b;
    while (f.read(b.data(), static_cast<std::streamsize>(b.size())) || f.gcount() > 0) testo.append(b.data(), static_cast<std::size_t>(f.gcount()));
    return f.bad() ? Apertura::chiuso : Apertura::letto;     // una cartella, un disco che si stacca: si apre, ma non si legge
}
// notte.txt.illeggibile, poi .illeggibile-2, -3: quelle messe da parte prima restano
bool metti_da_parte(const std::string& file) {
    std::string nuovo = file + ".illeggibile";
    for (int k = 2; esiste(nuovo); ++k) {
        if (k > 999) return false;
        nuovo = file + ".illeggibile-" + std::to_string(k);
    }
    std::error_code e;
    fs::rename(file, nuovo, e);
    return !e;
}
}  // namespace

std::string scrivi_sicuro(const std::string& file, const std::string& testo) {
    { std::ofstream f(file + ".nuovo", std::ios::binary); f << testo; if (!f.flush()) return "controlla lo spazio su disco"; }
    std::error_code e;
    fs::rename(file + ".nuovo", file, e);
    return e ? e.message() : "";
}

Archivio::Esito Archivio::leggi(const std::string& file, const std::function<bool(const std::string&)>& capisce) {
    std::string testo;
    auto capito = [&] { try { return capisce(testo); } catch (const std::exception&) { return false; } };
    chiusi_.erase(file);
    switch (apri(file, testo)) {
        case Apertura::manca: return Esito::manca;
        case Apertura::letto: if (capito()) return Esito::letto; break;
        case Apertura::chiuso: chiusi_.insert(file); return Esito::chiuso;      // forse un altro programma lo tiene aperto: si sposta solo se c'è da scrivere
    }
    if (tocca_ && metti_da_parte(file)) return Esito::da_parte;
    chiusi_.insert(file);
    return Esito::chiuso;
}

std::string Archivio::scrivi(const std::string& file, const std::string& testo) {
    if (!tocca_) return "";
    if (chiusi_.contains(file)) {
        if (esiste(file) && !metti_da_parte(file)) return "il file di prima non si legge e non si lascia spostare";
        chiusi_.erase(file);
    }
    return scrivi_sicuro(file, testo);
}

void Archivio::togli(const std::string& file) {
    std::error_code e;
    if (tocca_ && !chiusi_.contains(file)) fs::remove(file, e);
}

Segno_avvio::Segno_avvio(std::string file) : file_(std::move(file)), eccezioni_(std::uncaught_exceptions()) {
    std::ifstream f(file_, std::ios::binary);
    for (std::string riga; !file_.empty() && std::getline(f, riga);) {
        if (riga.starts_with("mod ")) rimasto_.mod.push_back(riga.substr(4));
        if (riga.starts_with("mappa ")) rimasto_.mappa = riga.substr(6);
    }
}
Segno_avvio::~Segno_avvio() { if (messo_ && std::uncaught_exceptions() <= eccezioni_) togli(); }

void Segno_avvio::metti(const Che& c) {
    if (file_.empty()) return;
    if (c.niente()) { togli(); return; }
    std::ofstream f(file_, std::ios::binary);
    f << "; Officina sta leggendo queste cose. Se il file è ancora qui a gioco chiuso, l'ultimo avvio si è fermato leggendole\n";
    for (const std::string& m : c.mod) f << "mod " << m << "\n";
    if (!c.mappa.empty()) f << "mappa " << c.mappa << "\n";
    messo_ = true;
}
void Segno_avvio::togli() {
    std::error_code e;
    if (!file_.empty()) fs::remove(file_, e);
    messo_ = false;
}

}  // namespace officina
