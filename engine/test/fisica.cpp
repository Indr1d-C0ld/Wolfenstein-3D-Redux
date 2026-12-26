// I corpi rigidi: cadono, rotolano, si impilano, si ribaltano, galleggiano, dondolano; e due volte lo stesso conto dà lo stesso risultato.
#include <algorithm>
#include <chrono>
#include <cmath>

#include "doctest/doctest.h"
#include "nucleo/caso.hpp"
#include "nucleo/fisica.hpp"

using namespace officina;

namespace {
constexpr float DT = 1.0f / 70;
Mappa sala() {
    return Mappa::leggi(R"(
cella # muro lato=mattone alto=mattone
cella . f=0 c=3.0 lato=mattone pav=pavimento
cella r f=0.5 c=3.0 lato=mattone pav=pavimento
cella T f=0 c=3.0 lato=cemento pav=pavimento tondo
luce 2.5 2.5 1.2 1.0 0.8 0.5 14 elettrica
partenza 2.5 4.5 0
pianta
############
#..........#
#..........#
#......T...#
#..........#
#rrr.......#
#rrr.......#
############
fine
)");
}
Corpo cassa(Punto p, float lato, float chili, float ang = 0) { Corpo c; c.s = {Sagoma::scatola, {lato, lato, lato}, 0}, c.p = p, c.q = Verso::piano(ang), c.pesa(chili); return c; }
Corpo fusto(Punto p, float r, float h, float chili, Verso q = {}) { Corpo c; c.s = {Sagoma::cilindro, {r, r, h}, 0}, c.p = p, c.q = q, c.pesa(chili), c.volve = 0.4f; return c; }
void gira(Fisica& f, const Mappa& m, int tic) { for (int k = 0; k < tic; ++k) f.passo(m, DT); }
}  // namespace

TEST_SUITE("fisica") {
    TEST_CASE("il verso di un corpo: gli assi restano perpendicolari e il giro è quello chiesto") {
        for (const float ang : {0.0f, 0.4f, 1.5707963f, 3.0f, -2.2f, 6.0f}) {
            const Assi a = assi(Verso::piano(ang));
            CHECK(a.x.x == doctest::Approx(std::cos(ang)).epsilon(1e-4));
            CHECK(a.x.y == doctest::Approx(std::sin(ang)).epsilon(1e-4));
            CHECK(a.z.z == doctest::Approx(1));
        }
    }
    TEST_CASE("una cassa cade, si posa sul pavimento e si addormenta") {
        const Mappa m = sala();
        Fisica f;
        const int k = f.aggiungi(cassa({3.5f, 2.5f, 1.4f}, 0.2f, 20));
        bool urto = false;
        for (int t = 0; t < 280; ++t) { f.passo(m, DT); for (const Botta& b : f.botte) urto = urto || (b.a == k && b.b == Corpo::MONDO && b.forte > 3.5f && b.faccia == 4); }
        const Corpo& c = f.corpi[0];
        CHECK(urto);
        CHECK(c.dorme);
        CHECK(c.p.z == doctest::Approx(0.2f).epsilon(0.03));
        CHECK(std::abs(c.p.x - 3.5f) < 0.03f);
    }
    TEST_CASE("ruotata a caso finisce comunque su una faccia, senza entrare nel pavimento") {
        const Mappa m = sala();
        for (int s = 0; s < 12; ++s) {
            Fisica f;
            Corpo c = cassa({4.5f, 2.5f, 1.2f}, 0.18f, 15);
            const float u = static_cast<float>(s);
            c.q = Verso::attorno({1, 0, 0}, u * 0.7f) * Verso::attorno({0, 1, 0}, u * 1.3f), c.w = {u - 5, 3 - u, 2}, c.v = {0.6f, 0.05f * u, 0}, c.pesa(15);
            f.aggiungi(c);
            gira(f, m, 700);
            const Assi& a = f.corpi[0].a;
            const float dritto = std::max({std::abs(a.x.z), std::abs(a.y.z), std::abs(a.z.z)});
            CAPTURE(s);
            CAPTURE(f.corpi[0].p.z);
            CHECK(dritto > 0.995f);
            CHECK(f.corpi[0].sotto() > -0.02f);
            CHECK(f.corpi[0].dorme);
        }
    }
    TEST_CASE("cinque casse in pila stanno in piedi, e dormono") {
        const Mappa m = sala();
        Fisica f;
        for (int k = 0; k < 5; ++k) f.aggiungi(cassa({4.5f, 2.5f, 0.15f + 0.302f * static_cast<float>(k)}, 0.15f, 12));
        gira(f, m, 420);
        for (int k = 0; k < 5; ++k) {
            const Corpo& c = f.corpi[static_cast<std::size_t>(k)];
            CAPTURE(k);
            CAPTURE(c.p.x);
            CAPTURE(c.p.z);
            CHECK(c.dorme);
            CHECK(std::hypot(c.p.x - 4.5f, c.p.y - 2.5f) < 0.04f);
            CHECK(std::abs(c.p.z - 0.15f - 0.30f * static_cast<float>(k)) < 0.03f);
        }
        SUBCASE("tolta quella sotto, le altre scendono") {
            f.togli(0);
            gira(f, m, 300);
            CHECK(f.corpi[4].p.z < 1.10f);
            CHECK(f.corpi[1].p.z < 0.20f);
        }
        SUBCASE("un colpo forte in mezzo la butta giù") {
            f.sveglia(2), f.corpi[2].spinta(f.corpi[2].p, {12 * 6.0f, 0, 0});
            gira(f, m, 500);
            CHECK(f.corpi[4].p.z < 1.10f);
        }
    }
    TEST_CASE("un fusto coricato rotola, uno in piedi scivola poco") {
        const Mappa m = sala();
        const Verso coricato = Verso::attorno({1, 0, 0}, 1.5707963f);      // l'asse lungo y: rotola lungo x
        Fisica f;
        f.aggiungi(fusto({2.5f, 1.8f, 0.2f}, 0.2f, 0.3f, 60, coricato));
        f.aggiungi(fusto({2.5f, 3.2f, 0.3f}, 0.2f, 0.3f, 60));
        gira(f, m, 40);
        for (int k = 0; k < 2; ++k) f.sveglia(k), f.corpi[static_cast<std::size_t>(k)].v.x += 1.6f;
        gira(f, m, 70);
        CHECK(f.corpi[0].w.y > 3.0f);                       // gira davvero
        gira(f, m, 250);
        CHECK(f.corpi[0].p.x - 2.5f > 1.5f);
        CHECK(f.corpi[1].p.x - 2.5f < 0.6f);
        CHECK(f.corpi[0].p.z == doctest::Approx(0.2f).epsilon(0.05));
    }
    TEST_CASE("oltre l'orlo di un gradino si ribalta e cade giù") {
        const Mappa m = sala();
        Fisica f;
        f.aggiungi(cassa({4.08f, 6.0f, 0.71f}, 0.2f, 20));         // il baricentro è appena fuori dal ripiano, che finisce a quattro
        f.aggiungi(cassa({3.90f, 5.2f, 0.71f}, 0.2f, 20));         // questo invece è dentro
        gira(f, m, 400);
        CHECK(f.corpi[0].p.z < 0.45f);
        CHECK(f.corpi[1].p.z == doctest::Approx(0.7f).epsilon(0.05));
    }
    TEST_CASE("i muri e le colonne fermano, anche ciò che va forte") {
        const Mappa m = sala();
        for (int s = 0; s < 16; ++s) {
            Fisica f;
            const float u = static_cast<float>(s) * 0.3927f;
            Corpo c = cassa({5.5f, 3.4f, 0.8f}, 0.05f, 1.5f);
            c.v = {14 * std::cos(u), 14 * std::sin(u), 2}, c.w = {5, u, -3};
            f.aggiungi(c);
            for (int t = 0; t < 350; ++t) {
                f.passo(m, DT);
                const Punto p = f.corpi[0].p;
                CAPTURE(s);
                CAPTURE(t);
                CAPTURE(p.x);
                CAPTURE(p.y);
                CAPTURE(p.z);
                REQUIRE(m.dentro(static_cast<int>(p.x), static_cast<int>(p.y)));
                REQUIRE(!m.at(static_cast<int>(p.x), static_cast<int>(p.y)).muro);
                REQUIRE(p.z > -0.02f);
                REQUIRE(std::hypot(p.x - 7.5f, p.y - 3.5f) > COLONNA - 0.06f);
            }
        }
    }
    TEST_CASE("il leggero galleggia, il pesante va a fondo") {
        const Mappa m = sala();
        Fisica f;
        f.pelo = 0.8f;
        Corpo botte = fusto({3.5f, 2.5f, 0.3f}, 0.15f, 0.2f, 30), incudine = cassa({5.5f, 2.5f, 1.0f}, 0.1f, 60);
        botte.densita = 0.5f, incudine.densita = 5;
        f.aggiungi(botte), f.aggiungi(incudine);
        gira(f, m, 900);
        CHECK(f.corpi[0].sopra() > 0.82f);
        CHECK(f.corpi[0].sotto() < 0.75f);
        CHECK(f.corpi[1].p.z < 0.15f);
    }
    TEST_CASE("appeso a una catena dondola e non si stacca") {
        const Mappa m = sala();
        Fisica f;
        Corpo c = fusto({4.5f, 2.5f, 1.8f}, 0.25f, 0.12f, 30);
        c.appeso = true, c.gancio = {4.5f, 2.5f, 3.0f}, c.anello = {0, 0, 0.12f}, c.catena = 1.08f;
        f.aggiungi(c), f.corpi[0].v = {1.6f, 0, 0};
        float lontano = 0, indietro = 0;
        for (int t = 0; t < 400; ++t) {
            f.passo(m, DT);
            lontano = std::max(lontano, f.corpi[0].p.x - 4.5f), indietro = std::min(indietro, f.corpi[0].p.x - 4.5f);
            REQUIRE(lunghezza(f.corpi[0].p + f.corpi[0].a.fuori(c.anello) - c.gancio) < 1.13f);
        }
        CHECK(lontano > 0.25f);
        CHECK(indietro < -0.12f);
    }
    TEST_CASE("un raggio trova la superficie, comunque sia girato il corpo") {
        Corpo c = fusto({4, 2, 0.5f}, 0.2f, 0.3f, 40, Verso::attorno({1, 0, 0}, 1.5707963f));
        c.pesa(40);
        float t = 0;
        REQUIRE(c.raggio({2, 2, 0.5f}, {1, 0, 0}, 9, t));
        CHECK(t == doctest::Approx(1.8f).epsilon(0.01));
        CHECK(!c.raggio({2, 2, 0.75f}, {1, 0, 0}, 9, t));
        CHECK(c.distanza({4, 2.5f, 0.5f}) == doctest::Approx(0.2f).epsilon(0.01));
    }
    TEST_CASE("due volte lo stesso crollo, bit per bit") {
        const Mappa m = sala();
        auto crollo = [&] {
            Fisica f;
            for (int k = 0; k < 40; ++k) {
                Corpo c = k % 3 ? cassa({3.0f + 0.31f * static_cast<float>(k % 7), 1.7f + 0.33f * static_cast<float>(k % 5), 0.4f + 0.25f * static_cast<float>(k / 5)}, 0.05f + 0.02f * static_cast<float>(k % 4), 2.0f + static_cast<float>(k), 0.3f * static_cast<float>(k))
                                : fusto({3.0f + 0.31f * static_cast<float>(k % 7), 1.7f + 0.33f * static_cast<float>(k % 5), 0.4f + 0.25f * static_cast<float>(k / 5)}, 0.12f, 0.16f, 25);
                f.aggiungi(c);
            }
            gira(f, m, 500);
            return f;
        };
        const Fisica a = crollo(), b = crollo();
        CHECK(a.firma(7) == b.firma(7));
        int sveglie = 0;
        for (const Corpo& c : a.corpi) {
            sveglie += !c.dorme;
            CHECK(c.sotto() > -0.03f);
        }
        CHECK(sveglie <= 3);
    }
    TEST_CASE("cento corpi svegli stanno nel tempo di un tic") {
        const Mappa m = sala();
        Fisica f;
        for (int k = 0; k < 100; ++k) f.aggiungi(cassa({1.6f + 0.8f * static_cast<float>(k % 10), 1.6f + 0.6f * static_cast<float>(k / 10 % 5), 0.6f + 0.8f * static_cast<float>(k / 50)}, 0.07f, 4, 0.2f * static_cast<float>(k)));
        const auto da = std::chrono::steady_clock::now();
        gira(f, m, 100);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - da).count() / 100;
        MESSAGE("100 corpi: ", ms, " ms a tic, contatti ", f.contatti);
        CHECK(ms < 8.0);                                    // un tic ne dura quattordici; di norma ne basta uno
    }
    TEST_CASE("assi e schegge nate dentro un'armatura: si separano senza esplodere") {
        const Mappa m = sala();
        for (int seme = 0; seme < 24; ++seme) {
            Caso c(static_cast<std::uint32_t>(400 + seme));
            Fisica f;
            Corpo a;
            a.s = {Sagoma::scatola, {0.16f, 0.22f, 0.60f}, -0.12f}, a.pesa(45), a.p = {4.5f, 4.5f, 0.6f}, a.v = {c.fra(-3, 3), c.fra(-3, 3), 0};
            f.aggiungi(a);
            for (int k = 0; k < 7; ++k) {
                Corpo b;
                b.s = {Sagoma::scatola, k % 2 ? Punto{0.029f, 0.143f, 0.015f} : Punto{0.014f, 0.083f, 0.012f}, 0}, b.pesa(k % 2 ? 2.0f : 0.5f);
                b.p = {4.5f + c.fra(-0.15f, 0.15f), 4.5f + c.fra(-0.2f, 0.2f), 0.6f + c.fra(-0.3f, 0.3f)}, b.w = {c.fra(-9, 9), c.fra(-9, 9), c.fra(-9, 9)};
                f.aggiungi(b);
            }
            for (int t = 0; t < 280; ++t) {
                f.passo(m, 1.0f / 70);
                for (const Corpo& b : f.corpi) {
                    REQUIRE(std::isfinite(b.p.x + b.p.y + b.p.z));
                    REQUIRE(lunghezza(b.v) < 17.0f);
                    REQUIRE(b.p.z > -0.1f);
                }
            }
        }
    }
}
