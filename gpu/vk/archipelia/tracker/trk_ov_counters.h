// Archipelia: the counters under the item box (docs/archipelia/tracker.md, On-screen overlay): rupees, then the consumables,
// a row each from the top down, only those turned on
#pragma once
#include "trk_ov_blocks.h"

namespace ap::trk::ov {
/// Every picture of the rows turned on is read (asked for at once)
bool counters_ready();
/// The rows turned on (kRupees .. kBeans), their numbers' right end at `right`, the first row's middle at y, their pictures in one
/// column left of them, with room for four digits when the rupees show. A row whose number is not known yet takes no place; none is drawn until every picture is read
void draw_counters(const Pen& p, const Held& held, float right, float y);
}
