// Archipelia: the detail panel at the right of the page (docs/archipelia/tab-design.md 5.3) drawn in a box
#pragma once
#include "ap_screens.h"
namespace ap {
/// How far a panel scrolls (layout units): `max` the furthest (0: all of it fits), `page` the visible height of its lines
struct PanelScroll {
    float max = 0, page = 0;
};
/// The height a panel line takes at this text width (its wrapped lines counted, the gap after it): what panel_draw advances by; the
/// Randomizer page measures its help with it too. first: the first line of the panel (a heading gets no air above it there)
float panel_line_height(ui::Ctx& c, const PanelLine& l, float text_w, bool first);
/// The panel's box over x0..x1, y0..y1 (pixels): its title, then its lines scrolled p.scroll units, clipped to the box so a line may be
/// cut at an edge; a scroll bar at the box's right when they are taller than it (a console keeps its newest instead and has none).
/// out: how far it scrolls, for the page's input and its footer hint
void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1, PanelScroll* out = nullptr);
}
