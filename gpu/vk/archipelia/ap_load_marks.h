// Archipelia: the game's own Load list in a run, its entries marked over the game's picture (I-78). The host says, each frame
// the list runs, where each entry is and what its save is to the run (host/archipelia/ap_loadlist.c, vk_api.h
// HOS_OPT_AP_LOAD_*): an entry refused (another seed's save, or one made outside any run) is drawn grey with the logo and
// its red sign at its top right, as a refused save card (ap_save_card.h); an entry of the run's seed gets the logo alone.
// The game cannot load a refused entry: the host takes A away on it (host/archipelia/ap_loadpad.c).
#pragma once
#include "../game_grid.h"
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
/// vk_menu.cpp menu_option_set: HOS_OPT_AP_LOAD_X + field, the host's value (any thread)
void load_marks_set(int field, int value);
/// the list ran within the last 150 ms and one of its entries is marked: the overlay must draw this frame
bool load_marks_showing();
/// the marks, in the window's pixels, on the game's 3840 x 2160 grid `g` (vk_menu.cpp menu_grid); with the menu shut
void load_marks_draw(ui::Ctx& c, const ::mkwvk::game_grid::Place& g);
}  // namespace ap
