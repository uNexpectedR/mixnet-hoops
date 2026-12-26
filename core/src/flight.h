#pragma once
// The hoop of hoop.h in whole numbers: a throw flies the same, to the last nanometre, on every machine and in the
// WebAssembly checker (verifier/). Lengths are nanometres, speeds nanometres a step, kRate steps a second.
#include <cstdint>

namespace atw::exact {
constexpr int kRate = 480;
constexpr int kAimMost = 1500, kPowerMost = 1000, kWindMost = 3;

struct Vec {
    int64_t x = 0, y = 0, z = 0;
};

// x, z: where the feet are, millimetres from the ring's middle; aim: millimetres to the right of it; wind: to the
// right, or to the left if negative
struct Throw {
    int x = 0, z = 7250;
    int power = 0, aim = 0, wind = 0;
};

struct Flight {
    // turn: how far it has rolled over, spin: how fast, thousandths of a radian (a second); hard: the last knock
    Vec p, v, push;
    int steps = 0;
    int64_t turn = 0, spin = -9000, hard = 0;
    // through the ring; met ring or board; met the floor
    bool in = false, touched = false, down = false;
    int rings = 0, boards = 0, floors = 0;

    // nothing more can come of it
    bool settled() const;
};

Flight thrown(const Throw& t);
void step(Flight& f);

struct Verdict {
    bool in = false, clean = false;
    int ms = 0;  // until it was settled
};

Verdict judge(const Throw& t);  // the whole flight at once
}  // namespace atw::exact
