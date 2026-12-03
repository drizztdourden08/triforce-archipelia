// Archipelia: the detail panel's scroll, smooth by layout units: the right stick and the mouse wheel, PgUp and PgDn by about a panel
// (press[13], press[14]), Home and End to the ends (press[15], press[16]: how the menu fills Input for every page)
#include <algorithm>
#include "ap_layout.h"
#include "ap_screens.h"

namespace ap {
void panel_scroll(State& s, const Input& in) {
    if (s.list_on || s.panel.log || s.panel_max <= 0) return;   // (the lobby list and a console scroll themselves; the draw found nothing to scroll)
    float to = s.view_scroll + in.stick * space::kScrollStick - in.wheel * space::kScrollWheel;   // (the draw clamps it too)
    to += (in.press[14] - in.press[13]) * s.panel_page * space::kScrollPage;
    if (in.press[15]) to = 0;
    if (in.press[16]) to = s.panel_max;
    s.view_scroll = std::clamp(to, 0.0f, s.panel_max);
}
}
