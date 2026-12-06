// Archipelia: the small plate at the title and on its save list while a room is joined: "Connected: <room> as <slot>";
// and, in red, "This save is not this room's ..." for as long as a save of another seed is played (I-94)
// (ap_notice.cpp shows it with the toasts, over the menu and the game)
#pragma once
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
bool badge_showing();          // a room is joined and no save is being played (the title, its save list), or a foreign save is
void badge_draw(ui::Ctx& c);   // at the bottom left
}  // namespace ap
