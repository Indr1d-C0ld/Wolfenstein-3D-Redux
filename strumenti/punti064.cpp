// I modelli degli arredi come nuvole di punti: da qui il gioco ne disegna il profilo comunque siano girati (engine/grafica/src/solidi.cpp).
// Un punto ogni PASSO unità sulla superficie, con la sua normale, il materiale, il tono proprio (vene, macchie, spigoli) e quanto è riparato dalla luce.
// Uso: punti064 uscita.raw fili numero ...        si compila due volte: con -DROVINE e con -DCISTERNE, come i banchi da cui prende i modelli
#define main banco_dei_quadri
#include "oggetti044.cpp"
#undef main
#include "fisica064.hpp"
#include <cstring>
constexpr float PASSO = 0.30f;
static S campo(int k, V p) { S s; s.p = p; if (k >= 600) pezzi_fisica(k, s); else modello(k, s); return s; }
struct Grano { std::int16_t x, y, z; std::int8_t nx, ny, nz; std::uint8_t m, tono, riparo; };
static_assert(sizeof(Grano) == 12);
static void fetta(int k, int z0, int z1, std::vector<Grano>& out) {                  // blocchi di otto passi: quelli lontani dalla superficie si saltano
    constexpr int B = 8, N = 36;                                                     // da -N a N blocchi: più di ottanta unità
    const float lato = PASSO * B;
    for (int bz = z0; bz < z1; ++bz) for (int by = -2; by < N * 2; ++by) for (int bx = -N; bx < N; ++bx) {
        const V c{(static_cast<float>(bx) + 0.5f) * lato, (static_cast<float>(by) + 0.5f) * lato, (static_cast<float>(bz) + 0.5f) * lato};
        if (std::abs(campo(k, c).d) > lato * 1.35f) continue;
        for (int i = 0; i < B * B * B; ++i) {
            V p{c.x + (static_cast<float>(i % B) - 3.5f) * PASSO, c.y + (static_cast<float>(i / B % B) - 3.5f) * PASSO, c.z + (static_cast<float>(i / B / B) - 3.5f) * PASSO};
            S s = campo(k, p);
            if (std::abs(s.d) > PASSO * 0.62f) continue;
            const float h = 0.05f;
            auto pende = [&](V q) { return V{campo(k, q + V{h, 0, 0}).d - campo(k, q - V{h, 0, 0}).d, campo(k, q + V{0, h, 0}).d - campo(k, q - V{0, h, 0}).d, campo(k, q + V{0, 0, h}).d - campo(k, q - V{0, 0, h}).d}; };
            const V g = pende(p); const float l = len(g) / (2 * h);
            if (l < 0.05f) continue;
            p = p - norm(g) * (s.d / std::max(0.5f, l));
            s = campo(k, p);
            if (std::abs(s.d) > PASSO * 0.4f || s.m == NIENTE) continue;
            const V n = norm(pende(p));
            float buio = 0; for (int j = 1; j <= 4; ++j) { const float q = 0.55f * static_cast<float>(j * j) * 0.6f; buio += std::max(0.0f, q - campo(k, p + n * q).d) / q * (0.40f / static_cast<float>(j)); }
            if (buio > 0.80f) continue;                                             // in fondo a una fessura non si vede
            const float spigolo = cl((campo(k, p - n * 0.55f).d + 0.55f) / 0.55f, 0, 1);
            float t = 0; Mat m = s.m;
            switch (m) {                                                            // le stesse grane di oggetti044.cpp, senza la luce
                case FERRO: t = 0.24f * spigolo + 0.10f * (rumore(p * 1.1f) - 0.5f); if (k != 47 && rumore(p * 0.45f + V{9, 2, 4}) > 0.80f) m = RUGGINE, t = 0.05f; break;
                case ACCIAIO: case TURCHESE: t = 0.22f * spigolo; break;
                case ORO: case RAME: case OTTONE: t = 0.18f * spigolo; break;
                case VERDE: case ROSSO: {
                    t = 0.10f * spigolo;
                    if (k != 3 && k != 600) break;
                    const float r1 = rumore(p * 0.22f) + 0.35f * rumore({p.x * 1.3f, p.y * 0.25f, p.z * 1.3f}), sc = rumore(p * 1.6f);
                    if (r1 > 1.02f || (spigolo > 0.55f && sc > 0.66f)) m = RUGGINE, t = 0.25f * (sc - 0.5f); else t -= 0.30f * cl(r1 - 0.8f, 0, 1);
                    break;
                }
                case MARMO: case PIETRA: { const float ve = std::abs(rumore(p * 0.17f) + 0.4f * rumore(p * 0.5f) - 0.7f); t = 0.07f * spigolo + 0.16f * (rumore(p * 0.45f) - 0.5f) + 0.09f * (rumore(p * 1.7f) - 0.5f) - (ve < 0.012f ? 0.16f : 0.0f); break; }
                case LEGNOX: case LEGNOY: case LEGNOZ: case SCUROX: case SCUROY: {
                    const V q = m == LEGNOX || m == SCUROX ? V{p.x * 0.09f, p.y * 1.1f, p.z * 1.1f} : m == LEGNOZ ? V{p.x * 1.1f, p.y * 1.1f, p.z * 0.09f} : V{p.x * 1.1f, p.y * 0.09f, p.z * 1.1f};
                    const float f = rumore(q) + 0.5f * rumore(q * 2.3f), vena = std::abs(std::sin(f * 9.0f)); t = 0.10f * spigolo + 0.10f * (vena - 0.6f) - (vena < 0.10f ? 0.09f : 0.0f); break;
                }
                case FOGLIA: t = 0.30f * (rumore(p * 1.3f) - 0.5f) + 0.06f * spigolo; break;
                case PAGLIA: t = 0.34f * (rumore({p.x * 1.6f, p.y * 0.8f, p.z * 1.6f}) - 0.45f); break;
                case OSSO: t = 0.08f * (rumore(p * 0.8f) - 0.5f); break;
                case COTTO: t = 0.16f * (rumore(p * 0.8f) - 0.5f) + 0.10f * (rumore(p * 2.1f) - 0.5f) + 0.08f * spigolo; break;
                case RUGGINE: t = 0.22f * (rumore(p * 0.9f) - 0.5f) + 0.12f * (rumore(p * 2.3f) - 0.5f) + 0.08f * spigolo; break;
                case STOFFA: case CUOIO: case PANNO: case CALZONI: case TELA: t = 0.08f * (rumore(p * 0.7f) - 0.5f); break;
                case FELDGRAU: case ELMO: case STIVALE: t = 0.15f * spigolo + 0.05f * (rumore(p * 0.8f) - 0.5f); break;
                default: break;
            }
            auto corto = [](float v) { return static_cast<std::int16_t>(std::lround(cl(v * 256.0f, -32767, 32767))); };
            auto punta = [](float v) { return static_cast<std::int8_t>(std::lround(cl(v * 127.0f, -127, 127))); };
            out.push_back({corto(p.x), corto(p.y), corto(p.z), punta(n.x), punta(n.y), punta(n.z), static_cast<std::uint8_t>(m), static_cast<std::uint8_t>(cl(128 + t * 255, 0, 255)), static_cast<std::uint8_t>(cl(buio, 0, 1) * 255)});
        }
    }
}
int main(int n, char** v) {
    if (n < 4) return 2;
    FILE* f = std::fopen(v[1], "wb"); if (!f) return 1;
    for (int i = 3; i < n; ++i) {
        const int k = std::atoi(v[i]); constexpr int N = 36;
        std::vector<std::vector<Grano>> parti(N * 2); std::atomic<int> z{0}; std::vector<std::thread> th;
        for (int t = 0; t < std::atoi(v[2]); ++t) th.emplace_back([&] { for (int q; (q = z++) < N * 2;) fetta(k, q - N, q - N + 1, parti[static_cast<std::size_t>(q)]); });
        for (auto& t : th) t.join();
        std::vector<Grano> tutti; for (const auto& q : parti) tutti.insert(tutti.end(), q.begin(), q.end());
        const std::int32_t t[2] = {k, static_cast<std::int32_t>(tutti.size())};
        std::fwrite(t, 4, 2, f), std::fwrite(tutti.data(), sizeof(Grano), tutti.size(), f);
        V a{1e6f, 1e6f, 1e6f}, b{-1e6f, -1e6f, -1e6f};
        for (const Grano& g : tutti) { const V p{static_cast<float>(g.x) / 256, static_cast<float>(g.y) / 256, static_cast<float>(g.z) / 256}; a = {std::min(a.x, p.x), std::min(a.y, p.y), std::min(a.z, p.z)}, b = {std::max(b.x, p.x), std::max(b.y, p.y), std::max(b.z, p.z)}; }
        std::printf("%d %zu punti  x %.1f %.1f  y %.1f %.1f  z %.1f %.1f\n", k, tutti.size(), static_cast<double>(a.x), static_cast<double>(b.x), static_cast<double>(a.y), static_cast<double>(b.y), static_cast<double>(a.z), static_cast<double>(b.z));
    }
    return std::fclose(f) ? 1 : 0;
}
