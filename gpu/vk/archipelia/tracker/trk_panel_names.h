// Archipelia: the names the game's own panel header shows for its three pages (Key Items, or ??? while that page is locked;
// translated in other languages), read by the host from the game's text panes (host/archipelia/ap_panel_names.c) and handed over
// in HOS_OPT_AP_PANEL's values (gpu/vk/vk_api.h). docs/archipelia/tracker.md, Placement
#pragma once
#include <string>

namespace ap::trk {
/// the header's name of a tab: 0 Key Items, 1 Threads of Time, 2 Map as the game shows them now (the English ones until the
/// host gave any), 3 "Tracker". Any thread
std::string panel_name(int tab);
/// the host's option_set value of a name's chunk (HOS_OPT_AP_PANEL with bit 30 set): the game's thread
void panel_name_put(int value);
}
