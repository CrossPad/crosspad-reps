// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsDrums.cpp
 * @brief The drum synth and the audio clock (see RepsDrums.hpp).
 *
 * Each sound is the prototype's recipe: one to three parts, each a tone (a
 * sine, triangle, square or saw whose pitch falls exponentially over the
 * first 80 ms) or white noise through a band- or high-pass biquad, with an
 * exponential decay to -60 dB over the part's length.
 */

#include "RepsDrums.hpp"

#include <cmath>
#include <cstring>

#include "crosspad/platform/IClock.hpp"

namespace reps {

namespace {

enum : uint8_t { kTone, kNoise };
enum : uint8_t { kSine, kTri, kSquare, kSaw };
enum : uint8_t { kNoFilt, kBp, kHp };

constexpr int kClick = (int)Voice::Count;   // the metronome
constexpr int kAccent = kClick + 1;         // its first beat
constexpr float kMaster = 0.7f;
constexpr double kTwoPi = 6.283185307179586;

} // namespace

struct Drums::Part {
    uint8_t kind, wave, filt;
    float f0, f1, dur, vol, q, delay;
};

/* The kit, part by part: kind, wave, filter, f0, f1, length s, volume,
 * filter Q (high-pass Q in dB, as WebAudio reads it), delay s. An unused
 * part has length 0. */
#define TONE(w, f0, f1, d, v) {kTone, w, kNoFilt, f0, f1, d, v, 0, 0}
#define NOISE(t, f, q, d, v, dl) {kNoise, 0, t, f, f, d, v, q, dl}

static const Drums::Part kKit[(int)Voice::Count + 2][3] = {
    /* Kick   */ {TONE(kSine, 160, 48, 0.35f, 1.0f)},
    /* Snare  */ {NOISE(kBp, 1700, 0.8f, 0.18f, 0.7f, 0), TONE(kTri, 220, 160, 0.08f, 0.4f)},
    /* Hat    */ {NOISE(kHp, 8000, 0.7f, 0.05f, 0.35f, 0)},
    /* Open   */ {NOISE(kHp, 7000, 0.7f, 0.28f, 0.3f, 0)},
    /* Clap   */ {NOISE(kBp, 1200, 1.4f, 0.03f, 0.5f, 0), NOISE(kBp, 1200, 1.4f, 0.03f, 0.5f, 0.01f),
                  NOISE(kBp, 1200, 1.4f, 0.14f, 0.5f, 0.02f)},
    /* Rim    */ {TONE(kSquare, 1700, 1600, 0.03f, 0.25f), NOISE(kBp, 3000, 3.0f, 0.02f, 0.3f, 0)},
    /* Snap   */ {NOISE(kBp, 2400, 2.0f, 0.05f, 0.5f, 0)},
    /* Shak   */ {NOISE(kHp, 6000, 1.0f, 0.04f, 0.22f, 0)},
    /* TomLo  */ {TONE(kSine, 224, 140, 0.3f, 0.7f)},
    /* TomMid */ {TONE(kSine, 280, 175, 0.3f, 0.7f)},
    /* TomHi  */ {TONE(kSine, 352, 220, 0.3f, 0.7f)},
    /* Perc   */ {TONE(kSine, 620, 420, 0.12f, 0.5f)},
    /* Crash  */ {NOISE(kHp, 5000, 0.5f, 1.2f, 0.35f, 0)},
    /* Ride   */ {NOISE(kBp, 6000, 2.0f, 0.6f, 0.25f, 0), TONE(kSquare, 3200, 3200, 0.4f, 0.03f)},
    /* Bell   */ {TONE(kSquare, 800, 800, 0.25f, 0.15f), TONE(kSquare, 540, 540, 0.25f, 0.12f)},
    /* Fx     */ {TONE(kSaw, 300, 2400, 0.3f, 0.2f)},
    /* click  */ {TONE(kSquare, 1200, 1200, 0.03f, 0.12f)},
    /* accent */ {TONE(kSquare, 1800, 1800, 0.03f, 0.12f)},
};

#undef TONE
#undef NOISE

Drums::Drums()
{
    for (int i = 0; i <= kTable; ++i) table_[i] = (float)std::sin(kTwoPi * i / kTable);
    for (uint32_t i = 0; i < kRing; ++i) ring_[i].seq.store(i, std::memory_order_relaxed);
}

void Drums::onPrepare(uint32_t maxFrames, uint32_t sampleRate)
{
    maxFrames_ = maxFrames ? maxFrames : 64;
    rate_ = (float)sampleRate;
    clockRate_.store(sampleRate, std::memory_order_release);
}

/* ── the clock ───────────────────────────────────────────────────────── */

double Drums::now() const
{
    const uint32_t rate = clockRate_.load(std::memory_order_acquire);
    const int64_t us = crosspad::getClock().getTimeUs();
    if (!rate) return us / 1e6;
    uint64_t frame = 0;
    int64_t at = 0;
    for (int tries = 0; tries < 8; ++tries) {
        const uint32_t s1 = clockSeq_.load(std::memory_order_acquire);
        if (s1 & 1u) continue;
        frame = clockFrame_;
        at = clockUs_;
        std::atomic_thread_fence(std::memory_order_acquire);
        if (clockSeq_.load(std::memory_order_relaxed) == s1) break;
    }
    double ahead = (double)(us - at) * rate / 1e6;
    if (ahead < 0) ahead = 0;
    if (ahead > 4.0 * maxFrames_) ahead = 4.0 * maxFrames_;
    return ((double)frame + ahead) / rate;
}

/* ── pad hits ────────────────────────────────────────────────────────── */

void Drums::hit(Voice v, float gain)
{
    uint32_t pos = head_.load(std::memory_order_relaxed);
    for (;;) {
        Slot& s = ring_[pos & (kRing - 1)];
        const uint32_t seq = s.seq.load(std::memory_order_acquire);
        const int32_t dif = (int32_t)(seq - pos);
        if (dif == 0) {
            if (head_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                s.h = Hit{(uint8_t)v, gain};
                s.seq.store(pos + 1, std::memory_order_release);
                return;
            }
        } else if (dif < 0) {
            return;   // full: a 32-hit burst within one block
        } else {
            pos = head_.load(std::memory_order_relaxed);
        }
    }
}

bool Drums::popHit(Hit& h)
{
    Slot& s = ring_[tail_ & (kRing - 1)];
    const uint32_t seq = s.seq.load(std::memory_order_acquire);
    if ((int32_t)(seq - (tail_ + 1)) < 0) return false;
    h = s.h;
    s.seq.store(tail_ + kRing, std::memory_order_release);
    ++tail_;
    return true;
}

/* ── the transport ───────────────────────────────────────────────────── */

void Drums::setTransport(const Transport& t)
{
    trSeq_.fetch_add(1, std::memory_order_acq_rel);
    std::atomic_thread_fence(std::memory_order_release);
    tr_ = t;
    std::atomic_thread_fence(std::memory_order_release);
    trSeq_.fetch_add(1, std::memory_order_acq_rel);
}

void Drums::stopTransport()
{
    Transport t = tr_;   // ours: only this thread writes it
    t.running = false;
    setTransport(t);
}

/// The click and the demo notes that fall in this block, at their frame.
void Drums::schedule(uint32_t frames)
{
    const uint32_t s1 = trSeq_.load(std::memory_order_acquire);
    if (!(s1 & 1u)) {
        Transport copy = tr_;
        std::atomic_thread_fence(std::memory_order_acquire);
        if (trSeq_.load(std::memory_order_relaxed) == s1) trRt_ = copy;
    }
    const Transport& t = trRt_;
    if (!t.running || !t.tempo.n) return;
    const double t0 = (double)frame_ / rate_;
    const double t1 = (double)(frame_ + frames) / rate_;
    const int r0 = t.tempo.repAt(t0);
    for (int r = r0; r <= r0 + 1; ++r) {
        if (r < t.firstRep || r >= t.endRep) continue;
        for (int s = 0; s < kSteps; ++s) {
            const double tn = t.tempo.noteT(r, s);
            if (tn < t0 || tn >= t1) continue;
            uint32_t off = (uint32_t)((tn - t0) * rate_);
            if (off >= frames) off = frames - 1;
            if (t.click && s % 4 == 0) trigger(s == 0 ? kAccent : kClick, 1.0f, off);
            if (r >= 0 && t.demo)
                for (int l = 0; l < t.nLanes; ++l)
                    if ((t.laneSteps[l] >> s) & 1u) trigger(t.laneVoice[l], t.demoGain, off);
        }
    }
}

/* ── the voices ──────────────────────────────────────────────────────── */

float Drums::noise()
{
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return (float)(int32_t)rng_ * (1.0f / 2147483648.0f);
}

void Drums::trigger(int voice, float gain, uint32_t delay)
{
    if (voice < 0 || voice > kAccent) return;
    for (const Part& p : kKit[voice]) {
        if (p.dur <= 0) break;
        start(p, gain, delay);
    }
}

void Drums::start(const Part& p, float gain, uint32_t delay)
{
    Layer* L = nullptr;
    for (Layer& l : layers_)
        if (!l.active) {
            L = &l;
            break;
        }
    if (!L) {   // steal the quietest
        L = &layers_[0];
        for (Layer& l : layers_)
            if (l.gain < L->gain) L = &l;
    }
    Layer& l = *L;
    l = Layer{};
    l.active = true;
    l.kind = p.kind;
    l.wave = p.wave;
    l.filt = p.filt;
    l.delay = delay + (uint32_t)(p.delay * rate_);
    l.left = (uint32_t)((p.dur + 0.02f) * rate_);
    l.gain = p.vol * gain * kMaster;
    l.gainMul = std::pow(0.001f, 1.0f / (p.dur * rate_));
    if (p.kind == kTone) {
        l.inc = p.f0 / rate_;
        const float sweep = p.dur < 0.08f ? p.dur : 0.08f;
        if (p.f1 != p.f0) {
            l.sweep = (uint32_t)(sweep * rate_);
            l.incMul = std::pow(p.f1 / p.f0, 1.0f / (sweep * rate_));
        }
        return;
    }
    const double w0 = kTwoPi * p.f0 / rate_;
    const double cs = std::cos(w0);
    if (p.filt == kBp) {
        const double alpha = std::sin(w0) / (2.0 * p.q);
        const double a0 = 1.0 + alpha;
        l.b0 = (float)(alpha / a0);
        l.b1 = 0;
        l.b2 = (float)(-alpha / a0);
        l.a1 = (float)(-2.0 * cs / a0);
        l.a2 = (float)((1.0 - alpha) / a0);
    } else {
        const double q = std::pow(10.0, p.q / 20.0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        l.b0 = (float)((1.0 + cs) / 2.0 / a0);
        l.b1 = (float)(-(1.0 + cs) / a0);
        l.b2 = l.b0;
        l.a1 = (float)(-2.0 * cs / a0);
        l.a2 = (float)((1.0 - alpha) / a0);
    }
}

void Drums::mix(float* out, uint32_t frames)
{
    if (rate_ <= 0) return;

    clockSeq_.fetch_add(1, std::memory_order_acq_rel);
    clockFrame_ = frame_;
    clockUs_ = crosspad::getClock().getTimeUs();
    clockSeq_.fetch_add(1, std::memory_order_release);

    Hit h;
    while (popHit(h)) trigger(h.voice, h.gain, 0);
    schedule(frames);

    bool any = false;
    for (Layer& l : layers_) {
        if (!l.active) continue;
        any = true;
        for (uint32_t i = 0; i < frames; ++i) {
            if (l.delay) {
                --l.delay;
                continue;
            }
            float s;
            if (l.kind == kTone) {
                const float p = l.phase;
                switch (l.wave) {
                    case kSine: {
                        const float x = p * kTable;
                        const int k = (int)x;
                        s = table_[k] + (table_[k + 1] - table_[k]) * (x - k);
                        break;
                    }
                    case kTri: s = p < 0.25f ? 4 * p : (p < 0.75f ? 2 - 4 * p : 4 * p - 4); break;
                    case kSquare: s = p < 0.5f ? 1.0f : -1.0f; break;
                    default: s = 2 * p - 1; break;
                }
                l.phase += l.inc;
                if (l.phase >= 1.0f) l.phase -= 1.0f;
                if (l.sweep) {
                    l.inc *= l.incMul;
                    --l.sweep;
                }
            } else {
                const float x = noise();
                s = l.b0 * x + l.z1;
                l.z1 = l.b1 * x - l.a1 * s + l.z2;
                l.z2 = l.b2 * x - l.a2 * s;
            }
            s *= l.gain;
            l.gain *= l.gainMul;
            out[2 * i] += s;
            out[2 * i + 1] += s;
            if (--l.left == 0) {
                l.active = false;
                break;
            }
        }
    }
    silent_ = !any;
    frame_ += frames;
}

} // namespace reps
