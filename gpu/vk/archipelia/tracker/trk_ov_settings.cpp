// Archipelia: the on-screen tracker's categories (see trk_ov_settings.h)
#include "trk_ov_settings.h"
#include "../../vk_menu.h"

namespace ap::trk::ov {
const char* label(int cat) {
    static const char* const names[kCats] = {"Check counts", "Items", "Equipment", "Upgrades", "Songs", "Stones and medallions",
                                             "Masks and trade items", "Dungeons", "Hearts, magic and skulltulas", 
                                             "Rupees", "Bombs", "Bombchus", "Arrows", "Deku Seeds", "Deku Nuts", "Deku Sticks", "Magic Beans", "Game clock", "Real clock"};
    return cat >= 0 && cat < kCats ? names[cat] : "";
}
bool on(int cat) { return ::mkwvk::menu_overlay_get(cat) != 0; }
void set(int cat, bool value) { ::mkwvk::menu_overlay_set(cat, value ? 1 : 0); }
bool any_on() {
    for (int i = 0; i < kCats; i++)
        if (on(i)) return true;
    return false;
}
}
