// Ciò che la fisica butta in giro e non aveva un modello: il barile, i pezzi di muro, le assi, il rocchio di una colonna, la cassetta.
// Le stesse misure di oggetti044.cpp: un'unità è un punto dei fotogrammi 64 x 64. Davanti è +z.
#pragma once
static float rotto(const S& s, V m, float seme, float quanto, float smusso = 0.5f) {       // una scatola spezzata: facce che non stanno in squadra e spigoli mangiati
    const V o{0, m.y, 0}, q = s.p - o;
    const float d = s.cassa(o, m, smusso), a = rumore(q * 0.55f + V{seme, 3, 7}), b = rumore(q * 1.5f + V{seme, 11, 2});
    const V n1 = norm({0.7f, 0.5f + 0.1f * seme, 0.4f}), n2 = norm({-0.5f, 0.6f, -0.7f}), n3 = norm({0.3f, -0.8f, 0.6f});
    const float k = m.x * 0.62f + m.y * 0.55f;
    return std::max(d, std::max(dot(q, n1) - k, std::max(dot(q, n2) - k * 1.04f, dot(q, n3) - k * 1.1f))) * 0.8f + quanto * (a * 0.7f + b * 0.3f - 0.5f);
}
static void pezzi_fisica(int k, S& s) {
    const V p = s.p;
    switch (k) {
    case 600: {                                                                     // barile rosso: cerchi, coperchio incassato, tappo, targhetta
        s.u(s.cily({0, 15, 0}, 14.7f, 11.6f, 0.5f), ROSSO);
        s.via(s.cily({0, 30.3f, 0}, 1.1f, 10.7f, 0.2f));
        for (float y : {0.9f, 10.2f, 19.8f, 29.6f}) s.u(s.anello({0, y, 0}, 11.7f, y > 29 || y < 1 ? 0.75f : 0.95f), ROSSO);
        s.u(s.cily({5.6f, 29.7f, 2.0f}, 0.6f, 1.7f, 0.2f), ACCIAIO), s.u(s.cily({-6.2f, 29.6f, -2.5f}, 0.4f, 0.9f, 0.1f), ACCIAIO);
        const float w = std::abs(std::atan2(p.x, p.z));
        if (w < 0.46f && std::abs(p.y - 15.0f) < 3.1f) s.u(s.cily({0, 15, 0}, 3.0f, 11.85f, 0.1f), w < 0.42f && std::abs(p.y - 15.0f) < 2.6f && std::abs(std::remainder(p.x * 0.8f + p.y, 3.4f)) < 0.85f ? NERO : OSSO);
        break;
    }
    case 601: {                                                                     // due mattoni ancora attaccati, con la malta
        const float giunto = std::abs(p.y - 2.5f);
        s.u(rotto(s, {4.6f, 2.5f, 2.6f}, 1, 0.55f), giunto < 0.38f || std::abs(p.x - (p.y > 2.5f ? 1.6f : -1.2f)) < 0.34f ? PIETRA : COTTO);
        break;
    }
    case 602: s.u(rotto(s, {2.6f, 1.3f, 1.7f}, 4, 0.40f, 0.3f), rumore(p * 0.9f) > 0.70f ? PIETRA : COTTO); break;      // mezzo mattone
    case 603: s.u(rotto(s, {3.9f, 2.9f, 3.3f}, 2, 1.0f, 0.9f), PIETRA); break;                                          // un sasso squadrato
    case 604: s.u(rotto(s, {2.1f, 1.4f, 1.8f}, 6, 0.7f, 0.6f), PIETRA); break;
    case 605: {                                                                     // un'asse spaccata: denti alle due punte, due chiodi
        const float dente = 2.2f * (caso(static_cast<int>(std::floor(p.z * 1.7f)), p.x > 0, 5) - 0.5f);
        s.u(std::max(s.cassa({0, 0.6f, 0}, {9.5f, 0.6f, 1.7f}, 0.12f), std::abs(p.x) - 7.8f - dente) * 0.8f, LEGNOX);
        for (float x : {-5.0f, 4.0f}) s.u(s.cily({x, 1.25f, 0.4f}, 0.16f, 0.34f, 0.05f), FERRO);
        break;
    }
    case 606: {                                                                     // una scheggia lunga
        s.u(std::max(s.cassa({0, 0.45f, 0}, {5.0f, 0.45f, 0.8f}, 0.1f), dot(p, norm({0.35f, 0, 1.0f})) - 0.7f) * 0.8f, LEGNOX);
        break;
    }
    case 607: {                                                                     // lamiera piegata, coi buchi dei bulloni
        S q; q.p = {p.x, p.y - 0.05f * p.x * p.x * 0.55f - 0.5f - 0.4f * std::sin(p.z * 0.5f), p.z};
        s.u(std::max(q.cassa({0, 0, 0}, {5.2f, 0.28f, 3.8f}, 0.1f), -std::min(q.cily({-3.6f, 0, 2.4f}, 2, 0.5f), q.cily({3.6f, 0, -2.4f}, 2, 0.5f))) * 0.7f, rumore(p * 0.7f) > 0.62f ? RUGGINE : ACCIAIO);
        break;
    }
    case 608: {                                                                     // un rocchio di colonna: fusto tondo, le due facce spezzate
        const float r = s.rho(), onda = 1.5f * (rumore({p.x * 0.28f, 4, p.z * 0.28f}) - 0.5f) + 0.6f * (rumore({p.x * 0.9f, 9, p.z * 0.9f}) - 0.5f);
        const float scanala = 0.45f * std::pow(std::abs(std::cos(s.ang() * 8)), 3.0f);
        s.u(std::max(r - 20.5f + scanala, std::max(p.y - 15.4f - onda, 0.7f - p.y - onda)) * 0.75f, PIETRA);
        break;
    }
    case 609: {                                                                     // cassetta di legno: assi, cantonali, una maniglia di corda per lato
        const V c{0, 9.6f, 0}, h{9.6f, 9.6f, 9.6f}, q = p - c;
        s.u(s.cassa(c, h - V{0.7f, 0.7f, 0.7f}, 0.1f), SCUROX);
        for (int i = -1; i <= 1; ++i) {
            const float y = c.y + 6.1f * static_cast<float>(i), z = 6.1f * static_cast<float>(i);
            for (float e : {-1.0f, 1.0f}) s.u(s.cassa({0, y, e * 8.9f}, {9.3f, 2.8f, 0.6f}, 0.2f), LEGNOX), s.u(s.cassa({e * 8.9f, y, 0}, {0.6f, 2.8f, 9.3f}, 0.2f), LEGNOZ), s.u(s.cassa({0, c.y + e * 8.9f, z}, {9.3f, 0.6f, 2.8f}, 0.2f), LEGNOX);
        }
        for (float x : {-8.5f, 8.5f}) for (float z : {-8.5f, 8.5f}) s.u(s.cassa({x, c.y, z}, {1.35f, 9.7f, 1.35f}, 0.25f), LEGNOY);
        for (float x : {-8.5f, 8.5f}) for (float y : {2.2f, 17.0f}) for (float e : {-1.0f, 1.0f}) s.u(s.cilz({x, y, e * 9.9f}, 0.15f, 0.42f, 0.05f), FERRO);
        if (std::abs(q.y) < 3 && std::abs(q.z) < 5) for (float e : {-1.0f, 1.0f}) s.u(s.asta({e * 9.9f, 11.2f, -3.2f}, {e * 10.0f, 9.4f, 0}, 0.45f), PAGLIA), s.u(s.asta({e * 10.0f, 9.4f, 0}, {e * 9.9f, 11.2f, 3.2f}, 0.45f), PAGLIA);
        break;
    }
    default: break;
    }
}
