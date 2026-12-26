#include "ranked_bot.h"
#include <map>
#include <tuple>

namespace atw {
Aimed best(const Ranked& g, int ball) {
    static std::map<std::tuple<int, int, int>, Aimed> known;
    exact::Throw t = g.from(ball, 0, 0);
    auto [at, fresh] = known.try_emplace({t.x, t.z, t.wind});
    if (!fresh)
        return at->second;
    const int wind = t.wind;
    int lo = -1, hi = -1;
    t.wind = 0;
    for (t.power = 500; t.power <= exact::kPowerMost; t.power += 2) {
        if (exact::judge(t).clean) {
            lo = lo < 0 ? t.power : lo;
            hi = t.power;
        } else if (lo >= 0)
            break;
    }
    t.wind = wind;
    t.power = (lo + hi) / 2;
    int left = 1, right = 0;
    for (t.aim = -exact::kAimMost; t.aim <= exact::kAimMost; t.aim += 20)
        if (exact::judge(t).clean) {
            left = left > right ? t.aim : left;
            right = t.aim;
        }
    return at->second = {t.power, (left + right) / 2};
}

int rankedBot(const gk::Game& game) {
    const Ranked& g = static_cast<const Ranked&>(game);
    if (g.through() || g.tick() != g.readyAt())
        return -1;
    const Aimed a = best(g, g.thrown());
    return Ranked::input(g.thrown(), a.power, a.aim);
}
}  // namespace atw
