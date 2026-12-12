// Archipelia: the game's pause panel as the host names it (HOS_OPT_AP_PANEL, gpu/vk/vk_api.h): which of its pages runs, for the
// menu to open the Tracker beside them (docs/archipelia/tracker.md, Placement)
#pragma once

namespace mkwvk::ui { struct Ctx; }   // (vk_ui.h: kept out of this header, which the unit tests build without the UI)

namespace ap::trk {
enum PanelPage { kPanelNone = -1, kPanelKeyItems = 0, kPanelThreads = 1, kPanelMap = 2 };
void panel_set(int value);                 // the host's option_set: the page + 1, each frame it runs (any thread)
int panel_page();                          // the page that ran within the last 250 ms, else kPanelNone
/// L or R pressed in the game's panel: true when it is the step to the Tracker (R on the Map, L on Key Items: the Tracker is
/// the page after the Map and before Key Items, as the game's own pages go round)
bool panel_opens(bool l, bool r);
/// 0 to 1: how much of the game's panel header shows its page strip as the panel fades in (120 ms after its first frame, 180 ms
/// long) and out (60 ms after its last, 150 ms long): as vk_menu.cpp draw_game_tab does for the options' header
float panel_fade();
/// our header over the game's panel header while the Tracker is shut: the four names of kTabNames, the running page chosen, so the
/// Tracker is seen as the page after the Map. In k's pixels, the game's grid (vk_menu.cpp draw_panel_header); trk_panel_draw.cpp
void panel_header_draw(mkwvk::ui::Ctx& k);
void panel_note(bool open);                // the menu's tick: a log line when the Tracker opened or closed, with the panel's page
}
