// Archipelia: the Tracker page (docs/archipelia/tracker.md, UI). Our overlay over the game's pause panel (Key Items, Threads
// of Time, Map): the menu opens it from the panel (R on Map, L on Key Items) and closes it on Back or a step back to the panel
#pragma once
#include "../ap_page.h"

namespace ap::trk {
struct PageInput {
    Input in;                    // as the Archipelia page's: press (vk_menu.cpp's keys), the pointer, the wheel, the stick
    bool filter = false;         // Y (or F): the next filter
    bool group = false;          // X (or G): the next grouping
    bool click = false;          // the mouse's left button pressed this tick (at in.mx, in.my)
    bool options = false;        // R3 (the right stick's click) or O: the cursor goes to the options in the left column, or back from them
    bool buy = false;            // Minus or H: buy a hint for the check under the cursor (trk_page_buy.cpp; asks first, a second press buys)
    bool reveal = false;         // L3 (the left stick's click) or I, held: the items under the checks show (trk_items_shown.h)
};
void page_open();                         // the panel's Tracker chosen: the cursor at the top
bool page_tick(const PageInput& in);      // true when something changed (redraw)
bool page_back_taken();                    // the last tick's Back went to the options, not out of the page
int page_leave_to();                    // the game's page (0 Key Items, 1 Threads of Time, 2 Map) that click was on
bool page_leave();                        // the last tick asked to go back to the game's panel (a click on one of its tabs)
void header_draw(ui::Ctx& c);             // the header (the menu draws it on its header layer)
void page_draw(ui::Ctx& c);               // the rest
}
