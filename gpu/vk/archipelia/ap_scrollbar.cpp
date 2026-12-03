// Archipelia: the shared scroll bar (ap_scrollbar.h), moved out of the Randomizer page's drawing
#include <algorithm>
#include "ap_scrollbar.h"

namespace ap {
void scrollbar_draw(ui::Ctx& c, float x0, float x1, float top, float bottom, float before, float shown, float total) {
    if (total <= shown || total <= 0) return;
    const float r = (x1 - x0) * 0.5f, th = std::max(ui::lu(c, space::kScrollThumbMin), (bottom - top) * shown / total);
    const float ty = top + ((bottom - top) - th) * (before / std::max(total - shown, 1.0f));
    c.d->AddRectFilled(ImVec2(x0, top), ImVec2(x1, bottom), ui::rgba(255, 255, 255, 28), r);
    c.d->AddRectFilled(ImVec2(x0, ty), ImVec2(x1, ty + th), ui::kGoldHi, r);
}
}
