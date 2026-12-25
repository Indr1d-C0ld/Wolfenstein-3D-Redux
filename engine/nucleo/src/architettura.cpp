// Che mestiere fa ogni sala, di che materiali è fatta, che forma ha dentro: navate, celle, nicchie, fosse, ballatoi, cortili.
#include <map>

#include "livello.hpp"

namespace officina {

namespace {
constexpr int DX[] = {-1, 1, 0, 0}, DY[] = {0, 0, -1, 1};   // ovest, est, nord, sud: le facce di una cella
using enum Sup;

}  // namespace

const std::array<Mestiere, 17> MESTIERI{{
    {Ruolo::refettorio, {6, 2, 2, 2, 2}, 48, 400, 6, 1.75f}, {Ruolo::cucina, {3, 2, 1, 2, 2}, 20, 72, 4, 1.45f},     {Ruolo::studio, {4, 3, 2, 2, 3}, 16, 70, 4, 1.45f},     {Ruolo::caserma, {3, 5, 3, 3, 3}, 24, 100, 4, 1.40f},
    {Ruolo::celle, {4, 2, 0, 2, 1}, 42, 170, 6, 1.35f},      {Ruolo::laboratorio, {1, 6, 3, 3, 1}, 28, 150, 5, 1.70f}, {Ruolo::infermeria, {1, 4, 1, 2, 2}, 20, 80, 4, 1.50f}, {Ruolo::armeria, {3, 4, 3, 3, 3}, 20, 100, 4, 1.50f},
    {Ruolo::magazzino, {2, 3, 6, 4, 6}, 24, 400, 4, 1.80f},  {Ruolo::caldaia, {1, 2, 6, 2, 3}, 42, 200, 6, 2.00f},   {Ruolo::cripta, {5, 0, 1, 3, 0}, 25, 130, 5, 1.10f},    {Ruolo::cortile, {3, 1, 3, 1, 2}, 49, 400, 7, 2.60f},
    {Ruolo::cabina, {1, 2, 3, 2, 3}, 16, 50, 4, 1.40f},      {Ruolo::cisterna, {0, 0, 0, 14, 0}, 42, 400, 6, 2.20f}, {Ruolo::pompe, {0, 0, 0, 7, 0}, 20, 110, 4, 1.80f},
    {Ruolo::stazione, {0, 0, 0, 0, 14}, 42, 400, 6, 2.20f}, {Ruolo::rimessa, {0, 0, 0, 0, 7}, 35, 200, 5, 1.90f}}};

Pelle pelle_di(Ruolo r, Quartiere q, Dado& d) {
    const bool c = q == Quartiere::castello, o = q == Quartiere::officine;
    const Pelle pietra_p{pietra, pietra_alta, pavimento, soffitto, {muschio, muschio, roccia}}, legno_p{legno, legno, legno, grigio, {}}, blu_p{blu, blu_alta, selciato, soffitto, {cella_blu, cella_ossa, cella_blu}},
        marmo_p{marmo, marmo, pavimento, grigio, {marmo_crepa, carta}}, acciaio_p{acciaio, acciaio, pav_lamiera, lamiera, {divieto}}, rosso_p{mattone_rosso, mattone_rosso, pavimento, grigio, {mattone_misto}},
        tessera_p{tessera, tessera, pavimento, soffitto, {}}, intonaco_p{intonaco, intonaco, pavimento, grigio, {}}, mattone_p{mattone, mattone, pavimento, soffitto, {mattone_scuro}},
        scuro_p{mattone_scuro, mattone_scuro, pav_lamiera, soffitto, {tubi, tubi, mattone}}, lamiera_p{lamiera, lamiera, pav_lamiera, lamiera, {rivetti, tubi}}, rivetti_p{rivetti, rivetti, pav_lamiera, lamiera, {lamiera}},
        cemento_p{cemento, cemento, pavimento, soffitto, {striscia, tubi}};
    if (q == Quartiere::cisterne) {                         // piastrelle dove si sta all'asciutto, calcare e condotte dove si lavora
        const Pelle bianca{piastrella, piastrella, pavimento, soffitto, {manometri}}, cava{calcare, calcare, selciato, calcare, {condotta, condotta, oblo}}, tecnica{piastrella, calcare, pav_lamiera, calcare, {condotta, manometri, oblo}};
        switch (r) {
            case Ruolo::cisterna: { Pelle p = d.si(0.5f) ? cava : tecnica; p.pav = pavimento; return p; }
            case Ruolo::pompe: return tecnica;
            case Ruolo::arena: { Pelle p = cava; p.pav = pavimento; return p; }
            case Ruolo::cucina: case Ruolo::infermeria: case Ruolo::refettorio: case Ruolo::laboratorio: return bianca;
            case Ruolo::studio: return d.si(0.5f) ? legno_p : bianca;
            case Ruolo::caserma: return d.si(0.5f) ? intonaco_p : bianca;
            case Ruolo::celle: return blu_p;
            case Ruolo::cortile: { Pelle p = cava; p.sof = Sup::cielo; return p; }
            case Ruolo::cripta: case Ruolo::caldaia: return cava;
            case Ruolo::tesoreria: case Ruolo::armeria: case Ruolo::montacarichi: return rivetti_p;
            default: return tecnica;
        }
    }
    if (q == Quartiere::scalo) {                            // maiolica dove aspettano i viaggiatori, mattone annerito dove passa il fumo
        const Pelle atrio{maiolica, maiolica, pavimento, soffitto, {orologio, tabellone}}, fumo{fuliggine, fuliggine, selciato, fuliggine, {mattone_scuro}}, officina{fuliggine, mattone, banchina, trave, {tubi, orologio}};
        switch (r) {
            case Ruolo::stazione: { Pelle p = d.si(0.6f) ? atrio : officina; p.pav = banchina; if (d.si(0.5f)) p.alto = fuliggine; return p; }
            case Ruolo::rimessa: return officina;
            case Ruolo::arena: { Pelle p = officina; p.lato = maiolica, p.accenti = {tabellone, orologio}; return p; }
            case Ruolo::cucina: case Ruolo::infermeria: case Ruolo::refettorio: return atrio;
            case Ruolo::studio: return legno_p;
            case Ruolo::caserma: return d.si(0.5f) ? intonaco_p : legno_p;
            case Ruolo::celle: case Ruolo::caldaia: return fumo;
            case Ruolo::magazzino: return d.si(0.5f) ? officina : rosso_p;
            case Ruolo::cortile: { Pelle p = fumo; p.sof = Sup::cielo; return p; }
            case Ruolo::tesoreria: case Ruolo::armeria: case Ruolo::montacarichi: return rivetti_p;
            default: return officina;
        }
    }
    auto fra = [&](std::vector<Pelle> v) { return d.uno_di(v); };
    switch (r) {
        case Ruolo::refettorio: return c ? fra({pietra_p, pietra_p, marmo_p}) : o ? mattone_p : intonaco_p;
        case Ruolo::cucina: return c ? fra({rosso_p, tessera_p}) : fra({tessera_p, o ? mattone_p : rosso_p});
        case Ruolo::studio: return c ? fra({legno_p, legno_p, marmo_p}) : o ? fra({legno_p, cemento_p}) : fra({legno_p, marmo_p});
        case Ruolo::caserma: return c ? fra({legno_p, pietra_p}) : o ? cemento_p : fra({intonaco_p, rosso_p});
        case Ruolo::celle: return o ? cemento_p : blu_p;
        case Ruolo::laboratorio: return o ? lamiera_p : c ? marmo_p : acciaio_p;
        case Ruolo::infermeria: return marmo_p;
        case Ruolo::armeria: return c ? fra({pietra_p, rosso_p}) : o ? rivetti_p : fra({acciaio_p, rosso_p});
        case Ruolo::magazzino: return c ? rosso_p : o ? fra({mattone_p, cemento_p, lamiera_p}) : fra({rosso_p, acciaio_p});
        case Ruolo::caldaia: return c ? pietra_p : scuro_p;
        case Ruolo::cripta: { Pelle p = o ? scuro_p : pietra_p; p.pav = selciato, p.sof = o ? mattone_scuro : pietra; if (!o) p.lato = d.si(0.5f) ? muschio : pietra, p.accenti = {roccia, muschio, pietra}; return p; }
        case Ruolo::cortile: { Pelle p = c ? pietra_p : o ? mattone_p : rosso_p; p.pav = selciato, p.sof = Sup::cielo; return p; }
        case Ruolo::tesoreria: return o ? rivetti_p : c ? marmo_p : acciaio_p;
        case Ruolo::cabina: return o ? rivetti_p : c ? pietra_p : acciaio_p;
        case Ruolo::montacarichi: return o ? lamiera_p : rivetti_p;
        case Ruolo::arena: { Pelle p = c ? marmo_p : o ? scuro_p : acciaio_p; if (c) p.pav = selciato, p.accenti = {marmo_crepa}; return p; }
        default: return c ? pietra_p : o ? mattone_p : acciaio_p;
    }
}

const char* nome(Ruolo r) {
    constexpr const char* n[] = {"corridoio", "ingresso", "montacarichi", "refettorio", "cucina", "studio", "caserma", "celle", "laboratorio", "infermeria", "armeria", "magazzino", "caldaia", "cripta", "cortile", "tesoreria", "cabina", "arena", "cisterna", "pompe", "stazione", "rimessa"};
    return n[static_cast<std::size_t>(r)];
}
const char* nome(Quartiere q) {
    constexpr const char* n[] = {"castello", "bunker", "officine", "cisterne", "scalo"};
    return n[static_cast<std::size_t>(q)];
}

void Livello::ruoli() {
    Dado d = flusso(4);
    // i corridoi di ogni zona hanno un materiale: dal colore si capisce dove si è
    std::vector<Pelle> vie;
    const Pelle p_pietra{pietra, pietra_alta, pavimento, soffitto, {muschio}}, p_legno{legno, legno, pavimento, grigio, {}}, p_blu{blu, blu_alta, selciato, soffitto, {}}, p_marmo{marmo, marmo, pavimento, grigio, {marmo_crepa}},
        p_rosso{mattone_rosso, mattone_rosso, pavimento, soffitto, {mattone_misto}}, p_acciaio{acciaio, acciaio, pav_lamiera, lamiera, {divieto}}, p_intonaco{intonaco, intonaco, pavimento, grigio, {}}, p_tessera{tessera, tessera, pavimento, soffitto, {}},
        p_mattone{mattone, mattone, pavimento, soffitto, {mattone_scuro}}, p_lamiera{lamiera, lamiera, pav_lamiera, lamiera, {tubi}}, p_cemento{cemento, cemento, pavimento, soffitto, {striscia}}, p_rivetti{rivetti, rivetti, pav_lamiera, lamiera, {lamiera}};
    if (q_ == Quartiere::castello) vie = {p_pietra, p_legno, p_blu, p_marmo, p_rosso};
    else if (q_ == Quartiere::bunker) vie = {p_acciaio, p_intonaco, p_tessera, p_rosso, p_marmo};
    else if (q_ == Quartiere::cisterne) {
        const Pelle bianca{piastrella, piastrella, pavimento, soffitto, {manometri}}, cava{calcare, calcare, selciato, calcare, {condotta, oblo}}, tubiera{calcare, piastrella, pav_lamiera, soffitto, {condotta, manometri}};
        vie = {bianca, cava, tubiera, p_cemento, p_mattone};
    } else if (q_ == Quartiere::scalo) {
        const Pelle atrio{maiolica, maiolica, pavimento, soffitto, {orologio}}, fumo{fuliggine, fuliggine, selciato, soffitto, {mattone_scuro}}, sotto{fuliggine, maiolica, banchina, soffitto, {tubi}};
        vie = {atrio, fumo, sotto, p_legno, p_rosso};
    } else vie = {p_mattone, p_lamiera, p_cemento, p_rivetti, p_mattone};
    d.mescola(vie);

    std::vector<int> sale;
    std::map<Ruolo, int> usati;
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        Nodo& n = nodi_[i];
        if (n.corridoio) {
            n.ruolo = Ruolo::corridoio, n.pelle = vie[static_cast<std::size_t>(std::max(0, n.zona)) % vie.size()], n.c = 1.25f;
        } else if (static_cast<int>(i) == inizio_) {
            n.ruolo = Ruolo::ingresso, n.pelle = vie[0], n.c = 1.40f;
        } else if (static_cast<int>(i) == fine_) {
            n.ruolo = capo() ? Ruolo::arena : Ruolo::montacarichi, n.pelle = pelle_di(n.ruolo, q_, d), n.c = capo() ? 2.30f : 1.50f;
        } else if (n.segreto) {
            n.ruolo = Ruolo::tesoreria, n.pelle = pelle_di(n.ruolo, q_, d), n.c = 1.30f;
        } else {
            sale.push_back(static_cast<int>(i));
        }
    }
    // prima le sale di chi custodisce un comando, poi le grandi: hanno meno scelta
    std::sort(sale.begin(), sale.end(), [this](int a, int b) {
        const Nodo &x = nodi_[static_cast<std::size_t>(a)], &y = nodi_[static_cast<std::size_t>(b)];
        return std::tuple(-x.premio, -x.r.area(), a) < std::tuple(-y.premio, -y.r.area(), b);
    });
    std::vector<char> fatto(nodi_.size(), 0);
    for (int i : sale) {
        Nodo& n = nodi_[static_cast<std::size_t>(i)];
        std::vector<Mestiere> scelte;
        std::vector<float> pesi;
        float somma = 0;
        for (const Mestiere& m : MESTIERI) {
            if (n.r.area() < m.min || n.r.area() > m.max || std::min(n.r.w, n.r.h) < m.lato) continue;
            float p = static_cast<float>(m.peso[static_cast<std::size_t>(q_)]);
            // il carattere del piano: più armerie in un arsenale, più corsie in una corsia
            if (rich_.carattere == Indole::arsenale) p *= m.r == Ruolo::armeria ? 5.0f : m.r == Ruolo::caserma ? 2.5f : 1.0f;
            if (rich_.carattere == Indole::corsia) p *= m.r == Ruolo::infermeria ? 6.0f : m.r == Ruolo::laboratorio ? 3.0f : m.r == Ruolo::cripta ? 2.0f : 1.0f;
            if (rich_.carattere == Indole::caveau) p *= m.r == Ruolo::studio ? 4.0f : m.r == Ruolo::refettorio || m.r == Ruolo::magazzino ? 1.8f : 1.0f;
            for (int k = usati[m.r]; k > 0; --k) p *= m.r == Ruolo::cisterna || m.r == Ruolo::stazione ? 0.55f : 0.30f;
            // chi ha i comandi sta dove hanno senso
            if (n.premio == 3) p *= m.r == Ruolo::caldaia || m.r == Ruolo::magazzino || m.r == Ruolo::cabina || m.r == Ruolo::pompe || m.r == Ruolo::rimessa ? 9.0f : 0.4f;
            if (n.premio == 4) p = m.r == Ruolo::cabina ? 60.0f : m.r == Ruolo::caldaia || m.r == Ruolo::laboratorio ? p * 5 : p * 0.2f;
            if (n.premio == 1 || n.premio == 2) p *= m.r == Ruolo::studio || m.r == Ruolo::cripta || m.r == Ruolo::laboratorio || m.r == Ruolo::armeria ? 4.0f : m.r == Ruolo::cortile ? 0.0f : 1.0f;
            for (const Lato& l : lati_)                     // mai lo stesso mestiere in due sale che si toccano
                if ((l.a == i || l.b == i) && fatto[static_cast<std::size_t>(l.altro(i))] && nodi_[static_cast<std::size_t>(l.altro(i))].ruolo == m.r) p = 0;
            if (p <= 0) continue;
            scelte.push_back(m), pesi.push_back(p), somma += p;
        }
        std::size_t k = 0;
        if (scelte.empty()) scelte.push_back(MESTIERI[8]);
        else for (float v = d.fra(0, somma); k + 1 < scelte.size() && v >= pesi[k]; ++k) v -= pesi[k];
        n.ruolo = scelte[k].r, n.c = scelte[k].c, n.pelle = pelle_di(n.ruolo, q_, d);
        ++usati[n.ruolo], fatto[static_cast<std::size_t>(i)] = 1;
    }
}

// --- celle e passaggi -------------------------------------------------------------------------------------------------

void Livello::posa_celle() {
    for (int y = 1; y < h_ - 1; ++y)
        for (int x = 1; x < w_ - 1; ++x) {
            if (di(x, y) < 0) continue;
            const Nodo& n = nodi_[static_cast<std::size_t>(di(x, y))];
            Cella c;
            c.f = 0, c.c = n.c, c.pav = n.pelle.pav, c.sof = n.pelle.sof, c.lato = n.pelle.lato, c.alto = n.pelle.alto;
            if (n.ruolo == Ruolo::cortile) c.cielo = c.bagnato = true;
            // in castello e nei passaggi di mattoni i corridoi hanno la volta
            const bool pietre = c.lato == pietra || c.lato == blu || c.lato == marmo || c.lato == mattone || c.lato == mattone_rosso || c.lato == calcare || c.lato == fuliggine;
            if (n.corridoio && pietre && std::min(n.r.w, n.r.h) <= 3) c.volta = n.r.w > n.r.h ? Cella::lungo_x : Cella::lungo_y, c.c = 1.0f, c.rialzo = 0.38f, c.sof = c.lato == mattone ? mattone : c.lato == mattone_rosso ? mattone_rosso : c.lato == calcare ? calcare : c.lato == fuliggine ? fuliggine : pietra;
            mappa.at(x, y) = c;
            stato(x, y) = libera;
        }
}

void Livello::posa_varchi() {
    Dado d = flusso(5);
    for (const Lato& l : lati_) {
        for (const Casella& q : l.varco) {
            Cella c;
            const Nodo &a = nodi_[static_cast<std::size_t>(l.a)], &b = nodi_[static_cast<std::size_t>(l.b)];
            const Pelle& pav = a.corridoio ? a.pelle : b.pelle;
            c.f = 0, c.c = 1.0f, c.pav = pav.pav, c.sof = soffitto, c.lato = pav.lato, c.alto = pav.alto;
            if (l.tipo == Lato::porta) {
                c.porta = l.lungo_x ? Cella::lungo_x : Cella::lungo_y, c.uso = Uso::porta, c.serra = l.serra;
                c.lato = l.serra == Serra::oro ? porta_oro : l.serra == Serra::argento ? porta_arg : l.serra == Serra::magnete ? porta_mag : porta;
                c.pav = pav_lamiera;
            } else if (l.tipo == Lato::cancello) {
                c.uso = Uso::saracinesca, c.c = 0.0f, c.lato = saracinesca, c.pav = pav_lamiera, c.sof = lamiera;
            } else if (l.tipo == Lato::segreto) {
                c.uso = Uso::segreto, c.f = 1.0f;           // chiusa: il pavimento arriva all'architrave
            } else if (l.varco.size() > 1 && d.si(0.7f)) {
                c.volta = l.lungo_x ? Cella::lungo_x : Cella::lungo_y, c.c = 0.95f, c.rialzo = 0.28f, c.sof = pietra;
                if (q_ != Quartiere::castello) c.sof = mattone_rosso;
                if (q_ == Quartiere::officine) c.sof = mattone;
                if (q_ == Quartiere::cisterne) c.sof = calcare;
                if (q_ == Quartiere::scalo) c.sof = fuliggine;
            }
            mappa.at(q.x, q.y) = c;
            // davanti a ogni passaggio resta libero
            for (int k = 0; k < 4; ++k)
                for (int p = 1; p <= 2; ++p)
                    if (const int x = q.x + DX[k] * p, y = q.y + DY[k] * p; dentro(x, y) && (l.lungo_x ? k < 2 : k > 1) && di(x, y) >= 0 && (p == 1 || di(x, y) == di(x - DX[k], y - DY[k]))) stato(x, y) = riservata;
        }
        // un arco vale per tutte le sue celle allo stesso modo: la volta si forma da sola in completa()
        if (l.tipo == Lato::arco && l.varco.size() > 1)
            for (const Casella& q : l.varco) mappa.at(q.x, q.y).volta = mappa.at(l.varco[0].x, l.varco[0].y).volta, mappa.at(q.x, q.y).c = mappa.at(l.varco[0].x, l.varco[0].y).c, mappa.at(q.x, q.y).rialzo = mappa.at(l.varco[0].x, l.varco[0].y).rialzo, mappa.at(q.x, q.y).sof = mappa.at(l.varco[0].x, l.varco[0].y).sof;
    }
}

bool Livello::collegata(const Nodo& n) {
    std::vector<Casella> pila;
    int libere = 0;
    const int io = di(n.r.x + n.r.w / 2, n.r.y + n.r.h / 2);
    auto buona = [&](int x, int y) { return x >= n.r.x && y >= n.r.y && x < n.r.x + n.r.w && y < n.r.y + n.r.h && di(x, y) >= 0 && stato(x, y) != piena && !mappa.at(x, y).tondo; };
    (void)io;
    std::vector<char> visto(static_cast<std::size_t>(n.r.area()), 0);
    auto segna = [&](int x, int y) { visto[static_cast<std::size_t>((y - n.r.y) * n.r.w + x - n.r.x)] = 1, pila.push_back({x, y}); };
    for (int y = n.r.y; y < n.r.y + n.r.h; ++y)
        for (int x = n.r.x; x < n.r.x + n.r.w; ++x)
            if (buona(x, y)) { if (!libere++) segna(x, y); }
    for (std::size_t k = 0; k < pila.size(); ++k)
        for (int f = 0; f < 4; ++f)
            if (const int x = pila[k].x + DX[f], y = pila[k].y + DY[f]; buona(x, y) && !visto[static_cast<std::size_t>((y - n.r.y) * n.r.w + x - n.r.x)]) segna(x, y);
    return static_cast<int>(pila.size()) == libere && libere > 0;
}

// Alza muri dentro una sala, se restano liberi i passaggi e tutto rimane collegato
bool Livello::mura(const Nodo& n, const std::vector<Casella>& v) {
    for (const Casella& c : v)
        if (di(c.x, c.y) < 0 || stato(c.x, c.y) != libera) return false;
    std::vector<Cella> prima;
    std::vector<int> chi;
    for (const Casella& c : v) {
        prima.push_back(mappa.at(c.x, c.y)), chi.push_back(di(c.x, c.y));
        mappa.at(c.x, c.y).muro = true, di(c.x, c.y) = -1, stato(c.x, c.y) = piena;
    }
    if (collegata(n)) return true;
    for (std::size_t i = 0; i < v.size(); ++i) mappa.at(v[i].x, v[i].y) = prima[i], di(v[i].x, v[i].y) = chi[i], stato(v[i].x, v[i].y) = libera;
    return false;
}

bool Livello::rotaie(int i, int s) {
    const Nodo& n = nodi_[static_cast<std::size_t>(i)];
    const bool lx = n.r.w >= n.r.h;
    const int lungo = lx ? n.r.w : n.r.h, corto = lx ? n.r.h : n.r.w;
    auto cella = [&](int l, int t) { return lx ? Casella{n.r.x + l, n.r.y + t} : Casella{n.r.x + t, n.r.y + l}; };
    if (s < 1 || s > corto - 2 || lungo < 6) return false;
    for (int l = 0; l < lungo; ++l) {
        const Casella c = cella(l, s);
        if (di(c.x, c.y) != i || stato(c.x, c.y) == piena || mappa.at(c.x, c.y).tondo || mappa.at(c.x, c.y).soletta() || mappa.at(c.x, c.y).f != 0) return false;
    }
    for (int l : {-1, lungo}) if (const Casella c = cella(l, s); c.x < 0 || c.y < 0 || c.x >= w_ || c.y >= h_ || di(c.x, c.y) != -1 || !mappa.at(c.x, c.y).muro || mappa.at(c.x, c.y).uso != Uso::niente) return false;
    for (int l = 0; l < lungo; ++l) {
        const Casella c = cella(l, s);
        mappa.at(c.x, c.y).f = -0.25f, mappa.at(c.x, c.y).pav = lx ? rotaie_x : rotaie_y;
        if (stato(c.x, c.y) == libera) stato(c.x, c.y) = riservata;
        for (int k : {-1, 1}) if (const Casella q = cella(l, s + k); di(q.x, q.y) >= 0) mappa.at(q.x, q.y).lato = banchina;       // il ciglio
    }
    bocche_.push_back({cella(-1, s), lx ? 1 : 3, i}), bocche_.push_back({cella(lungo, s), lx ? 0 : 2, i});
    return true;
}

void Livello::struttura() {
    Dado d = flusso(6);
    bocche_.clear();
    for (std::size_t i = 0; i < nodi_.size(); ++i) {
        const Nodo& n = nodi_[i];
        if (n.corridoio) {                                  // nelle Cisterne in mezzo a un corridoio largo può correre un canale
            const bool lx = n.r.w > n.r.h;
            if (q_ == Quartiere::scalo && std::min(n.r.w, n.r.h) >= 3 && d.si(0.6f)) rotaie(static_cast<int>(i), std::min(n.r.w, n.r.h) / 2);
            if (q_ != Quartiere::cisterne || std::min(n.r.w, n.r.h) != 3 || !d.si(0.5f)) continue;
            for (const Casella& c : celle(static_cast<int>(i), false)) mappa.at(c.x, c.y).lato = vasca;
            for (const Casella& c : celle(static_cast<int>(i)))
                if (lx ? c.y == n.r.y + 1 && c.x > n.r.x && c.x < n.r.x + n.r.w - 1 : c.x == n.r.x + 1 && c.y > n.r.y && c.y < n.r.y + n.r.h - 1) mappa.at(c.x, c.y).f = -0.25f, mappa.at(c.x, c.y).pav = fondo;
            continue;
        }
        const Rett r = n.r;
        const bool lx = r.w >= r.h;                         // il lato lungo va da ovest a est
        const int lungo = lx ? r.w : r.h, corto = lx ? r.h : r.w;
        auto cella = [&](int l, int s) { return lx ? Casella{r.x + l, r.y + s} : Casella{r.x + s, r.y + l}; };
        auto at = [&](const Casella& c) -> Cella& { return mappa.at(c.x, c.y); };
        auto tonda = [&](int l, int s) {
            const Casella c = cella(l, s);
            if (stato(c.x, c.y) != libera) return;
            at(c).tondo = true, at(c).lato = at(c).alto = q_ == Quartiere::officine ? pilastro : q_ == Quartiere::cisterne ? calcare : q_ == Quartiere::scalo ? pilastro : marmo, stato(c.x, c.y) = piena;
            if (q_ == Quartiere::officine || q_ == Quartiere::scalo) at(c).alto = cemento;
            if (!collegata(n)) at(c).tondo = false, at(c).lato = n.pelle.lato, at(c).alto = n.pelle.alto, stato(c.x, c.y) = libera;
        };
        auto fossa = [&](float quota, Sup pav, Sup bordo, int margine) {        // il centro sale o scende di un gradino
            if (corto < 2 * margine + 2 || lungo < 2 * margine + 2) return false;
            for (int l = margine; l < lungo - margine; ++l)
                for (int s = margine; s < corto - margine; ++s)
                    if (const Casella c = cella(l, s); stato(c.x, c.y) != libera) return false;
            for (int l = 0; l < lungo; ++l)
                for (int s = 0; s < corto; ++s) {
                    const Casella c = cella(l, s);
                    if (di(c.x, c.y) < 0) continue;
                    if (l >= margine && l < lungo - margine && s >= margine && s < corto - margine) at(c).f = quota, at(c).pav = pav, at(c).lato = bordo;
                    else if (quota < 0) at(c).lato = bordo;
                }
            return true;
        };
        // Una vasca: un giro asciutto lungo i muri, un gradino, il fondo. Le passerelle la scavalcano a filo del pavimento
        auto bacino = [&](float gradino_, float giu) {
            if (corto < 5 || lungo < 5) return false;
            for (const Casella& c : celle(static_cast<int>(i), false)) {
                const int m = std::min({c.x - r.x, c.y - r.y, r.x + r.w - 1 - c.x, r.y + r.h - 1 - c.y});
                at(c).lato = vasca;
                if (m > 0) at(c).f = m == 1 ? gradino_ : giu, at(c).pav = fondo;
            }
            return true;
        };
        auto passerella = [&](int l, int s, bool di_traverso) {     // da una sponda all'altra, passando per (l, s)
            for (int k = 1; k < (di_traverso ? corto : lungo) - 1; ++k) {
                const Casella c = di_traverso ? cella(l, k) : cella(k, s);
                if (di(c.x, c.y) < 0) continue;
                at(c).s0 = -0.12f, at(c).s1 = 0.0f, at(c).sol = grata;
                if (stato(c.x, c.y) == libera) stato(c.x, c.y) = riservata;
            }
        };
        auto ballatoio = [&]() {                            // una passerella sul lato lungo, con la scala in linea
            if (lungo < 10 || corto < 6) return false;
            const bool alto = d.si(0.5f), rovescio = d.si(0.5f);
            for (int prova = 0; prova < 2; ++prova) {
                const bool su = prova ? !alto : alto;
                auto q = [&](int l, int s) { return cella(rovescio ? lungo - 1 - l : l, su ? s : corto - 1 - s); };
                bool ok = true;
                for (int l = 0; l < 6; ++l) for (int s = 0; s < 2; ++s) ok = ok && stato(q(l, s).x, q(l, s).y) == libera;
                if (!ok) continue;
                const std::uint8_t orlo = lx ? (su ? 8 : 4) : (su ? 2 : 1);
                for (int l = 1; l < lungo; ++l)
                    for (int s = 0; s < 2; ++s) {
                        const Casella c = q(l, s);
                        if (l <= 5) at(c).f = 0.25f * static_cast<float>(l), at(c).pav = pav_lamiera, at(c).lato = gradino, stato(c.x, c.y) = piena;
                        else {
                            at(c).s0 = 1.13f, at(c).s1 = 1.25f, at(c).sol = grata;
                            if (s == 1) at(c).ringhiera = orlo;
                        }
                    }
                if (collegata(n)) return true;
                for (int l = 1; l < lungo; ++l)
                    for (int s = 0; s < 2; ++s) {
                        const Casella c = q(l, s);
                        at(c).f = at(c).s0 = at(c).s1 = 0, at(c).ringhiera = 0, at(c).pav = n.pelle.pav, at(c).lato = n.pelle.lato;
                        if (l <= 5) stato(c.x, c.y) = libera;
                    }
            }
            return false;
        };
        auto alza = [&](float c) { for (int l = 0; l < lungo; ++l) for (int s = 0; s < corto; ++s) if (const Casella k = cella(l, s); di(k.x, k.y) >= 0) at(k).c = c; nodi_[i].c = c; };
        auto pilastri = [&](int passo) {                    // lesene sui lati lunghi: fra l'una e l'altra resta una nicchia
            const int inizio = 1 + ((lungo - 3) % passo) / 2;
            for (int l = inizio; l < lungo - 1; l += passo)
                for (int s : {0, corto - 1}) mura(n, {cella(l, s)});
        };
        auto casse = [&](int quante) {
            for (int k = 0, prove = 0; k < quante && prove < 60; ++prove) {
                const Casella c{r.x + d.fino(r.w), r.y + d.fino(r.h)};
                if (di(c.x, c.y) < 0 || stato(c.x, c.y) != libera || at(c).soletta()) continue;
                bool muro = false, altra = false;
                for (int f = 0; f < 4; ++f) muro = muro || di(c.x + DX[f], c.y + DY[f]) == -1, altra = altra || (di(c.x + DX[f], c.y + DY[f]) >= 0 && at({c.x + DX[f], c.y + DY[f]}).pav == cassa);
                if (!muro && !altra && !d.si(0.3f)) continue;
                stato(c.x, c.y) = piena;
                if (!collegata(n)) { stato(c.x, c.y) = libera; continue; }
                const bool bassa = d.si(altra ? 0.6f : 0.35f);
                at(c).f = bassa ? 0.5f : 1.0f, at(c).pav = cassa, at(c).lato = bassa ? cassa_bassa : cassa, ++k;
            }
        };
        // forma della sala: angoli tagliati, a croce, a L
        auto sagoma = [&]() {
            if (r.w < 6 || r.h < 6) return;
            const float t = d.uno();
            auto angolo = [&](int q, int aw, int ah) {
                std::vector<Casella> v;
                for (int y = 0; y < ah; ++y) for (int x = 0; x < aw; ++x) v.push_back({q & 1 ? r.x + r.w - 1 - x : r.x + x, q & 2 ? r.y + r.h - 1 - y : r.y + y});
                return mura(n, v);
            };
            if (t < 0.28f) for (int q = 0; q < 4; ++q) angolo(q, 1, 1);
            else if (t < 0.50f && r.w >= 8 && r.h >= 8) for (int q = 0; q < 4; ++q) angolo(q, 2, 2);
            else if (t < 0.72f && r.area() >= 56) {
                const int alto = std::max(2, r.h * d.tra(30, 44) / 100), largo = std::max(2, r.w * d.tra(30, 44) / 100);
                angolo(d.fino(4), largo, alto);
            }
        };
        switch (n.ruolo) {
            case Ruolo::refettorio: {
                if (corto < 7) { sagoma(); break; }
                const int fianco = corto >= 9 ? 3 : 2;
                for (int l = 0; l < lungo; ++l)
                    for (int s = fianco; s < corto - fianco; ++s) at(cella(l, s)).volta = lx ? Cella::lungo_x : Cella::lungo_y, at(cella(l, s)).rialzo = 0.65f, at(cella(l, s)).sof = pietra;
                if (q_ == Quartiere::officine) for (const Casella& c : celle(static_cast<int>(i), false)) if (at(c).volta != Cella::piana) at(c).sof = mattone;
                for (int l = 2 + (lungo - 5) % 4 / 2; l < lungo - 1; l += 4) tonda(l, fianco - 1), tonda(l, corto - fianco);
                break;
            }
            case Ruolo::celle: {
                // una fila di celle profonde due, con il muro davanti; se c'è spazio, su tutti e due i lati
                std::vector<bool> lati{true};
                if (corto >= 9) lati = {true, false};
                else if (d.si(0.5f)) lati = {false};
                for (bool su : lati) {
                    auto q = [&](int l, int s) { return cella(l, su ? s : corto - 1 - s); };
                    const int passo = d.tra(3, 4);
                    std::vector<Casella> aperture;
                    for (int l = 0; l < lungo; l += passo) {
                        const int largo = std::min(passo - 1, lungo - l);
                        if (largo < 2 && l > 0) { for (int s = 0; s < 3; ++s) mura(n, {q(l, s)}); continue; }
                        std::vector<Casella> v;
                        const int porta_l = l + d.fino(largo);
                        for (int k = 0; k < largo; ++k) if (k + l != porta_l) v.push_back(q(l + k, 2));
                        if (l + largo < lungo) for (int s = 0; s < 3; ++s) v.push_back(q(l + largo, s));
                        std::erase_if(v, [&](const Casella& c) { return stato(c.x, c.y) != libera; });
                        if (!v.empty() && mura(n, v)) aperture.push_back(q(porta_l, 2));
                    }
                    for (const Casella& c : aperture) at(c).c = 1.0f, stato(c.x, c.y) = stato(c.x, c.y) == libera ? riservata : stato(c.x, c.y);
                }
                break;
            }
            case Ruolo::cripta: {
                if (corto <= 7) for (const Casella& c : celle(static_cast<int>(i), false)) at(c).volta = lx ? Cella::lungo_x : Cella::lungo_y, at(c).rialzo = 0.55f;
                else alza(1.45f);
                if (corto >= 7 && d.si(0.6f)) fossa(-0.25f, selciato, muschio == n.pelle.lato ? pietra : n.pelle.lato, 2);
                for (int l = 2; l < lungo - 2; l += 3) for (int s : {1, corto - 2}) if (corto >= 6) mura(n, {cella(l, s)});
                break;
            }
            case Ruolo::laboratorio:
                if (!(corto >= 7 && d.si(0.6f) && fossa(-0.25f, cemento, striscia, 2))) sagoma();
                break;
            case Ruolo::tesoreria: if (corto >= 6) fossa(0.25f, marmo, gradino, 2); break;
            case Ruolo::cisterna: {
                if (!bacino(-0.25f, -0.5f)) break;
                const int l = lungo / 2 + d.tra(-1, 1);
                passerella(l, 0, true);
                if (corto >= 10) passerella(0, corto / 2, false);
                if (lungo >= 14) passerella(l > lungo / 2 ? 3 : lungo - 4, 0, true);
                for (int q = 2; q < lungo - 2; q += 5) if (corto >= 8) for (int s : {2, corto - 3}) if (!at(cella(q, s)).soletta()) tonda(q, s);
                break;
            }
            case Ruolo::stazione: {                         // uno o due binari, le colonne della pensilina lungo il marciapiede
                std::vector<int> v;
                for (int s = 2; s <= corto - 3; ++s) v.push_back(s);
                d.mescola(v);
                int primo = -1, secondo = -1;
                for (int s : v) if (rotaie(static_cast<int>(i), s)) { primo = s; break; }
                if (primo >= 0 && corto >= 9) for (int s : v) if (std::abs(s - primo) >= 4 && rotaie(static_cast<int>(i), s)) { secondo = s; break; }
                for (int k : {2, -2})
                    if (const int s = primo + k; primo >= 0 && s > 0 && s < corto - 1 && (secondo < 0 || std::abs(s - secondo) >= 2)) { for (int l = 2; l < lungo - 1; l += 4) tonda(l, s); break; }
                break;
            }
            case Ruolo::rimessa: {
                std::vector<int> v;
                for (int s = 1; s <= corto - 2; ++s) v.push_back(s);
                d.mescola(v);
                for (int s : v) if (rotaie(static_cast<int>(i), s)) break;
                casse(r.area() / 24);
                break;
            }
            case Ruolo::pompe: if (!(corto >= 6 && d.si(0.6f) && fossa(-0.25f, fondo, vasca, 2)) && lungo >= 7) pilastri(3); break;
            case Ruolo::arena: {
                if (q_ == Quartiere::cisterne) {            // un bacino basso con quattro isole asciutte: chi ci sta sopra non prende la scossa
                    bacino(-0.25f, -0.25f);
                    for (int a : {lungo / 4, lungo - 1 - lungo / 4})
                        for (int b : {corto / 4, corto - 1 - corto / 4}) {
                            const int s = std::clamp(b, 2, corto - 3), l = std::clamp(a, 2, lungo - 3);
                            for (int u = 0; u < 2; ++u)
                                for (int w = 0; w < 2; ++w)
                                    if (const Casella c = cella(l < lungo / 2 ? l + u : l - u, s < corto / 2 ? s + w : s - w); di(c.x, c.y) >= 0) at(c).f = 0, at(c).pav = pav_lamiera, at(c).lato = calcare;
                            tonda(l, s);
                        }
                    break;
                }
                if (q_ == Quartiere::scalo) {               // due binari e un marciapiede in mezzo: da una parte all'altra si passa guardando
                    int primo = -1;
                    for (int k = 0; k < corto && primo < 0; ++k) for (int s : {corto / 4 + k, corto / 4 - k}) if (primo < 0 && s >= 2 && s <= corto - 3 && rotaie(static_cast<int>(i), s)) primo = s;
                    for (int k = 0, fatto = 0; k < corto && !fatto && primo >= 0; ++k)
                        for (int s : {corto - 1 - corto / 4 - k, corto - 1 - corto / 4 + k}) if (!fatto && s >= 2 && s <= corto - 3 && std::abs(s - primo) >= 4 && rotaie(static_cast<int>(i), s)) fatto = 1;
                    for (int l = 2 + (lungo - 5) % 4 / 2; l < lungo - 1; l += 4) tonda(l, corto / 2);
                    casse(std::max(2, r.area() / 60));
                    for (const Casella& c : celle(static_cast<int>(i), false)) if (at(c).pav == cassa) at(c).f = 0.5f, at(c).lato = cassa_bassa;
                    break;
                }
                // due file di colonne e qualche cassa bassa: ripari che si vedono, con giri larghi intorno
                const int s0 = corto >= 11 ? 3 : 2;
                for (int l = 2 + (lungo - 5) % 4 / 2; l < lungo - 1; l += 4) tonda(l, s0), tonda(l, corto - 1 - s0);
                if (q_ == Quartiere::castello) for (int q = 0; q < 4; ++q) mura(n, {{q & 1 ? r.x + r.w - 1 : r.x, q & 2 ? r.y + r.h - 1 : r.y}});
                casse(std::max(3, r.area() / 40));
                for (const Casella& c : celle(static_cast<int>(i), false)) if (at(c).pav == cassa) at(c).f = 0.5f, at(c).lato = cassa_bassa;
                break;
            }
            case Ruolo::armeria: if (lungo >= 7) pilastri(3); break;
            case Ruolo::ingresso: if (lungo >= 7 && d.si(0.7f)) pilastri(3); else sagoma(); break;
            case Ruolo::magazzino:
                if (lungo >= 10 && corto >= 6 && d.si(0.75f)) alza(2.4f), ballatoio();
                casse(r.area() / 9);
                break;
            case Ruolo::caldaia: {
                if (lungo >= 11 && corto >= 7 && d.si(0.6f)) alza(2.4f), ballatoio();
                // la caldaia: un blocco al centro con le bocche accese
                const int a = lungo / 2 - 1, b = corto / 2 - 1;
                std::vector<Casella> v;
                for (int l = 0; l < 2; ++l) for (int s = 0; s < 2; ++s) v.push_back(cella(a + l, b + s + (corto >= 7 ? 0 : 0)));
                if (mura(n, v))
                    for (const Casella& c : v)
                        for (int f = 0; f < 4; ++f)
                            if (di(c.x + DX[f], c.y + DY[f]) >= 0) {
                                const bool bocca = (f < 2) == lx || lungo == corto;
                                mappa.at(c.x, c.y).pelle[static_cast<std::size_t>(f)] = bocca ? forno : tubi, mappa.at(c.x, c.y).pelle_alta[static_cast<std::size_t>(f)] = mattone_scuro;
                                if (bocca) stato(c.x + DX[f], c.y + DY[f]) = stato(c.x + DX[f], c.y + DY[f]) == libera ? riservata : stato(c.x + DX[f], c.y + DY[f]);
                            }
                break;
            }
            case Ruolo::cortile: sagoma(); break;
            case Ruolo::montacarichi: case Ruolo::cabina: break;
            default: sagoma(); break;
        }
    }
}

// --- pelli ------------------------------------------------------------------------------------------------------------

void Livello::pelli() {
    Dado d = flusso(7);
    for (int y = 0; y < h_; ++y)
        for (int x = 0; x < w_; ++x) {
            const int chi = di(x, y);
            if (chi >= 0) continue;
            Cella& c = mappa.at(x, y);
            for (int f = 0; f < 4; ++f) {
                const int nx = x + DX[f], ny = y + DY[f];
                if (nx < 0 || ny < 0 || nx >= w_ || ny >= h_) continue;
                int n = di(nx, ny);
                const auto k = static_cast<std::size_t>(f);
                if (chi == -2) {                            // un passaggio: sopra l'architrave ogni sala ha il suo muro
                    if (n < 0) continue;
                    c.pelle_alta[k] = nodi_[static_cast<std::size_t>(n)].pelle.alto;
                    if (c.uso == Uso::segreto) {              // un indizio, non sempre: la parete che cede è diversa dalle vicine
                        const Pelle& p = nodi_[static_cast<std::size_t>(n)].pelle;
                        c.pelle[k] = !p.accenti.empty() && d.si(0.6f) ? d.uno_di(p.accenti) : p.lato;
                    }
                    continue;
                }
                if (n == -1 || c.pelle[k] != niente) continue;
                if (n == -2) {                              // il fianco di un arco: la pelle del corridoio
                    for (const Lato& l : lati_)
                        if (std::find(l.varco.begin(), l.varco.end(), Casella{nx, ny}) != l.varco.end()) n = nodi_[static_cast<std::size_t>(l.a)].corridoio ? l.a : l.b;
                    if (n < 0) continue;
                    c.pelle[k] = nodi_[static_cast<std::size_t>(n)].pelle.lato, c.pelle_alta[k] = nodi_[static_cast<std::size_t>(n)].pelle.alto;
                    continue;
                }
                const Pelle& p = nodi_[static_cast<std::size_t>(n)].pelle;
                // un muro diverso ogni tanto, mai due di fila
                const int ax = x - (f > 1), ay = y - (f < 2);
                const bool vicino = ax >= 0 && ay >= 0 && mappa.at(ax, ay).muro && mappa.at(ax, ay).pelle[k] != niente && mappa.at(ax, ay).pelle[k] != p.lato;
                c.pelle[k] = !p.accenti.empty() && !vicino && d.si(0.15f) ? d.uno_di(p.accenti) : p.lato, c.pelle_alta[k] = p.alto;
                // nell'arena delle officine le bocche dei forni guardano dentro, una ogni quattro passi
                if (nodi_[static_cast<std::size_t>(n)].ruolo == Ruolo::arena && q_ == Quartiere::officine && c.uso == Uso::niente && (f > 1 ? x : y) % 4 == 1) c.pelle[k] = forno, c.pelle_alta[k] = mattone_scuro;
            }
        }
    for (std::size_t i = 0; i < nodi_.size(); ++i)
        if (const int p = nodi_[i].premio; p >= 3) comando(static_cast<int>(i), p == 3 ? Uso::leva : p == 4 ? Uso::quadro : Uso::uscita, p == 3 ? leva : p == 4 ? quadro : uscita, p == 3 ? std::array{1.5f, 1.0f, 0.6f} : p == 4 ? std::array{0.9f, 1.05f, 1.2f} : std::array{0.62f, 0.98f, 0.70f}, d);
    for (const Bocca& b : bocche_) mappa.at(b.muro.x, b.muro.y).pelle[static_cast<std::size_t>(b.faccia)] = galleria;
    if (!bocche_.empty()) {                                 // il segnale: nelle rimesse e nell'arena, se no dove passa un treno, o appena si può
        int messi = 0;
        auto prova = [&](auto&& buona, int quanti_c) {
            for (std::size_t i = 0; i < nodi_.size() && messi < quanti_c; ++i)
                if (!nodi_[i].segreto && buona(nodi_[i])) messi += comando(static_cast<int>(i), Uso::segnale, segnale, {1.15f, 0.80f, 0.50f}, d);
        };
        prova([](const Nodo& n) { return n.ruolo == Ruolo::rimessa || n.ruolo == Ruolo::arena; }, 99);
        if (messi < 2) prova([](const Nodo& n) { return n.ruolo == Ruolo::stazione; }, 2);
        if (!messi) prova([](const Nodo& n) { return n.ruolo != Ruolo::cortile; }, 1);
    }
    if (q_ != Quartiere::cisterne) return;
    // il comando delle pompe: in ogni sala macchine e nell'arena; se il piano non ne ha, dove c'è l'acqua o appena si può
    int messi = 0;
    auto prova = [&](auto&& buona, int quanti_c) {
        for (std::size_t i = 0; i < nodi_.size() && messi < quanti_c; ++i)
            if (!nodi_[i].corridoio && !nodi_[i].segreto && buona(nodi_[i])) messi += comando(static_cast<int>(i), Uso::pompa, pompa, {0.55f, 1.0f, 0.95f}, d);
    };
    prova([](const Nodo& n) { return n.ruolo == Ruolo::pompe || n.ruolo == Ruolo::arena; }, 99);
    if (messi < 2) prova([](const Nodo& n) { return n.ruolo == Ruolo::cisterna; }, 2);
    if (!messi) prova([](const Nodo& n) { return n.ruolo != Ruolo::cortile; }, 1);
}

// Sulla parete più lontana dalle porte, davanti a una cella libera; se non c'è posto se ne accorge il controllo
bool Livello::comando(int i, Uso u, Sup s, std::array<float, 3> colore, Dado& d) {
    const Nodo& n = nodi_[static_cast<std::size_t>(i)];
    float voto = -1e9f;
    Casella muro, davanti;
    int faccia = -1;
    for (const Casella& c : celle(i)) {
        if (mappa.at(c.x, c.y).f != 0 || mappa.at(c.x, c.y).soletta()) continue;
        for (int f = 0; f < 4; ++f) {
            const int x = c.x + DX[f], y = c.y + DY[f];
            if (di(x, y) != -1 || mappa.at(x, y).uso != Uso::niente || x < 0 || y < 0) continue;
            float q = d.fra(0, 1.5f);
            for (int e : n.passaggi) for (const Casella& p : lati_[static_cast<std::size_t>(e)].varco) q += 0.25f * std::min(8.0f, conti::ipotenusa(static_cast<float>(p.x - c.x), static_cast<float>(p.y - c.y)));
            for (int k : {-1, 1}) if (di(x + (f > 1 ? k : 0), y + (f < 2 ? k : 0)) == -1 && di(c.x + (f > 1 ? k : 0), c.y + (f < 2 ? k : 0)) >= 0) q += 1.2f;      // non in un angolo
            if (q > voto) voto = q, muro = {x, y}, davanti = c, faccia = f ^ 1;
        }
    }
    if (faccia < 0) return false;
    Cella& c = mappa.at(muro.x, muro.y);
    c.uso = u, c.pelle[static_cast<std::size_t>(faccia)] = s;
    stato(davanti.x, davanti.y) = riservata;
    const float lx = static_cast<float>(davanti.x) + 0.5f + 0.30f * static_cast<float>(DX[faccia]), ly = static_cast<float>(davanti.y) + 0.5f + 0.30f * static_cast<float>(DY[faccia]);
    accendi(lx, ly, 0.85f, colore, 2.4f, Gruppo::fissa);
    return true;
}

}  // namespace officina
