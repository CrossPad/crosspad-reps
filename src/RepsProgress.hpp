// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsProgress.hpp
 * @brief What REPS remembers: stars and best accuracy per lesson (keyed by
 *        course and lesson name, not index), today's reps, the days
 *        practised (last 60) and the lesson to continue. Plain text, so it
 *        survives a change of the lesson list; no platform code.
 *
 * Days are local day numbers (days since 1970-01-01). The board's clock is
 * set by the host's hub; without it the last day seen stands in for today.
 */
#pragma once

#include <cstdint>
#include <string>

#include "RepsLessons.hpp"

namespace reps {

constexpr int kDailyGoal = 40;

class Progress {
public:
    Progress();

    int stars(int c, int l) const { return stars_[c][l]; }
    float best(int c, int l) const { return best_[c][l] / 1000.0f; }
    /// A scored run: keeps the most stars and the best accuracy. True = new best.
    bool record(int c, int l, int stars, float acc);

    int courseStars(int c) const;
    int totalStars() const;
    int maxStars() const;
    bool courseOpen(int c) const;
    bool lessonOpen(int c, int l) const;

    /// The last day there is (the year 2243): the clock's and a file's days
    /// past it are none.
    static constexpr int32_t kMaxDay = 100000;

    /// One played rep today (any mode; see Game::takePlayedReps()).
    void addRep(int32_t today);
    int repsOn(int32_t day) const { return day == todayDay_ ? todayReps_ : 0; }
    bool practised(int32_t day) const;
    /// Consecutive practised days ending today (or yesterday if none today).
    int streak(int32_t today) const;

    void setLast(int c, int l);
    int lastCourse() const { return lastC_; }
    int lastLesson() const { return lastL_; }

    /// Today as a day number: the clock's when it is set, else the last day
    /// seen (or 0). @p clockDay is the clock's day, < 0 when unset.
    int32_t today(int32_t clockDay) const;

    std::string serialize() const;
    void parse(const char* text);

    /// Monday = 0 .. Sunday = 6.
    static int weekday(int32_t day) { return (int)(((day % 7) + 7 + 3) % 7); }

private:
    static constexpr int kMaxDays = 60;

    /// Adds a day at the end; the oldest goes when there are kMaxDays.
    void pushDay(int32_t day);
    /// The days of a "days" line, [p, end) after the word.
    void parseDays(const char* p, const char* end);

    uint8_t stars_[kCourseCount][kMaxLessons];
    uint16_t best_[kCourseCount][kMaxLessons];
    int32_t days_[kMaxDays];
    int nDays_ = 0;
    int32_t todayDay_ = -1;
    uint16_t todayReps_ = 0;
    int lastC_ = 0, lastL_ = 0;
};

} // namespace reps
