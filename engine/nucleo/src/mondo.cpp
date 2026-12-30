#include "nucleo/angoli.hpp"
#include "nucleo/mondo.hpp"
#include "nucleo/regole.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace officina {

namespace {
constexpr float PI = 3.14159265358979f;
constexpr float RAGGIO = 0.22f, ALTEZZA = 0.82f, ALTEZZA_BASSA = 0.46f, OCCHI = 0.70f, OCCHI_BASSI = 0.38f, SCALINO = 0.3f;
constexpr float GRAVITA = 9.0f / (TIC * TIC), SALTO = 3.35f / TIC;
float norma(float x, float y) { return std::sqrt(x * x + y * y); }
}  // namespace

const char* nome(Suono s) {
    constexpr const char* n[] = {"sparo", "sparo_nemico", "vuoto", "ricarica", "passo", "passo_metallo", "passo_nemico", "atterra", "colpo_muro", "colpo_metallo", "colpo_carne", "fischietto",
                                 "dolore_nemico", "morte_nemico", "dolore", "morte", "raccogli", "leva", "quadro", "saracinesca", "scoppio", "bossolo", "fuoco_vivo", "scatto", "vittoria", "porta", "porta_chiude", "chiusa", "chiave", "tesoro", "segreto", "sparo_pistola", "sparo_fucile", "sparo_rotante", "smorzato", "otturatore", "impugna", "cassa", "monta", "siero", "piene", "raro0", "raro1", "raro2", "raro3", "raro4",
                                 "coltello", "lama", "lancio", "rimbalzo", "abbaio", "ringhio", "morso", "guaito", "ordine", "grido", "perfetta", "inceppata", "sfiora", "trascina", "giri", "fiala", "schianto", "sveglia", "colpo_legno", "vetro", "coccio", "spruzzo", "crollo", "sfrigola", "sfiato",
                                 "incarico", "mancato", "innesco", "scasso", "morse", "motore", "gorgoglio", "bussa",
                                 "sparo_doppietta", "corda", "sparo_razzo", "getto", "pianta", "incendio", "abbaglio", "guazzo", "scossa", "idrovora", "campana", "treno", "fischio",
                                 "frana", "lamiera", "tonfo",
                                 "voce", "brusio", "russa", "tosse", "posate", "cerino", "pagina"};
    return n[static_cast<std::size_t>(s)];
}

// ingombro in celle degli arredi classici; chi non c'e' non ferma nessuno
float ingombro(const std::string& n) {
    struct Voce { const char* nome; float r; };
    constexpr Voce v[] = {{"fusto", 0.21f}, {"tavola", 0.38f}, {"piantana", 0.16f}, {"colonna", 0.27f}, {"alberello", 0.17f}, {"lavabo", 0.21f}, {"spighe", 0.14f}, {"giara", 0.17f}, {"tavolo", 0.35f}, {"armatura", 0.26f},
                          {"branda", 0.36f}, {"botte", 0.27f}, {"pozzo", 0.36f}, {"pozzo_secco", 0.36f}, {"stendardo", 0.14f}, {"stufa", 0.21f}, {"lance", 0.36f}, {"vaso", 0.17f}, {"cassa1", 0.27f}, {"cassa2", 0.27f}, {"cassa3", 0.27f},
                          {"radio", 0.27f}, {"forziere", 0.27f}, {"munizionamento", 0.36f}, {"prigioniero", 0.24f}, {"generatore", 0.33f}, {"coltura", 0.22f},
                          {"idrovora", 0.36f}, {"valvola", 0.21f}, {"bombole", 0.27f}, {"scafandro", 0.26f}, {"barca", 0.36f}, {"boa", 0.22f}, {"cavo", 0.18f}, {"remi", 0.26f},
                          {"bersaglio", 0.28f}, {"banco_arm", 0.42f}, {"scaffale", 0.42f}, {"carte", 0.42f}, {"progetti", 0.36f}, {"macina", 0.45f}, {"mensola", 0.40f}, {"ada", 0.24f}, {"bruno", 0.24f}, {"elsa", 0.24f}, {"tito", 0.24f}, {"nora", 0.24f}, {"livio", 0.24f},
                          {"panca", 0.36f}, {"rocchio", 0.33f}, {"cassetta", 0.21f}, {"ribaltato", 0.30f}, {"panca_giu", 0.30f}, {"carrello", 0.33f}, {"valigie", 0.27f}, {"semaforo", 0.15f}, {"respingente", 0.36f}, {"gru_idrica", 0.24f}, {"lampione", 0.14f}, {"campana", 0.15f}, {"locomotiva", 0.42f}, {"vagone", 0.42f}, {"pianale", 0.42f}};
    for (const Voce& k : v) if (n == k.nome) return k.r;
    return 0;
}

const Tratti& tratti(Tipo t) { return in_vigore().nemici[static_cast<std::size_t>(t)]; }

Mondo::Mondo(Mappa m, std::uint32_t seme, int guardie_iniziali, const Corredo& corredo) : m_(std::move(m)), caso_(seme), vista_(seme ^ 0x5bd1e995u), fortuna_(seme ^ 0x2f6e2b1u) {
    seme_ = seme, crolli_ = Caso(seme ^ 0x71c9a3d5u);
    static_cast<Corredo&>(g) = corredo;
    g.rivesti();
    g.prossima = g.mano;
    g.p = m_.partenza;
    if (const int x = static_cast<int>(g.p.x), y = static_cast<int>(g.p.y); m_.dentro(x, y) && !m_.at(x, y).muro) g.p.z = m_.at(x, y).piede();      // la partenza può stare su un ripiano
    g.ang = m_.partenza_ang;
    for (const Oggetto& o : m_.oggetti) {
        const Cosa c = crea(o.tipo, o.p, o.ang);
        casse += c.tipo == Cosa::cassa;
        tesori += c.tipo == Cosa::tesoro;
        cose.push_back(c);
    }
    porta_di_.assign(static_cast<std::size_t>(m_.larghezza() * m_.altezza()), -1);
    for (int y = 0; y < m_.altezza(); ++y)
        for (int x = 0; x < m_.larghezza(); ++x) {
            const Cella& k = m_.at(x, y);
            if (k.muro) continue;
            if (k.porta != Cella::piana) porta_di_[static_cast<std::size_t>(m_.indice(x, y))] = static_cast<std::int16_t>(porte.size()), porte.push_back({x, y});
            if (k.uso == Uso::saracinesca) saracinesche_.push_back(m_.indice(x, y));
            if (k.uso == Uso::segreto) segrete_.push_back({m_.indice(x, y), k.f, false}), ++segreti;
        }
    ferite_.assign(porta_di_.size(), 0.0f);
    if (m_.presidio > 0) guardie_iniziali = static_cast<int>(std::lround(static_cast<float>(m_.presidio * guardie_iniziali) / 7.0f));
    for (int y = 0; y < m_.altezza(); ++y)
        for (int x = 0; x < m_.larghezza(); ++x)
            if (m_.at(x, y).cielo && !m_.at(x, y).muro) aperte_.push_back(m_.indice(x, y));
    // ognuno ha l'arma del suo tipo e ciò che la mappa gli mette addosso; se la mappa tace, decide il caso
    auto equipaggia = [this](Guardia& a, const Posto& p) {
        a.addosso = p.addosso.empty() ? inventario(p.tipo, 1, fortuna_) : p.addosso;
        std::erase(a.addosso, "niente");
        a.chi = p.chi, a.grado = p.grado, a.dorme = p.dorme, a.vita = a.massima = vita_di(p.tipo, p.grado, !p.chi.empty());
        if (capo(p.tipo) || !p.chi.empty()) {                // chi ha un nome ha anche un'arma che vale la pena prendergli; quella unica una volta per notte
            const Rarita q = !capo(p.tipo) ? (p.grado > 1 ? Rarita::cimelio : Rarita::scelto) : g.uniche == 0 && p.grado >= 2 ? Rarita::unico : Rarita::cimelio;
            a.arma = forgia(p.tipo == Tipo::castellano ? Modello::rotante : p.tipo == Tipo::primario ? Modello::pistola : p.tipo == Tipo::fonditore ? Modello::fucile : p.tipo == Tipo::palombaro ? Modello::balestra : p.tipo == Tipo::capostazione ? Modello::segnalatore : Modello::pistola, q, fortuna_);
            if (q == Rarita::unico) g.uniche = static_cast<std::uint16_t>(g.uniche | 1 << static_cast<int>(a.arma.modello));
            tesori += static_cast<int>(std::count_if(a.addosso.begin(), a.addosso.end(), [](const std::string& s) { return s == "medaglia" || s == "scrigno"; }));
            return;
        }
        const float v = fortuna_.uno();
        const Rarita r = p.tipo == Tipo::ufficiale ? (v < 0.50f ? Rarita::comune : v < 0.85f ? Rarita::campo : Rarita::scelto) : v < 0.80f ? Rarita::comune : v < 0.96f ? Rarita::campo : Rarita::scelto;
        a.arma = p.tipo == Tipo::mutante || p.tipo == Tipo::cane ? Arma{} : forgia(p.tipo == Tipo::ss ? Modello::mitra : Modello::pistola, r, fortuna_);
        a.arma.colpi = p.tipo == Tipo::ss ? 6 + fortuna_.fino(7) : 4 + fortuna_.fino(4);
        tesori += static_cast<int>(std::count(a.addosso.begin(), a.addosso.end(), "medaglia"));
    };
    // Il seme sceglie quali posti di guardia sono occupati; chi porta una chiave c'è sempre
    std::vector<const Posto*> liberi;
    for (const Posto& p : m_.posti) {
        if (p.rinforzo) {
            Guardia a;
            a.tipo = p.tipo, a.vita = tratti(p.tipo).vita;
            a.p = p.p, a.ang = p.ang, a.ronda = p.ronda, a.allertata = true;
            equipaggia(a, p), da_un_carattere(a, 1000u + static_cast<std::uint32_t>(rinforzi_.size()));
            rinforzi_.push_back(a);
        } else {
            liberi.push_back(&p);
        }
    }
    for (std::size_t i = liberi.size(); i > 1; --i) std::swap(liberi[i - 1], liberi[static_cast<std::size_t>(caso_.fino(static_cast<int>(i)))]);
    std::stable_partition(liberi.begin(), liberi.end(), [](const Posto* p) { return capo(p->tipo) || p->dorme || !p->chi.empty() || std::any_of(p->addosso.begin(), p->addosso.end(), [](const std::string& q) { return q.starts_with("chiave") || q == "dispaccio"; }); });
    for (std::size_t i = 0; i < liberi.size() && static_cast<int>(i) < guardie_iniziali; ++i) {
        Guardia a;
        a.tipo = liberi[i]->tipo, a.vita = tratti(a.tipo).vita;
        a.p = liberi[i]->p, a.ang = liberi[i]->ang, a.ronda = liberi[i]->ronda;
        a.tempo = caso_.fino(140);
        equipaggia(a, *liberi[i]), da_un_carattere(a, static_cast<std::uint32_t>(i));
        guardie.push_back(a);
    }
    forma_squadre(guardie), forma_squadre(rinforzi_);
    riempie(), posa_treni();
    for (std::size_t i = 0; i < cose.size(); ++i) incorpora(i);
    fisica.pelo = m_.allagabile() ? livello : -9.0f;
    if (impegno.quale = incarico_di(m_); impegno.quale != Incarico::nessuno) impegno.stato = Impegno::aperto, impegno.serve = posati(m_, impegno.quale);
}

int Mondo::vive() const {
    return static_cast<int>(std::count_if(guardie.begin(), guardie.end(), [](const Guardia& a) { return a.viva(); }));
}

std::uint64_t Mondo::firma() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mescola = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    auto num = [&](float v) { mescola(std::bit_cast<std::uint32_t>(v)); };
    mescola(static_cast<std::uint64_t>(tempo));
    num(g.p.x), num(g.p.y), num(g.p.z), num(g.ang), mescola(static_cast<std::uint64_t>(g.salute * 1000 + g.arma().colpi)), mescola(caso_.stato()), mescola(static_cast<std::uint64_t>(g.chiavi * 64 + segreti_trovati));
    mescola(static_cast<std::uint64_t>(g.mano * 1000003 + g.scorta[0] * 1009 + g.scorta[1])), mescola(static_cast<std::uint64_t>(g.monete)), mescola(fortuna_.stato());
    for (const Arma& a : g.armi) mescola(static_cast<std::uint64_t>(pregio(a) * 256 + static_cast<int>(a.moduli[0]) * 16 + static_cast<int>(a.moduli[1]))), mescola(a.seme);
    for (const Guardia& a : guardie) num(a.p.x), num(a.p.y), num(a.p.z), mescola(static_cast<std::uint64_t>(a.vita + 1000) * 16 + static_cast<std::uint64_t>(a.fase));
    for (const Porta& p : porte) num(m_.at(p.x, p.y).varco);
    for (const Guardia& a : guardie) num(a.pressione), num(a.morale), num(a.ang), mescola(static_cast<std::uint64_t>(a.braccio * 4 + a.gamba * 2 + a.trovato));
    for (const Bomba& b : bombe) num(b.p.x), num(b.p.y), num(b.p.z);
    for (const Nube& n : nubi) num(n.p.x), num(n.p.y), mescola(static_cast<std::uint64_t>(n.vita));
    for (std::size_t k = 2; k < CALIBRI; ++k) if (g.scorta[k]) mescola(k * 4096 + static_cast<std::uint64_t>(g.scorta[k]));
    for (const Volo& v : voli) num(v.p.x), num(v.p.y), num(v.p.z), mescola(static_cast<std::uint64_t>(v.resta));
    for (const Fuoco& f : fuochi) num(f.p.x), num(f.p.y), mescola(static_cast<std::uint64_t>(f.vita));
    for (const Guardia& a : guardie) if (a.brucia || a.abbagliato) mescola(static_cast<std::uint64_t>(a.brucia * 1024 + a.abbagliato));
    mescola(static_cast<std::uint64_t>(g.granate * 4096 + g.lama * 64 + g.lancio));
    if (impegno.quale != Incarico::nessuno) mescola(static_cast<std::uint64_t>(impegno.stato * 64 + impegno.fatti)), mescola(static_cast<std::uint64_t>((impegno.innesco + 1) * 8192 + impegno.gesto)), mescola(static_cast<std::uint64_t>(impegno.fuoco));
    if (m_.allagabile()) num(livello), mescola(static_cast<std::uint64_t>(pompe * 2 + 1));
    for (const Linea& l : linee) num(l.testa), mescola(static_cast<std::uint64_t>((l.tempo + 8) * 16 + l.stato * 4 + (l.verso > 0) * 2 + via_libera));
    if (!cambiate.empty()) mescola(cambiate.size() * 4096u + static_cast<std::uint64_t>(cambiate.back()));
    float rovina = 0;
    for (float f : ferite_) rovina += f;
    if (rovina > 0) num(rovina);
    h = fisica.firma(h);
    for (const Macchia& q : macchie) num(q.raggio);
    if (g.tiene >= 0) mescola(static_cast<std::uint64_t>(g.tiene) + 77u);
    if (faccende) for (const Guardia& a : guardie) mescola(static_cast<std::uint64_t>(a.turno.fa) * 64 + static_cast<std::uint64_t>(a.turno.va)), mescola(static_cast<std::uint64_t>(a.turno.tempo));
    return h;
}

// --- percorsi ---------------------------------------------------------------------------------------------------------

int Mondo::nodo(const Punto& p) const {
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    const Cella& c = m_.at(x, y);
    return m_.indice(x, y) * 2 + (c.soletta() && p.z > c.s0 ? 1 : 0);
}

bool Mondo::piena(int n) const {
    const Cella& c = m_.at(n / 2 % m_.larghezza(), n / 2 / m_.larghezza());
    return c.muro || c.tondo || (c.colata && !c.soletta());
}

Punto Mondo::fuori(const Punto& p) const {
    if (!piena(nodo(p))) return p;
    const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
    Punto r = p;
    float meglio = 9.0f;
    constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
    for (int k = 0; k < 4; ++k) {
        if (!m_.dentro(x + DX[k], y + DY[k])) continue;
        const Punto q{static_cast<float>(x + DX[k]) + 0.5f, static_cast<float>(y + DY[k]) + 0.5f, p.z};
        if (const float d = std::hypot(q.x - p.x, q.y - p.y); d < meglio && !piena(nodo(q))) meglio = d, r = q;
    }
    return r;
}

Punto Mondo::centro(int n) const {
    const int k = n / 2, x = k % m_.larghezza(), y = k / m_.larghezza();
    const Cella& c = m_.at(x, y);
    return {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, n % 2 ? c.s1 : c.f};
}

std::vector<std::int16_t> Mondo::distanze(int da, Passo chi, int limite, const std::vector<std::uint8_t>* costo) const {
    const int larga = m_.larghezza();
    std::vector<std::int16_t> d(static_cast<std::size_t>(larga) * m_.altezza() * 2, -1);
    // i barili ancora in piedi e gli arredi pesanti sbarrano la loro cella
    thread_local std::vector<std::uint8_t> sbarrata;
    sbarrata.assign(d.size(), 0);
    if (chi != Passo::suono)
        for (const Cosa& c : cose) {
            if (c.raggio <= 0 || !c.presente) continue;
            // la sua cella, e quelle accanto se vi sporge tanto da occuparne il centro
            const int cx = static_cast<int>(c.p.x), cy = static_cast<int>(c.p.y);
            for (int y = cy - 1; y <= cy + 1; ++y)
                for (int x = cx - 1; x <= cx + 1; ++x) {
                    if (!m_.dentro(x, y) || ((x != cx || y != cy) && norma(c.p.x - static_cast<float>(x) - 0.5f, c.p.y - static_cast<float>(y) - 0.5f) > c.raggio + RAGGIO)) continue;
                    for (int liv = 0, n = m_.indice(x, y) * 2; liv < 2; ++liv)
                        if (std::abs(centro(n + liv).z - c.p.z) < 0.5f) sbarrata[static_cast<std::size_t>(n + liv)] = 1;
                }
        }
    // una fila per ogni distanza: quasi tutti i passi valgono uno, un battente chiuso vale di piu' per il suono
    constexpr int FILE = 16, BATTENTE = 8;
    std::array<std::vector<int>, FILE> file;
    file[0].push_back(da), d[static_cast<std::size_t>(da)] = 0;
    for (int t = 0, restano = 1; restano > 0 && t <= limite; ++t) {
        std::vector<int>& fila = file[static_cast<std::size_t>(t % FILE)];
        for (const int n : fila) {
            --restano;
            if (d[static_cast<std::size_t>(n)] != t) continue;
            const Punto q = centro(n);
            const int x = static_cast<int>(q.x), y = static_cast<int>(q.y);
            constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
            for (int k = 0; k < 4; ++k) {
                const int nx = x + DX[k], ny = y + DY[k];
                if (!m_.dentro(nx, ny)) continue;
                const Cella& c = m_.at(nx, ny);
                if (c.muro || c.tondo || (c.colata && !c.soletta())) continue;
                // una ringhiera chiude il passo solo sul proprio piano: sotto la passerella si circola
                auto sbarra = [&q](const Cella& r, int lato) { return (r.ringhiera & lato) && std::abs(r.piede() - q.z) < 0.3f; };
                if (sbarra(m_.at(x, y), k == 0 ? 2 : k == 1 ? 8 : k == 2 ? 1 : 4) || sbarra(c, k == 0 ? 1 : k == 1 ? 4 : k == 2 ? 2 : 8)) continue;
                int passo = 1;
                if (c.chiusa()) {
                    if (chi == Passo::suono) passo += BATTENTE;
                    else if (chi == Passo::cane) continue;
                    else if (!apribile(porte[static_cast<std::size_t>(porta_di(ny * larga + nx))], chi == Passo::giocatore)) continue;
                    if (std::abs(c.f - q.z) > SCALINO) continue;
                } else if (!m_.passa(nx, ny, q.z, ALTEZZA, SCALINO)) {
                    continue;
                }
                const float a = m_.appoggio(nx, ny, q.z, SCALINO);
                if (q.z - a > SCALINO + 0.01f) continue;      // le guardie usano le scale nei due sensi
                const int v = m_.indice(nx, ny) * 2 + (c.soletta() && a > c.s0 ? 1 : 0);
                if (costo) passo += (*costo)[static_cast<std::size_t>(v)];
                std::int16_t& e = d[static_cast<std::size_t>(v)];
                if (sbarrata[static_cast<std::size_t>(v)] || (e >= 0 && e <= t + passo)) continue;
                e = static_cast<std::int16_t>(t + passo);
                file[static_cast<std::size_t>((t + passo) % FILE)].push_back(v), ++restano;
            }
        }
        fila.clear();
    }
    return d;
}

std::vector<int> Mondo::cammino(int da, int a, Passo chi, const std::vector<std::uint8_t>* costo) const {
    std::vector<int> r;
    if (da < 0 || a < 0 || piena(a)) return r;                          // dentro un muro non si va
    const auto d = distanze(a, chi, 30000, costo);                      // le regole valgono nei due sensi, quindi si può risalire
    if (d[static_cast<std::size_t>(da)] < 0) {            // stretto nella cella di un arredo: prima si esce verso la vicina migliore
        const int x = da / 2 % m_.larghezza(), y = da / 2 / m_.larghezza();
        int scelto = -1;
        constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
        for (int k = 0; k < 4; ++k)
            for (int liv = 0; liv < 2 && m_.dentro(x + DX[k], y + DY[k]); ++liv) {
                const int v = m_.indice(x + DX[k], y + DY[k]) * 2 + liv, t = d[static_cast<std::size_t>(v)];
                if (t >= 0 && std::abs(centro(v).z - centro(da).z) <= SCALINO + 0.01f && (scelto < 0 || t < d[static_cast<std::size_t>(scelto)])) scelto = v;
            }
        if (scelto < 0) return r;
        if (scelto != a) r = cammino(scelto, a, chi, costo);
        r.push_back(scelto);
        return r;
    }
    for (int n = da; n != a;) {
        const int x = n / 2 % m_.larghezza(), y = n / 2 / m_.larghezza();
        const int passo = 1 + (costo ? (*costo)[static_cast<std::size_t>(n)] : 0);      // quanto è costato entrare qui
        int scelto = -1;
        constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
        for (int k = 0; k < 4 && scelto < 0; ++k) {
            const int nx = x + DX[k], ny = y + DY[k];
            if (!m_.dentro(nx, ny)) continue;
            for (int liv = 0; liv < 2; ++liv) {
                const int v = m_.indice(nx, ny) * 2 + liv;
                if (d[static_cast<std::size_t>(v)] == d[static_cast<std::size_t>(n)] - passo && std::abs(centro(v).z - centro(n).z) <= SCALINO + 0.01f) { scelto = v; break; }
            }
        }
        if (scelto < 0) return {};
        r.push_back(scelto);
        n = scelto;
    }
    std::reverse(r.begin(), r.end());
    return r;
}

// --- corpi ------------------------------------------------------------------------------------------------------------

bool Mondo::libero(const Punto& p, float raggio, float altezza, float passo) const { return ci_passa(p, raggio, altezza, passo) && preme(p, raggio).z <= 0; }

bool Mondo::ci_passa(const Punto& p, float raggio, float altezza, float passo) const {
    for (int y = static_cast<int>(std::floor(p.y - raggio)); y <= static_cast<int>(std::floor(p.y + raggio)); ++y)
        for (int x = static_cast<int>(std::floor(p.x - raggio)); x <= static_cast<int>(std::floor(p.x + raggio)); ++x) {
            if (!m_.dentro(x, y)) return false;
            // cerchio contro cella: gli spigoli si sfiorano senza incastrarsi
            const float vx = std::clamp(p.x, static_cast<float>(x), static_cast<float>(x) + 1.0f) - p.x, vy = std::clamp(p.y, static_cast<float>(y), static_cast<float>(y) + 1.0f) - p.y;
            if (vx * vx + vy * vy >= raggio * raggio) continue;
            if (!m_.passa(x, y, p.z, altezza, passo)) return false;
            if (m_.at(x, y).tondo && norma(p.x - static_cast<float>(x) - 0.5f, p.y - static_cast<float>(y) - 0.5f) < COLONNA + raggio) return false;
        }
    return true;
}

Punto Mondo::preme(const Punto& p, float raggio) const {
    Punto r;
    auto tocca = [&](float dx, float dy, float quanto) {    // dx, dy: da ciò che preme verso chi è premuto
        if (const float d = norma(dx, dy); quanto - d > r.z) r = {d > 0.001f ? dx / d : 1.0f, d > 0.001f ? dy / d : 0.0f, quanto - d};
    };
    // le ringhiere fermano chi ha i piedi sul loro piano; con un salto si scavalcano
    for (int y = static_cast<int>(std::floor(p.y)) - 1; y <= static_cast<int>(std::floor(p.y)) + 1; ++y)
        for (int x = static_cast<int>(std::floor(p.x)) - 1; x <= static_cast<int>(std::floor(p.x)) + 1; ++x) {
            if (!m_.dentro(x, y) || !m_.at(x, y).ringhiera) continue;
            const Cella& c = m_.at(x, y);
            if (p.z < c.piede() - 0.30f || p.z > c.piede() + RINGHIERA - 0.04f) continue;
            const float x0 = static_cast<float>(x), y0 = static_cast<float>(y), vx = std::clamp(p.x, x0, x0 + 1) - p.x, vy = std::clamp(p.y, y0, y0 + 1) - p.y;
            if (c.ringhiera & 1) tocca(p.x - x0, -vy, raggio);
            if (c.ringhiera & 2) tocca(p.x - x0 - 1, -vy, raggio);
            if (c.ringhiera & 4) tocca(-vx, p.y - y0, raggio);
            if (c.ringhiera & 8) tocca(-vx, p.y - y0 - 1, raggio);
        }
    const Cosa* mia = g.tiene >= 0 ? &cose[static_cast<std::size_t>(g.tiene)] : nullptr;       // ciò che si ha in mano non ferma chi lo porta
    for (const Cosa& c : cose)
        if (c.raggio > 0 && c.presente && &c != mia && std::abs(c.p.z - p.z) < 0.5f) {
            const Corpo* b = corpo_di(c);
            if (!b || b->inv <= 0 || b->a.z.z > 0.9f) { tocca(p.x - c.p.x, p.y - c.p.y, raggio + c.raggio); continue; }
            if (b->sopra() < p.z + 0.2f || std::hypot(p.x - c.p.x, p.y - c.p.y) > raggio + 0.9f) continue;      // basso così, ci si passa sopra
            Punto n;
            const float d = b->distanza({p.x, p.y, std::clamp(p.z + 0.3f, b->sotto() + 0.02f, b->sopra() - 0.02f)}, &n), l = std::hypot(n.x, n.y);
            if (raggio - d > r.z) r = l > 0.2f ? Punto{n.x / l, n.y / l, raggio - d} : Punto{1, 0, raggio - d};
        }
    return r;
}

// Chi gioca può mettersi abbastanza vicino da raccogliere ciò che sta qui?
bool Mondo::a_portata(const Punto& p) const {
    for (float r : {0.0f, 0.22f, 0.42f})
        for (int k = 0; k < (r > 0 ? 8 : 1); ++k)
            if (const float v = static_cast<float>(k) * PI / 4; libero({p.x + std::cos(v) * r, p.y + std::sin(v) * r, p.z}, RAGGIO, ALTEZZA, SCALINO)) return true;
    return false;
}

float Mondo::suolo(const Punto& p, float raggio, float passo) const {
    float z = -1000.0f;
    for (int y = static_cast<int>(std::floor(p.y - raggio)); y <= static_cast<int>(std::floor(p.y + raggio)); ++y)
        for (int x = static_cast<int>(std::floor(p.x - raggio)); x <= static_cast<int>(std::floor(p.x + raggio)); ++x) {
            if (!m_.dentro(x, y)) continue;
            const float vx = std::clamp(p.x, static_cast<float>(x), static_cast<float>(x) + 1.0f) - p.x, vy = std::clamp(p.y, static_cast<float>(y), static_cast<float>(y) + 1.0f) - p.y;
            if (vx * vx + vy * vy < raggio * raggio) z = std::max(z, m_.appoggio(x, y, p.z, passo));
        }
    return z;
}

void Mondo::muovi_giocatore(const Comandi& c) {
    g.ang = giro(g.ang + c.gira);
    g.alzo = std::clamp(g.alzo + c.alza, -0.55f, 0.55f);
    const float alta = g.basso ? ALTEZZA_BASSA : ALTEZZA;
    if (c.abbassati) g.basso = true;
    else if (g.basso && libero(g.p, RAGGIO, ALTEZZA, 0.0f)) g.basso = false;
    const float acqua = immerso(g.p);
    g.occhi += (std::max(g.basso ? OCCHI_BASSI : OCCHI, acqua > 0 ? acqua + 0.14f : 0.0f) - g.occhi) * 0.18f;        // abbassati nell'acqua fonda si tiene fuori la testa

    float ax = c.avanti, ay = c.lato;
    if (const float n = norma(ax, ay); n > 1.0f) ax /= n, ay /= n;
    float passo = (c.corri && g.ottica <= 0 ? 6.2f : 3.6f) / TIC * (1.0f - 0.45f * g.ottica);      // celle al secondo; con l'occhio alla lente si va piano
    if (g.basso) passo = 1.9f / TIC;
    if (g.ricarica > 0) passo *= 0.85f;
    if (g.trascina >= 0) passo *= 0.62f;
    if (g.tiene >= 0) passo *= carico() > 15 ? 0.58f : 0.86f;
    if (acqua > 0) passo *= impaccio(g.p);
    passo *= scheda(g.arma()).peso * (g.siero > 0 ? 1.25f : 1.0f) * g.doti.piu(Vantaggio::corsa);
    const float cs = std::cos(g.ang), sn = std::sin(g.ang);
    const float tx = (cs * ax - sn * ay) * passo, ty = (sn * ax + cs * ay) * passo;
    const float presa = g.a_terra ? 0.22f : 0.05f;
    g.vx += (tx - g.vx) * presa, g.vy += (ty - g.vy) * presa;

    const float salita = g.a_terra ? SCALINO : 0.12f;                 // in volo ci si aggrappa appena
    const Punto prima = g.p;
    auto va = [&](float x, float y) {
        const Punto q{g.p.x + x, g.p.y + y, g.p.z};
        if (!ci_passa(q, RAGGIO, alta, salita)) return false;
        if (preme(q, RAGGIO).z > 0 && preme(g.p, RAGGIO).z <= 0) return false;      // non si entra in un arredo; chi ci è caduto sopra, invece, cammina e ne esce
        g.p.x = q.x, g.p.y = q.y;
        return true;
    };
    if (!va(g.vx, g.vy)) {                                            // tutto il passo, altrimenti un asse per volta: lungo i muri si scivola
        if (!casa) spintona(g.p, RAGGIO, g.vx, g.vy, c.corri ? 330.0f : 165.0f, true);
        const bool x = g.vx != 0 && va(g.vx, 0), y = g.vy != 0 && va(0, g.vy);
        const float v = norma(g.vx, g.vy);
        if (!x) g.vx = 0;
        if (!y) g.vy = 0;
        if (!x && !y && v > 0.001f)                                   // fra una colonna e uno spigolo nessuno dei due assi basta: si esce di sbieco
            for (float s : {0.4f, -0.4f, 0.8f, -0.8f, 1.2f, -1.2f}) {
                const float k = std::min(1.0f, 0.015f / v), cv = std::cos(s) * k, sv = std::sin(s) * k, ux = tx * cv - ty * sv, uy = tx * sv + ty * cv;
                if (va(ux, uy)) { g.vx = ux, g.vy = uy; break; }
            }
    }

    if (const Punto v = preme(g.p, RAGGIO); v.z > 0 && norma(ax, ay) < 0.1f)      // caduto su una cassa o su una ringhiera dopo un salto: da solo scivola giù dalla parte più vicina
        for (float s : {0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.45f, -1.45f}) {
            const float q = std::min(0.045f, v.z + 0.001f), cv = std::cos(s) * q, sv = std::sin(s) * q;
            if (va(v.x * cv - v.y * sv, v.x * sv + v.y * cv)) break;
        }

    const float base = suolo(g.p, RAGGIO, salita);
    if (g.a_terra) {
        if (c.salta && !salta_prima_ && !g.basso) {
            g.vz = SALTO, g.a_terra = false;
        } else if (base < g.p.z - SCALINO) {
            g.a_terra = false, g.vz = 0;
        } else {
            g.scalino += base - g.p.z;
            g.p.z = base;
        }
    }
    if (!g.a_terra) {
        g.vz -= GRAVITA;
        float z = g.p.z + g.vz;
        float alto = 1000.0f;
        for (int k = 0; k < 4; ++k) {
            const int x = static_cast<int>(std::floor(g.p.x + (k & 1 ? 0.15f : -0.15f))), y = static_cast<int>(std::floor(g.p.y + (k & 2 ? 0.15f : -0.15f)));
            if (m_.dentro(x, y) && !m_.at(x, y).muro) alto = std::min(alto, m_.tetto(x, y, g.p.z));
        }
        if (g.vz > 0 && z + alta > alto) z = alto - alta, g.vz = 0;
        if (g.vz <= 0 && z <= base) {
            const float urto = -g.vz * TIC;
            z = base, g.a_terra = true;
            g.scalino += 0.0f;
            if (urto > 2.0f) suona(Suono::atterra, g.p, std::min(1.0f, urto / 5.0f)), rumore(g.p, 5.0f);
            if (urto > 6.5f) ferisci(static_cast<int>((urto - 6.5f) * 12.0f) + 4, g.p, Colpa::caduta);
            g.vz = 0;
        }
        g.p.z = z;
    }
    g.scalino *= 0.80f;

    const float fatto = norma(g.p.x - prima.x, g.p.y - prima.y);
    if (g.a_terra && fatto > 0.001f) {
        const float vecchio = g.passo;
        g.passo += fatto;
        constexpr float FALCATA = 1.15f;
        if (std::floor(vecchio / FALCATA) != std::floor(g.passo / FALCATA)) {
            const Cella& k = m_.at(static_cast<int>(g.p.x), static_cast<int>(g.p.y));
            const bool ferro = (k.soletta() && g.p.z > k.s0) || k.pav == Sup::grata || k.pav == Sup::pav_lamiera;
            const bool guado = immerso(g.p) > 0.03f;
            g.guadi += guado;
            suona(guado ? Suono::guazzo : ferro ? Suono::passo_metallo : Suono::passo, g.p, g.basso ? 0.15f : c.corri ? 1.0f : 0.5f);
            if (!g.basso || !g.doti[Vantaggio::felpato]) rumore(g.p, (g.basso ? 0.9f : c.corri ? 10.0f : 4.5f) * (guado ? 1.35f : 1.0f) * g.doti.meno(Vantaggio::passo));     // abbassati ci si può portare alle spalle di qualcuno
        }
    }
    if (m_.at(static_cast<int>(g.p.x), static_cast<int>(g.p.y)).colata && g.p.z < 0.0f && tempo % 7 == 0) ferisci(9, g.p, Colpa::colata);
}

// --- arma -------------------------------------------------------------------------------------------------------------

void Mondo::impugna(int k) {
    if (k < 0 || k > 2 || !g.armi[static_cast<std::size_t>(k)].c_e() || k == g.prossima) return;
    // si abbassa la vecchia, poi si alza la nuova: chi ci ripensa a metà non ricomincia da capo
    if (g.cambio <= CAMBIO / 2) g.cambio = CAMBIO - g.cambio;
    g.prossima = k, g.ricarica = 0, g.giri = 0;
    suona(Suono::impugna, g.p);
}

// Si prende la mira solo con il fucile. Con il cannocchiale la vista oscilla col respiro: abbassarsi e trattenere il fiato la fermano
void Mondo::mira(const Comandi& c) {
    const bool puo = c.mira && g.arma().modello == Modello::fucile && g.cambio == 0 && g.ricarica == 0 && g.trascina < 0 && g.tiene < 0 && g.lama == 0 && g.lancio == 0 && g.a_terra && g.salute > 0;
    g.ottica = puo ? std::min(1.0f, g.ottica + 1.0f / 13.0f) : std::max(0.0f, g.ottica - 1.0f / 9.0f);
    if (puo && c.lente != 0 && g.lenti() > 1) {
        const int era = g.lente;
        g.lente = std::clamp(g.lente + c.lente, 0, g.lenti() - 1);
        if (g.lente != era) suona(Suono::scatto, g.p, 0.35f);
    }
    const bool trattiene = puo && c.trattiene && g.cannocchiale() && !g.affanno && g.fiato > 0;
    if (trattiene) { if (--g.fiato == 0) g.affanno = true; }
    else if (g.fiato < Giocatore::FIATO && tempo % 2 == 0) { if (++g.fiato > Giocatore::FIATO * 2 / 5) g.affanno = false; }
    const float moto = std::min(1.0f, norma(g.vx, g.vy) * TIC / 3.0f);
    const float larga = g.cannocchiale() ? 0.0052f * (g.basso ? 0.5f : 1.0f) * (1.0f + 1.6f * moto) * (g.affanno ? 1.7f : 1.0f) * (g.siero > 0 ? 0.5f : 1.0f) * (trattiene ? 0.07f : 1.0f) * g.ottica : 0.0f;
    const float u = static_cast<float>(tempo) / TIC;
    const float x = larga * (0.70f * std::sin(u * 1.13f) + 0.30f * std::sin(u * 2.71f + 1.0f)), y = larga * (0.75f * std::sin(u * 1.69f + 0.6f) + 0.25f * std::sin(u * 3.37f));
    g.onda_x += (x - g.onda_x) * 0.12f, g.onda_y += (y - g.onda_y) * 0.12f;
    if (g.ottica <= 0) g.onda_x = g.onda_y = 0;
}

void Mondo::arma(const Comandi& c) {
    ++g.da_sparo;
    mira(c);
    if (g.trascina >= 0) {                                  // con un caduto in spalla le mani sono occupate: il grilletto lo lascia andare
        if (c.spara && !spara_prima_) g.trascina = -1, suona(Suono::trascina, g.p, 0.6f);
        return;
    }
    if (g.tiene >= 0) {                                     // e con un arredo fra le mani lo scaglia, o lo spinge via
        if (c.spara && !spara_prima_) molla(1);
        return;
    }
    if (a_mani(c)) return;
    if (c.impugna >= 0) impugna(c.impugna);
    if (g.cambio > 0) {                                     // la pistola esce dalla fondina in metà tempo
        for (int passi = g.armi[static_cast<std::size_t>(g.prossima)].lesta() ? 2 : 1; passi > 0 && g.cambio > 0; --passi) {
            if (--g.cambio == CAMBIO / 2) g.mano = g.prossima, g.rinculo = 0, g.da_sparo = 1000, g.attesa = 0;
            if (g.cambio > CAMBIO / 2 && g.mano == g.prossima) g.cambio = CAMBIO / 2;
        }
        return;
    }
    Arma& a = g.arma();
    const Scheda s = g.mia();
    g.rinculo = std::max(0.0f, g.rinculo - 0.022f);
    if (g.attesa > 0) --g.attesa;
    if (g.ricarica > 0) {
        // ricarica attiva: premere di nuovo al momento giusto la chiude subito; al momento sbagliato il gesto si inceppa
        if (g.intoppo > 0) { --g.intoppo; return; }
        const float u = 1.0f - static_cast<float>(g.ricarica) / static_cast<float>(std::max(1, g.durata));
        if (c.ricarica && !ricarica_prima_ && g.tentata == 0 && u > 0.25f) {
            const bool giusto = u >= s.finestra && u <= s.finestra + s.larga;
            g.perfette += giusto, g.tentata = giusto ? 1 : 2, g.intoppo = giusto ? 0 : g.durata * 7 / 20;
            suona(giusto ? Suono::perfetta : Suono::inceppata, g.p);
        }
        g.ricarica = std::max(0, g.ricarica - (g.tentata == 1 ? 4 : 1));
        if (g.ricarica == 0) {
            const int presi = std::min(s.caricatore - a.colpi, g.riserva());
            a.colpi += presi, g.riserva(s.calibro) -= presi;
        }
        return;
    }
    const bool vuole = (c.ricarica && !ricarica_prima_ && a.colpi < s.caricatore) || (ricarica_sola && a.colpi == 0 && g.da_sparo > std::max(14, s.cadenza));
    if (vuole && g.riserva() > 0) {
        g.ricarica = s.ricarica / (a.ha(Tratto::lesta) && a.colpi > 0 ? 2 : 1);
        if (g.siero > 0) g.ricarica = g.ricarica * 7 / 10;
        g.durata = g.ricarica, g.giri = 0, g.tentata = g.intoppo = 0;
        suona(Suono::ricarica, g.p);
        if (a.modello == Modello::doppietta)                // si apre, e i bossoli vuoti saltano fuori
            for (int k = a.colpi; k < 2; ++k) grani.push_back({{g.p.x + std::cos(g.ang) * 0.24f, g.p.y + std::sin(g.ang) * 0.24f, g.p.z + g.occhi - 0.20f}, {-std::cos(g.ang) * 0.006f + vista_.fra(-0.006f, 0.006f), -std::sin(g.ang) * 0.006f + vista_.fra(-0.006f, 0.006f), vista_.fra(0.018f, 0.026f)}, Grana::bossolo, 420, 420, Materia::mattone, 0});
        return;
    }
    // la rotante prende giri finché si tiene premuto; pistola e fucile vogliono un colpo di dito per volta
    g.giri = s.avvio && c.spara && a.colpi > 0 ? std::min(s.avvio, g.giri + 1) : std::max(0, g.giri - 1);
    if (!c.spara || g.attesa > 0 || (s.avvio && a.colpi > 0 && g.giri < s.avvio)) return;
    if (a.colpi == 0) {
        if (!spara_prima_) suona(Suono::vuoto, g.p);
        return;
    }
    if (!s.automatica && spara_prima_) return;
    const bool ultimo = a.ha(Tratto::ultimo) && a.colpi == 1;
    --a.colpi, ++g.sparati;
    g.attesa = s.cadenza, g.da_sparo = 0;
    constexpr Suono VOCE[] = {Suono::vuoto, Suono::sparo_pistola, Suono::sparo, Suono::sparo_fucile, Suono::sparo_rotante, Suono::sparo_doppietta, Suono::corda, Suono::sparo_razzo, Suono::getto};
    suona(a.ha(Modulo::silenziatore) ? Suono::smorzato : VOCE[static_cast<std::size_t>(a.modello)], g.p);
    if (a.modello == Modello::fucile) suona(Suono::otturatore, g.p);
    rumore(g.p, s.rumore);
    sparo_giocatore(s, ultimo);
    g.rinculo = std::min(1.0f, g.rinculo + 0.19f * std::max(0.6f, s.calcio));
    g.deriva = vista_.fra(-1.0f, 1.0f);
    const float calcio = (g.basso ? 0.6f : 1.0f) * s.calcio;
    g.alzo = std::clamp(g.alzo + (0.0075f + 0.006f * g.rinculo) * calcio, -0.55f, 0.55f);
    g.ang = giro(g.ang + caso_.fra(-0.007f, 0.007f) * calcio * (0.5f + g.rinculo));
    if (speciale(s.calibro)) return;                         // niente bossoli: li tiene dentro, o non ne ha
    const float cs = std::cos(g.ang), sn = std::sin(g.ang);
    grani.push_back({{g.p.x + cs * 0.30f - sn * 0.10f, g.p.y + sn * 0.30f + cs * 0.10f, g.p.z + g.occhi - 0.13f},
                     {-sn * 0.022f + vista_.fra(-0.004f, 0.004f), cs * 0.022f + vista_.fra(-0.004f, 0.004f), vista_.fra(0.012f, 0.022f)}, Grana::bossolo, 420, 420, s.calibro == Calibro::lungo ? Materia::vino : Materia::ferro, 0});      // il calibro lungo ha il bossolo più grande
}

std::vector<Mondo::Bersaglio> Mondo::bersagli(const Punto& o, const Punto& d, float fondo) const {
    const float piano = std::max(1e-4f, norma(d.x, d.y));
    std::vector<Bersaglio> fila;
    for (std::size_t i = 0; i < guardie.size(); ++i) {
        const Guardia& b = guardie[i];
        if (!b.viva()) continue;
        const float ex = b.p.x - o.x, ey = b.p.y - o.y, k = (ex * d.x + ey * d.y) / (piano * piano);
        if (k < 0.05f || k >= fondo) continue;
        const float fuori = std::abs(ex * d.y - ey * d.x) / piano, z = o.z + d.z * k - b.p.z;
        if (b.tipo == Tipo::cane) {                          // basso e lungo: la testa è davanti, all'altezza della schiena
            if (z >= 0.0f && z <= 0.52f && fuori <= 0.22f) fila.push_back({k, static_cast<int>(i), -1, z > 0.34f && fuori < 0.10f ? Parte::testa : Parte::corpo});
            continue;
        }
        if (capo(b.tipo)) {                                 // più alto e più largo di un quarto
            if (z >= 0.0f && z <= 1.14f && fuori <= (z > 0.92f ? 0.16f : 0.36f)) fila.push_back({k, static_cast<int>(i), -1, z > 0.92f ? Parte::testa : Parte::corpo});
            continue;
        }
        if (z < 0.0f || z > 0.92f || fuori > (z > 0.72f ? 0.13f : 0.24f)) continue;
        fila.push_back({k, static_cast<int>(i), -1, z > 0.72f ? Parte::testa : z > 0.40f && fuori > 0.145f ? Parte::braccio : z < 0.34f ? Parte::gamba : Parte::corpo});
    }
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& b = cose[i];
        if (b.tipo != Cosa::barile || !b.presente) continue;
        const float ex = b.p.x - o.x, ey = b.p.y - o.y, k = (ex * d.x + ey * d.y) / (piano * piano), z = o.z + d.z * k - b.p.z;
        if (const Corpo* q = corpo_di(b); q && q->a.z.z < 0.9f) {
            if (float t = 0; q->raggio(o, d, fondo, t) && t < fondo) fila.push_back({std::max(0.05f, t), -1, static_cast<int>(i), Parte::corpo});
            continue;
        }
        if (k < 0.05f || k >= fondo || z < 0.0f || z > 0.55f || std::abs(ex * d.y - ey * d.x) / piano > 0.22f) continue;
        fila.push_back({k, -1, static_cast<int>(i), Parte::corpo});
    }
    for (std::size_t i = 0; i < cose.size(); ++i)
        if (float k = 0; incontra(cose[i], o, d, fondo, k)) fila.push_back({k, -1, -1, Parte::corpo, static_cast<int>(i)});
    std::sort(fila.begin(), fila.end(), [](const Bersaglio& x, const Bersaglio& y) { return x.t < y.t; });
    return fila;
}

void Mondo::sparo_giocatore(const Scheda& s, bool ultimo) {
    const Punto o = g.occhio();
    causa_ = causa_di(g.arma().modello);
    const bool freddo = g.arma().ha(Tratto::freddo) && g.salute < 40;
    // contano arma, movimento e rinculo; abbassarsi aiuta
    const float vel = norma(g.vx, g.vy) * TIC;
    const float cono = (s.cono + s.apre * g.rinculo * g.rinculo + s.moto * vel + (g.a_terra ? 0.0f : 0.05f)) * (g.basso ? 0.6f : 1.0f) * (freddo || g.siero > 0 ? 0.6f : 1.0f) * g.ferma();
    const float a = caso_.fra(0, 2 * PI), r = cono * std::sqrt(caso_.uno());
    const float ang = g.ang + g.onda_x + r * std::cos(a), alzo = g.alzo + g.onda_y + r * std::sin(a);
    Punto d{std::cos(ang), std::sin(ang), alzo};
    const float n = std::sqrt(1.0f + alzo * alzo);
    d.x /= n, d.y /= n, d.z /= n;
    if (speciale(s.calibro)) {
        const float forza = freddo ? 1.3f : 1.0f;
        if (s.pallini > 1) rosa(s, o, g.ang, g.alzo, cono, forza);
        else if (s.modo == Scheda::getto) divampa(s, o, d, forza);
        else scocca(s, o, d, forza);
        return;
    }
    Colpito muro = m_.raggio(o, d, 60.0f);
    // il fucile passa il legno: una cassa o una parete di assi non è un riparo
    float buco = 1e6f;
    auto legno = [this](const Colpito& k) {
        if (k.faccia > 3) return false;
        const Sup q = m_.at(k.cx, k.cy).fascia(k.p.z, k.faccia);
        return q == Sup::legno || q == Sup::cassa || q == Sup::cassa_bassa;
    };
    if (s.trapassa && muro.preso && legno(muro)) {
        for (float q = muro.t + 0.04f; q < muro.t + 1.6f; q += 0.04f) {
            const Punto e{o.x + d.x * q, o.y + d.y * q, o.z + d.z * q};
            const int x = static_cast<int>(e.x), y = static_cast<int>(e.y);
            if (!m_.dentro(x, y)) break;
            if (x == muro.cx && y == muro.cy) continue;
            const Cella& k = m_.at(x, y);
            if (k.muro || k.chiusa() || e.z < k.f || e.z > k.sopra(e.x, e.y)) break;
            impatto(muro, d), logora(muro, s.danno);
            buco = muro.t, muro = m_.raggio(e, d, 60.0f - q), muro.t += q;
            break;
        }
    }
    const float fondo = muro.preso ? muro.t : 60.0f;
    const std::vector<Bersaglio> fila = bersagli(o, d, fondo);
    float t = fondo, forza = (ultimo ? 2.0f : 1.0f) * (freddo ? 1.3f : 1.0f);
    bool contato = false;
    for (const Bersaglio& b : fila) {
        const Punto fine{o.x + d.x * b.t, o.y + d.y * b.t, o.z + d.z * b.t};
        if (b.arredo >= 0) {                                 // un arredo rallenta il colpo e se ne porta via un pezzo
            const float resta = cose[static_cast<std::size_t>(b.arredo)].fatta->passa;
            urta(static_cast<std::size_t>(b.arredo), fine, d, static_cast<int>(static_cast<float>(s.danno + caso_.fino(s.sorte)) * forza));
            forza *= s.trapassa ? std::sqrt(resta) : resta;
            continue;
        }
        if (b.barile >= 0) {                                 // un barile ferma tutto
            suona(Suono::colpo_metallo, fine);
            urti.push_back({fine, {-d.x, -d.y, 0.3f}, Materia::ferro, 1.0f, vista_.intero()}), schegge(fine, {-d.x, -d.y, 0.3f}, Materia::ferro, 0.8f);
            danneggia_barile(static_cast<std::size_t>(b.barile), s.danno > 40 ? 2 : 1);
            t = b.t;
            break;
        }
        causa_ = causa_di(g.arma().modello);
        if (!contato) ++g.a_segno, contato = true;
        const bool testa = b.parte == Parte::testa;
        g.da_centro = 0, g.parte = b.parte;
        ora.lontano += (std::clamp((b.t - 4.0f) / 8.0f, 0.0f, 1.0f) - ora.lontano) * 0.2f;
        const float cala = std::clamp(1.15f - b.t * s.cala, 0.6f, 1.0f) * (b.t > buco ? 0.65f : 1.0f) * (b.parte == Parte::braccio ? 0.7f : b.parte == Parte::gamba ? 0.75f : 1.0f);
        const int danno = static_cast<int>(static_cast<float>(testa ? s.testa + caso_.fino(20) : s.danno + caso_.fino(s.sorte)) * cala * forza);
        suona(Suono::colpo_carne, fine);
        sanguina(fine, d, danno, testa, muro, b.t);
        colpisci(guardie[static_cast<std::size_t>(b.chi)], danno, g.p, b.parte, g.arma().ha(Tratto::imboscata) ? 3 : 2);
        if (!s.trapassa && !ultimo) { t = b.t; break; }
        forza *= 0.7f;
    }
    premi_vicino(o, d, t, s.preme);
    if (g.sparati % 3 == 0 || !s.automatica) traccianti.push_back({{o.x + d.x * 0.8f, o.y + d.y * 0.8f, o.z + d.z * 0.8f - 0.06f}, {o.x + d.x * t, o.y + d.y * t, o.z + d.z * t}, 3, false});
    if (t == fondo && muro.preso && (muro.faccia != 4 || !strazia(muro.p, d))) impatto(muro, d, s.calibro == Calibro::lungo ? 1.6f : 1.0f), logora(muro, static_cast<int>(static_cast<float>(s.danno) * forza));
}

const char* nome(Colpa c) {
    constexpr const char* n[] = {"una guardia", "uno scelto", "un ufficiale", "un mutante", "un cane", "il Castellano", "il Primario", "il Fonditore", "una caduta", "uno scoppio", "le fiamme", "il veleno", "la colata", "il Palombaro", "la corrente nell'acqua", "il Capostazione", "un treno in corsa", "il vapore", "un crollo", "nessuno"};
    return n[static_cast<std::size_t>(c)];
}

void Mondo::ferisci(int danno, const Punto& da, Colpa di) {
    if (esito != Esito::in_corso || danno <= 0) return;
    const bool fuoco = di >= Colpa::scoppio && di <= Colpa::colata;
    g.colpa = di;
    danno = std::max(1, g.doti.meno(Vantaggio::scorza, fuoco ? g.doti.meno(Vantaggio::ignifugo, danno) : danno));
    g.subiti += danno;
    if (!invulnerabile) g.salute -= danno;
    if (g.salute <= 0 && g.doti[Vantaggio::fiato] && !g.fiatato) g.salute = 1, g.fiatato = true, notizia = "Ultimo fiato: ancora in piedi, per un soffio.", suona(Suono::siero, g.p);
    g.da_ferita = 0;
    g.ferita_da = std::atan2(da.y - g.p.y, da.x - g.p.x);
    for (Guardia& a : guardie) if (a.viva() && a.allertata && a.da_vista < 5 * TIC) a.morale = std::min(100.0f, a.morale + 5.0f);      // vederti colpito li rincuora
    suona(Suono::dolore, g.p);
    if (g.salute <= 0) {
        g.salute = 0, esito = Esito::persa;
        suona(Suono::morte, g.p);
    }
}

void Mondo::danneggia_barile(std::size_t i, int danno) {
    Cosa& b = cose[i];
    if (!b.presente || b.miccia >= 0) return;
    b.danno += danno;
    if (b.danno >= 2) b.miccia = 10;      // il secondo colpo innesca, come nella 035
}

void Mondo::scoppio(std::size_t i) {
    cose[i].presente = false;
    scoppia({cose[i].p.x, cose[i].p.y, cose[i].p.z + 0.3f}, 130, 2.6f, 75);
}

// suo: quanto fa male, al centro, a chi gioca

// --- porte ------------------------------------------------------------------------------------------------------------

bool Mondo::apribile(const Porta& p, bool giocatore) const {
    const Serra s = m_.at(p.x, p.y).serra;
    if (s == Serra::nessuna || p.sbloccata) return true;
    return giocatore && (s == Serra::magnete ? sganciata : (g.chiavi & (s == Serra::oro ? 1 : 2)) != 0);
}

void Mondo::apri(Porta& p) {
    if (p.stato == Porta::apre || p.stato == Porta::aperta) return;
    p.stato = Porta::apre;
    const Punto q{static_cast<float>(p.x) + 0.5f, static_cast<float>(p.y) + 0.5f, 0.5f};
    suona(Suono::porta, q);
}

void Mondo::muovi_porte() {
    // si aprono in sette decimi di secondo, restano aperte quattro secondi e aspettano chi sta passando
    auto occupata = [this](const Porta& p) {
        auto dentro = [&p](const Punto& q, float r) { return std::abs(q.x - static_cast<float>(p.x) - 0.5f) < 0.5f + r && std::abs(q.y - static_cast<float>(p.y) - 0.5f) < 0.5f + r; };
        for (const Corpo& b : fisica.corpi) if (!b.tolto && b.cosa >= 0 && b.inv > 0 && !b.appeso && b.sotto() < 0.9f + m_.at(p.x, p.y).f) if (const Punto z = b.mezze(); dentro(b.centro(), std::min(z.x, z.y) * 0.9f)) return true;
        return dentro(g.p, RAGGIO - 0.02f) || std::any_of(guardie.begin(), guardie.end(), [&](const Guardia& a) { return a.viva() && dentro(a.p, 0.25f); });
    };
    for (Porta& p : porte) {
        if (p.stato == Porta::chiusa || p.divelta) continue;
        float& v = m_.at(p.x, p.y).varco;
        if (p.stato == Porta::apre) {
            v = std::min(1.0f, v + 1.0f / 48.0f);
            if (v >= 1.0f) p.stato = Porta::aperta, p.tempo = 0;
        } else if (p.stato == Porta::aperta) {
            if (++p.tempo > 4 * TIC && !occupata(p)) p.stato = Porta::chiude, suona(Suono::porta_chiude, {static_cast<float>(p.x) + 0.5f, static_cast<float>(p.y) + 0.5f, 0.5f});
        } else {
            v = std::max(0.0f, v - 1.0f / 48.0f);
            if (occupata(p)) p.stato = Porta::apre;
            else if (v <= 0.0f) p.stato = Porta::chiusa;
        }
    }
}

// --- oggetti e comandi ------------------------------------------------------------------------------------------------

void Mondo::usa(const Comandi& c) {
    const Punto o = g.occhio();
    const float n = std::sqrt(1.0f + g.alzo * g.alzo);
    const Colpito k = m_.raggio(o, {std::cos(g.ang) / n, std::sin(g.ang) / n, g.alzo / n}, 1.3f);
    davanti_ = k.preso && k.faccia < 4 ? m_.at(k.cx, k.cy).uso : Uso::niente;
    serratura_ = Serra::nessuna;
    // un comando si usa solo dal lato e dall'altezza in cui lo si vede: la leva della Fonderia è sul ballatoio
    const Sup vista = davanti_ != Uso::niente ? m_.at(k.cx, k.cy).fascia(k.p.z, k.faccia) : Sup::niente;
    if ((davanti_ == Uso::leva && (leva || vista != Sup::leva)) || (davanti_ == Uso::quadro && vista != Sup::quadro) || (davanti_ == Uso::uscita && vista != Sup::uscita) || (davanti_ == Uso::pompa && vista != Sup::pompa) || (davanti_ == Uso::segnale && vista != Sup::segnale)) davanti_ = Uso::niente;
    Porta* const porta = davanti_ == Uso::porta && porta_di(m_.indice(k.cx, k.cy)) >= 0 ? &porte[static_cast<std::size_t>(porta_di(m_.indice(k.cx, k.cy)))] : nullptr;
    if (porta && !apribile(*porta, true)) serratura_ = m_.at(k.cx, k.cy).serra;
    const bool segreta = davanti_ == Uso::segreto;
    if (segreta) davanti_ = Uso::niente;                          // chi passa non deve accorgersene
    if (davanti_ == Uso::saracinesca && leva) davanti_ = Uso::niente;
    cerca_vicina();
    if (!c.usa || usa_prima_) return;
    if (davanti_ == Uso::leva) {
        leva = true;
        allarme = 20 * TIC;
        if (muta) notizia = "La sirena suona, ma nessuno risponde.";
        suona(Suono::leva, k.p), suona(Suono::saracinesca, k.p), suona(Suono::fischietto, rinforzi_.empty() ? k.p : rinforzi_.front().p);
        for (Guardia& a : rinforzi_) {
            a.ultimo = g.p, a.fase = Fase::indaga, a.sospetto = 80;
            guardie.push_back(a);
        }
        rinforzi_.clear();
        rumore(k.p, 40.0f);
    } else if (davanti_ == Uso::quadro && impegno.quale == Incarico::centrale && impegno.stato == Impegno::fatto) {
        suona(Suono::scatto, k.p, 0.6f), notizia = "Dai generatori non arriva più niente.";
    } else if (davanti_ == Uso::quadro) {
        corrente = !corrente;
        if (!corrente) sganciata = true;
        suona(Suono::quadro, k.p);
        rumore(k.p, 6.0f);
    } else if (davanti_ == Uso::pompa) {
        pompe = !pompe, ++g.pompate;
        suona(Suono::leva, k.p), suona(!pompe ? Suono::gorgoglio : corrente ? Suono::idrovora : Suono::scatto, k.p), rumore(k.p, 7.0f);
        notizia = !pompe ? "Pompe ferme: l'acqua sale." : corrente ? "Pompe in moto: l'acqua scende." : "Le pompe non partono: manca la corrente.";
    } else if (davanti_ == Uso::segnale) {
        via_libera = !via_libera, ++g.segnalati;
        suona(Suono::leva, k.p), suona(Suono::scatto, k.p), rumore(k.p, 7.0f);
        int partono = 0;
        for (Linea& l : linee) {
            if (!via_libera && l.stato == Linea::avviso) l.stato = Linea::attesa, l.tempo = l.durata;        // si è fatto in tempo a fermarlo
            if (via_libera && l.stato == Linea::attesa) l.tempo = 1 + 45 * partono++;
        }
        notizia = via_libera ? "Via libera: arriva un treno." : "Linea bloccata: non passa più niente.";
    } else if (porta) {
        if (serratura_ != Serra::nessuna) suona(Suono::chiusa, k.p, 0.8f);
        else porta->sbloccata = true, apri(*porta);
    } else if (segreta) {
        for (Discesa& q : segrete_)
            if (q.cella == m_.indice(k.cx, k.cy) && !q.scende) q.scende = true, ++segreti_trovati, merita(Merito::segreto, 60), suona(Suono::segreto, k.p), rumore(k.p, 5.0f);
    } else if (const int chi = comandante(); davanti_ == Uso::uscita && chi >= 0) {
        suona(Suono::chiusa, k.p, 0.8f);
        notizia = "Il montacarichi risponde solo a " + (guardie[static_cast<std::size_t>(chi)].chi.empty() ? std::string("chi comanda") : guardie[static_cast<std::size_t>(chi)].chi) + ".";
    } else if (davanti_ == Uso::uscita) {
        esito = Esito::vinta;
        suona(Suono::vittoria, g.p);
    } else if (vicina_ >= 0 && cose[static_cast<std::size_t>(vicina_)].tipo == Cosa::lavoro) {       // ci vuole tempo: lavora()
    } else if (vicina_ >= 0) {
        if (cose[static_cast<std::size_t>(vicina_)].tipo == Cosa::cassa) apri_cassa(static_cast<std::size_t>(vicina_));
        else prendi(static_cast<std::size_t>(vicina_));
        vicina_ = -1;
    } else if (!maneggia()) {
        suona(Suono::scatto, g.p, 0.4f);
    }
}

// --- tic --------------------------------------------------------------------------------------------------------------

void Mondo::tic(const Comandi& c) {
    eventi.clear(), segni.clear(), urti.clear(), meriti.clear();
    ++tempo;
    ++g.da_ferita, ++g.da_centro;
    if (casa) {
        muovi_giocatore(c), usa(c);
        if (armato) arma(c);
    } else if (esito == Esito::in_corso) {
        muovi_giocatore(c);
        usa(c), lavora(c);
        cerca_preda(), corpi(c), afferra(c);
        arma(c);
        raccogli();
        if (c.tasca >= 0) usa_tasca(c.tasca);
        if (tempo % 14 == 1) for (const Arma& a : g.armi) g.prova(a);
        if (c.cura && !cura_prima_)
            for (int k = 0; k < 6; ++k) if (g.tasche[static_cast<std::size_t>(k)].tipo == Tasca::cura) { usa_tasca(k); break; }
        if (g.siero > 0 && --g.siero == 0) g.salute = std::max(1, g.salute - 15), g.da_ferita = 30;      // il conto si paga dopo
    } else if (esito == Esito::persa) {
        g.occhi += (0.12f - g.occhi) * 0.06f;
    }
    ++da_granata_;
    osserva(), studia(), vivono();
    for (std::size_t i = 0; i < guardie.size(); ++i) guardia(i);
    muovi_bombe(), muovi_nubi(), muovi_voli(), muovi_fuochi(), sfiata(), muovi_fisica(), muovi_macchie();
    for (std::size_t i = 0; i < cose.size(); ++i)
        if (cose[i].presente && cose[i].miccia >= 0 && cose[i].miccia-- == 0) scoppio(i);
    if (leva && apertura < 100 && tempo % 2 == 0) ++apertura;
    for (int q : saracinesche_) {
        Cella& k = m_.at(q % m_.larghezza(), q / m_.larghezza());
        k.c = k.f + 0.86f * static_cast<float>(apertura) / 100.0f;
    }
    for (const Discesa& q : segrete_)
        if (Cella& k = m_.at(q.cella % m_.larghezza(), q.cella / m_.larghezza()); q.scende && k.f > 0) k.f = std::max(0.0f, k.f - 0.012f);
    muovi_porte(), muovi_acqua(), muovi_treni();
    if (allarme > 0) --allarme;

    muovi_corpi(), muovi_grani();
    for (Tracciante& t : traccianti) --t.vita;
    std::erase_if(traccianti, [](const Tracciante& t) { return t.vita <= 0; });
    // braci dalla colata, pioggia dove c'è il cielo
    if (tempo % 3 == 0) {
        const int x = vista_.fino(m_.larghezza()), y = vista_.fino(m_.altezza());
        for (int k = 0; k < 24; ++k) {
            const int cx = (x + k * 7) % m_.larghezza(), cy = (y + k * 5) % m_.altezza();
            const Cella& q = m_.at(cx, cy);
            if (q.muro) continue;
            const Punto p{static_cast<float>(cx) + vista_.uno(), static_cast<float>(cy) + vista_.uno(), q.f + 0.02f};
            if (q.colata && vista_.fino(2) == 0) grani.push_back({p, {vista_.fra(-0.004f, 0.004f), vista_.fra(-0.004f, 0.004f), vista_.fra(0.02f, 0.045f)}, Grana::brace, 90, 90});
        }
    }
    for (int k = 0; k < 4 && !aperte_.empty() && grani.size() < 1200; ++k) {
        const int n = aperte_[static_cast<std::size_t>(vista_.fino(static_cast<int>(aperte_.size())))], cx = n % m_.larghezza(), cy = n / m_.larghezza();
        grani.push_back({{static_cast<float>(cx) + vista_.uno(), static_cast<float>(cy) + vista_.uno(), m_.at(cx, cy).c - 0.05f}, {-0.006f, -0.003f, -0.07f}, Grana::pioggia, 80, 80});
    }
    usa_prima_ = c.usa, salta_prima_ = c.salta, spara_prima_ = c.spara, ricarica_prima_ = c.ricarica, cura_prima_ = c.cura;
    coltello_prima_ = c.coltello, granata_prima_ = c.granata, trascina_prima_ = c.trascina;
}

}  // namespace officina
