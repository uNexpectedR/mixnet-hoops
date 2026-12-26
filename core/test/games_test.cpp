// The ranked game as the view plays it, in real time: the count-in, fifteen throws, the check, the score on two
// leaderboards; without public randomness; and in and out of it, to the games with others and back.
//   games_test <part>
#include "board.h"
#include "games.h"
#include "play.h"
#include <arpa/inet.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <netinet/in.h>
#include <sodium.h>
#include <sys/socket.h>
#include <unistd.h>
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

// Public randomness on this machine: drand's three answers, a new round every three seconds.
struct Randomness {
    int s = -1, port = 0;
    std::thread t;
    static constexpr int64_t kGenesis = 1700000000;

    static std::string hex(const unsigned char* p, size_t n) {
        std::string o(n * 2 + 1, 0);
        sodium_bin2hex(o.data(), o.size(), p, n);
        o.pop_back();
        return o;
    }

    static json round(uint64_t n) {
        unsigned char sig[48], rnd[32];
        crypto_generichash(sig, sizeof sig, (const unsigned char*)&n, sizeof n, nullptr, 0);
        crypto_hash_sha256(rnd, sig, sizeof sig);
        return {{"round", n}, {"randomness", hex(rnd, 32)}, {"signature", hex(sig, 48)}};
    }

    Randomness() {
        s = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t n = sizeof a;
        if (bind(s, (sockaddr*)&a, n) || listen(s, 8) || getsockname(s, (sockaddr*)&a, &n))
            std::abort();
        port = ntohs(a.sin_port);
        t = std::thread([this] {
            for (int c; (c = accept(s, nullptr, nullptr)) >= 0; close(c)) {
                char q[2048] = {};
                if (read(c, q, sizeof q - 1) <= 0)
                    continue;
                const std::string ask = std::string(q).substr(0, std::string(q).find(" HTTP"));
                const uint64_t now = (uint64_t)((time(nullptr) - kGenesis) / 3 + 1);
                const size_t at = ask.find("/public/");
                const json is = at == std::string::npos ? json{{"period", 3}, {"genesis_time", kGenesis}}
                                : ask.find("latest") != std::string::npos
                                    ? round(now)
                                    : round(std::strtoull(ask.c_str() + at + 8, nullptr, 10));
                const std::string b = is.dump(),
                                  all = "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(b.size()) +
                                        "\r\nConnection: close\r\n\r\n" + b;
                if (write(c, all.data(), all.size()) < 0)
                    continue;
            }
        });
    }

    ~Randomness() {
        shutdown(s, SHUT_RDWR);
        close(s);
        t.join();
    }
};

static std::string folder(const char* name) {
    const auto d =
        std::filesystem::temp_directory_path() / ("hoops_" + std::string(name) + "_" + std::to_string(getpid()));
    std::filesystem::create_directories(d);
    return d.string();
}

static json ask(Games& g, const json& c) { return json::parse(g.command(c.dump())); }

static void wait(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

// What Main.qml does: fills the bar, lets go, and shows the throw until it has gone.
struct View {
    Games& g;
    json f, shot = nullptr;
    int rv = -1, charge = -1;
    int64_t held = 0;
    int off = 0;  // so much beside the best throw

    explicit View(Games& games) : g(games) {}

    void frame() {
        const int64_t now = gk::rt::steadyNow();
        json q = {{"rv", rv}, {"charge", charge}, {"aim", 0}, {"volume", 0}, {"look", 2}, {"shot", shot}};
        json r = json::parse(g.frame(q.dump()));
        if (!r.contains("rv")) {
            f = r;
            return;
        }
        rv = r["rv"];
        if (!r.contains("roster") && f.contains("roster"))
            r["roster"] = f["roster"];
        f = r;
        const json& me = f["me"];
        if (!shot.is_null() && me["n"] != shot["n"])
            shot = nullptr;
        if (!me["can"].get<bool>() || !shot.is_null()) {
            held = 0;
            charge = -1;
            return;
        }
        held = held ? held : now;
        charge = (int)std::min<int64_t>(1000, now - held);
        const int to = (me["cleanLo"].get<int>() + me["cleanHi"].get<int>()) / 2;
        if (charge < to)
            return;
        const int wind = f["ranked"]["wind"];
        // (what the wind does is in the rules' own test: here the right aim is looked up)
        shot = {
            {"n", me["n"]}, {"p", to}, {"a", wind == 0 ? 0 : (wind > 0 ? -1 : 1) * (std::abs(wind) * 270 - 10) + off}};
        charge = -1;
    }

    template <class F>
    bool until(int ms, F done) {
        for (const int64_t end = gk::rt::steadyNow() + ms; gk::rt::steadyNow() < end; wait(12)) {
            frame();
            if (done())
                return true;
        }
        return false;
    }
};

static void whole() {
    Randomness drand;
    setenv("AROUND_THE_WORLD_BEACON", ("drand:http://127.0.0.1:" + std::to_string(drand.port)).c_str(), 1);
    setenv("AROUND_THE_WORLD_POW_BITS", "3", 1);
    auto bus = std::make_shared<gk::LoopbackBus>();
    Games g(folder("a"), nullptr, [bus] { return gk::loopback(bus); });
    ask(g, {{"do", "name"}, {"name", "Ada"}});
    CHECK(ask(g, {{"do", "ranked"}, {"court", 3}})["ok"] == true, "a ranked game");
    CHECK(json::parse(g.lobby())["state"] == "playing", "the view stays outside");
    View v(g);
    CHECK(v.until(8000, [&] { return v.f.contains("ranked"); }), "no picture: %s", v.f.dump().c_str());
    CHECK(v.f["phase"] == kReady && v.f["ranked"]["counts"] == true && v.f["court"] == 3 && v.f["me"]["can"] == false &&
              v.f["roster"][0]["name"] == "Ada" && v.f["roster"][0]["look"] == 2 && v.f["who"].size() == 1,
          "the count-in: %s", v.f.dump().substr(0, 600).c_str());
    CHECK(ask(g, {{"do", "post"}})["ok"] == false, "posted before it is over");
    size_t most = 0;
    int news = 0, seen = 0;
    double low = 9;
    const bool done = v.until(55000, [&] {
        most = std::max(most, v.f["balls"].size());
        for (auto& b : v.f["balls"])
            low = std::min(low, b[2].get<double>());
        for (auto& n : v.f["news"])
            if (n[0] > seen) {
                seen = n[0];
                news++;
            }
        CHECK(v.f["balls"].size() == v.f["paths"].size(), "a ball without a path");
        return v.f["phase"] == kOver;
    });
    const json r = v.f["ranked"];
    printf("  %s points in %.2f s, %s\n", r.value("points", json()).dump().c_str(), r.value("ms", 0) / 1000.,
           v.f["marks"]["0"].dump().c_str());
    CHECK(done && r["ok"] == true && r["state"] == "done", "the end: %s", r.dump().c_str());
    CHECK(news == kShots && most >= 1 && most <= 5 && low >= kBall - 0.001, "%d of the news, %zu balls, %.3f m", news,
          most, low);
    CHECK(v.f["roster"][0]["score"] == r["points"] && r["points"].get<int>() > 40, "the board has %s, the rules %s",
          v.f["roster"][0]["score"].dump().c_str(), r["points"].dump().c_str());

    CHECK(bus->sent.empty(), "sent without a word");
    CHECK(ask(g, {{"do", "post"}})["ok"] == true && ask(g, {{"do", "post"}})["ok"] == true, "the score isn't posted");
    v.frame();
    CHECK(v.f["ranked"]["posted"] == true, "and the view doesn't know");
    Games other(folder("b"), nullptr, [bus] { return gk::loopback(bus); });
    json l;
    for (int i = 0; i < 100 && (!l.contains("entries") || l["entries"].empty()); i++, wait(100))
        l = ask(other, {{"do", "scores"}});
    CHECK(l["entries"].size() == 1 && l["entries"][0]["name"] == "Ada" && l["entries"][0]["score"] == r["points"] &&
              l["entries"][0]["ms"] == r["ms"] && l["entries"][0]["mine"] == false,
          "the other leaderboard: %s", l.dump().c_str());
    l = ask(g, {{"do", "scores"}});
    CHECK(l["entries"][0]["mine"] == true && l["myBest"]["rank"] == 1 && l["status"] == "online", "ours: %s",
          l.dump().c_str());
    CHECK(bus->sent.size() == 1, "sent %zu times", bus->sent.size());
    // once more, from the result
    ask(g, {{"do", "ranked"}});
    v.rv = -1;
    CHECK(v.until(8000, [&] { return v.f.contains("ranked") && v.f["phase"] == kReady; }) && v.f["me"]["n"] == 0 &&
              v.f["ranked"]["posted"] == false && v.f["marks"]["0"] == std::string(kShots, '.'),
          "another one: %s", v.f.dump().substr(0, 300).c_str());
}

// Without public randomness it's for practice, and nobody else can check it: no score.
static void alone() {
    setenv("AROUND_THE_WORLD_BEACON", "drand:http://127.0.0.1:1", 1);
    setenv("AROUND_THE_WORLD_POW_BITS", "3", 1);
    setenv("AROUND_THE_WORLD_PARAMS", R"({"seconds": 30})", 1);
    auto bus = std::make_shared<gk::LoopbackBus>();
    Games g(folder("c"), nullptr, [bus] { return gk::loopback(bus); });
    ask(g, {{"do", "ranked"}});
    View v(g);
    CHECK(v.until(9000, [&] { return v.f.contains("ranked"); }) && v.f["ranked"]["counts"] == false, "%s",
          v.f.dump().substr(0, 300).c_str());
    // the clock runs out with a ball in the air
    CHECK(v.until(20000, [&] { return v.f["me"]["n"] == 4; }), "no throws");
    json last;
    for (const int64_t end = gk::rt::steadyNow() + 45000; gk::rt::steadyNow() < end && v.f["phase"] != kOver;
         wait(12)) {
        json q = {{"rv", v.rv}, {"charge", -1}};
        if (v.f["left"] < 400)
            q["shot"] = {{"n", 4}, {"p", 700}, {"a", 0}};
        v.f = json::parse(g.frame(q.dump()));
        v.rv = v.f["rv"];
    }
    CHECK(v.f["phase"] == kOver && v.f["me"]["n"] == 5 && v.f["marks"]["0"].get<std::string>()[4] != '.' &&
              v.f["ranked"]["ms"].get<int>() >= 30000,
          "the buzzer: %s", v.f.dump().substr(0, 700).c_str());
    const json r = ask(g, {{"do", "post"}});
    CHECK(r["ok"] == false && r["error"].is_string() && bus->sent.empty(), "posted all the same: %s", r.dump().c_str());
}

// In and out of it at any moment.
static void about() {
    setenv("AROUND_THE_WORLD_BEACON", "", 1);
    Games g(folder("d"), nullptr, nullptr);
    View v(g);
    for (int i = 0; i < 6; i++) {
        ask(g, {{"do", "ranked"}, {"court", i % 5}});
        if (i % 2)
            v.until(60 * i, [] { return false; });
    }
    CHECK(v.until(9000, [&] { return v.f.contains("ranked"); }) && v.f["court"] == 0, "the last one counts");
    ask(g, {{"do", "leave"}});
    v.frame();
    CHECK(v.f["state"] == "menu" && json::parse(g.lobby())["state"] == "menu", "still in it: %s", v.f.dump().c_str());
    ask(g, {{"do", "practice"}, {"bots", 1}, {"seconds", 60}});
    CHECK(v.until(9000, [&] { return v.f.contains("who") && v.f["who"].size() == 2; }) && !v.f.contains("ranked"),
          "a game against a bot");
    ask(g, {{"do", "ranked"}});
    v.rv = -1;
    CHECK(v.until(9000, [&] { return v.f.contains("ranked"); }) && v.f["who"].size() == 1, "and back");
    ask(g, {{"do", "practice"}, {"free", 1}});
    v.rv = -1;
    CHECK(v.until(9000, [&] { return v.f.contains("free"); }) && !v.f.contains("ranked"), "and back again");
    const json l = ask(g, {{"do", "scores"}}), p = ask(g, {{"do", "post"}});
    CHECK(l["entries"].empty() && p["ok"] == false, "scores without a network: %s", l.dump().c_str());
}

int main(int n, char** v) {
    if (sodium_init() < 0)
        return 1;
    setenv("AROUND_THE_WORLD_NO_DISCOVERY", "1", 1);
    setenv("AROUND_THE_WORLD_SOUND", "0", 1);
    const int part = n > 1 ? atoi(v[1]) : 0;
    (part == 0 ? whole : part == 1 ? alone : about)();
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
