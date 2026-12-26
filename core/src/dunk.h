#pragma once
// The dunk contest: one after the other, everybody the same number of dunks. Pick one, three, two, one, then hit its
// arrows in time with the run-up and the jump; the dunk itself comes by itself. Five judges, ten points each. The host
// runs a Contest; every screen works out the same verdict and the same moves from the dunk, its seed and how far off
// each key was. No clocks: time comes in.
#include "hoop.h"
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace atw {
enum Key : uint8_t { kLeft, kUp, kRight, kDown };

constexpr int kDunks = 4, kMostKeys = 7, kJudges = 5;
// ms off: how good a key was; past kClose it's a miss
constexpr int kPerfect = 45, kGood = 95, kClose = 150, kMissed = 999;
// to pick; how late the last key may reach the host; the landing and the judges; how far behind the others watch, so
// that what happens is there in time
constexpr int kPickMs = 9000, kLateKeys = 2500, kVerdictMs = 4400, kBehind = 450;
constexpr int kLeadMs = 2400;  // three, two, one: from the pick to the first step
constexpr int kLandMs = 1500;  // after the slam: down on the floor again, then the judges

struct Beatnote {
    int ms;
    uint8_t key;
};

// jump: which key is the take-off; top: what a judge gives at most; from: how far round the hoop it comes from
struct Dunk {
    const char* name;
    int keys, jump;
    std::array<int, kMostKeys> at;
    double top, from;
};

const Dunk& dunk(int d);
// the arrows are others each time; take-off is always up; at the last one the ball is over the ring
std::vector<Beatnote> notes(int d, uint8_t seed);

inline int slamAt(int d) {
    const Dunk& k = dunk(d);
    return k.at[(size_t)k.keys - 1];
}

using Hits = std::vector<int>;  // ms off for each key so far; kMissed

inline double worth(int off) {
    const int a = off < 0 ? -off : off;
    return a <= kPerfect ? 1 : a <= kGood ? 0.8 : a <= kClose ? 0.5 : 0;
}

struct Judged {
    bool made = false;
    std::array<int, kJudges> cards{};
    int points = 0;
    double style = 0;
};

std::array<int, 2> perfect(int d);  // the fewest and the most points for one with every key just right
// again: they've shown this one before, a point less from every judge
Judged judged(int d, uint8_t seed, const Hits& h, bool again);

// Where the dunker is and how they hold themselves, `ms` after the run began. Hands in the dunker's own directions:
// right, up from the floor, ahead.
struct Hand {
    V3 p;
    double w = 0;
};

struct Move {
    double x = 0, z = 0, face = 0, knees = 0, arms = 0, stride = 0, jump = 0, step = 0, lean = 0, tuckL = 0, tuckR = 0;
    Hand right, left;
    V3 ball;
    double turn = 0;
    bool held = true, through = false;
};

// ms below 0: waiting for the start, the ball bouncing; bounce: so much of a bounce further on
Move move(int d, double ms, bool made, double bounce = 0);
V3 world(const Move& m, const V3& own);  // one of those hands on the court

// stage: 0 picking, 1 counted in and on the way, 2 before the judges; at: when the run begins
struct Turn {
    int no = 0, id = -1, stage = 0, dunk = 0;
    uint8_t seed = 0;
    int64_t at = 0, ends = 0;
    Hits hits;
    Judged v;
    bool again = false;
};

struct Dunker {
    std::vector<int> scores;
    int did = 0;
};  // did: a bit for each dunk shown

class Contest {  // the host's
public:
    std::function<void()> changed;          // tell everyone
    std::function<bool(int id)> here, bot;  // is this one (still) in the game; is it a bot

    Contest(int each, int level) : each_(each), level_(level) {}

    // counts: false while warming up: round and round, no scores
    void start(bool counts, uint32_t seed, int64_t now);
    void step(int64_t now);
    bool pick(int id, int no, int d, int64_t now);
    bool keys(int id, int no, const Hits& h, int64_t now);

    bool done() const { return done_; }

    int each() const { return each_; }

    const Turn& turn() const { return t_; }

    const Dunker& of(int id) const { return who_[(size_t)id]; }

    int total(int id) const {
        int n = 0;
        for (int s : who_[(size_t)id].scores)
            n += s;
        return n;
    }

    int best(int id) const {
        int n = 0;
        for (int s : who_[(size_t)id].scores)
            n = s > n ? s : n;
        return n;
    }

private:
    void next(int64_t now);
    void judge(int64_t now);
    double rnd();
    double bell();
    int each_, level_;
    bool counts_ = false, done_ = true;
    std::array<Dunker, 4> who_;
    Turn t_;
    int seat_ = -1, lap_ = 0;
    int64_t plan_ = 0;
    uint32_t seed_ = 1;
};
}  // namespace atw
