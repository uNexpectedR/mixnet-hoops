#pragma once
// The free throw challenge. Everybody stands at the line and throws at once: five rounds of three balls, each round
// worth a point more a basket than the last, and each with something of its own: a quiet one, wind, lights out, no bar
// to go by, the last seconds. Level at the top after that: a shootout, a ball each until it isn't. Three out of three
// earns a shout that sets the others' hearts racing. The host runs a FreeThrows; hearts beat on each player's own
// machine (play_free.cpp). No clocks: time comes in.
#include "hoop.h"
#include <algorithm>
#include <array>
#include <functional>
#include <vector>

namespace atw {
constexpr int kRounds = 5, kMostExtra = 6, kMostShouts = 3;
// a round is announced, looked back on; the time for a shootout's ball; how late a ball thrown in time may arrive
constexpr int kTitleMs = 3600, kDoneMs = 2800, kShootoutMs = 9000, kGrace = 700;
constexpr int kLap = 240;  // ball numbers go round: after kLap, 0 again

enum Twist : uint8_t { kCalm, kWind, kDark, kBlind, kFinal, kShootout };

inline Twist twistOf(int round) { return (Twist)std::clamp(round - 1, 0, (int)kShootout); }

inline int titleOf(int round) { return round > kRounds + 1 ? 1700 : kTitleMs; }

// a shootout goes from ball to ball without much ado
inline int doneOf(int round) { return round > kRounds ? 2000 : kDoneMs; }

inline int ballsOf(int round) { return round > kRounds ? 1 : kEach; }

// points a basket; a clean one brings one more, but not in a shootout
inline int worthOf(int round) { return round > kRounds ? 1 : std::max(1, round); }

// the wind for that ball, the same for everybody: -3 to 3, stronger every time. In a shootout it is back from the
// second ball on
inline int puffOf(int round, int seed, int ball) {
    if (round > kRounds + 1)
        return (seed >> (round & 7) & 1 ? 1 : -1) * (round % 2 ? 3 : 2);
    return twistOf(round) != kWind || ball < 0 || ball >= kEach ? 0 : (seed >> ball & 1 ? 1 : -1) * (ball + 1);
}

// A heart beats faster the more there is to lose, and every beat knocks the aim aside for a tenth of a second: throw
// between two of them. It jumps when a ball leaves the hand or somebody shouts, and calms down while one waits. But the
// clock runs.
struct Heart {
    double bpm = 72;
    int beats = 0;
    int64_t beatAt = -100000;
    bool step(int64_t now, double rest);  // rest: where it calms down to. True: it has just beaten

    void jolt(double by) { bpm = std::min(185., bpm + by); }

    double knock(int64_t now) const;  // millimetres, to the right or the left
private:
    double phase_ = 0;
    int64_t at_ = 0;
};

// letting go; a miss; with two of two in and one to go; a rival's shout
constexpr double kThrowJolt = 12, kMissJolt = 8, kLastJolt = 14, kShoutJolt = 48;
double restOf(int round);

// round n; go; a had all three; the round is over, a had the most of it (255: nobody or several), n points; a shouts
enum Tell : uint8_t { kRoundOn, kThrowOn, kFullHouse, kRoundOver, kShouted, kTells };

// out: only watches this shootout. got, thrown, landed, made, swish: in this round, the last two a bit for each ball
struct Liner {
    bool in = false, out = false;
    int points = 0, got = 0, thrown = 0, landed = 0, made = 0, swish = 0, perfect = 0, clean = 0, total = 0, shouts = 1;
};

class FreeThrows {  // the host's
public:
    // side: who belongs together; none, everybody for themselves
    std::function<void()> changed;
    std::function<void(Tell, int a, int n)> tell;
    std::function<bool(int id)> here;
    std::function<int(int id)> side;
    void start(int seconds, int seed, int64_t now);
    void step(int64_t now);

    // may this one throw
    bool open(int id) const {
        return stage_ == 1 && !late_ && id >= 0 && id < 4 && who_[(size_t)id].in && !who_[(size_t)id].out &&
               who_[(size_t)id].thrown < ballsOf(round_);
    }

    // … and against which wind
    int puff(int id) const {
        return stage_ == 1 && id >= 0 && id < 4 ? puffOf(round_, seed_, who_[(size_t)id].thrown) : 0;
    }

    // a ball is on its way and will be through (or not) then
    void thrown(int id, bool in, bool clean, int64_t lands);
    bool shout(int id, int64_t now);

    bool late() const { return late_; }

    bool done() const { return done_; }

    int stage() const { return stage_; }  // 0 the round is announced, 1 it is on, 2 it is over

    int round() const { return round_; }

    int seed() const { return seed_; }

    int64_t ends() const { return ends_; }

    const Liner& of(int id) const { return who_[(size_t)id]; }

    int of_(int id) const { return side ? side(id) : id; }

    int sum(int side) const {
        int n = 0;
        for (int i = 0; i < 4; i++)
            if (who_[(size_t)i].in && of_(i) == side)
                n += who_[(size_t)i].points;
        return n;
    }

private:
    struct Drop {
        int id;
        bool in, clean;
        int64_t at;
    };

    void next(int64_t now);
    void land(const Drop& d);
    void over(int64_t now);
    int top() const;

    void say(Tell t, int a, int n = 0) {
        if (tell)
            tell(t, a, n);
    }

    void news() {
        if (changed)
            changed();
    }

    std::array<Liner, 4> who_;
    std::array<int64_t, 4> cried_{};
    std::vector<Drop> balls_;
    int stage_ = 0, round_ = 0, seconds_ = 15, seed_ = 0;
    bool late_ = false, done_ = true;
    int64_t ends_ = 0;
};
}  // namespace atw
