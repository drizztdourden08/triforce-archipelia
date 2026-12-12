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
constexpr int64_t kBackSaid = 300;       // (ms: the host reads it at each read of the pad)
constexpr uint32_t kMissed = 4;          // (the game's frames without the panel before the time counts: panel_frame)
std::atomic<int> g_page{kPanelNone};
std::atomic<int64_t> g_open_ask{0}, g_goto_at{0};   // (HOS_OPT_AP_GOTO: when the host asked the Tracker open; when it was left)
std::atomic<int> g_goto{kPanelNone};                 // (and the page it is left toward)
std::atomic<int64_t> g_seen{0}, g_since{0};   // (the last frame the panel ran, and the first of this run of frames)
std::atomic<uint32_t> g_frame{0}, g_seen_frame{0};   // (the game's frames shown, and the one the panel last ran before)
std::atomic<int64_t> g_turned{0};            // (panel_turned)
std::atomic<int64_t> g_back{0};              // (panel_back)
std::atomic<bool> g_open{false};             // (the Tracker is open, as the menu's tick last saw it)

/// ms the game has gone on without the panel since it last ran at `seen`: 0 while the game itself is the one that waits
int64_t gone(int64_t t, int64_t seen) {
    return g_frame.load(std::memory_order_relaxed) - g_seen_frame.load(std::memory_order_relaxed) <= kMissed ? 0 : t - seen;
}
}

void panel_frame() { g_frame.fetch_add(1, std::memory_order_relaxed); }

void panel_set(int value) {
    if (value & 0x40000000) return panel_name_put(value);   // (a chunk of a header name, not the page: host/archipelia/ap_panel_names.c)
    const int page = value >= 1 && value <= 3 ? value - 1 : kPanelNone, last = g_page.exchange(page, std::memory_order_relaxed);
    const int64_t t = value ? now_ms() : 0, before = g_seen.load(std::memory_order_relaxed);
    if (t && (!before || gone(t, before) >= kFresh)) g_since.store(t, std::memory_order_relaxed), g_turned.store(0, std::memory_order_relaxed);   // (a new run: the panel just came)
    else if (t && page != last && !g_open.load(std::memory_order_relaxed)) g_turned.store(t, std::memory_order_relaxed);   // (under the Tracker the plate is the Tracker's)
    g_seen_frame.store(g_frame.load(std::memory_order_relaxed), std::memory_order_relaxed), g_seen.store(t, std::memory_order_relaxed);
}

int panel_page() {
    const int64_t t = g_seen.load(std::memory_order_relaxed);
    return t && gone(now_ms(), t) < kFresh ? g_page.load(std::memory_order_relaxed) : kPanelNone;
}

float panel_fade() {
    const int64_t t = now_ms(), seen = g_seen.load(std::memory_order_relaxed), since = g_since.load(std::memory_order_relaxed);
    if (!seen) return 0;
    const float in = std::clamp((float)(t - since - 120) / 180.0f, 0.0f, 1.0f), out = 1 - std::clamp((float)(gone(t, seen) - 60) / 150.0f, 0.0f, 1.0f);
    return in * out;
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
    if (open) g_turned.store(now_ms(), std::memory_order_relaxed);   // (left: timed by panel_goto, so the plate does not fade twice)
    const int p = panel_page();
    log(std::string("the Tracker ") + (open ? "opened" : "closed") + " (the game's panel: " +
        (p == kPanelKeyItems ? "Key Items" : p == kPanelThreads ? "Threads of Time" : p == kPanelMap ? "Map" : "shut") + ")");
}
}
