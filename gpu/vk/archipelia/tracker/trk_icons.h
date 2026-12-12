// Archipelia: the game's own icons on the Tracker's rows (docs/archipelia/tracker.md, Icons): romfs UI/Tex/Icon of the
// owner's files, read at run time in memory only (never written, never shipped), each on first use, on a thread of their
// own (vk_game_tex.h decodes them as the menu's skin); made ImGui textures on the menu's thread the frame after. And the
// textures of the game's layouts' archive (UI/Layout2Archive/Common.*.bntx.zs) the Map view draws: its world map, its labels
#pragma once
#include "../../vk_ui.h"

namespace ap::trk {
/// the icon `name` (trk_icon_names.h), or nullptr while it is read or when the game's files do not have it
const mkwvk::ui::Art* icon(const char* name);
/// the texture `name` of the game's layouts' archive (MapTexWorldAll_00...), or nullptr while it is read or when it is missing
const mkwvk::ui::Art* layout_art(const char* name);
}
