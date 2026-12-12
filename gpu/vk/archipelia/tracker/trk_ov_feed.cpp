// Archipelia: the host's feed for the on-screen tracker (see trk_ov_feed.h, gpu/vk/vk_api.h HOS_OPT_AP_HUD_*)
#include <atomic>
#include <cstdint>
#include "../../vk_api.h"
#include "../../vk_menu.h"
#include "trk_ov.h"
#include "trk_ov_feed.h"
#include "trk_ov_settings.h"
#include "trk_panel.h"
#include "trk_store.h"
#include "trk_types.h"

namespace ap::trk::ov {
namespace {
constexpr int64_t kFreshMs = 1500;
std::atomic<int> g_state{0}, g_rupees{-1}, g_time{-1}, g_maps{0};
std::atomic<int64_t> g_seen{0};
}

void feed_set(int id, int value) {
    if (id == HOS_OPT_AP_HUD_STATE) g_state.store(value, std::memory_order_relaxed), g_seen.store(value ? now_ms() : 0, std::memory_order_relaxed);
    else if (id == HOS_OPT_AP_HUD_RUPEES) g_rupees.store(value, std::memory_order_relaxed);
    else if (id == HOS_OPT_AP_HUD_TIME) g_time.store(value, std::memory_order_relaxed);
    else if (id == HOS_OPT_AP_HUD_MAPS) g_maps.store(value, std::memory_order_relaxed);
}

Feed feed() {
    Feed f;
    const int64_t seen = g_seen.load(std::memory_order_relaxed), state = g_state.load(std::memory_order_relaxed);
    f.play = seen && now_ms() - seen < kFreshMs && (state & 1);
    f.hidden = (state & 2) != 0;
    f.rupees = g_rupees.load(std::memory_order_relaxed);
    f.game_minutes = g_time.load(std::memory_order_relaxed);
    f.maps = g_maps.load(std::memory_order_relaxed);
    return f;
}

int wanted() { return any_on() ? 1 : 0; }

bool seed_ask() {
    static bool asked = false;   // (the menu's tick alone calls it)
    if (!any_on() || store().source() != Source::None) return asked = false;
    if (asked || !feed().play) return false;
    return asked = true;
}

bool showing() {   // (nothing on: one check. Else a save in play, the HUD up, by its toggle and by the game, and no pause menu, panel, list or menu of ours over the game)
    if (!any_on()) return false;
    const Feed f = feed();
    return f.play && !f.hidden && hud_up() && panel_page() == kPanelNone && !panel_runs() && !paused() && !::mkwvk::menu_is_open();
}
}
