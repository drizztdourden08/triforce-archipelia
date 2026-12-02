// Archipelia: where the parts of our two pages sit: ONE set of bounds, shared by the pages' drawing and the menu's dark backdrop
#pragma once
#include "../vk_ui.h"
namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_page.h: the Triforce UI is mkwvk::ui)
/// Pixels. The backdrop is the dark column; everything else lies inside it, padded on both sides
struct Bounds {
    float back0, back1;   // the backdrop's columns (its soft edges are inside these, not drawn on)
    float side0, side1;   // the stepper (the Randomizer's sidebar)
    float pane0, pane1;   // the Randomizer's pane: its rows, the warning and the tip
    float bar0, bar1;     // the Randomizer's scroll bar strip, at the pane's right
    float cont0, cont1;   // the Archipelia page's content column (the step's rows)
    float panel0, panel1; // its panel at the right (about 40 % of what is right of the stepper)
    float act0, act1;     // its action line's strip, under both boxes
};
/// Of the window: the same at every output size, with the menu's sides wide or not (the Ctx is the menu's column)
Bounds page_bounds(const ui::Ctx& c);
/// The dark column behind either page (pixels): the page's content is laid out inside it
void page_backdrop(const ui::Ctx& c, float* x0, float* x1);
}
