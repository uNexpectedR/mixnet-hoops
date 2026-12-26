#include "free.h"
#include <cmath>

namespace atw {
double restOf(int round) {
    static const double k[] = {72, 78, 88, 96, 116, 128};
    return k[twistOf(round)];
}

bool Heart::step(int64_t now, double rest) {
    const double dt = at_ ? (double)std::clamp<int64_t>(now - at_, 0, 250) : 0;
    at_ = now;
    bpm += (rest - bpm) * (1 - std::exp(-dt / 2600));
    phase_ += dt * bpm / 60000;
    if (phase_ < 1)
        return false;
    phase_ -= std::floor(phase_);
    beats++;
    beatAt = now;
    return true;
}

double Heart::knock(int64_t now) const {
    const double t = (double)(now - beatAt);
    if (t < 0 || t > 600)
        return 0;
    return (beats * 7 % 5 < 2 ? -1 : 1) * std::clamp((bpm - 62) * 2.8, 10., 340.) * std::exp(-t / 115);
}

int FreeThrows::top() const {  // the sides nobody has more points than, a bit each
    int best = -1, bits = 0;
    for (int i = 0; i < 4; i++)
        if (who_[(size_t)i].in) {
            const int k = of_(i), n = sum(k);
            if (n > best) {
                best = n;
                bits = 0;
            }
            if (n == best)
                bits |= 1 << k;
        }
    return bits;
}

void FreeThrows::start(int seconds, int seed, int64_t now) {
    seconds_ = seconds;
    seed_ = seed & 255;
    done_ = false;
    round_ = 0;
    for (int i = 0; i < 4; i++) {
        who_[(size_t)i] = Liner();
        who_[(size_t)i].in = here && here(i);
        cried_[(size_t)i] = 0;
    }
    next(now);
}

void FreeThrows::next(int64_t now) {
    const int up = top();
    round_++;
    stage_ = 0;
    late_ = false;
    ends_ = now + titleOf(round_);
    balls_.clear();
    for (int i = 0; i < 4; i++) {
        Liner& w = who_[(size_t)i];
        w.got = w.thrown = w.landed = w.made = w.swish = 0;
        w.out = round_ > kRounds && !(up >> of_(i) & 1);
    }
    say(kRoundOn, 255, round_);
    news();
}

void FreeThrows::thrown(int id, bool in, bool clean, int64_t lands) {
    if (!open(id))
        return;
    who_[(size_t)id].thrown++;
    balls_.push_back({id, in, clean, lands});
    news();
}

void FreeThrows::land(const Drop& d) {
    Liner& w = who_[(size_t)d.id];
    if (!w.in)
        return;
    const int k = w.landed++;
    if (d.in) {
        const bool more = d.clean && round_ <= kRounds;
        w.made |= 1 << k;
        w.total++;
        const int n = worthOf(round_) + more;
        w.points += n;
        w.got += n;
        if (d.clean) {
            w.swish |= 1 << k;
            w.clean++;
        }
    }
    if (round_ <= kRounds && w.made == (1 << kEach) - 1 && w.landed == kEach) {
        w.perfect++;
        w.shouts = std::min(kMostShouts, w.shouts + 1);
        say(kFullHouse, d.id);
    }
    news();
}

bool FreeThrows::shout(int id, int64_t now) {
    if (stage_ != 1 || late_ || id < 0 || id >= 4 || !who_[(size_t)id].in || who_[(size_t)id].shouts < 1 ||
        now - cried_[(size_t)id] < 1500)
        return false;
    who_[(size_t)id].shouts--;
    cried_[(size_t)id] = now;
    say(kShouted, id);
    news();
    return true;
}

void FreeThrows::over(int64_t now) {
    int most = 0, who = 255;
    for (int i = 0; i < 4; i++) {
        const Liner& w = who_[(size_t)i];
        if (!w.in || w.got < most || !w.got)
            continue;
        who = w.got == most ? 255 : i;
        most = w.got;
    }
    stage_ = 2;
    ends_ = now + doneOf(round_);
    balls_.clear();
    say(kRoundOver, who, most);
    news();
}

void FreeThrows::step(int64_t now) {
    if (done_)
        return;
    int seen = 0, sides = 0;
    for (int i = 0; i < 4; i++) {
        Liner& w = who_[(size_t)i];
        if (w.in && here && !here(i)) {
            w.in = false;
            news();
        }
        if (w.in && !(seen >> of_(i) & 1)) {
            seen |= 1 << of_(i);
            sides++;
        }
    }
    if (sides < 2) {
        stage_ = 2;
        done_ = true;
        news();
        return;
    }  // nobody left to throw against
    if (stage_ == 0) {
        if (now >= ends_) {
            stage_ = 1;
            ends_ = now + (round_ > kRounds ? kShootoutMs : seconds_ * 1000);
            say(kThrowOn, 255, round_);
            news();
        }
        return;
    }
    if (stage_ == 2) {
        if (now < ends_)
            return;
        const int up = top();
        if (round_ < kRounds || ((up & (up - 1)) && round_ < kRounds + kMostExtra))
            next(now);
        else {
            done_ = true;
            news();
        }
        return;
    }
    for (;;) {
        auto b =
            std::min_element(balls_.begin(), balls_.end(), [](const Drop& x, const Drop& y) { return x.at < y.at; });
        if (b == balls_.end() || b->at > now)
            break;
        const Drop d = *b;
        balls_.erase(b);
        land(d);
    }
    bool all = true;
    for (auto& w : who_)
        all &= !w.in || w.out || w.thrown >= ballsOf(round_);
    if (!late_ && now >= ends_ + kGrace) {
        late_ = true;
        news();
    }
    if ((all || late_) && balls_.empty())
        over(now);
}
}  // namespace atw
