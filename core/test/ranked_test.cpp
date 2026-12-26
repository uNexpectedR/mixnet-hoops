// The ranked game: the flight in whole numbers against the usual one, the rules, and gamekit's own checks of a game
// that is played again (testkit.h).
//   ranked_test [games]     WRITE_VECTORS=file: recorded games for the checker's comparison (verifier/check.sh)
#include "check.h"
#include "hoop.h"
#include "ranked_bot.h"
#include "record.h"
#include "testkit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace atw;
using nlohmann::json;
static int fails = 0, checks = 0;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        checks++;                                                                                                      \
        if (!(c)) {                                                                                                    \
            fails++;                                                                                                   \
            if (fails < 30) {                                                                                          \
                printf("FAIL %s:%d ", __FILE__, __LINE__);                                                             \
                printf(__VA_ARGS__);                                                                                   \
                printf("\n");                                                                                          \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

static std::string seed(int n) {
    char s[65];
    snprintf(s, sizeof s, "%064x", (unsigned)n * 2654435761u);
    return std::string(s).substr(32) + std::string(s).substr(0, 32);
}

static uint64_t mix(uint64_t h, int64_t v) { return (h ^ (uint64_t)v) * 1099511628211ull; }

static void flights() {
    int all = 0, same = 0;
    double apart = 0;
    uint64_t h = 14695981039346656037ull;
    for (int s = 0; s < kSpots; s++)
        for (int p = 0; p <= 1000; p += 4)
            for (int a = -300; a <= 300; a += 100) {
                exact::Throw t;
                t.x = (int)std::lround(spot(s).x * 1000);
                t.z = (int)std::lround(spot(s).z * 1000);
                t.power = p;
                t.aim = a;
                const Throw u{(uint8_t)s, (uint16_t)p, (int16_t)a};
                exact::Flight f = thrown(t);
                Ball b = thrown(u);
                while (!b.settled() && b.steps < kRate * 6) {
                    step(b);
                    step(f);
                    if (!b.touched && !f.touched)
                        apart =
                            std::max({apart, std::abs(b.p.x - (double)f.p.x / 1e9),
                                      std::abs(b.p.y - (double)f.p.y / 1e9), std::abs(b.p.z - (double)f.p.z / 1e9)});
                }
                all++;
                same += judge(u).in == judge(t).in && judge(u).clean == judge(t).clean;
                h = mix(mix(mix(h, f.p.x), f.p.y), f.p.z);
            }
    CHECK(apart < 0.001 && same == all, "%.2f mm from the usual flight, %d of %d end the same", apart * 1000, same,
          all);
    int longest = 0;
    for (int w = -3; w <= 3; w++)
        for (int p = 0; p <= 1000; p += 25)
            for (int a = -1500; a <= 1500; a += 125) {
                exact::Throw t;
                t.x = -6750;
                t.z = 200;
                t.power = p;
                t.aim = a;
                t.wind = w;
                const exact::Verdict v = judge(t);
                longest = std::max(longest, v.ms);
                h = mix(mix(h, v.ms), v.in);
                exact::Throw r = t;
                r.x = -t.x;
                r.aim = -a;
                r.wind = -w;
                CHECK(judge(r).ms == v.ms && judge(r).in == v.in, "the right corner isn't the left one: %d %d %d", p, a,
                      w);
            }
    CHECK(longest <= 3600, "a ball takes %d ms", longest);
    printf("  whole numbers: within %.2f mm, all flights %016llx\n", apart * 1000, (unsigned long long)h);
    CHECK(h == 0xfd7339071539f6a7ull, "flights differ from the other machines'");
}

// what is let go of at a tick, and what comes of it
static void rules() {
    Ranked g(seed(1), {});
    const Aimed a = best(g, 0);
    auto run = [&g](int64_t to, int in = -1) {
        while (g.tick() < to && !g.over()) {
            std::vector<int64_t> d;
            if (!g.queue().empty())
                d.push_back(g.chunks());
            CHECK(g.step(in, d).empty(), "a step at %lld", (long long)g.tick());
        }
    };
    const int most = Ranked::input(2, 1000, 1500);
    CHECK(most < 1000000 && g.step(most + 1, {}) != "" && g.step(-1, {0}) != "" && g.tick() == 0, "nonsense counts");
    run(100, Ranked::input(0, a.power, a.aim));
    run(kCountIn);
    CHECK(g.thrown() == 0 && g.readyAt() == kCountIn, "thrown while it is counted in");
    run(kCountIn + a.power / kTickMs);
    CHECK(g.thrown() == 0, "sooner than the bar fills");
    run(kCountIn + a.power / kTickMs + 1);
    CHECK(g.thrown() == 1 && g.shot(0).in && g.shot(0).clean && g.points() == 3, "the first: %d thrown, %d points",
          g.thrown(), g.points());
    const int64_t first = g.shot(0).at;
    run(first + 40, Ranked::input(2, 700, 0));
    CHECK(g.thrown() == 1, "the third before the second");
    run(first + 100 + 70, Ranked::input(1, 0, 0));
    CHECK(g.thrown() == 2 && g.shot(1).at == first + 100 && !g.shot(1).in && g.points() == 3, "a miss: at %lld",
          (long long)(g.shot(1).at - first));
    run(first + 285, Ranked::input(2, best(g, 2).power, best(g, 2).aim));
    CHECK(g.thrown() == 3 && g.points() == 9 && g.chunks() + (int64_t)g.queue().size() == 1, "gold: %d points",
          g.points());
    CHECK(g.readyAt() == g.shot(2).at + 160, "the walk");
    run(g.ends());
    CHECK(g.over() && !g.won() && g.why() == "time is up" && g.tick() == g.ends() && g.step(-1, {}) != "",
          "after the buzzer: %s", g.why().c_str());
    int64_t score = 0;
    CHECK(rankedSpec().score(g, score) && score == 9, "a score of %lld", (long long)score);

    // all in, with proofs that take their time
    Ranked q(seed(2), {});
    while (q.thrown() < kShots)
        CHECK(q.step(rankedBot(q), {}).empty(), "a step");
    CHECK(q.points() == 72 && q.through() && !q.over() && q.queue().size() == 4, "%d points", q.points());
    CHECK(!rankedSpec().score(q, score), "a score without its proofs");
    for (int i = 0; i < 4; i++)
        CHECK(!q.over() && q.step(-1, {i}).empty(), "proof %d", i);
    CHECK(q.over() && q.won() && q.why() == "all thrown" && q.summary()["row"] == 15, "%s", q.summary().dump().c_str());
}

// every game is as hard as the next, and none is like the next
static void draws() {
    std::vector<uint32_t> seen;
    int copied = 0, own = 0;
    std::vector<std::pair<int64_t, int>> last;
    for (int i = 0; i < 60; i++) {
        Ranked g(seed(i + 10), {});
        std::array<int, kSpots> w{}, b{};
        for (int s = 0; s < kSpots; s++) {
            w[(size_t)s] = std::abs(g.wind(s));
            b[(size_t)s] = g.back(s);
        }
        std::sort(w.begin(), w.end());
        std::sort(b.begin(), b.end());
        CHECK((w == std::array<int, kSpots>{0, 1, 1, 2, 3} && b == std::array<int, kSpots>{0, 100, 200, 300, 400}),
              "game %d is harder", i);
        seen.push_back(g.stateHash32());
        // the throws of the game before, once more
        Ranked c = g;
        size_t k = 0;
        while (!last.empty() && !c.through()) {
            const bool now = k < last.size() && last[k].first == c.tick();
            c.step(now ? last[k].second : -1, {});
            k += now;
        }
        copied += c.points();
        last.clear();
        while (!g.through()) {
            const int in = rankedBot(g);
            if (in >= 0)
                last.push_back({g.tick(), in});
            g.step(in, {});
        }
        own += g.points();
        CHECK(g.points() == 72, "game %d: only %d points", i, g.points());
    }
    std::sort(seen.begin(), seen.end());
    CHECK(std::unique(seen.begin(), seen.end()) - seen.begin() > 55, "games are alike");
    printf("  somebody else's throws make %.1f points, one's own %.1f\n", copied / 59., own / 60.);
    CHECK(copied / 59 < 22, "somebody else's throws make %.1f points", copied / 59.);
}

int main(int n, char** v) {
    flights();
    rules();
    draws();
    gk::test::Options o;
    o.params = RankedParams().toJson();
    o.bot = rankedBot;
    o.digestTicks = 120;
    o.games = n > 1 ? std::max(1, atoi(v[1])) : 6;
    o.minWins = o.games;
    if (const char* f = std::getenv("WRITE_VECTORS"))
        o.vectorsOut = f;
    fails += gk::test::run(rankedSpec(), o);
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
