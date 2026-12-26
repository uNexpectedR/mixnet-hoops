#include "speaker.h"
#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

namespace atw {
constexpr int kPart = 512;  // about 11 ms
#if defined(__APPLE__)
}
#include <AudioToolbox/AudioToolbox.h>
namespace atw {
namespace {
struct Queue : Speaker {
    std::function<void(float*, int)> more;
    AudioQueueRef q = nullptr;
    std::atomic<bool> on{true};

    static void next(void* me, AudioQueueRef q, AudioQueueBufferRef b) {
        Queue& s = *(Queue*)me;
        if (!s.on)
            return;
        s.more((float*)b->mAudioData, kPart);
        b->mAudioDataByteSize = kPart * 8;
        AudioQueueEnqueueBuffer(q, b, 0, nullptr);
    }

    bool start() {
        AudioStreamBasicDescription f{};
        f.mSampleRate = 48000;
        f.mFormatID = kAudioFormatLinearPCM;
        f.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
        f.mChannelsPerFrame = 2;
        f.mBitsPerChannel = 32;
        f.mFramesPerPacket = 1;
        f.mBytesPerFrame = f.mBytesPerPacket = 8;
        if (AudioQueueNewOutput(&f, next, this, nullptr, nullptr, 0, &q))
            return false;
        for (int i = 0; i < 4; i++) {
            AudioQueueBufferRef b;
            if (AudioQueueAllocateBuffer(q, kPart * 8, &b))
                return false;
            next(this, q, b);
        }
        return AudioQueueStart(q, nullptr) == 0;
    }

    ~Queue() override {
        on = false;
        if (q)
            AudioQueueDispose(q, true);
    }
};
}  // namespace

std::unique_ptr<Speaker> openSpeaker(std::function<void(float*, int)> more) {
    auto s = std::make_unique<Queue>();
    s->more = std::move(more);
    if (!s->start())
        return nullptr;
    return s;
}
#elif defined(__linux__)
}
#include <dlfcn.h>
namespace atw {
namespace {
// Only what is called here of the two libraries' interfaces, both fixed for many years.
struct Line : Speaker {
    std::function<void(float*, int)> more;
    std::function<bool(const float*, int)> put;
    std::function<void()> shut;
    std::atomic<bool> on{true};
    std::thread t;

    bool pulse() {
        void* l = dlopen("libpulse-simple.so.0", RTLD_LAZY | RTLD_LOCAL);
        if (!l)
            return false;

        // 5: floats, low byte first
        struct Spec {
            int format;
            uint32_t rate;
            uint8_t channels;
        } spec{5, 48000, 2};

        struct Attr {
            uint32_t most, target, pre, least, piece;
        } attr{(uint32_t)-1, kPart * 8 * 4, (uint32_t)-1, (uint32_t)-1, (uint32_t)-1};

        auto open = (void* (*)(const char*, const char*, int, const char*, const char*, const Spec*, const void*,
                               const Attr*, int*))dlsym(l, "pa_simple_new");
        auto write = (int (*)(void*, const void*, size_t, int*))dlsym(l, "pa_simple_write");
        auto close = (void (*)(void*))dlsym(l, "pa_simple_free");
        int e = 0;
        void* s = open && write && close ? open(nullptr, "MixNet Hoops", 1, nullptr, "game", &spec, nullptr, &attr, &e)
                                         : nullptr;
        if (!s) {
            dlclose(l);
            return false;
        }
        put = [=](const float* p, int n) {
            int err;
            return write(s, p, (size_t)n * 8, &err) >= 0;
        };
        shut = [=] { close(s); };
        return true;
    }

    bool alsa() {
        void* l = dlopen("libasound.so.2", RTLD_LAZY | RTLD_LOCAL);
        if (!l)
            return false;
        auto open = (int (*)(void**, const char*, int, int))dlsym(l, "snd_pcm_open");
        auto set = (int (*)(void*, int, int, unsigned, unsigned, int, unsigned))dlsym(l, "snd_pcm_set_params");
        auto write = (long (*)(void*, const void*, unsigned long))dlsym(l, "snd_pcm_writei");
        auto mend = (int (*)(void*, int, int))dlsym(l, "snd_pcm_recover");
        auto close = (int (*)(void*))dlsym(l, "snd_pcm_close");
        void* s = nullptr;
        if (!open || !set || !write || !mend || !close || open(&s, "default", 0, 0) < 0) {
            dlclose(l);
            return false;
        }
        // 14: floats, low byte first; 3: left and right in turn; 45 ms
        if (set(s, 14, 3, 2, 48000, 1, 45000) < 0) {
            close(s);
            dlclose(l);
            return false;
        }
        put = [=](const float* p, int n) {
            while (n > 0) {
                const long k = write(s, p, (unsigned long)n);
                if (k < 0) {
                    if (mend(s, (int)k, 1) < 0)
                        return false;
                    continue;
                }
                p += k * 2;
                n -= (int)k;
            }
            return true;
        };
        shut = [=] { close(s); };
        return true;
    }

    bool start() {
        if (!pulse() && !alsa())
            return false;
        t = std::thread([this] {
            std::vector<float> b(kPart * 2);
            while (on) {
                more(b.data(), kPart);
                if (!put(b.data(), kPart))
                    break;
            }
        });
        return true;
    }

    ~Line() override {
        on = false;
        if (t.joinable())
            t.join();
        if (shut)
            shut();
    }
};
}  // namespace

std::unique_ptr<Speaker> openSpeaker(std::function<void(float*, int)> more) {
    auto s = std::make_unique<Line>();
    s->more = std::move(more);
    if (!s->start())
        return nullptr;
    return s;
}
#else
std::unique_ptr<Speaker> openSpeaker(std::function<void(float*, int)>) { return nullptr; }
#endif
}  // namespace atw
