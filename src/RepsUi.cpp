// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file RepsUi.cpp
 * @brief REPS' screens, drawn like the prototype's canvas: one LVGL object
 *        whose DRAW_MAIN paints the current screen from the state, and a
 *        16 ms timer that steps the game and invalidates only what moves
 *        (the lanes every frame, the rest when it changes).
 *
 * On a computer that shows a CrossPad (crosspad-gui twin/app_feed.h) the
 * state is that CrossPad's, sent by its uiTick() whenever it changes, and time
 * is its audio clock; the drawing is the same.
 *
 * Coordinates are the prototype's (320x240), times the UI scale (cp_scale.h). The menu screens there are
 * drawn 10 px up (its OFF), so their numbers here are the prototype's - 10.
 */

#include "RepsUi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "crosspad-gui/design/cp_scale.h"
#include "crosspad-gui/twin/app_feed.h"

#include "RepsFeed.hpp"
#include "RepsGame.hpp"

namespace reps {

PadMap g_padMap;

namespace {

namespace app_feed = crosspad_gui::app_feed;

/* ── tokens ──────────────────────────────────────────────────────────── */

constexpr uint32_t BG = 0x16181B, PANEL = 0x20242A, WELL = 0x1B1E22, LANE_ALT = 0x1D2025, BEAT = 0x262A31,
                   BAR = 0x3A3F48, TEXT = 0xE8EAED, DIM = 0x8A9099, FAINT = 0x5E646C, LOCKED = 0x3A3F46,
                   MINT = 0x00FF88, LIME = 0xC6FF47, AMBER = 0xFFC857, RED = 0xFF5C5C, INK = 0x06120C,
                   SHADE = 0x0E0F11, CELL = 0x22262C, CELL_BEAT = 0x2A2E34, UNUSED = 0x18191C, WHITE = 0xFFFFFF;
const lv_font_t* const F10 = &lv_font_montserrat_10;
const lv_font_t* const F14 = &lv_font_montserrat_14;
const lv_font_t* const F18 = &lv_font_montserrat_18;
const lv_font_t* const F24 = &lv_font_montserrat_24;
#define DOT "\xC2\xB7"

constexpr int kRowStep = 43, kRowH = 40, kListY = 24, kListH = 178;
constexpr float kLaneX = 52, kPlayhead = 82, kLaneY = 30, kLanesH = 146, kStripY = 180;
constexpr float kFlowX = 40, kFlowHead = 46, kFlowY = 4, kFlowLH = 13;

enum class Scr : uint8_t { Home, Courses, Lessons, Intro, Play, Results, Count };
constexpr uint32_t kFeedMs = 500;             // the state goes out at least this often
constexpr uint32_t kTooOldMs = 4 * kFeedMs;
constexpr const char* kFeedApp = "Reps";      // the app's AppRegistry name

struct State {
    UiHost host{};
    lv_obj_t* root = nullptr;
    Scr scr = Scr::Home;
    int sel = 0;
    int ci = 0, li = 0;
    float scroll = 0, scrollT = 0;
    bool drag = false;
    float dragY0 = 0;
    bool down = false;
    lv_point_t p0{}, p1{};
    bool full = false;          // the All 16 view
    double listenT = -1;
    uint32_t resAt = 0;
    struct {
        char a[24], b[40];
        uint32_t color, at;
        bool on;
    } toast{};
    struct {
        float acc;
        int stars;
        bool newBest;
        float pa[kPlayReps];
        uint16_t pc[3];
    } res{};
    Game game;
    uint32_t padFlash[16] = {};
    bool dirty = true;
    uint32_t chrome = 0;
    Transport pushed;
    bool progressMoved = false; // since it was sent
    bool askKey = false;        // Home offers to show this CrossPad on the computer
};
State S;

/* This side of a CrossPad shown on a computer. */
enum class View : uint8_t { None, Waiting, Shown, Other };
struct {
    View view = View::None;     // Waiting: nothing came yet; Other: from another version of REPS
    uint32_t since = 0;         // lv_tick: waiting from
    double t = 0;               // the CrossPad's audio time ...
    uint32_t tick = 0;          // ... at this lv_tick
    int32_t day = -1;           // its clock's day
    bool late = false;          // waiting for longer than a REPS that sends its state takes
} V;

const Course& course() { return kCourses[S.ci]; }
const Lesson& lesson() { return kCourses[S.ci].lessons[S.li]; }
Progress& prog() { return *S.host.progress; }
double audioNow()
{
    if (V.view == View::Shown)   // it stands still once the states stop coming
        return V.t + std::min<int32_t>((int32_t)(lv_tick_get() - V.tick), 2 * kFeedMs) / 1000.0;
    return S.host.drums->now() - kOutputLatency;
}
int32_t clockDay() { return V.view == View::Shown ? V.day : S.host.clockDay ? S.host.clockDay() : -1; }
int32_t today() { return prog().today(clockDay()); }

int laneOfPad(int p)
{
    const Lesson& L = lesson();
    for (int l = 0; l < L.nLanes; ++l)
        if (L.lanes[l].pad == p) return l;
    return -1;
}

int starsFor(float a) { return a >= 0.95f ? 3 : a >= 0.8f ? 2 : a >= 0.6f ? 1 : 0; }

/* ── drawing ─────────────────────────────────────────────────────────── */

lv_layer_t* g_L = nullptr;
int32_t g_ox = 0, g_oy = 0;

/// A design length in display pixels.
int32_t I(float v) { return (int32_t)std::lround(v * cp_ui_scale()); }
/// Where the 320x240 design sits on the object: in its middle.
void origin()
{
    lv_area_t c;
    lv_obj_get_coords(S.root, &c);
    g_ox = c.x1 + (lv_area_get_width(&c) - I(320)) / 2;
    g_oy = c.y1 + (lv_area_get_height(&c) - I(240)) / 2;
}

void R(float x, float y, float w, float h, float r, uint32_t c, lv_opa_t o = LV_OPA_COVER)
{
    if (w <= 0 || h <= 0 || o <= LV_OPA_MIN) return;
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(c);
    d.bg_opa = o;
    d.radius = I(r);
    const int32_t x1 = g_ox + I(x), y1 = g_oy + I(y);
    const lv_area_t a = {x1, y1, x1 + std::max<int32_t>(1, I(w)) - 1, y1 + std::max<int32_t>(1, I(h)) - 1};
    lv_draw_rect(g_L, &d, &a);
}

void Box(float x, float y, float w, float h, float r, uint32_t c, int bw, lv_opa_t o = LV_OPA_COVER)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_opa = LV_OPA_TRANSP;
    d.border_color = lv_color_hex(c);
    d.border_width = std::max<int32_t>(1, I((float)bw));
    d.border_opa = o;
    d.radius = I(r);
    const int32_t x1 = g_ox + I(x), y1 = g_oy + I(y);
    const lv_area_t a = {x1, y1, x1 + I(w) - 1, y1 + I(h) - 1};
    lv_draw_rect(g_L, &d, &a);
}

enum Al : uint8_t { AL, AC, AR };

/// Text whose middle is at @p y, starting (AL), centred (AC) or ending (AR) at @p x.
void Tx(const char* s, float x, float y, uint32_t c, const lv_font_t* f, Al al = AL, lv_opa_t o = LV_OPA_COVER)
{
    if (o <= LV_OPA_MIN) return;
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.color = lv_color_hex(c);
    d.font = f;
    d.opa = o;
    d.text = s;
    d.text_local = 1;
    d.align = al == AL ? LV_TEXT_ALIGN_LEFT : al == AC ? LV_TEXT_ALIGN_CENTER : LV_TEXT_ALIGN_RIGHT;
    const int32_t lh = lv_font_get_line_height(f);
    const int32_t xi = g_ox + I(x), y1 = g_oy + I(y) - lh / 2;
    lv_area_t a;
    a.y1 = y1;
    a.y2 = y1 + lh - 1;
    if (al == AL) {
        a.x1 = xi;
        a.x2 = xi + I(400) - 1;
    } else if (al == AC) {
        a.x1 = xi - I(200);
        a.x2 = xi + I(200);
    } else {
        a.x1 = xi - I(400) + 1;
        a.x2 = xi;
    }
    lv_draw_label(g_L, &d, &a);
}

/// A text's width, in design pixels.
float Tw(const char* s, const lv_font_t* f)
{
    lv_point_t p;
    lv_text_get_size(&p, s, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return p.x / cp_ui_scale();
}

int glyphs(const char* s)
{
    int n = 0;
    for (; *s; ++s)
        if (((uint8_t)*s & 0xC0) != 0x80) ++n;
    return n;
}

void Tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c)
{
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    d.color = lv_color_hex(c);
    d.opa = LV_OPA_COVER;
    using P = lv_value_precise_t;
    d.p[0] = {(P)(g_ox + I(x1)), (P)(g_oy + I(y1))};
    d.p[1] = {(P)(g_ox + I(x2)), (P)(g_oy + I(y2))};
    d.p[2] = {(P)(g_ox + I(x3)), (P)(g_oy + I(y3))};
    lv_draw_triangle(g_L, &d);
}

lv_area_t g_clipSave;

bool clipPush(float x1, float y1, float x2, float y2)
{
    g_clipSave = g_L->_clip_area;
    const lv_area_t a = {g_ox + I(x1), g_oy + I(y1), g_ox + I(x2) - 1, g_oy + I(y2) - 1};
    const lv_area_t r = {std::max(a.x1, g_clipSave.x1), std::max(a.y1, g_clipSave.y1), std::min(a.x2, g_clipSave.x2),
                         std::min(a.y2, g_clipSave.y2)};
    if (r.x1 > r.x2 || r.y1 > r.y2) return false;
    g_L->_clip_area = r;
    return true;
}
void clipPop() { g_L->_clip_area = g_clipSave; }

/* Stars: A8 masks rasterised once per radius (4x4 supersampled), drawn
 * recoloured. Triangles would leave seams where they meet. */
#ifdef ESP_PLATFORM
constexpr int kStarMaxR = 16;
#else
constexpr int kStarMaxR = 128;   // at a UI scale of 8
#endif
struct StarImg {
    lv_image_dsc_t img;
    uint8_t* buf;
};
StarImg s_stars[kStarMaxR + 1][2];

bool inStar(float x, float y, const float* px, const float* py)
{
    bool in = false;
    for (int i = 0, j = 9; i < 10; j = i++)
        if ((py[i] > y) != (py[j] > y) && x < (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]) + px[i]) in = !in;
    return in;
}

float segDist(float x, float y, float ax, float ay, float bx, float by)
{
    const float dx = bx - ax, dy = by - ay;
    float t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    const float ex = ax + t * dx - x, ey = ay + t * dy - y;
    return std::sqrt(ex * ex + ey * ey);
}

const lv_image_dsc_t* starImage(int r, bool outline)
{
    r = std::clamp(r, 2, kStarMaxR);
    StarImg& s = s_stars[r][outline ? 1 : 0];
    if (s.buf) return &s.img;
    const int n = 2 * r + 3;
    s.buf = new (std::nothrow) uint8_t[n * n];
    if (!s.buf) return nullptr;
    float px[10], py[10];
    const float c = n / 2.0f;
    for (int i = 0; i < 10; ++i) {
        const float a = -1.5707963f + i * 0.62831853f;
        const float rd = (i % 2) ? r * 0.45f : (float)r;
        px[i] = c + std::cos(a) * rd;
        py[i] = c + std::sin(a) * rd;
    }
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            int hits = 0;
            for (int sy = 0; sy < 4; ++sy)
                for (int sx = 0; sx < 4; ++sx) {
                    const float fx = x + (sx + 0.5f) / 4, fy = y + (sy + 0.5f) / 4;
                    if (!outline) {
                        hits += inStar(fx, fy, px, py);
                        continue;
                    }
                    float d = 1e9f;
                    for (int i = 0, j = 9; i < 10; j = i++) d = std::min(d, segDist(fx, fy, px[j], py[j], px[i], py[i]));
                    hits += d <= 0.75f * cp_ui_scale();
                }
            s.buf[y * n + x] = (uint8_t)(hits * 255 / 16);
        }
    std::memset(&s.img, 0, sizeof s.img);
    s.img.header.magic = LV_IMAGE_HEADER_MAGIC;
    s.img.header.cf = LV_COLOR_FORMAT_A8;
    s.img.header.w = n;
    s.img.header.h = n;
    s.img.header.stride = n;
    s.img.data = s.buf;
    s.img.data_size = (uint32_t)(n * n);
    return &s.img;
}

void Star(float cx, float cy, float r, uint32_t c, bool outline, lv_opa_t o = LV_OPA_COVER)
{
    const lv_image_dsc_t* img = starImage(I(r), outline);
    if (!img) return;
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = img;
    d.recolor = lv_color_hex(c);
    d.recolor_opa = LV_OPA_COVER;
    d.opa = o;
    const int32_t n = img->header.w;
    const int32_t x1 = g_ox + I(cx) - n / 2, y1 = g_oy + I(cy) - n / 2;
    const lv_area_t a = {x1, y1, x1 + n - 1, y1 + n - 1};
    lv_draw_image(g_L, &d, &a);
}

void starRow(float x, float y, int n, float r, float gap)
{
    for (int i = 0; i < 3; ++i) Star(x + i * gap, y, r, i < n ? AMBER : FAINT, i >= n);
}

void selBox(float x, float y, float w, float h, float r) { Box(x, y, w, h, r, LIME, 2); }

void topBar(const char* title, const char* right)
{
    Tx(title, 8, 12, TEXT, F14);
    if (right) Tx(right, 312, 12, DIM, F10, AR);
}

struct Key {
    const char* label;
    bool primary;
};

/// The soft-key row: @p playFont = the game's label rule (<= 3 glyphs 14 px).
void softKeys(const Key* k, int n, int sel, bool playFont)
{
    const float w = (312.0f - 4 * (n - 1)) / n;
    for (int i = 0; i < n; ++i) {
        const float x = 4 + i * (w + 4);
        R(x, 206, w, 30, 5, k[i].primary ? LIME : PANEL);
        if (i == sel && !k[i].primary) selBox(x, 206, w, 30, 5);
        const int g = glyphs(k[i].label);
        const lv_font_t* f = playFont ? (g < 4 ? F14 : F10) : (g > 9 ? F10 : F14);
        Tx(k[i].label, x + w / 2, 221, k[i].primary ? INK : TEXT, f, AC);
    }
}

int keyAt(int n, int x, int y)
{
    if (y < 206 || y > 236) return -1;
    const float w = (312.0f - 4 * (n - 1)) / n;
    for (int i = 0; i < n; ++i) {
        const float kx = 4 + i * (w + 4);
        if (x >= kx && x <= kx + w) return i;
    }
    return -1;
}

void wrapText(const char* str, float x, float y, float w, float lh, uint32_t c, const lv_font_t* f)
{
    std::string line, word;
    const char* p = str;
    while (*p) {
        while (*p == ' ') ++p;
        const char* e = p;
        while (*e && *e != ' ') ++e;
        if (e == p) break;
        word.assign(p, e);
        p = e;
        const std::string test = line.empty() ? word : line + " " + word;
        if (!line.empty() && Tw(test.c_str(), f) > w) {
            Tx(line.c_str(), x, y, c, f);
            y += lh;
            line = word;
        } else {
            line = test;
        }
    }
    if (!line.empty()) Tx(line.c_str(), x, y, c, f);
}

/* ── menu screens ────────────────────────────────────────────────────── */

int homeKeys() { return S.askKey ? 3 : 2; }

void drawHome()
{
    Progress& P = prog();
    const int c = P.lastCourse(), i = P.lastLesson();
    const Course& C = kCourses[c];
    const int32_t day = today();
    const int st = P.streak(day);
    char buf[48];
    if (st) std::snprintf(buf, sizeof buf, "STREAK %d %s", st, st > 1 ? "DAYS" : "DAY");
    else std::snprintf(buf, sizeof buf, "START A STREAK");
    topBar("REPS", buf);

    R(4, 24, 312, 88, 8, PANEL);
    R(4, 24, 4, 88, 2, C.color);
    Tx("CONTINUE", 16, 37, DIM, F10);
    Tx(C.lessons[i].name, 16, 56, TEXT, F18);
    std::snprintf(buf, sizeof buf, "%s " DOT " LESSON %d", C.name, i + 1);
    Tx(buf, 16, 75, DIM, F10);
    starRow(22, 93, P.stars(c, i), 6, 16);
    R(260, 46, 44, 44, LV_RADIUS_CIRCLE, LIME);
    Tri(276, 57, 291, 68, 276, 79, INK);
    if (S.sel == 0) selBox(4, 24, 312, 88, 8);

    R(4, 116, 312, 86, 8, PANEL);
    const int n = P.repsOn(day);
    Tx("TODAY", 16, 130, DIM, F10);
    std::snprintf(buf, sizeof buf, "%d", n);
    Tx(buf, 16, 152, TEXT, F24);
    const float nw = Tw(buf, F24);
    std::snprintf(buf, sizeof buf, "/ %d REPS", kDailyGoal);
    Tx(buf, 22 + nw, 154, DIM, F10);
    R(16, 172, 190, 8, 4, WELL);
    R(16, 172, 190 * std::min(1.0f, n / (float)kDailyGoal), 8, 4, n >= kDailyGoal ? LIME : MINT);
    if (n >= kDailyGoal) {
        Tx("GOAL DONE", 16, 190, LIME, F10);
    } else {
        std::snprintf(buf, sizeof buf, "%d TO GO", kDailyGoal - n);
        Tx(buf, 16, 190, DIM, F10);
    }
    Tx("THIS WEEK", 224, 130, DIM, F10);
    // Day 0 = neither the clock nor the progress knows the date: mark no day.
    const bool dated = day > 0;
    const int32_t d0 = day - Progress::weekday(day);
    static const char* kDays[7] = {"M", "T", "W", "T", "F", "S", "S"};
    for (int k = 0; k < 7; ++k) {
        const int32_t d = d0 + k;
        const bool now = dated && d == day;
        R(224 + k * 12, 144, 10, 28, 3, dated && P.practised(d) ? LIME : WELL);
        if (now) Box(223 + k * 12, 143, 12, 30, 0, TEXT, 1);
        Tx(kDays[k], 229 + k * 12, 184, now ? TEXT : DIM, F10, AC);
    }
    const Key keys[3] = {{"COURSES", false}, {S.askKey ? "SHOW ON PC" : "CONTINUE " LV_SYMBOL_PLAY, !S.askKey},
                         {"CONTINUE " LV_SYMBOL_PLAY, true}};
    softKeys(keys, homeKeys(), S.sel - 1, false);
}

/// Keeps the focused row in view; eases 25 % a frame, 1:1 while dragging.
bool listStep(int n)
{
    const float max = std::max(0.0f, (float)(n * kRowStep - 3 - kListH));
    if (!S.drag) {
        const float want = (float)(S.sel * kRowStep);
        if (want < S.scrollT) S.scrollT = want;
        if (want + kRowH > S.scrollT + kListH) S.scrollT = want + kRowH - kListH;
    }
    S.scrollT = std::clamp(S.scrollT, 0.0f, max);
    const float before = S.scroll;
    S.scroll += (S.scrollT - S.scroll) * (S.drag ? 1.0f : 0.25f);
    if (std::fabs(S.scrollT - S.scroll) < 0.3f) S.scroll = S.scrollT;
    return S.scroll != before;
}

void listEnd(int n)
{
    const float max = (float)(n * kRowStep - 3);
    if (max > kListH) {
        const float h = kListH * kListH / max;
        const float y = kListY + (kListH - h) * S.scroll / (max - kListH);
        R(316, kListY, 3, kListH, 1.5f, PANEL);
        R(316, y, 3, h, 1.5f, DIM);
    }
    R(0, 202, 320, 38, 0, BG);
    if (S.scroll < max - 180) {
        lv_draw_rect_dsc_t d;
        lv_draw_rect_dsc_init(&d);
        d.bg_grad.dir = LV_GRAD_DIR_VER;
        d.bg_grad.stops_count = 2;
        d.bg_grad.stops[0].color = lv_color_hex(BG);
        d.bg_grad.stops[0].opa = LV_OPA_TRANSP;
        d.bg_grad.stops[0].frac = 0;
        d.bg_grad.stops[1].color = lv_color_hex(BG);
        d.bg_grad.stops[1].opa = LV_OPA_COVER;
        d.bg_grad.stops[1].frac = 255;
        const lv_area_t a = {g_ox, g_oy + I(186), g_ox + I(316) - 1, g_oy + I(202) - 1};
        lv_draw_rect(g_L, &d, &a);
    }
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d / %d " DOT " SWIPE RIGHT OR PWR = BACK", S.sel + 1, n);
    Tx(buf, 160, 208, FAINT, F10, AC);
}

void drawCourses()
{
    Progress& P = prog();
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d / %d STARS", P.totalStars(), P.maxStars());
    topBar("COURSES", buf);
    if (clipPush(0, kListY, 320, kListY + kListH)) {
        for (int c = 0; c < kCourseCount; ++c) {
            const float y = kListY + c * kRowStep - S.scroll;
            if (y + kRowH < kListY || y > kListY + kListH) continue;
            const Course& C = kCourses[c];
            const bool op = P.courseOpen(c);
            R(4, y, 312, kRowH, 6, PANEL);
            R(4, y, 4, kRowH, 2, op ? C.color : LOCKED);
            Tx(C.name, 16, y + 14, op ? TEXT : DIM, F14);
            const float nw = Tw(C.name, F14);
            R(22 + nw, y + 7, 30, 14, 3, WELL);
            std::snprintf(buf, sizeof buf, "LV %d", C.level);
            Tx(buf, 37 + nw, y + 14, levelColor(C.level), F10, AC);
            if (op) {
                Tx(C.desc, 16, y + 29, DIM, F10);
                const int cs = P.courseStars(c);
                std::snprintf(buf, sizeof buf, "%d/%d", cs, C.n * 3);
                Tx(buf, 296, y + 20, TEXT, F14, AR);
                Star(306, y + 19, 5, cs ? AMBER : FAINT, !cs);
            } else {
                std::snprintf(buf, sizeof buf, "Pass 2 lessons in %s to unlock", kCourses[c - 1].name);
                Tx(buf, 16, y + 29, DIM, F10);
                Tx("LOCKED", 308, y + 20, DIM, F10, AR);
            }
            if (S.sel == c) selBox(4, y, 312, kRowH, 6);
        }
        clipPop();
    }
    listEnd(kCourseCount);
}

void drawLessons()
{
    Progress& P = prog();
    const Course& C = course();
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d / %d STARS", P.courseStars(S.ci), C.n * 3);
    topBar(C.name, buf);
    if (clipPush(0, kListY, 320, kListY + kListH)) {
        for (int i = 0; i < C.n; ++i) {
            const float y = kListY + i * kRowStep - S.scroll;
            if (y + kRowH < kListY || y > kListY + kListH) continue;
            const Lesson& L = C.lessons[i];
            const bool op = P.lessonOpen(S.ci, i);
            R(4, y, 312, kRowH, 6, PANEL);
            R(12, y + 7, 26, 26, 5, op ? C.color : LOCKED);
            std::snprintf(buf, sizeof buf, "%d", i + 1);
            Tx(buf, 25, y + 21, INK, F14, AC);
            Tx(L.name, 46, y + 14, op ? TEXT : DIM, F14);
            if (op) std::snprintf(buf, sizeof buf, "%d BPM " DOT " %d %s", L.bpm, L.nLanes, L.nLanes > 1 ? "PADS" : "PAD");
            else if (!P.courseOpen(S.ci)) std::snprintf(buf, sizeof buf, "Course locked");
            else std::snprintf(buf, sizeof buf, "Pass lesson %d to unlock", i);
            Tx(buf, 46, y + 29, DIM, F10);
            if (op) starRow(268, y + 20, P.stars(S.ci, i), 6, 16);
            else Tx("LOCKED", 308, y + 20, DIM, F10, AR);
            if (S.sel == i) selBox(4, y, 312, kRowH, 6);
        }
        clipPop();
    }
    listEnd(C.n);
}

void drawIntro()
{
    Progress& P = prog();
    const Course& C = course();
    const Lesson& L = lesson();
    char buf[48];
    std::snprintf(buf, sizeof buf, "LESSON %d / %d", S.li + 1, C.n);
    topBar(C.name, buf);
    Tx(L.name, 8, 36, TEXT, F18);
    starRow(264, 36, P.stars(S.ci, S.li), 6, 16);
    wrapText(L.desc, 8, 54, 304, 13, DIM, F10);

    const float b = P.best(S.ci, S.li);
    char chips[4][24];
    std::snprintf(chips[0], sizeof chips[0], "%d BPM", L.bpm);
    std::snprintf(chips[1], sizeof chips[1], "%d %s", L.nLanes, L.nLanes > 1 ? "PADS" : "PAD");
    std::snprintf(chips[2], sizeof chips[2], "%d REPS", kPlayReps);
    if (b > 0) std::snprintf(chips[3], sizeof chips[3], "BEST %d%%", (int)std::lround(b * 100));
    else std::snprintf(chips[3], sizeof chips[3], "NEW");
    float x = 8;
    for (int k = 0; k < 4; ++k) {
        const float w = Tw(chips[k], F10) + 14;
        R(x, 72, w, 18, 4, PANEL);
        Tx(chips[k], x + 7, 81, (k == 3 && b > 0) ? AMBER : TEXT, F10);
        x += w + 4;
    }

    const int n = L.nLanes;
    const float top = 98, H = 102, rh = std::min(16.0f, H / n);
    const double sd = 15.0 / L.bpm;
    const double lp = S.listenT >= 0 ? (audioNow() - S.listenT) / sd : -1;
    R(4, top - 2, 312, H + 4, 6, WELL);
    for (int k = 0; k < n; ++k) {
        const Lane& ln = L.lanes[n - 1 - k];   // highest pad on top
        const float y = top + k * rh;
        const uint32_t col = voiceColor(ln.voice);
        if (rh >= 10) {
            std::snprintf(buf, sizeof buf, "%d", ln.pad);
            Tx(buf, 12, y + rh / 2, col, F10);
        }
        for (int s = 0; s < kSteps; ++s) {
            const bool act = lp >= s && lp < s + 1;
            R(34 + s * 17.5f, y + 1, 15, std::max(2.0f, rh - 2), 2,
              ln.hit(s) ? (act ? WHITE : col) : (s % 4 ? CELL : CELL_BEAT));
        }
    }
    if (lp >= 0 && lp < 16) R(34 + (float)lp * 17.5f, top - 2, 2, H + 4, 1, TEXT);
    const Key keys[3] = {{"LISTEN", false}, {"PRACTICE", false}, {"PLAY " LV_SYMBOL_PLAY, true}};
    softKeys(keys, 3, S.sel, false);
}

bool hasNext()
{
    return S.li + 1 < course().n && prog().lessonOpen(S.ci, S.li + 1);
}

void drawResults()
{
    const Lesson& L = lesson();
    topBar("RESULTS", L.name);
    static const char* kMsg[4] = {"TRY AGAIN", "PASSED", "GREAT", "PERFECT"};
    Tx(kMsg[S.res.stars], 160, 38, S.res.stars ? TEXT : RED, F18, AC);
    const float el = lv_tick_elaps(S.resAt) / 1000.0f;
    for (int i = 0; i < 3; ++i) {
        const float p = std::clamp(el * 3 - i, 0.0f, 1.0f);
        const bool on = i < S.res.stars && p > 0;
        Star(124 + i * 36, 72, 14 * (0.6f + 0.4f * p), on ? AMBER : FAINT, !on);
    }
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d%%", (int)std::lround(S.res.acc * 100));
    Tx(buf, 160, 106, TEXT, F24, AC);
    if (S.res.newBest) Tx("NEW BEST", 160, 124, AMBER, F10, AC);
    std::snprintf(buf, sizeof buf, "PERFECT %u   GOOD %u   MISS %u", S.res.pc[0], S.res.pc[1], S.res.pc[2]);
    Tx(buf, 160, 140, DIM, F10, AC);
    for (int i = 0; i < kPlayReps; ++i) {
        const float a = S.res.pa[i], x = 12 + i * 74.0f, y = 150;
        R(x, y, 70, 38, 5, PANEL);
        R(x + 6, y + 28, 58 * a, 4, 2, a >= 0.9f ? LIME : a >= 0.7f ? AMBER : RED);
        std::snprintf(buf, sizeof buf, "REP %d", i + 1);
        Tx(buf, x + 6, y + 10, DIM, F10);
        std::snprintf(buf, sizeof buf, "%d%%", (int)std::lround(a * 100));
        Tx(buf, x + 64, y + 10, TEXT, F10, AR);
    }
    const Key keys[3] = {{"RETRY", false}, {"PRACTICE", false}, {hasNext() ? "NEXT " LV_SYMBOL_PLAY : "LESSONS", true}};
    softKeys(keys, 3, S.sel, false);
}

/* ── the game screens ────────────────────────────────────────────────── */

const char* hitLabel(const LastHit& h, char* buf, size_t n)
{
    if (h.q == Q::Perfect) std::snprintf(buf, n, "PERFECT");
    else if (h.q == Q::Good) std::snprintf(buf, n, "%s %d", h.d < 0 ? "EARLY" : "LATE", (int)std::lround(std::fabs(h.d) * 1000));
    else std::snprintf(buf, n, "EXTRA");
    return buf;
}

uint32_t hitColor(Q q) { return q == Q::Perfect ? LIME : q == Q::Good ? AMBER : RED; }

void shortName(const char* name, char* out)
{
    static const char* kFrom[] = {"LO TOM", "MID TOM", "HI TOM", "SNARE", "CRASH", "PERC"};
    static const char* kTo[] = {"LO", "MID", "HI", "SNR", "CRSH", "PRC"};
    const char* s = name;
    for (int i = 0; i < 6; ++i)
        if (std::strcmp(name, kFrom[i]) == 0) s = kTo[i];
    std::snprintf(out, 4, "%s", s);
}

void drawLanes(double t, int r0, float bpm)
{
    const Game& G = S.game;
    const Lesson& L = lesson();
    const int n = L.nLanes;
    const float LH = kLanesH / n, th = std::clamp(LH - 10, 6.0f, 18.0f);
    const float pxb = (320 - kPlayhead) / 4.6f, pps = pxb * bpm / 60;
    auto rowY = [&](int l) { return kLaneY + (n - 1 - l) * LH; };
    char buf[24];
    for (int l = 0; l < n; ++l) {
        const Lane& ln = L.lanes[l];
        const float y = rowY(l);
        const bool fl = t - G.flash[l] < 0.1;
        const uint32_t col = voiceColor(ln.voice);
        R(kLaneX, y + 1, 268, LH - 2, 3, l % 2 ? WELL : LANE_ALT);
        R(4, y + 1, 44, LH - 2, 4, fl ? col : PANEL);
        std::snprintf(buf, sizeof buf, "%d", ln.pad);
        if (LH >= 28) {
            Tx(buf, 9, y + LH / 2 - 6, fl ? INK : col, F14);
            char first[8];
            size_t k = 0;
            while (ln.name[k] && ln.name[k] != ' ' && k < 5) {
                first[k] = ln.name[k];
                ++k;
            }
            first[k] = '\0';
            Tx(first, 9, y + LH / 2 + 7, fl ? INK : DIM, F10);
        } else {
            Tx(buf, 20, y + LH / 2, fl ? INK : col, F10, AR);
            if (LH >= 11) {
                char sn[4];
                shortName(ln.name, sn);
                Tx(sn, 24, y + LH / 2, fl ? INK : DIM, F10);
            }
        }
    }
    if (G.playing()) {
        auto X = [&](double tt) { return (float)(kPlayhead + (tt - t) * pps); };
        for (int r = r0 - 1; r <= r0 + 1; ++r) {
            const double rs = G.tempo.repStart(r), bd = Tempo::repDur(G.tempo.segFor(r));
            for (int b = 0; b < 4; ++b) {
                const float xx = X(rs + b * bd / 4);
                if (xx < kLaneX || xx > 320) continue;
                R(xx, kLaneY, b ? 1 : 2, kLanesH, 0, b ? BEAT : BAR);
                if (!b && r >= 0) {
                    R(xx + 2, kLaneY - 1, 22, 11, 3, BG);
                    std::snprintf(buf, sizeof buf, "R%d", G.repNumber(r));
                    Tx(buf, xx + 4, kLaneY + 5, DIM, F10);
                }
            }
        }
        for (int r = std::max(r0 - 1, 0); r <= r0 + 1; ++r)
            for (int l = 0; l < n; ++l) {
                const Lane& ln = L.lanes[l];
                for (int s = 0; s < kSteps; ++s) {
                    if (!ln.hit(s)) continue;
                    const float xx = X(G.tempo.noteT(r, s));
                    if (xx < kLaneX - 8 || xx > 326) continue;
                    const float y = rowY(l) + (LH - th) / 2;
                    const Q q = G.judged(r, l, s);
                    if (q == Q::Perfect) R(xx - 5, y, 10, th, 3, LIME);
                    else if (q == Q::Good) R(xx - 5, y, 10, th, 3, AMBER);
                    else if (q == Q::Miss) Box(xx - 5, y, 10, th, 3, RED, 2);
                    else R(xx - 5, y, 10, th, 3, voiceColor(ln.voice), xx < kPlayhead ? 115 : LV_OPA_COVER);
                }
            }
    } else {
        for (int l = 0; l < n; ++l)
            for (int s = 0; s < kSteps; ++s) {
                if (!L.lanes[l].hit(s)) continue;
                const float xx = kPlayhead + s * pxb / 4;
                if (xx < 318) R(xx - 5, rowY(l) + (LH - th) / 2, 10, th, 3, voiceColor(L.lanes[l].voice), 153);
            }
    }
    R(kPlayhead - 1, kLaneY - 2, 2, 150, 0, TEXT);
    const LastHit& h = G.lastHit;
    if (t - h.t < 0.5 && (h.q == Q::Perfect || h.q == Q::Good || h.q == Q::Extra) && h.lane >= 0) {
        const float a = (float)(1 - (t - h.t) / 0.5);
        const uint32_t c = hitColor(h.q);
        const float y = rowY(h.lane);
        R(kPlayhead - 14, y + 1, 28, LH - 2, 5, c, (lv_opa_t)(a * 85));
        char lab[24];
        hitLabel(h, lab, sizeof lab);
        R(kPlayhead + 18, y + LH / 2 - 7, Tw(lab, F10) + 10, 14, 4, BG, (lv_opa_t)(a * 255));
        Tx(lab, kPlayhead + 22, y + LH / 2, c, F10, AL, (lv_opa_t)(a * 255));
    }
}

void drawFlow(double t, int r0, float bpm)
{
    const Game& G = S.game;
    const Lesson& L = lesson();
    const float pxb = (316 - kFlowHead) / 3.2f, pps = pxb * bpm / 60;
    auto X = [&](double tt) { return (float)(kFlowHead + (tt - t) * pps); };
    auto ry = [&](int p) { return kFlowY + (16 - p) * kFlowLH; };
    char buf[24];
    for (int p = 16; p >= 1; --p) {
        const int l = laneOfPad(p);
        const float y = ry(p);
        const uint32_t col = l >= 0 ? voiceColor(L.lanes[l].voice) : UNUSED;
        const bool fl = l >= 0 && t - G.flash[l] < 0.1;
        R(kFlowX, y, 316 - kFlowX, kFlowLH - 1, 2, l < 0 ? UNUSED : (p % 2 ? LANE_ALT : WELL));
        if (l >= 0) R(kFlowX, y, 316 - kFlowX, kFlowLH - 1, 2, col, 20);
        R(4, y, 32, kFlowLH - 1, 3, fl ? col : (l < 0 ? UNUSED : PANEL));
        if (l >= 0) R(4, y, 3, kFlowLH - 1, 1.5f, col);
        std::snprintf(buf, sizeof buf, "%d", p);
        Tx(buf, 12, y + 6.5f, fl ? INK : (l < 0 ? LOCKED : col), F10);
    }
    for (int k = 1; k < 4; ++k) R(kFlowX, kFlowY + k * 4 * kFlowLH - 1, 316 - kFlowX, 1, 0, BAR);
    if (clipPush(kFlowX, kFlowY, 316, kFlowY + 16 * kFlowLH)) {
        if (G.playing())
            for (int r = r0 - 1; r <= r0 + 1; ++r) {
                const double rs = G.tempo.repStart(r), bd = Tempo::repDur(G.tempo.segFor(r));
                for (int b = 0; b < 4; ++b) {
                    const float xx = X(rs + b * bd / 4);
                    if (xx < kFlowX || xx > 316) continue;
                    R(xx, kFlowY, b ? 1 : 2, 16 * kFlowLH, 0, b ? 0x2A2E35 : 0x4A505A);
                }
            }
        int reps[3], nr = 0;
        if (G.playing()) {
            const int cand[3] = {std::max(r0 - 1, 0), std::max(r0, 0), r0 + 1};
            for (int c : cand)
                if (!nr || reps[nr - 1] != c) reps[nr++] = c;
        } else {
            reps[nr++] = 0;
        }
        for (int l = 0; l < L.nLanes; ++l) {
            const Lane& ln = L.lanes[l];
            const float y = ry(ln.pad) + 2;
            for (int k = 0; k < nr; ++k)
                for (int s = 0; s < kSteps; ++s) {
                    if (!ln.hit(s)) continue;
                    const float xx = G.playing() ? X(G.tempo.noteT(reps[k], s)) : kFlowHead + s * pxb / 4;
                    if (xx < kFlowX - 14 || xx > 330) continue;
                    const Q q = G.playing() ? G.judged(reps[k], l, s) : Q::None;
                    if (q == Q::Miss) {
                        Box(xx - 7, y, 14, kFlowLH - 5, 2, RED, 2);
                        continue;
                    }
                    const lv_opa_t o = !G.playing() ? 140 : (xx < kFlowHead && q == Q::None) ? 102 : LV_OPA_COVER;
                    R(xx - 7, y, 14, kFlowLH - 5, 2, q == Q::Perfect ? LIME : q == Q::Good ? AMBER : voiceColor(ln.voice), o);
                }
        }
        clipPop();
    }
    R(kFlowHead - 1, kFlowY - 2, 2, 16 * kFlowLH + 2, 0, TEXT);

    const int rn = G.playing() && r0 >= 0 ? G.repNumber(r0) : G.repN;
    R(4, 214, 96, 24, 5, MINT);
    Tx("REP", 11, 226, INK, F10);
    std::snprintf(buf, sizeof buf, "%02d", rn);
    Tx(buf, 94, 226, INK, F14, AR);
    R(104, 214, 86, 24, 5, PANEL);
    std::snprintf(buf, sizeof buf, "%d BPM", (int)std::lround(bpm));
    Tx(buf, 147, 226, TEXT, F10, AC);
    R(194, 214, 122, 24, 5, LIME);
    Tx("LESSON PADS", 255, 226, INK, F10, AC);

    const LastHit& h = G.lastHit;
    if (t - h.t < 0.5 && h.lane >= 0 && (h.q == Q::Perfect || h.q == Q::Good || h.q == Q::Extra)) {
        const float a = (float)(1 - (t - h.t) / 0.5);
        const uint32_t c = hitColor(h.q);
        const float y = ry(L.lanes[h.lane].pad);
        char lab[24];
        hitLabel(h, lab, sizeof lab);
        R(kFlowHead - 8, y, 16, kFlowLH - 1, 3, c, (lv_opa_t)(a * 102));
        R(kFlowHead + 12, y, Tw(lab, F10) + 10, kFlowLH - 1, 3, BG, (lv_opa_t)(a * 255));
        Tx(lab, kFlowHead + 17, y + 6.5f, c, F10, AL, (lv_opa_t)(a * 255));
    }
}

void drawPlay()
{
    const Game& G = S.game;
    const Lesson& L = lesson();
    const double t = audioNow();
    const int bpmShown = G.bpmShown(t);
    const int r0 = G.playing() ? G.tempo.repAt(t) : -1;
    const float bpm = G.playing() ? G.tempo.bpmAt(t) : (float)bpmShown;
    char buf[48];
    if (!S.full) {
        R(4, 4, 128, 22, 5, PANEL);
        Tx(L.name, 11, 15, TEXT, F10);
        R(136, 4, 62, 22, 5, PANEL);
        std::snprintf(buf, sizeof buf, "%d", bpmShown);
        Tx(buf, 143, 15, TEXT, F14);
        Tx("BPM", 147 + Tw(buf, F14), 15.5f, DIM, F10);
        R(202, 4, 58, 22, 5, PANEL);
        for (int i = 0; i < Game::kCleanNeed; ++i) {
            const float xq = 207 + i * 12.0f;
            if (i < G.clean) R(xq, 10, 10, 10, 2, LIME);
            else Box(xq, 10, 10, 10, 2, FAINT, 1);
        }
        if (G.autoTempo) Tx("+4", 257, 15, DIM, F10, AR);
        R(264, 4, 52, 22, 5, MINT);
        Tx("REP", 268, 15, INK, F10);
        std::snprintf(buf, sizeof buf, "%02d", G.playing() && r0 >= 0 ? G.repNumber(r0) : G.repN);
        Tx(buf, 311, 15, INK, F14, AR);
        drawLanes(t, r0, bpm);
    } else {
        drawFlow(t, r0, bpm);
    }

    if (G.playing() && r0 < 0) {
        const double beat = Tempo::repDur(G.tempo.segFor(-1)) / 4;
        const int k = std::max(0, (int)std::floor((t - G.tempo.repStart(-1)) / beat));
        R(110, kLaneY + 38, 100, 44, 8, SHADE, 230);
        if (k < 4) std::snprintf(buf, sizeof buf, "%d", 4 - k);
        else std::snprintf(buf, sizeof buf, "GO");
        Tx(buf, 160, kLaneY + 60, TEXT, F24, AC);
    }
    if (!G.playing()) {
        R(72, kLaneY + 36, 176, 48, 8, SHADE, 235);
        Tx("TAP OR HIT A PAD", 160, kLaneY + 53, TEXT, F14, AC);
        Tx("1 BAR COUNT-IN, THEN IT LOOPS", 160, kLaneY + 70, DIM, F10, AC);
    }
    if (!S.full) {
        R(4, kStripY, 312, 22, 5, PANEL);
        Tx("LAST REPS", 10, kStripY + 11, DIM, F10);
        for (int i = 0; i < 8; ++i) {
            const int idx = G.nLast - 8 + i;
            const float x = 72 + i * 30.0f, y = kStripY + 3;
            R(x, y, 27, 16, 3, WELL);
            if (idx < 0) continue;
            const RepResult& rp = G.last[idx];
            const uint32_t c = rp.clean ? LIME : rp.acc >= 0.7f ? AMBER : RED;
            const float h = std::max(3.0f, 16 * rp.acc);
            R(x, y + 16 - h, 27, h, 3, c, 204);
            std::snprintf(buf, sizeof buf, "%d", (int)std::lround(rp.acc * 100));
            Tx(buf, x + 13.5f, y + 8.5f, rp.acc > 0.55f ? INK : TEXT, F10, AC);
        }
    }
    const Toast& to = G.toast;
    if (to.on && t - to.t < 1.6 && t >= to.t) {
        const float a = std::min(1.0f, (float)(1.6 - (t - to.t)) * 3);
        const lv_opa_t o = (lv_opa_t)(a * 255);
        R(196, 62, 118, 40, 7, to.color, o);
        Tx(to.a, 255, 76, INK, F14, AC, o);
        Tx(to.b, 255, 92, INK, F10, AC, o);
    }
    if (!S.full) {
        if (G.mode == Mode::Play) {
            const Key keys[4] = {{"RESTART", false}, {G.demo ? "DEMO ON" : "DEMO OFF", G.demo}, {"ALL 16", false},
                                 {"QUIT", false}};
            softKeys(keys, 4, -1, true);
        } else {
            const Key keys[5] = {{"-4", false}, {"+4", false}, {G.demo ? "DEMO ON" : "DEMO OFF", G.demo},
                                 {"ALL 16", false}, {"DONE", false}};
            softKeys(keys, 5, -1, true);
        }
    }
}

void drawMenuToast()
{
    if (!S.toast.on) return;
    R(60, 96, 200, 40, 7, S.toast.color);
    Tx(S.toast.a, 160, 110, INK, F14, AC);
    Tx(S.toast.b, 160, 126, INK, F10, AC);
}


void drawWaiting()
{
    Tx("REPS", 160, 100, TEXT, F24, AC);
    if (V.view == View::Other)
        Tx("THE CROSSPAD HAS ANOTHER VERSION: UPDATE BOTH", 160, 130, DIM, F10, AC);
    else if (V.late)
        Tx("THE CROSSPAD NEEDS REPS 0.2 TO BE SHOWN HERE", 160, 130, DIM, F10, AC);
}

void onDraw(lv_event_t* e)
{
    g_L = lv_event_get_layer(e);
    lv_area_t c;
    lv_obj_get_coords(S.root, &c);
    lv_draw_rect_dsc_t bg;
    lv_draw_rect_dsc_init(&bg);
    bg.bg_color = lv_color_hex(BG);
    lv_draw_rect(g_L, &bg, &c);
    origin();
    if (V.view == View::Waiting || V.view == View::Other) {
        drawWaiting();
        g_L = nullptr;
        return;
    }
    switch (S.scr) {
        case Scr::Home: drawHome(); break;
        case Scr::Courses: drawCourses(); break;
        case Scr::Lessons: drawLessons(); break;
        case Scr::Intro: drawIntro(); break;
        case Scr::Play: drawPlay(); break;
        case Scr::Results: drawResults(); break;
        case Scr::Count: break;
    }
    if (S.scr != Scr::Play) drawMenuToast();
    g_L = nullptr;
}

/// The progress changed: to the card, and to a computer that shows it.
void saveProgress()
{
    S.progressMoved = true;
    S.host.saveProgress();
}

/* ── navigation ──────────────────────────────────────────────────────── */

void redraw() { S.dirty = true; }

void menuToast(const char* a, const char* b)
{
    std::snprintf(S.toast.a, sizeof S.toast.a, "%s", a);
    std::snprintf(S.toast.b, sizeof S.toast.b, "%s", b);
    S.toast.color = AMBER;
    S.toast.at = lv_tick_get();
    S.toast.on = true;
    redraw();
}

/// Which pads sound and with what, for the pads' task.
void updatePadMap()
{
    const bool lessonScr = S.scr == Scr::Intro || S.scr == Scr::Play;
    for (int p = 1; p <= 16; ++p) {
        Voice v = defaultVoice(p);
        if (lessonScr) {
            const int l = laneOfPad(p);
            if (l >= 0) v = lesson().lanes[l].voice;
        }
        g_padMap.voice[p - 1].store((uint8_t)v, std::memory_order_relaxed);
    }
    g_padMap.sound.store(lessonScr, std::memory_order_release);
}

void go(Scr s, int sel)
{
    S.scr = s;
    S.sel = sel;
    S.toast.on = false;
    updatePadMap();
    redraw();
}

void stopListen()
{
    if (S.listenT >= 0) S.host.drums->stopTransport();
    S.listenT = -1;
}

void openLesson(int c, int i)
{
    S.ci = c;
    S.li = i;
    prog().setLast(c, i);
    saveProgress();
    go(Scr::Intro, 2);
}

void listen()
{
    const Lesson& L = lesson();
    Transport tr;
    tr.running = true;
    tr.click = true;
    tr.demo = true;
    tr.demoGain = 0.8f;
    tr.firstRep = 0;
    tr.endRep = 1;
    const double at = audioNow() + 0.1;
    tr.tempo.reset(0, at, (float)L.bpm);
    tr.nLanes = L.nLanes;
    for (int l = 0; l < L.nLanes; ++l) {
        tr.laneVoice[l] = (uint8_t)L.lanes[l].voice;
        tr.laneSteps[l] = L.lanes[l].steps;
    }
    S.host.drums->setTransport(tr);
    S.listenT = at;
    redraw();
}

void startLesson(Mode m)
{
    stopListen();
    S.host.drums->stopTransport();
    S.pushed = Transport{};
    S.game.begin(&lesson(), m);
    S.full = false;
    go(Scr::Play, 0);
}

bool sameTempo(const Tempo& a, const Tempo& b)
{
    if (a.n != b.n) return false;
    for (int i = 0; i < a.n; ++i)
        if (a.seg[i].rep != b.seg[i].rep || a.seg[i].t != b.seg[i].t || a.seg[i].bpm != b.seg[i].bpm) return false;
    return true;
}

/// The click and the demo of the run, whenever they change.
void pushTransport()
{
    const Game& G = S.game;
    if (G.playing() == S.pushed.running && G.demo == S.pushed.demo && sameTempo(G.tempo, S.pushed.tempo)) return;
    Transport tr;
    tr.running = G.playing();
    tr.click = true;
    tr.demo = G.demo;
    tr.demoGain = 0.28f;
    tr.firstRep = -1;
    tr.endRep = G.mode == Mode::Play ? kPlayReps : INT32_MAX;
    tr.tempo = G.tempo;
    const Lesson& L = lesson();
    tr.nLanes = L.nLanes;
    for (int l = 0; l < L.nLanes; ++l) {
        tr.laneVoice[l] = (uint8_t)L.lanes[l].voice;
        tr.laneSteps[l] = L.lanes[l].steps;
    }
    S.host.drums->setTransport(tr);
    S.pushed = tr;
}

void startRun()
{
    if (S.game.playing() || S.game.done()) return;
    S.game.start(audioNow() + 0.15);
    pushTransport();
    redraw();
}

void leavePlay()
{
    S.game.stop();
    S.host.drums->stopTransport();
    S.pushed = Transport{};
    S.full = false;
    go(Scr::Intro, 2);
}

void finishRun()
{
    Game& G = S.game;
    S.host.drums->stopTransport();
    S.pushed = Transport{};
    float sum = 0;
    for (int i = 0; i < G.nPlay; ++i) sum += G.playAcc[i];
    S.res.acc = G.nPlay ? sum / G.nPlay : 0;
    S.res.stars = starsFor(S.res.acc);
    S.res.newBest = prog().record(S.ci, S.li, S.res.stars, S.res.acc);
    for (int i = 0; i < kPlayReps; ++i) S.res.pa[i] = i < G.nPlay ? G.playAcc[i] : 0;
    std::memcpy(S.res.pc, G.counts, sizeof S.res.pc);
    saveProgress();
    S.full = false;
    S.resAt = lv_tick_get();
    go(Scr::Results, S.res.stars > 0 ? 2 : 0);
}

void openCourse(int c)
{
    if (!prog().courseOpen(c)) {
        menuToast("LOCKED", "PASS 2 LESSONS FIRST");
        return;
    }
    S.ci = c;
    S.scroll = S.scrollT = 0;
    go(Scr::Lessons, 0);
}

void openLessonRow(int i)
{
    if (!prog().lessonOpen(S.ci, i)) {
        menuToast("LOCKED", "PASS THE LESSON BEFORE");
        return;
    }
    openLesson(S.ci, i);
}

void homeKey(int k)
{
    if (k == 0) {
        go(Scr::Courses, S.ci);
    } else if (k == homeKeys() - 1) {
        openLesson(prog().lastCourse(), prog().lastLesson());
    } else {
        app_feed::showOnComputer();
        menuToast("ON THE COMPUTER", "CROSSPAD HAS TO RUN THERE");
    }
}

void introKey(int k)
{
    if (k == 0) listen();
    else if (k == 1) startLesson(Mode::Practice);
    else if (k == 2) startLesson(Mode::Play);
}

void resultsKey(int k)
{
    if (k == 0) startLesson(Mode::Play);
    else if (k == 1) startLesson(Mode::Practice);
    else if (k == 2) {
        if (hasNext()) openLesson(S.ci, S.li + 1);
        else go(Scr::Lessons, S.li);
    }
}

void playKey(int k)
{
    Game& G = S.game;
    const double t = audioNow();
    if (G.mode == Mode::Play) {
        if (k == 0) {
            startLesson(Mode::Play);
            startRun();
        } else if (k == 1) {
            G.demo = !G.demo;
        } else if (k == 2) {
            S.full = true;
        } else if (k == 3) {
            leavePlay();
            return;
        }
    } else {
        if (k == 0) G.setBpm(t, G.bpmShown(t) - Game::kTempoUp);
        else if (k == 1) G.setBpm(t, G.bpmShown(t) + Game::kTempoUp);
        else if (k == 2) G.demo = !G.demo;
        else if (k == 3) S.full = true;
        else if (k == 4) {
            leavePlay();
            return;
        }
    }
    pushTransport();
    redraw();
}

void menuOk()
{
    switch (S.scr) {
        case Scr::Home:
            homeKey(S.sel == 0 ? homeKeys() - 1 : S.sel - 1);
            break;
        case Scr::Courses: openCourse(S.sel); break;
        case Scr::Lessons: openLessonRow(S.sel); break;
        case Scr::Intro: introKey(S.sel); break;
        case Scr::Results: resultsKey(S.sel); break;
        case Scr::Play:
        case Scr::Count: break;
    }
}

int selCount()
{
    switch (S.scr) {
        case Scr::Home: return homeKeys();
        case Scr::Courses: return kCourseCount;
        case Scr::Lessons: return course().n;
        case Scr::Intro:
        case Scr::Results: return 3;
        default: return 0;
    }
}

/* ── touch ───────────────────────────────────────────────────────────── */

void tap(int x, int y)
{
    switch (S.scr) {
        case Scr::Home:
            if (x >= 4 && x <= 316 && y >= 24 && y <= 112) openLesson(prog().lastCourse(), prog().lastLesson());
            else if (const int k = keyAt(homeKeys(), x, y); k >= 0) homeKey(k);
            break;
        case Scr::Courses:
        case Scr::Lessons: {
            if (y < kListY || y >= kListY + kListH || x < 4 || x > 316) break;
            const float ly = y - kListY + S.scroll;
            const int i = (int)(ly / kRowStep);
            if (ly - i * kRowStep > kRowH || i >= selCount()) break;
            S.sel = i;
            if (S.scr == Scr::Courses) openCourse(i);
            else openLessonRow(i);
            break;
        }
        case Scr::Intro: {
            const int k = keyAt(3, x, y);
            if (k >= 0) introKey(k);
            break;
        }
        case Scr::Results: {
            const int k = keyAt(3, x, y);
            if (k >= 0) resultsKey(k);
            break;
        }
        case Scr::Play:
            if (S.full && x >= 194 && x <= 316 && y >= 214 && y <= 238) {
                S.full = false;
                redraw();
            } else if (!S.game.playing() && y <= 204) {
                startRun();
            } else if (!S.full) {
                const int k = keyAt(S.game.mode == Mode::Play ? 4 : 5, x, y);
                if (k >= 0) playKey(k);
            }
            break;
        case Scr::Count: break;
    }
}

void onTouch(lv_event_t* e)
{
    if (V.view != View::None) return;
    const lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t* indev = lv_indev_active();
    lv_point_t p{};
    if (indev) lv_indev_get_point(indev, &p);
    origin();
    p.x = (int32_t)((p.x - g_ox) / cp_ui_scale());
    p.y = (int32_t)((p.y - g_oy) / cp_ui_scale());
    const bool list = S.scr == Scr::Courses || S.scr == Scr::Lessons;
    if (code == LV_EVENT_PRESSED) {
        S.down = true;
        S.drag = false;
        S.p0 = S.p1 = p;
    } else if (code == LV_EVENT_PRESSING && S.down) {
        S.p1 = p;
        const int dy = p.y - S.p0.y;
        if (list && (std::abs(dy) > 6 || S.drag)) {
            if (!S.drag) {
                S.drag = true;
                S.dragY0 = S.scrollT;
            }
            S.scrollT = S.dragY0 - dy;
            redraw();
        }
    } else if (code == LV_EVENT_RELEASED && S.down) {
        S.down = false;
        if (S.drag) {
            S.drag = false;
            S.sel = std::clamp((int)std::lround((S.scrollT + 60) / kRowStep), 0, selCount() - 1);
            redraw();
        } else if (std::abs(S.p1.x - S.p0.x) < 10 && std::abs(S.p1.y - S.p0.y) < 10) {
            tap(S.p0.x, S.p0.y);
        }
    } else if (code == LV_EVENT_PRESS_LOST) {
        S.down = false;
        if (S.drag) {
            S.drag = false;
            redraw();
        }
    }
}

uint32_t scaleColor(uint32_t c, float k)
{
    k = std::clamp(k, 0.0f, 1.0f);
    const uint32_t r = (uint32_t)(((c >> 16) & 0xFF) * k), g = (uint32_t)(((c >> 8) & 0xFF) * k),
                   b = (uint32_t)((c & 0xFF) * k);
    return (r << 16) | (g << 8) | b;
}

uint32_t chromeHash(double t)
{
    return S.game.chromeKey(t) ^ (S.full ? 0x9E3779B9u : 0u);
}

/* ── the state for a computer that shows this CrossPad ─────────────────── */

/* Two messages: 'S', the state, whenever it changes and twice a second; 'P',
 * the progress as the card's file has it, once it is known to the computer
 * only when it changes, and not during a run -- no screen of a run shows it. */
constexpr char kStateMsg = 'S', kProgressMsg = 'P';
/// What a state message starts with and what moves by itself: the kind, the
/// id, the sender's lv_tick and audio time, the scroll of a list on its way.
constexpr size_t kFeedHead = 1 + 4 + 4 + 8 + 4;
constexpr float kFeedScroll = 4096;   // either way: a list is dragged past its ends too

/// Everything else the screens draw from.
template <class Io>
void feed(Io& io, State& s, int32_t& day)
{
    io.in(s.scr, Scr::Home, Scr::Results);
    io.in(s.ci, 0, kCourseCount - 1);
    if (!io.ok) return;
    io.in(s.li, 0, kCourses[s.ci].n - 1);
    io.in(s.sel, 0, s.scr == Scr::Courses ? kCourseCount - 1 : s.scr == Scr::Lessons ? kCourses[s.ci].n - 1 : 2);
    io.in(day, -1, Progress::kMaxDay);
    io.in(s.scrollT, -kFeedScroll, kFeedScroll);
    io.flag(s.drag);
    io.flag(s.full);
    io.in(s.listenT, -1, kMaxTime);
    io.flag(s.toast.on);
    if (s.toast.on) {
        io.text(s.toast.a);
        io.text(s.toast.b);
        io.any(s.toast.color);
        io.any(s.toast.at);
    }
    if (s.scr == Scr::Results) {
        io.in(s.res.acc, 0, 1);
        io.in(s.res.stars, 0, 3);
        io.flag(s.res.newBest);
        for (float& a : s.res.pa) io.in(a, 0, 1);
        for (uint16_t& n : s.res.pc) io.any(n);
        io.any(s.resAt);
    }
    if (io.ok && s.scr == Scr::Play) {
        s.game.lesson = &kCourses[s.ci].lessons[s.li];
        s.game.feed(io);
    }
}

void feedOut()
{
    static std::vector<uint8_t> msg, sent;
    static uint32_t told = 0, at = 0;
    if (!app_feed::wanted()) {
        if (!sent.empty()) msg = sent = std::vector<uint8_t>();
        return;
    }
    const bool newcomer = told != app_feed::session();
    uint32_t id = feedId(), tick = lv_tick_get();
    char kind = kProgressMsg;
    if (newcomer || (S.progressMoved && S.scr != Scr::Play)) {
        const std::string text = prog().serialize();
        msg.clear();
        FeedWriter w{msg};
        w.any(kind);
        w.any(id);
        msg.insert(msg.end(), text.begin(), text.end());
        if (!app_feed::send(kFeedApp, msg.data(), msg.size())) return;   // the queue is full: the next tick
        S.progressMoved = false;
    }
    kind = kStateMsg;
    double t = audioNow();
    int32_t day = clockDay();
    msg.clear();
    FeedWriter w{msg};
    w.any(kind);
    w.any(id);
    w.any(tick);
    w.any(t);
    w.any(S.scroll);
    feed(w, S, day);
    const bool moved = msg.size() != sent.size() ||
                       std::memcmp(msg.data() + kFeedHead, sent.data() + kFeedHead, msg.size() - kFeedHead) != 0;
    if (!moved && !newcomer && tick - at < kFeedMs) return;
    if (!app_feed::send(kFeedApp, msg.data(), msg.size())) return;
    msg.swap(sent);
    at = tick;
    told = app_feed::session();
}

/// app_feed::Receiver, on the computer.
void feedIn(const uint8_t* data, size_t len, uint32_t tick)
{
    if (V.view == View::None) return;
    FeedReader r{data, data + len};
    char kind = 0;
    uint32_t id = 0, theirs = 0;
    r.any(kind);
    r.any(id);
    if (!r.ok) return;
    if (id != feedId()) {
        V.view = View::Other;
        redraw();
        return;
    }
    if (kind == kProgressMsg) {
        prog() = Progress();
        prog().parse(std::string(r.p, r.end).c_str());
        redraw();
        return;
    }
    State s = S;
    double t = 0;
    float scroll = 0;
    int32_t day = -1;
    r.any(theirs);
    r.in(t, -1, kMaxTime);
    r.in(scroll, -kFeedScroll, kFeedScroll);
    if (r.ok) feed(r, s, day);
    if (kind != kStateMsg || !r.ok) return;
    s.toast.at += tick - theirs;
    s.resAt += tick - theirs;
    if (s.scr != S.scr) s.scroll = scroll;
    // In a run only the lanes move, unless chromeHash() says more.
    s.dirty = V.view != View::Shown || s.scr != S.scr || s.scr != Scr::Play;
    S = s;
    V.view = View::Shown;
    V.t = t;
    V.tick = tick;
    V.day = day;
}

/// What this side is may change while REPS is open: a browser twin that locks.
void viewStep()
{
    if (app_feed::following() != (V.view != View::None)) {
        V.view = app_feed::following() ? View::Waiting : View::None;
        V.since = lv_tick_get();
        redraw();
    }
    const bool late = V.view == View::Waiting && lv_tick_elaps(V.since) > kTooOldMs;
    if (late != V.late) redraw();
    V.late = late;
}

void step();

} // namespace

uint32_t feedId()
{
    static const uint32_t id = [] {
        uint32_t h = 2166136261u ^ 1u;   // the 1: the order of the fields
        auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
        for (const Course& c : kCourses)
            for (int i = 0; i < c.n; ++i) {
                const Lesson& l = c.lessons[i];
                for (const char* p = l.name; *p; ++p) mix((uint8_t)*p);
                mix(l.bpm);
                for (int k = 0; k < l.nLanes; ++k) mix(l.lanes[k].pad | (uint32_t)l.lanes[k].steps << 8);
            }
        return h;
    }();
    return id;
}

/* ── public ──────────────────────────────────────────────────────────── */

lv_obj_t* uiCreate(lv_obj_t* parent, const UiHost& host)
{
    S.host = host;
    S.root = lv_obj_create(parent);
    lv_obj_remove_style_all(S.root);
    lv_obj_set_size(S.root, lv_pct(100), lv_pct(100));
    lv_obj_remove_flag(S.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(S.root, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(S.root, onDraw, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(S.root, onTouch, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(S.root, onTouch, LV_EVENT_PRESSING, nullptr);
    lv_obj_add_event_cb(S.root, onTouch, LV_EVENT_RELEASED, nullptr);
    lv_obj_add_event_cb(S.root, onTouch, LV_EVENT_PRESS_LOST, nullptr);
    S.ci = prog().lastCourse();
    S.li = prog().lastLesson();
    go(Scr::Home, 0);
    V = {};
    app_feed::setReceiver(feedIn);
    viewStep();
    return S.root;
}

void uiDestroy()
{
    app_feed::setReceiver(nullptr);
    stopListen();
    S.game.stop();
    S.host.drums->stopTransport();
    S.pushed = Transport{};
    g_padMap.sound.store(false);
    S.root = nullptr;
}

void uiTick()
{
    if (!S.root) return;
    viewStep();
    step();
    if (V.view == View::None) feedOut();
}

namespace {

/// The run: hits judged late, reps scored. False when it is over.
bool gameStep(double t)
{
    Game& G = S.game;
    G.tick(t);
    int reps = G.takePlayedReps();
    if (reps) {
        const int32_t day = today();
        while (reps--) prog().addRep(day);
        saveProgress();
    }
    if (G.done()) {
        finishRun();
        return false;
    }
    pushTransport();
    return true;
}

void step()
{
    const bool ask = app_feed::hostPresent() && !app_feed::wanted();
    if (ask != S.askKey) {
        S.askKey = ask;
        if (S.scr == Scr::Home) {
            if (S.sel >= homeKeys()) S.sel = 0;
            redraw();
        }
    }
    if (V.view == View::Waiting || V.view == View::Other) {
        if (S.dirty) lv_obj_invalidate(S.root);
        S.dirty = false;
        return;
    }
    if (S.scr == Scr::Play) {
        const double t = audioNow();
        if (V.view == View::None && !gameStep(t)) return;
        const uint32_t ch = chromeHash(t);
        if (S.dirty || ch != S.chrome) {
            S.chrome = ch;
            S.dirty = false;
            lv_obj_invalidate(S.root);
            return;
        }
        origin();
        lv_area_t a;
        lv_obj_get_coords(S.root, &a);
        if (S.full) {
            a.y2 = g_oy + I(212);
        } else {
            a.y1 = g_oy + I(26);
            a.y2 = g_oy + I(178);
        }
        lv_obj_invalidate_area(S.root, &a);
        return;
    }

    bool anim = false;
    if (S.scr == Scr::Courses || S.scr == Scr::Lessons) anim = listStep(selCount());
    if (S.toast.on && lv_tick_elaps(S.toast.at) >= 1400) {
        S.toast.on = false;
        anim = true;
    }
    if (S.scr == Scr::Results && lv_tick_elaps(S.resAt) < 1300) anim = true;
    if (S.scr == Scr::Intro && S.listenT >= 0) {
        anim = true;
        if (audioNow() > S.listenT + 16 * 15.0 / lesson().bpm + 0.05) S.listenT = -1;
    }
    if (anim || S.dirty) {
        S.dirty = false;
        lv_obj_invalidate(S.root);
    }
}

} // namespace

void uiPad(int pad, int vel, double t)
{
    (void)vel;
    if (!S.root || pad < 0 || pad >= 16) return;
    S.padFlash[pad] = lv_tick_get() | 1u;
    if (S.scr != Scr::Play || V.view != View::None) return;
    const int l = laneOfPad(pad + 1);
    if (l >= 0 && !S.game.playing()) startRun();
    S.game.hit(l, t);
}

void uiEncoder(int delta)
{
    if (!S.root || S.scr == Scr::Play || V.view != View::None) return;
    const int n = selCount();
    if (!n) return;
    if (S.scr == Scr::Courses || S.scr == Scr::Lessons) S.sel = std::clamp(S.sel + delta, 0, n - 1);
    else S.sel = ((S.sel + delta) % n + n) % n;
    redraw();
}

void uiClick()
{
    if (!S.root || V.view != View::None) return;
    if (S.scr == Scr::Play) {
        uiBack();
        return;
    }
    menuOk();
}

bool uiBack()
{
    if (!S.root) return false;
    if (V.view != View::None) return true;
    switch (S.scr) {
        case Scr::Home:
            if (S.host.leave) S.host.leave();
            return true;
        case Scr::Courses: go(Scr::Home, 0); return true;
        case Scr::Lessons:
            S.scroll = S.scrollT = (float)(S.ci * kRowStep);
            go(Scr::Courses, S.ci);
            return true;
        case Scr::Intro:
            stopListen();
            S.scroll = S.scrollT = (float)std::max(0, S.li * kRowStep - 80);
            go(Scr::Lessons, S.li);
            return true;
        case Scr::Results: go(Scr::Lessons, S.li); return true;
        case Scr::Play:
            if (S.full) {
                S.full = false;
                redraw();
            } else {
                leavePlay();
            }
            return true;
        case Scr::Count: break;
    }
    return false;
}

uint32_t uiPadColor(int pad)
{
    if (!S.root || pad < 0 || pad >= 16) return 0;
    if (S.scr != Scr::Intro && S.scr != Scr::Play && S.scr != Scr::Results) return 0;
    const int l = laneOfPad(pad + 1);
    if (l < 0) return 0;
    const uint32_t col = voiceColor(lesson().lanes[l].voice);
    if (S.padFlash[pad] && lv_tick_elaps(S.padFlash[pad]) < 90) return col;
    float v = 0.12f;
    const Game& G = S.game;
    if (S.scr == Scr::Play && G.playing()) {
        const double t = audioNow();
        const int r0 = G.tempo.repAt(t);
        const Lane& ln = lesson().lanes[l];
        for (int r = std::max(r0, 0); r <= r0 + 1; ++r)
            for (int s = 0; s < kSteps; ++s) {
                if (!ln.hit(s) || G.judged(r, l, s) != Q::None) continue;
                const double d = G.tempo.noteT(r, s) - t;
                if (d > -0.05 && d < 0.5) v = std::max(v, (float)(1 - std::max(0.0, d) / 0.5) * 0.8f);
            }
    }
    return scaleColor(col, v);
}

} // namespace reps
