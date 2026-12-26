#pragma once
// A ranked game's rules: Around the World alone, against the clock, for the leaderboard. Whoever receives a score plays
// its recording again with these rules (gamekit's gk::Game), here or in the WebAssembly checker (verifier/), and has to
// get the same: whole numbers only, a hundred ticks a second, no clocks, no files.
//
// Every game draws a wind and a distance for each spot from public randomness, always the same five of each: games
// differ, but all are equally hard. A finished spot queues a small proof of work, except for the last; the game is over
// once everything is thrown, or the clock has run out, and all proofs are in. Most points win, then the shorter game.
//
// The input is one number, a throw: which ball, how full the bar was, and where it was aimed (input()).
#include "around.h"
#include "flight.h"
#include "game.h"
#include <array>
#include <string>
#include <vector>

namespace atw {
constexpr const char* kRankedId = "mixnet-hoops";
constexpr int kRankedRules = 1, kRankedHz = 100, kTickMs = 1000 / kRankedHz;
constexpr int64_t kCountIn = 3 * kRankedHz, kProofs = kSpots - 1, kProofWait = 60 * kRankedHz;

struct RankedParams {
    int seconds = 60;  // on the clock
    int par = 24;      // points a win takes; a score needs none
    int64_t minTicks = 2400;

    nlohmann::json toJson() const { return {{"seconds", seconds}, {"par", par}, {"minTicks", minTicks}}; }

    static bool fromJson(const nlohmann::json& j, RankedParams& out, std::string& why);
};

class Ranked : public gk::Game {
public:
    struct Shot {
        int64_t at = -1;  // the tick it left the hand
        int power = 0, aim = 0;
        bool in = false, clean = false;
    };

    Ranked(const std::string& seedHex, const RankedParams& p);

    // aim: millimetres, kept in whole centimetres. (A recording's inputs end at a million: the ball counts to three.)
    static int input(int ball, int power, int aim);
    // what a ball thrown from this spot meets
    exact::Throw from(int ball, int power, int aim) const;

    int wind(int spot) const { return wind_[(size_t)spot]; }

    int back(int spot) const { return back_[(size_t)spot]; }  // millimetres behind the usual place

    // the first tick at which the next ball may be thrown, with an empty bar
    int64_t readyAt() const;

    int64_t starts() const { return kCountIn; }

    int64_t ends() const { return kCountIn + (int64_t)p_.seconds * kRankedHz; }

    int thrown() const { return thrown_; }

    const Shot& shot(int i) const { return shots_[(size_t)i]; }

    uint32_t made() const { return made_; }

    int points() const { return pointsOf(made_); }

    // all thrown, or no time left
    bool through() const { return thrown_ == kShots || tick_ >= ends(); }

    std::string step(int input, const std::vector<int64_t>& digests) override;

    int64_t tick() const override { return tick_; }

    bool over() const override { return over_; }

    bool won() const override { return over_ && thrown_ == kShots && points() >= p_.par; }

    std::string why() const override { return !over_ ? "" : thrown_ == kShots ? "all thrown" : "time is up"; }

    int64_t chunks() const override { return proofs_; }

    const std::vector<gk::Queued>& queue() const override { return queue_; }

    uint32_t stateHash32() const override;
    nlohmann::json summary() const override;

private:
    RankedParams p_;
    std::array<int, kSpots> wind_{}, back_{};
    std::array<Shot, kShots> shots_{};
    int thrown_ = 0, input_ = -1;
    uint32_t made_ = 0;
    int64_t tick_ = 0, proofs_ = 0;
    bool over_ = false;
    std::vector<gk::Queued> queue_;
};

gk::Spec rankedSpec();
}  // namespace atw
