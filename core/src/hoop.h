#pragma once
// One hoop and a ball: where you shoot from, how a throw flies and bounces, and whether it goes in. Every player's
// machine and the host work a throw out on their own from three small numbers, and must agree: fixed steps, and only
// + - * / and square roots (built with -ffp-contract=off). Metres; the ring's middle is x 0, z 0, and z grows towards
// midcourt. The ring and the ball are a third bigger than real ones, so they read well from the three-point line.
#include "around.h"
#include <cstdint>

namespace atw {
constexpr int kLine = 5;  // one more place to throw from, the free throw line
constexpr double kRingY = 3.05, kRing = 0.31, kTube = 0.018, kBall = 0.165;
// the board's face, half its width, its edges; how far the net hangs
constexpr double kBoardZ = -0.45, kBoardX = 1.05, kBoardLow = 2.93, kBoardTop = 4.1, kNet = 0.55;
// the ball leaves the hand this high, this far in front of the feet
constexpr double kHand = 2.25, kReach = 0.25;
constexpr int kRate = 480;      // steps a second
constexpr int kAimMost = 1500;  // millimetres beside the ring

struct V3 {
    double x = 0, y = 0, z = 0;
};

struct Spot {
    double x, z;
};

// 0 left corner, 1 left wing, 2 top, 3 right wing, 4 right corner, 5 the free throw line
const Spot& spot(int i);

// power 0 to 1000; aim: millimetres to the right of the ring's middle; puff: wind to the right (or left), 1 to 3
// strong: by the ring it has moved the ball about 0.2 m for each
struct Throw {
    uint8_t from = 0;
    uint16_t power = 0;
    int16_t aim = 0;
    int8_t puff = 0;
};

struct Ball {
    // turn: how far it has rolled over, radians
    V3 p, v;
    double wx = 0, wz = 0;
    int steps = 0;
    double turn = 0, spin = 0;
    // through the ring; met ring or board; met the floor; the step it went in
    bool in = false, touched = false, down = false;
    int inAt = 0;
    // how often it has knocked on each, and how hard the last time (m/s)
    int rings = 0, boards = 0, floors = 0;
    double hard = 0;

    // nothing more can come of it
    bool settled() const { return in ? p.y < kRingY - kNet : down || p.y < 2.2; }
};

Ball thrown(const Throw& t);
void step(Ball& b);

struct Verdict {
    bool in = false, clean = false;
    int ms = 0;
};

Verdict judge(const Throw& t);  // the whole flight at once
// the aim that meets this wind at the free throw line, millimetres
int lean(int puff);

// the powers that go in when you aim straight
struct Zone {
    int lo = 0, hi = 0, cleanLo = 0, cleanHi = 0, best = 0;
};

const Zone& zone(int from);
}  // namespace atw
