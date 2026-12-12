// Archipelia: the game's own icons on the Tracker's rows (docs/archipelia/tracker.md, Icons): romfs UI/Tex/Icon of the
// owner's files, read at run time in memory only (never written, never shipped), each on first use, on a thread of their
// own (vk_game_tex.h decodes them as the menu's skin); made ImGui textures on the menu's thread the frame after.
#pragma once
#include "../../vk_ui.h"

namespace ap::trk {
/// the icon `name` (trk_icon_names.h) at most max_side px on its longer side (128 for rows, 256 for cards), or nullptr while
/// it is read or when the game's files do not have it. Asking is what starts the read: ask for what is on screen only
const mkwvk::ui::Art* icon(const char* name, int max_side = 128);
/// a picture over a..b, its shape kept, centred (the hearts are wider than high)
void draw_icon(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b, bool dim);
/// the picture over a..b as a silhouette (an item not held): its shape in one dark half-clear tone, a faint light edge
void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b);
/// true once reading `name` at that size failed (not in the files, or in a format that is not decoded): nothing will come
bool icon_gone(const char* name, int max_side = 128);
}
