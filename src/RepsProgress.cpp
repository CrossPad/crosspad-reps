// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsProgress.cpp
 * @brief What REPS remembers (see RepsProgress.hpp). The text:
 *
 *     REPS 1
 *     last <course>/<lesson>
 *     today <day> <reps>
 *     days <day> <day> ...
 *     L <stars> <best 0..1000> <course>/<lesson>
 */

#include "RepsProgress.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace reps {

namespace {

bool findLesson(const char* key, int& c, int& l)
{
    const char* slash = std::strchr(key, '/');
    if (!slash) return false;
    const size_t cn = (size_t)(slash - key);
    for (c = 0; c < kCourseCount; ++c) {
        const Course& C = kCourses[c];
        if (std::strlen(C.name) != cn || std::strncmp(C.name, key, cn) != 0) continue;
        for (l = 0; l < C.n; ++l)
            if (std::strcmp(C.lessons[l].name, slash + 1) == 0) return true;
        return false;
    }
    return false;
}

} // namespace

Progress::Progress()
{
    std::memset(stars_, 0, sizeof stars_);
    std::memset(best_, 0, sizeof best_);
}

bool Progress::record(int c, int l, int stars, float acc)
{
    if (stars > stars_[c][l]) stars_[c][l] = (uint8_t)stars;
    const uint16_t b = (uint16_t)(acc * 1000.0f + 0.5f);
    if (b <= best_[c][l]) return false;
    best_[c][l] = b;
    return true;
}

int Progress::courseStars(int c) const
{
    int n = 0;
    for (int l = 0; l < kCourses[c].n; ++l) n += stars_[c][l];
    return n;
}

int Progress::totalStars() const
{
    int n = 0;
    for (int c = 0; c < kCourseCount; ++c) n += courseStars(c);
    return n;
}

int Progress::maxStars() const
{
    int n = 0;
    for (int c = 0; c < kCourseCount; ++c) n += 3 * kCourses[c].n;
    return n;
}

bool Progress::courseOpen(int c) const
{
    if (c == 0) return true;
    int passed = 0;
    for (int l = 0; l < kCourses[c - 1].n; ++l)
        if (stars_[c - 1][l]) ++passed;
    return passed >= 2;
}

bool Progress::lessonOpen(int c, int l) const
{
    return courseOpen(c) && (l == 0 || stars_[c][l - 1] > 0);
}

void Progress::addRep(int32_t today)
{
    if (todayDay_ != today) {
        todayDay_ = today;
        todayReps_ = 0;
    }
    if (todayReps_ < 65535) ++todayReps_;
    if (practised(today)) return;
    if (nDays_ == 60) {
        std::memmove(days_, days_ + 1, sizeof days_[0] * 59);
        nDays_ = 59;
    }
    days_[nDays_++] = today;
}

bool Progress::practised(int32_t day) const
{
    for (int i = 0; i < nDays_; ++i)
        if (days_[i] == day) return true;
    return false;
}

int Progress::streak(int32_t today) const
{
    int32_t d = practised(today) ? today : today - 1;
    int n = 0;
    while (practised(d)) {
        ++n;
        --d;
    }
    return n;
}

void Progress::setLast(int c, int l)
{
    lastC_ = c;
    lastL_ = l;
}

int32_t Progress::today(int32_t clockDay) const
{
    if (clockDay >= 0) return clockDay;
    int32_t d = todayDay_ > 0 ? todayDay_ : 0;
    for (int i = 0; i < nDays_; ++i)
        if (days_[i] > d) d = days_[i];
    return d;
}

std::string Progress::serialize() const
{
    std::string s = "REPS 1\n";
    char line[160];
    std::snprintf(line, sizeof line, "last %s/%s\n", kCourses[lastC_].name, kCourses[lastC_].lessons[lastL_].name);
    s += line;
    std::snprintf(line, sizeof line, "today %ld %u\n", (long)todayDay_, (unsigned)todayReps_);
    s += line;
    s += "days";
    for (int i = 0; i < nDays_; ++i) {
        std::snprintf(line, sizeof line, " %ld", (long)days_[i]);
        s += line;
    }
    s += "\n";
    for (int c = 0; c < kCourseCount; ++c)
        for (int l = 0; l < kCourses[c].n; ++l) {
            if (!stars_[c][l] && !best_[c][l]) continue;
            std::snprintf(line, sizeof line, "L %u %u %s/%s\n", (unsigned)stars_[c][l], (unsigned)best_[c][l],
                          kCourses[c].name, kCourses[c].lessons[l].name);
            s += line;
        }
    return s;
}

void Progress::parse(const char* text)
{
    if (!text || std::strncmp(text, "REPS 1\n", 7) != 0) return;
    const char* p = text;
    char line[200];
    while (*p) {
        const char* e = std::strchr(p, '\n');
        const size_t n = e ? (size_t)(e - p) : std::strlen(p);
        const size_t k = n < sizeof line - 1 ? n : sizeof line - 1;
        std::memcpy(line, p, k);
        line[k] = '\0';
        p += n + (e ? 1 : 0);
        int c, l;
        if (std::strncmp(line, "last ", 5) == 0) {
            if (findLesson(line + 5, c, l)) setLast(c, l);
        } else if (std::strncmp(line, "today ", 6) == 0) {
            long d = 0;
            unsigned r = 0;
            if (std::sscanf(line + 6, "%ld %u", &d, &r) == 2) {
                todayDay_ = (int32_t)d;
                todayReps_ = (uint16_t)r;
            }
        } else if (std::strncmp(line, "days", 4) == 0) {
            nDays_ = 0;
            char* q = line + 4;
            while (*q && nDays_ < 60) {
                char* end;
                const long d = std::strtol(q, &end, 10);
                if (end == q) break;
                days_[nDays_++] = (int32_t)d;
                q = end;
            }
        } else if (std::strncmp(line, "L ", 2) == 0) {
            unsigned st = 0, b = 0;
            int used = 0;
            if (std::sscanf(line + 2, "%u %u %n", &st, &b, &used) >= 2 && used > 0 &&
                findLesson(line + 2 + used, c, l)) {
                stars_[c][l] = (uint8_t)(st > 3 ? 3 : st);
                best_[c][l] = (uint16_t)(b > 1000 ? 1000 : b);
            }
        }
    }
}

} // namespace reps
