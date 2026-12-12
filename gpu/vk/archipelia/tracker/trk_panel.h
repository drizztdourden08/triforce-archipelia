// Archipelia: the game's pause panel as the host names it (HOS_OPT_AP_PANEL, gpu/vk/vk_api.h): which of its pages runs, for the
// menu to open the Tracker beside them (docs/archipelia/tracker.md, Placement)
#pragma once
#include <cstdint>

namespace mkwvk::ui { struct Ctx; }   // (vk_ui.h: kept out of this header, which the unit tests build without the UI)

namespace ap::trk {
enum PanelPage { kPanelNone = -1, kPanelKeyItems = 0, kPanelThreads = 1, kPanelMap = 2 };
void panel_set(int value);                 // the host's option_set: the page + 1, each frame it runs (any thread)
int panel_page();                          // the page that ran within the last 250 ms, else kPanelNone
/// a frame of the game shown (the menu's tick). The panel counts as gone by time only once the game has shown a few frames without
/// it: in a hitch no frame comes, the panel is still in the picture, and so is all that goes by it here
void panel_frame();
/// L or R pressed in the game's panel: true when it is the step to the Tracker (R on the Map, L on Key Items: the Tracker is
/// the page after the Map and before Key Items, as the game's own pages go round)
bool panel_opens(bool l, bool r);
/// 0 to 1: how much of the game's panel header shows its page strip as the panel fades in (120 ms after its first frame, 180 ms
/// long) and out (60 ms after its last, 150 ms long): as vk_menu.cpp draw_game_tab does for the options' header
float panel_fade();
/// now_ms() when the header's chosen name last changed (a page of the panel to the next, the Tracker opened, left or closed), 0
/// since the panel came: what the chosen plate's fade is timed from (trk_draw_tabs.cpp), however late the next frame is drawn
int64_t panel_turned();
/// HOS_OPT_AP_GOTO: the host's click on the Tracker's name asks the menu to open it from the page that runs (any thread); the menu
/// takes it once, within a second of the ask
void panel_open_ask();
bool panel_open_take();
/// The Tracker left toward a game page (0 Key Items, 1 Threads of Time, 2 Map): it stays up while the host steps the panel there
/// (host/archipelia/ap_panelstep.c), so the pages between are not seen. panel_leaving: the page waited for, kPanelNone once the
/// panel shows it (or after 3 s: the panel as it is then)
void panel_goto(int page);
int panel_leaving();
/// our header over the game's panel header while the Tracker is shut: the four names of kTabNames, the running page chosen, so the
/// Tracker is seen as the page after the Map. In k's pixels, the game's grid (vk_menu.cpp draw_panel_header); trk_panel_draw.cpp
void panel_header_draw(mkwvk::ui::Ctx& k);
/// the Tracker left with Back: said to the host for a moment (HOS_OPT_AP_PANEL's bit 3), which gives the game its Back
void panel_back();
bool panel_backed();
void panel_note(bool open);                // the menu's tick: a log line when the Tracker opened or closed, with the panel's page
}
