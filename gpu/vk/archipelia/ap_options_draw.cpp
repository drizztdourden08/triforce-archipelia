// Archipelia: the Options step's panel scroll: the right stick and the mouse wheel move the randomizer details by whole lines
#include <algorithm>
#include "ap_screens.h"

namespace ap {
void options_scroll(State& s, const Input& in) {
    if (s.info.step != 2 || s.info.in_session) return;
    s.view_scroll = std::max(0.0f, s.view_scroll + in.stick * 14.0f - in.wheel * 110.0f);   // (layout units: 110 a line; the draw clamps it)
}
}
