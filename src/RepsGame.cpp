// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsGame.cpp
 * @brief One run of a lesson (see RepsGame.hpp), the prototype's rules:
 *        PERFECT within 40 ms, GOOD within 100 ms, a note unjudged 100 ms
 *        after its time a MISS, a hit near no note an EXTRA. A rep scores
 *        (P + G/2) / notes - 5 % per EXTRA; clean = no MISS and >= 90 %.
 */

#include "RepsGame.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace reps {

namespace {
constexpr uint32_t kLime = 0xC6FF47, kAmber = 0xFFC857, kRed = 0xFF5C5C, kBlue = 0x4EA6D3;
constexpr uint32_t kTeal = 0x4FE0B0, kPurple = 0xA77BF0;
} // namespace

uint32_t voiceColor(Voice v)
{
    switch (v) {
        case Voice::Kick: return kRed;
        case Voice::Snare: return kAmber;
        case Voice::Hat:
        case Voice::Open:
        case Voice::Shak: return kTeal;
        case Voice::Clap:
        case Voice::Snap: return kPurple;
        case Voice::Crash:
        case Voice::Ride: return kLime;
        case Voice::Bell:
        case Voice::Fx: return kAmber;
        default: return kBlue;   // RIM, toms, PERC
    }
}

Voice defaultVoice(int pad)
{
    static const Voice k[16] = {Voice::Kick,  Voice::Snare,  Voice::Hat,   Voice::Open,  Voice::Clap, Voice::Rim,
                                Voice::Snap,  Voice::Shak,   Voice::TomLo, Voice::TomMid, Voice::TomHi, Voice::Perc,
                                Voice::Crash, Voice::Ride,   Voice::Bell,  Voice::Fx};
    return (pad >= 1 && pad <= 16) ? k[pad - 1] : Voice::Kick;
}

uint32_t levelColor(int level)
{
    static const uint32_t k[8] = {kLime, kLime, kLime, kTeal, kAmber, kAmber, kRed, kPurple};
    return k[level >= 0 && level <= 7 ? level : 0];
}

/* ── the run ─────────────────────────────────────────────────────────── */

void Game::begin(const Lesson* l, Mode m)
{
    lesson = l;
    mode = m;
    playing_ = false;
    done_ = false;
    tempo.n = 0;
    autoTempo = m == Mode::Practice;
    demo = true;
    final = -1;
    repN = clean = streak = 0;
    best = 0;
    nLast = nPlay = 0;
    std::memset(counts, 0, sizeof counts);
    lastHit = LastHit{};
    toast.on = false;
    for (double& f : flash) f = -1e9;
    for (RepJ& j : j_) j.rep = INT32_MIN;
    pendBpm_ = 0;
    played_ = 0;
}

void Game::start(double at)
{
    const int bpm = pendBpm_ ? pendBpm_ : lesson->bpm;
    tempo.reset(-1, at, (float)bpm);
    final = -1;
    for (RepJ& j : j_) j.rep = INT32_MIN;
    toast.on = false;
    playing_ = true;
}

void Game::stop()
{
    playing_ = false;
    toast.on = false;
}

void Game::setBpm(double now, int bpm)
{
    if (bpm < kMinBpm) bpm = kMinBpm;
    if (bpm > kMaxBpm) bpm = kMaxBpm;
    if (!playing_) {
        pendBpm_ = bpm;
        return;
    }
    tempo.change(tempo.repAt(now) + 1, (float)bpm);
    char a[24];
    std::snprintf(a, sizeof a, "TEMPO %d", bpm);
    say(a, "FROM NEXT REP", kBlue, now);
}

int Game::bpmShown(double now) const
{
    if (playing_ && tempo.n) return (int)std::lround(tempo.bpmAt(now));
    return pendBpm_ ? pendBpm_ : lesson->bpm;
}

uint32_t Game::chromeKey(double now) const
{
    uint32_t h = 2166136261u;
    auto mixIn = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
    const int r0 = playing_ ? tempo.repAt(now) : -1;
    mixIn((uint32_t)bpmShown(now));
    mixIn((uint32_t)(playing_ && r0 >= 0 ? repNumber(r0) : repN));
    // repN, not nLast: the strip holds 8 reps, so its length stops changing
    // at the eighth while its content moves on with every rep after it.
    mixIn((uint32_t)repN);
    mixIn((uint32_t)clean);
    mixIn((uint32_t)demo | ((uint32_t)playing_ << 1) | ((uint32_t)autoTempo << 2));
    return h;
}

int Game::takePlayedReps()
{
    const int n = played_;
    played_ = 0;
    return n;
}

Game::RepJ& Game::slot(int r)
{
    RepJ& j = j_[r & 3];
    if (j.rep != r) {
        j.rep = r;
        std::memset(j.q, 0, sizeof j.q);
        j.extra = 0;
    }
    return j;
}

Q Game::judged(int r, int l, int s) const
{
    const RepJ& j = j_[r & 3];
    return j.rep == r ? (Q)j.q[l][s] : Q::None;
}

void Game::say(const char* a, const char* b, uint32_t color, double t)
{
    std::snprintf(toast.a, sizeof toast.a, "%s", a);
    std::snprintf(toast.b, sizeof toast.b, "%s", b);
    toast.color = color;
    toast.t = t;
    toast.on = true;
}

/* ── judging ─────────────────────────────────────────────────────────── */

void Game::hit(int lane, double t)
{
    if (lane < 0 || !lesson || lane >= lesson->nLanes) return;
    flash[lane] = t;
    if (!playing_) return;
    const int r0 = tempo.repAt(t);
    const Lane& ln = lesson->lanes[lane];
    int bestR = 0, bestS = -1;
    double bd = 9;
    for (int r = r0 - 1; r <= r0 + 1; ++r) {
        if (r < 0 || r <= final) continue;
        for (int s = 0; s < kSteps; ++s) {
            if (!ln.hit(s) || judged(r, lane, s) != Q::None) continue;
            const double d = t - tempo.noteT(r, s);
            if (std::fabs(d) < std::fabs(bd)) {
                bd = d;
                bestR = r;
                bestS = s;
            }
        }
    }
    if (bestS >= 0 && std::fabs(bd) <= kGood) {
        const Q q = std::fabs(bd) <= kPerfect ? Q::Perfect : Q::Good;
        slot(bestR).q[lane][bestS] = (uint8_t)q;
        ++streak;
        lastHit = LastHit{q, bd, t, lane};
    } else if (r0 >= 0) {
        ++slot(r0).extra;
        streak = 0;
        lastHit = LastHit{Q::Extra, 0, t, lane};
    }
}

void Game::missWatch(double now)
{
    const int r0 = tempo.repAt(now);
    for (int r = r0 - 1 < 0 ? 0 : r0 - 1; r <= r0; ++r) {
        if (r <= final) continue;
        for (int l = 0; l < lesson->nLanes; ++l)
            for (int s = 0; s < kSteps; ++s) {
                if (!lesson->lanes[l].hit(s) || judged(r, l, s) != Q::None) continue;
                if (now > tempo.noteT(r, s) + kGood) {
                    slot(r).q[l][s] = (uint8_t)Q::Miss;
                    streak = 0;
                    lastHit = LastHit{Q::Miss, 0, now, l};
                }
            }
    }
}

void Game::finalize(double now)
{
    for (int r = final + 1 < 0 ? 0 : final + 1;; ++r) {
        if (now < tempo.repStart(r + 1) + kGood + 0.02) break;
        RepJ& j = slot(r);
        int p = 0, g = 0, m = 0;
        for (int l = 0; l < lesson->nLanes; ++l)
            for (int s = 0; s < kSteps; ++s) {
                if (!lesson->lanes[l].hit(s)) continue;
                const Q q = (Q)j.q[l][s];
                if (q == Q::Perfect) ++p;
                else if (q == Q::Good) ++g;
                else {
                    ++m;
                    j.q[l][s] = (uint8_t)Q::Miss;
                }
            }
        const int n = p + g + m;
        float acc = n ? (p + 0.5f * g) / n - 0.05f * j.extra : 0.0f;
        if (acc < 0) acc = 0;
        const bool cl = m == 0 && acc >= 0.9f;
        final = r;
        ++repN;
        if (p + g) ++played_;
        if (nLast == 8) {
            for (int i = 1; i < 8; ++i) last[i - 1] = last[i];
            nLast = 7;
        }
        last[nLast++] = RepResult{acc, cl};
        if (acc > best) best = acc;
        clean = cl ? clean + 1 : 0;

        char a[24], b[40];
        const uint32_t col = cl ? kLime : acc >= 0.7f ? kAmber : kRed;
        if (mode == Mode::Play) {
            playAcc[nPlay++] = acc;
            counts[0] += p;
            counts[1] += g;
            counts[2] += m;
            if (nPlay >= kPlayReps) {
                done_ = true;
                stop();
                return;
            }
            std::snprintf(a, sizeof a, "REP %d / %d", nPlay, kPlayReps);
            std::snprintf(b, sizeof b, "%d%%", (int)std::lround(acc * 100));
            say(a, b, acc >= 0.9f ? kLime : acc >= 0.7f ? kAmber : kRed, now);
            continue;
        }
        if (cl && clean >= kCleanNeed && autoTempo) {
            clean = 0;
            // AUTO ends at the lesson's tempo + kGoalOver; there, and above it
            // (the learner's own +4), a clean rep is announced like any other.
            const int cur = (int)std::lround(tempo.segFor(r + 1).bpm);
            const int goal = lesson->bpm + kGoalOver;
            if (cur < goal) {
                const int bpm = cur + kTempoUp < goal ? cur + kTempoUp : goal;
                tempo.change(r + 2, (float)bpm);
                std::snprintf(b, sizeof b, "%d BPM \xC2\xB7 FROM REP %d", bpm, repN + 2);
                say(bpm >= goal ? "GOAL TEMPO" : "TEMPO UP", b, kLime, now);
                continue;
            }
        }
        std::snprintf(a, sizeof a, "REP %d", repN);
        if (cl) std::snprintf(b, sizeof b, "%d%% \xC2\xB7 CLEAN", (int)std::lround(acc * 100));
        else if (m) std::snprintf(b, sizeof b, "%d%% \xC2\xB7 %d MISSED", (int)std::lround(acc * 100), m);
        else std::snprintf(b, sizeof b, "%d%%", (int)std::lround(acc * 100));
        say(a, b, col, now);
    }
}

void Game::tick(double now)
{
    if (!playing_ || !lesson) return;
    missWatch(now);
    finalize(now);
}

} // namespace reps
