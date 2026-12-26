#include "play.h"
#include "drawn.h"
#include <cstdlib>

using namespace gk::rt;

namespace atw {
namespace {
uint8_t small(int v, int by) { return (uint8_t)(std::clamp(v / by, -120, 120) + 128); }
}  // namespace

// ---- the host
// Messages from the host:
//   W  welcome: the player's id           N  not let in: why
//   R  who is here and how they look      S  ten times a second: phase, clock, everybody's count
//   B  a ball: who, round, which, power, aim
//   T  chat                               E  something called out
//   D  the contest: whose turn, how far on, the keys so far, the judges, everybody's scores
//   F  the free throws: round, clock, wind, everybody's balls and points
//   X  the free throws: something has just happened
// Messages from a player:
//   H  hello                              L  how they look
//   C  the bar                            G  the side they want
//   B  a ball                             P  a dunk        K  its keys
//   Q  a shout                            A  on to the next game
//   T, E  as above

Host::Host(uint32_t seed, int bots, int seconds, RoomOptions::HostSend s, int court, int level, int dunks, bool line,
           bool teams)
    : m_(seed, bots, seconds, level, dunks, line, teams), send_(std::move(s)),
      court_(std::clamp(court, 0, kPlaces - 1)) {
    m_.released = [this](int id, int n, const Throw& t) {
        Writer w;
        w.u8('B')
            .u8((uint8_t)id)
            .u8((uint8_t)m_.round())
            .u8((uint8_t)n)
            .u16((uint16_t)(t.power | (t.puff + 4) << 10))
            .u16((uint16_t)(t.aim + kAimMost));
        for (auto& [p, seat] : seats_)
            if (seat != id)
                send_(p, w.b, true);
    };
    m_.contest().changed = [this] { turnDue_ = true; };
    m_.throws().changed = [this] { boardDue_ = true; };
    m_.throws().tell = [this](Tell what, int a, int n) {
        Writer w;
        w.u8('X').u8(what).u8((uint8_t)a).u8((uint8_t)n);
        all(w.b, true);
    };
}

void Host::message(int peer, const uint8_t* p, size_t n, bool, int64_t now) {
    Reader r(p, n);
    const uint8_t t = r.u8();
    if (t == 'H') {
        const uint8_t proto = r.u8();
        const std::string name = cleanText(r.str(20), 20);
        if (!r.ok || seats_.count(peer))
            return;
        const int id =
            proto == kPlayProto ? m_.join(name == "Player" ? "" : name) : -1;  // "Player": Room's word for no name
        if (id < 0) {
            Writer w;
            w.u8('N').str(proto == kPlayProto ? "the game is full" : "this game runs another version of MixNet Hoops",
                          100);
            send_(peer, w.b, true);
            return;
        }
        seats_[peer] = id;
        Writer w;
        w.u8('W').u8((uint8_t)id);
        send_(peer, w.b, true);
        rosterAt_ = 0;
        return;
    }
    auto it = seats_.find(peer);
    if (it == seats_.end())
        return;
    const int id = it->second;
    if (t == 'C') {
        const int c = r.u8(), a = r.u8(), pulse = r.u8();
        if (r.ok) {
            m_.at(id).pulse = std::clamp(pulse, 40, 200);
            m_.at(id).charge = c > 200 ? -1 : c * 5;
            m_.at(id).aim = (a - 128) * 12;
        }
    } else if (t == 'B') {
        const int round = r.u8(), k = r.u8(), power = r.u16(), aim = (int)r.u16() - kAimMost;
        const uint32_t left = r.u32();
        if (r.ok && left < 200000) {
            m_.at(id).charge = -1;
            m_.shoot(id, round, k, power, aim, left, now);
        }
    } else if (t == 'Q') {
        m_.shout(id, now);
    } else if (t == 'A') {
        m_.again(id);
    } else if (t == 'P') {
        const int no = r.u8(), d = r.u8();
        if (r.ok)
            m_.contest().pick(id, no, d, now);
    } else if (t == 'K') {
        const int no = r.u8(), k = r.u8();
        if (k > kMostKeys)
            return;
        Hits h;
        for (int i = 0; i < k; i++)
            h.push_back((int)r.u16() - 1000);
        for (int& x : h)
            if (std::abs(x) > kClose)
                x = kMissed;
        if (r.ok)
            m_.contest().keys(id, no, h, now);
    } else if (t == 'L') {
        const int look = r.u8();
        if (!r.ok || look >= kLooks || m_.at(id).look == look)
            return;
        const bool first = !m_.at(id).chose;
        m_.dress(id, look);
        rosterAt_ = first ? 0 : std::min(rosterAt_, now - 1500);
    }  // twice a second is enough
    else if (t == 'G') {
        const int k = r.u8();
        if (r.ok && k < 2) {
            m_.at(id).wish = k;
            rosterAt_ = std::min(rosterAt_, now - 1500);
        }
    } else if (t == 'E') {
        const int what = r.u8();
        if (!r.ok || what >= kSayings || now - m_.at(id).spoke < 900)
            return;
        m_.at(id).spoke = now;
        Writer w;
        w.u8('E').u8((uint8_t)id).u8((uint8_t)what);
        all(w.b, true);
    } else if (t == 'T') {
        const std::string x = cleanText(r.str(120), 120);
        if (now - saidAt_ > 5000) {
            saidAt_ = now;
            said_.clear();
        }
        if (!r.ok || x.empty() || ++said_[peer] > 6)
            return;
        Writer w;
        w.u8('T').u8((uint8_t)id).str(x, 120);
        all(w.b, true);
    }
}

void Host::gone(int peer) {
    auto it = seats_.find(peer);
    if (it == seats_.end())
        return;
    m_.leave(it->second);
    seats_.erase(it);
    rosterAt_ = 0;
}

// 40 bytes at most
std::string Host::info() const {
    static const char* const kNames[kPlaces] = {"Street", "Arena", "Beach", "Neon", "Inferno"};
    const char* on = m_.phase() == kWarm                         ? "waiting"
                     : m_.phase() == kGo || m_.phase() == kCount ? "playing"
                                                                 : "starting";
    return std::string(m_.line()    ? "Free throws"
                       : m_.dunks() ? "Dunks"
                                    : "Shots") +
           (m_.teams() ? " 2v2 · " : " · ") + kNames[court_] + " · " +
           (m_.line() || m_.dunks() ? "" : std::to_string(m_.seconds()) + " s · ") + on;
}

void Host::roster() {
    Writer w;
    w.u8('R')
        .u8((uint8_t)m_.seconds())
        .u8((uint8_t)court_)
        .u8((uint8_t)((m_.line() ? 9 : m_.dunks()) | (m_.teams() ? 64 : 0)))
        .u8((uint8_t)m_.count());
    for (int i = 0; i < kSeats; i++)
        if (const Shooter& d = m_.at(i); d.used)
            w.u8((uint8_t)(i | d.look << 4 | (m_.teams() ? m_.side(i) << 6 : 0) | (d.bot ? 128 : 0)))
                .u8((uint8_t)d.points)
                .u16((uint16_t)d.wins)
                .u16((uint16_t)std::min(9999, d.ping))
                .u8((uint8_t)d.place)
                .str(d.name, 20);
    all(w.b, true);
}

void Host::snapshot(int64_t now) {
    Writer w;
    w.u8('S')
        .u32((uint32_t)now)
        .u8((uint8_t)m_.phase())
        .u8((uint8_t)m_.round())
        .u32((uint32_t)(int32_t)std::max<int64_t>(-5000, m_.left(now)))
        .u8((uint8_t)m_.count());
    for (int i = 0; i < kSeats; i++)
        if (const Shooter& d = m_.at(i); d.used)
            w.u8((uint8_t)(i | (d.playing ? 16 : 0) | (d.more ? 32 : 0)))
                .u8((uint8_t)d.shots)
                .u16(d.made)
                .u8(d.charge < 0 ? 255 : (uint8_t)std::min(200, d.charge / 5))
                .u8(small(d.aim, 12))
                .u8((uint8_t)d.pulse);
    all(w.b, false);
}

void Host::turn(int64_t now) {
    const Contest& c = m_.contest();
    const Turn& t = c.turn();
    Writer w;
    w.u8('D')
        .u8((uint8_t)t.no)
        .u8(c.done() || t.id < 0 ? 255 : (uint8_t)t.id)
        .u8((uint8_t)t.stage)
        .u8((uint8_t)t.dunk)
        .u8(t.seed)
        .u8(t.again)
        .u16((uint16_t)std::clamp<int64_t>(now - t.at + kLeadMs, 0, 60000))
        .u32((uint32_t)t.ends)
        .u8((uint8_t)t.hits.size());
    for (int h : t.hits)
        w.u16((uint16_t)(h + 1000));
    w.u8(t.v.made);
    for (int x : t.v.cards)
        w.u8((uint8_t)x);
    for (int i = 0; i < kSeats; i++) {
        const Dunker& d = c.of(i);
        w.u8((uint8_t)d.did).u8((uint8_t)d.scores.size());
        for (int s : d.scores)
            w.u8((uint8_t)s);
    }
    all(w.b, true);
}

void Host::board() {
    const FreeThrows& f = m_.throws();
    Writer w;
    w.u8('F').u8((uint8_t)f.stage()).u8((uint8_t)f.round()).u8((uint8_t)f.seed()).u8(f.late()).u32((uint32_t)f.ends());
    for (int i = 0; i < kSeats; i++) {
        const Liner& x = f.of(i);
        w.u8((uint8_t)(x.in | x.out << 1))
            .u8((uint8_t)std::min(255, x.points))
            .u8((uint8_t)x.got)
            .u8((uint8_t)(x.thrown | x.landed << 4))
            .u8((uint8_t)(x.made | x.swish << 4))
            .u8((uint8_t)(x.perfect | x.shouts << 4))
            .u8((uint8_t)x.clean)
            .u8((uint8_t)x.total);
    }
    all(w.b, true);
}

void Host::poll(int64_t now) {
    // twelve a second: only the bar and the clock are in it
    beat_.run(now, 250, [&](int64_t t) {
        m_.step(t);
        if (beat_.steps() % 5 == 0)
            snapshot(t);
    });
    const int is = m_.phase() * 100 + m_.count();
    if (is != was_ || now - rosterAt_ > 2000) {
        was_ = is;
        rosterAt_ = now;
        roster();
        snapshot(now);
        turnDue_ |= m_.dunks() > 0;
        boardDue_ |= m_.line();
    }
    if (boardDue_ && m_.line()) {
        boardDue_ = false;
        board();
    }
    if (turnDue_ && m_.dunks()) {
        turnDue_ = false;
        turn(now);
    }
}

// ---- a player

void Player::hello() {
    Writer w;
    w.u8('H').u8(kPlayProto).str(name_, 20);
    send_(w.b, true);
}

void Player::chat(const std::string& t) {
    const std::string x = cleanText(t, 120);
    if (x.empty())
        return;
    Writer w;
    w.u8('T').str(x, 120);
    send_(w.b, true);
}

// a round of free throws brings its own clock: 'S' may still be the last one's
int64_t Player::left(int64_t now) const {
    return (free_ && phase_ == kGo && board_.ends ? board_.ends : ends_) - (int64_t)line_.host(now);
}

void Player::fresh() {
    air_.clear();
    for (auto& [i, w] : who_)
        w.fresh();
}

void Player::message(const uint8_t* p, size_t n, bool, int64_t now) {
    Reader r(p, n);
    const uint8_t t = r.u8();
    auto say = [&](json j) {
        j["n"] = ++feedN_;
        feed_.push_back({now, j});
        if (feed_.size() > 8)
            feed_.erase(feed_.begin());
    };
    if (t == 'W') {
        const int id = r.u8();
        if (r.ok && id < kSeats)
            me_ = id;
        return;
    }
    if (t == 'N') {
        refused_ = cleanText(r.str(100), 100);
        if (refused_.empty())
            refused_ = "refused";
        return;
    }
    // over their head (ui/qml/Main.qml)
    if (t == 'T') {
        const int id = r.u8();
        const std::string x = cleanText(r.str(120), 120);
        if (r.ok && !x.empty() && who_.count(id)) {
            Who& w = who_[id];
            say({{"chat", x}, {"by", w.name}, {"byC", side(id)}});
            w.words = x;
            w.say = -1;
            w.sayAt = now;
            if (id != me_)
                sound(kPop, 0.8, 0.3, 1.1);
        }
        return;
    }
    if (t == 'B') {
        const int id = r.u8(), round = r.u8(), k = r.u8();
        Throw q;
        const uint16_t pw = r.u16();
        q.puff = (int8_t)std::clamp((pw >> 10 & 7) - 4, -3, 3);
        q.power = std::min<uint16_t>(1000, pw & 1023);
        q.aim = (int16_t)(std::clamp<int>(r.u16(), 0, 2 * kAimMost) - kAimMost);
        if (!r.ok || id == me_ || !who_.count(id) || k >= (free_ ? kLap : kShots) ||
            (phase_ >= 0 && round != (round_ & 255)))
            return;
        q.from = (uint8_t)where(k);
        fly(id, k, q, now);
        return;
    }
    if (t == 'E') {
        const int id = r.u8(), what = r.u8();
        if (r.ok && what < kSayings && who_.count(id)) {
            who_[id].say = what;
            who_[id].words.clear();
            who_[id].sayAt = now;
            if (id != me_)
                sound(kPop, 0.8, 0.3, 0.9 + 0.12 * what);
        }
        return;
    }
    if (t == 'D') {
        turn(r, now);
        return;
    }
    if (t == 'F') {
        board(r, now);
        return;
    }
    if (t == 'X') {
        told(r, now);
        return;
    }
    if (t == 'R') {
        const int sec = r.u8(), court = r.u8(), kind = r.u8(), dunks = kind & 15, k = r.u8();
        std::map<int, Who> v;
        if (k > kSeats)
            return;
        for (int i = 0; i < k; i++) {
            const uint8_t q = r.u8();
            const int id = q & 15;
            Who w;
            if (who_.count(id))
                w = who_[id];
            const std::string was = w.name;
            const bool wasBot = w.bot;
            w.bot = q & 128;
            w.look = q >> 4 & 3;
            w.side = q >> 6 & 1;
            w.points = r.u8();
            w.wins = r.u16();
            w.ping = r.u16();
            w.place = r.u8();
            w.name = cleanText(r.str(20), 20);
            if (!r.ok || id >= kSeats)
                return;
            if (was != w.name || wasBot != w.bot)
                w.fresh();
            v[id] = w;
        }
        if (!who_.empty()) {
            // a bot and a person without a name are called the same in one seat
            for (auto& [i, w] : v)
                if (i != me_ && (!who_.count(i) || who_[i].name != w.name || (who_[i].bot && !w.bot)))
                    say({{"join", w.name}, {"bot", w.bot}});
            for (auto& [i, w] : who_)
                if (!v.count(i) || v[i].name != w.name || (!w.bot && v[i].bot))
                    say({{"left", w.name}, {"bot", w.bot}});
        }
        who_ = v;
        seconds_ = sec;
        court_ = std::min(court, kPlaces - 1);
        free_ = dunks == 9;
        teams_ = kind & 64;
        dunks_ = free_ ? 0 : std::min(dunks, 4);
        rv_++;
        return;
    }
    if (t != 'S')
        return;
    const uint32_t at = r.u32();
    const int phase = r.u8(), round = r.u8();
    const int32_t left = (int32_t)r.u32();
    const int k = r.u8();
    if (!r.ok || k > kSeats || phase > kOver || std::abs((int64_t)left) > 200000 || !line_.fresh(at))
        return;

    struct Got {
        int id;
        bool playing, more;
        int shots;
        uint16_t made;
        int charge, aim, pulse;
    };

    std::vector<Got> g;
    for (int i = 0; i < k; i++) {
        const uint8_t q = r.u8();
        Got x;
        x.id = q & 15;
        x.playing = q & 16;
        x.more = q & 32;
        x.shots = r.u8();
        x.made = r.u16();
        const int c = r.u8();
        x.charge = c > 200 ? -1 : c * 5;
        x.aim = (r.u8() - 128) * 12;
        x.pulse = r.u8();
        if (!r.ok || x.id >= kSeats || x.shots > (free_ ? kLap : kShots))
            return;
        g.push_back(x);
    }
    line_.arrived(at, now);
    ends_ = (int64_t)at + left;
    if (phase != phase_ || round != (round_ & 255)) {
        if (phase == kGo || phase == kReady || phase == kWarm) {
            if (phase_ >= 0)
                fresh();
        }
        if (phase == kReady || phase == kWarm) {
            card_.clear();
            best_.clear();
            haps_.clear();
        }
        if (phase != kGo && phase != kOver) {
            board_ = Board();
            cast_ = 0;
        }
        if (phase == kGo && early_.round && now - earlyAt_ < 3000) {
            board_ = early_;
            roundAt_ = now;
        }
        early_ = Board();
        if (phase_ >= 0 && phase == kGo && !free_)
            sound(kGoHorn, 0.9);
        if (phase_ == kGo && phase == kCount)
            sound(kBuzzer, 0.9);
        phase_ = phase;
        round_ = round;
        phaseAt_ = now;
        beeped_ = -1;
        asked_ = skipped_ = false;
        rv_++;
    }
    for (auto& x : g)
        if (who_.count(x.id)) {
            // in a bot's place: on from its next ball
            Who& w = who_[x.id];
            w.playing = x.playing;
            w.more = x.more;
            w.shots = x.shots;
            w.made = x.made;
            if (x.id == me_ && !seated_) {
                seated_ = true;
                if (x.playing && phase_ == kGo) {
                    w.n = free_ ? x.shots % kLap : x.shots;
                    cast_ = board_.who[(size_t)me_].thrown;
                    first_ = (w.n + kLap - cast_) % kLap;
                }
            }
            if (x.id != me_) {
                w.fills = x.charge >= 0 && w.charge >= 0 && x.charge < w.charge ? -1 : 1;
                w.charge = x.charge;
                w.chargeAt = now;
                w.aim = x.aim;
                w.pulse = std::clamp(x.pulse, 40, 200);
            }
            // balls we never saw (we came late, or the news did): the host's word. At the end, all of them.
            if (free_) {
                const int d = (w.shots - w.n + kLap) % kLap;
                if (x.id != me_ && phase_ == kGo && d > 1 && d < kLap / 2)
                    w.n = w.shots - 1;
                continue;
            }
            if (phase_ >= kGo && w.playing)
                for (int i = 0; i < kShots; i++) {
                    const char is = i < w.shots ? (w.made >> i & 1 ? '1' : '0') : '.';
                    bool up = false;
                    for (auto& f : air_)
                        up |= f.id == x.id && f.n == i && !f.told;
                    if ((phase_ == kOver && w.marks[(size_t)i] != is) ||
                        (i + 2 <= w.shots && w.marks[(size_t)i] == '.' && !up)) {
                        w.marks[(size_t)i] = is;
                        rv_++;
                    }
                }
            if (phase_ >= kGo && x.id != me_ && w.n < w.shots - 1) {
                w.n = w.shots - 1;
            }
        }
}

void Player::fly(int id, int n, const Throw& t, int64_t now) {
    Fly f{id, n, phase_ == kGo || phase_ == kCount, t, thrown(t), now, false, {}, now};
    if (free_ && phase_ == kGo)
        f.worth = std::max(1, board_.round);
    air_.push_back(f);
    if (air_.size() > 24)
        air_.erase(air_.begin());
    Who& w = who_[id];
    w.n = free_ ? (n + 1) % kLap : n + 1;
    w.at = now;
    w.charge = -1;
    w.t[slot(n)] = t;
    w.t[slot(n)].power = std::max<uint16_t>(1, t.power);
    if (free_) {
        w.marks[slot(n)] = '.';
        w.clean &= (uint16_t)~(1u << slot(n));
    }
    sound(kThrow, id == me_ ? 0.9 : 0.35, id == me_ ? 0 : 0.35);
}

bool Player::ready(int64_t now) const {
    auto i = who_.find(me_);
    if (dunks_ || i == who_.end())
        return false;
    const Who& w = i->second;
    if (free_)
        return (phase_ == kWarm || (w.playing && throwing(me_) && cast_ < ballsOf(board_.round) && left(now) > 0)) &&
               now - w.at >= kReload;
    if (phase_ == kGo ? !w.playing || w.n >= kShots || left(now) <= 0 : phase_ != kWarm)
        return false;
    return w.n == 0 || now - w.at >= waitAfter(w.n - 1);
}

bool Player::shoot(int n, int power, int aim, int64_t now) {
    if (!ready(now))
        return false;
    Who& w = who_[me_];
    if (phase_ == kWarm && !free_ && w.n >= kShots)
        w.fresh();
    if (n != w.n)
        return false;
    Throw t;
    t.from = (uint8_t)where(n);
    t.puff = (int8_t)puff();
    t.power = (uint16_t)std::clamp(power, 0, 1000);
    t.aim = (int16_t)std::clamp(aim, -kAimMost, kAimMost);
    Writer m;
    m.u8('B')
        .u8((uint8_t)round_)
        .u8((uint8_t)n)
        .u16(t.power)
        .u16((uint16_t)(t.aim + kAimMost))
        .u32((uint32_t)std::max<int64_t>(1, left(now)));
    if (free_ && phase_ == kGo) {
        if (!cast_)
            first_ = n;
        cast_++;
        heart_.jolt(kThrowJolt);
    }
    fly(me_, n, t, now);
    send_(m.b, true);
    return true;
}

void Player::hands(const json& q) {
    if (q.contains("say") && q["say"].is_object()) {
        const int n = Room::num(q["say"], "n", -1, -1, 1 << 30), what = Room::num(q["say"], "what", 0, 0, kSayings - 1);
        if (n >= 0 && n != sayN_) {
            sayN_ = n;
            if (now_ - spokeAt_ > 1000) {
                spokeAt_ = now_;
                Writer w;
                w.u8('E').u8((uint8_t)what);
                send_(w.b, true);
                sound(kPop, 0.6);
            }
        }
    }
    if (dunks_ && turn_.id == me_) {
        if (q.contains("pick") && q["pick"].is_object() && turn_.stage == 0) {
            const int no = Room::num(q["pick"], "turn", -1, -1, 255),
                      d = Room::num(q["pick"], "dunk", -1, -1, kDunks - 1);
            if (no == turn_.no && d >= 0 && sentPick_ != no) {
                sentPick_ = no;
                Writer w;
                w.u8('P').u8((uint8_t)no).u8((uint8_t)d);
                send_(w.b, true);
            }
        }
        if (q.contains("keys") && q["keys"].is_object() && q["keys"].contains("off") && q["keys"]["off"].is_array() &&
            turn_.stage == 1 && Room::num(q["keys"], "turn", -1, -1, 255) == turn_.no) {
            Hits h;
            for (auto& x : q["keys"]["off"])
                if ((int)h.size() < dunk(turn_.dunk).keys)
                    h.push_back(x.is_number() ? (int)std::lround(std::clamp(x.get<double>(), -999., 999.)) : kMissed);
            keys(h);
        }
    }
    if (const int n = Room::num(q, "shout", -1, -1, 1 << 30); n >= 0 && n != sentShout_) {
        const bool can = sentShout_ >= 0;
        sentShout_ = n;
        if (can && throwing(me_) && board_.who[(size_t)me_].shouts > 0) {
            Writer w;
            w.u8('Q');
            send_(w.b, true);
        }
    }
    charge_ = Room::num(q, "charge", -1, -1, 1000);
    aim_ = Room::num(q, "aim", 0, -kAimMost, kAimMost);
    if (q.contains("shot") && q["shot"].is_object()) {
        const json& s = q["shot"];
        shoot(Room::num(s, "n", -1, -1, kLap), Room::num(s, "p", 0, 0, 1000), Room::num(s, "a", 0, -kAimMost, kAimMost),
              now_ ? now_ : steadyNow());
    }
}

void Player::poll(int64_t now) {
    now_ = now;
    if (me_ < 0)
        return;
    for (Fly& f : air_) {
        const int64_t to = (now - f.from) * kRate / 1000;
        int most = kRate;
        while (f.b.steps < to && most-- > 0) {
            step(f.b);
            hear(f, now);
            f.rings = f.b.rings;
            f.boards = f.b.boards;
            f.floors = f.b.floors;
            f.in = f.b.in;
        }
        if (now - f.pathAt >= 70) {
            f.pathAt = now;
            f.path.push_back(shown(f, now));
            if (f.path.size() > 22)
                f.path.erase(f.path.begin());
        }
        if (!f.told && f.b.settled()) {
            f.told = true;
            auto i = who_.find(f.id);
            if (i == who_.end())
                continue;
            Who& w = i->second;
            const int had = live(w), run = row(w);
            if (phase_ == kWarm || f.counts)
                w.marks[slot(f.n)] = f.b.in ? '1' : '0';
            if (f.b.in && !f.b.touched)
                w.clean |= (uint16_t)(1u << slot(f.n));
            rv_++;
            const int is = row(w), got = !free_ ? live(w) - had
                                         : !f.b.in || !f.worth
                                             ? 0
                                             : worthOf(f.worth) + (!f.b.touched && f.worth <= kRounds);
            w.best = std::max(w.best, is);
            if (f.b.in)
                w.told = now;
            const bool mine = f.id == me_, lit = f.b.in && is >= kHot && run < kHot, golden = !free_ && gold(f.n);
            if (free_ && mine && f.worth && !f.b.in)
                heart_.jolt(kMissJolt);
            if (free_ && mine && f.worth && f.worth <= kRounds && cast_ == kEach - 1 && inARow() == cast_)
                heart_.jolt(kLastJolt);
            const double by = mine ? 1 : 0.55;
            if (f.b.in) {
                if (golden)
                    sound(kGoldBell, by);
                if (lit)
                    sound(kFire, by);
                if (court_ == 1)
                    sound(lit || (golden && mine) ? kRoar : kCheer, 0.75 * by);
                else if ((lit && mine) || f.worth >= kRounds)
                    sound(kCheer, 0.4);
            } else if (court_ == 1 && (mine || run >= kHot))
                sound(kOoh, run >= kHot ? 0.9 : 0.55);
            const Zone& z = zone(f.t.from);
            const char* why = f.b.in                     ? (f.b.touched ? "" : "Swish!")
                              : f.t.power < z.lo         ? "Short"
                              : f.t.power > z.hi         ? "Long"
                              : f.t.aim < lean(f.t.puff) ? "Left"
                                                         : "Right";
            news_.push_back({now, {++newsN_, f.id, f.n, f.b.in, why, got, golden, is, lit}});
            if (news_.size() > 12)
                news_.erase(news_.begin());
        }
    }
    if (dunks_)
        hearDunk(now);
    if (free_)
        pulse(now);
    if (phase_ == kReady || (phase_ == kGo && !dunks_ && (!free_ || (board_.stage == 1 && !board_.late)) &&
                             left(now) <= (free_ ? 5000 : 10000))) {
        const int s = (int)((left(now) + 999) / 1000);
        if (s != beeped_) {
            beeped_ = s;
            if (s > 0 && phase_ == kReady && s <= 3)
                sound(kBeep, 0.8);
            else if (s > 0 && phase_ == kGo)
                sound(kLast10, 0.9, 0, s <= 3 ? 1.3 : 1);
        }
    }
    const bool can = ready(now);
    if (can && !could_ && phase_ == kGo)
        sound(kTake, 0.5, -0.4);
    could_ = can;
    air_.erase(std::remove_if(air_.begin(), air_.end(),
                              [&](const Fly& f) {
                                  return (now - f.from > 3600 && f.told) || (phase_ == kOver && again_.id >= 0);
                              }),
               air_.end());
    if (now - saidAt_ >= (charge_ >= 0 ? 80 : 400)) {
        saidAt_ = now;
        Writer w;
        w.u8('C')
            .u8(charge_ < 0 ? 255 : (uint8_t)(charge_ / 5))
            .u8(small(aim_, 12))
            .u8((uint8_t)std::clamp((int)std::lround(heart_.bpm), 40, 200));
        send_(w.b, false);
    }
}

// What a ball has just met, from where it is on our screen. The others' balls are softer than ours.
void Player::hear(const Fly& f, int64_t now) {
    const Ball& b = f.b;
    const double by = f.id == me_ ? 1 : 0.5, hard = std::clamp(b.hard / 6, 0., 1.),
                 side = std::clamp((b.p.x * spot(f.t.from).z - b.p.z * spot(f.t.from).x) / 7 / 5, -1., 1.),
                 off = 0.94 + 0.04 * (f.n % 4);
    if (b.rings > f.rings) {
        if (b.hard > 0.7)
            sound(kRim, by * (0.25 + 0.75 * hard), side, off);
        if (now - ringAt_ > 60) {
            ringAt_ = now;
            ringHard_ = hard;
        }
    }
    if (b.boards > f.boards) {
        sound(kBoard, by * (0.3 + 0.7 * hard), side, off);
        if (now - ringAt_ > 60) {
            ringAt_ = now;
            ringHard_ = hard * 0.6;
        }
    }
    if (b.floors > f.floors && b.hard > 0.9)
        sound(kBounce, by * std::clamp(b.hard / 7, 0.05, 1.), side, off);
    if (b.in && !f.in) {
        netAt_ = now;
        sound(b.touched ? kDrop : kSwish, by * 1.1, 0, off);
    }
}

// The end, once more and slowly: the last ball the winner put in. True while it is on.
constexpr int kAim = 700;  // ms before the ball leaves

bool Player::again(int64_t now, json& j) {
    if (dunks_)
        return false;
    if (phase_ != kOver) {
        again_ = Again();
        return false;
    }
    const double t = ended(now);
    if (t > kReplayMs || t < 0) {
        if (again_.id >= 0 && again_.ms >= 0) {
            again_.ms = -1;
            sound(kWin, who_.count(me_) && who_[me_].place == 1 ? 1 : 0.5);
        }
        return false;
    }
    if (again_.round != round_) {
        // the result is still on its way
        int best = -1, n = -1;
        for (auto& [i, w] : who_)
            if (w.place == 1 && w.playing)
                best = i;
        if (best < 0)
            return t < 600;
        Who& w = who_[best];
        if (free_) {
            for (int i = kShots; i > 0; i--) {
                const int k = (w.n + kLap - i) % kLap;
                if (w.marks[slot(k)] == '1' && w.t[slot(k)].power)
                    n = k;
            }
        } else
            for (int i = 0; i < kShots; i++)
                if (w.marks[(size_t)i] == '1' && w.t[(size_t)i].power)
                    n = i;
        again_ = Again();
        again_.round = round_;
        if (n < 0)
            return false;
        again_.id = best;
        again_.n = n;
        again_.t = w.t[slot(n)];
        again_.b = thrown(again_.t);
        again_.len = judge(again_.t).ms;
        again_.path.clear();
    }
    if (again_.id < 0 || !who_.count(again_.id))
        return false;
    // at 0.75 of its speed to begin with, 0.24 around the ring, a little past it, all within kReplayMs
    const double L = again_.len, slow = L - 620, a = slow / 0.75, rest = kReplayMs - 250 - kAim - a,
                 rate = std::clamp((L + 160 - slow) / std::max(400., rest), 0.12, 0.75), s = t - kAim,
                 ms = s < 0   ? s
                      : s < a ? s * 0.75
                              : slow + (s - a) * rate;
    Ball& b = again_.b;
    const int to = (int)(std::max(0., ms) * kRate / 1000);
    const Spot& p = spot(again_.t.from);
    const double d = std::hypot(p.x, p.z);
    while (b.steps < to) {
        const int r = b.rings, o = b.boards;
        step(b);
        if (b.rings > r && b.hard > 0.5) {
            sound(kRim, 0.7, 0, 0.7);
            ringAt_ = now;
            ringHard_ = 0.5;
        }
        if (b.boards > o)
            sound(kBoard, 0.7, 0, 0.7);
        if (b.in && !again_.in) {
            again_.in = true;
            netAt_ = now;
            sound(b.touched ? kDrop : kSwish, 1.2, 0, 0.62);
            if (court_ == 1)
                sound(kRoar, 0.8);
        }
        if (b.steps % 34 == 0) {
            again_.path.push_back(b.p);
            if (again_.path.size() > 24)
                again_.path.erase(again_.path.begin());
        }
    }
    again_.ms = std::max(0., ms);
    const bool gone = ms >= 0;
    const int c = gone ? -1 : (int)(again_.t.power * std::clamp(1 + ms / kAim * 1.0, 0., 1.));
    j["who"] = json::array(
        {{again_.id, r3(p.x), r3(p.z), c, again_.t.aim, gone ? (int)ms : 99999, 1, !gone, again_.n + 1, 0, 0}});
    json path = json::array();
    for (const V3& q : again_.path) {
        path.push_back(r3(q.x));
        path.push_back(r3(q.y));
        path.push_back(r3(q.z));
    }
    j["balls"] = json::array();
    j["paths"] = json::array();
    const double more = std::clamp(ms / 1000 - (double)b.steps / kRate, 0., 1. / kRate);
    if (gone) {
        j["balls"].push_back({again_.id, r3(b.p.x + b.v.x * more), r3(b.p.y + b.v.y * more), r3(b.p.z + b.v.z * more),
                              r3(b.turn), r3(p.z / d), r3(-p.x / d), 1, b.in, false, !free_ && gold(again_.n), false,
                              false});
        j["paths"].push_back(path);
    }
    j["replay"] = {{"id", again_.id},
                   {"n", again_.n},
                   {"k", r3(t / kReplayMs)},
                   {"fly", r3(std::clamp(ms / L, 0., 1.2))},
                   {"clean", !b.touched},
                   {"x", r3(p.x)},
                   {"z", r3(p.z)}};
    return true;
}

// Several people at one spot stand next to each other on our screen, us in the middle: how far along the line somebody
// stands. Their ball leaves from there too, and is where it really is well before it gets to the ring.
double Player::beside(int id) const {
    if (id == me_)
        return 0;
    int k = 0;
    for (auto& [i, w] : who_) {
        if (i == id)
            break;
        k += i != me_;
    }
    return (k % 2 ? -1 : 1) * (k / 2 + 1) * 1.05;
}

V3 Player::shown(const Fly& f, int64_t now) const {
    const double k = std::clamp(1 - (double)(now - f.from) / 900, 0., 1.), o = beside(f.id) * k * k * (3 - 2 * k);
    const Spot& s = spot(f.t.from);
    const double d = std::hypot(s.x, s.z);
    return {f.b.p.x + o * s.z / d, f.b.p.y, f.b.p.z - o * s.x / d};
}

void Player::pilot(int64_t now) {  // for tests: shoots by itself, about as well as pilotLoose says
    now_ = now;
    auto rnd = [&] {
        rnd_ ^= rnd_ << 13;
        rnd_ ^= rnd_ >> 17;
        rnd_ ^= rnd_ << 5;
        return (double)(rnd_ % 10000) / 10000;
    };
    if (dunks_) {
        if (turn_.id != me_ || (phase_ != kGo && phase_ != kWarm))
            return;
        if (turn_.stage == 0) {
            if (now - turnAt_ > 900 && sentPick_ != turn_.no) {
                sentPick_ = turn_.no;
                const int did = card_.count(me_) ? card_[me_].did : 0;
                int d = (int)(rnd() * kDunks) % kDunks;
                for (int i = 0; i < 3 && (did >> d & 1); i++)
                    d = (d + 1) % kDunks;
                Writer w;
                w.u8('P').u8((uint8_t)turn_.no).u8((uint8_t)d);
                send_(w.b, true);
            }
            return;
        }
        const Dunk& k = dunk(turn_.dunk);
        const size_t i = turn_.hits.size();
        if (turn_.stage != 1 || (int)i >= k.keys)
            return;
        if (pilotPick_ != (int)i) {
            pilotPick_ = (int)i;
            double s = 0;
            for (int q = 0; q < 12; q++)
                s += rnd();
            pilotTo_ = std::clamp((s - 6) * pilotLoose, -140., 140.);
        }
        if ((double)(now - off_) >= k.at[i] + pilotTo_) {
            Hits h = turn_.hits;
            h.push_back((int)pilotTo_);
            keys(h);
        }
        return;
    }
    if (!ready(now)) {
        charge_ = -1;
        pilotAt_ = 0;
        return;
    }
    const int n = free_ ? who_[me_].n : who_[me_].n % kShots;
    if (!pilotAt_) {
        pilotAt_ = now + 100 + (int64_t)(rnd() * 300);
        double s = 0;
        for (int i = 0; i < 12; i++)
            s += rnd();
        pilotTo_ = zone(where(n)).best + (s - 6) * pilotLoose;
    }
    charge_ = now < pilotAt_ ? -1 : (int)std::min<int64_t>(1000, now - pilotAt_);
    if (charge_ >= pilotTo_) {
        shoot(n, charge_, lean(puff()) + (int)heart_.knock(now), now);
        charge_ = -1;
        pilotAt_ = 0;
    }
}

// The answer to a frame:
//   phase, left, round, seconds, court
//   me        {id, n, spot, can, wait, playing, lo, hi, cleanLo, cleanHi}
//   who       [[id, x, z, charge, aim, ms since the last ball, on the way 0-1, has a ball, balls thrown, in a row,
//             ms since a basket or -1 a miss], …], this player first
//   balls     [[id, x, y, z, turn, axis x, axis z, seen 0-1, in, landed, gold, burning, 0], …]
//   paths     [[x, y, z, …], …], one for each ball
//   marks     {id: "10…"}
//   swing     seconds since a ball went in (the net)
//   shake     [seconds since a ball knocked on the ring or the board, how hard 0-1]
//   news      [[number, id, ball, in, why, points, gold, in a row, just caught fire], …]
//   says      [[id, what was called out or -1, ms since, what was written, ms it stays], …]
//   tally     {id: [in, clean, longest row, gold ones]}
//   replay    {id, n, k 0-1, fly, clean, x, z}: while it is on, "who" and "balls" show it
//   contest, poses, flier: see play_dunk.cpp. free: see play_free.cpp
//   ended     the game is over, and so is the replay
//   next      while it is: {asked: we want the next game, waits: [who doesn't yet], left: ms, -1 when only we decide}
//   rv, roster, feed, late, interp, pause: what RtShell reads. It never pauses: the view has its own end of a game
json Player::frame(int64_t now, const json& q) {
    if (sound_ && me_ >= 0) {
        sound_->place(court_, Room::num(q, "volume", 0, 0, 100) / 100.0);
    }
    shownAt_ = now;
    if (const int look = Room::num(q, "look", -1, -1, kLooks - 1); look >= 0 && me_ >= 0 && look != look_) {
        look_ = look;
        Writer w;
        w.u8('L').u8((uint8_t)look);
        send_(w.b, true);
    }
    if (const int k = Room::num(q, "side", -1, -1, 1); teams_ && k >= 0 && me_ >= 0 && k != wish_) {
        wish_ = k;
        Writer w;
        w.u8('G').u8((uint8_t)k);
        send_(w.b, true);
    }
    if (phase_ == kOver) {
        skipped_ |= Room::num(q, "skip", -1, -1, 1 << 30) == round_;
        if (!asked_ && Room::num(q, "again", -1, -1, 1 << 30) == round_) {
            asked_ = true;
            Writer w;
            w.u8('A');
            send_(w.b, true);
        }
    }
    json j;
    j["teams"] = teams_;
    j["phase"] = free_ && phase_ == kGo && !board_.round ? kReady : phase_;
    const int64_t l = left(now);
    j["left"] = phase_ == kCount ? 0 : std::max<int64_t>(0, l);
    j["round"] = round_;
    j["seconds"] = seconds_;
    j["pause"] = false;
    j["ended"] = phase_ == kOver;
    json people = json::array(), balls = json::array(), paths = json::array(), marks = json::object();
    auto person = [&](int id, const Who& w) {
        const bool on = phase_ == kWarm || ((phase_ == kGo || phase_ == kCount) && w.playing);
        double k = 1;
        const V3 p = stands(id, now, &k);
        const double since = (double)(now - w.at);
        // (a bar moves by one a ms: between two pieces of news, too)
        const int charge =
            id == me_      ? charge_
            : w.charge < 0 ? -1
                           : std::clamp(w.charge + w.fills * (int)std::min<int64_t>(120, now - w.chargeAt), 0, 1000);
        const Liner& l = board_.who[(size_t)id];
        const bool up =
            !free_ || phase_ != kGo ||
            (l.in && !l.out &&
             (board_.stage == 0 || (board_.stage == 1 && (id == me_ ? cast_ : l.thrown) < ballsOf(board_.round))));
        const bool has = on ? up && (free_ || phase_ == kWarm || w.n < kShots) &&
                                  ((w.n == 0 && !free_) || since >= (k >= 1 ? kReload - 350 : 480))
                            : phase_ == kReady;
        people.push_back({id, r3(p.x), r3(p.z), charge, id == me_ ? aim_ : w.aim, (int)std::min(since, 99999.), r3(k),
                          has, w.n, row(w), (int)std::min(99999., (double)(now - w.told))});
    };
    if (who_.count(me_))
        person(me_, who_[me_]);
    for (auto& [id, w] : who_)
        if (id != me_)
            person(id, w);
    for (auto& [id, w] : who_)
        marks[std::to_string(id)] = w.marks;
    for (int own = 1; own >= 0; own--)
        for (const Fly& f : air_)
            if ((f.id == me_) == (bool)own) {
                const double age = (double)(now - f.from), seen = std::clamp((3600 - age) / 400, 0., 1.);
                if (seen <= 0)
                    continue;
                const double more = std::clamp((age - (double)f.b.steps * 1000 / kRate) / 1000, 0., 0.02),
                             d = std::hypot(spot(f.t.from).x, spot(f.t.from).z);
                const Spot& s = spot(f.t.from);
                const V3 at = shown(f, now);
                balls.push_back({f.id, r3(at.x + f.b.v.x * more), r3(std::max(kBall, at.y + f.b.v.y * more)),
                                 r3(at.z + f.b.v.z * more), r3(f.b.turn), r3(s.z / d), r3(-s.x / d), r3(seen), f.b.in,
                                 f.told, !free_ && gold(f.n), who_.count(f.id) && row(who_[f.id]) >= kHot && !f.told,
                                 false});
                json path = json::array();
                if (!f.told)
                    for (const V3& p : f.path) {
                        path.push_back(r3(p.x));
                        path.push_back(r3(p.y));
                        path.push_back(r3(p.z));
                    }
                paths.push_back(path);
            }
    const Who none;
    const Who& w = who_.count(me_) ? who_[me_] : none;
    const int n = free_ ? w.n : phase_ == kWarm ? w.n % kShots : std::min(w.n, kShots - 1);
    const Zone& z = zone(where(n));
    const int64_t wait = free_ ? std::max<int64_t>(0, kReload - (now - w.at))
                         : w.n ? std::max<int64_t>(0, waitAfter(w.n - 1) - (now - w.at))
                               : 0;
    j["me"] = {{"id", me_},           {"n", phase_ == kWarm && !free_ ? w.n % kShots : w.n},
               {"spot", where(n)},    {"can", ready(now)},
               {"wait", wait},        {"playing", w.playing},
               {"row", row(w)},       {"lo", z.lo},
               {"hi", z.hi},          {"cleanLo", z.cleanLo},
               {"cleanHi", z.cleanHi}};
    j["who"] = people;
    j["balls"] = balls;
    j["paths"] = paths;
    j["marks"] = marks;
    j["swing"] = r3(std::min(99., (double)(now - netAt_) / 1000));
    j["shake"] = {r3(std::min(99., (double)(now - ringAt_) / 1000)), r3(ringHard_)};
    j["court"] = court_;
    json says = json::array(), tally = json::object();
    for (auto& [id, x] : who_) {
        const int64_t said = now - x.sayAt, stays = x.words.empty() ? 2600 : 3200 + 55 * (int64_t)x.words.size();
        if (said < stays)
            says.push_back({id, x.say, said, x.words, stays});
        int in = 0, clean = 0, golds = 0;
        for (int i = 0; i < kShots; i++)
            if (x.marks[(size_t)i] == '1') {
                in++;
                clean += x.clean >> i & 1;
                golds += !free_ && gold(i);
            }
        tally[std::to_string(id)] = {in, clean, x.best, golds};
    }
    j["says"] = says;
    j["tally"] = tally;
    if (free_)
        line(now, j);
    if (dunks_)
        contest(now, j);
    else if (again(now, j))
        j["ended"] = false;
    if (j["ended"] == true) {
        json waits = json::array();
        int people = 0;
        for (auto& [id, x] : who_) {
            people += !x.bot;
            if (!x.bot && !x.more && !(id == me_ && asked_))
                waits.push_back(id);
        }
        j["next"] = {{"asked", asked_}, {"waits", waits}, {"left", people > 1 ? std::max<int64_t>(0, l) : -1}};
    }
    json nw = json::array();
    for (auto& [at, x] : news_)
        if (now - at < 2500)
            nw.push_back(x);
    j["news"] = nw;
    j["late"] = line_.silence(now);
    j["interp"] = (int)line_.behind();
    j["rv"] = rv_;
    json fd = json::array();
    for (auto& [at, x] : feed_)
        if (now - at < 7000)
            fd.push_back(x);
    j["feed"] = fd;
    if (Room::num(q, "rv", -1, -1, 1 << 30) != rv_) {
        json v = json::array();
        const bool end = phase_ == kOver;
        for (auto& [i, x] : who_)
            v.push_back({{"id", i},
                         {"name", x.name},
                         {"color", side(i)},
                         {"side", teams_ ? x.side : -1},
                         {"look", x.look},
                         {"bot", x.bot},
                         {"score", free_    ? (end ? x.points : board_.who[(size_t)i].points)
                                   : dunks_ ? (end && !card_.count(i) ? x.points : total(i))
                                   : end    ? x.points
                                            : live(x)},
                         {"deaths", x.wins},
                         {"place", x.place ? x.place : 9},
                         {"ping", x.ping},
                         {"me", i == me_},
                         {"playing", x.playing}});
        // we won, whichever of the two had more
        std::stable_sort(v.begin(), v.end(), [&](const json& a, const json& b) {
            return end && a["place"] != b["place"] ? a["place"] < b["place"] : a["score"] > b["score"];
        });
        if (teams_ && end && v.size() > 1 && v[1]["me"] == true && v[1]["side"] == v[0]["side"])
            std::swap(v[0], v[1]);
        j["roster"] = v;
    }
    return j;
}

json Player::log() const {
    auto i = who_.find(me_);
    json m = json::object();
    for (auto& [id, w] : who_)
        m[w.name] = w.marks;
    if (free_) {
        m = json::object();
        for (auto& [id, w] : who_) {
            const Liner& x = board_.who[(size_t)id];
            m[w.name] = {x.points, x.total, x.clean};
        }
    }
    if (dunks_) {
        m = json::object();
        for (auto& [id, w] : who_)
            m[w.name] = card_.count(id) ? json(card_.at(id).scores) : json::array();
    }
    return {{"phase", phase_},
            {"round", round_},
            {"n", i == who_.end() ? 0 : i->second.n},
            {"marks", m},
            {"points", i == who_.end() ? 0 : i->second.points}};
}

std::shared_ptr<Sound> speakers() {
    // 0: none, silent: all but heard
    const char* how = std::getenv("AROUND_THE_WORLD_SOUND");
    const std::string q = how ? how : "";
    return q == "0" ? nullptr : std::make_shared<Sound>(q == "silent");
}

RoomOptions room(const std::string& dir, Discovery::Call libp2p, std::shared_ptr<Sound> sound) {
    RoomOptions o;
    o.game = "around_the_world";
    o.envPrefix = "AROUND_THE_WORLD";
    o.dir = dir;
    o.libp2p = std::move(libp2p);
    o.max = kSeats;
    o.word = "game";
    o.host = [](const json& c, bool practice, RoomOptions::HostSend s) {
        return std::make_unique<Host>(
            (uint32_t)std::rand() ^ (uint32_t)steadyNow(), Room::num(c, "bots", practice ? 1 : 0, 0, kSeats - 1),
            Room::num(c, "seconds", Room::num(c, "free", 0, 0, 1) ? 15 : 60, 10, 120), std::move(s),
            Room::num(c, "court", 0, 0, kPlaces - 1), Room::num(c, "level", 1, 0, 2), Room::num(c, "dunks", 0, 0, 4),
            Room::num(c, "free", 0, 0, 1), Room::num(c, "teams", 0, 0, 1));
    };
    o.play = [sound](const std::string& name, RoomOptions::PlayerSend s) {
        return std::make_unique<Player>(name, std::move(s), sound);
    };
    return o;
}
}  // namespace atw
