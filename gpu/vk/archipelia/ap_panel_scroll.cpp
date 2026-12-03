// Archipelia: the detail panel's scroll, smooth by layout units: the right stick and the mouse wheel, PgUp and PgDn by about a panel
// (press[13], press[14]), Home and End to the ends (press[15], press[16]: how the menu fills Input for every page)
#include <algorithm>
#include "ap_layout.h"
#include "ap_screens.h"

namespace ap {
void panel_scroll(State& s, const Input& in) {
    if (s.panel.log || s.panel_max <= 0) return;   // (a console scrolls itself; the draw found nothing to scroll)
    const ImVec4& lb = s.list_box;
    const bool on_list = s.list_on && in.mouse && in.mx >= lb.x && in.mx <= lb.z && in.my >= lb.y && in.my <= lb.w;   // (the wheel over the lobby list scrolls the list)
    float to = s.view_scroll + in.stick * space::kScrollStick - (on_list ? 0 : in.wheel) * space::kScrollWheel;   // (the draw clamps it too)
    to += (in.press[14] - in.press[13]) * s.panel_page * space::kScrollPage;
    if (in.press[15]) to = 0;
    if (in.press[16]) to = s.panel_max;
    s.view_scroll = std::clamp(to, 0.0f, s.panel_max);
}
}
