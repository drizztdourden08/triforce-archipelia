// Archipelia: the Tracker page's background (trk_backdrop.h)
#include "trk_backdrop.h"
#include "../ap_backdrop.h"

namespace ap::trk {
void backdrop_draw(ui::Ctx& c, float x0, float y0, float x1, float y1) {
    const ui::Art* t = ui::skin("panel_bg");
    if (!t) return ap::backdrop_draw(c);
    c.d->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), ui::rgba(0, 0, 0));
    const ImVec2 top = ui::at(c, 0, 1080), left = ui::at(c, -2040, -1080), right = ui::at(c, 2040, -1080);
    ui::image(c, t, ImVec2(left.x, top.y), ImVec2(top.x, left.y));
    ui::image(c, t, ImVec2(top.x, top.y), ImVec2(right.x, right.y), IM_COL32_WHITE, true);
}
}
