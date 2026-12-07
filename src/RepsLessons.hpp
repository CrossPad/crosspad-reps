// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsLessons.hpp
 * @brief REPS content: 15 courses, 117 lessons. A lesson is one bar of 16
 *        sixteenth steps that loops; each lane is one pad and the steps it
 *        hits (bit i = step i). RepsLessons.cpp is generated from the
 *        prototype by tools/gen_lessons.py.
 */
#pragma once

#include <cstdint>

namespace reps {

/// The drum kit's sounds (RepsDrums synthesises each).
enum class Voice : uint8_t {
    Kick, Snare, Hat, Open, Clap, Rim, Snap, Shak,
    TomLo, TomMid, TomHi, Perc, Crash, Ride, Bell, Fx,
    Count
};

struct Lane {
    uint8_t pad;          ///< physical pad 1..16 (1 = bottom left)
    Voice voice;
    const char* name;     ///< "KICK", "LO TOM", ...
    uint16_t steps;       ///< bit i = a hit on step i
    bool hit(int s) const { return (steps >> s) & 1u; }
};

struct Lesson {
    const char* name;
    const char* desc;
    uint16_t bpm;
    uint8_t nLanes;       ///< sorted by pad: lane 0 is the lowest pad
    const Lane* lanes;
};

struct Course {
    const char* name;
    const char* desc;
    uint32_t color;       ///< 0xRRGGBB
    uint8_t level;        ///< LV 1..7
    uint8_t n;
    const Lesson* lessons;
};

constexpr int kCourseCount = 15;
constexpr int kMaxLessons = 8;      ///< per course
constexpr int kSteps = 16;          ///< one rep = one bar of sixteenths
constexpr int kPlayReps = 4;        ///< a scored run
constexpr int kGoalOver = 16;       ///< AUTO tempo stops this far over the lesson's BPM

extern const Course kCourses[kCourseCount];

/// The colour of a voice (0xRRGGBB): KICK red, SNARE amber, hats teal, ...
uint32_t voiceColor(Voice v);

/// The sound of pad @p pad (1..16) when the lesson does not name it: the
/// layout of FULL KIT 16.
Voice defaultVoice(int pad);

/// The colour of a level badge (LV 1..7).
uint32_t levelColor(int level);

} // namespace reps
