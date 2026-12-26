#pragma once
// The ranked game on the screen. gamekit's Host runs the rules (ranked.h), records every throw, finds the proofs of
// work, checks the finished game and keeps the leaderboard; here is the picture, in the same words as the other games'
// (play.h), with one thing more:
//   ranked   {counts, wind, winds, state, proofs, ms, points, ok, posted}
//            counts: it can go on the leaderboard; state: "on", "proving", "checking" or "done"; ms: how long it took;
//            ok: the finished game was checked and has a score
#include "hoop.h"
#include "host.h"
#include "ranked.h"
#include "sound.h"
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace atw {
class RankedPlay {
public:
    using Transport = std::function<std::unique_ptr<gk::ScoreTransport>()>;

    // dir: for the leaderboard and the name on it. transport: how scores travel; none: no leaderboard
    RankedPlay(std::string dir, Transport transport, std::shared_ptr<Sound> sound);
    ~RankedPlay();

    // A new game. It waits for its public randomness on a thread of its own: until then there is no picture.
    void start(int court, const std::string& name);
    void stop();

    bool on() const { return on_; }

    nlohmann::json frame(int64_t now, const nlohmann::json& q);
    // Signs the finished game and sends it to everybody: {"ok", "error"}
    nlohmann::json post(const std::string& name);
    // {"status", "entries": [{"rank", "name", "score", "ms", "when", "mine"}], "myBest", "count", "net", …}
    nlohmann::json scores();

private:
    // the powers that go in when aimed straight, and the aim that meets the wind, at one spot
    struct Zone {
        int lo = 0, hi = 0, cleanLo = 0, cleanHi = 0, lean = 0;
    };

    struct Fly {
        int n;
        int64_t from;
        exact::Flight b;
        std::vector<V3> path;
        int64_t pathAt = 0;
        bool told = false;
    };

    // a game and its zones, made on the starting thread
    struct Made {
        std::shared_ptr<gk::Session> game;
        std::array<Zone, kSpots> zones;
        std::string error;
        std::atomic<bool> ready{false}, stale{false};
    };

    static Zone zone(const Ranked& g, int spot);
    Spot feet(const Ranked& g, int n) const;
    void fly(const Ranked& g, int64_t now);
    void hear(const Fly& f, const exact::Flight& was, int64_t now);
    void land(Fly& f, const Ranked& g, int64_t now);
    nlohmann::json picture(const Ranked& g, int64_t now, const nlohmann::json& q);
    int row() const;

    void play(Noise w, double loud, double side = 0, double pitch = 1) {
        if (sound_)
            sound_->play(w, loud, side, pitch);
    }

    std::unique_ptr<gk::Host> host_;
    std::shared_ptr<Sound> sound_;
    std::thread starter_;
    std::shared_ptr<Made> made_;
    bool on_ = false, posted_ = false, could_ = false;
    int court_ = 0, look_ = 0, rv_ = 0, beeped_ = -1, charge_ = -1, aim_ = 0;
    std::string name_;
    // what has come down: '1' in, '0' out, '.' not yet
    std::string marks_ = std::string(kShots, '.');
    int thrown_ = 0, best_ = 0, newsN_ = 0;
    int64_t at_ = -100000, told_ = -100000, netAt_ = -100000, ringAt_ = -100000;
    double ringHard_ = 0;
    std::vector<Fly> air_;
    std::vector<std::pair<int64_t, nlohmann::json>> news_;
};
}  // namespace atw
