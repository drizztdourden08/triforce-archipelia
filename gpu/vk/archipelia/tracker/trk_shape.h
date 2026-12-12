// Archipelia: a picture's shape alone, for an item not held (docs/archipelia/tracker.md, On-screen overlay)
#pragma once
#include "../../vk_ui.h"

namespace ap::trk {
/// t's shape in white, its rim at t's own alpha and its inside much clearer, so the game shows through: a copy made once (the menu's thread, in its frame), or nullptr when t has no
/// pixels kept. Drawn in any colour it is a flat shape, where a tint over the picture itself only dims it
const mkwvk::ui::Art* shape_of(const mkwvk::ui::Art* t);
/// a thin edge in col all round the picture, under it: draw it before the picture, over the same a..b
void draw_rim(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b, ImU32 col);
/// the picture over a..b as a see-through silhouette: its shape once, in one pale tone, nothing dark under it
void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b);
}
