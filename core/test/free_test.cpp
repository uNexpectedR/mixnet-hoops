// The free throw challenge's rules: rounds, points, the wind, shouts, the shootout, people who leave; and hearts.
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
            if (fails < 30) {                                                                                          \
                printf("FAIL %s:%d ", __FILE__, __LINE__);                                                             \
                printf(__VA_ARGS__);                                                                                   \
                printf("\n");                                                                                          \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

struct Told {
    Tell what;
    int a, n;
};

struct Line_ {  // a challenge and everything it has told
    FreeThrows f;
    std::vector<Told> t;
    bool there[4] = {};
    int64_t now = 1000;
    int changes = 0;

    Line_(int people, int seconds = 15, bool pairs = false) {
        for (int i = 0; i < people; i++)
            there[i] = true;
        f.here = [this](int i) { return there[i]; };
        f.tell = [this](Tell w, int a, int n) { t.push_back({w, a, n}); };
        f.changed = [this] { changes++; };
        if (pairs)
            f.side = [](int i) { return i & 1; };
        f.start(seconds, 5, now);
    }

    void run(int ms) {
        for (int i = 0; i < ms; i += 4) {
            now += 4;
            f.step(now);
        }
    }

    void on() {
        while (f.stage() != 1 && !f.done())
            run(4);
    }

    void ball(int id, bool in = true, bool clean = false, int ms = 1200) { f.thrown(id, in, clean, now + ms); }

    // all it has left
    void rest(int id, bool in, bool clean = false) {
        while (f.open(id))
            ball(id, in, clean);
    }

    int told(Tell w) const {
        int n = 0;
        for (auto& x : t)
            n += x.what == w;
        return n;
    }

    // so many in for each
    void round(std::initializer_list<int> in) {
        on();
        int id = 0;
        for (int k : in) {
            for (int i = 0; i < ballsOf(f.round()); i++)
                ball(id, i < k);
            id++;
        }
        while (f.stage() == 1)
            run(4);
    }
};

static void rounds() {
    Line_ r(2);
    CHECK(r.f.stage() == 0 && r.f.round() == 1 && !r.f.open(0) && r.told(kRoundOn) == 1, "announced");
    r.ball(0);
    CHECK(r.f.of(0).thrown == 0, "nobody throws while the round is announced");
    r.run(kTitleMs + 8);
    CHECK(r.f.stage() == 1 && r.f.open(0) && r.f.open(1) && !r.f.open(2) && r.told(kThrowOn) == 1, "it is on");
    r.ball(0, true, true);
    r.run(1000);
    CHECK(r.f.of(0).thrown == 1 && r.f.of(0).landed == 0 && r.f.of(0).points == 0, "on its way");
    r.run(300);
    CHECK(r.f.of(0).points == 2 && r.f.of(0).swish == 1, "a clean one in the first round: %d", r.f.of(0).points);
    r.ball(0);
    r.ball(0, false);
    CHECK(!r.f.open(0), "three balls");
    r.ball(0);
    CHECK(r.f.of(0).thrown == 3, "a fourth");
    r.run(1300);
    CHECK(r.f.of(0).points == 3 && r.f.of(0).made == 3 && r.f.of(0).got == 3 && r.f.of(0).perfect == 0, "%d points",
          r.f.of(0).points);
    CHECK(r.f.stage() == 1, "the other one is still at it");
    r.rest(1, true);
    r.run(1300);
    CHECK(r.f.stage() == 2 && r.told(kFullHouse) == 1 && r.f.of(1).perfect == 1 && r.f.of(1).shouts == 2 &&
              r.t.back().what == kRoundOver && r.t.back().a == 255,
          "three of three; as many points: nobody has the round");
    r.run(kDoneMs + 8);
    CHECK(r.f.round() == 2 && r.f.stage() == 0 && r.f.of(0).thrown == 0 && r.f.of(0).made == 0 && r.f.of(0).points == 3,
          "the next one");
    for (int k = 2; k <= kRounds; k++) {
        r.on();
        const int was = r.f.of(0).points;
        r.ball(0, true);
        r.rest(0, false);
        r.rest(1, false);
        while (r.f.stage() == 1)
            r.run(4);
        CHECK(r.f.of(0).points == was + k && r.t.back().a == 0 && r.t.back().n == k, "a basket in round %d is worth %d",
              k, r.f.of(0).points - was);
    }
    r.run(kDoneMs + 8);
    CHECK(r.f.done() && r.f.of(0).points == 3 + 2 + 3 + 4 + 5, "%d points", r.f.of(0).points);
    int most = 0;
    for (int k = 1; k <= kRounds; k++)
        most += kEach * (worthOf(k) + 1);
    CHECK(most == 60, "all of it: %d", most);
}

// nobody throws: the clock ends it. A ball in the air counts, and one let go in time may arrive a little late
static void clocks() {
    Line_ r(2, 12);
    r.on();
    r.run(12000 - 100);
    CHECK(r.f.stage() == 1, "still on");
    r.ball(0, true, false, 1400);
    r.run(100 + kGrace - 100);
    CHECK(r.f.open(1), "the news of a ball takes a while");
    r.ball(1, true, false, 900);
    r.run(200);
    CHECK(!r.f.open(1) && r.f.late() && r.f.stage() == 1, "too late");
    r.run(1000);
    CHECK(r.f.stage() == 2 && r.f.of(0).points == 1 && r.f.of(1).points == 1, "both count: %d %d", r.f.of(0).points,
          r.f.of(1).points);
    Line_ n(2, 12);
    int64_t t0 = n.now;
    while (!n.f.done() && n.now - t0 < 400000)
        n.run(40);
    CHECK(n.f.done() && n.f.round() == kRounds + kMostExtra && n.f.of(0).points == 0,
          "nobody ever throws: %d rounds, %d s", n.f.round(), (int)(n.now - t0) / 1000);
}

static void shootout() {
    Line_ r(3);
    for (int k = 0; k < kRounds; k++)
        r.round({2, 2, 1});
    r.run(kDoneMs + 8);
    CHECK(!r.f.done() && r.f.round() == 6 && twistOf(6) == kShootout && !r.f.of(0).out && !r.f.of(1).out &&
              r.f.of(2).out,
          "the two in front go on");
    r.on();
    CHECK(r.f.open(0) && r.f.open(1) && !r.f.open(2), "the third watches");
    const int was = r.f.of(0).points;
    r.ball(0, true, true);
    r.ball(1, true);
    r.run(1300);
    CHECK(r.f.stage() == 2 && r.f.of(0).points == was + 1 && r.f.of(1).points == was + 1, "a ball each, clean or not");
    r.run(kDoneMs + 8);
    CHECK(r.f.round() == 7 && !r.f.done(), "still level");
    r.round({1, 0});
    r.run(kDoneMs + 8);
    CHECK(r.f.done() && r.f.of(0).points == r.f.of(1).points + 1, "it is over");
    Line_ q(4, 15, true);
    for (int k = 0; k < kRounds; k++)
        q.round({2, 1, 0, 1});
    q.run(kDoneMs + 8);
    CHECK(q.f.sum(0) == q.f.sum(1) && !q.f.done() && !q.f.of(2).out && !q.f.of(3).out,
          "two against two: all four go on, %d %d", q.f.sum(0), q.f.sum(1));
    q.round({1, 1, 1, 0});
    q.run(kDoneMs + 8);
    CHECK(q.f.done(), "a side is in front");
}

static void shouts() {
    Line_ r(2);
    CHECK(!r.f.shout(0, r.now), "not before it's on");
    r.on();
    CHECK(r.f.of(0).shouts == 1 && r.f.shout(0, r.now) && r.told(kShouted) == 1 && r.f.of(0).shouts == 0,
          "one to begin with");
    CHECK(!r.f.shout(0, r.now + 5000) && !r.f.shout(7, r.now) && !r.f.shout(-1, r.now), "none left");
    for (int k = 0; k < kRounds; k++)
        r.round({3, 0});
    CHECK(r.f.of(0).shouts == kMostShouts && r.f.of(0).perfect == 5, "%d kept at most", r.f.of(0).shouts);
    Line_ q(2);
    q.round({3, 0});
    q.on();
    CHECK(q.f.shout(0, q.now) && !q.f.shout(0, q.now + 800) && q.f.shout(0, q.now + 1600), "not two at once");
}

static void leaving() {
    Line_ r(3);
    r.on();
    r.there[1] = false;
    r.run(8);
    CHECK(!r.f.done() && !r.f.of(1).in && !r.f.open(1), "two are left");
    r.rest(0, true);
    r.rest(2, false);
    r.run(1300);
    CHECK(r.f.stage() == 2, "nobody waits for one who has gone");
    r.there[2] = false;
    r.run(8);
    CHECK(r.f.done(), "alone");
    Line_ n(1);
    n.run(8);
    CHECK(n.f.done(), "nobody to throw against");
    Line_ p(4, 15, true);
    p.there[1] = p.there[3] = false;
    p.run(8);
    CHECK(p.f.done(), "a side has gone");
}

static void wind() {
    for (int s = 0; s < 256; s++)
        for (int k = 1; k <= kRounds + kMostExtra; k++)
            for (int b = 0; b < kEach; b++) {
                const int p = puffOf(k, s, b);
                CHECK(k == 2             ? std::abs(p) == b + 1
                      : k <= kRounds + 1 ? p == 0
                                         : std::abs(p) == 2 || std::abs(p) == 3,
                      "round %d ball %d: %d", k, b, p);
            }
    const Zone& z = zone(kLine);
    for (int w = -3; w <= 3; w++) {
        const Verdict still = judge({kLine, (uint16_t)z.best, 0, (int8_t)w}),
                      met = judge({kLine, (uint16_t)z.best, (int16_t)lean(w), (int8_t)w});
        CHECK(met.clean, "wind %d, met with %d", w, lean(w));
        CHECK(w == 0 || std::abs(w) == 1 || !still.in, "wind %d, not met", w);
        CHECK(w == 0 ? lean(w) == 0 : lean(w) * w < 0 && std::abs(lean(w)) < 800, "lean %d", lean(w));
    }
    CHECK(z.hi - z.lo > 70 && z.hi - z.lo < 110 && z.hi < 800 && z.lo > 500 && !judge({kLine, 1000, 0}).in &&
              !judge({kLine, 500, 0}).in,
          "in %d-%d, and neither a full bar nor a short one", z.lo, z.hi);
}

static void hearts() {
    Heart h;
    int64_t now = 1000;
    int n = 0;
    auto run = [&](int ms, double rest) {
        n = 0;
        for (int i = 0; i < ms; i += 4)
            n += h.step(now += 4, rest);
    };
    run(60000, 72);
    CHECK(n >= 71 && n <= 73, "%d beats in a minute", n);
    h.jolt(kShoutJolt);
    const double up = h.bpm;
    run(1000, 72);
    CHECK(h.bpm < up - 10 && h.bpm > 90, "calms down slowly: %.0f", h.bpm);
    run(9000, 72);
    CHECK(h.bpm < 75, "calm: %.0f", h.bpm);
    for (int i = 0; i < 20; i++)
        h.jolt(40);
    CHECK(h.bpm <= 185, "%.0f", h.bpm);
    while (!h.step(now += 4, 180)) {
    }
    const double at = std::fabs(h.knock(now));
    CHECK(at > 300 && at <= 340 && std::fabs(h.knock(now + 230)) < 50 && h.knock(now - 10) == 0,
          "a beat at %.0f: %.0f mm", h.bpm, at);
    Heart q;
    now = 5000;
    while (!q.step(now += 4, 72)) {
    }
    CHECK(std::fabs(q.knock(now)) < 40, "a calm one does no harm: %.0f", q.knock(now));
    int left = 0;
    for (int i = 0; i < 100; i++) {
        while (!q.step(now += 4, 90)) {
        }
        left += q.knock(now) < 0;
    }
    CHECK(left > 25 && left < 75, "to both sides: %d", left);
    CHECK(q.step(now + 1000000, 90) || true, "a long pause");
    CHECK(std::isfinite(q.bpm) && q.bpm > 60, "after a long pause: %.0f", q.bpm);
    for (int k = 1; k < 6; k++)
        CHECK(restOf(k) < restOf(k + 1), "round %d is no worse than the one before", k + 1);
}

static void bots() {  // whole games: they end, somebody wins, the levels differ
    double by[3] = {}, secs = 0;
    for (int l = 0; l < 3; l++)
        for (uint32_t s = 1; s <= 25; s++) {
            Match m(s * 977, 3, 15, l, 0, true);
            int64_t now = 1000, from = 0;
            m.join("Ada");
            while (m.phase() != kOver && now < 600000) {
                m.step(now += 4);
                if (!from && m.phase() == kGo)
                    from = now;
            }
            CHECK(m.phase() == kOver, "no end");
            secs += (double)(now - from) / 1000;
            for (int i = 1; i < kSeats; i++)
                by[l] += m.at(i).points;
            CHECK(m.at(0).points == 0 && m.at(0).place == kSeats, "points for watching");
        }
    printf("  bots by level: %.1f, %.1f, %.1f of 60 points; a game takes %.0f s\n", by[0] / 75, by[1] / 75, by[2] / 75,
           secs / 75);
    CHECK(by[0] * 5 < by[1] * 4 && by[1] * 5 < by[2] * 4 && by[0] / 75 > 15, "levels");
}

static void inMatch() {  // the match's side of it: when a ball counts, and how fast they come
    Match m(7, 0, 15, 1, 0, true);
    int64_t now = 1000;
    int told = 0, puffs = 0;
    m.released = [&](int, int, const Throw& t) {
        told++;
        puffs += t.puff != 0;
        CHECK(t.from == kLine, "from %d", t.from);
    };
    auto run = [&](int64_t ms) {
        for (int64_t e = now + ms; now < e; now += 4)
            m.step(now);
    };
    const int a = m.join("Ada"), b = m.join("Bob");
    CHECK(m.seconds() == 15, "%d s", m.seconds());
    while (m.phase() != kGo)
        run(4);
    CHECK(!m.shoot(a, 0, 0, 900, 0, 0, now), "before it is on");
    run(kTitleMs + 20);
    const int best = zone(kLine).best;
    CHECK(m.shoot(a, 0, 0, best, 0, 0, now) && !m.shoot(a, 1, 1, best, 0, 0, now), "one, but none for another game");
    int quick = 0;
    for (int i = 1; i < 3; i++)
        quick += m.shoot(a, 0, i, best, 0, 0, now);
    CHECK(quick < 2, "three at once");
    run(2200);
    m.shoot(a, 0, 2, best, 0, 0, now);
    run(1500);
    CHECK(m.throws().of(a).made == 7 && m.throws().of(a).points == 6 && !m.shoot(a, 0, 3, best, 0, 0, now), "%d points",
          m.throws().of(a).points);
    while (m.throws().round() < 2 || m.throws().stage() != 1)
        run(4);
    CHECK(m.throws().puff(b) == m.throws().puff(a) && m.throws().puff(a) != 0, "the same wind");
    m.shoot(b, 0, 0, best, lean(m.throws().puff(b)), 0, now);
    run(1500);
    CHECK(puffs == 1 && m.throws().of(b).points == 3, "met: %d", m.throws().of(b).points);
    CHECK(m.shout(b, now) && !m.shout(b, now + 3000), "a shout");
    m.leave(b);
    run(8);
    CHECK(m.phase() == kOver && m.at(a).place == 1 && m.at(a).points == 6, "whoever stays has won");
    (void)told;
}

int main() {
    rounds();
    clocks();
    shootout();
    shouts();
    leaving();
    wind();
    hearts();
    inMatch();
    bots();
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
