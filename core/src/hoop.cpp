#include "hoop.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace atw {
namespace {
// up per metre along; speed at no power, and what full power adds: from the three-point line, and from the free throw
// line; what one of wind does, m/s2
constexpr double kH = 1.0 / kRate, kG = 9.81, kSteep = 1.35, kSlow = 6.4, kFast = 3.5, kSteepLine = 1.9,
                 kSlowLine = 5.0, kFastLine = 3.6, kBlow = 0.31;
constexpr Spot kFrom[kSpots + 1] = {{-6.75, 0.2},     {-5.5538, 4.6602}, {0, 7.25},
                                    {5.5538, 4.6602}, {6.75, 0.2},       {0, 4.33}};

// Out of what it has met, and back. n points at the ball.
void off(Ball& b, double nx, double ny, double nz, double deep, double bounce, int& knocks) {
    b.p.x += nx * deep;
    b.p.y += ny * deep;
    b.p.z += nz * deep;
    const double v = b.v.x * nx + b.v.y * ny + b.v.z * nz;
    if (v >= 0)
        return;
    if (v < -0.3) {
        knocks++;
        b.hard = -v;
    }
    const double k = v < -0.3 ? 1 + bounce : 1;
    b.v.x -= k * v * nx;
    b.v.y -= k * v * ny;
    b.v.z -= k * v * nz;
    if (v < -0.3) {
        b.v.x *= 0.97;
        b.v.z *= 0.97;
        b.spin *= 0.5;
    }
}

bool box(Ball& b, double ax, double ay, double az, double bx, double by, double bz, double bounce, int& knocks) {
    const double x = b.p.x - std::max(ax, std::min(bx, b.p.x)), y = b.p.y - std::max(ay, std::min(by, b.p.y)),
                 z = b.p.z - std::max(az, std::min(bz, b.p.z)), d = std::sqrt(x * x + y * y + z * z);
    if (d >= kBall || d < 1e-9)
        return false;
    off(b, x / d, y / d, z / d, kBall - d, bounce, knocks);
    return true;
}
}  // namespace

const Spot& spot(int i) { return kFrom[std::clamp(i, 0, kSpots)]; }

Ball thrown(const Throw& t) {
    const Spot& s = spot(t.from);
    const double d = std::sqrt(s.x * s.x + s.z * s.z), ux = -s.x / d, uz = -s.z / d;
    Ball b;
    b.p = {s.x + ux * kReach, kHand, s.z + uz * kReach};
    const double far = d - kReach, a = (double)std::clamp<int>(t.aim, -kAimMost, kAimMost) / 1000;
    double x = ux * far - uz * a, z = uz * far + ux * a;
    const double l = std::sqrt(x * x + z * z);
    x /= l;
    z /= l;
    const bool line = t.from == kLine;
    const double up = line ? kSteepLine : kSteep,
                 v = (line ? kSlowLine : kSlow) +
                     (line ? kFastLine : kFast) * (double)std::min<int>(t.power, 1000) / 1000,
                 along = v / std::sqrt(1 + up * up);
    b.v = {x * along, along * up, z * along};
    b.spin = -9;
    if (t.puff) {
        const double w = kBlow * std::clamp<int>(t.puff, -3, 3);
        b.wx = -uz * w;
        b.wz = ux * w;
    }
    return b;
}

void step(Ball& b) {
    const double was = b.p.y;
    b.steps++;
    b.turn += b.spin * kH;
    if (!b.in && !b.down && !b.touched) {
        b.v.x += b.wx * kH;
        b.v.z += b.wz * kH;
    }
    b.v.y -= kG * kH;
    b.p.x += b.v.x * kH;
    b.p.y += b.v.y * kH;
    b.p.z += b.v.z * kH;
    if (b.p.y < kBall) {
        off(b, 0, 1, 0, kBall - b.p.y, 0.7, b.floors);
        b.down = true;
        b.v.x *= 0.9985;
        b.v.z *= 0.9985;
    }
    if (b.p.y > 2 && b.p.y < 5 && b.p.z < 1 && b.p.z > -1.2) {
        b.touched |= box(b, -kBoardX, kBoardLow, kBoardZ - 0.05, kBoardX, kBoardTop, kBoardZ, 0.55, b.boards) && !b.in;
        // what holds the ring
        b.touched |= box(b, -0.09, kRingY - 0.02, kBoardZ, 0.09, kRingY, -kRing, 0.35, b.rings) && !b.in;
        const double far = std::sqrt(b.p.x * b.p.x + b.p.z * b.p.z), u = far - kRing, v = b.p.y - kRingY,
                     d = std::sqrt(u * u + v * v);
        if (far > 1e-9 && d < kBall + kTube && d > 1e-9) {
            off(b, b.p.x / far * u / d, v / d, b.p.z / far * u / d, kBall + kTube - d, 0.42, b.rings);
            b.touched |= !b.in;
        }
        if (!b.in && was >= kRingY && b.p.y < kRingY && far < kRing) {
            b.in = true;
            b.inAt = b.steps;
        }
        // the net holds on to it for a moment
        if (b.in && b.p.y < kRingY && b.p.y > kRingY - kNet && far < kRing) {
            b.v.x *= 0.967;
            b.v.z *= 0.967;
            if (b.v.y < -2.4)
                b.v.y += (-2.4 - b.v.y) * 0.045;
        }
    }
}

Verdict judge(const Throw& t) {
    Ball b = thrown(t);
    while (!b.settled() && b.steps < kRate * 6)
        step(b);
    return {b.in, b.in && !b.touched, b.steps * 1000 / kRate};
}

int lean(int puff) {  // the middle of what goes in
    static const std::array<int, 4> k = [] {
        std::array<int, 4> a{};
        for (int w = 1; w < 4; w++) {
            int lo = 9999, hi = -9999;
            for (int x = -kAimMost; x <= 0; x += 5)
                if (judge({(uint8_t)kLine, (uint16_t)zone(kLine).best, (int16_t)x, (int8_t)w}).in) {
                    lo = std::min(lo, x);
                    hi = std::max(hi, x);
                }
            a[(size_t)w] = (lo + hi) / 2;
        }
        return a;
    }();
    return puff < 0 ? -k[(size_t)std::min(3, -puff)] : k[(size_t)std::min(3, puff)];
}

const Zone& zone(int from) {
    static const std::array<Zone, kSpots + 1> z = [] {
        std::array<Zone, kSpots + 1> all;
        for (int s = 0; s <= kSpots; s++) {
            std::array<Verdict, 1001> v;
            for (int p = 0; p <= 1000; p++)
                v[(size_t)p] = judge({(uint8_t)s, (uint16_t)p, 0});
            Zone& q = all[(size_t)s];
            int run = 0, most = 0;
            for (int p = 0; p <= 1000; p++) {
                run = v[(size_t)p].clean ? run + 1 : 0;
                if (run > most) {
                    most = run;
                    q.cleanHi = p;
                    q.cleanLo = p - run + 1;
                }
            }
            q.best = (q.cleanLo + q.cleanHi) / 2;
            q.lo = q.hi = q.best;
            while (q.lo > 0 && v[(size_t)q.lo - 1].in)
                q.lo--;
            while (q.hi < 1000 && v[(size_t)q.hi + 1].in)
                q.hi++;
        }
        return all;
    }();
    return z[(size_t)std::clamp(from, 0, kSpots)];
}
}  // namespace atw
