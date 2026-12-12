/* Archipelia: is the game's own HUD up? (docs/archipelia/tracker.md, On-screen overlay; ap_hudshown.c) */
#pragma once
#include <stdint.h>
void ap_hudshown_screen(uint64_t screen, uint64_t vtable);   /* each screen's update, just run (host/hos_wide_ui.c hos_gameplay_hud_screen) */
