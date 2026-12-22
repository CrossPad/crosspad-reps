// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsUi.hpp
 * @brief REPS' screens (LVGL PROTO/design_handoff_reps_lessons): Home,
 *        Courses, Lessons, Intro, Practice/Play, All 16 and Results, drawn
 *        in one object, plus the navigation between them. Everything here
 *        runs on the LVGL thread; RepsApp.cpp is the board around it.
 */
#pragma once

#include <atomic>
#include <cstdint>

#include "lvgl.h"

#include "RepsDrums.hpp"
#include "RepsProgress.hpp"

namespace reps {

struct UiHost {
    Drums* drums;
    Progress* progress;
    void (*saveProgress)();        ///< write the progress soon (off this thread)
    int32_t (*clockDay)();         ///< today from the clock, < 0 when unset
    void (*leave)();               ///< back from Home: offer the main firmware
};

/// What the pads' task needs without asking the LVGL thread.
struct PadMap {
    std::atomic<bool> sound{false};     ///< pads play their sound now (Intro, Play)
    std::atomic<uint8_t> voice[16];     ///< the voice of each pad
};
extern PadMap g_padMap;

/// The latency between the render and the speaker (the I2S DMA queue).
constexpr double kOutputLatency = 0.009;
/// The pad scan: a hit reaches the pads' task this much after the finger.
constexpr double kPadLatency = 0.003;

lv_obj_t* uiCreate(lv_obj_t* parent, const UiHost& host);
void uiDestroy();
/// Every 16 ms: the game, the redraws, and the state for a computer that
/// shows this CrossPad. On that computer: only the redraws, of the state that
/// came; the pads, the encoder and the touches there do nothing.
void uiTick();
/// A pad (0..15) hit at audio time @p t (already latency-corrected).
void uiPad(int pad, int vel, double t);
void uiEncoder(int delta);
void uiClick();
/// The power button's / swipe's / long press's back. True = handled.
bool uiBack();
/// The colour pad @p pad (0..15) should show now (0xRRGGBB).
uint32_t uiPadColor(int pad);

} // namespace reps
