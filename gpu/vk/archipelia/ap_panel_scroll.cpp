// Archipelia: the page's scrolls, as the Randomizer page's (rando_scroll.cpp). The detail panel, smooth by layout units: the right
// stick, the mouse wheel over it, Home and End to its ends (press[15], press[16]: how the menu fills Input for every page). The
// rows' box: the wheel over it scrolls the rows and leaves the cursor, until a key moves it (Triforce's own rows: scroll_rows)
#include <algorithm>
#include "ap_layout.h"
#include "ap_screens.h"

namespace ap {
namespace {
bool over(const ImVec4& r, const Input& in) { return in.mx >= r.x && in.mx <= r.z && in.my >= r.y && in.my <= r.w; }
}

void panel_scroll(State& s, const Input& in) {
    if (s.panel.log || s.panel_max <= 0) return;   // (a console scrolls itself; the draw found nothing to scroll)
    float to = s.view_scroll + in.stick * space::kScrollStick - (over(s.panel_box, in) ? in.wheel : 0) * space::kScrollWheel;
    if (in.press[15]) to = 0;
    if (in.press[16]) to = s.panel_max;
    s.view_scroll = std::clamp(to, 0.0f, s.panel_max);   // (the draw clamps it too)
}

void content_scroll(State& s, const Input& in) {
    if (in.press[1] || in.press[2] || in.press[3] || in.press[4] || in.press[7]) s.follow = true;
    if (!in.wheel || !over(s.content_box, in)) return;
    s.first = std::max(0, s.first - in.wheel), s.follow = false;   // (the draw keeps the last row at the box's foot)
}
}
