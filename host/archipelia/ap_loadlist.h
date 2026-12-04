/* Archipelia: the game's Load list in a run (I-78; docs/archipelia/design.md, "Save files and rooms"). In a run (a room
   joined, or a seed's mod on) each entry whose save was not written in the run's seed is refused: the renderer draws it
   grey with the logo and its red sign (gpu/vk/archipelia/ap_load_marks.h), an entry of the run's seed gets the logo, and
   the game never sees A pressed on a refused one (ap_loadpad.c). The host's slot gate (ap_slotgate.h) stays the guarantee.

   Each frame the list runs (host/oot_menu.c, through hos_archipelia_menu_tick): which save each place shows
   (ap_loadorder.h, from the saves' captions, read again each time the list opens), what it is to the run (the slots
   file's seeds and the run's seed), where it is (ap_loadscreen.h), all told to the renderer (vk_api.h HOS_OPT_AP_LOAD_*). */
#pragma once
#include <stdint.h>

void ap_loadlist_tick(uint64_t screen);   /* each menu screen's update, the game's threads: the Load list's only */
/* the game's cursor is on a refused entry of the Load list now (seen within the last 100 ms): 1, and its slot (any thread) */
int ap_loadlist_refused_focus(int *slot);
