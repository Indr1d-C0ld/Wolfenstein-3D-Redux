#pragma once
// Numeri casuali ripetibili: stesso seme, stessa partita su ogni macchina.
#include <cstdint>

namespace officina {

class Caso {
public:
    explicit Caso(std::uint32_t seme = 1) : s_(seme) {}
    std::uint32_t intero() {   // Mulberry32, lo stesso del generatore 005
        s_ += 0x6d2b79f5u;
        std::uint32_t t = (s_ ^ (s_ >> 15)) * (1u | s_);
        t ^= t + (t ^ (t >> 7)) * (61u | t);
        return t ^ (t >> 14);
    }
    int fino(int n) { return static_cast<int>((static_cast<std::uint64_t>(intero()) * static_cast<std::uint64_t>(n)) >> 32); }
    float uno() { return static_cast<float>(intero() >> 8) * (1.0f / 16777216.0f); }
    float fra(float a, float b) { return a + (b - a) * uno(); }
    std::uint32_t stato() const { return s_; }

private:
    std::uint32_t s_;
};

}  // namespace officina
