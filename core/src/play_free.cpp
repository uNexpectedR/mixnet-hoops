// The free throw challenge on a player's screen (play.h, free.h): the round, everybody's balls, our heart, what has
// just happened and how it sounds.
#include "play.h"
#include "drawn.h"

using namespace gk::rt;

namespace atw {
namespace {
const char* const kShouts[] = {"BRICK!",           "Miss it!",     "Too much pressure?",    "Airball!",
                               "Don't choke now!", "Noodle arms!", "My grandma hits those!"};
constexpr int kShoutsN = 7;
}  // namespace

// Where somebody stands, or is on their way to: round the line, not across the court. k: how far along, 1 there. In a
// shootout those who only watch step back.
V3 Player::stands(int id, int64_t now, double* k) const {
    auto i = who_.find(id);
    if (i == who_.end())
        return {};
    const Who& w = i->second;
    const double o = beside(id);
    if (k)
        *k = 1;
    if (free_) {
        const Spot s = spot(kLine);
        const bool back = phase_ == kGo && board_.round > kRounds && board_.who[(size_t)id].out;
        const double q = back ? std::clamp((double)(now - roundAt_ - 300) / 1300, 0., 1.) : 0, e = q * q * (3 - 2 * q);
        if (k && back)
            *k = q;
        return {s.x + o * (1 + 0.55 * e), 0, s.z + 2.3 * e};
    }
    const bool on = phase_ == kWarm || ((phase_ == kGo || phase_ == kCount) && w.playing);
    const int n = on ? w.n : 0, now1 = where(n), was = n ? spotOf(n - 1) : now1;
    const double since = (double)(now - w.at),
                 q = was == now1 ? 1 : std::clamp((since - 480) / (kWalk - 480 - 80), 0., 1.), e = q * q * (3 - 2 * q);
    if (k)
        *k = q;
    // the others pass on the ring's side of us, not through the picture
    const Spot p = between(spot(was), spot(now1), e, id == me_ ? 0 : 0.95);
    const double r = std::hypot(p.x, p.z);
    return {p.x + o * p.z / r, 0, p.z - o * p.x / r};
}

void Player::board(Reader& r, int64_t now) {
    Board b;
    b.stage = r.u8();
    b.round = r.u8();
    b.seed = r.u8();
    b.late = r.u8();
    b.ends = r.u32();
    for (Liner& x : b.who) {
        const int f = r.u8();
        x.in = f & 1;
        x.out = f & 2;
        x.points = r.u8();
        x.got = r.u8();
        int q = r.u8();
        x.thrown = std::min(kEach, q & 15);
        x.landed = std::min(kEach, q >> 4);
        q = r.u8();
        x.made = q & 7;
        x.swish = q >> 4 & 7;
        q = r.u8();
        x.perfect = q & 15;
        x.shouts = q >> 4;
        x.clean = r.u8();
        x.total = r.u8();
    }
    if (!r.ok || b.stage > 2 || b.round > kRounds + kMostExtra)
        return;
    // it has begun, and the news of that is still on its way
    if (phase_ == kReady && b.stage < 2) {
        early_ = b;
        earlyAt_ = now;
        return;
    }
    if (phase_ != kGo && phase_ != kOver && phase_ >= 0)
        return;
    for (size_t i = 0; i < kSeats; i++)
        if (b.who[i].points != board_.who[i].points)
            rv_++;
    if (b.round != board_.round) {
        cast_ = 0;
        roundAt_ = now;
    }
    board_ = b;
}

void Player::told(Reader& r, int64_t now) {
    Hap h;
    const int what = r.u8();
    h.a = r.u8();
    h.much = r.u8();
    if (!r.ok || what >= kTells || ((what == kFullHouse || what == kShouted) && h.a >= kSeats))
        return;
    h.what = (Tell)what;
    h.n = ++hapN_;
    h.at = now;
    const bool mine = h.a == me_;
    const Twist how = twistOf(h.what == kRoundOn ? h.much : board_.round);
    switch (h.what) {
        case kRoundOn:
            if (how == kDark)
                sound(kLights, 1);
            else if (how == kFinal || how == kShootout)
                sound(kGong, 0.9, 0, 0.8);
            else
                sound(kTaiko, 0.9);
            if (how == kWind)
                sound(kGust, 0.8);
            break;
        case kThrowOn: sound(kGoHorn, 0.55); break;
        case kFullHouse:
            sound(kGoldBell, mine ? 1 : 0.4);
            sound(kCheer, mine ? 0.7 : 0.35);
            break;
        case kRoundOver:
            if (how == kDark)
                sound(kLights, 0.7, 0, 1.2);
            if (mine)
                sound(kGoldBell, 0.7, 0, 0.8);
            break;
        case kShouted:
            if (auto i = who_.find(h.a); i != who_.end()) {
                Who& w = i->second;
                w.say = -1;
                w.words = kShouts[(h.a * 3 + board_.round * 5 + board_.who[(size_t)h.a].shouts * 2) % kShoutsN];
                w.sayAt = now;
            }
            if (mine)
                sound(kPop, 1, 0, 0.8);
            else if (side(h.a) != side(me_)) {
                if (throwing(me_))
                    heart_.jolt(kShoutJolt);
                sound(kOoh, 0.9, 0.2, 0.8);
                sound(kTaiko, 0.7, 0, 1.3);
            } else
                sound(kPop, 0.7);
            break;
        default: break;
    }
    haps_.push_back(h);
    if (haps_.size() > 16)
        haps_.erase(haps_.begin());
}

void Player::pulse(int64_t now) {  // our heart: with the round we are in, and calm outside of it
    const Liner& w = board_.who[(size_t)(me_ & 3)];
    const bool in = phase_ == kGo && w.in && !w.out && board_.stage < 2;
    if (heart_.step(now, in ? restOf(board_.round) : 74) && in)
        sound(kHeart, std::clamp((heart_.bpm - 80) / 70, 0., 1.) * 0.9);
}

// "free" in the answer to a frame:
//   stage     -1 not yet, 0 the round is announced, 1 it is on, 2 it is over, 3 the challenge is over
//   round, rounds, twist (Twist), worth, balls, seconds, late
//   left      ms of this stage
//   span      how long an announcement or a look back takes in all
//   cast      how many balls this player has thrown
//   puff      the wind for this player's next ball, -3 to 3
//   bpm, beats, beat (ms since the last), knock (what it does to the aim, mm)
//   shouts    how many this player has left
//   rows      {id: {in, out, points, got (this round), marks, perfect (rounds with all three),
//             shouts, clean, total, bpm}}
//             marks: a letter for each ball: . to come, o in the air, 0 a miss, 1 in, 2 clean
//   tells     [[number, what (Tell), whose, how much, ms since], …]
void Player::line(int64_t now, json& j) {
    const bool on = phase_ == kGo;
    const int round = std::max(1, board_.round), balls = ballsOf(round);
    json f, rows = json::object(), tells = json::array();
    f["stage"] = on ? board_.stage : phase_ == kOver ? 3 : -1;
    f["round"] = board_.round;
    f["rounds"] = kRounds;
    f["twist"] = on ? (int)twistOf(round) : 0;
    f["worth"] = worthOf(round);
    f["balls"] = balls;
    f["left"] = on ? std::max<int64_t>(0, left(now)) : 0;
    f["span"] = on && board_.stage != 1 ? (board_.stage ? doneOf(round) : titleOf(round)) : 0;
    f["seconds"] = round > kRounds ? kShootoutMs / 1000 : seconds_;
    f["late"] = board_.late;
    f["cast"] = cast_;
    f["puff"] = puff();
    f["bpm"] = (int)std::lround(heart_.bpm);
    f["beat"] = std::min<int64_t>(9999, now - heart_.beatAt);
    f["beats"] = heart_.beats;
    f["knock"] = throwing(me_) ? (int)std::lround(heart_.knock(now)) : 0;
    f["shouts"] = board_.who[(size_t)(me_ & 3)].shouts;
    for (auto& [id, w] : who_) {
        const Liner& x = board_.who[(size_t)id];
        std::string s;
        const bool me = id == me_;
        for (int i = 0; i < balls; i++) {
            if (me && on) {
                const size_t k = slot((first_ + i) % kLap);
                s += i >= cast_          ? '.'
                     : w.marks[k] == '.' ? 'o'
                     : w.marks[k] == '0' ? '0'
                     : w.clean >> k & 1  ? '2'
                                         : '1';
            } else
                s += i >= x.thrown        ? '.'
                     : i >= x.landed      ? 'o'
                     : !(x.made >> i & 1) ? '0'
                     : x.swish >> i & 1   ? '2'
                                          : '1';
        }
        rows[std::to_string(id)] = {{"in", x.in},         {"out", x.out},
                                    {"points", x.points}, {"got", x.got},
                                    {"marks", s},         {"perfect", x.perfect},
                                    {"shouts", x.shouts}, {"clean", x.clean},
                                    {"total", x.total},   {"bpm", me ? (int)std::lround(heart_.bpm) : w.pulse}};
    }
    for (const Hap& h : haps_)
        if (now - h.at < 3500)
            tells.push_back({h.n, (int)h.what, h.a, h.much, now - h.at});
    f["rows"] = rows;
    f["tells"] = tells;
    j["free"] = f;
}
}  // namespace atw
