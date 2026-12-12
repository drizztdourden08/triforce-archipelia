// Archipelia: which of the game's own icons (romfs UI/Tex/Icon/<name>.bntx.zs, the owner's files) stands for an item or a
// location kind on the Tracker's rows (docs/archipelia/tracker.md, Icons). Names only: trk_icons.h reads the pictures.
// The item to actor pairs follow OOTRR's data/items.json (MIT, OOTRR), whose actors are the game's icon names
#pragma once
#include <string>

namespace ap::trk {
/// a name starting with this is a picture of the menu's own (vk_game_tex.h make_skin, ui::art), not a file of UI/Tex/Icon
inline constexpr char kMenuPicture[] = "menu:";
/// the icon of an item by the logic's name (a progressive item: its first step), or nullptr when the game has none
const char* item_icon(const std::string& item);
/// the icon of a location's kind (a Gold Skulltula, a Deku Scrub), or nullptr: the game has no icon for most kinds
const char* location_icon(const std::string& location);
}
