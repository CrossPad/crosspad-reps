// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsFeed.hpp
 * @brief REPS' state as bytes: what a CrossPad sends to the computer that
 *        shows it (crosspad-gui twin/app_feed.h). One function names the
 *        fields for both directions (RepsUi.cpp feed(), Game::feed()); a
 *        writer copies them out, a reader copies them in. Both sides are
 *        little-endian with IEEE floats, and feedId() tells two versions of
 *        REPS apart.
 *
 *        What a reader gets comes from another program, whatever that is: every
 *        field is named with what it may be, and one that is not fails the
 *        whole state (`ok`), which then is not shown. A writer checks nothing.
 */
#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#include "RepsLessons.hpp"

namespace reps {

/// The CrossPad's audio clock never gets here (3 years), nor a count of reps:
/// what is computed from them stays far inside an int.
constexpr double kMaxTime = 1e8;
constexpr int kMaxReps = 1000000;

struct FeedWriter {
    std::vector<uint8_t>& out;
    bool ok = true;
    /// A number of any value.
    template <class T>
    void any(T& v)
    {
        static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value, "fields, one by one");
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        out.insert(out.end(), p, p + sizeof v);
    }
    /// A number, or an enum, from @p lo to @p hi.
    template <class T, class L, class H>
    void in(T& v, L, H) { any(v); }
    void flag(bool& v) { any(v); }
    template <size_t N>
    void text(char (&s)[N]) { out.insert(out.end(), s, s + N); }
};

struct FeedReader {
    const uint8_t* p;
    const uint8_t* end;
    bool ok = true;
    template <class T>
    void any(T& v) { take(&v, sizeof v); }
    template <class T, class L, class H>
    void in(T& v, L lo, H hi)
    {
        T n = v;
        any(n);
        // Written so that a NaN is out of it too.
        if (ok && n >= (T)lo && n <= (T)hi) v = n;
        else ok = false;
    }
    void flag(bool& v)
    {
        uint8_t n = 0;   // a bool holding 7 is no bool
        any(n);
        v = n != 0;
    }
    template <size_t N>
    void text(char (&s)[N])
    {
        take(s, N);
        s[N - 1] = '\0';
    }

private:
    void take(void* to, size_t n)
    {
        if ((size_t)(end - p) < n) ok = false;
        if (!ok) return;
        std::memcpy(to, p, n);
        p += n;
    }
};

/// Of the fields' order and of the lessons: equal on both sides, or the bytes
/// mean something else.
uint32_t feedId();

} // namespace reps
