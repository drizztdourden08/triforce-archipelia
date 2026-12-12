// Archipelia: the game's pause panel as the host names it (see trk_panel.h)
#include <atomic>
#include <cstdint>
#include <string>
#include "../ap_log.h"
#include "trk_panel.h"
#include "trk_types.h"

namespace ap::trk {
namespace {
constexpr int64_t kFresh = 250;          // (ms: as the menu's game_options_shown)
std::atomic<int> g_page{kPanelNone};
std::atomic<int64_t> g_seen{0};
}

void panel_set(int value) {
    g_page.store(value >= 1 && value <= 3 ? value - 1 : kPanelNone, std::memory_order_relaxed);
    g_seen.store(value ? now_ms() : 0, std::memory_order_relaxed);
}

int panel_page() {
    const int64_t t = g_seen.load(std::memory_order_relaxed);
    return t && now_ms() - t < kFresh ? g_page.load(std::memory_order_relaxed) : kPanelNone;
}

bool panel_opens(bool l, bool r) {
    const int p = panel_page();
    return (r && p == kPanelMap) || (l && p == kPanelKeyItems);
}

void panel_note(bool open) {
    static bool was = false;   // (the menu's tick alone calls it)
    if (open == was) return;
    was = open;
    const int p = panel_page();
    log(std::string("the Tracker ") + (open ? "opened" : "closed") + " (the game's panel: " +
        (p == kPanelKeyItems ? "Key Items" : p == kPanelThreads ? "Threads of Time" : p == kPanelMap ? "Map" : "shut") + ")");
}
}
