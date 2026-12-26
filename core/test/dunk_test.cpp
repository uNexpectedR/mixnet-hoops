// The dunk contest's rules: keys, judges, the moves from the first step to the floor, and whose turn it is.
#include "dunk.h"
#include <cmath>
#include <cstdio>
#include <set>
using namespace atw;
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

static double far(const V3& a, const V3& b) {
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

static void keys() {
    for (int d = 0; d < kDunks; d++) {
        std::set<std::string> kinds;
        for (int s = 0; s < 256; s++) {
            const auto n = notes(d, (uint8_t)s);
            std::string k;
            CHECK((int)n.size() == dunk(d).keys && n[(size_t)dunk(d).jump].key == kUp && n.back().ms == slamAt(d),
                  "keys of %d", d);
            for (size_t i = 0; i < n.size(); i++) {
                k += (char)('0' + n[i].key);
                if (i)
                    CHECK(n[i].ms - n[i - 1].ms >= 300, "keys %d ms apart", n[i].ms - n[i - 1].ms);
                CHECK(n[i].key < 4, "only arrows");
            }
            kinds.insert(k);
        }
        CHECK(kinds.size() > 10, "dunk %d has only %zu patterns", d, kinds.size());
    }
}

static void judges() {
    for (int d = 0; d < kDunks; d++) {
        int lo[3] = {99, 99, 99}, hi[3] = {};
        const size_t n = (size_t)dunk(d).keys;
        for (int s = 0; s < 256; s++)
            for (int q = 0; q < 3; q++) {
                const Judged v = judged(d, (uint8_t)s, Hits(n, q == 0 ? 10 : q == 1 ? 70 : 130), false);
                CHECK(v.made, "a dunk on every key is in");
                lo[q] = std::min(lo[q], v.points);
                hi[q] = std::max(hi[q], v.points);
            }
        printf("  %-17s %zu keys: perfect %d-%d, good %d-%d, just %d-%d points\n", dunk(d).name, n, lo[0], hi[0], lo[1],
               hi[1], lo[2], hi[2]);
        CHECK(lo[0] > hi[1] - 2 && lo[1] > lo[2] && hi[0] <= 50, "order");
        Hits h(n, 0);
        h.back() = kMissed;
        const Judged less = judged(d, 7, h, false);
        CHECK(less.made && less.points < judged(d, 7, Hits(n, 0), false).points, "the last one missed: %d",
              less.points);
        h = Hits(n, kMissed);
        h[(size_t)dunk(d).jump] = 0;
        const Judged no = judged(d, 7, h, false);
        CHECK(!no.made && no.points < 25, "only the jump: %d", no.points);
        h = Hits(n, 0);
        h[(size_t)dunk(d).jump] = kMissed;
        CHECK(!judged(d, 7, h, false).made, "no jump");
        CHECK(judged(d, 7, Hits(n, 0), true).points <= judged(d, 7, Hits(n, 0), false).points - 3,
              "the same again is worth less");
        CHECK(!judged(d, 7, {}, false).made, "nothing pressed");
    }
    CHECK(judged(3, 1, Hits(7, 0), false).points == 50 && judged(3, 99, Hits(7, 0), false).points == 50,
          "the hardest one, perfect, is fifty");
}

static void moves() {
    const V3 shoulder{0.205, 1.50, 0.05};
    for (int d = 0; d < kDunks; d++)
        for (int made = 0; made < 2; made++) {
            {
                Move a = move(d, -kLeadMs - 600, made, 0.4);
                for (int ms = -kLeadMs - 596; ms <= 8; ms += 4) {
                    const Move b = move(d, ms, made, 0.4 * std::clamp((-ms - 300) / (kLeadMs - 600.), 0., 1.));
                    CHECK(far(world(a, a.ball), world(b, b.ball)) < 0.05 && b.ball.y > kBall - 0.02 &&
                              std::hypot(b.x - a.x, b.z - a.z) < 0.02 && b.jump == 0,
                          "dunk %d: not waiting quietly at %d ms", d, ms);
                    a = b;
                }
            }
            Move was = move(d, 0, made);
            auto ball = [&](const Move& m) { return m.held ? world(m, m.ball) : m.ball; };
            int when = 0;
            double fast = 0, quick = 0, reach = 0, grip = 0, high = 0;
            const int slam = slamAt(d);
            for (int ms = 4; ms < slam + 5000; ms += 4) {
                const Move m = move(d, ms, made);
                const double b = far(ball(m), ball(was)) / 0.004, p = std::hypot(m.x - was.x, m.z - was.z) / 0.004;
                if (b > fast) {
                    fast = b;
                    when = ms;
                }
                if (p > quick)
                    quick = p;
                high = std::max(high, m.jump);
                CHECK(ball(m).y >= kBall - 0.02 && m.jump >= -1e-9, "dunk %d: through the floor at %d ms (%.2f)", d, ms,
                      ball(m).y);
                if (m.held && ms > dunk(d).at[(size_t)dunk(d).jump] && ms < slam) {
                    const V3 h = m.right.w > 0.9 ? m.right.p : m.left.p;
                    grip = std::max(grip, far(h, m.ball));
                    if (m.right.w > 0.9)
                        reach = std::max(reach, far(m.right.p, V3{shoulder.x, shoulder.y + m.jump, shoulder.z}));
                }
                was = m;
            }
            const Move m = move(d, slam - 0.5, made);
            const V3 b = ball(m);
            CHECK(std::hypot(b.x, b.z) < 0.14 && std::fabs(b.y - 3.25) < 0.06,
                  "dunk %d isn't over the ring: %.2f %.2f %.2f", d, b.x, b.y, b.z);
            const Move end = move(d, slam + 3000, made);
            CHECK(end.jump == 0 && !end.held && end.through == (bool)made, "dunk %d: still up there", d);
            CHECK(fast < 16 && quick < 9, "dunk %d jumps: ball %.1f m/s, body %.1f m/s, at %d", d, fast, quick, when);
            CHECK(reach < 0.72 && grip < 0.34, "dunk %d: arm %.2f m, ball %.2f m from the hand", d, reach, grip);
            CHECK(high < 1.4 && high > 1.1, "jumps %.2f m", high);
            if (made)
                printf("  %-17s slam after %d ms, ball up to %.1f m/s, run up to %.1f m/s, arm %.2f m\n", dunk(d).name,
                       slam, fast, quick, reach);
        }
}

static void turns() {
    for (int level = 0; level < 3; level++) {
        double sum = 0;
        int in = 0, k = 0;
        for (uint32_t s = 1; s < 40; s++) {
            Contest c(3, level);
            c.here = [](int id) { return id != 2; };
            c.bot = [](int) { return true; };
            int64_t now = 1000, t0 = now;
            c.start(true, s * 71, now);
            std::vector<int> order;
            int no = -1;
            while (!c.done() && now < 600000) {
                c.step(now);
                if (c.turn().no != no && !c.done()) {
                    no = c.turn().no;
                    order.push_back(c.turn().id);
                }
                now += 16;
            }
            CHECK(order == (std::vector<int>{0, 1, 3, 0, 1, 3, 0, 1, 3}), "the order");
            for (int id : {0, 1, 3}) {
                CHECK(c.of(id).scores.size() == 3, "%zu dunks", c.of(id).scores.size());
                for (int p : c.of(id).scores) {
                    sum += p;
                    in += p >= 25;
                    k++;
                }
            }
            if (s == 1)
                printf("  nine dunks in %.0f s\n", (double)(now - t0) / 1000);
        }
        printf("  bots at level %d: %.1f points a dunk, %d%% in\n", level, sum / k, in * 100 / k);
        CHECK(in * 100 / k > 40 + level * 15, "level %d", level);
    }
    Contest c(2, 1);
    bool there[4] = {true, true, false, false};
    c.here = [&](int id) { return there[id]; };
    int64_t now = 5000;
    c.start(true, 3, now);
    const int no = c.turn().no;
    CHECK(c.turn().id == 0 && !c.pick(1, no, 0, now) && !c.pick(0, no + 1, 0, now) && !c.pick(0, no, 9, now) &&
              c.pick(0, no, 1, now) && !c.pick(0, no, 2, now),
          "picking");
    CHECK(c.turn().at == now + kLeadMs && !c.keys(0, no, {0}, now + 1020), "a key while it is counted in");
    now += kLeadMs;
    CHECK(!c.keys(0, no, {0}, now + 200), "a key before its time");
    CHECK(c.keys(0, no, {20}, now + 1020) && !c.keys(0, no, {20}, now + 1100) && !c.keys(0, no, {0, 0}, now + 1700) &&
              !c.keys(1, no, {20, 0}, now + 1700) && c.keys(0, no, {20, -30}, now + 1600),
          "keys");
    CHECK(!c.keys(0, no, Hits(9, 0), now + 9000), "too many");
    c.step(now + 3700);
    CHECK(c.turn().stage == 1, "judged too soon");
    c.step(now + 8000);
    CHECK(c.turn().stage == 2 && !c.turn().v.made && c.of(0).scores.size() == 1, "the clock doesn't stop");
    there[0] = false;
    c.step(now + 8100);
    CHECK(c.turn().id == 1, "gone, and still up");
    now += 8100;
    c.step(now + kPickMs + 5);
    CHECK(c.turn().stage == 1 && c.turn().dunk == 0, "whoever can't decide");
    there[1] = false;
    c.step(now + 20000);
    CHECK(c.done(), "nobody left");
}

int main() {
    keys();
    judges();
    moves();
    turns();
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
