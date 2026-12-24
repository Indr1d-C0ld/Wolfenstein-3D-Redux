#pragma once
// Le funzioni matematiche del generatore. Quelle a 32 bit di Linux e di Windows non coincidono sempre all'ultimo bit, e
// basta un bit per spostare un barile: qui si calcola a 64 bit e si arrotonda, e lo stesso seme dà lo stesso livello.
#include <cmath>

namespace officina::conti {

inline float ipotenusa(float x, float y) { return static_cast<float>(std::sqrt(static_cast<double>(x) * static_cast<double>(x) + static_cast<double>(y) * static_cast<double>(y))); }
inline float seno(float a) { return static_cast<float>(std::sin(static_cast<double>(a))); }
inline float coseno(float a) { return static_cast<float>(std::cos(static_cast<double>(a))); }
inline float angolo(float y, float x) { return static_cast<float>(std::atan2(static_cast<double>(y), static_cast<double>(x))); }

}  // namespace officina::conti
