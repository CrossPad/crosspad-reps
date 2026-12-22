// SPDX-License-Identifier: GPL-3.0-or-later
// Host test of the audio clock and the transport, the render on a thread of its own (CORE: a
// crosspad-core checkout; with -fsanitize=thread it says what is shared without care):
//   c++ -std=c++17 -O1 -g -Wall -Wextra -I src -I $CORE/include tests/test_drums.cpp src/RepsDrums.cpp
//       -pthread -o /tmp/reps_drums && /tmp/reps_drums

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>
#include <vector>

#include "RepsDrums.hpp"
#include "crosspad/platform/IClock.hpp"

static int s_fail = 0;
#define CHECK(c)                                                       \
    do {                                                               \
        if (!(c)) {                                                    \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c);   \
            ++s_fail;                                                  \
        }                                                              \
    } while (0)

namespace {

/// The computer's, or a set time; the render's look at it can be made to take long.
struct Clock final : crosspad::IClock {
    std::atomic<int64_t> set{-1};
    std::atomic<bool> hold{false}, held{false};
    std::thread::id render;
    int64_t getTimeUs() override
    {
        if (std::this_thread::get_id() == render && hold) {
            held = true;
            while (hold) std::this_thread::yield();
        }
        if (set >= 0) return set;
        return std::chrono::duration_cast<std::chrono::microseconds>(
                   std::chrono::steady_clock::now().time_since_epoch()).count();
    }
} s_clock;

constexpr uint32_t kFrames = 64, kRate = 44100;

} // namespace

crosspad::IClock& crosspad::getClock() { return s_clock; }

/// The clock is asked while the render is at work on it: the block before counts, not zero.
static void clockDuringBlock()
{
    static reps::Drums d;
    d.onPrepare(kFrames, kRate);
    std::vector<float> out(kFrames * 2);
    s_clock.set = 5000000;
    for (int i = 0; i < 1000; ++i) d.mix(out.data(), kFrames);
    const double at = 999.0 * kFrames / kRate;
    CHECK(std::fabs(d.now() - at) < 1e-9);
    s_clock.hold = true;
    std::thread t([&] {
        s_clock.render = std::this_thread::get_id();
        d.mix(out.data(), kFrames);
    });
    while (!s_clock.held) std::this_thread::yield();
    CHECK(std::fabs(d.now() - at) < 1e-9);
    s_clock.hold = false;
    t.join();
    s_clock.set = -1;
}

/// Read as fast as it goes under a running render, the clock never jumps; transports come through whole.
static void clockAndTransport()
{
    static reps::Drums d;
    d.onPrepare(kFrames, kRate);
    std::atomic<bool> go{true};
    std::thread render([&] {
        std::vector<float> out(kFrames * 2);
        auto next = std::chrono::steady_clock::now();
        while (go) {
            d.mix(out.data(), kFrames);
            next += std::chrono::microseconds(1000000ull * kFrames / kRate);
            std::this_thread::sleep_until(next);
        }
    });
    std::thread pads([&] {
        while (go) {
            d.hit(reps::Voice::Kick, 0.5f);
            std::this_thread::sleep_for(std::chrono::microseconds(700));
        }
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    reps::Transport t;
    t.running = true;
    t.tempo.n = 1;
    double last = d.now(), worst = 0;
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    while (std::chrono::steady_clock::now() < end) {
        t.nLanes = (t.nLanes + 1) % 16;
        d.setTransport(t);
        const double now = d.now();
        worst = std::fmax(worst, std::fabs(now - last));
        last = now;
    }
    d.stopTransport();
    go = false;
    render.join();
    pads.join();
    CHECK(worst < 0.05);
}

int main()
{
    clockDuringBlock();
    clockAndTransport();
    std::printf(s_fail ? "%d failed\n" : "ok\n", s_fail);
    return s_fail != 0;
}
