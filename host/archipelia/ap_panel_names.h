/* Archipelia: the names the game's pause panel shows over its three pages (Key Items or ??? while locked, Threads of Time, Map; the
   game's language), read from the panel's text panes for our four-tab header (gpu/vk/archipelia/tracker/trk_panel_names.h) */
#pragma once
#include <stdint.h>

/* the panel's frame screen (vtable 0x84c08aa0) each time it updates: `screen` is any menu screen, it acts only for that one. The
   names are read twice a second, a changed one is sent to the renderer through HOS_OPT_AP_PANEL's name chunks (gpu/vk/vk_api.h) */
void ap_panel_names_tick(uint64_t screen);
