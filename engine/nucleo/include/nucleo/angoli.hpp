#pragma once
// Un angolo riportato fra -PI e PI
#include <cmath>

namespace officina {

inline float giro(float a) {
    constexpr float PI = 3.14159265358979f;
    // un giro per volta va bene per gli angoli di sempre, ma da uno smisurato non si tornerebbe più: oltre un certo punto togliere un giro non cambia il numero
    if (!(std::abs(a) < 64.0f)) a = std::isfinite(a) ? std::remainder(a, 2 * PI) : 0.0f;
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}

}  // namespace officina
