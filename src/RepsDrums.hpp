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
 *  - the LVGL thread calls setTransport() and now();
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
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "crosspad/audio/IAudioNode.hpp"

#include "RepsLessons.hpp"
#include "RepsTiming.hpp"

namespace reps {

/**
 * @brief A value one thread writes and any reads, without either waiting for
 *        the other's lock: a reader that meets a write tries again.
 *
 * In 32-bit words: the ESP32 has no wider atomic without a lock.
 */
template <typename T>
class Shared {
public:
    void write(const T& v)
    {
        uint32_t words[kWords] = {};
        std::memcpy(words, &v, sizeof(T));
        const uint32_t seq = seq_.load(std::memory_order_relaxed);
        seq_.store(seq + 1, std::memory_order_relaxed);   // odd: half written
        for (size_t i = 0; i < kWords; ++i) words_[i].store(words[i], std::memory_order_release);
        seq_.store(seq + 2, std::memory_order_release);
    }
    /// False when a write came in between: @p v is as it was.
    bool tryRead(T& v) const
    {
        uint32_t words[kWords];
        const uint32_t seq = seq_.load(std::memory_order_acquire);
        if (seq & 1u) return false;
        for (size_t i = 0; i < kWords; ++i) words[i] = words_[i].load(std::memory_order_acquire);
        if (seq_.load(std::memory_order_relaxed) != seq) return false;
        std::memcpy(&v, words, sizeof(T));
        return true;
    }
    /// Counts the writes: unlike what it was, there is something new.
    uint32_t version() const { return seq_.load(std::memory_order_relaxed); }

private:
    static_assert(std::is_trivially_copyable<T>::value, "copied as words");
    static constexpr size_t kWords = (sizeof(T) + 3) / 4;
    std::atomic<uint32_t> seq_{0};
    std::atomic<uint32_t> words_[kWords] = {};
};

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
    struct Block {
        uint64_t frame;             // its first
        int64_t us;                 // when it was rendered
    };
    Shared<Block> clock_;
    std::atomic<uint32_t> clockRate_{0};

    // pad hits: many producers, the render consumes
    Slot ring_[kRing];
    std::atomic<uint32_t> head_{0};
    uint32_t tail_ = 0;

    // the transport: the LVGL thread writes, the render copies
    Shared<Transport> tr_;
    Transport trRt_;                // the render's copy
    uint32_t trVersion_ = 0;        // and which it is of
};

} // namespace reps
