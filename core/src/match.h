#pragma once
// Around the World's rules: five spots on the three-point line, three balls from each, one clock for everybody. The
// host runs a Match and has the last word on the score. No clocks, no network: time comes in.
#include "dunk.h"
#include "free.h"
#include "hoop.h"
#include <functional>
#include <string>
#include <vector>

namespace atw {
constexpr int kSeats = 4;
constexpr int kLooks = 4;
// the result: the winning ball once more, then the standings
constexpr int kReadyMs = 5000, kCountMs = 3200, kReplayMs = 5200, kOverMs = kReplayMs + 11000;
constexpr int kSoonMs = 3200;  // to the next game, when nobody has to be waited for
constexpr int kLate = 3500;    // a shot let go in time may arrive this late

// waiting for somebody, countdown, the clock runs, the last balls land, the result
enum Phase : uint8_t { kWarm = 0, kReady = 1, kGo = 2, kCount = 3, kOver = 4 };

struct Shooter {
    // look: 0 1 men, 2 3 women. chose: they said so themselves. wish: the side they want to be on
    bool used = false, bot = false, playing = false;
    std::string name;
    int look = 0, wish = -1;
    bool chose = false;
    bool more = false;  // the game is over, and they want the next one
    int shots = 0;
    uint16_t made = 0;  // this game: thrown, and a bit for each that went in
    // on the clock: when the last ball left the hand; ms used, once all are thrown
    int64_t last = 0, done = 0;
    int points = 0, wins = 0, place = 0, ping = 0;  // points: the last game's
    // what the others see of them now: the bar (-1: not on it), and where they aim
    int charge = -1, aim = 0;
    int64_t spoke = -100000;
    // heart: a bot's; pulse: anybody's, beats a minute
    int64_t next = 0;
    double loose = 0;
    Throw plan;
    int64_t credit = 0;
    Heart heart;
    int pulse = 72;
    int64_t yell = 0;
};

class Match {
public:
    // a ball left somebody's hand: tell everyone
    std::function<void(int id, int n, const Throw&)> released;
    // teams: two against two, bots in the empty places. level: how good the bots are, 0 to 2; dunks: a dunk contest
    // with so many each, instead (dunk.h); line: a free throw challenge, instead (free.h), seconds are a round's
    Match(uint32_t seed, int bots, int seconds, int level = 1, int dunks = 0, bool line = false, bool teams = false);
    int join(const std::string& name, bool bot = false);  // name: empty for "Peer 1" to "Peer 4". -1: full
    void dress(int id, int look);                         // a bot that looks the same takes another
    void leave(int id);
    void step(int64_t now);
    // A player let go of ball n with `left` ms on their clock. False: it doesn't count.
    bool shoot(int id, int round, int n, int power, int aim, int64_t left, int64_t now);

    Shooter& at(int id) { return s_[id < 0 ? 0 : id >= kSeats ? kSeats - 1 : id]; }

    const Shooter& at(int id) const { return const_cast<Match*>(this)->at(id); }

    Phase phase() const { return phase_; }

    int round() const { return round_; }

    int seconds() const { return seconds_; }

    int dunks() const { return dunks_; }

    Contest& contest() { return contest_; }

    const Contest& contest() const { return contest_; }

    bool line() const { return line_; }

    bool teams() const { return teams_; }

    int side(int id) const { return teams_ ? side_[id & 3] : id; }  // two against two: 0 or 1

    FreeThrows& throws() { return throws_; }

    const FreeThrows& throws() const { return throws_; }

    bool shout(int id, int64_t now);  // the free throws: at everybody else

    // At the end: on to the next game as soon as everybody wants it. One person alone is waited for, among several
    // the clock decides.
    void again(int id) { at(id).more = phase_ == kOver; }

    // of this phase; while the last balls land: past the buzzer
    int64_t left(int64_t now) const { return phase_ == kWarm ? 0 : (phase_ == kCount ? buzzer_ : ends_) - now; }

    int count() const;
    int people() const;

    static int score(uint16_t made) { return pointsOf(made); }

private:
    void go(Phase p, int64_t ends) {
        phase_ = p;
        ends_ = ends;
    }

    void start(int64_t now);
    void result();
    void think(Shooter& d, int64_t now);
    double rnd();
    double bell();
    int spare(int id) const;
    void settle();
    std::string peer(int id) const;
    int64_t seen_ = 0;
    Shooter s_[kSeats];
    uint32_t seed_;
    int bots_, seconds_, level_, round_ = 0;
    Phase phase_ = kWarm;
    int64_t ends_ = 0, buzzer_ = 0;
    int dunks_;
    Contest contest_;
    bool line_, teams_;
    int side_[kSeats] = {0, 1, 0, 1};
    FreeThrows throws_;
};
}  // namespace atw
