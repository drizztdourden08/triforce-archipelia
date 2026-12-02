// Archipelia: the bounds of our pages (ap_layout.h): the Randomizer's as they were, the Archipelia page's columns beside them
#include <algorithm>
#include "ap_layout.h"

namespace ap {
Bounds page_bounds(const ui::Ctx& c) {
    Bounds b;
    b.back0 = std::max(0.0f, ui::at(c, -1850, 0).x), b.back1 = std::min(c.w, ui::at(c, 1850, 0).x);
    const float edge = (b.back1 - b.back0) * ui::kColumnOpaque0;   // (the texture's soft edge: not opaque)
    const float pad = ui::lu(c, 90);                               // (the boxes' soft rim reaches 82 units past them)
    const float in0 = b.back0 + edge + pad, in1 = b.back1 - edge - pad, w = in1 - in0;
    const float bar = ui::lu(c, 22), gap = std::max(ui::lu(c, 40), w * 0.02f);
    b.side0 = in0, b.side1 = in0 + w * 0.2f;
    b.bar1 = in1, b.bar0 = in1 - bar;
    b.pane0 = b.side1 + gap, b.pane1 = b.bar0 - gap;
    b.cont0 = b.pane0;
    b.panel1 = in1, b.panel0 = in1 - (in1 - b.cont0) * 0.4f;
    b.cont1 = b.panel0 - gap;
    b.act0 = b.cont0, b.act1 = in1;
    return b;
}

void page_backdrop(const ui::Ctx& c, float* x0, float* x1) {
    const Bounds b = page_bounds(c);
    *x0 = b.back0, *x1 = b.back1;
}
}
