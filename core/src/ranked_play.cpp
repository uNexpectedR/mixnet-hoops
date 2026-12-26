#include "ranked_play.h"
#include "drawn.h"
#include "match.h"
#include <algorithm>

namespace atw {
using nlohmann::json;

namespace {
constexpr double kNm = 1e-9;

int number(const json& j, const char* key, int otherwise, int lo, int hi) {
    return j.is_object() && j.contains(key) && j[key].is_number()
               ? (int)std::lround(std::clamp(j[key].get<double>(), (double)lo, (double)hi))
               : otherwise;
}

V3 metres(const exact::Vec& v, double k = 1) {
    return {(double)v.x * kNm * k, (double)v.y * kNm * k, (double)v.z * kNm * k};
}

int msOf(int64_t ticks) { return (int)std::max<int64_t>(0, (ticks - kCountIn) * kTickMs); }
}  // namespace

RankedPlay::RankedPlay(std::string dir, Transport transport, std::shared_ptr<Sound> sound) : sound_(std::move(sound)) {
    gk::HostConfig c;
    c.spec = rankedSpec();
    c.envPrefix = "AROUND_THE_WORLD";
    c.defaultParams = RankedParams().toJson();
    c.dataDir = [dir = std::move(dir)] { return dir; };
    c.scoreTransport = std::move(transport);
    host_ = std::make_unique<gk::Host>(std::move(c));
}

RankedPlay::~RankedPlay() {
    if (made_)
        made_->stale = true;
    if (starter_.joinable())
        starter_.join();
}

void RankedPlay::start(int court, const std::string& name) {
    stop();
    on_ = true;
    court_ = court;
    name_ = name.empty() ? "Peer 1" : name;
    posted_ = could_ = false;
    beeped_ = charge_ = -1;
    marks_.assign(kShots, '.');
    thrown_ = best_ = 0;
    at_ = told_ = netAt_ = ringAt_ = -100000;
    air_.clear();
    news_.clear();
    rv_++;
    made_ = std::make_shared<Made>();
    starter_ = std::thread([this, m = made_, before = std::move(starter_)]() mutable {
        if (before.joinable())
            before.join();
        if (m->stale)
            return;
        const json is = json::parse(host_->newGame(R"({"scored": true})"), nullptr, false);
        auto game = host_->live();
        if (!game || !is.value("ok", false))
            m->error = is.value("error", std::string("the game didn't start"));
        else {
            game->read([&m](const gk::Game& g) {
                for (int s = 0; s < kSpots; s++)
                    m->zones[(size_t)s] = zone(static_cast<const Ranked&>(g), s);
            });
            m->game = game;
        }
        if (m->stale && game)
            host_->abandon(game->id());
        m->ready = true;
    });
}

void RankedPlay::stop() {
    on_ = false;
    if (!made_)
        return;
    made_->stale = true;
    if (made_->ready && made_->game)
        host_->abandon(made_->game->id());
    made_.reset();
}

RankedPlay::Zone RankedPlay::zone(const Ranked& g, int spot) {
    exact::Throw t = g.from(spot * kEach, 0, 0);
    const int wind = t.wind;
    t.wind = 0;
    std::vector<exact::Verdict> v(exact::kPowerMost + 1);
    Zone z;
    // (nothing goes in with less, and the first clean ones are the ones without the board)
    for (t.power = 450; t.power <= exact::kPowerMost; t.power++) {
        const auto& q = v[(size_t)t.power] = exact::judge(t);
        if (q.clean) {
            z.cleanLo = z.cleanLo ? z.cleanLo : t.power;
            z.cleanHi = t.power;
        } else if (z.cleanLo && !q.in)
            break;
    }
    z.lo = z.cleanLo;
    z.hi = z.cleanHi;
    while (z.lo > 0 && v[(size_t)z.lo - 1].in)
        z.lo--;
    while (z.hi < exact::kPowerMost && v[(size_t)z.hi + 1].in)
        z.hi++;
    t.wind = wind;
    t.power = (z.cleanLo + z.cleanHi) / 2;
    int left = 1, right = 0;
    for (t.aim = -1200; wind && t.aim <= 1200; t.aim += 20)
        if (exact::judge(t).clean) {
            left = left > right ? t.aim : left;
            right = t.aim;
        }
    z.lean = (left + right) / 2;
    return z;
}

Spot RankedPlay::feet(const Ranked& g, int n) const {
    const exact::Throw t = g.from(std::clamp(n, 0, kShots - 1), 0, 0);
    return {t.x / 1000., t.z / 1000.};
}

int RankedPlay::row() const {  // in a row, up to the last that has come down
    int k = 0;
    for (int i = kShots - 1; i >= 0; i--) {
        if (marks_[(size_t)i] == '0')
            break;
        k += marks_[(size_t)i] == '1';
    }
    return k;
}

void RankedPlay::fly(const Ranked& g, int64_t now) {
    for (; thrown_ < g.thrown(); thrown_++) {
        const Ranked::Shot& s = g.shot(thrown_);
        air_.push_back({thrown_, now, exact::thrown(g.from(thrown_, s.power, s.aim)), {}, now, false});
        at_ = now;
        play(kThrow, 0.9);
    }
    for (Fly& f : air_) {
        const int64_t to = (now - f.from) * exact::kRate / 1000;
        for (int most = exact::kRate; f.b.steps < to && most > 0; most--) {
            const exact::Flight was = f.b;
            exact::step(f.b);
            hear(f, was, now);
        }
        if (now - f.pathAt >= 70) {
            f.pathAt = now;
            f.path.push_back(metres(f.b.p));
            if (f.path.size() > 22)
                f.path.erase(f.path.begin());
        }
        if (!f.told && f.b.settled())
            land(f, g, now);
    }
    air_.erase(std::remove_if(air_.begin(), air_.end(), [now](const Fly& f) { return now - f.from > 3600 && f.told; }),
               air_.end());
}

void RankedPlay::hear(const Fly& f, const exact::Flight& was, int64_t now) {
    const exact::Flight& b = f.b;
    const double speed = (double)b.hard * kNm * exact::kRate, hard = std::clamp(speed / 6, 0., 1.),
                 off = 0.94 + 0.04 * (f.n % 4);
    auto shake = [&](double k) {
        if (now - ringAt_ > 60) {
            ringAt_ = now;
            ringHard_ = k;
        }
    };
    if (b.rings > was.rings) {
        if (speed > 0.7)
            play(kRim, 0.25 + 0.75 * hard, 0, off);
        shake(hard);
    }
    if (b.boards > was.boards) {
        play(kBoard, 0.3 + 0.7 * hard, 0, off);
        shake(hard * 0.6);
    }
    if (b.floors > was.floors && speed > 0.9)
        play(kBounce, std::clamp(speed / 7, 0.05, 1.), 0, off);
    if (b.in && !was.in) {
        netAt_ = now;
        play(b.touched ? kDrop : kSwish, 1.1, 0, off);
    }
}

void RankedPlay::land(Fly& f, const Ranked& g, int64_t now) {
    f.told = true;
    auto made = [this] {
        uint32_t m = 0;
        for (int i = 0; i < kShots; i++)
            m |= (uint32_t)(marks_[(size_t)i] == '1') << i;
        return m;
    };
    const Ranked::Shot& s = g.shot(f.n);
    const Zone& z = made_->zones[(size_t)spotOf(f.n)];
    const int had = pointsOf(made()), run = row();
    marks_[(size_t)f.n] = s.in ? '1' : '0';
    const int is = row();
    const bool lit = s.in && is >= kHot && run < kHot, golden = gold(f.n);
    best_ = std::max(best_, is);
    rv_++;
    if (s.in) {
        told_ = now;
        if (golden)
            play(kGoldBell, 1);
        if (lit)
            play(kFire, 1);
        if (court_ == 1)
            play(lit || golden ? kRoar : kCheer, 0.75);
        else if (lit)
            play(kCheer, 0.4);
    } else if (court_ == 1)
        play(kOoh, run >= kHot ? 0.9 : 0.55);
    const char* why = s.in             ? (s.clean ? "Swish!" : "")
                      : s.power < z.lo ? "Short"
                      : s.power > z.hi ? "Long"
                      : s.aim < z.lean ? "Left"
                                       : "Right";
    news_.push_back({now, {++newsN_, 0, f.n, s.in, why, pointsOf(made()) - had, golden, is, lit}});
    if (news_.size() > 12)
        news_.erase(news_.begin());
}

json RankedPlay::frame(int64_t now, const json& q) {
    json j = {{"state", "playing"}};
    if (!on_ || !made_ || !made_->ready)
        return j;
    if (!made_->game)
        return {{"state", "menu"}, {"error", made_->error}};
    if (sound_)
        sound_->place(court_, number(q, "volume", 0, 0, 100) / 100.0);
    if (const int look = number(q, "look", look_, 0, kLooks - 1); look != look_) {
        look_ = look;
        rv_++;
    }
    charge_ = number(q, "charge", -1, -1, exact::kPowerMost);
    aim_ = number(q, "aim", 0, -exact::kAimMost, exact::kAimMost);
    gk::Session& s = *made_->game;
    int input = -1;
    if (q.is_object() && q.contains("shot") && q["shot"].is_object()) {
        const json& t = q["shot"];
        if (number(t, "n", -1, -1, kShots) == thrown_ && thrown_ < kShots)
            input = Ranked::input(thrown_, number(t, "p", 0, 0, exact::kPowerMost),
                                  number(t, "a", 0, -exact::kAimMost, exact::kAimMost));
    }
    s.touch(input);
    std::unique_ptr<Ranked> g;
    s.read([&g](const gk::Game& is) { g = std::make_unique<Ranked>(static_cast<const Ranked&>(is)); });
    fly(*g, now);
    j.update(picture(*g, now, q));
    return j;
}

json RankedPlay::picture(const Ranked& g, int64_t now, const json& q) {
    const bool up = std::any_of(air_.begin(), air_.end(), [](const Fly& f) { return !f.told; });
    json r = {{"counts", made_->game->claimable()}, {"posted", posted_}, {"winds", json::array()}};
    for (int s = 0; s < kSpots; s++)
        r["winds"].push_back(g.wind(s));
    const int n = std::min(thrown_, kShots - 1);
    r["wind"] = g.wind(spotOf(n));
    std::string state = "on";
    if (g.through()) {
        const json is = made_->game->status(), check = is["check"];
        const bool done = check["state"] == "done", ok = done && check["result"].value("ok", false);
        state = up ? "on" : !g.over() ? "proving" : !done ? "checking" : "done";
        r["proofs"] = {is["proofs"]["found"], kProofs};
        r["ms"] = msOf(g.tick());
        r["points"] = g.points();
        r["ok"] = ok && g.over() && g.points() > 0;
        if (done && !ok)
            r["error"] = check["result"].value("reason", std::string());
    }
    r["state"] = state;
    const int phase = g.tick() < g.starts() ? kReady : !g.through() ? kGo : state != "done" ? kCount : kOver;
    const int64_t left = std::max<int64_t>(0, (phase == kReady ? g.starts() : g.ends()) - g.tick()) * kTickMs,
                  wait = thrown_ ? std::max<int64_t>(0, g.readyAt() - g.tick()) * kTickMs : 0;
    const bool can = phase == kGo && g.tick() >= g.readyAt();
    if (phase == kReady || (phase == kGo && left <= 10000)) {
        const int s = (int)((left + 999) / 1000);
        if (s != beeped_ && s > 0) {
            if (phase == kReady)
                play(kBeep, 0.8);
            else
                play(kLast10, 0.9, 0, s <= 3 ? 1.3 : 1);
        }
        beeped_ = s;
    }
    if (can && !could_)
        play(kTake, 0.5, -0.4);
    could_ = can;

    // where we are: on the way to the next spot, once the last ball has left it
    const bool on = phase == kGo;
    const int stand = on || phase == kReady ? n : std::max(0, thrown_ - 1), from = on && n ? n - 1 : stand;
    const double since = (double)(now - at_),
                 k = spotOf(from) == spotOf(stand) ? 1 : std::clamp((since - 480) / (kWalk - 560), 0., 1.);
    const Spot p = between(feet(g, from), feet(g, stand), k * k * (3 - 2 * k));
    const bool has = phase == kReady || (on && (!thrown_ || since >= (k >= 1 ? kReload - 350 : 480)));
    json j;
    j["who"] = json::array({{0, r3(p.x), r3(p.z), charge_, aim_, (int)std::min(since, 99999.), r3(k), has, thrown_,
                             row(), (int)std::min(99999., (double)(now - told_))}});
    json balls = json::array(), paths = json::array();
    for (const Fly& f : air_) {
        const double age = (double)(now - f.from), seen = std::clamp((3600 - age) / 400, 0., 1.);
        if (seen <= 0)
            continue;
        // (a speed is a step's: between two steps, a part of it)
        const double more = std::clamp(age * exact::kRate / 1000 - f.b.steps, 0., 9.);
        const V3 at = metres(f.b.p), v = metres(f.b.v, more);
        const Spot s = feet(g, f.n);
        const double d = std::hypot(s.x, s.z);
        balls.push_back({0, r3(at.x + v.x), r3(std::max(kBall, at.y + v.y)), r3(at.z + v.z), r3(f.b.turn / 1000.),
                         r3(s.z / d), r3(-s.x / d), r3(seen), f.b.in, f.told, gold(f.n), row() >= kHot && !f.told,
                         false});
        json path = json::array();
        if (!f.told)
            for (const V3& c : f.path) {
                path.push_back(r3(c.x));
                path.push_back(r3(c.y));
                path.push_back(r3(c.z));
            }
        paths.push_back(path);
    }
    j["balls"] = balls;
    j["paths"] = paths;
    const Zone& z = made_->zones[(size_t)spotOf(n)];
    j["me"] = {{"id", 0},      {"n", thrown_},         {"spot", spotOf(n)},   {"can", can},
               {"wait", wait}, {"playing", true},      {"row", row()},        {"lo", z.lo},
               {"hi", z.hi},   {"cleanLo", z.cleanLo}, {"cleanHi", z.cleanHi}};
    j["phase"] = phase;
    j["left"] = phase == kCount || phase == kOver ? 0 : left;
    j["round"] = 0;
    j["seconds"] = (g.ends() - g.starts()) / kRankedHz;
    j["teams"] = j["pause"] = j["ended"] = false;
    j["court"] = court_;
    j["marks"] = {{"0", marks_}};
    j["swing"] = r3(std::min(99., (double)(now - netAt_) / 1000));
    j["shake"] = {r3(std::min(99., (double)(now - ringAt_) / 1000)), r3(ringHard_)};
    int in = 0, clean = 0, golds = 0, points = 0;
    uint32_t made = 0;
    for (int i = 0; i < kShots; i++)
        if (marks_[(size_t)i] == '1') {
            in++;
            clean += g.shot(i).clean;
            golds += gold(i);
            made |= 1u << i;
        }
    points = pointsOf(made);
    j["tally"] = {{"0", {in, clean, best_, golds}}};
    j["says"] = j["feed"] = json::array();
    j["late"] = j["interp"] = 0;
    json news = json::array();
    for (auto& [at, x] : news_)
        if (now - at < 2500)
            news.push_back(x);
    j["news"] = news;
    j["ranked"] = r;
    j["rv"] = rv_;
    if (number(q, "rv", -1, -1, 1 << 30) != rv_)
        j["roster"] = json::array({{{"id", 0},
                                    {"name", name_},
                                    {"color", 0},
                                    {"side", -1},
                                    {"look", look_},
                                    {"bot", false},
                                    {"score", points},
                                    {"deaths", 0},
                                    {"place", 1},
                                    {"ping", 0},
                                    {"me", true},
                                    {"playing", true}}});
    return j;
}

json RankedPlay::post(const std::string& name) {
    if (!on_ || !made_ || !made_->ready || !made_->game)
        return {{"ok", false}, {"error", "there is no finished game"}};
    if (posted_)
        return {{"ok", true}};
    host_->setNickname(name.empty() ? "Peer" : name);
    const json r = json::parse(host_->postScore(made_->game->id()), nullptr, false);
    posted_ = r.value("ok", false);
    return r;
}

json RankedPlay::scores() {
    json l = json::parse(host_->leaderboard(10), nullptr, false);
    auto show = [](json& e) {
        if (!e.is_object())
            return;
        e["ms"] = msOf(e.value("ticks", (int64_t)0));
        if (e.value("name", std::string()).empty())
            e["name"] = "Peer";
    };
    if (l.contains("entries"))
        for (json& e : l["entries"])
            show(e);
    if (l.contains("myBest"))
        show(l["myBest"]);
    return l;
}
}  // namespace atw
