// Whole games over a pretend internet: does everybody see every ball, does the final score agree, and does junk do any
// harm?
#include "play.h"
#include "rt_sim.h"
#include <cstdio>
using namespace sim;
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

struct Guest {
    std::unique_ptr<Node> n;
    std::unique_ptr<atw::Player> c;
    std::string closed;

    Guest(Box& b, uint8_t s, std::string name) {
        uint8_t seed[32];
        memset(seed, s, 32);
        Node::Events e;
        e.opened = [this, name](int) {
            c = std::make_unique<atw::Player>(name, [this](const Bytes& x, bool r) { n->send(0, x, r); });
            c->hello();
        };
        e.closed = [this](int, const std::string& w) {
            closed = w;
            c.reset();
        };
        e.message = [this, &b](int, const uint8_t* p, size_t k, bool r) {
            if (c)
                c->message(p, k, r, b.n->now);
        };
        n = std::make_unique<Node>(b, seed, e);
    }
};

struct World {  // a host who plays too, a relay, and guests behind their routers
    Net net;
    std::unique_ptr<Relay> relay;
    Box* hb;
    std::unique_ptr<Node> hn;
    std::unique_ptr<Host> h;
    std::unique_ptr<atw::Player> own;
    std::vector<std::unique_ptr<Guest>> g;
    Addr at;
    bool pilots = true;

    World(int bots, int seconds, Nat nat, int dunks = 0, bool line = false, bool teams = false) {
        Addr::parse("5.5.5.5:47700", at);
        relay = std::make_unique<Relay>(net.box("5.5.5.5:47700"), RelayConfig());
        hb = &net.box("192.168.1.10:5000", net.router(nat, "6.6.6.6"));
        uint8_t seed[32];
        memset(seed, 1, 32);
        Node::Events e;
        e.closed = [this](int p, const std::string&) { h->gone(p); };
        e.message = [this](int p, const uint8_t* d, size_t k, bool r) { h->message(p, d, k, r, net.now); };
        hn = std::make_unique<Node>(*hb, seed, e);
        h = std::make_unique<Host>(
            5, bots, seconds,
            [this](int p, const Bytes& b, bool r) {
                if (p == 0) {
                    if (own)
                        own->message(b.data(), b.size(), r, net.now);
                } else
                    hn->send(p, b, r);
            },
            0, 1, dunks, line, teams);
        own = std::make_unique<atw::Player>(
            "Hana", [this](const Bytes& b, bool r) { h->message(0, b.data(), b.size(), r, net.now); });
        own->hello();
        hn->addRelay(at);
        RoomAd a;
        a.game = "around_the_world";
        a.name = "x";
        hn->host(a);
    }

    Guest& guest(const char* name, Nat nat) {
        const int i = (int)g.size() + 1;
        g.push_back(std::make_unique<Guest>(net.box(("192.168." + std::to_string(i + 1) + ".20:5000").c_str(),
                                                    net.router(nat, ("7.7.7." + std::to_string(i)).c_str())),
                                            (uint8_t)(i + 1), name));
        Guest& x = *g.back();
        x.n->addRelay(at);
        x.n->browse("around_the_world");
        for (int k = 0; k < 40 && x.n->rooms().empty(); k++)
            run(200);
        CHECK(!x.n->rooms().empty(), "%s sees no game", name);
        if (!x.n->rooms().empty())
            x.n->join(x.n->rooms()[0]);
        for (int k = 0; k < 40 && !(x.c && x.c->in()); k++)
            run(200);
        CHECK(x.c && x.c->in(), "%s isn't in: %s", name, x.closed.c_str());
        return x;
    }

    void run(int ms, std::function<void()> each = nullptr) {
        for (int i = 0; i < ms; i += 2) {
            net.step(net.now + 2);
            relay->poll(net.now);
            hn->poll(net.now);
            h->poll(net.now);
            if (pilots)
                own->pilot(net.now);
            own->poll(net.now);
            for (auto& x : g) {
                x->n->poll(net.now);
                if (x->c && x->c->in()) {
                    if (pilots)
                        x->c->pilot(net.now);
                    x->c->poll(net.now);
                }
            }
            if (each)
                each();
        }
    }

    void more() {  // Hana presses "Play again"
        own->frame(net.now, json{{"again", own->frame(net.now, json::object())["round"]}});
    }

    bool until(Phase p, int most) {
        for (int i = 0; i < most && h->match().phase() != p; i += 20)
            run(20);
        return h->match().phase() == p;
    }
};

static std::string bits(const Shooter& d) {
    std::string s;
    for (int i = 0; i < kShots; i++)
        s += i < d.shots ? (d.made >> i & 1 ? '1' : '0') : '.';
    return s;
}

static void whole(const char* what, int delay, int jitter, double loss, Nat nat) {
    World w(0, 60, nat);
    w.net.delay = delay;
    w.net.jitter = jitter;
    w.net.loss = loss;
    Guest& a = w.guest("Ada", nat);
    if (!a.c)
        return;
    a.c->pilotLoose = 22;
    CHECK(w.until(kGo, 12000), "no start");
    size_t big = 0;
    int jumps = 0, seen = 0;
    double worst = 0;
    std::map<int, V3> last;
    std::map<int, int> lastId;
    int64_t lastAt = 0;
    // Ada watches Hana's balls: from the hand, all the way, without jumps
    const uint64_t in0 = a.n->stats(0).bytesIn;
    const int64_t t0 = w.net.now;
    int most = 0;
    for (int i = 0; i < 75000 && w.h->match().phase() != kCount; i += 2)
        w.run(2, [&] {
            if (w.net.now - lastAt < 16)
                return;
            lastAt = w.net.now;
            const json j = a.c->frame(w.net.now, json{{"rv", 0}});
            big = std::max(big, j.dump().size());
            int k = 0;
            std::map<int, V3> now;
            for (auto& b : j["balls"])
                if (b[0] != a.c->me() && !b[8] && !b[9]) {
                    const V3 p{b[1], b[2], b[3]};
                    now[k] = p;
                    if (last.count(k)) {
                        const double d =
                            std::sqrt((p.x - last[k].x) * (p.x - last[k].x) + (p.y - last[k].y) * (p.y - last[k].y) +
                                      (p.z - last[k].z) * (p.z - last[k].z));
                        if (d < 3)
                            worst = std::max(worst, d);
                        else
                            jumps++;
                    }
                    k++;
                }
            most = std::max(most, k);
            seen += k > 0;
            last = now;
        });
    const double kbit = (double)(a.n->stats(0).bytesIn - in0) * 8 / (double)(w.net.now - t0);
    CHECK(w.until(kOver, 8000), "no end");
    w.run(1500);
    const Match& m = w.h->match();
    const std::string h0 = bits(m.at(0)), h1 = bits(m.at(1));
    CHECK(m.at(0).shots == kShots && m.at(1).shots == kShots, "balls thrown: %d and %d", m.at(0).shots, m.at(1).shots);
    CHECK(worst < 0.5, "a ball jumps %.2f m", worst);
    CHECK(big < 9000, "frame of %zu", big);
    CHECK(seen > 800, "Hana's balls seen in %d frames", seen);
    {
        const json f = a.c->frame(w.net.now, json{{"rv", -1}}), g = w.own->frame(w.net.now, json::object());
        const int best = m.at(0).place == 1 ? 0 : 1;
        CHECK(f.contains("replay") && g.contains("replay") && f["ended"] == false, "no replay");
        if (f.contains("replay") && g.contains("replay")) {
            CHECK(f["replay"]["id"] == best && g["replay"]["id"] == best && f["replay"]["n"] == g["replay"]["n"],
                  "not the winner's ball");
            const std::string s = best ? h1 : h0;
            CHECK(s[(size_t)f["replay"]["n"].get<int>()] == '1' &&
                      s.find('1', (size_t)f["replay"]["n"].get<int>() + 1) == std::string::npos,
                  "not the last one in");
        }
        bool went = false;
        double low = 9;
        for (int i = 0; i < 260; i++) {
            w.run(16);
            const json r = a.c->frame(w.net.now, json::object());
            if (r.contains("replay") && r["balls"].size() == 1) {
                went |= r["balls"][0][8].get<bool>();
                low = std::min(low, r["balls"][0][2].get<double>());
            }
        }
        CHECK(went && low < 2.9, "it doesn't go in again (%.2f)", low);
        const json t = f["tally"]["0"];
        CHECK(t[0] == (int)std::count(h0.begin(), h0.end(), '1'), "%d in", t[0].get<int>());
    }
    CHECK(a.c->marks(0) == h0 && a.c->marks(1) == h1 && w.own->marks(0) == h0 && w.own->marks(1) == h1,
          "%s: scores differ: host %s %s, Ada %s %s, Hana %s %s", what, h0.c_str(), h1.c_str(), a.c->marks(0).c_str(),
          a.c->marks(1).c_str(), w.own->marks(0).c_str(), w.own->marks(1).c_str());
    w.run(1500);
    const json f = a.c->frame(w.net.now, json{{"rv", -1}});
    CHECK(f["ended"] == true && !f.contains("replay") && f["roster"].size() == 2 &&
              f["roster"][0]["score"] >= f["roster"][1]["score"],
          "the final standings");
    printf("  %-26s Hana %2d, Ada %2d; ping %3d ms, %.1f kbit/s, frames up to %zu bytes\n", what, m.at(0).points,
           m.at(1).points, a.n->stats(0).rtt, kbit, big);
}

// Before the end too: what you saw land is what the host counted, ball by ball.
static void live() {
    World w(0, 60, Nat::Cone);
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    w.until(kGo, 12000);
    w.run(25000);
    const std::string s = a.c->marks(0), h = bits(w.h->match().at(0));
    int landed = 0;
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] != '.') {
            landed++;
            CHECK(s[i] == h[i], "ball %zu", i);
        }
    CHECK(landed > 4, "%d balls landed", landed);
}

// Calling out: everybody hears it, and nobody can do it all the time.
static void calls() {
    World w(0, 60, Nat::Cone);
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    w.pilots = false;
    int heard = 0;
    for (int i = 0; i < 100; i++) {
        a.c->hands(json{{"charge", -1}, {"say", {{"n", i}, {"what", 2}}}});
        w.run(100);
        const json f = w.own->frame(w.net.now, json::object());
        for (auto& s : f["says"])
            if (s[0] == a.c->me() && s[1] == 2 && s[2].get<int>() < 100)
                heard++;
    }
    CHECK(heard >= 6 && heard <= 11, "heard %d times in 10 s", heard);
    const std::string words = "well thrown, that was a long one";
    a.c->chat(words);
    w.run(300);
    auto over = [&](Player& p) {
        const json f = p.frame(w.net.now, json::object());
        for (auto& s : f["says"])
            if (s[0] == a.c->me())
                return s[3].get<std::string>();
        return std::string("nothing");
    };
    CHECK(over(*w.own) == words && over(*a.c) == words, "written words aren't over their head: %s, %s",
          over(*w.own).c_str(), over(*a.c).c_str());
    {
        int said = 0;
        const json f = w.own->frame(w.net.now, json::object());
        for (auto& x : f["feed"])
            if (x.contains("chat"))
                said += x["chat"] == words && x["by"] == "Ada" ? 1 : 100;
        CHECK(said == 1, "and once in the chat history, with their name: %d", said);
    }
    w.run(6000);
    CHECK(over(*w.own) == "nothing", "still there");
}

// A whole contest: both see every dunk, the slam included, and count what the judges gave.
static void contest() {
    World w(0, 60, Nat::Cone, 2);
    w.net.delay = 40;
    w.net.jitter = 8;
    w.net.loss = 0.02;
    w.run(9000);
    {
        const json f = w.own->frame(w.net.now, json::object());
        CHECK(f["phase"] == kWarm && f["contest"]["id"] == 0, "alone: nothing to do");
    }
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    CHECK(w.until(kGo, 15000), "no start");
    std::map<int, int> seen[2];
    int through = 0;
    size_t big = 0;
    double most = 0;
    std::map<int, V3> last;
    int64_t at = 0;
    const int64_t t0 = w.net.now;
    for (int i = 0; i < 120000 && w.h->match().phase() == kGo; i += 2)
        w.run(2, [&] {
            if (w.net.now - at < 16)
                return;
            at = w.net.now;
            for (int k = 0; k < 2; k++) {
                const json j = (k ? a.c.get() : w.own.get())->frame(w.net.now, json::object()), &c = j["contest"];
                big = std::max(big, j.dump().size());
                if (!c.contains("id") || c["id"].is_null())
                    continue;
                CHECK(j["poses"].size() == 2 && j["flier"].size() == 12, "%zu people", j["poses"].size());
                if (c["points"].is_number())
                    seen[k][c["turn"]] = c["points"];
                if (k && c["id"] == 0 && j["balls"].size() && j["balls"][0][8] == true)
                    through++;
                const V3 p{j["balls"][0][1], j["balls"][0][2], j["balls"][0][3]};
                if (last.count(k) && c["stage"] == 1 && c["ms"].get<double>() > 100)
                    most = std::max(most, std::sqrt((p.x - last[k].x) * (p.x - last[k].x) +
                                                    (p.y - last[k].y) * (p.y - last[k].y) +
                                                    (p.z - last[k].z) * (p.z - last[k].z)));
                last[k] = p;
            }
        });
    const Match& m = w.h->match();
    CHECK(m.phase() == kOver && m.contest().of(0).scores.size() == 2 && m.contest().of(1).scores.size() == 2,
          "phase %d", m.phase());
    CHECK(seen[0].size() == 4 && seen[0] == seen[1], "seen %zu and %zu", seen[0].size(), seen[1].size());
    CHECK(through > 20 || m.contest().of(0).scores[0] < 25, "Hana's slams seen in %d frames", through);
    CHECK(most < 0.75, "the ball jumps %.2f m", most);
    CHECK(big < 4000, "frame of %zu", big);
    w.run(1500);
    for (int k = 0; k < 2; k++) {
        const json j = (k ? a.c.get() : w.own.get())->frame(w.net.now, json{{"rv", -1}});
        CHECK(j.contains("replay") && j["replay"]["id"] == (m.at(0).place == 1 ? 0 : 1) && j["ended"] == false,
              "no replay");
        for (auto& p : j["roster"])
            CHECK(p["score"] == m.at(p["id"]).points, "%d is %d", p["id"].get<int>(), p["score"].get<int>());
    }
    w.run(5000);
    CHECK(a.c->frame(w.net.now, json::object())["ended"] == true, "the standings");
    printf("  a contest: Hana %d, Ada %d in %.0f s; frames up to %zu bytes\n", m.at(0).points, m.at(1).points,
           (double)(w.net.now - t0 - 6500) / 1000, big);
    w.g.clear();
    w.run(30000);
    w.more();
    w.run(3000);
    CHECK(w.own->frame(w.net.now, json::object())["contest"]["id"] == 0, "alone again");
}

// Our own keys, as the view sends them: judged on the spot, and what doesn't belong is ignored.
static void hits() {
    World w(1, 60, Nat::Cone, 3);
    w.pilots = false;
    w.until(kGo, 15000);
    w.run(300);
    auto f = [&] { return w.own->frame(w.net.now, json::object())["contest"]; };
    json c = f();
    CHECK(c["id"] == 0 && c["stage"] == 0 && c["left"].get<int>() > 5000, "our turn");
    const int no = c["turn"];
    w.own->hands(json{{"pick", {{"turn", no + 1}, {"dunk", 2}}}});
    w.run(100);
    CHECK(f()["stage"] == 0, "a pick for another turn");
    w.own->hands(json{{"pick", {{"turn", no}, {"dunk", 2}}}});
    w.run(100);
    c = f();
    CHECK(c["stage"] == 1 && c["dunk"] == 2 && c["notes"].size() == 6, "picked");
    CHECK(c["ms"].get<double>() < -1800, "not counted in: %.0f ms", c["ms"].get<double>());
    json off = json::array();
    for (auto& n : c["notes"]) {
        while (f()["ms"].get<double>() < n[0].get<double>() - 5 && f()["stage"] == 1)
            w.run(10);
        off.push_back(12);
        w.own->hands(json{{"keys", {{"turn", no}, {"off", off}}}});
        w.run(4);
    }
    w.run(200);
    CHECK(w.h->match().contest().turn().stage == 2 && w.h->match().contest().turn().v.made &&
              w.h->match().contest().turn().v.points >= 45,
          "%d points", w.h->match().contest().turn().v.points);
    w.run(4500);
    c = f();
    CHECK(c["points"].is_number() && c["cards"].size() == 5 && c["scores"]["0"].size() == 1, "the judges");
    for (const char* q : {"{\"pick\":5}", "{\"pick\":{\"turn\":[],\"dunk\":1e99}}", "{\"keys\":{}}",
                          "{\"keys\":{\"turn\":1,\"off\":[1e300,null,\"a\",{}]}}"}) {
        w.own->hands(json::parse(q));
        w.run(50);
    }
    w.until(kOver, 200000);
    CHECK(w.h->match().contest().of(0).scores.size() == 3, "sitting still loses the dunk, not the game");
}

// A whole challenge: the rounds, everybody's balls and points and the wind are the same on both screens, and hearts
// beat.
static void challenge(int delay, double loss) {
    World w(0, 15, Nat::Cone, 0, true);
    w.net.delay = delay;
    w.net.jitter = delay / 5;
    w.net.loss = loss;
    w.run(6000);
    {
        const json f = w.own->frame(w.net.now, json::object());
        CHECK(f["phase"] == kWarm && f["free"]["stage"] == -1 && f["me"]["spot"] == kLine &&
                  f["me"]["n"].get<int>() > 1,
              "alone: warming up at the line");
    }
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    a.c->pilotLoose = 24;
    CHECK(w.until(kGo, 15000), "no start");
    int64_t at = 0;
    const int64_t t0 = w.net.now;
    size_t big = 0;
    int ghosts = 0, frames = 0, same = 0, bare = 0, beats = 0, knocks = 0, wind = 0, bad = 0, lastBeat = -1, most = 0;
    std::map<int, V3> was;
    double worst = 0;
    std::map<int, std::string> seen[2];
    std::map<int, int> puffs[2];
    for (int i = 0; i < 400000 && w.h->match().phase() == kGo; i += 2)
        w.run(2, [&] {
            if (w.net.now - at < 16)
                return;
            at = w.net.now;
            int pts[2][2] = {};
            for (int k = 0; k < 2; k++) {
                const json j = (k ? a.c.get() : w.own.get())->frame(w.net.now, json::object()), &f = j["free"];
                big = std::max(big, j.dump().size());
                bare += j["phase"] == kGo && f["round"] == 0;
                if (f["stage"] == -1 || !f["rows"].contains("1"))
                    return;
                for (int p = 0; p < 2; p++)
                    pts[k][p] = f["rows"][std::to_string(p)]["points"];
                const int round = f["round"];
                if (f["stage"] == 1 && f["puff"] != 0) {
                    wind++;
                    const int key = round * 10 + f["cast"].get<int>();
                    if (puffs[k].count(key) && puffs[k][key] != f["puff"])
                        bad++;
                    puffs[k][key] = f["puff"];
                }
                if (f["stage"] == 2)
                    for (int p = 0; p < 2; p++)
                        seen[k][round * 10 + p] = f["rows"][std::to_string(p)]["marks"];
                if (k) {
                    if (f["beats"] != lastBeat) {
                        lastBeat = f["beats"];
                        beats++;
                    }
                    knocks = std::max(knocks, std::abs(f["knock"].get<int>()));
                    most = std::max(most, f["rows"]["0"]["bpm"].get<int>());
                    std::map<int, V3> now;
                    int q = 0;
                    for (auto& b : j["balls"])
                        if (b[0] == 0 && !b[8] && !b[9]) {
                            ghosts++;
                            const V3 p{b[1], b[2], b[3]};
                            if (was.count(q)) {
                                const double d = std::hypot(std::hypot(p.x - was[q].x, p.y - was[q].y), p.z - was[q].z);
                                if (d < 3)
                                    worst = std::max(worst, d);
                            }
                            now[q++] = p;
                        }
                    was = now;
                }
            }
            frames++;
            same += pts[0][0] == pts[1][0] && pts[0][1] == pts[1][1];
        });
    const FreeThrows& f = w.h->match().throws();
    CHECK(w.h->match().phase() == kOver && f.done() && f.round() >= kRounds, "round %d", f.round());
    CHECK(ghosts > 300 && worst < 0.5, "Hana's balls in %d frames, a ball jumps %.2f m", ghosts, worst);
    CHECK(same > frames * 9 / 10, "points are the same in %d of %d frames", same, frames);
    CHECK(big < 4500, "frame of %zu", big);
    CHECK(bare == 0, "it is on in %d frames, but no round yet", bare);
    CHECK(beats > 100 && knocks > 90 && most > 95, "%d beats, up to %d mm, Hana's heart up to %d", beats, knocks, most);
    CHECK(wind > 100 && bad == 0, "wind in %d frames, %d changes", wind, bad);
    for (auto& [key, p] : puffs[0])
        CHECK(!puffs[1].count(key) || puffs[1][key] == p, "another wind for each");
    for (auto& [key, s] : seen[0])
        CHECK(seen[1].count(key) && seen[1][key] == s, "round %d, player %d: %s and %s", key / 10, key % 10, s.c_str(),
              seen[1][key].c_str());
    CHECK((int)seen[0].size() >= 2 * kRounds, "%zu results seen", seen[0].size());
    w.run(1500);
    for (int k = 0; k < 2; k++) {
        const json j = (k ? a.c.get() : w.own.get())->frame(w.net.now, json{{"rv", -1}});
        for (auto& p : j["roster"])
            CHECK(p["score"] == f.of(p["id"]).points, "%d has %d on screen %d", p["id"].get<int>(),
                  p["score"].get<int>(), k);
        CHECK(j["free"]["stage"] == 3 && j.contains("replay") &&
                  j["replay"]["id"] == (w.h->match().at(0).place == 1 ? 0 : 1),
              "no replay");
    }
    w.run(5500);
    CHECK(a.c->frame(w.net.now, json::object())["ended"] == true, "the standings");
    printf("  free throws, %d ms: %d:%d in %.0f s and %d rounds, points the same in %d%% of frames, beats knock up to "
           "%d mm; frames up to %zu bytes\n",
           delay, f.of(0).points, f.of(1).points, (double)(w.net.now - t0 - 7000) / 1000, f.round(),
           same * 100 / std::max(1, frames), knocks, big);
    w.until(kGo, 30000);
    w.run(2000);
    CHECK(w.h->match().throws().round() == 1 && w.h->match().throws().of(0).points == 0, "a new one");
    w.g.clear();
    w.run(30000);
    w.more();
    w.run(3000);
    CHECK(w.h->match().people() == 1, "still two");
    w.until(kWarm, 60000);
    CHECK(w.h->match().phase() == kWarm, "alone again");
}

// A shout: the others' hearts jump and it is over the head of whoever shouts, once for each they have. Nothing happens
// to themselves or a partner.
static void shouting() {
    for (int pairs = 0; pairs < 2; pairs++) {
        World w(0, 15, Nat::Cone, 0, true, pairs);
        w.net.delay = 30;
        w.run(300);
        Guest& a = w.guest("Ada", Nat::Cone);
        if (!a.c)
            return;
        const int A = a.c->me();
        w.run(400);
        if (pairs) {
            w.own->frame(w.net.now, json{{"side", 0}});
            a.c->frame(w.net.now, json{{"side", 0}});
        }
        CHECK(w.until(kGo, 15000), "no start");
        while (w.h->match().throws().stage() != 1)
            w.run(20);
        w.pilots = false;
        w.run(3000);
        auto bpm = [&](Player& p) { return p.frame(w.net.now, json::object())["free"]["bpm"].get<int>(); };
        const int mine = bpm(*a.c), hers = bpm(*w.own);
        a.c->hands(json{{"charge", -1}, {"shout", 0}});
        a.c->hands(json{{"charge", -1}, {"shout", 1}});
        w.run(150);
        const int up = bpm(*w.own) - hers;
        if (pairs)
            CHECK(w.h->match().side(0) == w.h->match().side(A) && up < 12, "a partner's heart: %d more", up);
        else
            CHECK(up > 25, "%d more", up);
        CHECK(bpm(*a.c) <= mine + 4, "our own: %d, %d", mine, bpm(*a.c));
        bool over = false;
        const json says = w.own->frame(w.net.now, json::object())["says"];
        for (auto& s : says)
            over |= s[0] == A && !s[3].get<std::string>().empty();
        CHECK(over, "nothing over Ada's head");
        CHECK(a.c->frame(w.net.now, json::object())["free"]["shouts"] == 0, "none left");
        w.run(2500);
        const int before = bpm(*w.own);
        a.c->hands(json{{"charge", -1}, {"shout", 2}});
        w.run(150);
        CHECK(bpm(*w.own) <= before + 2, "a second one");
    }
}

static void people() {
    // in the middle of a game
    World w(0, 45, Nat::Cone);
    Guest& a = w.guest("Ada", Nat::Cone);
    w.until(kGo, 12000);
    w.run(12000);
    Guest& b = w.guest("Bob", Nat::Cone);
    if (!a.c || !b.c)
        return;
    w.run(2500);
    const std::string s = b.c->marks(0), h = bits(w.h->match().at(0));
    int k = 0;
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] != '.') {
            k++;
            CHECK(s[i] == h[i], "Bob's ball %zu", i);
        }
    CHECK(k > 3, "Bob sees %d of the balls before him", k);
    CHECK(b.c->frame(w.net.now, json::object())["me"]["can"] == false, "Bob shoots in a game he isn't in");
    w.until(kOver, 60000);
    CHECK(w.h->match().at(2).place == 0, "Bob has a place");
    w.until(kGo, 30000);
    CHECK(w.h->match().at(2).playing, "Bob isn't in the next game");
    w.g.pop_back();
    w.until(kOver, 60000);
    w.g.clear();
    w.run(30000);
    w.more();
    w.run(3000);
    CHECK(w.h->match().people() == 1, "%d people left", w.h->match().people());
    w.until(kWarm, 40000);
    w.run(300);
    CHECK(w.own->frame(w.net.now, json::object())["phase"] == kWarm, "Hana isn't warming up");
}

static void looks() {
    World w(1, 60, Nat::Cone);
    w.net.delay = 40;
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    w.pilots = false;
    auto see = [&](int mine, int hers, int ms) {
        for (int i = 0; i < ms; i += 20) {
            w.own->frame(w.net.now, json{{"look", mine}});
            a.c->frame(w.net.now, json{{"look", hers}});
            w.run(20);
        }
    };
    see(3, 1, 1200);
    const int A = a.c->me();
    CHECK(A > 0, "no seat");
    if (A < 1)
        return;
    for (auto* p : {w.own.get(), a.c.get()})
        CHECK(p->look(0) == 3 && p->look(A) == 1, "looks %d %d", p->look(0), p->look(A));
    w.run(9000);
    int bot = -1;
    for (int i = 0; i < kSeats; i++)
        if (w.h->match().at(i).used && w.h->match().at(i).bot)
            bot = i;
    CHECK(bot >= 0, "no bot");
    if (bot < 0)
        return;
    const int b = w.own->look(bot);
    CHECK(b != 3 && b != 1, "the bot looks like somebody: %d", b);
    see(b, 1, 1200);
    CHECK(a.c->look(0) == b && a.c->look(bot) != b && a.c->look(bot) != 1, "after a change: %d, bot %d", a.c->look(0),
          a.c->look(bot));
    see(2, 2, 1200);
    CHECK(a.c->look(0) == 2 && a.c->look(A) == 2, "two people may look the same");
    const uint64_t in0 = a.n->stats(0).bytesIn;
    for (int i = 0; i < 300; i++)
        see(2, i % 2, 20);
    const double kbit = (double)(a.n->stats(0).bytesIn - in0) * 8 / 6000;
    see(2, 0, 1200);
    CHECK(w.own->look(A) == 0 && a.c->look(A) == 0, "the last one counts");
    CHECK(kbit < 40, "%.0f kbit/s of it", kbit);
    for (const char* q : {"{\"look\":9}", "{\"look\":-4}", "{\"look\":\"x\"}", "{\"look\":1e99}"}) {
        w.own->frame(w.net.now, json::parse(q));
        w.run(40);
    }
    for (int i = 0; i < kSeats; i++)
        CHECK(w.h->match().at(i).look >= 0 && w.h->match().at(i).look < kLooks, "look %d", w.h->match().at(i).look);
    printf("  looks: the same for everyone; changing all the time costs %.1f kbit/s\n", kbit);
}

// Two against two over the network: everybody sees the same sides, and the winners are the same pair everywhere.
static void pairs(bool line) {
    World w(0, 30, Nat::Cone, 0, line, true);
    w.net.delay = 40;
    w.net.loss = 0.01;
    w.run(300);
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    const int A = a.c->me();
    CHECK(A == 3, "Ada at %d", A);
    auto roster = [&](atw::Player& p, int side) {
        json j = p.frame(w.net.now, json{{"rv", -1}, {"side", side}});
        std::map<int, int> m;
        for (auto& x : j["roster"]) {
            m[x["id"]] = x["side"];
            CHECK(x["color"] == x["side"], "colour");
        }
        CHECK(j["teams"] == true, "teams");
        return m;
    };
    roster(*w.own, 0);
    roster(*a.c, 0);
    w.run(1500);
    auto h = roster(*w.own, 0), g = roster(*a.c, 0);
    CHECK(h.size() == 4 && h == g && h[0] == 0 && h[A] == 0, "together: %zu, %d and %d", h.size(), h[0], h[A]);
    int n = 0;
    for (auto& [i, k] : h)
        n += k;
    CHECK(n == 2, "two and two");
    CHECK(w.until(kGo, 12000), "no start");
    for (int i = 0; i < 400000 && w.h->match().phase() != kOver; i += 40)
        w.run(40);
    CHECK(w.h->match().phase() == kOver, "no end");
    w.run(6500);
    const json x = w.own->frame(w.net.now, json{{"rv", -1}})["roster"],
               y = a.c->frame(w.net.now, json{{"rv", -1}})["roster"];
    CHECK(x[0]["side"] == x[1]["side"] && x[2]["side"] == x[3]["side"] && x[0]["side"] != x[2]["side"] &&
              y[0]["side"] == x[0]["side"],
          "the winners");
    if (x[0]["side"] == 0)
        CHECK(x[0]["me"] == true && y[0]["me"] == true, "each of them has won");
    printf("  two against two, %s: %s\n", line ? "free throws" : "shots",
           x[0]["side"] == 0 ? "Hana and Ada won" : "the bots won");
}

// Into a running game of two against two: at once, in a bot's place, with what it has; and a bot plays on for whoever
// goes.
static void inside(bool line) {
    World w(0, line ? 20 : 60, Nat::Cone, 0, line, true);
    w.net.delay = 40;
    CHECK(w.until(kGo, 14000), "no start");
    w.run(9000);
    const atw::Match& m = w.h->match();
    CHECK(m.phase() == kGo && m.count() == 4, "running");
    // in the free throws without a name: called as the bot was
    auto told = [&](const std::string& what) {
        return w.own->frame(w.net.now, json::object())["feed"].dump().find(what) != std::string::npos;
    };
    Guest& a = w.guest(line ? "Player" : "Ada", Nat::Cone);
    if (!a.c)
        return;
    const int A = a.c->me();
    const std::string name = line ? "Peer " + std::to_string(A + 1) : "Ada";
    w.run(400);
    CHECK(m.at(A).playing && !m.at(A).bot && m.at(A).name == name && m.at(A).shots > 0, "%s plays: %d thrown",
          m.at(A).name.c_str(), m.at(A).shots);
    CHECK(told("\"join\":\"" + name) && (!line || !told("\"left\"")), "%s's coming isn't told", name.c_str());
    const int had = m.at(A).shots, pts = m.throws().of(A).points;
    const json j = a.c->frame(w.net.now, json::object());
    CHECK(j["me"]["n"] == had, "the next ball is %d, not %d", had, j["me"].value("n", -1));
    if (line)
        CHECK(j["free"]["rows"][std::to_string(A)]["points"] == pts || pts != m.throws().of(A).points, "its points");
    w.run(line ? 12000 : 6000);
    const bool on = m.phase() == kGo;
    if (on)
        CHECK(m.at(A).shots != had, "Ada throws");
    const int thrown = m.at(A).shots;
    const Phase at = m.phase();
    CHECK(w.h->info().size() <= 40, "%s", w.h->info().c_str());
    w.g.pop_back();
    for (int i = 0; i < 40000 && !m.at(A).bot && m.phase() == at; i += 200)
        w.run(200);
    if (m.phase() == kGo) {
        CHECK(m.at(A).bot && m.at(A).playing && (line || m.at(A).name != "Ada") && m.at(A).shots >= thrown,
              "a bot plays on: %s", m.at(A).name.c_str());
        w.run(1500);
        CHECK(told("\"left\":\"" + name), "%s's going isn't told", name.c_str());
        for (int i = 0; i < 4; i++)
            for (int k = 0; k < i; k++)
                CHECK(m.at(i).name != m.at(k).name, "two %s", m.at(i).name.c_str());
    }
    for (int i = 0; i < 400000 && m.phase() != kOver; i += 200)
        w.run(200);
    CHECK(m.phase() == kOver, "no end");
    printf("  into a running game, %s: in with %d thrown, %d by the time Ada goes\n", line ? "free throws" : "shots",
           had, thrown);
}

// What the others do is seen: how far their bar is, and where they aim. And it moves as a bar does, not in twelve jumps
// a second.
static void bars() {
    World w(0, 30, Nat::Cone, 0, true);
    w.net.delay = 40;
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    CHECK(w.until(kGo, 15000), "no start");
    w.pilots = false;
    w.run(4000);
    // Ada fills her bar, and it comes down again
    int seen = 0, aimed = 0, most = 0, was = -1, worst = 0;
    const int64_t t0 = w.net.now;
    while (w.net.now - t0 < 4000) {
        const int t = (int)((w.net.now - t0) % 2000), c = t < 1000 ? t : 2000 - t;
        a.c->hands(json{{"charge", c}, {"aim", 600}});
        w.run(16);
        const json f = w.own->frame(w.net.now, json::object());
        for (auto& x : f["who"])
            if (x[0] == a.c->me()) {
                const int k = x[3];
                if (k >= 0) {
                    seen++;
                    most = std::max(most, k);
                    if (was >= 0)
                        worst = std::max(worst, std::abs(k - was));
                }
                was = k;
                if (std::abs(x[4].get<int>() - 600) < 13)
                    aimed++;
            }
    }
    CHECK(seen > 180 && most > 900, "Ada's bar: %d frames, up to %d", seen, most);
    CHECK(aimed > 180, "where she aims: %d frames", aimed);
    CHECK(worst < 190, "it jumps by %d", worst);
    a.c->hands(json{{"charge", -1}});
    w.run(600);
    const json still = w.own->frame(w.net.now, json::object());
    for (auto& x : still["who"])
        if (x[0] == a.c->me())
            CHECK(x[3] == -1, "it stays at %d", x[3].get<int>());
    printf("  somebody else's bar: %d frames, up to %d, steps up to %d\n", seen, most, worst);
}

// The free throws' own news comes for certain, the ten a second need not: everybody's row is there from the first
// moment, whichever is first.
static void begins() {
    for (int late = 0; late < 2; late++) {
        World w(0, 15, Nat::Cone, 0, true);
        Guest& a = w.guest("Ada", Nat::Cone);
        if (!a.c)
            return;
        w.pilots = false;
        std::vector<Bytes> kept;
        bool hold = false;
        CHECK(w.until(kReady, 9000), "not ready");
        w.run(3000);
        atw::Player p("Eve", [](const Bytes&, bool) {});
        Host h(
            7, 0, 15,
            [&](int, const Bytes& b, bool r) {
                if (hold && !r)
                    kept.push_back(b);
                else
                    p.message(b.data(), b.size(), r, w.net.now);
            },
            0, 1, 0, true);
        atw::Player q("Tom", [](const Bytes&, bool) {});
        (void)q;
        auto hello = [&](int peer, const char* n) {
            gk::rt::Writer m;
            m.u8('H').u8(kPlayProto).str(n, 20);
            h.message(peer, m.b.data(), m.b.size(), true, w.net.now);
        };
        hello(1, "Eve");
        auto go = [&](int ms) {
            for (int i = 0; i < ms; i += 10) {
                w.net.now += 10;
                h.poll(w.net.now);
                p.poll(w.net.now);
            }
        };
        go(500);
        hello(2, "Tom");
        go(3000);
        hold = late;
        for (int i = 0; i < 12000 && h.match().phase() != kGo; i += 10)
            go(10);
        go(late ? 600 : 100);
        hold = false;
        go(200);
        const json f = p.frame(w.net.now, json::object());
        CHECK(f["phase"] == kGo && f["free"]["round"] == 1 && f["free"]["rows"].size() == 2 &&
                  f["free"]["rows"]["0"]["in"] == true && f["free"]["rows"]["1"]["in"] == true,
              "%s: round %d at the start", late ? "the news of the start is late" : "in order",
              f["free"]["round"].get<int>());
    }
}

// The end of a game: whoever has seen enough skips the replay on their own screen, and the next game starts as soon as
// everybody wants it. Nobody alone is rushed into one.
static void next() {
    World w(0, 30, Nat::Cone);
    Guest& a = w.guest("Ada", Nat::Cone);
    if (!a.c)
        return;
    const atw::Match& m = w.h->match();
    CHECK(w.until(kGo, 14000), "no start");
    const int round = a.c->frame(w.net.now, json::object())["round"];
    a.c->frame(w.net.now, json{{"again", round}, {"skip", round}});
    CHECK(w.until(kOver, 60000), "no end");
    w.run(1500);
    json f = a.c->frame(w.net.now, json{{"skip", round - 1}, {"again", round - 1}});
    CHECK(f.contains("replay") && f["ended"] == false && !f.contains("next"), "asked for too soon, and it counts");
    f = a.c->frame(w.net.now, json{{"skip", round}});
    json own = w.own->frame(w.net.now, json::object());
    CHECK(!f.contains("replay") && f["ended"] == true && f["pause"] == false && f["next"]["asked"] == false &&
              f["next"]["waits"].size() == 2 && f["next"]["left"] > 9000,
          "the replay isn't skipped: %s", f.value("next", json()).dump().c_str());
    CHECK(own.contains("replay"), "skipped for the others, too");
    a.c->frame(w.net.now, json{{"again", round}});
    w.run(400);
    f = a.c->frame(w.net.now, json{{"again", round}});
    own = w.own->frame(w.net.now, json{{"skip", round}});
    CHECK(m.phase() == kOver && f["next"]["asked"] == true && f["next"]["waits"] == json::array({0}) &&
              own["next"]["waits"] == json::array({0}) && own["next"]["asked"] == false,
          "who is waited for: %s, %s", f["next"].dump().c_str(), own["next"].dump().c_str());
    w.own->frame(w.net.now, json{{"again", round}});
    w.run(400);
    CHECK(m.phase() == kReady && m.left(w.net.now) <= kSoonMs, "both want it, and it doesn't start");
    CHECK(w.until(kGo, 5000) && a.c->frame(w.net.now, json::object())["ended"] == false, "no next game");
    // Ada goes: Hana ends up alone with nobody, the clock doesn't push
    CHECK(w.until(kOver, 60000), "no second end");
    w.g.clear();
    w.run(60000);
    own = w.own->frame(w.net.now, json::object());
    CHECK(m.people() == 1 && m.phase() == kOver && own["ended"] == true && own["next"]["left"] == -1,
          "phase %d after a minute: %s", m.phase(), own.value("next", json()).dump().c_str());
    w.run(240000);
    CHECK(w.own->frame(w.net.now, json::object())["ended"] == true, "after five minutes");
    w.own->frame(w.net.now, json{{"again", round + 1}});
    w.run(400);
    CHECK(m.phase() == kWarm, "phase %d", m.phase());
}

// A great dunk: their own side is glad, the others aren't.
static void glad() {
    World w(3, 60, Nat::Cone, 3, false, true);
    const atw::Match& m = w.h->match();
    CHECK(w.until(kGo, 14000), "no start");
    int ours = 0, theirs = 0;
    for (int i = 0; i < 600000 && m.phase() == kGo; i += 40) {
        w.run(40);
        const json f = w.own->frame(w.net.now, json::object());
        if (!f.contains("contest") || !f["contest"].contains("id"))
            continue;
        const int up = f["contest"]["id"];
        for (auto& p : f["poses"])
            if (p[0] != up && p[5].get<double>() < 0)
                (m.side(p[0]) == m.side(up) ? ours : theirs)++;
    }
    CHECK(ours > 20 && theirs == 0, "glad: their own side %d times, the others %d", ours, theirs);
}

static void junk(int dunks, bool line = false) {
    World w(1, line ? 15 : 60, Nat::Cone, dunks, line);
    Guest& a = w.guest("Eve", Nat::Cone);
    if (!a.c)
        return;
    std::mt19937 rng(1);
    for (int i = 0; i < 40000; i++) {
        Bytes b(rng() % 80);
        for (auto& c : b)
            c = (uint8_t)rng();
        if (!b.empty() && rng() % 5)
            b[0] = (uint8_t)"HCTSWNRBBSEDPKFXLGQA"[rng() % 20];
        w.h->message(1, b.data(), b.size(), rng() % 2, w.net.now);
        w.h->message(9, b.data(), b.size(), true, w.net.now);
        if (b.empty() || b[0] != 'N')
            a.c->message(b.data(), b.size(), rng() % 2, w.net.now);
        if (i % 100 == 0) {
            w.run(10);
            if (a.c)
                a.c->frame(w.net.now, json{{"rv", (int)(rng() % 3)}, {"charge", "x"}});
        }
        if (!a.c)
            break;
    }
    CHECK(w.h->match().count() <= kSeats, "%d in the game", w.h->match().count());
    for (int i = 0; i < kSeats; i++)
        CHECK(w.h->match().at(i).shots <= (line ? kLap : kShots), "%d balls", w.h->match().at(i).shots);
    for (const char* q : {"{\"shot\":5}", "{\"shot\":{}}", "{\"shot\":{\"n\":\"a\",\"p\":1e99,\"a\":-1e99}}",
                          "{\"charge\":1e300,\"aim\":null}", "{\"shout\":\"x\"}", "{\"shout\":1e300}", "[]"})
        w.own->hands(json::parse(q));
}

int main(int argc, char** argv) {  // play_test [part]: one of them, or all
    const std::vector<std::function<void()>> parts = {
        [] { whole("same city", 8, 2, 0, Nat::Cone); },
        [] { whole("across a continent", 45, 8, 0.01, Nat::Cone); },
        [] { whole("through a relay, 2% loss", 30, 10, 0.02, Nat::Symmetric); },
        [] { whole("bad Wi-Fi, 8% loss", 40, 60, 0.08, Nat::Cone); },
        live,
        people,
        [] { junk(0); },
        calls,
        contest,
        hits,
        [] { junk(3); },
        [] { challenge(15, 0); },
        [] { challenge(60, 0.02); },
        [] { junk(0, true); },
        looks,
        [] { pairs(true); },
        [] { pairs(false); },
        [] { inside(true); },
        [] { inside(false); },
        bars,
        begins,
        shouting,
        next,
        glad};
    for (size_t i = 0; i < parts.size(); i++)
        if (argc < 2 || (size_t)atoi(argv[1]) == i)
            parts[i]();
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
