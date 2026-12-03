// Archipelia: the scroll bar both pages share (the Randomizer page's list, the detail panel): a thin track with a thumb
#pragma once
#include "ap_layout.h"
namespace ap {
/// The bar in the strip x0..x1 over top..bottom (pixels): the thumb is the share `shown` of `total` (the same unit), placed where
/// `before` of the content lies above the view. Nothing is drawn when all of it is shown
void scrollbar_draw(ui::Ctx& c, float x0, float x1, float top, float bottom, float before, float shown, float total);
}
