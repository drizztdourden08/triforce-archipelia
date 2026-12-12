// Archipelia: the game's pause panel as the host names it (HOS_OPT_AP_PANEL, gpu/vk/vk_api.h): which of its pages runs, for the
// menu to open the Tracker beside them (docs/archipelia/tracker.md, Placement)
#pragma once

namespace ap::trk {
enum PanelPage { kPanelNone = -1, kPanelKeyItems = 0, kPanelThreads = 1, kPanelMap = 2 };
void panel_set(int value);                 // the host's option_set: the page + 1, each frame it runs (any thread)
int panel_page();                          // the page that ran within the last 250 ms, else kPanelNone
/// L or R pressed in the game's panel: true when it is the step to the Tracker (R on the Map, L on Key Items: the Tracker is
/// the page after the Map and before Key Items, as the game's own pages go round)
bool panel_opens(bool l, bool r);
void panel_note(bool open);                // the menu's tick: a log line when the Tracker opened or closed, with the panel's page
}
