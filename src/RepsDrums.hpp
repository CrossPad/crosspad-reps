// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsDrums.hpp
 * @brief REPS' sound and clock: a small drum synth (the prototype's kit:
 *        swept sines, filtered noise) as a generator on the audio module,
 *        and the audio clock the game judges by.
 *
 * Threads:
 *  - the pads' task calls hit() (a lock-free ring, drained at the start of
 *    the next block, so a pad sounds with no added latency) and now();
 *  - the LVGL thread calls setTransport() (a seqlock) and now();
 *  - the render calls mix(): it schedules the click and the demo track
 *    sample-accurately from the transport's tempo segments, and plays.
 * mix() allocates nothing, locks nothing, logs nothing.
 *
 * The clock is the engine's sample counter: now() is the frame being
 * rendered, interpolated between blocks with the platform clock, in seconds.
 */
#pragma once

#include <atomic>
#include <climits>
#include <cstdint>

#include "crosspad/audio/IAudioNode.hpp"

#include "RepsLessons.hpp"
#include "RepsTiming.hpp"

namespace reps {

/// What the render plays on its own: the click and the demo (guide) track.
struct Transport {
    bool running = false;
    bool click = true;
    bool demo = false;
    float demoGain = 0.28f;
    int32_t firstRep = -1;          ///< -1 = the count-in bar (click only)
    int32_t endRep = INT32_MAX;     ///< the first rep not played
    Tempo tempo;
    uint8_t nLanes = 0;
    uint8_t laneVoice[16] = {};
    uint16_t laneSteps[16] = {};
};

class Drums final : public crosspad::IAudioNode {
public:
    Drums();

    /* ── any thread ── */
    /// Audio time in seconds: the frame being rendered now.
    double now() const;
    /// A pad's sound, from the next block. Gain 0..1. Safe from any thread.
    void hit(Voice v, float gain);
    /// What the render schedules from now on (LVGL thread).
    void setTransport(const Transport& t);
    void stopTransport();

    /* ── IAudioNode ── */
    const char* name() const override { return "Reps"; }
    bool isGenerator() const override { return true; }
    void onPrepare(uint32_t maxFrames, uint32_t sampleRate) override;
    void mix(float* out, uint32_t frames) override;
    bool lastMixSilent() const override { return silent_; }

    /// One part of a sound (RepsDrums.cpp's kit table).
    struct Part;

private:
    struct Layer {
        bool active = false;
        uint8_t kind = 0, wave = 0, filt = 0;
        uint32_t delay = 0, left = 0, sweep = 0;
        float phase = 0, inc = 0, incMul = 1, gain = 0, gainMul = 1;
        float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    };
    struct Hit {
        uint8_t voice;
        float gain;
    };
    struct Slot {
        std::atomic<uint32_t> seq;
        Hit h;
    };
    static constexpr int kLayers = 40;
    static constexpr uint32_t kRing = 32;   // power of two
    static constexpr int kTable = 1024;

    void trigger(int voice, float gain, uint32_t delay);   // voice: Voice, or kClick/kAccent
    void start(const Part& p, float gain, uint32_t delay);
    float noise();
    void schedule(uint32_t frames);
    bool popHit(Hit& h);

    float rate_ = 0;
    uint32_t maxFrames_ = 64;
    uint64_t frame_ = 0;            // render thread
    uint32_t rng_ = 0x9E3779B9u;
    bool silent_ = true;
    Layer layers_[kLayers];
    float table_[kTable + 1];

    // the clock, published once a block
    std::atomic<uint32_t> clockSeq_{0};
    uint64_t clockFrame_ = 0;
    int64_t clockUs_ = 0;
    std::atomic<uint32_t> clockRate_{0};

    // pad hits: many producers, the render consumes
    Slot ring_[kRing];
    std::atomic<uint32_t> head_{0};
    uint32_t tail_ = 0;

    // the transport: LVGL writes, the render copies
    std::atomic<uint32_t> trSeq_{0};
    Transport tr_;
    Transport trRt_;                // the render's copy
};

} // namespace reps
