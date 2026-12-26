// The dunk contest on a player's screen (play.h, dunk.h): whose turn it is, the dunk as it happens, how it sounds, and
// once more at the end.
#include "play.h"
#include "drawn.h"

using namespace gk::rt;

namespace atw {
namespace {
constexpr int kCardMs = 260;  // from one judge's card to the next

double cardsAt(int d) { return slamAt(d) + kLandMs; }

double totalAt(int d) { return cardsAt(d) + kJudges * kCardMs + 150; }

bool onFire(const Hits& h) {
    if (h.size() < 3)
        return false;
    for (int x : h)
        if (worth(x) < 1)
            return false;
    return true;
}
}  // namespace

void Player::turn(Reader& r, int64_t now) {
    Turn t;
    t.no = r.u8();
    t.id = r.u8();
    t.stage = r.u8();
    t.dunk = r.u8();
    t.seed = r.u8();
    t.again = r.u8();
    const int64_t age = (int64_t)r.u16() - kLeadMs;
    t.ends = r.u32();
    const int k = r.u8();
    if (!r.ok || k > kMostKeys || t.stage > 2 || t.dunk >= kDunks)
        return;
    for (int i = 0; i < k; i++)
        t.hits.push_back((int)r.u16() - 1000);
    t.v.made = r.u8();
    for (int& x : t.v.cards) {
        x = std::min<int>(10, r.u8());
        t.v.points += x;
    }
    std::map<int, Dunker> c;
    for (int i = 0; i < kSeats; i++) {
        Dunker d;
        d.did = r.u8();
        const int n = r.u8();
        if (n > 4)
            return;
        for (int j = 0; j < n; j++)
            d.scores.push_back(r.u8());
        c[i] = d;
    }
    if (!r.ok)
        return;
    if (t.id >= kSeats)
        t.id = -1;
    const bool fresh = t.no != turn_.no || t.id != turn_.id;
    // the others' runs a little later: what they hit is here when it's seen
    if (fresh) {
        turnAt_ = now;
        heardTo_ = -1;
        shownCards_ = 0;
        ran_ = 0;
    }
    if (t.stage >= 1 && (fresh || turn_.stage < 1)) {
        ran_ = now - age + (age > 1500 || t.id != me_ ? kBehind : 0);
        off_ = ran_;
        if (age < 0) {
            const double was = std::fmod((double)(now - turnAt_) / 560, 1),
                         is = std::fmod((double)(now - ran_) / 560 + 4000, 1);
            bounce_ = fresh ? 0 : was - is - std::round(was - is);
            heardTo_ = -1e6;
        }
    }
    // our own keys are news to nobody here
    if (!fresh && t.id == me_ && turn_.stage >= 1 && turn_.hits.size() > t.hits.size())
        t.hits = turn_.hits;
    if (fresh || t.stage != turn_.stage) {
        pilotPick_ = -1;
        rv_++;
    }
    turn_ = t;
    if (phase_ == kGo || phase_ == kOver)
        card_ = c;
    if (phase_ == kGo && t.stage == 2 && t.id >= 0) {
        Best& b = best_[t.id];
        if (t.v.points > b.points)
            b = {t.v.points, t.dunk, t.v.made};
    }
}

int Player::total(int id) const {  // what the judges have shown so far
    auto i = card_.find(id);
    if (i == card_.end())
        return 0;
    int n = 0;
    const auto& s = i->second.scores;
    const size_t k = s.size() - (hushed(id) && !s.empty() ? 1 : 0);
    for (size_t j = 0; j < k; j++)
        n += s[j];
    return n;
}

bool Player::hushed(int id) const {
    return phase_ == kGo && turn_.stage == 2 && turn_.id == id && runMs(now_) < totalAt(turn_.dunk);
}

void Player::keys(const Hits& h) {
    if (h.size() <= turn_.hits.size())
        return;
    for (size_t i = turn_.hits.size(); i < h.size(); i++) {
        const double q = worth(h[i]);
        if (q > 0)
            sound(kPop, 0.9, 0, q >= 1 ? 1.7 : q > 0.6 ? 1.35 : 1.05);
        else
            sound(kBoard, 0.45, 0, 0.55);
    }
    turn_.hits = h;
    Writer w;
    w.u8('K').u8((uint8_t)turn_.no).u8((uint8_t)h.size());
    for (int x : h)
        w.u16((uint16_t)(std::clamp(x, -999, 999) + 1000));
    send_(w.b, true);
}

// Everything that can be heard between the last time and now; and the wait up there until the slam is decided.
void Player::hearDunk(int64_t now) {
    if (turn_.id < 0 || (phase_ != kGo && phase_ != kWarm))
        return;
    const bool mine = turn_.id == me_;
    const double by = mine ? 1 : 0.8;
    if (turn_.stage == 0) {
        if (heardTo_ < 0) {
            heardTo_ = 0;
            if (mine) {
                sound(kBeep, 0.8);
                sound(kBeep, 0.6, 0, 1.5);
            }
        }
        return;
    }
    const Dunk& k = dunk(turn_.dunk);
    const int slam = slamAt(turn_.dunk), up = k.at[(size_t)k.jump];
    double t = runMs(now);
    if (heardTo_ < -1e5)
        heardTo_ = std::min(t, -(double)kLeadMs) - 1;
    if (t > slam && (int)turn_.hits.size() < k.keys) {
        ran_ = now - slam;
        t = slam;
    }
    const double was = heardTo_ > -2 && heardTo_ < 1 && t > 400 ? t : heardTo_;
    auto at = [&](double x) { return was < x && t >= x; };
    heardTo_ = t;
    if (t <= was)
        return;
    for (int i = 0; i < 3; i++)
        if (at(-kLeadMs + i * kLeadMs / 3))
            sound(kBeep, 0.9 * by, 0, 0.85);
    if (at(0))
        sound(kBeep, by, 0, 1.6);
    for (int i = 0; 105 + 420 * i < up - 430; i++)
        if (at(105 + 420 * i))
            sound(kBounce, 0.5 * by, 0, 1.05);
    for (int i = 0; i < k.keys; i++)
        if (at(k.at[(size_t)i] - 45))
            sound(kLast10, mine ? 1.3 : 0.6, 0, i == k.keys - 1 ? 1.6 : i == k.jump ? 1.3 : 1);
    if (at(up))
        sound(kThrow, 1.2 * by, 0, 0.6);
    const bool made =
        (int)turn_.hits.size() >= k.keys ? judged(turn_.dunk, turn_.seed, turn_.hits, turn_.again).made : turn_.v.made;
    if (at(slam + 1)) {
        ringAt_ = now;
        if (made) {
            netAt_ = now;
            ringHard_ = 1.7;
            sound(kDunk, 1.2);
            sound(kRim, 0.9, 0, 0.72);
            sound(kSwish, 0.6, 0, 0.8);
            if (court_ == 1)
                sound(kCheer, 0.9);
        } else {
            ringHard_ = 0.9;
            sound(kRim, 1.1, 0, 0.85);
            if (court_ == 1)
                sound(kOoh, 1);
        }
    }
    for (double x : {620., 1400., 1950.})
        if (at(slam + x))
            sound(kBounce, x < 700 ? 0.8 : x < 1500 ? 0.5 : 0.3);
    if (at(slam + 1010))
        sound(kBoard, 0.5, 0, 0.45);
    for (int i = 0; i < kJudges; i++)
        if (at(cardsAt(turn_.dunk) + i * kCardMs))
            sound(kTake, 0.9, 0.5 * (i - 2) / 2, 1 + 0.06 * i);
    if (at(totalAt(turn_.dunk))) {
        const int p = turn_.v.points;
        rv_++;
        if (p >= 50) {
            sound(kGoldBell, 1);
            sound(kFire, 0.8);
        }
        if (court_ == 1 || p >= 45)
            sound(p >= 45 ? kRoar : p >= 32 ? kCheer : kOoh, p >= 45 ? 1.1 : 0.8);
        else
            sound(kPop, 0.7, 0, p >= 32 ? 1.5 : 0.6);
    }
}

void Player::dunker(json& j, int id, double ms, bool made, int d) {
    const double bounce = ms < 0 && turn_.stage ? bounce_ * std::clamp((-ms - 300) / (kLeadMs - 600), 0., 1.) : 0;
    const Move m = move(d, ms, made, bounce);
    j["poses"].push_back(
        {id, r3(m.x), r3(m.z), r3(m.face), r3(m.knees), r3(m.arms), r3(m.stride), r3(m.jump), r3(m.step)});
    j["flier"] = {r3(m.right.p.x), r3(m.right.p.y), r3(m.right.p.z), r3(m.right.w), r3(m.left.p.x), r3(m.left.p.y),
                  r3(m.left.p.z),  r3(m.left.w),    r3(m.tuckL),     r3(m.tuckR),   r3(m.lean),     id};
    auto ball = [&](double t) {
        const Move q = move(d, t, made, bounce);
        return q.held ? world(q, q.ball) : q.ball;
    };
    const V3 b = ball(ms);
    const bool air = ms > dunk(d).at[(size_t)dunk(d).jump] - 100 && ms < slamAt(d) + 260;
    json path = json::array();
    if (air)
        for (int i = 4; i >= 0; i--) {
            const V3 q = ball(ms - 38 * i);
            path.push_back(r3(q.x));
            path.push_back(r3(q.y));
            path.push_back(r3(q.z));
        }
    const double r = std::max(0.01, std::hypot(m.x, m.z));
    j["balls"] = {{id, r3(b.x), r3(b.y), r3(b.z), r3(m.turn), r3(m.z / r), r3(-m.x / r),
                   r3(std::clamp((slamAt(d) + 3600 - ms) / 400, 0., 1.)), m.through, false, false,
                   air && onFire(turn_.hits) && phase_ != kOver}};
    j["paths"] = json::array({path});
}

// What a contest adds to the answer to a frame:
//   contest.each, turn, id, stage, dunk, seed, again, made
//   contest.ms       since the run began; below 0 counted in, -1 at stage 0
//   contest.left     ms left to pick
//   contest.notes    [[ms, key], …]
//   contest.hits     [ms off, …]
//   contest.cards    as many as the judges have shown; "points" once all have
//   contest.scores   {id: […]}
//   contest.did      {id: a bit for each dunk shown}
//   contest.names, counts (keys), tops ([[least, most] with every key perfect, …])
//   poses            [[id, x, z, facing, knees, arms, stride, jump, step], …]
//                    stride and step are a circle's two halves
//   flier            the dunker: [right hand x y z weight, left hand …, legs drawn up left right, lean, id]
void Player::contest(int64_t now, json& j) {
    json c;
    c["each"] = dunks_;
    json names = json::array(), tops = json::array(), counts = json::array();
    for (int i = 0; i < kDunks; i++) {
        names.push_back(dunk(i).name);
        counts.push_back(dunk(i).keys);
        tops.push_back({perfect(i)[0], perfect(i)[1]});
    }
    c["names"] = names;
    c["tops"] = tops;
    c["counts"] = counts;
    json scores = json::object(), did = json::object();
    for (auto& [i, d] : card_) {
        if (!who_.count(i))
            continue;
        json s = json::array();
        const size_t k = d.scores.size() - (hushed(i) && !d.scores.empty() ? 1 : 0);
        for (size_t n = 0; n < k; n++)
            s.push_back(d.scores[n]);
        scores[std::to_string(i)] = s;
        did[std::to_string(i)] = d.did;
    }
    c["scores"] = scores;
    c["did"] = did;
    j["poses"] = json::array();
    j["balls"] = json::array();
    j["paths"] = json::array();
    const bool on = (phase_ == kGo || phase_ == kWarm) && turn_.id >= 0 && who_.count(turn_.id);
    double ms = on ? runMs(now) : -1;
    bool joy = false;
    if (on) {
        const Dunk& k = dunk(turn_.dunk);
        if (turn_.stage >= 1 && (int)turn_.hits.size() < k.keys)
            ms = std::min(ms, (double)slamAt(turn_.dunk));
        const bool full = (int)turn_.hits.size() >= k.keys,
                   made = turn_.stage == 2 ? turn_.v.made
                                           : full && judged(turn_.dunk, turn_.seed, turn_.hits, turn_.again).made;
        c["turn"] = turn_.no;
        c["id"] = turn_.id;
        c["stage"] = turn_.stage;
        c["dunk"] = turn_.dunk;
        c["again"] = turn_.again;
        c["ms"] = turn_.stage ? r3(ms) : json(-1);
        c["left"] = turn_.stage ? 0 : std::max<int64_t>(0, turn_.ends - (int64_t)line_.host(now));
        c["made"] = made;
        c["slam"] = slamAt(turn_.dunk);
        c["jump"] = k.at[(size_t)k.jump];
        c["from"] = r3(k.from);
        json n = json::array(), h = json::array();
        if (turn_.stage) {
            for (auto& x : notes(turn_.dunk, turn_.seed))
                n.push_back({x.ms, x.key});
            for (size_t i = 0; i < turn_.hits.size(); i++)
                if (turn_.id == me_ || ms >= k.at[i] + (turn_.hits[i] == kMissed ? kClose : turn_.hits[i]))
                    h.push_back(turn_.hits[i]);
        }
        c["notes"] = n;
        c["hits"] = h;
        json cards = json::array();
        if (turn_.stage == 2)
            for (int i = 0; i < kJudges; i++)
                if (ms >= cardsAt(turn_.dunk) + i * kCardMs)
                    cards.push_back(turn_.v.cards[(size_t)i]);
        c["cards"] = cards;
        const bool all = turn_.stage == 2 && ms >= totalAt(turn_.dunk);
        c["points"] = all ? json(turn_.v.points) : json(nullptr);
        if (all && turn_.v.points >= 45 && ms < totalAt(turn_.dunk) + 2600)
            joy = true;
        dunker(j, turn_.id, turn_.stage ? ms : std::fmod((double)(now - turnAt_), 560 * 90) - 560 * 100, made,
               turn_.stage ? turn_.dunk : 0);
    }
    j["contest"] = c;
    int seat = 0;
    // the others stand beside the lane and watch, across from the camera
    if (phase_ != kOver)
        for (auto& [id, w] : who_) {
            if (on && id == turn_.id)
                continue;
            static const V3 kStand[] = {{-5.6, 0, 5.0}, {-6.4, 0, 3.6}, {-6.9, 0, 2.2}, {-7.2, 0, 0.9}};
            const V3& s = kStand[seat++ % 4];
            // only their own side is glad about it
            const bool glad = joy && teams_ && side(id) == side(turn_.id);
            const double hop = glad ? std::fabs(std::sin((double)now / 1000 * 7 + id)) : 0;
            j["poses"].push_back({id, s.x, s.z, r3(std::atan2(-s.x, s.z)), glad ? 0.3 * (1 - hop) : 0.10, glad ? -1 : 0,
                                  0, r3(0.2 * hop), 0});
        }
    if (phase_ != kOver) {
        again_.id = -1;
        return;
    }
    // the end: the winner's best, slower while they are up there
    const double t = ended(now);
    if (t > kReplayMs || t < 0) {
        if (again_.id >= 0 && again_.ms >= 0) {
            again_.ms = -1;
            sound(kWin, who_.count(me_) && who_[me_].place == 1 ? 1 : 0.5);
        }
        return;
    }
    int id = -1;
    for (auto& [i, w] : who_)
        if (w.place == 1 && w.playing)
            id = i;
    if (id < 0) {
        j["ended"] = t >= 600;
        return;
    }
    auto b = best_.find(id);
    if (b == best_.end() || !b->second.points)
        return;
    const int d = b->second.dunk;
    const double up = dunk(d).at[(size_t)dunk(d).jump], slam = slamAt(d), a = 520 / 0.8, f = (slam - up) / 0.36,
                 x = t < a       ? up - 520 + t * 0.8
                     : t < a + f ? up + (t - a) * 0.36
                                 : slam + (t - a - f) * 0.6;
    const double was = again_.id == id ? again_.ms : -1;
    auto at = [&](double q) { return was >= 0 && was < q && x >= q; };
    if (at(up))
        sound(kThrow, 1, 0, 0.45);
    if (at(slam)) {
        ringAt_ = now;
        if (b->second.made) {
            netAt_ = now;
            ringHard_ = 1.7;
            sound(kDunk, 1.3, 0, 0.75);
            sound(kRim, 0.8, 0, 0.55);
            if (court_ == 1)
                sound(kRoar, 0.9);
        } else
            sound(kRim, 1, 0, 0.6);
    }
    again_.id = id;
    again_.ms = x;
    dunker(j, id, x, b->second.made, d);
    j["swing"] = r3(std::min(99., (double)(now - netAt_) / 1000));
    j["ended"] = false;
    j["replay"] = {{"id", id},
                   {"n", 0},
                   {"k", r3(t / kReplayMs)},
                   {"fly", r3(std::clamp((x - up) / (slam - up), 0., 1.3))},
                   {"clean", true},
                   {"x", r3(std::sin(dunk(d).from) * 7)},
                   {"z", r3(std::cos(dunk(d).from) * 7)},
                   {"dunk", d},
                   {"points", b->second.points}};
}
}  // namespace atw
