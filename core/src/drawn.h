#pragma once
// What the pictures of all games share.
#include "hoop.h"
#include <cmath>
#include <nlohmann/json.hpp>

namespace atw {
inline nlohmann::json r3(double v) { return std::round(v * 1000) / 1000; }

// On the way from one spot to the next, around the hoop: k 0 to 1; closer: so much nearer to it halfway.
inline Spot between(const Spot& a, const Spot& b, double k, double closer = 0) {
    const double ra = std::hypot(a.x, a.z), rb = std::hypot(b.x, b.z), ta = std::atan2(a.x, a.z),
                 t = ta + (std::atan2(b.x, b.z) - ta) * k, r = ra + (rb - ra) * k - closer * std::sin(3.14159265 * k);
    return {r * std::sin(t), r * std::cos(t)};
}
}  // namespace atw
