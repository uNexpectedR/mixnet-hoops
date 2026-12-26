// The rules: throws are the same every time, the bar is fair, the clock is the clock, and nobody shoots faster than a
// ball comes back.
#include "match.h"
#include <cmath>
#include <cstdio>
using namespace atw;
static int fails = 0, checks = 0;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        checks++;                                                                                                      \
        if (!(c)) {                                                                                                    \
            fails++;                                                                                                   \
            printf("FAIL %s:%d ", __FILE__, __LINE__);                                                                 \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static uint64_t mix(uint64_t h, double v) {
    union {
        double d;
        uint64_t u;
    } x;

    x.d = v;
    h ^= x.u;
    h *= 1099511628211ull;
    return h ^ h >> 29;
}

static void throws() {
    for (int s = 0; s < kSpots; s++) {
        const Zone& z = zone(s);
        CHECK(z.cleanHi - z.cleanLo >= 20 && z.hi - z.lo >= 40 && z.hi - z.lo <= 90, "spot %d: %d-%d, clean %d-%d", s,
              z.lo, z.hi, z.cleanLo, z.cleanHi);
        CHECK(z.lo > 400 && z.hi < 900, "spot %d: the mark is at the end of the bar", s);
        CHECK(judge({(uint8_t)s, (uint16_t)z.best, 0}).clean, "spot %d: the best throw isn't clean", s);
        CHECK(!judge({(uint8_t)s, 100, 0}).in && !judge({(uint8_t)s, (uint16_t)z.best, 600}).in,
              "spot %d: anything goes in", s);
        printf("  spot %d: in %d-%d, clean %d-%d, %d ms in the air\n", s, z.lo, z.hi, z.cleanLo, z.cleanHi,
               judge({(uint8_t)s, (uint16_t)z.best, 0}).ms);
    }
    CHECK(zone(0).best == zone(4).best && zone(1).best == zone(3).best, "left and right differ");
    // the same flights, bit for bit, on every machine: change this number only with the physics
    int longest = 0;
    uint64_t h = 14695981039346656037ull;
    for (int s = 0; s < kSpots; s++)
        for (int p = 0; p <= 1000; p += 20)
            for (int a = -kAimMost; a <= kAimMost; a += 125) {
                const Throw t{(uint8_t)s, (uint16_t)p, (int16_t)a};
                Ball b = thrown(t);
                while (!b.settled() && b.steps < kRate * 6)
                    step(b);
                CHECK(std::isfinite(b.p.x + b.p.y + b.p.z), "a ball is nowhere");
                longest = std::max(longest, b.steps * 1000 / kRate);
                h = mix(mix(mix(h, b.p.x), b.p.y), b.p.z);
            }
    CHECK(longest <= 3600, "a ball takes %d ms", longest);
    printf("  longest flight %d ms, all flights %016llx\n", longest, (unsigned long long)h);
    CHECK(h == 0x8c916003bca89658ull, "flights differ from the other machines'");
    uint64_t q = 14695981039346656037ull;
    int slow = 0;
    for (int w = -3; w <= 3; w++)
        for (int p = 0; p <= 1000; p += 20)
            for (int a = -kAimMost; a <= kAimMost; a += 125) {
                Ball b = thrown({kLine, (uint16_t)p, (int16_t)a, (int8_t)w});
                while (!b.settled() && b.steps < kRate * 6)
                    step(b);
                slow = std::max(slow, b.steps * 1000 / kRate);
                q = mix(mix(mix(q, b.p.x), b.p.y), b.p.z);
            }
    printf("  free throws and wind %016llx\n", (unsigned long long)q);
    CHECK(slow <= 3600, "a free throw takes %d ms", slow);
    CHECK(q == 0xa8122f941797c52full, "free throws differ from the other machines'");
}

static void games() {
    Match m(7, 0, 60);
    int64_t now = 1000;
    int told = 0;
    m.released = [&](int, int, const Throw&) { told++; };
    auto run = [&](int64_t ms) {
        for (int64_t e = now + ms; now < e; now += 16)
            m.step(now);
    };
    const int a = m.join("Ada");
    run(3000);
    CHECK(m.phase() == kWarm, "a game against nobody");
    int warm = 0;
    for (int i = 0; i < 100; i++)
        warm += m.shoot(a, 0, i % kShots, 700, 0, 0, now);
    CHECK(warm > 0 && warm < 6, "%d balls at once", warm);
    const int b = m.join("Bob");
    run(200);
    CHECK(m.phase() == kReady, "no countdown");
    CHECK(!m.shoot(a, 0, 0, 700, 0, 60000, now), "shot before the start");
    run(kReadyMs);
    CHECK(m.phase() == kGo, "no start");
    told = 0;
    int64_t left = m.left(now);
    CHECK(left > 59000 && left <= 60000, "%d s", (int)left / 1000);
    // Ada: every ball in, as quick as they come. Bob: one in, then nothing.
    CHECK(m.shoot(b, 0, 0, zone(0).best, 0, m.left(now), now), "Bob's shot");
    for (int n = 0; n < kShots; n++) {
        CHECK(m.shoot(a, 0, n, zone(spotOf(n)).best, 0, m.left(now), now), "ball %d", n);
        CHECK(!m.shoot(a, 0, n, 700, 0, m.left(now), now), "ball %d twice", n);
        if (n + 1 < kShots) {
            CHECK(!m.shoot(a, 0, n + 1, 700, 0, m.left(now), now), "ball %d too soon", n + 1);
        }
        run(waitAfter(n));
        if (n == 6)
            CHECK(!m.shoot(a, 1, n + 1, 700, 0, m.left(now), now), "a ball from another game");
    }
    CHECK(m.at(a).shots == kShots && Match::score(m.at(a).made) == 72, "%d points", Match::score(m.at(a).made));
    CHECK(!m.shoot(a, 0, 15, 700, 0, m.left(now), now), "a sixteenth ball");
    CHECK(told == kShots + 1, "told of %d balls", told);
    while (m.phase() == kGo)
        m.step(now += 16);
    CHECK(m.left(now) <= 0 && m.shoot(b, 0, 1, zone(0).best, 0, 40, now + 300),
          "a shot let go in time counts, late as the news is");
    CHECK(!m.shoot(b, 0, 2, zone(0).best, 0, -5, now + 300) && !m.shoot(b, 0, 2, zone(0).best, 0, 30000, now + 300),
          "a shot after the buzzer");
    run(kCountMs + 50);
    CHECK(m.phase() == kOver && m.at(a).points == 72 && m.at(b).points == 6 && m.at(a).place == 1 &&
              m.at(b).place == 2 && m.at(a).wins == 1,
          "result %d : %d", m.at(a).points, m.at(b).points);
    run(kOverMs + 50);
    CHECK(m.phase() == kReady && m.round() == 1, "no next game");
    m.leave(b);
    run(100);
    CHECK(m.phase() == kWarm, "counts down for one");
    CHECK(m.people() == 1, "people");
    for (int i = 0; i < 9; i++)
        m.join("x");
    CHECK(m.count() == kSeats, "%d in the game", m.count());
    // as many points: whoever was through sooner
    Match t(3, 0, 60);
    now = 1000;
    t.join("A");
    t.join("B");
    while (t.phase() != kGo)
        t.step(now += 16);
    for (int n = 0; n < kShots; n++)
        for (int i = 0; i < 2; i++) {
            const int64_t at = now + n * 2500 + i * 300;
            t.shoot(1 - i, 0, n, zone(spotOf(n)).best, 0, t.left(at), at);
        }
    now += 40000;
    while (t.phase() != kOver)
        t.step(now += 16);
    CHECK(t.at(0).points == t.at(1).points && t.at(0).points == 72 && t.at(1).place == 1, "a tie: %d %d", t.at(0).place,
          t.at(1).place);
}

// One person against bots decides when it goes on; several are given the time there is, or less if all want it.
static void again() {
    Match m(5, 2, 30);
    int64_t now = 1000;
    auto run = [&](int64_t ms) {
        for (int64_t e = now + ms; now < e; now += 16)
            m.step(now);
    };
    auto to = [&](Phase p) {
        for (int i = 0; i < 20000 && m.phase() != p; i++)
            m.step(now += 16);
        return m.phase() == p;
    };
    const int a = m.join("Ada");
    CHECK(to(kGo), "no start");
    m.again(a);
    CHECK(to(kOver), "no end");
    run(10 * kOverMs);
    CHECK(m.phase() == kOver && m.round() == 0, "it goes on by itself");
    m.again(a);
    run(32);
    CHECK(m.phase() == kReady && m.round() == 1 && m.left(now) <= kSoonMs, "phase %d", m.phase());
    CHECK(to(kOver), "no second end");
    const int b = m.join("Bob");
    run(1000);
    m.again(b);
    run(1000);
    CHECK(m.phase() == kOver, "one of two is enough");
    m.again(a);
    run(32);
    CHECK(m.phase() == kReady && m.round() == 2, "phase %d", m.phase());
    CHECK(to(kOver), "no third end");
    run(kOverMs + 50);
    CHECK(m.phase() == kReady && m.round() == 3, "nobody says a word: phase %d", m.phase());
}

// three for a basket, six for the gold one, and one more each from the fourth in a row on
static void points() {
    CHECK(Match::score(0) == 0 && Match::score(1) == 3 && Match::score(4) == 6 && Match::score(7) == 12, "%d %d %d",
          Match::score(1), Match::score(4), Match::score(7));
    CHECK(Match::score(15) == 16 && Match::score(0x17) == 15 && Match::score(0x77) == 24, "in a row: %d %d %d",
          Match::score(15), Match::score(0x17), Match::score(0x77));
    CHECK(Match::score(0x7fff) == 72, "all: %d", Match::score(0x7fff));
    int64_t avg[3] = {};
    for (int l = 0; l < 3; l++)
        for (uint32_t s = 1; s <= 25; s++) {
            Match m(s * 977, 3, 60, l);
            int64_t now = 1000;
            m.join("Ada");
            while (m.phase() != kOver)
                m.step(now += 16);
            for (int i = 1; i < kSeats; i++)
                avg[l] += m.at(i).points;
        }
    printf("  bots by level: %.1f, %.1f, %.1f points\n", (double)avg[0] / 75, (double)avg[1] / 75, (double)avg[2] / 75);
    CHECK(avg[0] * 5 < avg[1] * 4 && avg[1] * 5 < avg[2] * 4, "levels are alike");
}

static void bots() {
    int points = 0, all = 0, finished = 0;
    for (uint32_t s = 1; s <= 40; s++) {
        Match m(s * 977, 3, 60);
        int64_t now = 1000;
        m.join("Ada");
        while (m.phase() != kOver)
            m.step(now += 16);
        for (int i = 1; i < kSeats; i++) {
            points += m.at(i).points;
            all++;
            finished += m.at(i).shots == kShots;
        }
        CHECK(m.at(0).points == 0 && m.at(0).place == kSeats, "points for watching");
    }
    const double avg = (double)points / all;
    CHECK(avg > 20 && avg < 48, "bots make %.1f", avg);
    CHECK(finished > all * 9 / 10, "%d of %d bots got through", finished, all);
    printf("  bots: %.1f points on average, %d of %d threw every ball\n", avg, finished, all);
}

// Whoever has no name is called by their seat, bots too, and nobody is called the same.
static void names() {
    Match m(7, 3, 60);
    m.join("");
    m.join("Peer 3");
    for (int64_t now = 1000; m.count() < kSeats && now < 60000; now += 16)
        m.step(now);
    CHECK(m.at(0).name == "Peer 1" && m.at(1).name == "Peer 3", "%s, %s", m.at(0).name.c_str(), m.at(1).name.c_str());
    CHECK(m.at(2).bot && m.at(2).name == "Peer 5", "a second %s", m.at(2).name.c_str());
    CHECK(m.at(3).bot && m.at(3).name == "Peer 4", "%s", m.at(3).name.c_str());
    const int ada = m.join("Ada"), none = m.join("");
    CHECK(ada == 3 && m.at(3).name == "Ada" && none == 2 && m.at(2).name == "Peer 5", "in a bot's place: %d %s, %d %s",
          ada, m.at(3).name.c_str(), none, m.at(2).name.c_str());
}

int main() {
    throws();
    names();
    games();
    again();
    points();
    bots();
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
