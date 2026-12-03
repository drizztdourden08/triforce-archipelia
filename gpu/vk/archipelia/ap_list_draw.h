// Archipelia: the Join step's lobby list drawn in its own box under the rows (docs/archipelia/tab-design.md 5.4): every lobby found
#pragma once
#include "ap_screens.h"
namespace ap {
/// The box over x0..x1, y0..y1 (pixels): the title "Lobbies", the Refresh icon at its top right, a plate per lobby (the picked one
/// marked, the cursor's lit while the list has the cursor); with no lobby, s.list_lines say why inside it. Keeps s.list_rects, s.refresh_rect
void list_draw(ui::Ctx& c, State& s, float x0, float y0, float x1, float y1);
}
