// Archipelia: the Randomizer page's scrolls, as the Archipelia page's (ap_panel_scroll.cpp). The help panel, by the shared steps
// (ap_layout.h space): the right stick, the mouse wheel over it, Home and End to its ends. The lines: the wheel over them scrolls
// them and leaves the cursor, until a key moves it (Triforce's own rows: scroll_rows)
#include <algorithm>
#include "../ap_layout.h"
#include "rando_internal.h"

namespace ap::rando {
namespace {
bool over(const ImVec4& r, const Input& in) { return in.mx >= r.x && in.mx <= r.z && in.my >= r.y && in.my <= r.w; }
}

void help_scroll_tick(RState& s, const Input& in) {
    if (s.help_max <= 0) return;   // (the last drawing found it all in view)
    float to = s.help_scroll + in.stick * space::kScrollStick - (over(s.help_rect, in) ? in.wheel : 0) * space::kScrollWheel;
    if (in.press[15]) to = 0;
    if (in.press[16]) to = s.help_max;
    s.help_scroll = std::clamp(to, 0.0f, s.help_max);   // (the draw clamps it too)
}

void lines_scroll_tick(RState& s, const Input& in) {
    if (in.press[1] || in.press[2] || in.press[3] || in.press[4] || in.press[7] || in.sect_prev || in.sect_next) s.follow = true;
    if (!in.wheel || !over(s.lines_rect, in) || s.lines.empty()) return;
    s.first = std::clamp(s.first - in.wheel, 0, (int)s.lines.size() - 1), s.follow = false;   // (the draw keeps the last line at the foot)
}
}
