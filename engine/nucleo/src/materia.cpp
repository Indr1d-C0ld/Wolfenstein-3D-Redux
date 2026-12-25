#include "nucleo/materia.hpp"

#include <algorithm>
#include <array>

namespace officina {

const char* nome(Materia m) {
    constexpr const char* n[] = {"pietra", "mattone", "intonaco", "legno", "ferro", "vetro", "stoffa", "coccio", "foglia", "terra", "osso", "acqua", "vino", "vapore", "fuso", "carne"};
    return n[static_cast<std::size_t>(m)];
}

Materia materia(Sup s) {
    switch (s) {
        case Sup::mattone: case Sup::mattone_scuro: case Sup::mattone_rosso: case Sup::mattone_misto: case Sup::forno: return Materia::mattone;
        case Sup::cemento: case Sup::striscia: case Sup::intonaco: case Sup::soffitto: case Sup::tessera: return Materia::intonaco;
        case Sup::piastrella: return Materia::coccio;
        case Sup::legno: case Sup::cassa: case Sup::cassa_bassa: return Materia::legno;
        case Sup::lamiera: case Sup::rivetti: case Sup::pav_lamiera: case Sup::grata: case Sup::trave: case Sup::tubi: case Sup::ventola: case Sup::leva: case Sup::saracinesca: case Sup::uscita: case Sup::quadro:
        case Sup::acciaio: case Sup::divieto: case Sup::porta_acciaio: case Sup::binario: case Sup::porta: case Sup::porta_oro: case Sup::porta_arg: case Sup::porta_mag: case Sup::stipite: return Materia::ferro;
        case Sup::maiolica: return Materia::coccio;
        case Sup::fuliggine: return Materia::mattone;
        case Sup::rotaie_x: case Sup::rotaie_y: return Materia::terra;
        case Sup::orologio: case Sup::tabellone: return Materia::vetro;
        case Sup::condotta: case Sup::pompa: case Sup::segnale: return Materia::ferro;
        case Sup::manometri: case Sup::oblo: case Sup::neon: return Materia::vetro;
        case Sup::carta: return Materia::stoffa;
        case Sup::roccia: case Sup::muschio: case Sup::selciato: return Materia::terra;
        case Sup::colata: return Materia::fuso;
        default: return Materia::pietra;
    }
}

const Fibra* fibra(const std::string& n) {
    using M = Materia;
    // ciò che pesa ferma metà del colpo, da una parte e dall'altra: dietro una colonna o una stufa si sta meglio
    static constexpr Fibra v[] = {
        {"fusto", M::ferro, 0, 0, 0.62f, 0.21f, 0.5f, false, nullptr},      {"stufa", M::ferro, 0, 0, 0.90f, 0.22f, 0.5f, false, nullptr},
        {"colonna", M::pietra, 0, 0, 1.10f, 0.20f, 0.5f, false, nullptr},   {"pozzo", M::pietra, 0, 0, 0.42f, 0.34f, 0.5f, false, nullptr},
        {"pozzo_secco", M::pietra, 0, 0, 0.42f, 0.34f, 0.5f, false, nullptr},
        {"armatura", M::ferro, 130, 0, 1.00f, 0.20f, 0.65f, false, nullptr}, {"lance", M::legno, 70, 0, 0.90f, 0.26f, 0.9f, false, nullptr},
        {"botte", M::legno, 75, 0, 0.62f, 0.24f, 0.6f, false, "pasto"},     {"tavolo", M::legno, 120, 0.30f, 0.47f, 0.34f, 0.8f, false, nullptr},
        {"tavola", M::legno, 120, 0.20f, 0.47f, 0.36f, 0.8f, false, nullptr}, {"branda", M::legno, 110, 0, 0.40f, 0.34f, 0.8f, false, nullptr},
        {"vaso", M::coccio, 24, 0, 0.66f, 0.15f, 0.9f, false, "serbatoio"}, {"giara", M::coccio, 28, 0, 0.60f, 0.16f, 0.9f, false, "cartucce"},
        {"lavabo", M::coccio, 60, 0.20f, 0.62f, 0.20f, 0.8f, false, nullptr}, {"alberello", M::foglia, 48, 0, 0.95f, 0.18f, 0.95f, false, nullptr},
        {"spighe", M::foglia, 34, 0, 0.80f, 0.14f, 0.95f, false, nullptr},  {"stendardo", M::stoffa, 44, 0.15f, 1.15f, 0.15f, 1.0f, false, nullptr},
        {"piantana", M::vetro, 26, 0, 1.05f, 0.12f, 0.95f, true, nullptr},  {"lume", M::vetro, 1, 0.90f, 1.21f, 0.17f, 0.95f, true, nullptr},
        {"lampadario", M::vetro, 34, 0.72f, 1.21f, 0.30f, 0.9f, true, nullptr}, {"lampada", M::vetro, 1, -0.47f, -0.18f, 0.18f, 0.95f, true, nullptr},
        {"gabbia", M::ferro, 0, 0.30f, 1.00f, 0.20f, 0.8f, false, nullptr}, {"gabbia_ossa", M::ferro, 0, 0.30f, 1.00f, 0.20f, 0.8f, false, nullptr},
        {"appeso", M::osso, 0, 0.25f, 1.00f, 0.16f, 0.95f, false, nullptr}, {"pentole", M::ferro, 0, 0.70f, 1.10f, 0.28f, 0.95f, false, nullptr},
        {"scheletro", M::osso, 0, 0, 0.16f, 0.30f, 1.0f, false, nullptr},   {"ossa", M::osso, 0, 0, 0.12f, 0.26f, 1.0f, false, nullptr},
        {"radio", M::ferro, 45, 0.30f, 0.95f, 0.26f, 0.8f, false, nullptr}, {"forziere", M::ferro, 0, 0, 0.72f, 0.26f, 0.4f, false, nullptr},
        {"munizionamento", M::legno, 0, 0, 0.62f, 0.34f, 0.5f, false, nullptr}, {"generatore", M::ferro, 150, 0, 0.74f, 0.30f, 0.5f, false, nullptr},
        {"coltura", M::vetro, 30, 0.10f, 1.02f, 0.18f, 0.9f, false, nullptr},
        {"idrovora", M::ferro, 0, 0, 0.98f, 0.34f, 0.4f, false, nullptr},   {"valvola", M::ferro, 0, 0, 0.96f, 0.20f, 0.6f, false, nullptr},
        {"bombole", M::ferro, 0, 0, 0.92f, 0.26f, 0.6f, false, nullptr},    {"scafandro", M::stoffa, 90, 0, 1.12f, 0.24f, 0.8f, false, "serbatoio"},
        {"barca", M::legno, 120, 0, 0.36f, 0.34f, 0.7f, false, "cartucce"}, {"cima", M::stoffa, 0, 0, 0.18f, 0.20f, 1.0f, false, nullptr},
        {"boa", M::ferro, 0, 0, 0.90f, 0.20f, 0.7f, false, nullptr},        {"cavo", M::ferro, 45, 0, 0.62f, 0.17f, 0.8f, false, nullptr},
        {"remi", M::legno, 70, 0, 1.10f, 0.24f, 0.9f, false, nullptr},
        {"panca", M::legno, 110, 0, 0.52f, 0.36f, 0.8f, false, "pasto"},    {"carrello", M::ferro, 0, 0, 0.60f, 0.32f, 0.6f, false, nullptr},
        {"valigie", M::stoffa, 60, 0, 0.55f, 0.26f, 0.8f, false, "cartucce"}, {"semaforo", M::ferro, 0, 0, 1.15f, 0.12f, 0.8f, false, nullptr},
        {"respingente", M::ferro, 0, 0, 0.55f, 0.36f, 0.3f, false, nullptr}, {"gru_idrica", M::ferro, 0, 0, 1.15f, 0.20f, 0.6f, false, nullptr},
        {"lampione", M::vetro, 40, 0, 1.18f, 0.13f, 0.9f, true, nullptr},   {"campana", M::ferro, 0, 0, 1.05f, 0.14f, 0.8f, false, nullptr},
        {"locomotiva", M::ferro, 0, 0, 1.05f, 0.42f, 0.0f, false, nullptr}, {"vagone", M::legno, 0, 0, 1.05f, 0.42f, 0.0f, false, nullptr},
        {"pianale", M::ferro, 0, 0, 0.62f, 0.42f, 0.0f, false, nullptr},
        {"macerie", M::terra, 0, 0, 0.12f, 0.26f, 1.0f, false, nullptr}};
    const auto k = std::find_if(std::begin(v), std::end(v), [&n](const Fibra& f) { return n == f.nome; });
    return k == std::end(v) ? nullptr : &*k;
}

}  // namespace officina
