// Archipelia: the on-screen tracker, the part the menu and the renderer call (docs/archipelia/tracker.md, On-screen
// overlay): the host's feed, whether it has anything to draw, and drawing it on the game's HUD grid
#pragma once
#include "../../game_grid.h"
#include "../../vk_ui.h"
#include "trk_ov_feed.h"

namespace ap::trk::ov {
namespace ui = ::mkwvk::ui;
using EdgedText = void (*)(ui::Ctx&, ImFont*, float, ImVec2, ImU32, const char*);   // vk_menu.cpp's, the HUD's soft dark edge

/// the HUD's settings as vk_menu.cpp has them, and what only it can reach
struct Hud {
    ::mkwvk::game_grid::Place grid;   // menu_grid: the game's 3840 x 2160 grid in the window
    bool screen_edges = false;        // HUD position: Screen edges (else Middle)
    bool custom = false;              // HUD placement: Custom (the groups' own places)
    int minimap_x = 0, minimap_y = 0, minimap_scale = 100;   // its Custom place, as the rows hold it (hundredths)
    int buttons_x = 0, buttons_y = 0, buttons_scale = 100;   // the buttons' and the item box's, the same way
    bool plate = false;               // the room's plate (ap_badge) is shown at the bottom left
    EdgedText edged = nullptr;
};

void feed_set(int id, int value);   // vk_menu.cpp menu_option_set: HOS_OPT_AP_HUD_STATE .. HOS_OPT_AP_HUD_MAPS (any thread)
bool showing();                     // a category is on, a save is in play and the HUD is not hidden: draw this frame
void draw(ui::Ctx& c, const Hud& hud);
}
