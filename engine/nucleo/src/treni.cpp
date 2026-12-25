// I treni dello Scalo. Dove il pavimento è di rotaie da un muro all'altro passa un convoglio: la campana avvisa, tre secondi dopo arriva.
// Travolge chi trova sui binari, amici e nemici; mentre passa toglie la vista, ferma i colpi e copre i rumori. Il segnale lo ferma e lo chiama.
#include <algorithm>
#include <cmath>

#include "nucleo/mondo.hpp"

namespace officina {

namespace {
constexpr float CORSA = 7.5f / TIC, PASSO = 0.98f;          // celle al tic; da un carro all'altro
constexpr float FIANCO = 0.46f, MURO = 0.45f;               // quanto è largo ciò che prende sotto; quanto un carro si vede ancora dentro la galleria
constexpr int SOLITO = 24;                                  // secondi fra un treno e l'altro
float lontano(const Punto& a, const Punto& b) { return std::hypot(a.x - b.x, a.y - b.y); }
}  // namespace

void Mondo::posa_treni() {
    via_libera = !m_.linea_ferma;
    for (int asse = 0; asse < 2; ++asse) {
        const Sup rotaie = asse ? Sup::rotaie_y : Sup::rotaie_x;
        const int lungo = asse ? m_.altezza() : m_.larghezza(), largo = asse ? m_.larghezza() : m_.altezza();
        auto c = [&](int l, int s) -> const Cella& { return asse ? m_.at(s, l) : m_.at(l, s); };
        for (int s = 1; s + 1 < largo; ++s)
            for (int l = 1; l + 1 < lungo; ++l) {
                if (c(l, s).muro || c(l, s).pav != rotaie) continue;
                const int da = l;
                while (l + 1 < lungo && !c(l + 1, s).muro && c(l + 1, s).pav == rotaie && c(l + 1, s).f == c(da, s).f) ++l;
                if (!c(da - 1, s).muro || !c(l + 1, s).muro || l - da < 3) continue;      // un binario morto: non ci passa nessuno
                Linea q;
                q.lungo_x = !asse, q.da = static_cast<float>(da), q.a = static_cast<float>(l + 1), q.mezzo = static_cast<float>(s) + 0.5f, q.z = c(da, s).f;
                const auto n = static_cast<std::uint32_t>(linee.size());
                const std::uint32_t h = (seme_ + 77u * n) * 2654435761u;
                q.tempo = (6 + static_cast<int>(h >> 28)) * TIC, q.verso = h >> 27 & 1 ? 1 : -1;
                const int carri = 1 + std::clamp((l + 1 - da) / 3, 2, 5);
                for (int k = 0; k < carri; ++k) {
                    q.carri.push_back(static_cast<int>(cose.size()));
                    Cosa v = crea(k == 0 ? "locomotiva" : (h >> (k + 3) & 1) ? "vagone" : "pianale", q.punto(q.da), 0);
                    v.presente = false;
                    cose.push_back(v);
                }
                linee.push_back(q);
            }
    }
}

const Mondo::Linea* Mondo::pericolo(const Punto& p, float largo) const {
    for (const Linea& l : linee) {
        if (l.stato == Linea::attesa || (l.stato == Linea::avviso && l.durata - l.tempo > TIC)) continue;
        const float u = l.su(p);
        if (std::abs(l.fuori(p)) > largo || u < l.da - 0.3f || u > l.a + 0.3f || p.z > l.z + 0.9f || p.z < l.z - 0.5f) continue;
        const float coda = l.testa - static_cast<float>(l.verso) * PASSO * static_cast<float>(l.carri.size());
        if (l.stato == Linea::corre && (u - coda) * static_cast<float>(l.verso) < -0.2f) continue;       // da qui è già passato
        return &l;
    }
    return nullptr;
}

float Mondo::fragore(const Punto& p) const {
    float quanto = 0;
    for (const Linea& l : linee)
        if (l.stato == Linea::corre)
            quanto = std::max(quanto, std::clamp(1.0f - (lontano(p, l.punto(std::clamp(l.su(p), std::min(l.testa, l.testa - static_cast<float>(l.verso) * PASSO * static_cast<float>(l.carri.size())), std::max(l.testa, l.testa - static_cast<float>(l.verso) * PASSO * static_cast<float>(l.carri.size()))))) - 6.0f) / 9.0f, 0.0f, 1.0f));
    return quanto;
}

bool Mondo::in_mezzo(const Punto& a, const Punto& b) const {
    const float dx = b.x - a.x, dy = b.y - a.y, n = dx * dx + dy * dy;
    if (n < 0.01f) return false;
    for (const Linea& l : linee) {
        if (l.stato != Linea::corre) continue;
        for (int k : l.carri) {
            const Cosa& c = cose[static_cast<std::size_t>(k)];
            if (!c.presente) continue;
            const float t = std::clamp(((c.p.x - a.x) * dx + (c.p.y - a.y) * dy) / n, 0.0f, 1.0f);
            if (std::hypot(a.x + dx * t - c.p.x, a.y + dy * t - c.p.y) < 0.44f && a.z + (b.z - a.z) * t < c.p.z + (c.fatta ? c.fatta->alto : 1.0f)) return true;
        }
    }
    return false;
}

void Mondo::avvisa(Linea& l, int durata) { l.stato = Linea::avviso, l.tempo = 0, l.durata = durata, l.preso = false; }

int Mondo::fischia(const Punto& da) {
    if (!via_libera) return 0;
    int quante = 0;
    for (Linea& l : linee)
        if (l.stato == Linea::attesa && lontano(da, l.punto(std::clamp(l.su(da), l.da, l.a))) < 14.0f) avvisa(l, 110 + 40 * quante++);
    return quante;
}

// Un passo di lato, fuori dai binari: senza dare l'allarme, che un treno qui è cosa di tutti i giorni
void Mondo::si_scansa(Guardia& a, const Linea& l) {
    const auto d = distanze(nodo(a.p), a.tipo == Tipo::cane ? Passo::cane : Passo::guardie, 5);
    float meglio = 1e9f;
    int dove = -1;
    for (std::size_t n = 0; n < d.size(); ++n) {
        if (d[n] < 1) continue;
        const Punto q = centro(static_cast<int>(n));
        if (std::abs(l.fuori(q)) < 0.9f && l.su(q) > l.da && l.su(q) < l.a) continue;
        if (const float v = static_cast<float>(d[n]) + 0.4f * lontano(q, a.p); v < meglio) meglio = v, dove = static_cast<int>(n);
    }
    if (dove < 0) return;
    vai(a, dove), a.scansa = 2 * TIC;
}

void Mondo::travolge(Linea& l) {
    const float v = static_cast<float>(l.verso);
    auto sotto = [&](const Punto& p) {
        if (std::abs(l.fuori(p)) > FIANCO || std::abs(p.z - l.z) > 0.8f) return false;
        return std::any_of(l.carri.begin(), l.carri.end(), [&](int k) { const Cosa& c = cose[static_cast<std::size_t>(k)]; return c.presente && std::abs(l.su(p) - l.su(c.p)) < 0.60f; });
    };
    if (!l.preso && esito == Esito::in_corso && sotto(g.p)) {
        l.preso = true, ++g.sfiorato;
        const float lato = l.fuori(g.p) < 0 ? -1.0f : 1.0f, avanti = 0.10f * v, via = 0.17f * lato;
        g.vx = l.lungo_x ? avanti : via, g.vy = l.lungo_x ? via : avanti;
        suona(Suono::schianto, g.p, 1.2f), grana({g.p.x, g.p.y, g.p.z + 0.4f}, Grana::sangue, 14, 0.03f, {g.vx * 4, g.vy * 4, 0.4f});
        ferisci(52, l.punto(l.testa), Colpa::treno);
    }
    for (Guardia& a : guardie) {
        if (!a.viva() || a.investito > 0 || !sotto(a.p)) continue;
        a.investito = 2 * TIC;
        const bool comanda_lui = capo(a.tipo);
        causa_ = Causa::altrui;
        const Punto da = l.punto(l.su(a.p) - v * 0.8f);
        suona(Suono::schianto, a.p, 1.2f);
        grana({a.p.x, a.p.y, a.p.z + 0.5f}, Grana::sangue, 22, 0.05f, {l.lungo_x ? v : 0.0f, l.lungo_x ? 0.0f : v, 0.5f});
        colpisci(a, comanda_lui ? 130 : 400, da, Parte::corpo, 1);
        g.travolti += !a.viva() && !comanda_lui;
        if (!comanda_lui) continue;
        ++g.capo_travolto;
        for (float s : {1.0f, -1.0f, 0.0f}) {               // sbalzato sulla banchina
            const Punto q = s != 0 ? (l.lungo_x ? Punto{a.p.x, l.mezzo + s * 0.95f, a.p.z + 0.3f} : Punto{l.mezzo + s * 0.95f, a.p.y, a.p.z + 0.3f}) : a.p;
            if (s != 0 && !libero(q, 0.28f, 0.9f, 0.4f)) continue;
            a.p.x = q.x, a.p.y = q.y;
            break;
        }
        if (const float s = m_.appoggio(static_cast<int>(a.p.x), static_cast<int>(a.p.y), a.p.z + 0.1f, 0.4f); s > -999.0f) a.p.z = s;
        a.cammino.clear();
        if (a.viva()) fase(a, Fase::ricarica, 130), notizia = "Il treno l'ha preso in pieno: adesso!";
    }
    // ciò che qualcuno ha lasciato in mezzo ai binari
    for (std::size_t i = 0; i < cose.size(); ++i) {
        const Cosa& c = cose[i];
        if (!c.presente || c.raggio <= 0 || c.nome == "locomotiva" || c.nome == "vagone" || c.nome == "pianale" || !sotto(c.p)) continue;
        if (c.tipo == Cosa::barile) danneggia_barile(i, 2);
        else if (c.tipo == Cosa::arredo && c.fatta && c.fatta->regge) rompi(i, {l.lungo_x ? v : 0.0f, l.lungo_x ? 0.0f : v, 0.3f});
    }
}

void Mondo::muovi_treni() {
    for (std::size_t n = 0; n < linee.size(); ++n) {
        Linea& l = linee[n];
        const float v = static_cast<float>(l.verso);
        if (l.stato == Linea::attesa) {
            if (via_libera && --l.tempo <= 0) avvisa(l, PREAVVISO);
            continue;
        }
        ++l.tempo;
        if (l.stato == Linea::avviso) {
            if (corrente && l.tempo % 34 == 1) {            // senza corrente la campana tace, ma il treno passa lo stesso
                Punto dove = l.punto(0.5f * (l.da + l.a));
                float vicino = 7.0f;
                for (Cosa& c : cose) if (c.presente && c.nome == "campana") if (const float d = lontano(c.p, l.punto(std::clamp(l.su(c.p), l.da, l.a))); d < 5.0f) { c.trema = 20; if (d < vicino) vicino = d, dove = c.p; }
                suona(Suono::campana, dove, 1.3f);
            }
            if (l.tempo == l.durata - 60) suona(Suono::fischio, l.punto(l.verso > 0 ? l.da : l.a), 1.2f);
            if (l.tempo >= l.durata) l.stato = Linea::corre, l.tempo = 0, l.testa = (l.verso > 0 ? l.da : l.a) - v * MURO;
        } else {
            l.testa += v * CORSA;
            bool finito = true;
            for (std::size_t k = 0; k < l.carri.size(); ++k) {
                Cosa& c = cose[static_cast<std::size_t>(l.carri[k])];
                const float u = l.testa - v * PASSO * static_cast<float>(k);
                c.p = l.punto(u), c.ang = l.lungo_x ? (v > 0 ? 0.0f : 3.14159265f) : v * 1.57079633f;
                c.presente = u > l.da - MURO && u < l.a + MURO;
                finito = finito && (l.verso > 0 ? u >= l.a + MURO : u <= l.da - MURO);
            }
            if (l.tempo % 20 == 1) suona(Suono::treno, l.punto(std::clamp(l.testa - v * 1.5f, l.da, l.a)), 1.4f);
            if (const Cosa& c = cose[static_cast<std::size_t>(l.carri[0])]; c.presente && l.testa > l.da && l.testa < l.a) {
                const Punto camino = l.punto(l.testa + v * 0.22f);
                if (l.tempo % 3 == 0) grana({camino.x, camino.y, c.p.z + 1.05f}, Grana::fumo, 2, 0.012f, {0, 0, 0.9f});
                if (l.tempo % 5 == 0) for (float s : {-0.25f, 0.25f}) grana({c.p.x + (l.lungo_x ? 0.0f : s), c.p.y + (l.lungo_x ? s : 0.0f), l.z + 0.04f}, Grana::scintilla, 2, 0.02f, {l.lungo_x ? -v : 0.0f, l.lungo_x ? 0.0f : -v, 0.4f});
            }
            travolge(l);
            if (finito) {
                for (int k : l.carri) cose[static_cast<std::size_t>(k)].presente = false;
                l.stato = Linea::attesa, l.verso = -l.verso;
                l.tempo = (m_.treni > 0 ? m_.treni : SOLITO) * TIC + static_cast<int>(n * 53 % 4) * TIC;
                continue;
            }
        }
        // chi sta sui binari sente la campana e si toglie; un mutante no, chi spara ci mette di più
        for (Guardia& a : guardie) {
            if (!a.viva() || a.dorme || a.scansa > 0 || a.tipo == Tipo::mutante || capo(a.tipo) || std::abs(l.fuori(a.p)) > 0.62f || l.su(a.p) < l.da || l.su(a.p) > l.a || std::abs(a.p.z - l.z) > 0.5f) continue;
            const int pronto = 25 + static_cast<int>(70.0f * (1.0f - a.animo.acume)) + (a.allertata ? 45 : 0);
            if ((l.stato == Linea::avviso && l.tempo < pronto) || (l.stato == Linea::corre && (l.su(a.p) - l.testa) * v < 0)) continue;
            si_scansa(a, l);
        }
    }
}

}  // namespace officina
