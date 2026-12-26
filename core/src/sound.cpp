#include "sound.h"
#include "speaker.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace atw {
namespace {
constexpr double kPi = 3.14159265358979, R = kSoundRate;
using Buf = std::vector<float>;

struct Hiss {
    uint32_t s;

    explicit Hiss(uint32_t seed) : s(seed * 2654435761u | 1) {}

    double operator()() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (double)s / 2147483648.0 - 1;
    }

    double some(double a, double b) { return a + (b - a) * ((*this)() * 0.5 + 0.5); }
};

// Two poles: what is near f stays (band), or what is under it (low). Stable for any f here.
struct Filter {
    double s1 = 0, s2 = 0, lo = 0, ba = 0;

    void run(double x, double f, double q) {
        const double g = std::tan(kPi * std::min(f, R * 0.45) / R), k = 1 / q, a = 1 / (1 + g * (g + k)), v3 = x - s2,
                     v1 = a * s1 + g * a * v3, v2 = s2 + g * v1;
        s1 = 2 * v1 - s1;
        s2 = 2 * v2 - s2;
        ba = v1 * k;
        lo = v2;
    }

    double band(double x, double f, double q) {
        run(x, f, q);
        return ba;
    }

    double low(double x, double f, double q = 0.8) {
        run(x, f, q);
        return lo;
    }
};

size_t at(double s) { return (size_t)(s * R); }

double fade(double t, double in, double len, double out) {
    return std::min({1., t / in, std::max(0., (len - t) / out)});
}

template <class F>
Buf write(double s, F f) {
    Buf b(at(s));
    for (size_t i = 0; i < b.size(); i++)
        b[i] = (float)f((double)i / R);
    return b;
}

void level(Buf& b, double peak) {
    float m = 0;
    for (float x : b)
        m = std::max(m, std::fabs(x));
    if (m > 0)
        for (float& x : b)
            x = (float)(x * peak / m);
}

void soften(Buf& b, double ms = 4) {
    const size_t n = std::min(b.size(), at(ms / 1000));
    for (size_t i = 0; i < n; i++)
        b[b.size() - 1 - i] *= (float)i / (float)n;
}

// A little of the space it is in: a few late, dull copies.
void room(Buf& b, double wet, double tail) {
    const size_t n = b.size();
    b.resize(n + at(tail));
    const double d[] = {0.0297, 0.0371, 0.0411, 0.0437, 0.0533, 0.0617};
    Buf dry = b;
    for (double s : d) {
        const size_t k = at(s);
        const double g = std::pow(0.001, s / tail);
        Buf line(b.size());
        double dull = 0;
        for (size_t i = 0; i < b.size(); i++) {
            const double back = i >= k ? line[i - k] : 0;
            dull += (back - dull) * 0.45;
            line[i] = (float)(dry[i] + dull * g);
            if (i >= k)
                b[i] += (float)(line[i - k] * wet / 6);
        }
    }
    soften(b, 40);
}

// People: a few dozen voices, each with a pitch, a start and a waver of its own, and breath, through the shape of open
// mouths. vowel: 1 "aah", 0.55 "ooh".
Buf crowd(double s, double vowel, double rise, double hold, double fall, uint32_t seed, double lift, int many = 34) {
    Hiss h(seed);

    struct Voice {
        double f, p, late, wob, deep, by;
    };

    std::vector<Voice> v;
    for (int i = 0; i < many; i++) {
        const bool high = h() > 0;
        v.push_back({high ? h.some(210, 390) : h.some(105, 190), h.some(0, 1),
                     std::pow(h.some(0, 1), 2) * (rise + 0.25), h.some(3.5, 6.5), h.some(0.006, 0.022),
                     h.some(0.4, 1)});
    }
    std::array<Filter, 4> f;
    Filter soft, air;
    return write(s, [&](double t) {
        double x = 0;
        for (auto& q : v) {
            const double u = t - q.late;
            if (u <= 0)
                continue;
            const double bend = 1 + lift * std::min(1., u / 0.45) - 0.10 * std::max(0., t - rise - hold);
            q.p += q.f * bend * (1 + q.deep * std::sin(2 * kPi * q.wob * t)) / R;
            q.p -= std::floor(q.p);
            x += (2 * q.p - 1) * q.by * std::min(1., u / 0.09) * (0.8 + 0.2 * std::sin(q.wob * t * 1.7 + q.p * 0.01));
        }
        x = soft.low(x / std::sqrt((double)many), 3600, 0.7) + 0.42 * h();
        const double y = f[0].band(x, 760 * vowel, 4.5) + 0.75 * f[1].band(x, 1240 * std::sqrt(vowel) * vowel, 5) +
                         0.38 * vowel * f[2].band(x, 2650, 5) + 0.16 * vowel * f[3].band(x, 3500, 4) +
                         0.12 * air.low(x, 300);
        return y * std::min(1., std::pow(t / rise, 1.4)) * (t < rise + hold ? 1 : std::exp(-(t - rise - hold) / fall));
    });
}

void whistle(Buf& b, double from, double len, double f, uint32_t seed) {
    Hiss h(seed);
    double p = 0;
    for (size_t i = at(from); i < std::min(b.size(), at(from + len)); i++) {
        const double t = (double)(i - at(from)) / R, k = t / len;
        p += 2 * kPi * f * (1 + 0.28 * std::sin(kPi * std::min(1., k * 1.3)) + 0.012 * std::sin(t * 170)) / R;
        b[i] += (float)(0.10 * fade(t, 0.03, len, 0.08) * (std::sin(p) + 0.12 * h()));
    }
}

Buf bell(double s, std::initializer_list<std::array<double, 3>> parts) {
    return write(s, [&](double t) {
        double x = 0;
        for (auto& p : parts)
            x += p[1] * std::sin(2 * kPi * p[0] * t) * std::exp(-t / p[2]);
        return x * std::min(1., t / 0.0008);
    });
}
}  // namespace

std::vector<float> made(Noise what) {
    Hiss h(17 + (uint32_t)what * 31);
    Buf b;
    switch (what) {
        // skin on the ground, and the air in the ball ringing
        case kBounce: {
            Filter f;
            double p = 0;
            b = write(0.32, [&](double t) {
                p += 2 * kPi * (72 + 95 * std::exp(-t / 0.018)) / R;
                return std::sin(p) * std::exp(-t / 0.065) + 0.32 * std::sin(p * 2.9) * std::exp(-t / 0.024) +
                       0.55 * f.band(h(), 900, 1.2) * std::exp(-t / 0.010) +
                       0.16 * std::sin(2 * kPi * 610 * t) * std::exp(-t / 0.045);
            });
            room(b, 0.35, 0.35);
            level(b, 0.85);
            break;
        }
        case kRim: {
            b = bell(0.9, {{412, 0.9, 0.16},
                           {631, 0.6, 0.12},
                           {1187, 0.8, 0.22},
                           {1874, 0.5, 0.15},
                           {2612, 0.34, 0.10},
                           {3490, 0.22, 0.06}});
            Filter f;
            for (size_t i = 0; i < b.size(); i++) {
                const double t = (double)i / R;
                b[i] += (float)(0.9 * f.band(h(), 2100, 0.9) * std::exp(-t / 0.006) +
                                0.5 * std::sin(2 * kPi * 128 * t) * std::exp(-t / 0.05));
            }
            room(b, 0.25, 0.4);
            level(b, 0.7);
            break;
        }
        case kBoard: {
            b = bell(0.5, {{148, 1.0, 0.075}, {233, 0.7, 0.055}, {391, 0.45, 0.040}, {702, 0.25, 0.020}});
            Filter f;
            for (size_t i = 0; i < b.size(); i++)
                b[i] += (float)(0.8 * f.band(h(), 1300, 0.9) * std::exp(-(double)i / R / 0.007));
            room(b, 0.3, 0.35);
            level(b, 0.75);
            break;
        }
        case kSwish: {
            Filter f, g;
            b = write(0.42, [&](double t) {
                const double e = std::min(1., t / 0.018) * std::exp(-std::pow(std::max(0., t - 0.03) / 0.11, 1.3)),
                             flick = 0.75 + 0.25 * std::sin(2 * kPi * (38 - 40 * t) * t);
                return e * flick * (f.band(h(), 5200 - 6500 * std::min(t, 0.4), 1.1) + 0.45 * g.band(h(), 2300, 0.9));
            });
            for (double s : {0.0, 0.012})
                for (size_t i = at(s); i < b.size(); i++)
                    b[i] += (float)(0.10 * std::sin(2 * kPi * 190 * ((double)i / R - s)) *
                                    std::exp(-((double)i / R - s) / 0.03));
            room(b, 0.22, 0.3);
            level(b, 0.8);
            break;
        }
        case kDrop: {
            Filter f;
            b = write(0.30, [&](double t) {
                return f.band(h(), 3400 - 5000 * std::min(t, 0.3), 1.2) * std::min(1., t / 0.012) * std::exp(-t / 0.07);
            });
            level(b, 0.5);
            break;
        }
        case kThrow: {
            Filter f;
            b = write(0.20, [&](double t) {
                return f.band(h(), 700 + 2600 * t / 0.2, 1.1) * std::sin(kPi * std::min(1., t / 0.2));
            });
            level(b, 0.35);
            break;
        }
        case kTake: {
            Filter f;
            b = write(0.12, [&](double t) {
                return 0.8 * std::sin(2 * kPi * 175 * t) * std::exp(-t / 0.018) +
                       f.band(h(), 1500, 1) * std::exp(-t / 0.012);
            });
            level(b, 0.45);
            break;
        }
        case kBeep:
            b = write(0.16, [](double t) {
                return (std::sin(2 * kPi * 740 * t) + 0.25 * std::sin(2 * kPi * 1480 * t)) * fade(t, 0.004, 0.16, 0.09);
            });
            level(b, 0.42);
            break;
        case kGoHorn:
            b = write(0.5, [](double t) {
                return (std::sin(2 * kPi * 1110 * t) + 0.3 * std::sin(2 * kPi * 2220 * t) +
                        0.5 * std::sin(2 * kPi * 1480 * t)) *
                       fade(t, 0.004, 0.5, 0.36);
            });
            level(b, 0.5);
            break;
        case kBuzzer: {
            Filter f;
            b = write(1.25, [&](double t) {
                double x = 0;
                for (double q : {233.0, 236.5, 311.0, 466.5})
                    x += 2 * std::fmod(q * t, 1.0) - 1;
                return f.low(std::tanh(x * 0.9), 2600) * fade(t, 0.008, 1.25, 0.10);
            });
            room(b, 0.35, 0.9);
            level(b, 0.62);
            break;
        }
        case kCheer:
            b = crowd(2.0, 1.0, 0.12, 0.45, 0.42, 5, 0.12);
            level(b, 0.7);
            break;
        case kRoar:
            b = crowd(3.4, 1.05, 0.18, 1.15, 0.65, 9, 0.18);
            whistle(b, 0.55, 0.42, 2050, 3);
            whistle(b, 1.15, 0.5, 2400, 4);
            level(b, 0.85);
            break;
        case kOoh:
            b = crowd(1.5, 0.55, 0.16, 0.25, 0.36, 7, -0.16);
            level(b, 0.5);
            break;
        case kFire: {
            Filter f, g;
            b = write(1.1, [&](double t) {
                return f.band(h(), 300 + 1500 * std::exp(-std::pow((t - 0.22) / 0.16, 2)), 0.8) *
                           std::min(1., t / 0.16) * std::exp(-std::max(0., t - 0.2) / 0.26) +
                       g.band(h() > 0.997 ? 3.2 * h() : 0, 1900, 0.9) * std::exp(-t / 0.7);
            });
            room(b, 0.2, 0.4);
            level(b, 0.7);
            break;
        }
        case kGoldBell: {
            b = bell(1.3, {{1318.5, 0.7, 0.30}, {2637, 0.25, 0.18}, {3955, 0.10, 0.1}});
            const Buf c = bell(1.2, {{1975.5, 0.8, 0.42}, {3951, 0.25, 0.22}, {5926, 0.08, 0.1}});
            for (size_t i = 0; i < c.size() && i + at(0.085) < b.size(); i++)
                b[i + at(0.085)] += c[i];
            room(b, 0.3, 0.6);
            level(b, 0.5);
            break;
        }
        case kPop:
            b = write(0.11,
                      [](double t) { return std::sin(2 * kPi * (520 + 2600 * t) * t) * fade(t, 0.003, 0.11, 0.08); });
            level(b, 0.4);
            break;
        case kWin: {
            b.assign(at(2.4), 0);
            const double tune[] = {523.25, 659.25, 783.99, 1046.5}, when[] = {0, 0.13, 0.26, 0.42},
                         len[] = {0.16, 0.16, 0.2, 1.4};
            Filter f;
            for (int n = 0; n < 4; n++)
                for (size_t i = 0; i < at(len[n]); i++) {
                    const double t = (double)i / R;
                    double x = 0;
                    for (double q : {1.0, 1.004, n == 3 ? 0.75 : 0.5, n == 3 ? 1.26 : 2.0})
                        x += 2 * std::fmod(tune[n] * q * t, 1.0) - 1;
                    b[at(when[n]) + i] += (float)(x * 0.25 * fade(t, 0.012, len[n], n == 3 ? 1.0 : 0.07));
                }
            for (float& x : b)
                x = (float)f.low(x, 3200);
            room(b, 0.35, 1.0);
            level(b, 0.6);
            break;
        }
        case kLast10:
            b = write(0.05, [](double t) {
                return std::sin(2 * kPi * 1650 * t) * std::exp(-t / 0.008) +
                       0.5 * std::sin(2 * kPi * 820 * t) * std::exp(-t / 0.012);
            });
            level(b, 0.34);
            break;
        // the whole stand shaking
        case kDunk: {
            Filter f, g;
            double p = 0;
            b = write(0.75, [&](double t) {
                p += 2 * kPi * (46 + 110 * std::exp(-t / 0.03)) / R;
                return 1.1 * std::sin(p) * std::exp(-t / 0.16) + 0.8 * f.low(h(), 900) * std::exp(-t / 0.03) +
                       0.35 * g.band(h(), 3000, 0.8) * std::exp(-t / 0.012) +
                       0.28 * std::sin(2 * kPi * 196 * t) * std::exp(-t / 0.20) *
                           (1 + 0.6 * std::sin(2 * kPi * 23 * t));
            });
            room(b, 0.4, 0.6);
            level(b, 0.92);
            break;
        }
        case kGong: {
            b = bell(3.2, {{73.4, 1.0, 0.9},
                           {110.3, 0.7, 1.0},
                           {163.9, 0.6, 0.8},
                           {221.7, 0.5, 0.75},
                           {297.1, 0.36, 0.6},
                           {411.8, 0.28, 0.45},
                           {578.3, 0.20, 0.3},
                           {803.9, 0.12, 0.2}});
            Filter f, g;
            for (size_t i = 0; i < b.size(); i++) {
                const double t = (double)i / R;
                b[i] = (float)(b[i] * (1 + 0.18 * std::sin(2 * kPi * 3.1 * t)) +
                               0.8 * f.low(h(), 500) * std::exp(-t / 0.05) +
                               0.25 * g.band(h(), 2600, 0.8) * std::min(1., t / 0.12) * std::exp(-t / 0.45));
            }
            room(b, 0.35, 0.9);
            level(b, 0.8);
            break;
        }
        case kTaiko: {
            Filter f;
            double p = 0;
            b = write(0.8, [&](double t) {
                p += 2 * kPi * (58 + 50 * std::exp(-t / 0.035)) / R;
                return std::sin(p) * std::exp(-t / 0.20) + 0.35 * std::sin(1.59 * p) * std::exp(-t / 0.09) +
                       0.9 * f.band(h(), 420, 1.0) * std::exp(-t / 0.022);
            });
            room(b, 0.4, 0.7);
            level(b, 0.9);
            break;
        }
        // the free throws: a heart as one hears one's own, wind across the court, the lights going off
        case kHeart: {
            double p = 0;
            b = write(0.42, [&](double t) {
                const double u = t - 0.17, e = std::min(1., t / 0.012) * std::exp(-t / 0.050) +
                                               (u > 0 ? 0.62 * std::min(1., u / 0.012) * std::exp(-u / 0.042) : 0);
                p += 2 * kPi * ((u > 0 ? 58 : 48) + 26 * std::exp(-(u > 0 ? u : t) / 0.02)) / R;
                return e * (std::sin(p) + 0.30 * std::sin(2 * p) + 0.10 * std::sin(3 * p));
            });
            level(b, 0.8);
            break;
        }
        case kGust: {
            Filter f, g, d;
            b = write(1.9, [&](double t) {
                const double e = std::pow(std::sin(kPi * std::min(1., t / 1.9)), 1.6),
                             sway = 0.75 + 0.25 * std::sin(2 * kPi * 1.7 * t + 0.6);
                return e * (sway * f.band(h(), 340 + 420 * e * sway, 2.2) +
                            0.35 * g.band(h(), 1150 + 500 * e, 3.0) * sway + 0.25 * d.low(h(), 180));
            });
            level(b, 0.5);
            break;
        }
        case kLights: {
            b = bell(0.9, {{61, 1.0, 0.10}, {122, 0.5, 0.07}, {347, 0.35, 0.035}, {811, 0.22, 0.02}});
            Filter f, g;
            for (size_t i = 0; i < b.size(); i++) {
                const double t = (double)i / R;
                b[i] += (float)(0.7 * f.band(h(), 1800, 0.8) * std::exp(-t / 0.006) +
                                0.10 * std::sin(2 * kPi * (100 - 38 * t) * t) * std::exp(-t / 0.22) +
                                0.3 * g.low(h(), 300) * std::exp(-t / 0.06));
            }
            room(b, 0.55, 1.1);
            level(b, 0.75);
            break;
        }
        default: break;
    }
    soften(b);
    return b;
}

std::vector<float> madePlace(int court) {  // ten seconds that meet at the ends
    constexpr double kLen = 10, kOver = 1;
    const size_t n = at(kLen), o = at(kOver);
    Buf all(2 * n);
    for (int ear = 0; ear < 2; ear++) {
        Hiss h(100 + (uint32_t)court * 7 + (uint32_t)ear);
        Filter a, b, c, d;
        Buf x;
        const double ph = ear * 1.1;
        // a hall full of people talking
        if (court == 1) {
            x = crowd(kLen + kOver, 0.75, 0.02, 99, 1, 40 + (uint32_t)ear, 0, 60);
            for (size_t i = 0; i < x.size(); i++) {
                const double t = (double)i / R;
                x[i] = (float)(x[i] * (0.8 + 0.2 * std::sin(t * 1.3 + ph)) + 0.5 * a.low(h(), 160));
            }
        } else if (court == 2)
            x = write(kLen + kOver, [&](double t) {
                const double w = 0.5 - 0.5 * std::cos(2 * kPi * t / 5 + ph * 0.3), s = std::pow(w, 2.2);
                return 0.35 * a.low(h(), 240) +
                       s * (0.9 * b.band(h(), 700 + 900 * w, 0.6) + 0.35 * c.band(h(), 3800, 0.7)) +
                       0.10 * d.band(h(), 5000, 0.6);
            });  // waves
        else if (court == 4)
            x = write(kLen + kOver, [&](double t) {
                const double r = h(), pop = r > 0.9992 ? 14 * h() : 0;
                return (1.0 + 0.35 * std::sin(2 * kPi * t * 0.3 + ph)) * 1.5 * a.low(h(), 85) +
                       0.30 * b.band(h(), 430, 0.6) * (0.7 + 0.3 * std::sin(2 * kPi * t * 0.7)) +
                       d.band(pop, 1500, 1.6) + 0.10 * c.band(h(), 3000, 0.6);
            });  // a mountain at work, and what burns near by
        else if (court == 3)
            x = write(kLen + kOver, [&](double t) {
                const double r = h(), drop = r > 0.9985 ? 9 * h() : 0;
                return 0.5 * a.band(h(), 5200, 0.5) + 0.28 * b.band(h(), 1700, 0.6) + d.band(drop, 2600, 3) +
                       0.5 * c.low(h(), 120) +
                       0.035 * (std::sin(2 * kPi * 100 * t) + 0.5 * std::sin(2 * kPi * 200 * t));
            });  // rain, and the signs humming
        else
            x = write(kLen + kOver, [&](double t) {
                const double car = std::exp(-std::pow((std::fmod(t + 2 * ear * 0.12, 10.0) - 4.2) / 1.3, 2));
                return 0.8 * a.low(h(), 210) + 0.16 * b.band(h(), 900, 0.5) +
                       car * 0.55 * c.band(h(), 420 + 160 * car, 0.7);
            });  // the city, far off
        for (size_t i = 0; i < n; i++) {
            double v = x[i];
            if (i < o) {
                const double k = (double)i / (double)o;
                v = v * std::sqrt(k) + x[n + i] * std::sqrt(1 - k);
            }
            all[2 * i + (size_t)ear] = (float)v;
        }
    }
    double e = 0;
    for (float x : all)
        e += x * x;
    const double g = 0.055 / std::sqrt(e / (double)all.size() + 1e-12);
    for (float& x : all)
        x = (float)std::clamp(x * g, -0.5, 0.5);
    return all;
}

namespace {
struct Library {
    std::array<Buf, kNoises> one;
    std::array<Buf, kPlaces> place;

    Library() {
        for (int i = 0; i < kNoises; i++)
            one[(size_t)i] = made((Noise)i);
        for (int i = 0; i < kPlaces; i++)
            place[(size_t)i] = madePlace(i);
    }
};

struct Mixer {  // on the speakers' thread only

    struct Voice {
        const Buf* b = nullptr;
        double at = 0, step = 1, l = 0, r = 0;
    };

    std::array<Voice, 24> v;
    size_t next = 0;
    double vol = 0, place[kPlaces] = {};
    size_t loop = 0;

    void start(const Library& s, const Note& n) {
        Voice* q = nullptr;
        for (auto& x : v)
            if (!x.b) {
                q = &x;
                break;
            }
        if (!q) {
            q = &v[next];
            next = (next + 1) % v.size();
        }
        const double p = std::clamp(n.side, -1., 1.) * 0.7;
        q->b = &s.one[n.what];
        q->at = 0;
        q->step = std::clamp(n.pitch, 0.3, 3.);
        q->l = n.loud * std::sqrt(0.5 * (1 - p)) * 1.41;
        q->r = n.loud * std::sqrt(0.5 * (1 + p)) * 1.41;
    }

    void run(const Library& s, float* out, int n, int court, double want) {
        for (int i = 0; i < n; i++) {
            vol += (want - vol) * 0.0006;
            double l = 0, r = 0;
            const size_t k = loop * 2;
            loop = (loop + 1) % (s.place[0].size() / 2);
            for (int c = 0; c < kPlaces; c++) {
                place[c] += ((c == court ? 1. : 0.) - place[c]) * 0.00005;
                if (place[c] > 0.001) {
                    l += s.place[(size_t)c][k] * place[c];
                    r += s.place[(size_t)c][k + 1] * place[c];
                }
            }
            for (auto& x : v)
                if (x.b) {
                    const size_t a = (size_t)x.at;
                    if (a + 1 >= x.b->size()) {
                        x.b = nullptr;
                        continue;
                    }
                    const double f = x.at - (double)a, y = (*x.b)[a] * (1 - f) + (*x.b)[a + 1] * f;
                    l += y * x.l;
                    r += y * x.r;
                    x.at += x.step;
                }
            // never past the top, however much happens at once
            auto lid = [](double y) {
                return std::fabs(y) < 0.6 ? y : std::copysign(0.6 + 0.38 * std::tanh((std::fabs(y) - 0.6) / 0.38), y);
            };
            out[2 * i] = (float)(lid(l * vol));
            out[2 * i + 1] = (float)(lid(r * vol));
        }
    }
};

int64_t clockMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

std::vector<float> mixed(const std::vector<Note>& notes, int court, double volume, int ms) {
    static const Library lib;
    Mixer m;
    m.vol = volume;
    m.place[std::clamp(court, 0, kPlaces - 1)] = 1;
    std::vector<float> out((size_t)ms * 96);
    size_t k = 0;
    for (int t = 0; t < ms; t++) {
        while (k < notes.size() && notes[k].ms <= t)
            m.start(lib, notes[k++]);
        m.run(lib, &out[(size_t)t * 96], 48, court, volume);
    }
    return out;
}

struct Sound::Desk {
    // under m
    std::mutex m;
    std::condition_variable wake;
    std::vector<Note> notes;
    bool stop = false, silent = false;
    int court = 0;
    double volume = 0;
    int64_t seen = -100000;
    std::atomic<int64_t> asked{0};
    std::atomic<bool> wanted{false};
};

Sound::Sound(bool silent) : d_(std::make_shared<Desk>()) {
    d_->silent = silent;
    t_ = std::thread([d = d_] {
        std::unique_ptr<Library> lib;
        auto mix = std::make_unique<Mixer>();
        for (;;) {
            {
                std::unique_lock<std::mutex> l(d->m);
                d->wake.wait(l, [&] { return d->stop || d->wanted.load(); });
                if (d->stop)
                    return;
            }
            if (!lib)
                lib = std::make_unique<Library>();
            std::vector<Note> now;
            now.reserve(64);
            std::unique_ptr<Speaker> sp = openSpeaker([&](float* out, int n) {
                int court;
                double vol;
                {
                    std::lock_guard<std::mutex> l(d->m);
                    now.swap(d->notes);
                    court = d->court;
                    vol = clockMs() - d->seen > 500 ? 0 : d->volume;
                }
                for (const Note& x : now)
                    mix->start(*lib, x);
                now.clear();
                mix->run(*lib, out, n, court, vol * vol);
                if (d->silent)
                    std::fill(out, out + 2 * n, 0.f);
                d->asked += n;
            });
            for (;;) {
                std::unique_lock<std::mutex> l(d->m);
                d->wake.wait_for(l, std::chrono::milliseconds(sp ? 500 : 5000));
                if (d->stop) {
                    l.unlock();
                    sp.reset();
                    return;
                }
                if (clockMs() - d->seen > 4000 || !sp) {
                    d->wanted = false;
                    d->notes.clear();
                    break;
                }
            }
        }
    });
}

Sound::~Sound() {
    {
        std::lock_guard<std::mutex> l(d_->m);
        d_->stop = true;
    }
    d_->wake.notify_all();
    t_.join();
}

double loudness(double slider) {
    const double v = std::clamp(slider, 0., 1.);
    return 0.7 * v * v;
}

double tamed(Noise what) {
    return what == kBuzzer                                                        ? 0.55
           : what == kTaiko || what == kHeart || what == kGust                    ? 0.65
           : what == kDunk || what == kGoHorn || what == kGong || what == kLights ? 0.75
           : what == kBeep || what == kCheer || what == kRoar                     ? 0.85
                                                                                  : 1;
}

void Sound::play(Noise what, double loud, double side, double pitch) {
    if (what >= kNoises || !d_->wanted)
        return;
    std::lock_guard<std::mutex> l(d_->m);
    if (d_->notes.size() < 48 && d_->volume > 0)
        d_->notes.push_back({0, what, std::clamp(loud, 0., 1.5) * tamed(what), side, pitch});
}

void Sound::place(int court, double volume) {
    bool up = false;
    {
        std::lock_guard<std::mutex> l(d_->m);
        d_->court = std::clamp(court, 0, kPlaces - 1);
        d_->volume = loudness(volume);
        d_->seen = clockMs();
        if (d_->volume > 0 && !d_->wanted) {
            d_->wanted = true;
            up = true;
        }
    }
    if (up)
        d_->wake.notify_all();
}

int64_t Sound::heard() const { return d_->asked; }
}  // namespace atw
