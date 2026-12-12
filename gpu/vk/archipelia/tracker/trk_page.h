// Archipelia: the Tracker page (docs/archipelia/tracker.md, UI). Our overlay over the game's pause panel (Key Items, Threads
// of Time, Map): the menu opens it from the panel (R on Map, L on Key Items) and closes it on Back or a step back to the panel
#pragma once
#include "../ap_page.h"

namespace ap::trk {
struct PageInput {
    Input in;                    // as the Archipelia page's: press (vk_menu.cpp's keys), the pointer, the wheel, the stick
    bool filter = false;         // Y (or F): the next filter
    bool group = false;          // X (or G): the next grouping
};
void page_open();                         // the panel's Tracker chosen: the cursor at the top
bool page_tick(const PageInput& in);      // true when something changed (redraw)
bool page_leave();                        // the last tick asked to go back to the game's panel (a click on one of its tabs)
bool page_live();                         // the store changed since the page last drew: the menu redraws
void page_draw(ui::Ctx& c);
}
