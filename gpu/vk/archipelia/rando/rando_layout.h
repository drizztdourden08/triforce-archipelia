// Archipelia: the Randomizer page's bounds: ap_layout.h's, shared with the Archipelia page
#pragma once
#include "../ap_layout.h"
namespace ap::rando {
using Bounds = ap::Bounds;
/// Of the window (ap::page_bounds): the same at every output size, with the menu's sides wide or not. The rows' pane ends where the
/// shared content column does, its scroll bar at its right; the help panel (panel0..panel1) fills the rest
inline Bounds bounds(const ui::Ctx& c) {
    Bounds b = ap::page_bounds(c);
    const float bar = b.bar1 - b.bar0, gap = b.bar0 - b.pane1;
    b.bar1 = b.cont1, b.bar0 = b.bar1 - bar, b.pane1 = b.bar0 - gap;
    return b;
}
}
