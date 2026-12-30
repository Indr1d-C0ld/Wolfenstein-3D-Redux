// Gli obiettivi: ognuno si raggiunge, al momento giusto e una volta sola; il profilo li ricorda; le mappe fatte in casa non li regalano;
// ognuno ha la sua icona; e una notte giocata da cima a fondo ne sblocca qualcuno.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <sstream>

#include "doctest/doctest.h"
#include "editor.hpp"
#include "nucleo/fogge.hpp"
#include "nucleo/carriera.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spedizione.hpp"

using namespace officina;

namespace {
constexpr int OGGI = 20261224;
Mappa sala_obiettivi(const char* lato = "pietra") {
    std::string t = R"(cella # muro lato=LATO alto=pietra_alta
cella . f=0 c=1.6
cella E muro lato=uscita alto=rivetti uso=uscita
partenza 2.5 3.5 0
pianta
##############
#............#
#............#
#............E
#............#
#............#
##############
fine
)";
    t.replace(t.find("LATO"), 4, lato);
    return Mappa::leggi(t);
}
// Un piano, una notte e una carriera da mettere nella situazione che serve; poi li si fa guardare a chi li guarda nel gioco
struct Banco {
    Carriera vita;
    Cronista chi{vita};
    Mondo m{sala_obiettivi(), 5, 0};
    Spedizione s{3};
    Pagella p;
    Rapporto r;
    Banco() {
        chi.data(OGGI), chi.comincia(Origine::notte), p.superato = true, s.stato = Spedizione::Stato::dentro, s.strada[0] = 0;
        nemici(5);
    }
    void nemici(int n, Tipo t = Tipo::guardia) { for (int k = 0; k < n; ++k) { Guardia a; a.tipo = t, a.p = {8.5f, 3.5f, 0}, m.guardie.push_back(a); } }
    void caduto(std::size_t k) { m.guardie[k].fase = Fase::morto, m.guardie[k].vita = 0; }
    void passo() { chi.tic(m, &s); }
    void esce() { chi.chiude(m, p, &s); }
    void sosta(bool comprato = false) { s.stato = Spedizione::Stato::mappa, chi.notte(s, comprato); }
    void finita() { s.stato = Spedizione::Stato::finita, chi.notte(s); }
    void disegna(int mappe = 1) { chi.disegna(r, mappe); }
};
void allaga(Banco& b) {                                   // lo stesso piano, con l'acqua
    Mappa q = sala_obiettivi();
    q.acqua_bassa = -0.42f, q.acqua_alta = -0.06f;
    const std::vector<Guardia> chi = b.m.guardie;
    b.m = Mondo(q, 5, 0), b.m.guardie = chi;
}
using Strada = std::function<void(Banco&, bool)>;           // vero: ci si arriva; falso: manca un soffio
Strada conto(Conto c, std::int64_t quanto) {
    return [=](Banco& b, bool si) { b.vita.conti[static_cast<std::size_t>(c)] = quanto - !si, b.chi.carriera(); };
}
Strada pezzi(int quanti, int da = 0) {
    return [=](Banco& b, bool si) { for (int k = 0; k < quanti - !si; ++k) b.vita.pezzi[static_cast<std::size_t>(da + k)] = 1; b.chi.carriera(); };
}
Arma con(int fuori, int mimetica = -1) {                    // la prima arma che nasce proprio così
    for (std::uint32_t k = 1;; ++k) {
        const Arma a{Modello::mitra, Rarita::cimelio, {}, {}, 0, seme_di_fattura(static_cast<Rarita>(k % 4), k * 7919 * 16)};
        const Fattura f = fattura(a);
        if ((fuori < 0 || f.fuori_serie() == fuori) && (mimetica < 0 || f.veste.mimetica == mimetica)) return a;
    }
}
Strada con_questa(int quanti, int mimetica = -1) { return [=](Banco& b, bool si) { b.m.g.armi[1] = con(-1, mimetica), b.m.g.armi[1].caduti = quanti - !si, b.passo(); }; }
Strada sezioni_viste(int quante) { return [=](Banco& b, bool si) { for (int k = 0; k < quante - !si; ++k) b.vita.fogge[static_cast<std::size_t>(1 + k / FOGGE)] |= static_cast<std::uint16_t>(1 << k % FOGGE); b.chi.carriera(); }; }
Strada rigore_vinto(int k) { return [=](Banco& b, bool si) { b.vita.rigore_vinto = k - !si, b.chi.carriera(); }; }
template <class F> Strada esame(F f) { return [=](Banco& b, bool si) { f(b.r, si), b.disegna(); }; }
void veste(Banco& b, int quanti, Rarita r) { for (int k = 0; k < quanti; ++k) b.m.g.vesti[static_cast<std::size_t>(k)].modello = static_cast<std::uint8_t>(1 + 4 * k), b.m.g.vesti[static_cast<std::size_t>(k)].rarita = r; }

const std::map<std::string, Strada>& strade() {
    static const std::map<std::string, Strada> S{
        // la notte
        {"si_sale", conto(Conto::piani, 1)}, {"aria", conto(Conto::vinte, 1)}, {"ascensorista", conto(Conto::piani, 50)}, {"di_casa", conto(Conto::vinte, 10)},
        {"giro", [](Banco& b, bool si) { for (int k = 0; k < 4; ++k) b.s.piani[static_cast<std::size_t>(k)][0].carattere = static_cast<Indole>(k), b.s.strada[static_cast<std::size_t>(k)] = 0; b.s.riga = 3 + si, b.sosta(); }},
        {"quattro", [](Banco& b, bool si) { b.s.minuti = si ? 360 : 361, b.finita(); }}, {"un_fiato", [](Banco& b, bool si) { b.s.cadute = !si, b.finita(); }}, {"giorno", [](Banco& b, bool si) { b.s.minuti = si ? Spedizione::ALBA : Spedizione::ALBA - 1, b.finita(); }},
        // i comandanti
        {"castellano", conto(Conto::castellano, 1)}, {"primario", conto(Conto::primario, 1)}, {"fonditore", conto(Conto::fonditore, 1)}, {"stroncate", conto(Conto::fonditore, 50)},
        {"sospeso", [](Banco& b, bool si) { b.nemici(1, Tipo::primario), b.s.ferite = 20; if (si) b.caduto(5); b.passo(); }},
        {"udienza", [](Banco& b, bool si) { b.nemici(1, Tipo::castellano), b.m.tempo = 90 * TIC - si, b.esce(); }},
        {"guanti", [](Banco& b, bool si) { b.nemici(1, Tipo::castellano), b.m.tempo = 200 * TIC, b.m.g.subiti = 20 - si, b.esce(); }},
        {"chirurgia", [](Banco& b, bool si) { b.nemici(1, Tipo::fonditore), b.m.g.abbattuti = 7 - si, b.esce(); }},
        // ombra
        {"zitto", conto(Conto::silenziose, 1)}, {"sospiri", conto(Conto::silenziose, 100)},
        {"tappeto", [](Banco& b, bool si) { b.caduto(0), b.m.g.trascina = 0, b.m.guardie[0].luce = 0.5f, b.passo(), b.m.guardie[0].luce = si ? 0.1f : 0.25f, b.passo(); }},
        {"appello", [](Banco& b, bool si) { b.m.g.silenziose = 5 + si, b.passo(); }},
        {"canna_pulita", [](Banco& b, bool si) { b.m.g.sparati = !si, b.esce(); }}, {"mai_stato", [](Banco& b, bool si) { b.m.notato = !si, b.esce(); }}, {"obiettore", [](Banco& b, bool si) { b.m.g.abbattuti = !si, b.esce(); }},
        {"nessuno_sa", [](Banco& b, bool si) { b.s.minuti = 400, b.s.abbattuti = 30, b.s.silenziose = 9 + si, b.finita(); }},
        // assalto
        {"cento", [](Banco& b, bool si) { b.vita.conti[static_cast<std::size_t>(Conto::guardie)] = 60, b.vita.conti[static_cast<std::size_t>(Conto::cani)] = 39 + si, b.chi.carriera(); }},
        {"registro", conto(Conto::scelti, 2000)}, {"colletto", conto(Conto::testa, 200)}, {"amico", conto(Conto::altrui, 1)},
        {"due_con_una", [](Banco& b, bool si) { b.m.meriti.assign(1 + static_cast<std::size_t>(si), {Merito::scoppio, 10}), b.passo(); }},
        {"senza_fiato", [](Banco& b, bool si) { b.m.meriti = {{Merito::caduto, 10}}; for (int k = 0; k < 8; ++k) b.m.tempo += k == 4 && !si ? 4 * TIC : 4 * TIC - 1, b.passo(); }},
        {"piazza_pulita", [](Banco& b, bool si) { b.nemici(15); for (std::size_t k = 0; k < 19 + static_cast<std::size_t>(si); ++k) b.caduto(k); b.esce(); }},
        {"buon_cane", [](Banco& b, bool si) { b.nemici(2, Tipo::cane), b.m.g.per_tipo[static_cast<std::size_t>(Tipo::cane)] = !si, b.esce(); }},
        // armi
        {"pistola", conto(Conto::pistola, 100)}, {"mitra", conto(Conto::mitra, 300)}, {"fucile", conto(Conto::fucile, 100)}, {"perfette", conto(Conto::perfette, 100)}, {"rotante", conto(Conto::rotante, 500)}, {"lama", conto(Conto::lama, 100)},
        {"mano_sicura", [](Banco& b, bool si) { b.m.g.sparati = 20, b.m.g.a_segno = 15 + si, b.esce(); }},
        {"nome_proprio", [](Banco& b, bool si) { b.m.g.armi[2] = b.m.g.armi[1]; for (std::size_t k = 0; k < 2 + static_cast<std::size_t>(si); ++k) b.m.g.armi[k].rarita = Rarita::unico; b.passo(); }},
        // materia
        {"inquilino", conto(Conto::rotti, 100)}, {"da_rifare", conto(Conto::rotti, 700)},
        {"pressione", [](Banco& b, bool si) { b.m.g.da_sparo = 0, b.m.getti = {{{}, {}, si ? Materia::vapore : Materia::ferro, 259}}, b.passo(); }},
        {"vino", [](Banco& b, bool si) { b.m.g.da_sparo = si ? 0 : 30, b.m.getti = {{{}, {}, Materia::vino, 159}}, b.passo(); }},
        {"spento", [](Banco& b, bool si) { b.m.buie.assign(4 + static_cast<std::size_t>(si), 0), b.passo(); }},
        {"campionario", [](Banco& b, bool si) { b.m.g.da_sparo = 0; for (int k = 0; k < 9 + si; ++k) b.m.urti.push_back({{}, {}, static_cast<Materia>(k), 1, 0}); b.m.urti.push_back({{}, {}, Materia::carne, 1, 0}), b.passo(); }},
        {"catena", [](Banco& b, bool si) { for (int k = 0; k < 4; ++k) { Cosa c{}; c.tipo = Cosa::barile, c.presente = k == 3 && !si, b.m.cose.push_back(c); } b.passo(); }},
        {"cavaliere", [](Banco& b, bool si) { Cosa c{}; c.tipo = Cosa::arredo, c.nome = "armatura", c.presente = !si, b.m.cose.push_back(c), b.passo(); }},
        // segreti e tesori
        {"spiffero", conto(Conto::segreti, 1)}, {"mani_lunghe", conto(Conto::tesori, 200)}, {"scassinatore", conto(Conto::casse, 100)}, {"muri_carta", conto(Conto::segreti, 75)}, {"tesoreria", conto(Conto::moneta, 1000000)},
        {"pianta", [](Banco& b, bool si) { b.m.pianta_trovata = si, b.passo(); }},
        {"setaccio", [](Banco& b, bool si) { b.m.segreti = b.m.segreti_trovati = 2, b.m.casse = b.m.casse_aperte = 1, b.m.tesori = 5, b.m.g.tesori = 4 + si, b.esce(); }},
        {"guardare", [](Banco& b, bool si) { b.s.piani[0][0].carattere = Indole::caveau, b.m.tesori = 9, b.m.g.tesori = !si, b.esce(); }},
        // raccolta
        {"conservare", pezzi(1)}, {"mezza", pezzi(15)}, {"cinque_su_cinque", pezzi(5, 5)}, {"tre_serie", pezzi(15, 10)}, {"museo", pezzi(REPERTI)}, {"rigattiere", conto(Conto::doppioni, 15)},
        {"giornata", [](Banco& b, bool si) { b.p.reperti = {1, 7}; if (si) b.p.reperti.push_back(9); b.esce(); }},
        {"solo_uno", [](Banco& b, bool si) { for (int k = 0; k < REPERTI; ++k) if ((reperto(k).rarita == Rarita::unico) == si) { b.vita.pezzi[static_cast<std::size_t>(k)] = 1; break; } b.chi.carriera(); }},
        // guardaroba
        {"cliente", [](Banco& b, bool si) { b.sosta(si); }}, {"materasso", [](Banco& b, bool si) { b.s.corredo.monete = 19999 + si, b.sosta(); }},
        {"su_misura", [](Banco& b, bool si) { veste(b, 3 + si, Rarita::comune), b.passo(); }}, {"sartoria", [](Banco& b, bool si) { veste(b, 4, Rarita::cimelio); if (!si) b.m.g.vesti[2].rarita = Rarita::scelto; b.passo(); }},
        {"appartenuto", [](Banco& b, bool si) { veste(b, 1, si ? Rarita::unico : Rarita::cimelio), b.passo(); }},
        {"scaffali", [](Banco& b, bool si) {                // comprando davvero
            b.s = Spedizione(3), b.s.corredo.monete = 900000;
            auto banco = b.s.banco();
            for (std::size_t k = 0, salta = si ? 99u : 0u; k < banco.size(); ++k) if (const auto t = banco[k].tipo; t == Offerta::arma || t == Offerta::modulo || t == Offerta::veste) { if (salta-- != 0) b.s.acquista(banco, k); }
            b.sosta(); }},
        {"tetto", [](Banco& b, bool si) {                   // con una carriera e degli abiti veri
            b.vita.esperienza = Carriera::serve(Carriera::LIVELLI), b.vita.pezzi.fill(1);
            for (int giro = 0; giro < 5; ++giro) for (int k = 0; k < PERIZIE; ++k) b.vita.impara(k);
            Corredo& c = b.m.g;
            c.innati = b.vita.vantaggi();
            Caso caso(4);
            for (int k = 0; k < 400 && si; ++k) {
                const Indumento prima = c.indossa(cuci(k % 4, Rarita::unico, caso));
                Banco prova;
                static_cast<Corredo&>(prova.m.g) = c, prova.passo();
                if (prova.vita.obiettivi[static_cast<std::size_t>(obiettivo_di("tetto"))]) break;
                if (prima.c_e() && k % 3) c.indossa(prima);
            }
            if (!si) c.innati = {};
            c.rivesti(), b.passo(); }},
        {"maniche", [](Banco& b, bool si) { b.s.riga = 6, b.s.strada[6] = 0; if (!si) veste(b, 1, Rarita::comune); b.esce(); }},
        // rigori
        {"duro", [](Banco& b, bool si) { b.s.rigore = si, b.esce(); }}, {"coprifuoco", rigore_vinto(1)}, {"razioni", rigore_vinto(2)}, {"voce", rigore_vinto(3)}, {"ritirata", rigore_vinto(4)}, {"assedio", rigore_vinto(5)}, {"ultima_istanza", rigore_vinto(6)},
        {"filo", [](Banco& b, bool si) { b.s.rigore = 3 + si, b.finita(); }},
        // mestiere
        {"lezione", [](Banco& b, bool si) { b.vita.esperienza = Carriera::serve(1 + si), b.vita.impara(0), b.chi.carriera(); }},
        {"eclettico", [](Banco& b, bool si) { b.vita.esperienza = Carriera::serve(9); for (int q = 0; q < 4 + si; ++q) b.vita.impara(q * PERIZIE / 5); b.chi.carriera(); }},
        {"maestria", [](Banco& b, bool si) { b.vita.esperienza = Carriera::serve(30); for (int giro = 0; giro < 5; ++giro) for (int k = 0; k < PERIZIE / 5 - !si; ++k) b.vita.impara(k); b.chi.carriera(); }},
        {"fisionomista", conto(Conto::studiati, 500)}, {"cercavo", conto(Conto::ricercatori, 1)}, {"lode", conto(Conto::voto_s, 1)},
        {"leggenda", [](Banco& b, bool si) { b.vita.esperienza = Carriera::serve(Carriera::LIVELLI) - !si, b.chi.carriera(); }},
        {"fine_carriera", [](Banco& b, bool si) { b.s.nemesi = {"Weiss", 2 + si, Tempra::freddo}, b.m.guardie[2].chi = "Weiss", b.caduto(2), b.passo(); }},
        // incarichi
        {"gia_che_cero", conto(Conto::incarichi, 1)}, {"tuttofare", conto(Conto::incarichi, 50)},
        {"linea_muta", [](Banco& b, bool si) { b.m.impegno.quale = Incarico::radio, b.m.impegno.stato = Impegno::fatto, b.m.impegno.di_nascosto = si, b.passo(); }},
        {"scottatura", [](Banco& b, bool si) { b.m.impegno.quale = Incarico::dispaccio, b.m.impegno.stato = Impegno::fatto, b.m.impegno.fuoco = Impegno::ACCORTO - !si, b.passo(); }},
        {"orecchio", [](Banco& b, bool si) { b.m.impegno.quale = Incarico::carte, b.m.impegno.stato = Impegno::fatto, b.m.impegno.d_un_fiato = si, b.passo(); }},
        {"mestieri", [](Banco& b, bool si) { for (int k = 0; k < 6 + si; ++k) b.vita.conti[static_cast<std::size_t>(Conto::radio) + static_cast<std::size_t>(k)] = 1; b.chi.carriera(); }},
        {"straordinari", [](Banco& b, bool si) { for (int k = 0; k < 6; ++k) b.s.compiuti[static_cast<std::size_t>(k)] = Incarico::radio; b.s.cadute = !si, b.finita(); }},
        {"miccia", [](Banco& b, bool si) { b.m.impegno.quale = Incarico::deposito, b.m.impegno.stato = Impegno::aperto, b.m.impegno.innesco = si ? 40 : -1, b.esce(); }},
        // arsenale
        {"era_aperto", conto(Conto::sfondate, 1)}, {"niente_sprechi", conto(Conto::dardi, 30)}, {"legna", conto(Conto::accesi, 100)}, {"non_e_un_arma", conto(Conto::segnalatore, 1)}, {"parte_della_mano", conto(Conto::balestra, 300)},
        {"sorridete", [](Banco& b, bool si) { b.m.g.abbagliati = 4 + si, b.passo(); }}, {"mela", [](Banco& b, bool si) { b.m.g.per_causa[static_cast<std::size_t>(Causa::balestra)] = 7 + si, b.passo(); }},
        {"armeria", [](Banco& b, bool si) { for (int k = 0; k < MODELLI; ++k) b.vita.conti[static_cast<std::size_t>(Conto::pistola) + static_cast<std::size_t>(k)] = k ? 40 : 39 + si; b.chi.carriera(); }},
        // cisterne
        {"rubinetto", conto(Conto::pompate, 1)}, {"palombaro", conto(Conto::palombaro, 1)}, {"contraria", conto(Conto::fulminati, 1)}, {"bagnino", conto(Conto::fulminati, 25)},
        {"asciutte", [](Banco& b, bool si) { allaga(b), b.m.g.guadi = !si, b.esce(); }}, {"acqua_in_bocca", [](Banco& b, bool si) { allaga(b), b.m.notato = !si, b.esce(); }},
        {"secca", [](Banco& b, bool si) { allaga(b), b.nemici(1, Tipo::palombaro), b.m.livello = si ? -0.42f : -0.30f, b.esce(); }}, {"alta_marea", [](Banco& b, bool si) { allaga(b), b.m.livello = -0.06f, b.m.pompe = !si, b.esce(); }},
        // scalo
        {"scambista", conto(Conto::segnalati, 1)}, {"capolinea", conto(Conto::capostazione, 1)}, {"in_orario", conto(Conto::travolti, 1)}, {"fragore", conto(Conto::coperti, 10)},
        {"coincidenza", [](Banco& b, bool si) { b.m.g.travolti = 2 + si, b.passo(); }}, {"fischiato", [](Banco& b, bool si) { b.m.linee.emplace_back(), b.m.g.capo_travolto = si, b.esce(); }},
        {"clandestino", [](Banco& b, bool si) { b.m.linee.emplace_back(), b.m.notato = !si, b.esce(); }}, {"biglietto", [](Banco& b, bool si) { b.m.linee.emplace_back(), b.m.g.sfiorato = si, b.esce(); }},
        // rovine
        {"breccia", conto(Conto::brecce, 1)}, {"riparo", conto(Conto::ribaltati, 20)}, {"al_volo", conto(Conto::centrati, 15)}, {"trasloco", conto(Conto::casse_rotte, 100)},
        {"sansone", conto(Conto::colonne, 10)}, {"soffitto", conto(Conto::sepolti, 10)}, {"conto_danni", conto(Conto::marchi, 100000)}, {"cantina", conto(Conto::incendi, 1)},
        // armaioli
        {"fuori_serie", [](Banco& b, bool si) { b.m.g.armi[1] = con(si), b.passo(); }}, {"su_ordinazione", [](Banco& b, bool si) { b.m.g.armi[1] = con(3 + si), b.passo(); }},
        {"venti_tacche", con_questa(20)}, {"vecchia_amica", con_questa(120)}, {"tiene_ancora", con_questa(10, 5)}, {"mezzo_catalogo", sezioni_viste(52)}, {"catalogo", sezioni_viste(104)},
        {"officine", [](Banco& b, bool si) { b.vita.case_viste = si ? 63 : 47, b.chi.carriera(); }},
        // il Mulino
        {"capriata", conto(Conto::lavori, 1)}, {"a_casa", conto(Conto::riportate, 10)}, {"parola", conto(Conto::contratti, 5)},
        {"a_tavola", [](Banco& b, bool si) { b.vita.conti[static_cast<std::size_t>(Conto::prigioniero)] = 1000, b.vita.casa.gradi[static_cast<std::size_t>(Stanza::dormitorio)] = static_cast<std::uint8_t>(2 + si), b.chi.carriera(); }},
        {"centro", [](Banco& b, bool si) { b.vita.casa.tiro[3] = 249 + si, b.chi.carriera(); }}, {"calendario", [](Banco& b, bool si) { b.vita.casa.fila = 6 + si, b.chi.carriera(); }},
        {"fondamenta", [](Banco& b, bool si) { b.vita.casa.gradi.fill(3), b.vita.casa.gradi[2] = static_cast<std::uint8_t>(2 + si), b.chi.carriera(); }},
        {"natura_morta", [](Banco& b, bool si) { b.vita.casa.angoli.fill(4), b.vita.casa.angoli[5] = si, b.chi.carriera(); }},
        // pesi e cadute
        {"di_peso", conto(Conto::smossi, 50)}, {"contrordine", conto(Conto::rialzati, 10)}, {"luce_piena", conto(Conto::lampadari, 10)}, {"domino", conto(Conto::catena, 1)}, {"peso_massimo", conto(Conto::schiacciati, 15)},
        {"a_portata", conto(Conto::ascoltate, 1)}, {"pettegolo", conto(Conto::ascoltate, 25)}, {"soffiata", conto(Conto::notizie, 5)}, {"buonanotte", conto(Conto::nel_sonno, 3)}, {"bocca_piena", conto(Conto::occupati, 15)}, {"falena", conto(Conto::falene, 3)},
        {"copione", [](Banco& b, bool si) { for (int k = 0; k < 59 + si; ++k) b.vita.sente("ozio " + std::to_string(k)); b.chi.carriera(); }},
        {"non_disturbare", [](Banco& b, bool si) { b.m.notato = !si, b.m.esito = Esito::vinta, b.m.guardie[0].turno.fa = Faccenda::dorme; b.esce(); }},
        {"birilli", [](Banco& b, bool si) { b.m.g.birilli = 2 + si, b.passo(); }}, {"ritorno", [](Banco& b, bool si) { b.m.g.autogol = si, b.esce(); }},
        {"catasta", [](Banco& b, bool si) { b.m.g.lanci = 1; for (int k = 0; k < 2 + si; ++k) { Cosa c; c.tipo = Cosa::arredo, c.nome = "cassetta", c.p = {2.5f, 2.5f, 0.36f * static_cast<float>(k)}, c.fermo = true, b.m.cose.push_back(c); } b.passo(); }},
        // editor
        {"geometra", esame([](Rapporto& r, bool si) { if (!si) r.difetti = {"manca l'uscita"}; })}, {"fabbro", esame([](Rapporto& r, bool si) { r.serrature = 2 + si; })}, {"doppi_fondi", esame([](Rapporto& r, bool si) { r.segreti = 2 + si; })},
        {"affollata", esame([](Rapporto& r, bool si) { r.nemici = 29 + si; })}, {"arredatore", esame([](Rapporto& r, bool si) { r.tipi = 24 + si; })}, {"assemblea", esame([](Rapporto& r, bool si) { r.capi = 2 + si; })},
        {"collana", [](Banco& b, bool si) { b.disegna(4 + si); }}, {"padrone", [](Banco& b, bool si) { b.nemici(4 + si), b.p.disegnata = true, b.chi.comincia(Origine::propria), b.esce(); }},
    };
    return S;
}
std::size_t indice(const char* sigla) { const int k = obiettivo_di(sigla); REQUIRE(k >= 0); return static_cast<std::size_t>(k); }
std::string senza(const std::string& testo, std::initializer_list<const char*> parole) {       // il file senza le righe che cominciano così
    std::istringstream f(testo);
    std::string q;
    for (std::string r; std::getline(f, r);) if (std::none_of(parole.begin(), parole.end(), [&](const char* p) { return r.starts_with(p); })) q += r + "\n";
    return q;
}
}  // namespace

TEST_SUITE("obiettivi") {
    TEST_CASE("ogni obiettivo si raggiunge, non un passo prima, e una volta sola") {
        CHECK(strade().size() == static_cast<std::size_t>(OBIETTIVI));
        for (int k = 0; k < OBIETTIVI; ++k) {
            const Obiettivo& o = obiettivo(k);
            const std::string sigla = o.sigla;
            CAPTURE(sigla);
            const auto strada = strade().find(sigla);
            REQUIRE(strada != strade().end());
            const auto q = static_cast<std::size_t>(k);
            Banco quasi;
            strada->second(quasi, false);
            CHECK(quasi.vita.obiettivi[q] == 0);
            CHECK(std::count(quasi.chi.nuovi.begin(), quasi.chi.nuovi.end(), k) == 0);
            Banco b;
            strada->second(b, true);
            CHECK(b.vita.obiettivi[q] == OGGI);
            CHECK(std::count(b.chi.nuovi.begin(), b.chi.nuovi.end(), k) == 1);
            b.chi.data(OGGI + 1), b.chi.comincia(Origine::notte);                  // rifarlo domani non lo riannuncia e non cambia la data
            strada->second(b, true);
            CHECK(b.vita.obiettivi[q] == OGGI);
            CHECK(std::count(b.chi.nuovi.begin(), b.chi.nuovi.end(), k) == 1);
            CHECK(b.vita.raggiunti() == static_cast<int>(b.chi.nuovi.size()));
        }
    }
    TEST_CASE("la tavola è in ordine: otto per capitolo, sigle, nomi e testi tutti diversi, metalli ben distribuiti") {
        std::set<std::string> sigle, nomi, testi, capitoli;
        std::array<int, static_cast<std::size_t>(Metallo::QUANTI)> metalli{};
        int nascosti = 0;
        for (int k = 0; k < OBIETTIVI; ++k) {
            const Obiettivo& o = obiettivo(k);
            sigle.insert(o.sigla), nomi.insert(o.nome), testi.insert(o.testo), capitoli.insert(nome(capitolo(k)));
            ++metalli[static_cast<std::size_t>(o.metallo)], nascosti += o.nascosto;
            CHECK(obiettivo_di(o.sigla) == k);
            CHECK(o.quanto >= 1);
            const Carriera vuota;
            CHECK_MESSAGE(avanzamento(k, Fatti{vuota}) < o.quanto, o.sigla);       // chi comincia non ne ha nessuno
        }
        CHECK(sigle.size() == 168);
        CHECK(nomi.size() == 168);
        CHECK(testi.size() == 168);
        CHECK(capitoli.size() == 21);
        CHECK(obiettivo_di("inventato") == -1);
        for (const int n : metalli) CHECK(n >= 8);
        CHECK(nascosti >= 10);
        CHECK(nascosti <= 24);
    }
    TEST_CASE("il profilo ricorda gli obiettivi; quelli scritti prima si leggono, e ciò che era già fatto vale") {
        Carriera c;
        c.esperienza = Carriera::serve(12) + 5;
        for (std::size_t k = 0; k < c.conti.size(); ++k) c.conti[k] = static_cast<std::int64_t>(60 + k), c.fuori[k] = static_cast<std::int64_t>(k % 7);
        for (std::size_t k = 0; k < c.obiettivi.size(); k += 3) c.obiettivi[k] = OGGI + static_cast<int>(k % 7);
        const std::string t = c.scrivi();
        const auto r = Carriera::leggi(t);
        REQUIRE(r.has_value());
        CHECK(*r == c);
        CHECK(r->raggiunti() == (OBIETTIVI + 2) / 3);

        const std::string vecchio = senza(t, {"obiettivo ", "fuori "});             // com'era il file della tappa 6
        CHECK(vecchio.size() < t.size());
        auto v = Carriera::leggi(vecchio);
        REQUIRE(v.has_value());
        CHECK(v->raggiunti() == 0);
        CHECK(v->conti == c.conti);
        CHECK(v->esperienza == c.esperienza);
        Cronista chi(*v);
        chi.data(OGGI);
        CHECK(chi.carriera());
        CHECK(v->obiettivi[indice("ascensorista")] == OGGI);
        CHECK(v->obiettivi[indice("spiffero")] == OGGI);
        CHECK(v->obiettivi[indice("registro")] == 0);
        CHECK_FALSE(chi.carriera());                        // la seconda volta non c'è più niente di nuovo
        CHECK(*Carriera::leggi(v->scrivi()) == *v);

        // una sigla che questa versione non conosce si salta; una data impossibile non rovina il profilo
        std::string strano = vecchio;
        strano.insert(strano.find('\n') + 1, "obiettivo venuto_dal_futuro 20300101\nobiettivo si_sale -5\nobiettivo aria 20261225\n");
        const auto q = Carriera::leggi(strano);
        REQUIRE(q.has_value());
        CHECK(q->obiettivi[indice("aria")] == 20261225);
        CHECK(q->obiettivi[indice("si_sale")] >= 0);
        CHECK(q->conti == c.conti);
    }
    TEST_CASE("provare una mappa dall'editor non conta mai; giocarla dal menu vale solo per il capitolo dell'editor") {
        auto ricco = [](Banco& b) {                         // un piano che ne darebbe molti
            b.nemici(16), b.nemici(1, Tipo::castellano);
            for (std::size_t k = 0; k < b.m.guardie.size(); ++k) b.caduto(k);
            b.m.pianta_trovata = true, b.m.buie.assign(9, 0), b.m.g.silenziose = 9, b.m.tesori = b.m.g.tesori = 3, b.m.casse = b.m.casse_aperte = b.m.segreti = b.m.segreti_trovati = 1;
            b.m.meriti.assign(3, {Merito::scoppio, 10}), b.m.g.sparati = b.m.g.a_segno = 40, b.m.esito = Esito::vinta;
        };
        auto gioca = [&](Origine o, bool disegnata, bool invulnerabile = false) {
            Banco b;
            ricco(b), b.m.invulnerabile = invulnerabile, b.chi.comincia(o), b.chi.tic(b.m, nullptr);
            b.p = b.vita.chiudi(b.m, 60 * TIC, 1, 0, 0, disegnata), b.chi.chiude(b.m, b.p, nullptr);
            return b.vita;
        };
        CHECK(gioca(Origine::livello, false).raggiunti() >= 8);
        CHECK(gioca(Origine::prova, true).raggiunti() == 0);
        CHECK(gioca(Origine::ritoccata, true).raggiunti() == 0);
        CHECK(gioca(Origine::livello, false, true).raggiunti() == 0);
        Carriera propria = gioca(Origine::propria, true);
        CHECK(propria.raggiunti() == 1);
        CHECK(propria.obiettivi[indice("padrone")] == OGGI);
        // le statistiche di una mappa propria restano nel registro, ma non aprono niente nemmeno dopo
        CHECK(propria.conto(Conto::tesori) == 3);
        Cronista dopo(propria);
        CHECK_FALSE(dopo.carriera());
        CHECK(dopo.fatti(nullptr, nullptr).di(Conto::tesori) == 0);
        const auto riletta = Carriera::leggi(propria.scrivi());
        REQUIRE(riletta.has_value());
        CHECK(*riletta == propria);
    }
    TEST_CASE("l'editor annuncia un salvataggio una volta sola, e una mappa generata arriva alle soglie del suo capitolo") {
        const std::string dir = (std::filesystem::temp_directory_path() / ("officina-obiettivi-" + std::to_string(std::random_device{}()))).string();
        Editor e(dir);
        e.comincia(Editor::prima());
        CHECK_FALSE(e.appena_salvata());
        REQUIRE(e.salva());
        CHECK(e.appena_salvata());
        CHECK_FALSE(e.appena_salvata());
        Carriera c;
        Cronista chi(c);
        CHECK(chi.disegna(esamina(e.bozza().mappa()), static_cast<int>(disegnate(dir).size())));
        CHECK(c.obiettivi[indice("geometra")] > 0);
        CHECK(c.raggiunti() == 1);
        std::filesystem::remove_all(dir);
        // «Genera» e «Riempi» stanno nell'editor: ciò che chiede il capitolo sta dentro una mappa vera
        std::set<std::string> presi;
        for (std::uint32_t s = 1; s <= 12 && presi.size() < 4; ++s) {
            Richiesta q;
            q.seme = s, q.grandezza = 3, q.grado = 3, q.dosi.nemici = 200, q.dosi.serrature = 4;
            const Rapporto r = esamina(genera(q));
            if (!r.buona()) continue;
            if (r.serrature >= 3) presi.insert("fabbro");
            if (r.segreti >= 3) presi.insert("doppi_fondi");
            if (r.nemici >= 30) presi.insert("affollata");
            if (r.tipi >= 25) presi.insert("arredatore");
        }
        CHECK(presi.size() == 4);
    }
    TEST_CASE("un colpo vero buca un tubo e una botte, e lo si riconosce") {
        auto spara = [](const char* lato, const char* oggetto, Punto meta) {
            Mappa q = sala_obiettivi(lato);
            if (oggetto) q.oggetti.push_back({oggetto, {6.5f, 3.5f, 0}, 0});
            Mondo m(q, 2, 0);
            Carriera c;
            Cronista chi(c);
            chi.comincia(Origine::livello);
            Comandi fuoco;
            fuoco.spara = true;
            for (int i = 0; i < 120; ++i) {
                m.g.p = {3.5f, 3.5f, 0};
                const Punto o = m.g.occhio();
                m.g.ang = std::atan2(meta.y - o.y, meta.x - o.x), m.g.alzo = (meta.z - o.z) / std::hypot(meta.x - o.x, meta.y - o.y), m.g.arma().colpi = 20;
                m.tic(i % 2 ? fuoco : Comandi{}), chi.tic(m, nullptr);
            }
            return c;
        };
        CHECK(spara("tubi", nullptr, {3.5f, 6.0f, 0.6f}).obiettivi[indice("pressione")] > 0);
        CHECK(spara("pietra", nullptr, {3.5f, 6.0f, 0.6f}).raggiunti() == 0);
        CHECK(spara("pietra", "botte", {6.5f, 3.5f, 0.4f}).obiettivi[indice("vino")] > 0);
    }
    TEST_CASE("ogni obiettivo ha la sua icona in due misure, diversa da tutte le altre, e i testi stanno nella scheda") {
        for (const char* luogo : {"fonderia", "castello", "bunker"}) {
            Risorse r;
            r.leggi(std::string(DATI) + "/serie/obiettivi.pak");
            r.colora(Palette::carica(std::string(DATI) + "/palette/" + luogo + ".pal"));
            std::set<std::string> viste;
            for (int k = 0; k <= OBIETTIVI; ++k) {
                const std::string sigla = k < OBIETTIVI ? obiettivo(k).sigla : "nascosto";
                CAPTURE(sigla);
                const Immagine *piccola = r.trova("ob." + sigla), *grande = r.trova("og." + sigla);
                REQUIRE(piccola);
                REQUIRE(grande);
                CHECK((piccola->w == 48 && piccola->h == 48));
                CHECK((grande->w == 96 && grande->h == 96));
                CHECK(viste.insert(std::string(piccola->pix.begin(), piccola->pix.end())).second);
                CHECK(viste.insert(std::string(grande->pix.begin(), grande->pix.end())).second);
                CHECK(std::set<std::uint8_t>(grande->pix.begin(), grande->pix.end()).size() >= 16);        // dettaglio vero, non una sagoma
            }
        }
        const Scena s(DATI, sala_obiettivi(), 2);
        for (int k = 0; k < OBIETTIVI; ++k) {
            const Obiettivo& o = obiettivo(k);
            CHECK_MESSAGE(s.medio.misura(o.nome) <= 230, o.nome);
            Tela t;
            CHECK_MESSAGE(s.a_capo(t, o.testo, 0, 0, 230, 1) <= 4 * 12, o.testo);
        }
        for (int q = 0; q < static_cast<int>(Capitolo::QUANTI); ++q) CHECK_MESSAGE(s.medio.misura(nome(static_cast<Capitolo>(q))) <= 170, nome(static_cast<Capitolo>(q)));
    }
    TEST_CASE("l'avviso resta nel suo riquadro mentre entra, sta ed esce; non tocca il mirino, e ne passa uno alla volta") {
        Scena s(DATI, sala_obiettivi(), 2);
        s.aspetto(0);
        Annunci a;
        std::vector<int> nuovi{3, 40};
        a.aggiungi(nuovi);
        CHECK(nuovi.empty());
        CHECK(a.giro(0.016));                               // compare: è il momento del suono, e uno solo
        for (const auto& [x, y] : {std::pair{16, 148}, std::pair{LARGHEZZA_TELA - 32 - Annunci::LARGO, ALTEZZA_TELA - 66}, std::pair{16, 4}})
            for (const double da : {0.01, 0.05, 0.12, 0.6, 2.0, 4.85, 4.97}) {
                a.da = da;
                Tela t;
                t.riempi(255);
                s.traguardo(t, a, x, y);
                int dentro = 0, fuori = 0;
                for (int j = 0; j < ALTEZZA_TELA; ++j)
                    for (int i = 0; i < LARGHEZZA_TELA; ++i)
                        if (t.riga(j)[i] != 255) ++((j >= y && j < y + Annunci::ALTO && (x < LARGHEZZA_TELA / 2 ? i < x + Annunci::LARGO : i >= x)) ? dentro : fuori);
                CHECK(fuori == 0);
                CHECK((da < 0.1 || da > 4.9 || dentro > 10000));
            }
        CHECK(16 + Annunci::LARGO < LARGHEZZA_TELA / 2 - 128);       // il cerchio dei danni attorno al mirino
        a.da = a.dura();
        CHECK_FALSE(a.giro(0.1));
        CHECK(a.fila == std::vector<int>{40});
        CHECK(a.giro(0.1));
        a.da = a.dura();
        a.giro(0.1);
        CHECK(a.fila.empty());
        CHECK_FALSE(a.giro(0.1));
        for (const char* n : {"obiettivo", "obiettivo_oro"}) CHECK(std::filesystem::exists(std::string(DATI) + "/suoni/" + n + ".wav"));
        // e il foglio si disegna per ogni capitolo, con un profilo vuoto e con uno pieno
        for (const int data : {0, OGGI}) {
            Carriera c;
            c.obiettivi.fill(data);
            for (int q = 0; q < static_cast<int>(Capitolo::QUANTI); ++q) { Tela t; s.fascicolo(t, c, Scena::fg_obiettivi, q, false); }
        }
    }
    TEST_CASE("una notte giocata da cima a fondo sblocca obiettivi, ognuno una volta sola, e il profilo li conserva") {
        Carriera vita;
        Cronista chi(vita);
        chi.data(OGGI);
        Spedizione s(12);
        int tentativi = 0;
        while (s.stato != Spedizione::Stato::finita && tentativi < 20) {
            if (s.stato == Spedizione::Stato::mappa) {
                auto banco = s.banco();
                for (std::size_t k = 0; k < banco.size(); ++k) if (banco[k].tipo == Offerta::arma || banco[k].tipo == Offerta::medico || banco[k].tipo == Offerta::cura) if (s.acquista(banco, k)) chi.notte(s, true);
                int colonna = 0;
                while (!s.aperto(colonna)) ++colonna;
                s.entra(colonna);
            }
            const Piano p = s.attuale();
            const Richiesta q = s.richiesta(p);
            Mondo m(genera(q), q.seme + static_cast<std::uint32_t>(tentativi) * 7919u, 7, s.corredo);
            s.prepara(m), chi.comincia(Origine::notte);
            Pilota pilota(q.seme + static_cast<std::uint32_t>(tentativi), 0.045f, 20, Stile::assalto);
            while (m.tempo < 15 * 60 * TIC && m.esito == Esito::in_corso) m.tic(pilota.decidi(m)), chi.tic(m, &s);
            REQUIRE(m.esito != Esito::in_corso);
            chi.chiude(m, vita.chiudi(m, m.tempo, p.grandezza, q.grado, s.rigore, false), &s);
            if (m.esito == Esito::vinta) s.superato(m, m.tempo); else s.caduto(m), ++tentativi;
        }
        REQUIRE(s.stato == Spedizione::Stato::finita);
        vita.registra(s), chi.notte(s);
        MESSAGE(vita.raggiunti() << " obiettivi in una notte, " << s.cadute << " cadute");
        CHECK(vita.raggiunti() >= 6);
        CHECK(vita.raggiunti() < 45);                       // e non li regala
        CHECK(static_cast<int>(chi.nuovi.size()) == vita.raggiunti());
        CHECK(std::set<int>(chi.nuovi.begin(), chi.nuovi.end()).size() == chi.nuovi.size());
        for (const char* n : {"si_sale", "aria"}) CHECK_MESSAGE(vita.obiettivi[indice(n)] == OGGI, n);
        for (int d = 0; d < 3; ++d) { constexpr const char* CHI[] = {"castellano", "primario", "fonditore", "palombaro", "capolinea"}; CHECK(vita.obiettivi[indice(CHI[static_cast<std::size_t>(s.distretto(3 * d))])] == OGGI); }
        const auto riletta = Carriera::leggi(vita.scrivi());
        REQUIRE(riletta.has_value());
        CHECK(*riletta == vita);
        const std::size_t prima = chi.nuovi.size();
        chi.notte(s), chi.carriera();
        CHECK(chi.nuovi.size() == prima);
    }
}
