#pragma once
// A player for the ranked game's tests: looks for the throw that goes in and lets go as soon as it may.
#include "ranked.h"

namespace atw {
struct Aimed {
    int power = 0, aim = 0;
};

Aimed best(const Ranked& g, int ball);
int rankedBot(const gk::Game& g);  // what to do now: an input, or -1
}  // namespace atw
