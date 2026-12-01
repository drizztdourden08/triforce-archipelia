// Archipelia: the in-game Randomizer tab's page (docs/archipelia/randomizer-page.md); the entry points are the Archipelia page's
#pragma once
#include "../ap_page.h"
#include "rando_view.h"
namespace ap::rando {
void page_set_view(view::View* v);        // once: the service (or the stub); not owned
void page_open();                   // tab chosen: the sidebar, the first entry
bool page_tick(const Input& in);    // true when something changed (redraw); Input as the Archipelia page's
void page_draw(ui::Ctx& c);
void backdrop(const ui::Ctx& c, float* x0, float* x1);   // the dark column behind the page (pixels): the page's content is laid out inside it (rando_layout.cpp)
bool page_text_wanted();            // a string is being typed (ORed into menu_text_wanted())
bool page_back_taken();             // the last tick used Back itself (settings to sidebar, a typed string dropped): the menu must not leave
}
