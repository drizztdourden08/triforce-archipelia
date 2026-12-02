// Archipelia: the detail panel at the right of the page (docs/archipelia/tab-design.md 5.3) drawn in a box
#pragma once
#include "ap_screens.h"
namespace ap {
/// The panel's box over x0..x1, y0..y1 (pixels): its title, then its lines; what does not fit is clipped (a console keeps its newest)
void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1);
}
