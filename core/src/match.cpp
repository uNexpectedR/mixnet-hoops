#include "match.h"
#include <algorithm>
#include <cmath>

namespace atw {
Match::Match(uint32_t seed, int bots, int seconds, int level, int dunks, bool line, bool teams)
    : seed_(seed | 1), bots_(std::clamp(bots, 0, kSeats - 1)),
      seconds_(line ? std::clamp(seconds, 10, 30) : std::clamp(seconds, 30, 120)), level_(std::clamp(level, 0, 2)),
      dunks_(dunks > 0 && !line ? std::clamp(dunks, 2, 4) : 0), contest_(dunks_, level_), line_(line), teams_(teams) {
    if (teams_)
        throws_.side = [this](int id) { return side_[id & 3]; };
    throws_.here = [this](int id) { return id >= 0 && id < kSeats && s_[id].used && s_[id].playing; };
    contest_.here = [this](int id) {
        return id >= 0 && id < kSeats && s_[id].used && (phase_ == kWarm || s_[id].playing);
    };
    contest_.bot = [this](int id) { return id >= 0 && id < kSeats && s_[id].bot; };
}

double Match::rnd() {
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 17;
    seed_ ^= seed_ << 5;
    return (double)(seed_ % 100000) / 100000;
}

double Match::bell() {
    double s = 0;
    for (int i = 0; i < 12; i++)
        s += rnd();
    return s - 6;
}

int Match::count() const {
    int n = 0;
    for (auto& d : s_)
        n += d.used;
    return n;
}

int Match::people() const {
    int n = 0;
    for (auto& d : s_)
        n += d.used && !d.bot;
    return n;
}

int Match::join(const std::string& name, bool bot) {
    int id = -1;
    for (int i = 0; i < kSeats && id < 0; i++)
        if (!s_[i].used)
            id = i;
    // a person takes a bot's place
    if (id < 0 && !bot)
        for (int i = kSeats - 1; i >= 0 && id < 0; i--)
            if (s_[i].bot)
                id = i;
    if (id < 0)
        return -1;
    // two against two: straight into the bot's place, with what it has
    if (!bot && teams_ && s_[id].bot && s_[id].playing && (phase_ == kGo || phase_ == kCount)) {
        Shooter& d = s_[id];
        d.bot = d.chose = false;
        d.name = name.empty() ? peer(id) : name;
        d.charge = -1;
        d.wins = 0;
        d.credit = 0;
        return id;
    }
    s_[id] = Shooter();
    s_[id].used = true;
    s_[id].bot = bot;
    s_[id].name = name.empty() ? peer(id) : name;
    s_[id].loose = (level_ == 0 ? 44 : level_ == 1 ? 27 : 13) + rnd() * (level_ == 2 ? 8 : 16);
    if (bot)
        s_[id].look = spare(id);
    return id;
}

int Match::spare(int id) const {  // a look nobody has, or any
    for (int k = 1; k <= kLooks; k++) {
        bool had = false;
        for (int i = 0; i < kSeats; i++)
            had |= i != id && s_[i].used && s_[i].look == k % kLooks;
        if (!had)
            return k % kLooks;
    }
    return id % kLooks;
}

void Match::dress(int id, int look) {
    if (id < 0 || id >= kSeats || look < 0 || look >= kLooks || !s_[id].used)
        return;
    s_[id].look = look;
    s_[id].chose = true;
    for (int i = 0; i < kSeats; i++)
        if (i != id && s_[i].used && s_[i].bot && s_[i].look == look)
            s_[i].look = spare(i);
}

// who wants to be on the other side changes places with a bot there, or with somebody who wants to come over
void Match::settle() {
    for (int i = 0; i < kSeats; i++)
        if (s_[i].used && !s_[i].bot && s_[i].wish >= 0 && s_[i].wish != side_[i])
            for (int j = 0; j < kSeats; j++)
                if (side_[j] != side_[i] && (!s_[j].used || s_[j].bot || (s_[j].wish >= 0 && s_[j].wish != side_[j]))) {
                    std::swap(side_[i], side_[j]);
                    break;
                }
}

std::string Match::peer(int id) const {  // what somebody without a name is called: by their seat, unless that is taken
    for (int n = id + 1;; n = n <= kSeats ? kSeats + 1 : n + 1) {
        const std::string name = "Peer " + std::to_string(n);
        bool had = false;
        for (int i = 0; i < kSeats; i++)
            had |= i != id && s_[i].used && s_[i].name == name;
        if (!had)
            return name;
    }
}

void Match::leave(int id) {
    if (id < 0 || id >= kSeats)
        return;
    Shooter& d = s_[id];
    // a bot plays on, so nobody is left alone
    if (teams_ && d.used && !d.bot && d.playing && people() > 1 && (phase_ == kGo || phase_ == kCount)) {
        d.name = peer(id);
        d.bot = true;
        d.chose = false;
        d.wish = -1;
        d.wins = d.ping = 0;
        d.charge = -1;
        d.plan.power = 0;
        d.next = seen_ + 2000;
        return;
    }
    d = Shooter();
}

void Match::start(int64_t now) {
    go(kGo, now + seconds_ * 1000);
    buzzer_ = ends_;
    for (auto& d : s_)
        if (d.used) {
            d.playing = true;
            d.place = 0;
            d.shots = 0;
            d.made = 0;
            d.done = 0;
            d.last = seconds_ * 1000 + kWalk;
            d.charge = -1;
            d.next = now + 1300 + (int64_t)(rnd() * 1200);
            d.plan.power = 0;
        }
    if (dunks_) {
        ends_ = now;
        contest_.start(true, (uint32_t)(rnd() * 1e6), now);
    }
    if (line_) {
        throws_.start(seconds_, (int)(rnd() * 256), now);
        ends_ = throws_.ends();
    }
}

void Match::result() {
    std::vector<Shooter*> v;
    for (auto& d : s_) {
        d.place = 0;
        if (d.used && d.playing) {
            d.points = line_    ? throws_.of((int)(&d - s_)).points
                       : dunks_ ? contest_.total((int)(&d - s_))
                                : score(d.made);
            if (!d.done)
                d.done = seconds_ * 1000;
            v.push_back(&d);
        }
    }
    if (line_) {  // more points first; as many after every shootout: more clean ones
        auto hit = [&](const Shooter* d) { return throws_.of((int)(d - s_)).clean; };
        std::stable_sort(v.begin(), v.end(), [&](const Shooter* a, const Shooter* b) {
            return a->points != b->points ? a->points > b->points : hit(a) > hit(b);
        });
    } else if (dunks_) {  // more points first; as many points: the better best dunk
        auto best = [&](const Shooter* d) { return contest_.best((int)(d - s_)); };
        std::stable_sort(v.begin(), v.end(), [&](const Shooter* a, const Shooter* b) {
            return a->points != b->points ? a->points > b->points : best(a) > best(b);
        });
    } else  // more points first; as many points: whoever was through sooner
        std::stable_sort(v.begin(), v.end(), [](const Shooter* a, const Shooter* b) {
            return a->points != b->points ? a->points > b->points
                   : a->done != b->done   ? a->done < b->done
                                          : a->shots > b->shots;
        });
    if (teams_) {  // what the two have together; as much: the side of the one who is first now
        int all[2] = {0, 0}, first[2] = {9, 9};
        for (size_t i = 0; i < v.size(); i++) {
            const int id = (int)(v[i] - s_), k = side(id);
            all[k] += line_ ? v[i]->points * 1000 + throws_.of(id).clean : v[i]->points;
            first[k] = std::min(first[k], (int)i);
        }
        const int won = all[0] != all[1] ? (all[0] > all[1] ? 0 : 1) : first[0] < first[1] ? 0 : 1;
        std::stable_sort(v.begin(), v.end(), [&](const Shooter* a, const Shooter* b) {
            return (side((int)(a - s_)) == won) > (side((int)(b - s_)) == won);
        });
        for (size_t i = 0; i < v.size(); i++) {
            v[i]->place = (int)i + 1;
            if (all[won] > 0 && side((int)(v[i] - s_)) == won)
                v[i]->wins++;
        }
        return;
    }
    for (size_t i = 0; i < v.size(); i++)
        v[i]->place = (int)i + 1;
    if (v.size() > 1 && v[0]->points > 0)
        v[0]->wins++;
}

bool Match::shoot(int id, int round, int n, int power, int aim, int64_t left, int64_t now) {
    // no clock of one's own here: a ball is thrown when it gets here, and nobody throws faster than they can
    if (line_) {
        if (id < 0 || id >= kSeats || !s_[id].used || n < 0 || n >= kLap ||
            (phase_ != kWarm && (phase_ != kGo || (round & 255) != (round_ & 255) || !throws_.open(id))))
            return false;
        Shooter& d = s_[id];
        if ((n - d.shots % kLap + kLap) % kLap > 6)
            return false;
        if (d.credit < now - 2 * kReload)
            d.credit = now - 2 * kReload;
        const int cost = kReload * 9 / 10;
        if (d.credit + cost > now)
            return false;
        d.credit += cost;
        Throw t;
        t.from = kLine;
        t.power = (uint16_t)std::clamp(power, 0, 1000);
        t.aim = (int16_t)std::clamp(aim, -kAimMost, kAimMost);
        d.shots = (n + 1) % kLap;
        if (phase_ == kGo) {
            t.puff = (int8_t)throws_.puff(id);
            const Verdict v = judge(t);
            d.heart.jolt(kThrowJolt + (v.in ? 0 : kMissJolt));
            throws_.thrown(id, v.in, v.clean, now + v.ms);
        }
        if (released)
            released(id, n, t);
        return true;
    }
    if (dunks_ || id < 0 || id >= kSeats || !s_[id].used || n < 0 || n >= kShots)
        return false;
    Shooter& d = s_[id];
    Throw t;
    t.from = (uint8_t)spotOf(n);
    t.power = (uint16_t)std::clamp(power, 0, 1000);
    t.aim = (int16_t)std::clamp(aim, -kAimMost, kAimMost);
    if (phase_ == kWarm) {  // warming up: nothing counts, but nobody fills the air with balls either
        if (d.credit < now - 4 * kReload)
            d.credit = now - 4 * kReload;
        if (d.credit + kReload * 9 / 10 > now)
            return false;
        d.credit += kReload * 9 / 10;
        d.shots = (n + 1) % kShots;
        if (released)
            released(id, n, t);
        return true;
    }
    if ((phase_ != kGo && phase_ != kCount) || !d.playing || (round & 255) != (round_ & 255) || n < d.shots)
        return false;
    const int64_t mine = buzzer_ - now;
    if (left <= 0 || left > seconds_ * 1000 || left < mine - 700 || left > mine + kLate)
        return false;
    // nobody has the next ball sooner
    if (d.last - left < (n % kEach ? kReload : kWalk) * 9 / 10)
        return false;
    d.shots = n + 1;
    d.last = left;
    if (judge(t).in)
        d.made |= (uint16_t)(1u << n);
    if (d.shots == kShots)
        d.done = seconds_ * 1000 - left;
    if (released)
        released(id, n, t);
    return true;
}

// a bot: takes aim, fills its bar, lets go more or less at the right moment
void Match::think(Shooter& d, int64_t now) {
    const int me = (int)(&d - s_);
    d.charge = -1;
    if (!d.playing || (line_ ? !throws_.open(me) : d.shots >= kShots)) {
        if (line_)
            d.next = std::max(d.next, now + 1500 + (int64_t)(rnd() * 900));
        return;
    }
    // the wind, a bar that can't be seen and a heart that races cost a bot some of its touch, as they do anybody
    if (line_ && !d.plan.power) {
        const Twist how = twistOf(throws_.round());
        const double worse = d.loose * (0.76 +
                                        (how == kBlind      ? 0.55
                                         : how == kDark     ? 0.12
                                         : how == kFinal    ? 0.15
                                         : how == kShootout ? 0.45
                                                            : 0) +
                                        std::max(0., d.heart.bpm - 100) * 0.011);
        const int puff = throws_.puff(me);
        d.plan.from = kLine;
        d.plan.power = (uint16_t)std::clamp((int)std::lround(zone(kLine).best + bell() * worse), 1, 1000);
        d.plan.aim = (int16_t)std::lround(
            lean(puff) + std::clamp(bell() * (18 + worse * 1.3 + std::abs(puff) * d.loose * 0.9), -500., 500.));
    }
    if (!d.plan.power) {
        const int s = spotOf(d.shots);
        d.plan.from = (uint8_t)s;
        d.plan.power = (uint16_t)std::clamp((int)std::lround(zone(s).best + bell() * d.loose), 1, 1000);
        d.plan.aim = (int16_t)std::lround(std::clamp(bell() * 60, -400., 400.));
    }
    if (now >= d.next) {
        const int id = (int)(&d - s_), n = d.shots;
        const Throw t = d.plan;
        d.plan.power = 0;
        shoot(id, round_, n, t.power, t.aim, buzzer_ - now, now);
        d.next = now + (line_ ? kReload + 200 : waitAfter(n)) + 900 + (int64_t)(rnd() * (line_ ? 1500 : 900));
        return;
    }
    const int64_t from = d.next - d.plan.power;
    if (now >= from) {
        d.charge = (int)(now - from);
        d.aim = d.plan.aim;
    }
}

bool Match::shout(int id, int64_t now) {
    if (!line_ || phase_ != kGo || !throws_.shout(id, now))
        return false;
    // a bot starts its throw over
    for (int i = 0; i < kSeats; i++)
        if (s_[i].bot && side(i) != side(id)) {
            s_[i].heart.jolt(kShoutJolt);
            s_[i].plan.power = 0;
            if (s_[i].next < now + 300)
                s_[i].next = now + 300 + zone(kLine).best;
        }
    return true;
}

void Match::step(int64_t now) {
    seen_ = now;
    int bots = 0;
    for (auto& d : s_)
        bots += d.used && d.bot;
    const bool idle = phase_ != kGo && phase_ != kCount;
    if (idle && people() && (teams_ || bots < bots_) && count() < kSeats)
        join("", true);
    // not before the standings are gone: they are the old sides'
    if (phase_ == kWarm || phase_ == kReady)
        settle();
    switch (phase_) {
        case kWarm:
            if (count() > 1)
                go(kReady, now + kReadyMs);
            else if (dunks_ && people()) {
                if (contest_.done())
                    contest_.start(false, (uint32_t)(rnd() * 1e6), now);
                else
                    contest_.step(now);
            }
            break;
        case kReady:
            if (count() < 2)
                go(kWarm, 0);
            else if (now >= ends_)
                start(now);
            break;
        case kGo: {
            if (dunks_) {
                contest_.step(now);
                if (contest_.done()) {
                    bool any = false;
                    for (auto& d : s_)
                        any |= d.used && d.playing;
                    if (any) {
                        result();
                        go(kOver, now + kOverMs);
                    } else
                        go(kWarm, 0);
                }
                break;
            }
            if (line_) {
                const bool on = throws_.stage() == 1;
                for (int i = 0; i < kSeats; i++)
                    if (Shooter& d = s_[i]; d.used && d.playing && d.bot) {
                        d.heart.step(now, on || throws_.stage() == 0 ? restOf(throws_.round()) : 78);
                        d.pulse = (int)std::lround(d.heart.bpm);
                        think(d, now);
                        if (on && throws_.of(i).shouts && now >= d.yell) {
                            if (d.yell && rnd() < 0.07 * throws_.round())
                                shout(i, now);
                            d.yell = now + 1500 + (int64_t)(rnd() * 1500);
                        }
                    }
                throws_.step(now);
                ends_ = throws_.ends();
                if (throws_.done()) {
                    bool any = false;
                    for (auto& d : s_)
                        any |= d.used && d.playing;
                    if (any) {
                        result();
                        go(kOver, now + kOverMs);
                    } else
                        go(kWarm, 0);
                }
                break;
            }
            bool any = false, all = true;
            for (auto& d : s_)
                if (d.used && d.playing) {
                    any = true;
                    if (d.bot)
                        think(d, now);
                    all &= d.shots >= kShots;
                }
            if (!any)
                go(kWarm, 0);
            else if (all || now >= ends_)
                go(kCount, now + kCountMs);
            break;
        }
        case kCount:
            if (now >= ends_) {
                result();
                go(kOver, now + kOverMs);
            }
            break;
        case kOver: {
            const int all = people();
            int more = 0;
            for (auto& d : s_)
                more += d.used && !d.bot && d.more;
            if (more == all || (all > 1 && now >= ends_)) {
                round_++;
                for (auto& d : s_) {
                    d.more = false;
                    d.playing = false;
                    d.shots = 0;
                    d.made = 0;
                }
                if (count() > 1)
                    go(kReady, now + (more == all ? kSoonMs : kReadyMs));
                else
                    go(kWarm, 0);
            }
            break;
        }
    }
    if (phase_ != kGo)
        for (auto& d : s_)
            if (d.bot)
                d.charge = -1;
}
}  // namespace atw
