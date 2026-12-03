// Archipelia: the picked value's check (ap_pick_mark.h)
#include <algorithm>
#include "ap_pick_mark.h"

namespace ap {
namespace {
float half(float px) { return px * 0.36f; }   // (half the check's width: as large as a capital letter)
}

float pick_room(ui::Ctx& c, float px) { return 2 * half(px) + ui::lu(c, space::kMarkGap); }

void pick_mark(ui::Ctx& c, float x, float y, float px, ImU32 col) {
    const float r = half(px), cx = x + r, cy = y + px * 0.52f, th = std::max(2.0f, r * 0.3f);
    const ImVec2 p[3] = {ImVec2(cx - r * 0.9f, cy), ImVec2(cx - r * 0.25f, cy + r * 0.65f), ImVec2(cx + r * 0.95f, cy - r * 0.7f)};
    c.d->AddPolyline(p, 3, col, 0, th);
}
}
