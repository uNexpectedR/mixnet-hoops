#pragma once
// The speakers: asks for more sound from a thread that is not the caller's. macOS has AudioToolbox; on Linux it is
// whatever of PulseAudio (PipeWire answers to it too) and ALSA is there, looked for when it runs. Two floats a sample,
// 48000 a second.
#include <functional>
#include <memory>

namespace atw {
class Speaker {
public:
    virtual ~Speaker() = default;
};

// null: there are none
std::unique_ptr<Speaker> openSpeaker(std::function<void(float* out, int samples)> more);
}  // namespace atw
