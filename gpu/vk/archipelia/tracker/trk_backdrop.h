// Archipelia: the Tracker page's background: the pause panel's own (the Key Items page's), black beyond it
#pragma once
#include "../ap_layout.h"

namespace ap::trk {
/// The whole window, opaque, over the game's page: the picture (MenuOpenBg_00 left half, mirrored for the right, 4080 x 2160 units
/// centred) on black. c is the menu's column; x0, y0, x1, y1 the window's edges in its pixels (menu_map.back_x/back_y of 0 and the
/// window's size), as the part of the window outside the game's 16:9 grid is covered too. Without the texture: the options' column
void backdrop_draw(ui::Ctx& c, float x0, float y0, float x1, float y1);
}
