// Archipelia: the trigger glyph on the action line's Back and Next buttons, drawn as the bottom hint bar draws its glyphs
#include <algorithm>
#include "ap_trigger_draw.h"

namespace ap {
void trigger_draw(ui::Ctx& c, bool right, ImVec2 a, ImVec2 b) {
    if (!c.pad) return;
    const float mid = (a.y + b.y) * 0.5f, edge = ui::lu(c, 28);
    if (c.f.glyph) {   // (the External font's ZL and ZR: the host points each at the pad input bound to it)
        const char* code = right ? ui::kIconZR : ui::kIconZL;
        const float px = ui::lu(c, 102);
        const ImVec2 sz = ui::size_of(c.f.glyph, px, code);
        c.d->AddText(c.f.glyph, px, ImVec2(right ? b.x - edge - sz.x : a.x + edge, mid - sz.y * 0.5f + ui::lu(c, 2)), ui::kInk, code);
        return;
    }
    const char* label = right ? "ZR" : "ZL";   // (no icon font: the key cap of the hint bar's, by the Switch names as its A, B, L and R)
    const float hh = ui::lu(c, 62), w = std::max(hh, ui::size_of(c.f.strong, ui::lu(c, 42), label).x + ui::lu(c, 30));
    const float x = right ? b.x - edge - w : a.x + edge;
    c.d->AddRectFilled(ImVec2(x, mid - hh * 0.5f), ImVec2(x + w, mid + hh * 0.5f), ui::kInk, ui::lu(c, 14));
    ui::text_mid_centre(c, c.f.strong, ui::lu(c, 42), x + w * 0.5f, mid, ui::rgba(40, 30, 20), label);
}
}
