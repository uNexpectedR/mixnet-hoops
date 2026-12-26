#include "flight.h"
#include <algorithm>

namespace atw::exact {
namespace {
constexpr int64_t kMm = 1000000, kOne = 1000000000;  // a millimetre; what a direction of length 1 is counted in
// Lengths are squared in tenths of a micrometre, or 64 bits don't hold them.
constexpr int64_t kTenth = 100, kSmall = 10000, kUnit = 1000000;  // … and those directions, in millionths
constexpr int64_t kRingY = 3050 * kMm, kNetLow = 2500 * kMm, kPast = 2200 * kMm;
constexpr int64_t kRing = 310 * kSmall, kTube = 18 * kSmall, kBall = 165 * kSmall;
constexpr int64_t kHand = 2250 * kMm;
// a step's fall and a step's push of wind 1: 9.81 and 0.31 m/s2; the slowest hit that bounces: 0.3 m/s; what the net
// slows a ball to: 2.4 m/s
constexpr int64_t kFall = 42578, kBlow = 1345, kSoft = 625000, kSlack = -5000000;
// 1.35 up for each one along: the part of the speed that goes along, and the part that goes up
constexpr int64_t kAlong = 595227551, kUp = 803557193;

int64_t root(int64_t n) {  // rounded down
    int64_t r = 0;
    for (int64_t b = (int64_t)1 << 62; b; b >>= 2) {
        if (n >= r + b) {
            n -= r + b;
            r = (r >> 1) + b;
        } else
            r >>= 1;
    }
    return r;
}

// Out of what it has met, and back. n points at the ball, in millionths; deep in tenths of a micrometre; bounce in
// thousandths.
void off(Flight& f, const Vec& n, int64_t deep, int64_t bounce, int& knocks) {
    f.p.x += n.x * deep / kSmall;
    f.p.y += n.y * deep / kSmall;
    f.p.z += n.z * deep / kSmall;
    const int64_t v = (f.v.x * n.x + f.v.y * n.y + f.v.z * n.z) / kUnit;
    if (v >= 0)
        return;
    const bool hit = v < -kSoft;
    const int64_t k = hit ? v * (1000 + bounce) / 1000 : v;
    f.v.x -= k * n.x / kUnit;
    f.v.y -= k * n.y / kUnit;
    f.v.z -= k * n.z / kUnit;
    if (hit) {
        knocks++;
        f.hard = -v;
        f.v.x = f.v.x * 97 / 100;
        f.v.z = f.v.z * 97 / 100;
        f.spin /= 2;
    }
}

// a and b: two corners, millimetres
bool box(Flight& f, const Vec& a, const Vec& b, int64_t bounce, int& knocks) {
    auto beyond = [](int64_t p, int64_t lo, int64_t hi) { return (p - std::clamp(p, lo * kMm, hi * kMm)) / kTenth; };
    const int64_t x = beyond(f.p.x, a.x, b.x), y = beyond(f.p.y, a.y, b.y), z = beyond(f.p.z, a.z, b.z),
                  d = root(x * x + y * y + z * z);
    if (d >= kBall || d < 1)
        return false;
    off(f, {x * kUnit / d, y * kUnit / d, z * kUnit / d}, kBall - d, bounce, knocks);
    return true;
}
}  // namespace

bool Flight::settled() const { return in ? p.y < kNetLow : down || p.y < kPast; }

Flight thrown(const Throw& t) {
    // micrometres here, and directions in billionths
    const int64_t sx = (int64_t)t.x * 1000, sz = (int64_t)t.z * 1000, d = std::max<int64_t>(1, root(sx * sx + sz * sz)),
                  ux = -sx * kOne / d, uz = -sz * kOne / d;
    Flight f;
    f.p = {sx * 1000 + ux / 4, kHand, sz * 1000 + uz / 4};  // the ball leaves 0.25 m in front of the feet
    const int64_t far = d - 250000, aim = (int64_t)std::clamp(t.aim, -kAimMost, kAimMost) * 1000,
                  x = (ux * far - uz * aim) / kOne, z = (uz * far + ux * aim) / kOne,
                  l = std::max<int64_t>(1, root(x * x + z * z));
    // 6.4 m/s, and up to 3.5 more
    const int64_t speed = (6400000 + 3500 * (int64_t)std::clamp(t.power, 0, kPowerMost)) * 1000 / kRate,
                  along = speed * kAlong / kOne;
    f.v = {x * kOne / l * along / kOne, speed * kUp / kOne, z * kOne / l * along / kOne};
    const int64_t w = (int64_t)std::clamp(t.wind, -kWindMost, kWindMost) * kBlow;
    f.push = {-uz * w / kOne, 0, ux * w / kOne};
    return f;
}

void step(Flight& f) {
    const int64_t was = f.p.y;
    f.steps++;
    f.turn += f.spin / kRate;
    if (!f.in && !f.down && !f.touched) {
        f.v.x += f.push.x;
        f.v.z += f.push.z;
    }
    f.v.y -= kFall;
    f.p.x += f.v.x;
    f.p.y += f.v.y;
    f.p.z += f.v.z;
    if (f.p.y < kBall * kTenth) {
        off(f, {0, kUnit, 0}, kBall - f.p.y / kTenth, 700, f.floors);
        f.down = true;
        f.v.x = f.v.x * 9985 / 10000;
        f.v.z = f.v.z * 9985 / 10000;
    }
    if (f.p.y <= 2000 * kMm || f.p.y >= 5000 * kMm || f.p.z >= 1000 * kMm || f.p.z <= -1200 * kMm)
        return;
    // the board, and what holds the ring
    bool met = box(f, {-1050, 2930, -500}, {1050, 4100, -450}, 550, f.boards);
    met |= box(f, {-90, 3030, -450}, {90, 3050, -310}, 350, f.rings);
    const int64_t x = f.p.x / kTenth, z = f.p.z / kTenth, y = (f.p.y - kRingY) / kTenth, far = root(x * x + z * z),
                  u = far - kRing, d = root(u * u + y * y);
    if (far > 0 && d > 0 && d < kBall + kTube) {
        const int64_t out = u * kUnit / d;
        off(f, {x * out / far, y * kUnit / d, z * out / far}, kBall + kTube - d, 420, f.rings);
        met = true;
    }
    f.touched |= met && !f.in;
    if (!f.in && was >= kRingY && f.p.y < kRingY && far < kRing)
        f.in = true;
    // the net holds on to it for a moment
    if (f.in && f.p.y < kRingY && f.p.y > kNetLow && far < kRing) {
        f.v.x = f.v.x * 967 / 1000;
        f.v.z = f.v.z * 967 / 1000;
        if (f.v.y < kSlack)
            f.v.y += (kSlack - f.v.y) * 45 / 1000;
    }
}

Verdict judge(const Throw& t) {
    Flight f = thrown(t);
    while (!f.settled() && f.steps < kRate * 6)
        step(f);
    return {f.in, f.in && !f.touched, f.steps * 1000 / kRate};
}
}  // namespace atw::exact
