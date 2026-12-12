/* Archipelia: the game's pause panel stepped to the page the Tracker was left toward (ap_panelstep.c) */
#pragma once
#include <stdint.h>

void hos_archipelia_panel_page(int page, int64_t now);   /* each frame a page of the panel runs: 0 Key Items, 1 Threads of Time, 2 Map */
void hos_archipelia_panel_pad(uint64_t *buttons);        /* each read of the pad, after the Tracker's: the L or R toward the page */
