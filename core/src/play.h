#pragma once
// The three games over a network. A ball is three small numbers, so nobody waits for anybody: your own flies the
// moment you let go, the others' are thrown again on your screen when the news comes, from their hand to the floor.
// The host works every ball out too, and its count is the final score. Both are plain gk::rt::Room parts.
//
// What "host" and "practice" take:
//   seconds   30-120 for the clock; with "free" 10-30, for one round
//   court     0-4
//   dunks     2-4: a dunk contest (dunk.h)
//   free      1: a free throw challenge (free.h)
//   teams     1: two against two
//   bots      1-3, level 0-2 (practice only)
//
// What the view sends with a frame:
//   rv        the roster it has seen
//   charge    the bar 0-1000, -1 not on it
//   aim       millimetres beside the ring
//   shot      {n, p, a}: ball, power, aim, until "n" has moved on
//   say       {n, what 0-3}: something called out; n is new each time
//   shout     0, and another number for each shout
//   volume    0-100
//   look      0-3: the player's figure
//   side      0-1: the side the player wants
//   pick      {turn, dunk}, in a contest
//   keys      {turn, off: [ms off, 999 a miss, …]}, in a contest
//   skip      the number of the game whose replay the player has seen enough of
//   again     the number of the game after which they want the next one
#include "match.h"
#include "sound.h"
#include "feel.h"
#include "room.h"
#include <algorithm>
#include <map>

namespace atw {
using gk::rt::Bytes;
using nlohmann::json;
constexpr uint8_t kPlayProto = 4;
constexpr int kSayings = 4;

class Host : public gk::rt::HostGame {
public:
    Host(uint32_t seed, int bots, int seconds, gk::rt::RoomOptions::HostSend s, int court = 0, int level = 1,
         int dunks = 0, bool line = false, bool teams = false);
    void message(int peer, const uint8_t* p, size_t n, bool reliable, int64_t now) override;
    void gone(int peer) override;
    void poll(int64_t now) override;

    int players() const override { return m_.people(); }

    std::string info() const override;

    void ping(int peer, int ms) override {
        auto i = seats_.find(peer);
        if (i != seats_.end())
            m_.at(i->second).ping = std::max(0, ms);
    }

    Match& match() { return m_; }

private:
    void snapshot(int64_t now);
    void roster();
    void turn(int64_t now);
    void board();

    void all(const Bytes& b, bool reliable) {
        for (auto& [p, id] : seats_)
            send_(p, b, reliable);
    }

    Match m_;
    gk::rt::RoomOptions::HostSend send_;
    std::map<int, int> seats_;
    gk::rt::Beat beat_;
    int64_t rosterAt_ = 0, saidAt_ = 0;
    int was_ = -1, court_;
    bool turnDue_ = false, boardDue_ = false;
    std::map<int, int> said_;
};

class Player : public gk::rt::PlayerGame {
public:
    Player(std::string name, gk::rt::RoomOptions::PlayerSend s, std::shared_ptr<Sound> sound = nullptr)
        : name_(std::move(name)), send_(std::move(s)), sound_(std::move(sound)) {}

    void hello() override;
    void message(const uint8_t* p, size_t n, bool reliable, int64_t now) override;
    void poll(int64_t now) override;

    bool in() const override { return me_ >= 0; }

    std::string refused() const override { return refused_; }

    void hands(const json& q) override;

    void letGo() override { charge_ = -1; }

    json frame(int64_t now, const json& q) override;
    void chat(const std::string& t) override;
    void pilot(int64_t now) override;
    json log() const override;

    // for tests: what this screen has seen of somebody's game, a letter a ball: 1 in, 0 out, . not yet
    std::string marks(int id) const {
        auto i = who_.find(id);
        return i == who_.end() ? "" : i->second.marks;
    }

    int me() const { return me_; }

    int look(int id) const {
        auto i = who_.find(id);
        return i == who_.end() ? -1 : i->second.look;
    }

    double pilotLoose = 30;

private:
    // fills: their bar goes up, or down again
    struct Who {
        std::string name;
        bool bot = false, playing = false, more = false;
        int points = 0, wins = 0, ping = 0, place = 0, look = 0, side = 0;
        int shots = 0;
        uint16_t made = 0;
        int charge = -1, aim = 0, fills = 1, pulse = 72;
        int64_t chargeAt = 0;
        int n = 0;
        int64_t at = -100000;
        std::string marks = std::string(kShots, '.');
        uint16_t clean = 0;
        int best = 0;
        std::vector<Throw> t = std::vector<Throw>(kShots);
        int say = -1;
        std::string words;
        int64_t sayAt = -100000, told = -100000;

        // n, at: balls we've seen leave their hand, and when the last did; t: how they were thrown (power 0: not seen)
        void fresh() {
            n = 0;
            at = -100000;
            marks.assign(kShots, '.');
            clean = 0;
            best = 0;
            told = -100000;
            for (auto& x : t)
                x.power = 0;
        }
    };

    struct Fly {
        int id, n;
        bool counts;
        Throw t;
        Ball b;
        int64_t from;
        bool told = false;
        std::vector<V3> path;
        int64_t pathAt = 0;
        int worth = 0, rings = 0, boards = 0, floors = 0;
        bool in = false;
    };

    // the ball that is shown once more at the end
    struct Again {
        int id = -1, n = 0, round = -1;
        Throw t;
        Ball b;
        double ms = 0;
        int len = 0;
        std::vector<V3> path;
        double pathAt = 0;
        bool in = false;
    };

    void fly(int id, int n, const Throw& t, int64_t now);
    bool shoot(int n, int power, int aim, int64_t now);
    bool ready(int64_t now) const;
    int64_t left(int64_t now) const;

    // ms since the game ended; past the replay for whoever skips it
    double ended(int64_t now) const { return skipped_ ? kReplayMs + 1 : (double)(kOverMs - left(now)); }

    void fresh();
    double beside(int id) const;
    V3 shown(const Fly& f, int64_t now) const;

    static uint16_t made(const Who& w) {
        uint16_t m = 0;
        for (int i = 0; i < kShots; i++)
            if (w.marks[(size_t)i] == '1')
                m |= (uint16_t)(1u << i);
        return m;
    }

    // in a row, up to the last that has come down
    int row(const Who& w) const {
        int k = 0;
        if (free_) {
            for (int i = 1; i <= kShots; i++) {
                const char c = w.marks[(size_t)((w.n + kLap - i) % kShots)];
                if (c == '.')
                    continue;
                if (c == '0')
                    break;
                k++;
            }
            return k;
        }
        for (int i = kShots - 1; i >= 0; i--) {
            const char c = w.marks[(size_t)i];
            if (c == '.')
                continue;
            if (c == '0')
                break;
            k++;
        }
        return k;
    }

    int live(const Who& w) const { return free_ ? 0 : Match::score(made(w)); }

    void hear(const Fly& f, int64_t now);

    void sound(Noise w, double loud, double side = 0, double pitch = 1) {
        if (sound_ && now_ - shownAt_ < 400)
            sound_->play(w, loud, side, pitch);
    }

    bool again(int64_t now, json& j);
    // the contest: whose dunk it is, how it looks, how it sounds
    void turn(gk::rt::Reader& r, int64_t now);
    void contest(int64_t now, json& j);
    void dunker(json& j, int id, double ms, bool made, int d);
    bool hushed(int id) const;
    void hearDunk(int64_t now);

    double runMs(int64_t now) const { return turn_.stage < 1 ? -1 : (double)(now - ran_); }

    // off_: when the run began, without the wait up at the ring
    int dunks_ = 0;
    Turn turn_;
    int64_t ran_ = 0, off_ = 0, turnAt_ = 0;
    double heardTo_ = -1, bounce_ = 0;
    int sentPick_ = -1, sentKeys_ = 0, shownCards_ = 0;

    struct Best {
        int points = 0, dunk = 0;
        bool made = false;
    };

    std::map<int, Dunker> card_;
    std::map<int, Best> best_;
    int pilotPick_ = -1;
    void keys(const Hits& h);
    int total(int id) const;

    // the free throws: the round, everybody's balls and points, our heart, what has just happened
    struct Hap {
        int n = 0;
        Tell what = kRoundOn;
        int a = 0, much = 0;
        int64_t at = 0;
    };

    struct Board {
        int stage = 0, round = 0, seed = 0;
        bool late = false;
        int64_t ends = 0;
        std::array<Liner, kSeats> who;
    };

    void board(gk::rt::Reader& r, int64_t now);
    void told(gk::rt::Reader& r, int64_t now);
    void line(int64_t now, json& j);
    void pulse(int64_t now);
    V3 stands(int id, int64_t now, double* k = nullptr) const;

    // the wind for our next ball
    bool throwing(int id) const {
        const Liner& w = board_.who[(size_t)(id & 3)];
        return phase_ == kGo && board_.stage == 1 && !board_.late && w.in && !w.out;
    }

    int puff() const { return throwing(me_) ? puffOf(board_.round, board_.seed, cast_) : 0; }

    // how many of this round's are in
    int where(int n) const { return free_ ? kLine : spotOf(phase_ == kWarm ? n % kShots : n); }

    static size_t slot(int n) { return (size_t)(n % kShots); }

    int inARow() const {
        int k = 0;
        auto i = who_.find(me_);
        for (int q = 0; i != who_.end() && q < cast_; q++)
            k += i->second.marks[slot((first_ + q) % kLap)] == '1';
        return k;
    }

    // cast_: how many of this round's balls we have thrown; first_: the number of the first of them
    bool free_ = false;
    Board board_, early_;
    int64_t earlyAt_ = 0, roundAt_ = -100000;
    std::vector<Hap> haps_;
    int hapN_ = 0, cast_ = 0, first_ = 0, sentShout_ = -1;
    Heart heart_;
    // whose colour, too
    std::string name_, refused_;
    gk::rt::RoomOptions::PlayerSend send_;
    int me_ = -1, look_ = -1, wish_ = -1;
    bool seated_ = false;
    bool asked_ = false, skipped_ = false;  // for the next game; the replay
    bool teams_ = false;
    std::map<int, Who> who_;

    int side(int id) const {
        auto i = who_.find(id);
        return !teams_ || i == who_.end() ? id : i->second.side;
    }

    int rv_ = 0;
    // ends_: in the host's time
    gk::rt::Timeline line_;
    int phase_ = -1, round_ = 0, seconds_ = 60;
    int64_t ends_ = 0;
    std::vector<Fly> air_;
    int charge_ = -1, aim_ = 0;
    int64_t saidAt_ = 0, now_ = 0, pilotAt_ = 0;
    double pilotTo_ = 0;
    uint32_t rnd_ = 12345;
    int64_t netAt_ = -100000, ringAt_ = -100000, shownAt_ = -100000, spokeAt_ = -100000;
    double ringHard_ = 0;
    std::shared_ptr<Sound> sound_;
    int court_ = 0, told_ = -1, beeped_ = -1, sayN_ = -1;
    bool could_ = false;
    Again again_;
    int64_t phaseAt_ = 0;
    std::vector<std::pair<int64_t, json>> feed_, news_;
    int feedN_ = 0, newsN_ = 0;
};

std::shared_ptr<Sound> speakers();  // as AROUND_THE_WORLD_SOUND says
gk::rt::RoomOptions room(const std::string& dir, gk::rt::Discovery::Call libp2p, std::shared_ptr<Sound> sound);
}  // namespace atw
