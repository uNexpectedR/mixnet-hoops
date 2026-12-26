#include "dunk.h"
#include <algorithm>
#include <cmath>

namespace atw {
namespace {
constexpr double kPi = 3.14159265358979;

double ease(double a, double b, double x) {
    const double t = std::clamp((x - a) / (b - a), 0., 1.);
    return t * t * (3 - 2 * t);
}

double mix(double a, double b, double k) { return a + (b - a) * k; }

V3 mix(const V3& a, const V3& b, double k) { return {mix(a.x, b.x, k), mix(a.y, b.y, k), mix(a.z, b.z, k)}; }

uint32_t stir(uint32_t x) {
    x = (x ^ (x >> 15)) * 2246822519u;
    x = (x ^ (x >> 13)) * 3266489917u;
    return x ^ (x >> 16);
}

struct Stop {
    double t;
    V3 p;
};

V3 along(const std::vector<Stop>& s, double t) {  // through every stop, round the corners
    if (t <= s.front().t)
        return s.front().p;
    if (t >= s.back().t)
        return s.back().p;
    size_t i = 0;
    while (s[i + 1].t < t)
        i++;
    const Stop &a = s[i], &b = s[i + 1];
    const double h = b.t - a.t, k = (t - a.t) / h, k2 = k * k, k3 = k2 * k;
    auto one = [&](double V3::* m) {
        const double ta = i > 0 ? (b.p.*m - s[i - 1].p.*m) / (b.t - s[i - 1].t) * h : 0,
                     tb = i + 2 < s.size() ? (s[i + 2].p.*m - a.p.*m) / (s[i + 2].t - a.t) * h : 0;
        return (2 * k3 - 3 * k2 + 1) * (a.p.*m) + (k3 - 2 * k2 + k) * ta + (3 * k2 - 2 * k3) * (b.p.*m) +
               (k3 - k2) * tb;
    };
    return {one(&V3::x), one(&V3::y), one(&V3::z)};
}

// how far they jump, where they run from, ms on the ring
constexpr double kHigh = 1.30, kStart = 9.0, kHang = 420;
const V3 kRingside{0.0, 1.95, 0.55};  // the ball over the ring, seen from the dunker up there
}  // namespace

const Dunk& dunk(int d) {
    static const Dunk k[kDunks] = {{"Tomahawk", 4, 2, {1100, 1750, 2400, 3350}, 8.8, 0.0},
                                   {"Windmill", 5, 3, {1000, 1580, 2160, 2650, 3600}, 9.2, 0.60},
                                   {"360", 6, 3, {950, 1450, 1950, 2400, 2880, 3350}, 9.7, -0.45},
                                   {"Between the legs", 7, 3, {900, 1330, 1760, 2160, 2500, 2820, 3150}, 10.4, 0.30}};
    return k[std::clamp(d, 0, kDunks - 1)];
}

std::vector<Beatnote> notes(int d, uint8_t seed) {
    const Dunk& k = dunk(d);
    std::vector<Beatnote> v;
    int was = -1;
    for (int i = 0; i < k.keys; i++) {
        int key = (int)(stir((uint32_t)seed * 977u + (uint32_t)i * 131u + (uint32_t)d) % 4);
        if (key == was)
            key = (key + 1 + (int)(stir(seed + (uint32_t)i) % 3)) % 4;
        if (i == k.jump)
            key = kUp;
        was = key;
        v.push_back({k.at[(size_t)i], (uint8_t)key});
    }
    return v;
}

Judged judged(int d, uint8_t seed, const Hits& h, bool again) {
    const Dunk& k = dunk(d);
    Judged v;
    double sum = 0;
    int hit = 0;
    auto q = [&](int i) { return i < (int)h.size() ? worth(h[(size_t)i]) : 0; };
    for (int i = 0; i < k.keys; i++) {
        sum += q(i);
        hit += q(i) > 0;
    }
    // the take-off, and half of them
    v.style = sum / k.keys;
    v.made = q(k.jump) > 0 && hit * 2 >= k.keys;

    for (int j = 0; j < kJudges; j++) {  // no two of them see quite the same
        const double own = ((double)(stir((uint32_t)seed * 7919u + (uint32_t)j * 101u) % 1000) / 1000 - 0.5) * 0.9,
                     s = v.made ? 6 + (k.top - 6) * std::pow(v.style, 1.3) : 2.4 + 2 * v.style;
        v.cards[(size_t)j] = std::clamp((int)std::lround(s + own - (again ? 1 : 0)), 1, 10);
        v.points += v.cards[(size_t)j];
    }
    return v;
}

std::array<int, 2> perfect(int d) {
    static const auto all = [] {
        std::array<std::array<int, 2>, kDunks> a{};
        for (int k = 0; k < kDunks; k++) {
            a[(size_t)k] = {50, 0};
            for (int s = 0; s < 256; s++) {
                const int p = judged(k, (uint8_t)s, Hits((size_t)dunk(k).keys, 0), false).points;
                a[(size_t)k] = {std::min(a[(size_t)k][0], p), std::max(a[(size_t)k][1], p)};
            }
        }
        return a;
    }();
    return all[(size_t)std::clamp(d, 0, kDunks - 1)];
}

V3 world(const Move& m, const V3& own) {
    const double c = std::cos(m.face), s = std::sin(m.face);
    return {m.x + own.x * c + own.z * s, own.y, m.z + own.x * s - own.z * c};
}

Move move(int d, double ms, bool made, double bounce) {
    const Dunk& k = dunk(d);
    Move m;
    const double up = k.at[(size_t)k.jump], slam = slamAt(d), air = slam - up, sn = std::sin(k.from),
                 cs = std::cos(k.from), off = d == 3 ? 3.7 : 3.1, end = 0.62;
    // let: go of the ring
    const double let = slam + (made ? kHang : 0), down = std::sqrt(2 * (kHigh - (made ? 0.10 : 0)) / 7.5) * 1000,
                 floor = let + down, t = std::max(0., ms);
    double r;
    if (t < up) {
        const double q = t / up;
        r = kStart - (kStart - off) * std::pow(q, 1.45);
    } else
        r = mix(off, end, std::min(1., (t - up) / air));
    if (t > let)
        r += 0.45 * ease(let, floor + 200, t);
    m.x = sn * r;
    m.z = cs * r;
    const double toRing = std::atan2(-m.x, m.z), tau = (t - up) / air;
    m.face = toRing;
    if (t < up) {  // the run: steps get longer, then down for the jump
        // (the feet by the way that is left, not by the clock: they stay where they are put down)
        const double go = ease(0, 500, t), dip = ease(up - 230, up - 40, t);
        const double q = t / up, fast = (kStart - off) * 1.45 * std::pow(q, 0.45) / up * 1000,
                     big = std::min(1.05, 0.30 + fast / 5.2) * go * (1 - dip), at = -2 * kPi * (r - off) / 2.05;
        m.stride = std::sin(at) * big;
        m.step = std::cos(at) * big;
        const double wait = 1 - go, rock = ms < 0 ? ms : 0;
        m.knees = (0.17 + 0.05 * std::sin(rock * 0.0056)) * wait + 0.16 * go + 0.58 * dip;
        m.lean = 0.05 * wait + 0.13 * go;
        const double p = ms < 0 ? std::fmod(ms / 560 + 0.25 + bounce + 4000, 1) : std::fmod(t + 105, 420) / 420,
                     fall = std::fabs(2 * p - 1), y = kBall + 0.74 * (1 - (1 - fall) * (1 - fall)),
                     take = ease(up - 430, up - 190, t);
        const V3 low{0.34, y, 0.34}, own = mix(low, V3{0.10, 0.98, 0.38}, take);
        m.ball = own;
        m.turn = t * 0.012 * (1 - take);
        m.right = {{own.x, std::max(own.y + 0.15, 0.82 + 0.06 * fall), own.z - 0.05}, 1};
        m.left = {{own.x - 0.17, own.y, own.z - 0.05}, take};
        if (t < 60)
            m.right.w = 1;
    } else if (t < slam) {
        m.jump = kHigh * (1 - (1 - tau) * (1 - tau));
        m.lean = 0.05;
        m.tuckL = ease(0, 0.35, tau);
        m.tuckR = 0.75 * ease(0, 0.3, tau) * (1 - 0.6 * ease(0.7, 1, tau));
        V3 b;
        if (d == 1) {
            const double a = (-50 - 262 * ease(0.02, 0.98, tau)) * kPi / 180, R0 = 0.72;
            b = V3{mix(0.24, 0.0, ease(0.75, 1, tau)), 1.46 + R0 * std::sin(a), 0.05 + R0 * std::cos(a)};
            b = mix(b, kRingside, ease(0.86, 1, tau));
            b = mix(V3{0.10, 0.98, 0.38}, b, ease(0, 0.14, tau));
            m.left = {{-0.52, 1.55, 0.18}, ease(0, 0.2, tau)};
        } else if (d == 2) {
            b = along({{0, {0.10, 0.98, 0.38}},
                       {0.25, {0.05, 1.45, 0.40}},
                       {0.62, {0.10, 2.05, 0.16}},
                       {0.80, {0.16, 2.12, 0.02}},
                       {1, kRingside}},
                      tau);
            m.face += 2 * kPi * ease(0.0, 0.88, tau);
            m.left = {{b.x - 0.15, b.y - 0.03, b.z}, 1 - ease(0.68, 0.85, tau)};
        } else if (d == 3) {
            b = along({{0, {0.10, 0.98, 0.38}},
                       {0.16, {-0.30, 0.95, 0.30}},
                       {0.34, {-0.08, 0.72, 0.24}},
                       {0.48, {0.24, 0.74, 0.20}},
                       {0.64, {0.58, 1.20, 0.14}},
                       {0.82, {0.34, 1.98, 0.06}},
                       {1, kRingside}},
                      tau);
            m.tuckR = 1.5 * ease(0.02, 0.26, tau) * (1 - ease(0.60, 0.85, tau)) + 0.25 * ease(0.6, 0.85, tau);
            m.lean = 0.05 + 0.10 * ease(0.1, 0.35, tau) * (1 - ease(0.55, 0.8, tau));
            const double over = ease(0.36, 0.48, tau);
            m.left = {over < 0.5 ? V3{b.x - 0.10, b.y + 0.10, b.z} : V3{-0.45, 1.45, 0.2}, 1};
            m.left.p = mix(V3{b.x - 0.10, b.y + 0.11, b.z}, V3{-0.48, 1.50, 0.20}, over);
        } else {
            b = along({{0, {0.10, 0.98, 0.38}},
                       {0.30, {0.20, 1.55, 0.36}},
                       {0.62, {0.26, 2.04, -0.10}},
                       {0.78, {0.24, 2.02, -0.20}},
                       {1, kRingside}},
                      tau);
            m.left = {{-0.50, 1.60, 0.20}, ease(0.1, 0.35, tau)};
        }
        const V3 shoulder{0.205, 1.50, 0.05};
        const double D = std::sqrt((b.x - shoulder.x) * (b.x - shoulder.x) + (b.y - shoulder.y) * (b.y - shoulder.y) +
                                   (b.z - shoulder.z) * (b.z - shoulder.z)),
                     h = std::max(0., D - 0.17) / D;
        m.right = {mix(shoulder, b, h), 1};
        if (d == 3)
            m.right.w = 1 - ease(0, 0.10, tau) + ease(0.30, 0.42, tau);
        m.ball = {b.x, b.y + m.jump, b.z};
        m.turn = tau * 2.2;
        m.right.p.y += m.jump;
        m.left.p.y += m.jump;
    } else {
        const double s = (t - let) / 1000;
        m.jump = t < let ? kHigh - 0.10 * ease(slam, let, t) : std::max(0., kHigh - (made ? 0.10 : 0) - 3.75 * s * s);
        const double hang = t < let ? 1 : 1 - ease(let, let + 260, t),
                     land = ease(floor - 60, floor + 60, t) * (1 - ease(floor + 120, floor + 420, t));
        m.tuckL = 0.8 * (1 - ease(let, floor, t));
        m.tuckR = 0.3 * (1 - ease(let, floor, t)) + 0.25 * std::sin(std::min(1., (t - slam) / kHang) * kPi) * made;
        m.knees = 0.75 * land;
        m.lean = -0.10 * (made ? std::sin(std::min(1., (t - slam) / kHang) * kPi) : 0);
        const double far = std::hypot(m.x, m.z);
        m.right = {{0, kRingY + 0.03, far - kRing}, made ? hang : 0.7 * hang};
        if (!made)
            m.right.p = {0.1, 1.9 + m.jump, 0.45};
        m.left = {{-0.45, 1.5 + m.jump, 0.25}, 1 - ease(let, floor, t)};
        const double back = ease(floor + 250, floor + 750, t);
        m.face = toRing + (k.from >= 0 ? 1 : -1) * kPi * back;
        m.held = false;
        m.arms = made ? -ease(floor + 350, floor + 650, t) : 0;
        // the ball by itself, on the court
        const double f = (t - slam) / 1000;
        if (made) {
            m.through = f > 0.05;
            double y = 3.25 - 2.6 * f - 4.9 * f * f, z = 0;
            if (y < kBall) {
                const double hit = (-2.6 + std::sqrt(2.6 * 2.6 + 4 * 4.9 * (3.25 - kBall))) / 9.8;
                double u = f - hit, v = 5.2;
                z = u * 0.9;
                while (u > 2 * v / 9.8 && v > 0.5) {
                    u -= 2 * v / 9.8;
                    v *= 0.68;
                }
                y = kBall + std::max(0., v * u - 4.9 * u * u);
            }
            const double at = 0.07 * (1 - ease(0, 0.12, f));
            m.ball = {sn * at + z * 0.35, y, cs * at + z};
            m.turn = f * 6;
        } else {
            double vy = 3.4, y = 3.25, u = f;
            const double hit = (vy + std::sqrt(vy * vy + 19.6 * (y - kBall))) / 9.8;
            if (u < hit)
                y += vy * u - 4.9 * u * u;
            else {
                u -= hit;
                double v = 5.4;
                while (u > 2 * v / 9.8 && v > 0.5) {
                    u -= 2 * v / 9.8;
                    v *= 0.68;
                }
                y = kBall + std::max(0., v * u - 4.9 * u * u);
            }
            const double away = 2.7 * std::min(f, 3.), at = 0.07 * (1 - ease(0, 0.12, f));
            m.ball = {sn * at + std::sin(k.from + 0.9) * away, y, cs * at + std::cos(k.from + 0.9) * away};
            m.turn = f * 9;
        }
    }
    return m;
}

// ---- the host's
double Contest::rnd() {
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 17;
    seed_ ^= seed_ << 5;
    return (double)(seed_ % 100000) / 100000;
}

double Contest::bell() {
    double s = 0;
    for (int i = 0; i < 12; i++)
        s += rnd();
    return s - 6;
}

void Contest::start(bool counts, uint32_t seed, int64_t now) {
    counts_ = counts;
    done_ = false;
    seed_ = seed | 1;
    for (auto& w : who_)
        w = Dunker();
    seat_ = -1;
    lap_ = 0;
    next(now);
}

void Contest::next(int64_t now) {
    const int no = t_.no + 1;
    for (int tries = 0; tries < 9; tries++) {
        if (++seat_ >= (int)who_.size()) {
            seat_ = 0;
            if (counts_)
                lap_++;
        }
        if (counts_ && lap_ >= each_)
            break;
        if (here && here(seat_)) {
            t_ = Turn();
            t_.no = no & 255;
            t_.id = seat_;
            t_.seed = (uint8_t)(rnd() * 256);
            t_.at = now;
            t_.ends = now + kPickMs;
            plan_ = now + 1500 + (int64_t)(rnd() * 1500);
            if (changed)
                changed();
            return;
        }
    }
    done_ = true;
    t_.id = -1;
    if (changed)
        changed();
}

bool Contest::pick(int id, int no, int d, int64_t now) {
    if (done_ || id != t_.id || no != t_.no || t_.stage != 0 || d < 0 || d >= kDunks)
        return false;
    t_.stage = 1;
    t_.dunk = d;
    t_.at = now + kLeadMs;
    t_.ends = t_.at + slamAt(d) + kClose + kLateKeys;
    t_.again = who_[(size_t)id].did >> d & 1;
    if (changed)
        changed();
    return true;
}

bool Contest::keys(int id, int no, const Hits& h, int64_t now) {
    if (done_ || id != t_.id || no != t_.no || t_.stage != 1 || h.size() <= t_.hits.size() ||
        (int)h.size() > dunk(t_.dunk).keys)
        return false;
    // what's done is done
    for (size_t i = 0; i < t_.hits.size(); i++)
        if (h[i] != t_.hits[i])
            return false;
    // nobody has hit a key that hasn't come yet
    if (!bot || !bot(id))
        for (size_t i = t_.hits.size(); i < h.size(); i++)
            if (h[i] != kMissed && now - t_.at < dunk(t_.dunk).at[i] - kClose - 60)
                return false;
    t_.hits = h;
    if ((int)h.size() == dunk(t_.dunk).keys)
        judge(now);
    else if (changed)
        changed();
    return true;
}

void Contest::judge(int64_t now) {
    t_.stage = 2;
    t_.v = judged(t_.dunk, t_.seed, t_.hits, t_.again);
    t_.ends = std::max(now, t_.at + slamAt(t_.dunk)) + kLandMs + kVerdictMs;
    Dunker& w = who_[(size_t)t_.id];
    if (counts_)
        w.scores.push_back(t_.v.points);
    w.did |= 1 << t_.dunk;
    if (changed)
        changed();
}

void Contest::step(int64_t now) {
    if (done_)
        return;
    if (t_.id < 0 || !here || !here(t_.id)) {
        next(now);
        return;
    }
    if (t_.stage == 0) {
        // a bot: the harder ones when it is good, and none twice if it can help it
        if (bot && bot(t_.id) && now >= plan_) {
            int d = std::min(3, (int)(rnd() * (level_ == 0 ? 2.6 : 4)));
            if (level_ == 2)
                d = std::max(d, 1);
            for (int i = 0; i < 3 && (who_[(size_t)t_.id].did >> d & 1); i++)
                d = (d + 3) % 4;
            pick(t_.id, t_.no, d, now);
            Hits h;
            const double loose = level_ == 0 ? 115 : level_ == 1 ? 72 : 40;
            for (int i = 0; i < dunk(d).keys; i++) {
                const int o = (int)std::lround(bell() * loose);
                h.push_back(std::abs(o) > kClose ? kMissed : o);
            }
            t_.hits = h;
            if (changed)
                changed();
            plan_ = t_.at + slamAt(d) + 200;
        } else if (now >= t_.ends)
            pick(t_.id, t_.no, 0, now);  // whoever can't decide gets the first
    } else if (t_.stage == 1) {
        // All keys there, not judged yet: a bot's, whose place a person has just taken. A bot waits for the slam too.
        const bool all = (int)t_.hits.size() >= dunk(t_.dunk).keys;
        if ((bot && bot(t_.id)) || all ? now >= std::max(plan_, t_.at + slamAt(t_.dunk) + 200) : now >= t_.ends) {
            t_.hits.resize((size_t)dunk(t_.dunk).keys, kMissed);
            judge(now);
        }
    } else if (now >= t_.ends)
        next(now);
}
}  // namespace atw
