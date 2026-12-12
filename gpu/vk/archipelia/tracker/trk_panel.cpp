// Archipelia: the game's pause panel as the host names it (see trk_panel.h)
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include "../ap_log.h"
#include "trk_panel.h"
#include "trk_panel_names.h"
#include "trk_types.h"

namespace ap::trk {
namespace {
constexpr int64_t kLeaveMost = 3000;     // (ms: the panel stepped two pages at most)
constexpr int64_t kFresh = 250;          // (ms: as the menu's game_options_shown)
constexpr int64_t kRuns = 150;           // (ms: the panel's frame and the pause screens, told every frame they run)
constexpr int64_t kBackSaid = 300;       // (ms: the host reads it at each read of the pad)
constexpr uint32_t kMissed = 4;          // (the game's frames without the panel before the time counts: panel_frame)
std::atomic<int> g_page{kPanelNone};
std::atomic<int64_t> g_open_ask{0}, g_goto_at{0};   // (HOS_OPT_AP_GOTO: when the host asked the Tracker open; when it was left)
std::atomic<int> g_goto{kPanelNone};                 // (and the page it is left toward)
std::atomic<int64_t> g_seen{0};              // (the last frame a page ran)
std::atomic<int64_t> g_fseen{0}, g_since{0};   // (the last frame the panel's frame screen ran, and the first of this run of frames)
std::atomic<int64_t> g_paused{0};            // (paused_set)
std::atomic<int64_t> g_hud{0};               // (hud_up_set: 0 the HUD is down)
std::atomic<uint32_t> g_frame{0}, g_seen_frame{0}, g_fseen_frame{0}, g_paused_frame{0}, g_hud_frame{0};   // (the game's frames shown, and the one each was last told before)
std::atomic<int64_t> g_turned{0};            // (panel_turned)
std::atomic<int64_t> g_back{0};              // (panel_back)
std::atomic<bool> g_open{false};             // (the Tracker is open, as the menu's tick last saw it)

/// ms the game has gone on without the panel since it last ran at `seen`: 0 while the game itself is the one that waits
int64_t gone(int64_t t, int64_t seen, const std::atomic<uint32_t>& at_frame) {
    return g_frame.load(std::memory_order_relaxed) - at_frame.load(std::memory_order_relaxed) <= kMissed ? 0 : t - seen;
}
}

void panel_frame() { g_frame.fetch_add(1, std::memory_order_relaxed); }

void panel_set(int value) {
    if (value & 0x40000000) return panel_name_put(value);   // (a chunk of a header name, not the page: host/archipelia/ap_panel_names.c)
    const int64_t t = value ? now_ms() : 0, fbefore = g_fseen.load(std::memory_order_relaxed);
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    const bool fresh = t && (!fbefore || gone(t, fbefore, g_fseen_frame) >= kFresh);   // (a new run: the panel just came)
    if (fresh) g_since.store(t, std::memory_order_relaxed), g_turned.store(0, std::memory_order_relaxed);
    g_fseen_frame.store(frame, std::memory_order_relaxed), g_fseen.store(t, std::memory_order_relaxed);
    if (value && !(value & 3)) return;   // (the frame alone, between two pages: the page as it was)
    const int page = (value & 3) ? (value & 3) - 1 : kPanelNone, last = g_page.exchange(page, std::memory_order_relaxed);
    if (t && !fresh && page != last && !g_open.load(std::memory_order_relaxed)) g_turned.store(t, std::memory_order_relaxed);   // (under the Tracker the plate is the Tracker's)
    g_seen_frame.store(frame, std::memory_order_relaxed), g_seen.store(t, std::memory_order_relaxed);
}

int panel_page() {
    const int64_t t = g_seen.load(std::memory_order_relaxed);
    return t && gone(now_ms(), t, g_seen_frame) < kFresh ? g_page.load(std::memory_order_relaxed) : kPanelNone;
}

bool panel_runs() {
    const int64_t t = g_fseen.load(std::memory_order_relaxed);
    return t && gone(now_ms(), t, g_fseen_frame) < kRuns;
}

void paused_set() { g_paused_frame.store(g_frame.load(std::memory_order_relaxed), std::memory_order_relaxed), g_paused.store(now_ms(), std::memory_order_relaxed); }

bool paused() {
    const int64_t t = g_paused.load(std::memory_order_relaxed);
    return t && gone(now_ms(), t, g_paused_frame) < kRuns;
}

void hud_up_set(bool up) { g_hud_frame.store(g_frame.load(std::memory_order_relaxed), std::memory_order_relaxed), g_hud.store(up ? now_ms() : 0, std::memory_order_relaxed); }

bool hud_up() {
    const int64_t t = g_hud.load(std::memory_order_relaxed);
    return t && gone(now_ms(), t, g_hud_frame) < kRuns;
}

PanelFade fade_of(int64_t run_ms, int64_t gone_ms) {
    const float out = 1 - std::clamp((float)(gone_ms - 60) / 150.0f, 0.0f, 1.0f);
    return {std::clamp((float)run_ms / 35.0f, 0.0f, 1.0f) * out, std::clamp((float)(run_ms - 30) / 200.0f, 0.0f, 1.0f) * out};
}

PanelFade panel_fade() {
    const int64_t t = now_ms(), seen = g_fseen.load(std::memory_order_relaxed), since = g_since.load(std::memory_order_relaxed);
    return seen ? fade_of(t - since, gone(t, seen, g_fseen_frame)) : PanelFade{0, 0};
}

int64_t panel_turned() { return g_turned.load(std::memory_order_relaxed); }

void panel_open_ask() { g_open_ask.store(now_ms(), std::memory_order_relaxed); }

bool panel_open_take() {
    const int64_t t = g_open_ask.exchange(0, std::memory_order_relaxed);
    return t && now_ms() - t < 1000;
}

void panel_back() { g_back.store(now_ms(), std::memory_order_relaxed); }

bool panel_backed() {
    const int64_t t = g_back.load(std::memory_order_relaxed);
    return t && now_ms() - t < kBackSaid;
}

void panel_goto(int page) {
    const int64_t t = now_ms();
    g_goto_at.store(t, std::memory_order_relaxed), g_goto.store(page, std::memory_order_relaxed), g_turned.store(t, std::memory_order_relaxed);
}

void panel_turn() { g_turned.store(now_ms(), std::memory_order_relaxed); }

int panel_leaving() {
    const int to = g_goto.load(std::memory_order_relaxed);
    if (to == kPanelNone) return to;
    const int at = panel_page();
    if (at != to && at != kPanelNone && now_ms() - g_goto_at.load(std::memory_order_relaxed) < kLeaveMost) return to;
    g_goto.store(kPanelNone, std::memory_order_relaxed);
    return kPanelNone;
}

bool panel_opens(bool l, bool r) {
    const int p = panel_page();
    return (r && p == kPanelMap) || (l && p == kPanelKeyItems);
}

void panel_note(bool open) {
    static bool was = false;   // (the menu's tick alone calls it)
    if (open == was) return;
    was = open;
    g_open.store(open, std::memory_order_relaxed);
    if (open) g_turned.store(now_ms(), std::memory_order_relaxed);   // (left: timed by panel_goto or panel_turn, so the plate does not fade twice)
    const int p = panel_page();
    log(std::string("the Tracker ") + (open ? "opened" : "closed") + " (the game's panel: " +
        (p == kPanelKeyItems ? "Key Items" : p == kPanelThreads ? "Threads of Time" : p == kPanelMap ? "Map" : "shut") + ")");
}
}
