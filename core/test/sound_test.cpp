// The sounds, measured: none is silent, clips, clicks or ends in the middle, each sits where it should, and a whole
// hall of them at once stays under the top. sound_test <dir> writes them as .wav files to listen to. Nothing here opens
// the speakers.
#include "sound.h"
#include <cmath>
#include <cstdio>
#include <string>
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
static const char* const kNames[kNoises] = {"bounce", "rim",    "board", "swish", "drop",  "throw", "take", "beep",
                                            "go",     "buzzer", "cheer", "roar",  "ooh",   "fire",  "gold", "pop",
                                            "win",    "last10", "dunk",  "gong",  "taiko", "heart", "gust", "lights"};

static void wav(const std::string& to, const std::vector<float>& b, int ch) {
    FILE* f = fopen(to.c_str(), "wb");
    if (!f)
        return;
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    const uint32_t n = (uint32_t)b.size() * 2;
    fwrite("RIFF", 4, 1, f);
    u32(36 + n);
    fwrite("WAVEfmt ", 8, 1, f);
    u32(16);
    u16(1);
    u16((uint16_t)ch);
    u32(kSoundRate);
    u32((uint32_t)(kSoundRate * ch * 2));
    u16((uint16_t)(ch * 2));
    u16(16);
    fwrite("data", 4, 1, f);
    u32(n);
    for (float x : b)
        u16((uint16_t)(int16_t)std::lround(std::fmax(-1, std::fmin(1, x)) * 32767));
    fclose(f);
}

// about where its weight lies, in Hz
static double middle(const std::vector<float>& b, size_t from, size_t to, int ch) {
    double e = 0, d = 0;
    for (size_t i = from + (size_t)ch; i < to; i += (size_t)ch) {
        const double x = b[i], y = b[i] - b[i - (size_t)ch];
        e += x * x;
        d += y * y;
    }
    return e > 0 ? std::asin(std::fmin(1, std::sqrt(d / e) / 2)) / 3.14159265 * kSoundRate : 0;
}

int main(int argc, char** argv) {
    double hz[kNoises];
    for (int k = 0; k < kNoises; k++) {
        const auto b = made((Noise)k);
        double peak = 0, dc = 0, e = 0, jump = 0;
        bool sane = true;
        for (size_t i = 0; i < b.size(); i++) {
            sane &= std::isfinite(b[i]);
            peak = std::fmax(peak, std::fabs(b[i]));
            dc += b[i];
            e += b[i] * b[i];
        }
        for (size_t i = b.size() > 60 ? b.size() - 60 : 1; i < b.size(); i++)
            jump = std::fmax(jump, std::fabs(b[i] - b[i - 1]));
        hz[k] = middle(b, 0, b.size() / 3, 1);
        CHECK(sane && b.size() > 1000 && b.size() < kSoundRate * 5, "%s: %zu samples", kNames[k], b.size());
        CHECK(peak > 0.2 && peak < 0.97, "%s: peak %.2f", kNames[k], peak);
        CHECK(std::fabs(dc / (double)b.size()) < 0.02, "%s: off centre", kNames[k]);
        CHECK(std::fabs(b.front()) < 0.2 && std::fabs(b.back()) < 0.01 && jump < 0.05, "%s: it clicks", kNames[k]);
        printf("  %-7s %4d ms, peak %.2f, loud %5.1f dB, about %5.0f Hz\n", kNames[k],
               (int)(b.size() * 1000 / kSoundRate), peak, 10 * std::log10(e / (double)b.size()), hz[k]);
        if (argc > 1)
            wav(std::string(argv[1]) + "/" + kNames[k] + ".wav", b, 1);
    }
    CHECK(hz[kBounce] < hz[kRim] && hz[kRim] < hz[kSwish] && hz[kBoard] < hz[kRim],
          "a bounce is dull, a rim rings, a swish hisses");
    CHECK(hz[kHeart] < 130 && hz[kGust] > hz[kHeart], "a heart is deep: %.0f Hz", hz[kHeart]);
    for (int c = 0; c < kPlaces; c++) {
        const auto b = madePlace(c);
        double peak = 0, e = 0;
        for (float x : b) {
            peak = std::fmax(peak, std::fabs(x));
            e += x * x;
        }
        const double rms = std::sqrt(e / (double)b.size());
        CHECK(peak <= 0.5 && rms > 0.02 && rms < 0.09, "place %d: peak %.2f, %.3f", c, peak, rms);
        CHECK(std::fabs(b[0] - b[b.size() - 2]) < 0.2, "place %d: the loop clicks", c);
        if (argc > 1)
            wav(std::string(argv[1]) + "/place" + std::to_string(c) + ".wav", b, 2);
    }
    CHECK(loudness(0) == 0 && loudness(0.5) < 0.2 && loudness(0.5) > 0.1 && loudness(1) < 0.75 &&
              loudness(2) == loudness(1),
          "the slider: %.2f in the middle, %.2f at the top", loudness(0.5), loudness(1));
    std::vector<Note> all;
    for (int i = 0; i < 40; i++)
        all.push_back({i * 20, (Noise)(i % kNoises), 1.2, i % 3 - 1., 1});
    const auto m = mixed(all, 1, 1, 3000);
    double peak = 0;
    bool sane = true;
    for (float x : m) {
        sane &= std::isfinite(x);
        peak = std::fmax(peak, std::fabs(x));
    }
    CHECK(sane && peak > 0.5 && peak < 0.99, "all at once: %.2f", peak);
    if (argc > 1)
        wav(std::string(argv[1]) + "/all.wav", m, 2);
    printf(fails ? "FAILED (%d of %d checks)\n" : "ok (%d failures, %d checks)\n", fails, checks);
    return fails ? 1 : 0;
}
