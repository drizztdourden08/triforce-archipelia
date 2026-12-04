// Archipelia: the Randomizer page's help panel scrolled, as the Archipelia page's detail panel (ap_panel_scroll.cpp): the right
// stick, and the mouse wheel over the panel, by the shared steps (ap_layout.h space)
#include <algorithm>
#include "../ap_layout.h"
#include "rando_internal.h"

namespace ap::rando {
void help_scroll_tick(RState& s, const Input& in) {
    if (s.help_max <= 0) return;   // (the last drawing found it all in view)
    const ImVec4& r = s.help_rect;
    const bool over = in.mx >= r.x && in.mx <= r.z && in.my >= r.y && in.my <= r.w;
    const float to = s.help_scroll + in.stick * space::kScrollStick - (over ? in.wheel : 0) * space::kScrollWheel;   // (the draw clamps it too)
    s.help_scroll = std::clamp(to, 0.0f, s.help_max);
}
}
