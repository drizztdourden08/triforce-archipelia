// Archipelia: the dark column behind our two pages (the Randomizer and Archipelia tabs), drawn by the menu (vk_menu.cpp draw_menu)
#pragma once
#include "ap_layout.h"
namespace ap {
/// The column under the page's bounds (page_bounds back0..back1). Over play: the System screens' column there, its soft edges
/// inside. Over the game's own Options screen (c.over_game): the game draws its list's column, its list's slider and its caption
/// plate under our page, wider than back0..back1; the column is drawn whole and wide enough that its opaque middle covers all of
/// them, so none of the game's screen shows beside or through our page
void backdrop_draw(ui::Ctx& c);
}
