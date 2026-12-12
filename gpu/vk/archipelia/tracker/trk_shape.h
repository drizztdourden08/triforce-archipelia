// Archipelia: a picture's shape alone, for an item not held (docs/archipelia/tracker.md, On-screen overlay)
#pragma once
#include "../../vk_ui.h"

namespace ap::trk {
/// t's outline filled white, its own alpha kept: a copy made once (the menu's thread, in its frame), or nullptr when t has no
/// pixels kept. Drawn in any colour it is a flat shape, where a tint over the picture itself only dims it
const mkwvk::ui::Art* shape_of(const mkwvk::ui::Art* t);
/// the picture over a..b as a silhouette: its shape in one pale half-clear tone with a dark edge, so it reads on dark ground and light
void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b);
}
