// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsGame.hpp
 * @brief One run of a lesson: the tempo segments, every hit judged against
 *        the nearest note of its lane, reps scored as they end, AUTO tempo
 *        and the scored run of four reps. No platform code: all times are
 *        audio seconds handed in by the caller (the LVGL thread).
 */
#pragma once

#include <cstdint>

#include "RepsLessons.hpp"
#include "RepsTiming.hpp"

namespace reps {

enum class Mode : uint8_t { Practice, Play };
enum class Q : uint8_t { None, Perfect, Good, Miss, Extra };

struct RepResult {
    float acc;
    bool clean;
};

struct Toast {
    char a[24];
    char b[40];
    uint32_t color;
    double t;
    bool on;
};

struct LastHit {
    Q q = Q::None;
    double d = 0;       ///< seconds early (<0) or late (>0)
    double t = -1e9;
    int lane = -1;
};

class Game {
public:
    static constexpr double kPerfect = 0.040;
    static constexpr double kGood = 0.100;
    static constexpr int kCleanNeed = 3;
    static constexpr int kTempoUp = 4;
    static constexpr int kMinBpm = 40, kMaxBpm = 200;

    /// A new run of @p lesson in @p mode, not started yet (the idle overlay).
    void begin(const Lesson* lesson, Mode mode);
    /// The count-in bar from @p at, then the loop.
    void start(double at);
    void stop();
    bool playing() const { return playing_; }

    /// ±4 in Practice: from the next rep (or the start, while idle).
    void setBpm(double now, int bpm);
    int bpmShown(double now) const;

    /// A hit on lane @p lane at audio time @p t (lane < 0: not judged).
    void hit(int lane, double t);
    /// Misses, finished reps, AUTO tempo; call every frame.
    void tick(double now);

    /// Reps played since the last call, for the daily goal and the streak: a
    /// scored rep with at least one PERFECT or GOOD hit. A rep nobody played
    /// (every note missed, or pads hit only away from the notes) still gets
    /// its number and its place in LAST REPS, but is not counted here.
    int takePlayedReps();
    /// Play mode: all four reps are in.
    bool done() const { return done_; }

    /// The judgement of a note, None when not judged yet.
    Q judged(int rep, int lane, int step) const;
    /// The rep number the bar starting with rep @p r will become.
    int repNumber(int r) const { return repN + (r - final); }
    /// A value that changes whenever something the Practice screen draws
    /// outside its moving lanes changes: the tempo, the rep number, the clean
    /// boxes, the LAST REPS strip, the DEMO / AUTO keys. The UI redraws the
    /// whole screen when it does, and only the lanes otherwise.
    uint32_t chromeKey(double now) const;

    /// The run as bytes, for the same game drawn on a computer: hands every
    /// field to @p io, which writes it down or puts another value in it
    /// (RepsFeed.hpp). `lesson` is the caller's.
    template <class Io>
    void feed(Io& io)
    {
        io(mode);
        io(playing_);
        io(done_);
        io(autoTempo);
        io(demo);
        io(pendBpm_);
        io.count(tempo.n, Tempo::kMax);
        for (int i = 0; i < tempo.n; ++i) {
            io(tempo.seg[i].rep);
            io(tempo.seg[i].t);
            io(tempo.seg[i].bpm);
        }
        io(final);
        io(repN);
        io(clean);
        io(streak);
        io(best);
        io.count(nLast, 8);
        for (int i = 0; i < nLast; ++i) {
            io(last[i].acc);
            io(last[i].clean);
        }
        io(lastHit.q);
        io(lastHit.d);
        io(lastHit.t);
        io(lastHit.lane);
        io(toast.on);
        if (toast.on) {
            io(toast.a);
            io(toast.b);
            io(toast.color);
            io(toast.t);
        }
        for (int l = 0; l < lesson->nLanes; ++l) io(flash[l]);
        for (RepJ& j : j_) {
            io(j.rep);
            io(j.extra);
            for (int l = 0; l < lesson->nLanes; ++l) {
                uint32_t q = 0;   // two bits a step: None, Perfect, Good or Miss
                for (int s = 0; s < kSteps; ++s) q |= (uint32_t)(j.q[l][s] & 3u) << (2 * s);
                io(q);
                for (int s = 0; s < kSteps; ++s) j.q[l][s] = (uint8_t)((q >> (2 * s)) & 3u);
            }
        }
    }

    const Lesson* lesson = nullptr;
    Mode mode = Mode::Practice;
    Tempo tempo;
    bool autoTempo = true;
    bool demo = true;
    int final = -1;     ///< the last rep scored
    int repN = 0;       ///< reps scored
    int clean = 0;      ///< clean reps in a row
    int streak = 0;     ///< judged hits in a row
    float best = 0;
    RepResult last[8] = {};
    int nLast = 0;
    float playAcc[kPlayReps] = {};
    int nPlay = 0;
    uint16_t counts[3] = {};   ///< Play: PERFECT, GOOD, MISS
    LastHit lastHit;
    Toast toast = {};
    double flash[16] = {};     ///< per lane: when it was last hit

private:
    struct RepJ {
        int32_t rep = INT32_MIN;
        uint8_t q[16][kSteps];
        uint8_t extra;
    };
    RepJ& slot(int r);
    void finalize(double now);
    void missWatch(double now);
    void say(const char* a, const char* b, uint32_t color, double t);

    RepJ j_[4];
    bool playing_ = false;
    bool done_ = false;
    int pendBpm_ = 0;
    int played_ = 0;
};

} // namespace reps
