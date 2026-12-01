// Archipelia: the Randomizer page's bounds (rando_layout.h) and the menu's backdrop from them
#include <algorithm>
#include "rando_layout.h"
#include "rando_page.h"

namespace ap::rando {
Bounds bounds(const ui::Ctx& c) {
    Bounds b;
    b.back0 = std::max(0.0f, ui::at(c, -1850, 0).x), b.back1 = std::min(c.w, ui::at(c, 1850, 0).x);
    const float edge = (b.back1 - b.back0) * ui::kColumnOpaque0;   // (the texture's soft edge: not opaque)
    const float pad = ui::lu(c, 90);                               // (the boxes' soft rim reaches 82 units past them)
    const float in0 = b.back0 + edge + pad, in1 = b.back1 - edge - pad, w = in1 - in0;
    const float bar = ui::lu(c, 22), gap = std::max(ui::lu(c, 40), w * 0.02f);
    b.side0 = in0, b.side1 = in0 + w * 0.2f;
    b.bar1 = in1, b.bar0 = in1 - bar;
    b.pane0 = b.side1 + gap, b.pane1 = b.bar0 - gap;
    return b;
}

void backdrop(const ui::Ctx& c, float* x0, float* x1) {
    const Bounds b = bounds(c);
    *x0 = b.back0, *x1 = b.back1;
}
}
