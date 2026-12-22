// SPDX-License-Identifier: GPL-3.0-or-later
// Host test of REPS' game, lessons and progress (no LVGL, no board):
//   c++ -std=c++17 -O1 -Wall -Wextra -Werror -I src tests/test_game.cpp
//       src/RepsGame.cpp src/RepsLessons.cpp src/RepsProgress.cpp -o /tmp/reps_test && /tmp/reps_test
// (one command; no backslash here, it would continue the comment)

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <string>

#include "RepsGame.hpp"
#include "RepsProgress.hpp"

using namespace reps;

static int s_fail = 0;
#define CHECK(c)                                                   \
    do {                                                           \
        if (!(c)) {                                                \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); \
            ++s_fail;                                              \
        }                                                          \
    } while (0)

static const Lesson& lessonOf(const char* name)
{
    for (const Course& c : kCourses)
        for (int i = 0; i < c.n; ++i)
            if (!std::strcmp(c.lessons[i].name, name)) return c.lessons[i];
    std::abort();
}

/// Plays reps [first, last) of @p g: every note hit at its time + @p off,
/// stepping the clock in 5 ms ticks like the UI.
static void play(Game& g, int first, int last, double off, double& now, bool skipLane1 = false)
{
    const Lesson& L = *g.lesson;
    for (int r = first; r < last; ++r)
        for (int s = 0; s < kSteps; ++s) {
            const double tn = g.tempo.noteT(r, s);
            while (now + 0.005 < tn + off) {
                now += 0.005;
                g.tick(now);
            }
            for (int l = 0; l < L.nLanes; ++l)
                if (L.lanes[l].hit(s) && !(skipLane1 && l == 1)) g.hit(l, tn + off);
        }
}

static void settle(Game& g, double& now, double until)
{
    while (now < until) {
        now += 0.005;
        g.tick(now);
    }
}

/// Runs @p g in 5 ms ticks until @p reps reps are scored, hitting every note
/// of every @p nth rep at its time + @p off. @p onRep is called in the tick
/// that scored a rep, with the redraw key from just before that tick.
template <class F>
static void loop(Game& g, double& now, int reps, double off, int nth, F onRep)
{
    const Lesson& L = *g.lesson;
    while (g.repN < reps && now < 600) {
        now += 0.005;
        const int r0 = g.tempo.repAt(now);
        for (int r = r0 - 1; r <= r0; ++r) {
            if (r < 0 || r <= g.final || r % nth) continue;
            for (int l = 0; l < L.nLanes; ++l)
                for (int s = 0; s < kSteps; ++s) {
                    const double tn = g.tempo.noteT(r, s) + off;
                    if (L.lanes[l].hit(s) && g.judged(r, l, s) == Q::None && tn <= now) g.hit(l, tn);
                }
        }
        const uint32_t before = g.chromeKey(now);
        const int n0 = g.repN;
        g.tick(now);
        if (g.repN != n0) onRep(before);
    }
}

int main()
{
    /* the content */
    int lessons = 0;
    for (const Course& c : kCourses) {
        CHECK(c.n >= 1 && c.n <= kMaxLessons);
        for (int i = 0; i < c.n; ++i) {
            const Lesson& L = c.lessons[i];
            ++lessons;
            CHECK(L.nLanes >= 1 && L.nLanes <= 16);
            for (int l = 1; l < L.nLanes; ++l) CHECK(L.lanes[l].pad > L.lanes[l - 1].pad);
        }
    }
    CHECK(lessons == 117);
    CHECK(lessonOf("FULL KIT 16").nLanes == 16);

    /* a perfect scored run: 4 reps, 100 %, 3 stars' worth */
    {
        Game g;
        g.begin(&lessonOf("FOUR ON FLOOR"), Mode::Play);
        double now = 10.0;
        g.start(now + 0.15);
        play(g, 0, 4, 0.0, now);
        settle(g, now, g.tempo.repStart(4) + 0.2);
        CHECK(g.done());
        CHECK(g.nPlay == 4);
        for (int i = 0; i < 4; ++i) CHECK(std::fabs(g.playAcc[i] - 1.0f) < 1e-6f);
        CHECK(g.counts[0] == 4 * 6 && g.counts[1] == 0 && g.counts[2] == 0);
        CHECK(g.takePlayedReps() == 4);
    }

    /* nothing played: four reps of misses */
    {
        Game g;
        g.begin(&lessonOf("BACKBEAT"), Mode::Play);
        double now = 0;
        g.start(0.15);
        settle(g, now, g.tempo.repStart(4) + 0.2);
        CHECK(g.done());
        for (int i = 0; i < 4; ++i) CHECK(g.playAcc[i] == 0.0f);
        CHECK(g.counts[2] == 4 * 4);
        CHECK(g.takePlayedReps() == 0);
    }

    /* Today's reps, the week and the streak are fed by takePlayedReps(): a
       rep is played when at least one of its notes was hit in time (PERFECT
       or GOOD). The loop running by itself earns nothing. */
    {
        const int32_t day = 20800;
        auto book = [&](Game& g, Progress& p) {   // what RepsUi's uiTick() does
            const int n = g.takePlayedReps();
            for (int i = 0; i < n; ++i) p.addRep(day);
            return n;
        };

        /* Practice left alone for six reps: the rep number runs on, nothing is booked. */
        {
            Game g;
            Progress p;
            g.begin(&kCourses[0].lessons[0], Mode::Practice);
            double now = 0;
            g.start(0.15);
            int booked = 0;
            while (g.repN < 6 && now < 60) {
                now += 0.005;
                g.tick(now);
                booked += book(g, p);
            }
            CHECK(g.repN == 6);
            CHECK(booked == 0);
            CHECK(p.repsOn(day) == 0 && !p.practised(day) && p.streak(day) == 0);
        }

        /* Every second rep played (GOOD, 60 ms late): those three count, and
           each is booked in the tick that scored it. */
        {
            Game g;
            Progress p;
            g.begin(&kCourses[0].lessons[0], Mode::Practice);
            g.autoTempo = false;
            double now = 0;
            g.start(0.15);
            int booked = 0, ticksWithTwo = 0;
            loop(g, now, 6, 0.060, 2, [&](uint32_t) {
                const int n = book(g, p);
                booked += n;
                ticksWithTwo += n > 1;
            });
            CHECK(booked == 3 && ticksWithTwo == 0);
            CHECK(p.repsOn(day) == 3 && p.practised(day) && p.streak(day) == 1);
        }

        /* One note of the bar landed, the rest missed: the rep counts. */
        {
            Game g;
            const Lesson& L = lessonOf("BACKBEAT");
            g.begin(&L, Mode::Practice);
            double now = 0;
            g.start(0.15);
            int lane = 0, step = 0;
            while (!L.lanes[lane].hit(step)) ++step;
            const double tn = g.tempo.noteT(0, step);
            settle(g, now, tn - 0.005);
            g.hit(lane, tn + 0.090);
            settle(g, now, g.tempo.repStart(1) + 0.2);
            CHECK(g.repN == 1 && g.last[0].acc > 0.0f && !g.last[0].clean);
            CHECK(g.takePlayedReps() == 1);
        }

        /* Pads hit, but never near a note (all EXTRA): not played. */
        {
            Game g;
            const Lesson& L = kCourses[0].lessons[0];
            g.begin(&L, Mode::Practice);
            double now = 0;
            g.start(0.15);
            int extras = 0;
            for (int s = 0; s + 1 < kSteps; ++s) {
                // Half-way between two sixteenths, where no note within 100 ms is.
                const double t = (g.tempo.noteT(0, s) + g.tempo.noteT(0, s + 1)) / 2;
                bool near = false;
                for (int k = 0; k < kSteps; ++k)
                    if (L.lanes[0].hit(k) && std::fabs(t - g.tempo.noteT(0, k)) <= Game::kGood + 0.005) near = true;
                if (near) continue;
                settle(g, now, t);
                g.hit(0, t);
                CHECK(g.lastHit.q == Q::Extra);
                ++extras;
            }
            CHECK(extras > 0);
            settle(g, now, g.tempo.repStart(1) + 0.2);
            CHECK(g.repN == 1);
            CHECK(g.takePlayedReps() == 0);
        }

        /* A note of the next rep hit early, before its bar line, belongs to
           that rep: the empty rep before it stays empty. */
        {
            Game g;
            const Lesson& L = kCourses[0].lessons[0];
            CHECK(L.lanes[0].hit(0));
            g.begin(&L, Mode::Practice);
            double now = 0;
            g.start(0.15);
            const double t = g.tempo.noteT(1, 0) - 0.030;
            settle(g, now, t);
            g.hit(0, t);
            CHECK(g.lastHit.q == Q::Perfect);
            settle(g, now, g.tempo.repStart(1) + 0.2);
            CHECK(g.repN == 1 && g.takePlayedReps() == 0);
            settle(g, now, g.tempo.repStart(2) + 0.2);
            CHECK(g.repN == 2 && g.takePlayedReps() == 1);
        }
    }

    /* 60 ms late = GOOD (half credit), 30 ms early = PERFECT */
    {
        Game g;
        g.begin(&lessonOf("ONE PAD PULSE"), Mode::Play);
        double now = 0;
        g.start(0.15);
        play(g, 0, 1, 0.060, now);
        CHECK(g.lastHit.q == Q::Good && g.lastHit.d > 0.05);
        play(g, 1, 2, -0.030, now);
        CHECK(g.lastHit.q == Q::Perfect && g.lastHit.d < 0);
        settle(g, now, g.tempo.repStart(2) + 0.09);
        CHECK(g.nLast == 1 && std::fabs(g.last[0].acc - 0.5f) < 1e-6f && !g.last[0].clean);
        play(g, 2, 3, 0.0, now);
        settle(g, now, g.tempo.repStart(3) + 0.09);
        CHECK(g.nLast == 2 && std::fabs(g.last[1].acc - 1.0f) < 1e-6f && g.last[1].clean);
    }

    /* an EXTRA costs 5 % and the streak */
    {
        Game g;
        g.begin(&lessonOf("HALF NOTES"), Mode::Practice);
        double now = 0;
        g.start(0.15);
        play(g, 0, 1, 0.0, now);
        g.hit(0, g.tempo.noteT(0, 4));   // step 4: no note within 100 ms
        CHECK(g.streak == 0 && g.lastHit.q == Q::Extra);
        settle(g, now, g.tempo.repStart(1) + 0.15);
        CHECK(std::fabs(g.last[0].acc - 0.95f) < 1e-5f && g.last[0].clean);
    }

    /* practice: AUTO raises the tempo by 4 after 3 clean reps, from the rep after next */
    {
        Game g;
        const Lesson& L = lessonOf("BACKBEAT");
        g.begin(&L, Mode::Practice);
        double now = 0;
        g.start(0.15);
        play(g, 0, 3, 0.0, now);
        settle(g, now, g.tempo.repStart(3) + 0.15);
        CHECK(g.repN == 3);
        CHECK(g.tempo.n == 2 && g.tempo.seg[1].rep == 4 && std::lround(g.tempo.seg[1].bpm) == L.bpm + 4);
        CHECK(g.toast.on && !std::strcmp(g.toast.a, "TEMPO UP"));
        CHECK(g.clean == 0);
        /* a miss breaks the clean run */
        play(g, 3, 4, 0.0, now, true);
        settle(g, now, g.tempo.repStart(4) + 0.15);
        CHECK(!g.last[3].clean && g.clean == 0);
        /* manual tempo starts from the next rep */
        const int r0 = g.tempo.repAt(now);
        g.setBpm(now, 120);
        CHECK(g.tempo.segFor(r0 + 1).bpm == 120.0f && g.tempo.segFor(r0).bpm != 120.0f);
    }

    /* practice: AUTO ends at the lesson's tempo + kGoalOver and says GOAL TEMPO once;
       every rep after that is still announced */
    {
        Game g;
        const Lesson& L = lessonOf("ONE PAD PULSE");
        g.begin(&L, Mode::Practice);
        double now = 0;
        g.start(0.15);
        int top = 0, goalToasts = 0, silent = 0;
        double said = g.toast.t;
        loop(g, now, 24, 0.0, 1, [&](uint32_t) {
            CHECK(g.last[g.nLast - 1].clean);
            const int bpm = (int)std::lround(g.tempo.segFor(g.final + 2).bpm);
            if (bpm > top) top = bpm;
            if (!g.toast.on || g.toast.t == said) ++silent;
            else if (!std::strcmp(g.toast.a, "GOAL TEMPO")) ++goalToasts;
            said = g.toast.t;
        });
        CHECK(g.repN == 24);
        CHECK(top == L.bpm + kGoalOver);
        CHECK(goalToasts == 1);
        CHECK(silent == 0);
        CHECK(!std::strcmp(g.toast.a, "REP 24"));
        /* above the goal by the learner's own +4: AUTO leaves the tempo alone */
        g.setBpm(now, top + 4);
        loop(g, now, 30, 0.0, 1, [](uint32_t) {});
        CHECK(std::lround(g.tempo.segFor(g.final + 2).bpm) == top + 4);
    }

    /* practice: a tempo off the +4 grid lands on the goal, not past it */
    {
        Game g;
        const Lesson& L = lessonOf("ONE PAD PULSE");
        g.begin(&L, Mode::Practice);
        g.setBpm(0, L.bpm + kGoalOver - 2);
        double now = 0;
        g.start(0.15);
        loop(g, now, 3, 0.0, 1, [](uint32_t) {});
        CHECK(std::lround(g.tempo.segFor(4).bpm) == L.bpm + kGoalOver);
        CHECK(!std::strcmp(g.toast.a, "GOAL TEMPO"));
    }

    /* practice: the screen's redraw key changes with every scored rep, also once
       LAST REPS is full and no rep is clean (50 % and 0 % in turn) */
    {
        Game g;
        g.begin(&lessonOf("ONE PAD PULSE"), Mode::Practice);
        double now = 0;
        g.start(0.15);
        int scored = 0, stale = 0;
        loop(g, now, 13, 0.060, 2, [&](uint32_t before) {   // 60 ms late: GOOD, half credit
            ++scored;
            if (g.chromeKey(now) == before) ++stale;
            CHECK(g.clean == 0);
        });
        CHECK(scored == 13 && g.nLast == 8);
        CHECK(stale == 0);
        CHECK(std::fabs(g.last[7].acc - 0.5f) < 1e-6f && g.last[6].acc == 0.0f);
    }

    /* progress: unlocks, round trip, streak */
    {
        Progress p;
        CHECK(p.courseOpen(0) && !p.courseOpen(1));
        CHECK(p.lessonOpen(0, 0) && !p.lessonOpen(0, 1));
        CHECK(p.record(0, 0, 2, 0.85f));
        CHECK(!p.record(0, 0, 1, 0.70f));
        CHECK(p.stars(0, 0) == 2 && std::fabs(p.best(0, 0) - 0.85f) < 1e-3f);
        CHECK(p.lessonOpen(0, 1) && !p.courseOpen(1));
        p.record(0, 1, 1, 0.61f);
        CHECK(p.courseOpen(1));
        p.addRep(20000);
        p.addRep(20001);
        p.addRep(20002);
        p.addRep(20002);
        CHECK(p.repsOn(20002) == 2 && p.streak(20002) == 3 && p.streak(20003) == 3 && p.streak(20004) == 0);
        p.setLast(1, 3);
        Progress q;
        q.parse(p.serialize().c_str());
        CHECK(q.stars(0, 0) == 2 && q.stars(0, 1) == 1 && q.courseOpen(1));
        CHECK(q.lastCourse() == 1 && q.lastLesson() == 3);
        CHECK(q.repsOn(20002) == 2 && q.streak(20002) == 3);
        CHECK(q.today(-1) == 20002 && q.today(30000) == 30000);
        CHECK(Progress::weekday(0) == 3);       // 1970-01-01 was a Thursday
        CHECK(Progress::weekday(20430) == 0);   // 2025-12-08 is a Monday
    }

    /* progress: a long streak survives the card. The days line holds up to 60
       days, 6 characters each: more than any line buffer in parse(). */
    {
        for (int n : {32, 33, 34, 40, 60, 75}) {
            Progress p;
            for (int i = 0; i < n; ++i) p.addRep(20700 + i);
            p.record(0, 0, 3, 0.97f);
            const int32_t last = 20700 + n - 1;
            const int want = n < 60 ? n : 60;
            CHECK(p.streak(last) == want);
            Progress q;
            q.parse(p.serialize().c_str());
            CHECK(q.streak(last) == want);
            CHECK(q.practised(last) && q.practised(last - want + 1) && !q.practised(last - want));
            CHECK(q.stars(0, 0) == 3);   // the lines after the days line are still read
            CHECK(q.serialize() == p.serialize());
        }

        /* A card 0.1.0 wrote after it cut the line: 32 days, then " 20", the
           head of the 33rd. That is no day: it is dropped, not saved again. */
        Progress p;
        for (int i = 0; i < 32; ++i) p.addRep(20700 + i);
        std::string cut = p.serialize();
        const size_t days = cut.find("\ndays ");
        CHECK(days != std::string::npos);
        cut.insert(cut.find('\n', days + 1), " 20");
        Progress q;
        q.parse(cut.c_str());
        CHECK(q.streak(20731) == 32 && !q.practised(20));
        CHECK(q.serialize() == p.serialize());
        q.addRep(20732);
        q.addRep(20733);
        Progress r;
        r.parse(q.serialize().c_str());
        CHECK(r.streak(20733) == 34);

        /* More days than fit (a file edited by hand): the newest 60 stay. */
        std::string many = "REPS 1\ndays";
        for (int i = 0; i < 70; ++i) many += " " + std::to_string(20700 + i);
        Progress m;
        m.parse(many.c_str());   // no newline at the end either
        CHECK(m.streak(20769) == 60 && !m.practised(20709));
    }

    /* The state for a computer (RepsFeed.hpp): it arrives as it was, and
     * whatever else arrives is refused or harmless -- run under the address
     * and undefined-behaviour sanitizers (README). */
    {
        const Lesson& L = kCourses[2].lessons[1];
        Game g;
        g.begin(&L, Mode::Practice);
        g.start(1.0);
        for (int r = 0; r < 6; ++r)
            for (int l = 0; l < L.nLanes; ++l)
                for (int s = 0; s < kSteps; ++s) {
                    const double t = g.tempo.noteT(r, s) + 0.03;
                    if (L.lanes[l].hit(s) && (r + s) % 5) g.hit(l, t);
                    g.tick(t);
                }
        const double now = g.tempo.noteT(6, 0);
        std::vector<uint8_t> bytes;
        FeedWriter w{bytes};
        g.feed(w);

        Game copy;
        copy.lesson = &L;
        FeedReader good{bytes.data(), bytes.data() + bytes.size()};
        copy.feed(good);
        CHECK(good.ok && good.p == good.end);
        CHECK(copy.chromeKey(now) == g.chromeKey(now) && copy.repN == g.repN && copy.nLast == g.nLast);
        CHECK(copy.lastHit.lane == g.lastHit.lane && std::strcmp(copy.toast.b, g.toast.b) == 0);

        /* What the screens do with a state that was let through. */
        auto use = [&](const Game& x) {
            CHECK(x.lastHit.lane >= -1 && x.lastHit.lane < x.lesson->nLanes && x.nLast >= 0 && x.nLast <= 8);
            CHECK(!x.toast.on || (std::memchr(x.toast.a, 0, sizeof x.toast.a) && std::memchr(x.toast.b, 0, sizeof x.toast.b)));
            long sum = 0;
            for (double t : {-1.0, now, kMaxTime + 1}) {
                sum += (long)x.chromeKey(t) + x.bpmShown(t);
                if (!x.playing()) continue;
                const int r0 = x.tempo.repAt(t);
                sum += x.repNumber(r0) + (long)x.tempo.noteT(r0 + 1, 15);
                for (int l = 0; l < x.lesson->nLanes; ++l) sum += (int)x.judged(r0 & 0xFFFF, l, 3);
            }
            for (int i = 0; i < x.nLast; ++i) sum += std::lround(x.last[i].acc * 100);
            return sum + std::lround(x.lastHit.d * 1000);
        };
        volatile long sink = 0;
        std::mt19937 rnd(20261222);
        int refused = 0;
        int sent = 0;
        auto deliver = [&](const std::vector<uint8_t>& m) {
            Game x;
            x.lesson = &L;
            // of exactly its size, so that a byte too far is seen
            const std::unique_ptr<uint8_t[]> exact(new uint8_t[m.size()]);
            std::copy(m.begin(), m.end(), exact.get());
            FeedReader r{exact.get(), exact.get() + m.size()};
            x.feed(r);
            ++sent;
            if (r.ok) sink = sink + use(x);
            else ++refused;
            return r.ok;
        };
        for (size_t n = 0; n < bytes.size(); ++n)   // cut off anywhere: never whole
            CHECK(!deliver(std::vector<uint8_t>(bytes.begin(), bytes.begin() + n)));
        for (size_t at = 0; at < bytes.size(); ++at) {
            std::vector<uint8_t> m = bytes;
            for (uint8_t v : {0, 1, 9, 17, 127, 128, 255}) {
                m[at] = v;
                deliver(m);
            }
            for (uint32_t v : {0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 0x7F800000u, 0x7FC00000u, 0u, 9u}) {
                m = bytes;
                std::memcpy(&m[at], &v, std::min(sizeof v, m.size() - at));
                deliver(m);
            }
        }
        /* Made to fit: everything else is right, one count is not. */
        const size_t nSeg = 9, seg0 = nSeg + 1, segSize = 4 + 8 + 4;   // after mode, four flags and an int
        const size_t nLast = seg0 + bytes[nSeg] * segSize + 5 * 4, last0 = nLast + 4;
        CHECK(bytes[nSeg] == g.tempo.n && bytes[nLast] == g.nLast);
        auto withCount = [&](size_t count, size_t first, size_t size, int n) {
            std::vector<uint8_t> m(bytes.begin(), bytes.begin() + first), one(&bytes[first], &bytes[first] + size);
            for (int k = 0; k < n; ++k) m.insert(m.end(), one.begin(), one.end());
            m.insert(m.end(), bytes.begin() + first + bytes[count] * size, bytes.end());
            m[count] = (uint8_t)n;
            return m;
        };
        CHECK(deliver(withCount(nSeg, seg0, segSize, 8)) && !deliver(withCount(nSeg, seg0, segSize, 9)));
        CHECK(!deliver(withCount(nSeg, seg0, segSize, 0)));   // playing, at no tempo
        CHECK(deliver(withCount(nLast, last0, 5, 8)) && !deliver(withCount(nLast, last0, 5, 9)));
        CHECK(g.toast.on);                                    // words with no end
        std::vector<uint8_t> words = bytes;
        const auto at = std::search(words.begin(), words.end(), g.toast.a, g.toast.a + sizeof g.toast.a);
        CHECK(at != words.end());
        std::fill(at, at + sizeof g.toast.a + sizeof g.toast.b, (uint8_t)'x');
        CHECK(deliver(words));                                // use() looks for the end
        for (int n = 0; n < 3000; ++n) {
            std::vector<uint8_t> m = bytes;
            for (int k = 1 + rnd() % 6; k > 0; --k) m[rnd() % m.size()] = (uint8_t)rnd();
            if (n % 10 == 0) for (uint8_t& b : m) b = (uint8_t)rnd();
            deliver(m);
        }
        CHECK(refused > sent / 5 && refused < sent);

        Progress p;
        for (int i = 0; i < 40; ++i) p.addRep(20700 + i);
        p.record(0, 0, 3, 0.97f);
        const std::string text = p.serialize();
        for (int n = 0; n < 2000; ++n) {
            std::string m = text.substr(0, n % 2 ? rnd() % text.size() : text.size());
            for (int k = rnd() % 5; k > 0 && !m.empty(); --k) m[rnd() % m.size()] = (char)rnd();
            if (n % 7 == 0) m += "today 99999999999 1\ndays 999999999999\n";
            Progress q;
            q.parse(m.c_str());
            const int32_t day = q.today(-1);
            CHECK(day >= 0 && day <= Progress::kMaxDay);
            sink = sink + q.streak(day) + Progress::weekday(day) + q.totalStars();
        }
    }

    if (s_fail) {
        std::printf("%d check(s) failed\n", s_fail);
        return 1;
    }
    std::printf("all REPS checks passed\n");
    return 0;
}
