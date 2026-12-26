#pragma once
// The game's sounds: every one is worked out here from sines and noise, there are no files. A thread of its own makes
// them when the first is wanted, opens the speakers and closes them again when nothing has been heard for a while;
// play() and place() only leave a note for it and return at once.
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace atw {
enum Noise : uint8_t {
    kBounce,
    kRim,
    kBoard,
    kSwish,
    kDrop,
    kThrow,
    kTake,
    kBeep,
    kGoHorn,
    kBuzzer,
    kCheer,
    kRoar,
    kOoh,
    kFire,
    kGoldBell,
    kPop,
    kWin,
    kLast10,
    kDunk,
    kGong,
    kTaiko,
    kHeart,
    kGust,
    kLights,
    kNoises
};

constexpr int kPlaces = 5, kSoundRate = 48000;  // the courts, each with the sound of its place

class Sound {
public:
    // silent: everything but the speakers' own loudness (tests)
    explicit Sound(bool silent = false);
    ~Sound();
    // side: -1 left to 1 right
    void play(Noise what, double loud = 1, double side = 0, double pitch = 1);
    // while the game is on the screen, every frame; volume 0 to 1. Nothing is heard half a second after the last
    void place(int court, double volume);
    int64_t heard() const;  // samples the speakers have asked for
private:
    struct Desk;
    std::shared_ptr<Desk> d_;
    std::thread t_;
};

// the slider, 0 to 1, as the ear hears it: a quarter of the way down it is already soft
double loudness(double slider);
double tamed(Noise what);  // the ones that stood out, held back
// For tests: one sound, or a place's loop (left and right in turn), as it is made.
std::vector<float> made(Noise what);
std::vector<float> madePlace(int court);

// … and a mix as the speakers get it: notes at given milliseconds.
struct Note {
    int ms;
    Noise what;
    double loud, side, pitch;
};

std::vector<float> mixed(const std::vector<Note>& notes, int court, double volume, int ms);
}  // namespace atw
