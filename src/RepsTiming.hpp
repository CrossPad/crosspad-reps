// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsTiming.hpp
 * @brief The run's clock: tempo segments in audio time (seconds of the
 *        engine's sample counter). One rep = 4 beats = 16 steps. A tempo
 *        change always starts at a future rep boundary, so notes already on
 *        screen never jump. Shared by the game (LVGL thread) and the engine,
 *        which schedules the click and the demo from the same segments.
 */
#pragma once

#include <cmath>
#include <cstdint>

namespace reps {

struct Seg {
    int32_t rep;    ///< the first rep at this tempo
    double t;       ///< when that rep starts
    float bpm;
};

struct Tempo {
    static constexpr int kMax = 8;
    Seg seg[kMax];
    uint8_t n = 0;

    static double repDur(const Seg& s) { return 240.0 / s.bpm; }

    const Seg& segFor(int r) const
    {
        const Seg* s = &seg[0];
        for (int i = 1; i < n; ++i)
            if (seg[i].rep <= r) s = &seg[i];
        return *s;
    }
    const Seg& segAt(double t) const
    {
        const Seg* s = &seg[0];
        for (int i = 1; i < n; ++i)
            if (seg[i].t <= t) s = &seg[i];
        return *s;
    }
    double repStart(int r) const
    {
        const Seg& s = segFor(r);
        return s.t + (r - s.rep) * repDur(s);
    }
    int repAt(double t) const
    {
        const Seg& s = segAt(t);
        return s.rep + (int)std::floor((t - s.t) / repDur(s));
    }
    double noteT(int r, int step) const { return repStart(r) + step * repDur(segFor(r)) / 16.0; }
    float bpmAt(double t) const { return segAt(t).bpm; }

    void reset(int rep, double t, float bpm)
    {
        seg[0] = Seg{rep, t, bpm};
        n = 1;
    }
    /// A new tempo from rep @p r on; segments at or after @p r are dropped.
    void change(int r, float bpm)
    {
        const double t = repStart(r);
        while (n > 1 && seg[n - 1].rep >= r) --n;
        if (n == 1 && seg[0].rep >= r) n = 0;
        if (n == kMax) {   // the oldest goes: its reps are long past
            for (int i = 1; i < n; ++i) seg[i - 1] = seg[i];
            --n;
        }
        seg[n++] = Seg{r, t, bpm};
    }
};

} // namespace reps
