// Archipelia: where the Randomizer page's parts sit: ONE set of bounds, shared by the page's drawing and the menu's dark backdrop
#pragma once
#include "../ap_screens.h"
namespace ap::rando {
/// Pixels. The backdrop is the dark column; everything else lies inside it, padded on both sides
struct Bounds {
    float back0, back1;   // the backdrop's columns (its soft edges are inside these, not drawn on)
    float side0, side1;   // the sidebar
    float pane0, pane1;   // the pane's rows, the warning and the tip
    float bar0, bar1;     // the scroll bar's strip, at the pane's right
};
/// Of the window: the same at every output size, with the menu's sides wide or not (the Ctx is the menu's column)
Bounds bounds(const ui::Ctx& c);
}
