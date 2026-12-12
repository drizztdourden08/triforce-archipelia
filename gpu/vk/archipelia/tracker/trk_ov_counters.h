// Archipelia: the counters under the item box (docs/archipelia/tracker.md, On-screen overlay): rupees, then the consumables,
// a row each from the top down, only those turned on
#pragma once
#include "trk_ov_blocks.h"

namespace ap::trk::ov {
/// The rows turned on (kRupees .. kBeans), their numbers' right end at `right`, the first row's middle at y, their pictures in one
/// column left of the widest number. A row whose number is not known yet, or whose picture is still being read, takes no place
void draw_counters(const Pen& p, const Held& held, float right, float y);
}
