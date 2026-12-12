// Archipelia: the two clocks left of the item box (docs/archipelia/tracker.md, On-screen overlay): Hyrule's time of day, then the
// PC's local time under it, each only when turned on, "HH:MM" in 24 hours
#pragma once
#include "trk_ov_blocks.h"

namespace ap::trk::ov {
/// The rows turned on, their times' right end at `right`, the first row's top at `top`. game_minutes: Hyrule's time as the host feeds
/// it (minutes since midnight, -1 not known: that row is not drawn). One turned on alone takes the first place
void draw_clocks(const Pen& p, int game_minutes, float right, float top);
}
