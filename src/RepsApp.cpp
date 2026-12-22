// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsApp.cpp
 * @brief CrossPad REPS -- the one app of the reps firmware kit: finger
 *        drumming lessons (RepsUi's screens) on the board.
 *
 * The pads' task plays a pad's sound itself (RepsDrums' ring, no added
 * latency) and hands the hit with its audio time to the LVGL thread through
 * a ring the 16 ms tick drains, so a hit is judged by when it happened, not
 * by when the tick ran. The encoder turns and clicks, a long press and the
 * power button go back; Home's back offers the main firmware. Progress is
 * a text file on the card, written off the LVGL thread.
 */

#if __has_include("pc_stubs/PcApp.hpp")
  #include "pc_stubs/PcApp.hpp"
#else
  #include "crosspad-gui/app/App.hpp"
#endif

#ifdef ESP_PLATFORM
#include <pthread.h>
#else
#include <thread>
#endif

#include <atomic>
#include <cstdio>
#include <ctime>
#include <memory>
#include <string>

#include "crosspad/app/AppRegistrar.hpp"
#include "crosspad/audio/IAudioModule.hpp"
#include "crosspad/led/RgbColor.hpp"
#include "crosspad/pad/IPadLogicHandler.hpp"
#include "crosspad/pad/PadManager.hpp"
#include "crosspad/platform/IFileSystem.hpp"
#include "crosspad/platform/PlatformServices.hpp"
#include "crosspad-gui/components/app_icon.h"
#include "crosspad-gui/components/power_gesture.h"
#include "crosspad-gui/components/ui_modal.h"
#include "crosspad-gui/design/cp_scale.h"
#include "crosspad-gui/fw/IFwViewService.h"
#include "crosspad-gui/platform/IGuiPlatform.h"
#include "crosspad-gui/widgets/gui_helpers.h"

#include "lvgl.h"

#include "RepsDrums.hpp"
#include "RepsProgress.hpp"
#include "RepsUi.hpp"

namespace {

constexpr const char* kPadLogicName = "Reps";
constexpr const char* kDataDir = "/crosspad/reps";
constexpr const char* kDataFile = "/crosspad/reps/progress.txt";
constexpr uint32_t kTickMs = 16;
constexpr uint32_t kLedMs = 33;
constexpr uint32_t kSaveAfterMs = 1500;

reps::Drums s_drums;            // lives as long as the firmware: the render holds it
reps::Progress s_progress;
bool s_nodeAdded = false;

std::string storage(const char* p) { return crosspad_gui::getGuiPlatform().storagePath(p); }

/* ── pads -> LVGL thread ─────────────────────────────────────────────── */

struct PadHit {
    uint8_t pad, vel;
    double t;
};
constexpr uint32_t kHits = 64;   // power of two
PadHit s_hits[kHits];
std::atomic<uint32_t> s_hitHead{0};
uint32_t s_hitTail = 0;

class RepsPadLogic : public crosspad::IPadLogicHandler {
public:
    void onActivate(crosspad::PadManager&) override {}
    void onDeactivate(crosspad::PadManager& pm) override
    {
        for (uint8_t i = 0; i < 16; ++i) pm.setPadColor(i, crosspad::RgbColor(0, 0, 0));
    }
    void onPadPress(crosspad::PadManager&, uint8_t pad, uint8_t vel) override
    {
        if (pad >= 16) return;
        const double t = s_drums.now() - reps::kOutputLatency - reps::kPadLatency;
        if (reps::g_padMap.sound.load(std::memory_order_acquire)) {
            const auto v = (reps::Voice)reps::g_padMap.voice[pad].load(std::memory_order_relaxed);
            s_drums.hit(v, 0.35f + 0.55f * (vel ? vel : 100) / 127.0f);
        }
        const uint32_t h = s_hitHead.load(std::memory_order_relaxed);
        if (h - s_hitTail >= kHits) return;   // the LVGL thread is stuck; drop
        s_hits[h & (kHits - 1)] = PadHit{pad, vel, t};
        s_hitHead.store(h + 1, std::memory_order_release);
    }
    void onPadRelease(crosspad::PadManager&, uint8_t) override {}
    void onPadPressure(crosspad::PadManager&, uint8_t, uint8_t) override {}
    bool buttonsOnly() const override { return true; }
};
std::shared_ptr<RepsPadLogic> s_padLogic;

/* ── progress on the card ────────────────────────────────────────────── */

uint32_t s_saveAt = 0;               // 0 = nothing to write
std::atomic<bool> s_writing{false};
std::string s_writeText;

bool writeFile(const std::string& text)
{
    if (crosspad::IFileSystem* fs = crosspad::getPlatformServices().fileSystem) fs->makeDir(storage(kDataDir).c_str());
    const std::string path = storage(kDataFile);
    const std::string tmp = path + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    if (std::fclose(f) != 0 || !ok) return false;
    std::remove(path.c_str());
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

void* writeThread(void*)
{
    writeFile(s_writeText);
    s_writing.store(false, std::memory_order_release);
    return nullptr;
}

/// Starts writeThread(); false when there is no thread to be had.
bool startWrite()
{
#ifdef ESP_PLATFORM
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 6144);   // stdio + FATFS
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    const bool ok = pthread_create(&th, &attr, writeThread, nullptr) == 0;
    pthread_attr_destroy(&attr);
    return ok;
#else
    std::thread(writeThread, nullptr).detach();
    return true;
#endif
}

void saveSoon()
{
    s_saveAt = lv_tick_get() | 1u;
}

void flushSave()
{
    if (!s_saveAt || lv_tick_elaps(s_saveAt) < kSaveAfterMs || s_writing.load(std::memory_order_acquire)) return;
    s_saveAt = 0;
    s_writeText = s_progress.serialize();
    s_writing.store(true);
    if (!startWrite()) {
        s_writing.store(false);
        s_saveAt = lv_tick_get() | 1u;   // try again later
    }
}

void loadProgress()
{
    FILE* f = std::fopen(storage(kDataFile).c_str(), "rb");
    if (!f) return;
    std::string text;
    char buf[512];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0 && text.size() < 32768) text.append(buf, n);
    std::fclose(f);
    s_progress.parse(text.c_str());
}

/// Days since 1970-01-01 in local time; -1 while the clock is unset (the
/// host's hub sets it with HOST_INFO).
int32_t clockDay()
{
    const time_t now = std::time(nullptr);
    if (now < 1704067200) return -1;   // before 2024: never set
    struct tm tm;
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    int y = tm.tm_year + 1900;
    const unsigned m = (unsigned)tm.tm_mon + 1, d = (unsigned)tm.tm_mday;
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int32_t)doe - 719468;
}

/* ── leaving for the main firmware ───────────────────────────────────── */

void leaveToMain(bool yes, void*)
{
    if (!yes) return;
    if (s_saveAt) {
        s_saveAt = 0;
        writeFile(s_progress.serialize());
    }
    if (!crosspad_gui::fwViewService().flowSwitchAndRestart(true))
        ui_modal_confirm("Main firmware", "There is no main firmware in the other slot.", "OK", "Close", nullptr,
                         nullptr, nullptr);
}

void offerLeave()
{
    ui_modal_confirm("Main firmware", "Leave REPS and restart into the main firmware?", "Restart", "Cancel",
                     leaveToMain, nullptr, nullptr);
}

/* ── the screen ──────────────────────────────────────────────────────── */

lv_timer_t* s_tick = nullptr;
lv_timer_t* s_leds = nullptr;
lv_group_t* s_group = nullptr;
lv_group_t* s_prevGroup = nullptr;
lv_obj_t* s_input = nullptr;
uint32_t s_backToken = 0;
uint32_t s_padColor[16];
bool s_longPressed = false;

lv_indev_t* navEncoder() { return crosspad_gui::getGuiPlatform().getNavigationEncoder(); }

void tick(lv_timer_t*)
{
    /* A long press takes the group out of edit mode; REPS wants the turns. */
    if (s_group && !lv_group_get_editing(s_group)) lv_group_set_editing(s_group, true);
    const uint32_t head = s_hitHead.load(std::memory_order_acquire);
    while (s_hitTail != head) {
        const PadHit h = s_hits[s_hitTail & (kHits - 1)];
        ++s_hitTail;
        reps::uiPad(h.pad, h.vel, h.t);
    }
    reps::uiTick();
    flushSave();
}

void paintLeds(lv_timer_t*)
{
    crosspad::PadManager& pm = crosspad::getPadManager();
    for (uint8_t i = 0; i < 16; ++i) {
        const uint32_t c = reps::uiPadColor(i);
        if (c == s_padColor[i]) continue;
        s_padColor[i] = c;
        pm.setPadColor(i, crosspad::RgbColor((uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c));
    }
}

/* The encoder: one object always in edit mode, so a turn is a key here. A
 * click activates (in the game: back), a long press goes back. */
void onEncoder(lv_event_t* e)
{
    const lv_event_code_t c = lv_event_get_code(e);
    if (c == LV_EVENT_PRESSED) {
        s_longPressed = false;
        return;
    }
    if (c == LV_EVENT_LONG_PRESSED) {
        s_longPressed = true;
        reps::uiBack();
        return;
    }
    if (c == LV_EVENT_RELEASED) {
        if (!s_longPressed) reps::uiClick();
        s_longPressed = false;
        return;
    }
    if (c != LV_EVENT_KEY) return;
    const uint32_t k = lv_event_get_key(e);
    if (k != LV_KEY_LEFT && k != LV_KEY_RIGHT && k != LV_KEY_ENTER) return;
    lv_event_stop_processing(e);
    if (k == LV_KEY_ENTER) return;   // the click is RELEASED's
    reps::uiEncoder(k == LV_KEY_RIGHT ? 1 : -1);
}

bool onPowerBack(void*) { return reps::uiBack(); }

lv_obj_t* lv_CreateReps(lv_obj_t* parent, App* app)
{
    (void)app;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        loadProgress();
    }
    if (!s_nodeAdded) {
        crosspad::getAudioModule().addNode(&s_drums);
        s_nodeAdded = true;
    }
    /* The screens are the whole panel: under a top bar (a firmware with other
     * apps beside REPS) they go over it. */
    while (cp_unscale(lv_obj_get_height(parent)) < 240 && lv_obj_get_parent(parent)) parent = lv_obj_get_parent(parent);
    const reps::UiHost host = {&s_drums, &s_progress, saveSoon, clockDay, offerLeave};
    lv_obj_t* root = reps::uiCreate(parent, host);
    lv_obj_add_flag(root, LV_OBJ_FLAG_FLOATING);

    s_input = lv_obj_create(root);
    lv_obj_remove_style_all(s_input);
    lv_obj_set_size(s_input, 1, 1);
    s_group = lv_group_create();
    lv_group_add_obj(s_group, s_input);
    lv_obj_add_event_cb(s_input, onEncoder, static_cast<lv_event_code_t>(LV_EVENT_KEY | LV_EVENT_PREPROCESS), nullptr);
    lv_obj_add_event_cb(s_input, onEncoder, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(s_input, onEncoder, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_add_event_cb(s_input, onEncoder, LV_EVENT_RELEASED, nullptr);
    if (lv_indev_t* nav = navEncoder()) {
        s_prevGroup = lv_indev_get_group(nav);
        lv_indev_set_group(nav, s_group);
    }
    lv_group_focus_obj(s_input);
    lv_group_set_editing(s_group, true);
    s_backToken = crosspad_gui::ui_back_push(onPowerBack, nullptr);

    if (!s_padLogic) {
        s_padLogic = std::make_shared<RepsPadLogic>();
        crosspad::getPadManager().registerPadLogic(kPadLogicName, s_padLogic);
    }
    s_hitTail = s_hitHead.load();
    for (auto& c : s_padColor) c = 0xFFFFFFFFu;
    s_tick = lv_timer_create(tick, kTickMs, nullptr);
    s_leds = lv_timer_create(paintLeds, kLedMs, nullptr);
    return root;
}

void lv_DestroyReps(lv_obj_t* root)
{
    if (s_tick) lv_timer_delete(s_tick);
    if (s_leds) lv_timer_delete(s_leds);
    s_tick = s_leds = nullptr;
    reps::uiDestroy();
    if (s_saveAt && !s_writing.load()) {
        s_saveAt = 0;
        writeFile(s_progress.serialize());
    }
    crosspad_gui::ui_back_remove(s_backToken);
    s_backToken = 0;
    if (lv_indev_t* nav = navEncoder()) lv_indev_restore_group(nav, s_prevGroup);
    if (s_group) {
        lv_group_delete_deferred(s_group);
        s_group = nullptr;
    }
    s_input = nullptr;
    if (root) lv_obj_delete_async(root);
}

} // namespace

REGISTER_APP_PL(Reps, nullptr, crosspad_gui::resolveAppIcon("reps.png"), lv_CreateReps, lv_DestroyReps, nullptr,
                nullptr, nullptr, 0, kPadLogicName)
