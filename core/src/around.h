#pragma once
// Around the World's fifteen balls: where each is thrown from, what it is worth, and how long until the next one. The
// match (match.h) and the ranked game (ranked.h) count with it. Whole numbers only.
#include <cstdint>

namespace atw {
constexpr int kSpots = 5, kEach = 3, kShots = kSpots * kEach;
// ms from letting go of a ball to having the next one: at the same spot, at the next
constexpr int kReload = 1000, kWalk = 1600;
// points: a basket; the gold ball, last at every spot; from three in a row on, one more each
constexpr int kWorth = 3, kGold = 6, kHot = 3, kHotMore = 1;

constexpr int spotOf(int n) { return n < 0 ? 0 : n >= kShots ? kSpots - 1 : n / kEach; }

constexpr bool gold(int n) { return n % kEach == kEach - 1; }

// (at the free throw line nobody walks: always kReload)
constexpr int waitAfter(int n) { return (n + 1) % kEach ? kReload : kWalk; }

// made: a bit for each ball that went in
inline int pointsOf(uint32_t made) {
    int n = 0, row = 0;
    for (int i = 0; i < kShots; i++) {
        if (made >> i & 1) {
            n += (gold(i) ? kGold : kWorth) + (row >= kHot ? kHotMore : 0);
            row++;
        } else
            row = 0;
    }
    return n;
}
}  // namespace atw
