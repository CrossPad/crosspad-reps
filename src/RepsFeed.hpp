// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsFeed.hpp
 * @brief REPS' state as bytes: what a CrossPad sends to the computer that
 *        shows it (crosspad-gui twin/app_feed.h). One function names the
 *        fields for both directions (RepsUi.cpp feed(), Game::feed()); a
 *        writer copies them out, a reader copies them in. Both sides are
 *        little-endian with IEEE floats, and feedId() tells two versions of
 *        REPS apart.
 */
#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#include "RepsLessons.hpp"

namespace reps {

struct FeedWriter {
    std::vector<uint8_t>& out;
    bool ok = true;
    template <class T>
    void operator()(T& v)
    {
        static_assert(std::is_trivially_copyable<T>::value, "fields, one by one");
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        out.insert(out.end(), p, p + sizeof v);
    }
    template <class T>
    void count(T& n, int) { (*this)(n); }
};

struct FeedReader {
    const uint8_t* p;
    const uint8_t* end;
    bool ok = true;
    template <class T>
    void operator()(T& v)
    {
        if ((size_t)(end - p) < sizeof v) ok = false;
        if (!ok) return;
        std::memcpy(&v, p, sizeof v);
        p += sizeof v;
    }
    /// How many of something follow, at most @p max.
    template <class T>
    void count(T& n, int max)
    {
        (*this)(n);
        if (n > (T)max || (int)n < 0) ok = false;
        if (!ok) n = 0;
    }
};

/// Of the fields' order and of the lessons: equal on both sides, or the bytes
/// mean something else.
uint32_t feedId();

} // namespace reps
