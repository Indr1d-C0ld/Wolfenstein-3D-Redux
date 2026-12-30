#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Cartella {                                           // una cartella tutta sua, tolta alla fine
    fs::path p;
    explicit Cartella(const std::string& nome) : p(fs::temp_directory_path() / ("officina-prova-" + nome)) { fs::remove_all(p), fs::create_directories(p); }
    ~Cartella() { std::error_code e; fs::remove_all(p, e); }
    void metti(const std::string& dove, const std::string& che) const { fs::create_directories((p / dove).parent_path()); std::ofstream(p / dove, std::ios::binary) << che; }
    void metti(const std::string& dove, const std::vector<std::uint8_t>& b) const { metti(dove, std::string(b.begin(), b.end())); }
    std::string s(const std::string& q) const { return (p / q).string(); }
};
