// Archipelia: the detail panel at the right of the page (docs/archipelia/tab-design.md 5.3) drawn in a box
#pragma once
#include "ap_screens.h"
namespace ap {
/// The height a panel line takes at this text width (its wrapped lines counted, the gap after it): what panel_draw advances by; the
/// Randomizer page measures its help with it too
float panel_line_height(ui::Ctx& c, const PanelLine& l, float text_w, bool first);
/// The panel's box over x0..x1, y0..y1 (pixels): its title, then its lines; what does not fit is clipped (a console keeps its newest).
/// A line is drawn whole or not at all; p.scroll lines are skipped from the top. most: gets the furthest scroll that still fills the panel
void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1, int* most = nullptr);
}
