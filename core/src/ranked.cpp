#include "ranked.h"
#include <algorithm>

namespace atw {
using nlohmann::json;

namespace {
constexpr std::array<int, kSpots> kWinds = {0, 1, 1, 2, 3}, kBacks = {0, 100, 200, 300, 400};
constexpr std::array<std::array<int, 2>, kSpots> kFeet = {
    {{-6750, 200}, {-5554, 4660}, {0, 7250}, {5554, 4660}, {6750, 200}}};
constexpr int kAimStep = 10, kAims = 2 * exact::kAimMost / kAimStep + 1, kPowers = exact::kPowerMost + 1;
constexpr int kInputs = kEach * kPowers * kAims;

bool whole(const json& j, const char* key, int64_t lo, int64_t hi, int64_t& out, std::string& why) {
    if (!j.contains(key))
        return true;
    if (!j[key].is_number_integer() || j[key].get<int64_t>() < lo || j[key].get<int64_t>() > hi) {
        why = std::string(key) + " must be a whole number from " + std::to_string(lo) + " to " + std::to_string(hi);
        return false;
    }
    out = j[key].get<int64_t>();
    return true;
}
}  // namespace

bool RankedParams::fromJson(const json& j, RankedParams& out, std::string& why) {
    if (!j.is_object()) {
        why = "params must be an object";
        return false;
    }
    int64_t seconds = out.seconds, par = out.par;
    if (!whole(j, "seconds", 30, 120, seconds, why) || !whole(j, "par", 1, 72, par, why) ||
        !whole(j, "minTicks", 0, 20000, out.minTicks, why))
        return false;
    out.seconds = (int)seconds;
    out.par = (int)par;
    return true;
}

Ranked::Ranked(const std::string& seedHex, const RankedParams& p) : p_(p), wind_(kWinds), back_(kBacks) {
    gk::Rng rng;
    rng.seed(seedHex);
    for (int i = kSpots - 1; i > 0; i--) {
        const int64_t a = rng.below(i + 1);
        const int64_t b = rng.below(i + 1);
        std::swap(wind_[(size_t)i], wind_[(size_t)a]);
        std::swap(back_[(size_t)i], back_[(size_t)b]);
    }
    for (int& w : wind_)
        if (rng.below(2))
            w = -w;
}

int Ranked::input(int ball, int power, int aim) {
    const int a = std::clamp(aim, -exact::kAimMost, exact::kAimMost) + exact::kAimMost;
    return (std::clamp(ball, 0, kShots - 1) % kEach * kPowers + std::clamp(power, 0, exact::kPowerMost)) * kAims +
           (a + kAimStep / 2) / kAimStep;
}

exact::Throw Ranked::from(int ball, int power, int aim) const {
    const size_t s = (size_t)spotOf(ball);
    // (every spot is about seven metres out)
    const int64_t x = kFeet[s][0], z = kFeet[s][1], far = s == 0 || s == 4 ? 6753 : 7250;
    return {(int)(x + x * back_[s] / far), (int)(z + z * back_[s] / far), power, aim, wind_[s]};
}

int64_t Ranked::readyAt() const {
    return thrown_ ? shots_[(size_t)thrown_ - 1].at + waitAfter(thrown_ - 1) / kTickMs : kCountIn;
}

std::string Ranked::step(int input, const std::vector<int64_t>& digests) {
    if (over_)
        return "the game is over";
    for (int64_t d : digests) {
        if (queue_.empty() || d != proofs_)
            return "a proof nobody asked for";
        queue_.erase(queue_.begin());
        proofs_++;
    }
    if (input >= 0) {
        if (input >= kInputs)
            return "not a throw";
        input_ = input;
    }
    if (input_ >= 0 && !through() && input_ / kAims / kPowers == thrown_ % kEach) {
        Shot s;
        s.at = tick_;
        s.power = input_ / kAims % kPowers;
        s.aim = input_ % kAims * kAimStep - exact::kAimMost;
        // the bar takes a second to fill: a throw that comes sooner waits for it
        if (tick_ >= readyAt() + s.power / kTickMs) {
            const exact::Verdict v = exact::judge(from(thrown_, s.power, s.aim));
            s.in = v.in;
            s.clean = v.clean;
            made_ |= (uint32_t)v.in << thrown_;
            shots_[(size_t)thrown_++] = s;
            if (thrown_ % kEach == 0 && thrown_ < kShots)
                queue_.push_back({tick_, stateHash32()});
        }
    }
    tick_++;
    over_ = through() && queue_.empty();
    return "";
}

uint32_t Ranked::stateHash32() const {
    uint32_t h = 0x811c9dc5u;
    auto mix = [&h](int64_t v) { h = (h ^ (uint32_t)v) * 16777619u; };
    mix(tick_);
    mix(proofs_);
    mix((int64_t)queue_.size());
    mix(thrown_);
    mix(made_);
    for (int i = 0; i < kSpots; i++) {
        mix(wind_[(size_t)i]);
        mix(back_[(size_t)i]);
    }
    for (int i = 0; i < thrown_; i++) {
        const Shot& s = shots_[(size_t)i];
        mix(s.at);
        mix(s.power);
        mix(s.aim);
        mix(s.clean);
    }
    return h;
}

json Ranked::summary() const {
    int in = 0, clean = 0, row = 0, best = 0;
    for (int i = 0; i < thrown_; i++) {
        const Shot& s = shots_[(size_t)i];
        in += s.in;
        clean += s.clean;
        row = s.in ? row + 1 : 0;
        best = std::max(best, row);
    }
    return {{"points", points()}, {"thrown", thrown_}, {"in", in}, {"clean", clean}, {"row", best}};
}

gk::Spec rankedSpec() {
    gk::Spec s;
    s.id = kRankedId;
    s.rulesVersion = kRankedRules;
    s.make = [](const std::string& seedHex, const json& params, gk::Limits& lim,
                std::string& why) -> std::unique_ptr<gk::Game> {
        RankedParams p;
        if (!RankedParams::fromJson(params, p, why))
            return nullptr;
        lim.goalChunks = kProofs;
        lim.minTicks = p.minTicks;
        lim.maxTicks = kCountIn + (int64_t)p.seconds * kRankedHz + kProofWait;
        lim.tickHz = kRankedHz;
        return std::make_unique<Ranked>(seedHex, p);
    };
    s.score = [](const gk::Game& g, int64_t& score) {
        if (!g.over())
            return false;
        score = static_cast<const Ranked&>(g).points();
        return score > 0;
    };
    s.scoreUnit = "points";
    return s;
}
}  // namespace atw
